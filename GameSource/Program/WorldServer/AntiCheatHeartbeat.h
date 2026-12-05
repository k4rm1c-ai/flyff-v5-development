#ifndef FLYFF_ANTICHEAT_HEARTBEAT_H
#define FLYFF_ANTICHEAT_HEARTBEAT_H

// Anti-cheat phase 2, server side: session heartbeat and client integrity
// reports (protocol in ../_Common/AntiCheatProtocol.h).
//
// Standard C++ only, like AntiCheatEngine.h, so it is unit-tested without the
// game build. The WorldServer glue sends the session key and challenges this
// class produces, passes responses back in, and turns each Finding into an
// AntiCheatEngine::Report (CHECK_HEARTBEAT or CHECK_INTEGRITY).
//
// Times are GetTickCount()-style unsigned milliseconds; elapsed times use
// unsigned subtraction, so 49.7-day wraparound is safe.

#include "../_Common/AntiCheatProtocol.h"
#include <cstdarg>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace FlyffAntiCheat {

struct HeartbeatConfig {
    unsigned intervalMs = 30000;        // between challenges
    unsigned firstChallengeMs = 10000;  // after the session starts
    unsigned timeoutMs = 20000;         // an answer later than this is missing
    unsigned missedBeforeFlag = 1;      // consecutive misses before MissingResponse is reported
    std::vector<std::string> allowedExeHashes;   // lowercase hex; empty = accept any exe (just remember it)
    std::vector<std::string> allowedDataHashes;  // lowercase hex; empty = accept any data
    double maxClockRatio = 1.10;        // client clock running more than 10% fast = speed hack tool
    unsigned driftWindowMs = 60000;     // judge drift only across at least this much server time
    bool flagDebugger = true;
    unsigned maxForeignModules = 0;     // more than this is reported
    unsigned hashingGraceMs = 120000;   // all-zero hashes ("still hashing") are reported after this
};

struct Finding {
    enum Kind { MissingResponse, BadMac, UnexpectedResponse, UnknownExe, DataMismatch, ClockDrift, Debugger, ForeignModules };
    Kind kind;
    std::string detail;
    Finding(Kind k, const std::string& d) : kind(k), detail(d) {}
    // Heartbeat problems vs. things the report itself says.
    bool IsHeartbeat() const { return kind == MissingResponse || kind == BadMac || kind == UnexpectedResponse; }
};

inline const char* FindingName(Finding::Kind k)
{
    switch (k) {
    case Finding::MissingResponse:    return "MissingResponse";
    case Finding::BadMac:             return "BadMac";
    case Finding::UnexpectedResponse: return "UnexpectedResponse";
    case Finding::UnknownExe:         return "UnknownExe";
    case Finding::DataMismatch:       return "DataMismatch";
    case Finding::ClockDrift:         return "ClockDrift";
    case Finding::Debugger:           return "Debugger";
    case Finding::ForeignModules:     return "ForeignModules";
    default:                          return "Unknown";
    }
}

typedef void (*RandomFn)(uint8_t* out, size_t n);

class Heartbeat {
public:
    typedef HeartbeatConfig Config;

    explicit Heartbeat(RandomFn rng = nullptr) : m_rng(rng) {}

    void SetConfig(const Config& c) { std::lock_guard<std::mutex> g(m_lock); m_cfg = c; }
    Config GetConfig() { std::lock_guard<std::mutex> g(m_lock); return m_cfg; }
    // Source of session keys and challenge nonces (WorldServer: BCryptGenRandom).
    void SetRng(RandomFn rng) { std::lock_guard<std::mutex> g(m_lock); m_rng = rng; }

