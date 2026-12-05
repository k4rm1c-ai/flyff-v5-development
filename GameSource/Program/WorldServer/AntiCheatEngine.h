#ifndef FLYFF_ANTICHEAT_ENGINE_H
#define FLYFF_ANTICHEAT_ENGINE_H

// Server-side anti-cheat detection engine for the WorldServer.
//
// Pure C++ (standard library only, no MFC/DirectX/game headers) so the
// detection rules can be unit-tested outside the game build. The WorldServer
// glue in AntiCheat.cpp feeds it packets, movement and attacks and acts on
// the returned verdicts.
//
// Times are GetTickCount()-style unsigned milliseconds; every elapsed-time
// calculation uses unsigned subtraction so 49.7-day wraparound is safe.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace FlyffAntiCheat
{
    // 0 = off, 1 = log only, 2 = log + block the illegal action,
    // 3 = log + block + kick when the suspicion score reaches KickScore.
    enum Mode { MODE_OFF = 0, MODE_LOG = 1, MODE_BLOCK = 2, MODE_KICK = 3 };

    // DROP: a stale position that arrived after a server-side move. Never scored or
    // logged; block modes discard it (the server already sent the new position),
    // Watch mode lets it through unchanged.
    enum Verdict { ALLOW = 0, BLOCK = 1, KICK = 2, DROP = 3 };

    enum Check
    {
        CHECK_SPEED = 0,
        CHECK_TELEPORT,
        CHECK_PACKET_FLOOD,
        CHECK_ATTACK_RATE,
        CHECK_ATTACK_RANGE,
        CHECK_HEARTBEAT,        // session heartbeat missing, late, forged or replayed
        CHECK_INTEGRITY,        // client report: unknown exe/data, clock drift, debugger, foreign modules
        CHECK_COUNT
    };

    inline const char* CheckName(Check c)
    {
        switch (c)
        {
        case CHECK_SPEED:        return "SpeedHack";
        case CHECK_TELEPORT:     return "Teleport";
        case CHECK_PACKET_FLOOD: return "PacketFlood";
        case CHECK_ATTACK_RATE:  return "AttackSpeed";
        case CHECK_ATTACK_RANGE: return "AttackRange";
        case CHECK_HEARTBEAT:    return "Heartbeat";
        case CHECK_INTEGRITY:    return "Integrity";
        default:                 return "Unknown";
        }
    }

    struct Vec3
    {
        float x, y, z;
        Vec3() : x(0), y(0), z(0) {}
        Vec3(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    };

    inline bool Finite(float v) { return v == v && v > -3.0e38f && v < 3.0e38f; }
    inline bool Finite(const Vec3& v) { return Finite(v.x) && Finite(v.y) && Finite(v.z); }

    inline double Dist2D(const Vec3& a, const Vec3& b)
    {
        const double dx = (double)a.x - b.x, dz = (double)a.z - b.z;
        return std::sqrt(dx * dx + dz * dz);
    }

    inline double Dist3D(const Vec3& a, const Vec3& b)
    {
        const double dx = (double)a.x - b.x, dy = (double)a.y - b.y, dz = (double)a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    struct Config
    {
        int      mode;                   // see Mode
        // Movement. Distances are world units (Flyff: about 1 metre).
        float    speedTolerance;         // multiplier on the server-computed max speed
        float    minSpeedPerSec;         // floor so slowed/zero-speed states never false-flag
        float    flySpeedCapPerSec;      // absolute cap while flying (broom/board)
        float    burstSeconds;           // how much unused movement may bank up (lag bunching)
        float    burstDistance;          // flat extra allowance on top of the bank
        float    teleportDistance;       // a single jump this far from the server position is a teleport
        float    verticalSlack;          // extra y allowance (falling, slopes, stairs)
        unsigned serverMoveGraceMs;      // after a server move, positions far from it are stale for this long
        unsigned rememberScoreMs;        // a player who leaves and rejoins within this keeps their (decayed) score
        // Packets.
        unsigned windowMs;               // rate-limit window length
        unsigned maxPacketsPerWindow;    // all packet types together
        unsigned maxMovePacketsPerWindow;
        unsigned maxAttacksPerWindow;    // melee + magic + range attack requests
        // Attacks.
        float    meleeRange;             // max attacker-target distance for melee
        float    rangedRange;            // max distance for magic/bow attacks
        // Scoring.
        int      weight[CHECK_COUNT];    // score added per violation
        int      kickScore;              // MODE_KICK kicks at this score
        float    decayPerSec;            // score points forgiven per second
        unsigned logCooldownMs;          // min gap between log lines per player+check
        unsigned scoreCooldownMs;        // a check adds score at most once per this gap

        Config()
        {
            mode = MODE_BLOCK;
            speedTolerance = 1.5f;
            minSpeedPerSec = 4.0f;
            flySpeedCapPerSec = 80.0f;
            burstSeconds = 2.0f;
            burstDistance = 6.0f;
            teleportDistance = 60.0f;
            verticalSlack = 30.0f;
            serverMoveGraceMs = 2000;
            rememberScoreMs = 600000;
            windowMs = 1000;
            maxPacketsPerWindow = 200;
            maxMovePacketsPerWindow = 60;
            maxAttacksPerWindow = 15;
            meleeRange = 12.0f;
            rangedRange = 45.0f;
            weight[CHECK_SPEED] = 8;
            weight[CHECK_TELEPORT] = 25;
            weight[CHECK_PACKET_FLOOD] = 10;
            weight[CHECK_ATTACK_RATE] = 10;
            weight[CHECK_ATTACK_RANGE] = 10;
            weight[CHECK_HEARTBEAT] = 10;
            weight[CHECK_INTEGRITY] = 15;
            kickScore = 100;
            decayPerSec = 1.0f;
            logCooldownMs = 2000;
            scoreCooldownMs = 1000;
        }
    };

    struct Violation
    {
        unsigned long playerId;
        Check         check;
        int           score;      // suspicion score after this violation
        Verdict       verdict;
        std::string   detail;
    };

    struct PlayerState
    {
        bool     hasMove;
        Vec3     lastPos;          // last accepted position (client, or server after a server move)
        unsigned lastMoveTick;
        double   budget;           // banked movement allowance (units)
        unsigned long worldKey;    // world the baseline belongs to
        double   lastSpeed;        // allowed speed at the previous check (fly/dismount, buff expiry)
        bool     grace;            // a server move happened; stale client positions are dropped
        unsigned graceUntil;

        unsigned windowStart;
        unsigned packets, movePackets, attacks;

        double   score;
        unsigned lastDecayTick;
        unsigned lastLogTick[CHECK_COUNT];
        unsigned lastScoreTick[CHECK_COUNT];
        bool     logged[CHECK_COUNT];
        bool     scored[CHECK_COUNT];
        unsigned violations[CHECK_COUNT];
        bool     kicked;

        PlayerState() : hasMove(false), lastMoveTick(0), budget(0), worldKey(0), lastSpeed(0),
            grace(false), graceUntil(0), windowStart(0),
            packets(0), movePackets(0), attacks(0), score(0), lastDecayTick(0), kicked(false)
        {
            for (int i = 0; i < CHECK_COUNT; ++i)
            {
                lastLogTick[i] = lastScoreTick[i] = 0;
                logged[i] = scored[i] = false;
                violations[i] = 0;
            }
        }
    };

    // Receives every violation that passes the per-player log cooldown.
    typedef void (*ReportFn)(const Violation& v, void* ctx);

    class Engine
    {
    public:
        Engine() : m_report(0), m_ctx(0) {}

        void SetConfig(const Config& c) { std::lock_guard<std::mutex> g(m_lock); m_cfg = c; }
        Config GetConfig() { std::lock_guard<std::mutex> g(m_lock); return m_cfg; }
        void SetReporter(ReportFn fn, void* ctx) { std::lock_guard<std::mutex> g(m_lock); m_report = fn; m_ctx = ctx; }

        // Call for every packet a joined player sends, before its handler runs.
        Verdict OnPacket(unsigned long id, unsigned now, bool isMove, bool isAttack)
        {
            std::lock_guard<std::mutex> g(m_lock);
            if (m_cfg.mode == MODE_OFF) return ALLOW;
            PlayerState& p = State(id, now);
            if ((unsigned)(now - p.windowStart) >= m_cfg.windowMs)
            {
                p.windowStart = now;
                p.packets = p.movePackets = p.attacks = 0;
            }
            ++p.packets;
            if (isMove) ++p.movePackets;
            if (isAttack) ++p.attacks;

            if (p.packets > m_cfg.maxPacketsPerWindow)
                return Flag(id, p, now, CHECK_PACKET_FLOOD, Fmt("%u packets in %ums", p.packets, m_cfg.windowMs), p.packets == m_cfg.maxPacketsPerWindow + 1);
            if (isMove && p.movePackets > m_cfg.maxMovePacketsPerWindow)
                return Flag(id, p, now, CHECK_PACKET_FLOOD, Fmt("%u move packets in %ums", p.movePackets, m_cfg.windowMs), p.movePackets == m_cfg.maxMovePacketsPerWindow + 1);
            if (isAttack && p.attacks > m_cfg.maxAttacksPerWindow)
                return Flag(id, p, now, CHECK_ATTACK_RATE, Fmt("%u attacks in %ums", p.attacks, m_cfg.windowMs), p.attacks == m_cfg.maxAttacksPerWindow + 1);
            return ALLOW;
        }

        // Validate a client-reported position.
        //   serverPos       where the server currently has the player
        //   clientPos       where the client says it is
        //   maxSpeedPerSec  server-computed movement speed (units/second)
        //   worldKey        the player's current world; a change restarts tracking
        Verdict OnMove(unsigned long id, unsigned now, const Vec3& serverPos, const Vec3& clientPos,
                       float maxSpeedPerSec, bool flying, unsigned long worldKey = 0)
        {
            std::lock_guard<std::mutex> g(m_lock);
            if (m_cfg.mode == MODE_OFF) return ALLOW;
            PlayerState& p = State(id, now);
            if (!Finite(clientPos) || !Finite(serverPos))
                return Flag(id, p, now, CHECK_TELEPORT, "non-finite position", true);

            const double speed = AllowedSpeed(maxSpeedPerSec, flying);
            // Over the elapsed interval the player may have been faster than now
            // (landing from flight, a speed buff that just expired).
            const double accrue = speed > p.lastSpeed ? speed : p.lastSpeed;
            p.lastSpeed = speed;

            // First move, a world change, or the server relocated the player without
            // telling us (a jump in the server's own position): restart tracking from
            // the server's position. Never from the client's claim.
            if (!p.hasMove || worldKey != p.worldKey || Dist3D(serverPos, p.lastPos) > m_cfg.teleportDistance)
            {
                const bool relocated = p.hasMove;
                Accept(p, now, serverPos, speed);
                p.worldKey = worldKey;
                if (relocated) StartGrace(p, now);
            }

            // Shortly after a server move, positions the client sent before it heard
            // about the move are still in flight. Drop those without scoring. The
            // first position near the new spot ends the grace period early.
            if (p.grace)
            {
                if ((int)(now - p.graceUntil) >= 0) p.grace = false;
                else if (Dist3D(serverPos, clientPos) <= Cap(speed) && Dist2D(p.lastPos, clientPos) <= Cap(speed)) p.grace = false;
                else return DROP;
            }

            const double fromServer = Dist3D(serverPos, clientPos);
            if (fromServer > m_cfg.teleportDistance)
                return Flag(id, p, now, CHECK_TELEPORT,
                    Fmt("jump %.1f from server pos (%.0f,%.0f,%.0f)->(%.0f,%.0f,%.0f)", fromServer,
                        serverPos.x, serverPos.y, serverPos.z, clientPos.x, clientPos.y, clientPos.z), true);

            const double dt = (double)(unsigned)(now - p.lastMoveTick) / 1000.0;
            const double cap = Cap(accrue);
            double budget = p.budget + accrue * dt;
            if (budget > cap) budget = cap;

            const double moved = Dist2D(p.lastPos, clientPos);
            const double rise = std::fabs((double)clientPos.y - p.lastPos.y);
            if (moved > budget || rise > budget + m_cfg.verticalSlack)
            {
                // Measure the next position from where the server has the player, not
                // from the old baseline: otherwise one missed relocation flags every
                // packet that follows (and Block mode would pin the player in place).
                // A real speed hacker gains nothing: in block modes the server position
                // is the snapped-back one.
                p.budget = budget;
                p.lastPos = serverPos;
                p.lastMoveTick = now;
                return Flag(id, p, now, CHECK_SPEED,
                    Fmt("moved %.1f (rise %.1f) allowed %.1f at %.1f u/s%s", moved, rise, budget, speed, flying ? " flying" : ""), true);
            }
            p.budget = budget - moved;
            p.lastPos = clientPos;
            p.lastMoveTick = now;
            return ALLOW;
        }

        // Validate an attack request against the target's position.
        // targetRadius widens the range for large monsters (bosses).
        Verdict OnAttack(unsigned long id, unsigned now, const Vec3& attacker, const Vec3& target, bool ranged, float targetRadius = 0.0f)
        {
            std::lock_guard<std::mutex> g(m_lock);
            if (m_cfg.mode == MODE_OFF) return ALLOW;
            PlayerState& p = State(id, now);
            const float radius = Finite(targetRadius) && targetRadius > 0 && targetRadius < 100 ? targetRadius : 0.0f;
            const float range = (ranged ? m_cfg.rangedRange : m_cfg.meleeRange) + radius;
            const double d = Dist3D(attacker, target);
            // An attack sent just before a server move (summon, teleport) arrives measured
            // from the new spot: stale, not scored. Block modes still ignore the attack.
            if (Finite(attacker) && Finite(target) && d > range && p.grace && (int)(now - p.graceUntil) < 0)
                return DROP;
            if (!Finite(attacker) || !Finite(target) || d > range)
                return Flag(id, p, now, CHECK_ATTACK_RANGE,
                    Fmt("%s attack at distance %.1f (max %.1f)", ranged ? "ranged" : "melee", d, range), true);
            return ALLOW;
        }

        // The server moved the player on purpose; forget the old baseline.
        void ResetMovement(unsigned long id)
        {
            std::lock_guard<std::mutex> g(m_lock);
            std::map<unsigned long, PlayerState>::iterator it = m_players.find(id);
            if (it != m_players.end()) it->second.hasMove = false;
        }

        // The server placed the player at `pos` (summon, teleport, Blink, revival,
        // position correction). That position becomes the baseline. With `grace`,
        // client positions far from it are treated as stale for serverMoveGraceMs.
        // Only server code calls this; nothing a client sends can open a grace period.
        void ServerMoved(unsigned long id, unsigned now, const Vec3& pos, unsigned long worldKey, bool grace = true)
        {
            std::lock_guard<std::mutex> g(m_lock);
            if (m_cfg.mode == MODE_OFF || !Finite(pos)) return;
            PlayerState& p = State(id, now);
            const double speed = p.lastSpeed > m_cfg.minSpeedPerSec ? p.lastSpeed : m_cfg.minSpeedPerSec;
            Accept(p, now, pos, speed);
            p.worldKey = worldKey;
            if (grace) StartGrace(p, now); else p.grace = false;
        }

        // A finding from outside the movement/packet checks (heartbeat, integrity
        // report). Scored and logged like any other violation.
        Verdict Report(unsigned long id, unsigned now, Check c, const std::string& detail)
        {
            std::lock_guard<std::mutex> g(m_lock);
            if (m_cfg.mode == MODE_OFF || c < 0 || c >= CHECK_COUNT) return ALLOW;
            PlayerState& p = State(id, now);
            return Flag(id, p, now, c, detail, true);
        }

        void Remove(unsigned long id, unsigned now = 0)
        {
            std::lock_guard<std::mutex> g(m_lock);
            std::map<unsigned long, PlayerState>::iterator it = m_players.find(id);
            if (it == m_players.end()) return;
            const unsigned t = now ? now : it->second.lastDecayTick;
            for (std::map<unsigned long, Left>::iterator l = m_left.begin(); l != m_left.end(); )
                if ((unsigned)(t - l->second.tick) >= m_cfg.rememberScoreMs) l = m_left.erase(l); else ++l;
            Decay(it->second, t);
            if (it->second.score >= 1.0 && m_cfg.rememberScoreMs) {
                Left l; l.score = it->second.score; l.tick = now ? now : it->second.lastDecayTick;
                m_left[id] = l;        // reconnecting does not clear a suspicion score
            }
            m_players.erase(it);
        }

        int Score(unsigned long id, unsigned now)
        {
            std::lock_guard<std::mutex> g(m_lock);
            std::map<unsigned long, PlayerState>::iterator it = m_players.find(id);
            if (it == m_players.end()) return 0;
            Decay(it->second, now);
            return (int)it->second.score;
        }

        unsigned ViolationCount(unsigned long id, Check c)
        {
            std::lock_guard<std::mutex> g(m_lock);
            std::map<unsigned long, PlayerState>::iterator it = m_players.find(id);
            return it == m_players.end() ? 0 : it->second.violations[c];
        }

        size_t TrackedPlayers() { std::lock_guard<std::mutex> g(m_lock); return m_players.size(); }

    private:
        static std::string Fmt(const char* f, ...)
        {
            char buf[256];
            va_list ap;
            va_start(ap, f);
            vsnprintf(buf, sizeof(buf), f, ap);
            va_end(ap);
            return std::string(buf);
        }

        double AllowedSpeed(float serverSpeed, bool flying) const
        {
            double s = Finite(serverSpeed) && serverSpeed > 0 ? serverSpeed * m_cfg.speedTolerance : 0.0;
            if (s < m_cfg.minSpeedPerSec) s = m_cfg.minSpeedPerSec;
            if (flying && s < m_cfg.flySpeedCapPerSec) s = m_cfg.flySpeedCapPerSec;
            return s;
        }

        double Cap(double speed) const { return speed * m_cfg.burstSeconds + m_cfg.burstDistance; }

        void StartGrace(PlayerState& p, unsigned now)
        {
            if (!m_cfg.serverMoveGraceMs) return;
            p.grace = true;
            p.graceUntil = now + m_cfg.serverMoveGraceMs;
        }

        void Accept(PlayerState& p, unsigned now, const Vec3& pos, double speed)
        {
            p.hasMove = true;
            p.lastPos = pos;
            p.lastMoveTick = now;
            p.budget = speed * m_cfg.burstSeconds + m_cfg.burstDistance;
        }

        PlayerState& State(unsigned long id, unsigned now)
        {
            std::map<unsigned long, PlayerState>::iterator it = m_players.find(id);
            if (it != m_players.end()) return it->second;
            PlayerState& p = m_players[id];
            p.windowStart = now;
            p.lastDecayTick = now;
            std::map<unsigned long, Left>::iterator l = m_left.find(id);
            if (l != m_left.end()) {
                const unsigned away = (unsigned)(now - l->second.tick);
                if (away < m_cfg.rememberScoreMs) {
                    p.score = l->second.score - (double)away / 1000.0 * m_cfg.decayPerSec;
                    if (p.score < 0) p.score = 0;
                }
                m_left.erase(l);
            }
            return p;
        }

        void Decay(PlayerState& p, unsigned now)
        {
            const double dt = (double)(unsigned)(now - p.lastDecayTick) / 1000.0;
            p.lastDecayTick = now;
            p.score -= dt * m_cfg.decayPerSec;
            if (p.score < 0) p.score = 0;
            if (p.kicked && p.score < m_cfg.kickScore / 2) p.kicked = false;   // can be kicked again later
        }

        // Records a violation. `count` is false for repeat hits inside one
        // flood window so a single burst scores once, not hundreds of times.
        Verdict Flag(unsigned long id, PlayerState& p, unsigned now, Check c, const std::string& detail, bool count)
        {
            Decay(p, now);
            if (count)
            {
                ++p.violations[c];
                // One burst of bad packets (or one lag spike) scores once per
                // second per check, so honest hiccups cannot snowball into a kick.
                if (!p.scored[c] || (unsigned)(now - p.lastScoreTick[c]) >= m_cfg.scoreCooldownMs)
                {
                    p.score += m_cfg.weight[c];
                    p.scored[c] = true;
                    p.lastScoreTick[c] = now;
                }
            }

            Verdict v = ALLOW;
            if (m_cfg.mode >= MODE_BLOCK) v = BLOCK;
            if (m_cfg.mode >= MODE_KICK && p.score >= m_cfg.kickScore && !p.kicked)
            {
                p.kicked = true;
                v = KICK;
            }

            const bool cooled = !p.logged[c] || (unsigned)(now - p.lastLogTick[c]) >= m_cfg.logCooldownMs;
            if (m_report && (cooled || v == KICK))
            {
                p.logged[c] = true;
                p.lastLogTick[c] = now;
                Violation out;
                out.playerId = id;
                out.check = c;
                out.score = (int)p.score;
                out.verdict = v;
                out.detail = detail;
                m_report(out, m_ctx);
            }
            return v;
        }

        std::mutex m_lock;
        Config m_cfg;
        std::map<unsigned long, PlayerState> m_players;
        struct Left { double score; unsigned tick; };
        std::map<unsigned long, Left> m_left;      // recently disconnected players with a score
        ReportFn m_report;
        void* m_ctx;
    };
}

#endif