    // A player joined: new random session key (to send to the client). An id
    // that already has a session is restarted.
    void StartSession(unsigned long id, unsigned now, uint8_t keyOut[kKeyBytes])
    {
        std::lock_guard<std::mutex> g(m_lock);
        Session s;
        Random(s.key, kKeyBytes);
        s.start = now;
        s.nextChallenge = now + m_cfg.firstChallengeMs;
        m_sessions[id] = s;
        std::memcpy(keyOut, s.key, kKeyBytes);
    }

    // Call regularly (e.g. once a second per player). Returns true when *out
    // should be sent now. Appends MissingResponse when an outstanding challenge
    // passed its deadline (the next challenge then replaces it).
    bool Poll(unsigned long id, unsigned now, Challenge* out, std::vector<Finding>* findings)
    {
        std::lock_guard<std::mutex> g(m_lock);
        std::map<unsigned long, Session>::iterator it = m_sessions.find(id);
        if (it == m_sessions.end()) return false;
        Session& s = it->second;
        if (s.outstanding && Elapsed(now, s.sentAt) > m_cfg.timeoutMs) {
            s.outstanding = false;
            ++s.missed;
            if (s.missed >= m_cfg.missedBeforeFlag && findings)
                findings->push_back(Finding(Finding::MissingResponse,
                    Fmt("no answer to challenge %u within %u ms (%u missed in a row)", s.challenge.seq, m_cfg.timeoutMs, s.missed)));
        }
        if (s.outstanding || (int)(now - s.nextChallenge) < 0) return false;
        s.challenge.seq = ++s.seq;
        Random(s.challenge.nonce, kNonceBytes);
        s.outstanding = true;
        s.sentAt = now;
        s.nextChallenge = now + m_cfg.intervalMs;
        if (out) *out = s.challenge;
        return true;
    }

    // The client's answer. Verified against the outstanding challenge only;
    // each challenge is accepted once.
    std::vector<Finding> OnResponse(unsigned long id, unsigned now, const Report& r, const uint8_t mac[kMacBytes])
    {
        std::lock_guard<std::mutex> g(m_lock);
        std::vector<Finding> f;
        std::map<unsigned long, Session>::iterator it = m_sessions.find(id);
        if (it == m_sessions.end()) {
            f.push_back(Finding(Finding::UnexpectedResponse, "answer without a session"));
            return f;
        }
        Session& s = it->second;
        if (!s.outstanding || r.seq != s.challenge.seq) {
            f.push_back(Finding(Finding::UnexpectedResponse,
                Fmt("answer for challenge %u, outstanding %s %u", r.seq, s.outstanding ? "is" : "none, last", s.challenge.seq)));
            return f;
        }
        uint8_t expect[kMacBytes];
        ComputeMac(s.key, s.challenge, r, expect);
        if (!SameBytes(expect, mac, kMacBytes)) {
            // A forged answer does not count as an answer: the challenge stays
            // outstanding and times out if nothing valid follows.
            f.push_back(Finding(Finding::BadMac, Fmt("answer to challenge %u has a wrong MAC", r.seq)));
            return f;
        }
        s.outstanding = false;
        s.missed = 0;
        s.exeHash = Hex(r.exeHash, kHashBytes);
        const bool exeZero = AllZero(r.exeHash), dataZero = AllZero(r.dataHash);

        // Integrity: exe and data hashes (all-zero = still hashing).
        if (exeZero || dataZero) {
            if (Elapsed(now, s.start) > m_cfg.hashingGraceMs && !s.hashingReported) {
                s.hashingReported = true;
                f.push_back(Finding(Finding::UnknownExe,
                    Fmt("client still reports no %s hash %u s into the session", exeZero ? "exe" : "data", Elapsed(now, s.start) / 1000)));
            }
        }
        if (!exeZero && !m_cfg.allowedExeHashes.empty() && !Listed(m_cfg.allowedExeHashes, s.exeHash))
            f.push_back(Finding(Finding::UnknownExe, "unknown client exe " + s.exeHash));
        if (!dataZero && !m_cfg.allowedDataHashes.empty() && !Listed(m_cfg.allowedDataHashes, Hex(r.dataHash, kHashBytes)))
            f.push_back(Finding(Finding::DataMismatch, "unknown client data " + Hex(r.dataHash, kHashBytes)));

        // Clock drift across the whole window since the first verified answer.
        if (!s.hasBaseline) {
            s.hasBaseline = true;
            s.baseServer = now; s.baseTick = r.tickMs; s.basePerf = r.perfMs;
        } else {
            const unsigned server = Elapsed(now, s.baseServer);
            if (server >= m_cfg.driftWindowMs && server > 0) {
                const double tick = (double)(unsigned)(r.tickMs - s.baseTick) / server;
                const double perf = (double)(unsigned)(r.perfMs - s.basePerf) / server;
                if ((tick > m_cfg.maxClockRatio || perf > m_cfg.maxClockRatio) && !s.driftReported) {
                    s.driftReported = true;
                    f.push_back(Finding(Finding::ClockDrift,
                        Fmt("client clock %.2fx (tick) / %.2fx (perf) server time over %u s", tick, perf, server / 1000)));
                }
            }
        }

        if (m_cfg.flagDebugger && r.debugger)
            f.push_back(Finding(Finding::Debugger, Fmt("debugger attached:%s%s",
                (r.debugger & 1) ? " local" : "", (r.debugger & 2) ? " remote" : "")));
        if (r.foreignModules > m_cfg.maxForeignModules) {
            std::string names;
            for (size_t i = 0; i < r.foreignNames.size() && i < kMaxForeignNames; ++i) { if (i) names += ", "; names += r.foreignNames[i]; }
            f.push_back(Finding(Finding::ForeignModules, Fmt("%u foreign module(s): ", (unsigned)r.foreignModules) + names));
        }
        return f;
    }

    void EndSession(unsigned long id)
    {
        std::lock_guard<std::mutex> g(m_lock);
        m_sessions.erase(id);
    }

    bool HasSession(unsigned long id) { std::lock_guard<std::mutex> g(m_lock); return m_sessions.count(id) != 0; }

    // Last exe hash the client reported (lowercase hex), empty if none yet.
    std::string LastExeHash(unsigned long id)
    {
        std::lock_guard<std::mutex> g(m_lock);
        std::map<unsigned long, Session>::iterator it = m_sessions.find(id);
        return it == m_sessions.end() ? std::string() : it->second.exeHash;
    }

private:
    struct Session {
        uint8_t key[kKeyBytes];
        unsigned start = 0, nextChallenge = 0, sentAt = 0, seq = 0, missed = 0;
        bool outstanding = false;
        Challenge challenge;
        std::string exeHash;
        bool hasBaseline = false, driftReported = false, hashingReported = false;
        unsigned baseServer = 0, baseTick = 0, basePerf = 0;
        Session() { std::memset(key, 0, sizeof(key)); }
    };

    static unsigned Elapsed(unsigned now, unsigned then) { return (unsigned)(now - then); }
    static bool AllZero(const uint8_t* p) { uint8_t o = 0; for (size_t i = 0; i < kHashBytes; ++i) o |= p[i]; return o == 0; }
    static bool Listed(const std::vector<std::string>& l, const std::string& h)
    {
        for (size_t i = 0; i < l.size(); ++i) if (l[i] == h) return true;
        return false;
    }
    static std::string Fmt(const char* f, ...)
    {
        char buf[256];
        va_list ap; va_start(ap, f); vsnprintf(buf, sizeof(buf), f, ap); va_end(ap);
        return std::string(buf);
    }
    void Random(uint8_t* p, size_t n) { if (m_rng) m_rng(p, n); else std::memset(p, 0, n); }

    std::mutex m_lock;
    HeartbeatConfig m_cfg;
    std::map<unsigned long, Session> m_sessions;
    RandomFn m_rng;
};

} // namespace FlyffAntiCheat

#endif
