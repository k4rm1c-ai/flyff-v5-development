// Standalone tests for WorldServer/AntiCheatEngine.h.
// Build: cl /EHsc /I..\WorldServer AntiCheatEngineTest.cpp   (or g++ -std=c++11 -I../WorldServer)
#include "AntiCheatEngine.h"
#include <cstdio>

using namespace FlyffAntiCheat;

static int g_fail = 0, g_pass = 0, g_reports = 0;
#define EXPECT(cond) do { if (cond) ++g_pass; else { ++g_fail; std::printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

static void Report(const Violation& v, void*) { ++g_reports; std::printf("  report: player=%lu %s score=%d verdict=%d %s\n", v.playerId, CheckName(v.check), v.score, (int)v.verdict, v.detail.c_str()); }

// Walk a player at `speed` u/s for `seconds`, one move packet every `stepMs`.
static int Walk(Engine& e, unsigned long id, unsigned& now, Vec3& pos, float actualSpeed, float serverSpeed, double seconds, unsigned stepMs, bool flying = false)
{
    int blocked = 0;
    const int steps = (int)(seconds * 1000 / stepMs);
    for (int i = 0; i < steps; ++i)
    {
        now += stepMs;
        Vec3 next(pos.x + actualSpeed * stepMs / 1000.0f, pos.y, pos.z);
        if (e.OnMove(id, now, pos, next, serverSpeed, flying) == ALLOW) pos = next; else ++blocked;
    }
    return blocked;
}

int main()
{
    Engine e;
    e.SetReporter(Report, 0);
    Config c;
    c.mode = MODE_KICK;
    e.SetConfig(c);

    // 1. Honest runner at server speed: never flagged.
    {
        unsigned now = 1000; Vec3 pos(100, 50, 100);
        EXPECT(Walk(e, 1, now, pos, 6.0f, 6.0f, 30.0, 100) == 0);
        EXPECT(e.Score(1, now) == 0);
    }
    // 2. Lag bunching: 1.5s silence then a burst of catch-up packets. Allowed.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 2, now, pos, 6.0f, 6.0f, 2.0, 100);
        now += 1500;
        Vec3 jump(pos.x + 9.0f, pos.y, pos.z);              // 1.5 s * 6 u/s
        EXPECT(e.OnMove(2, now, pos, jump, 6.0f, false) == ALLOW);
        EXPECT(e.Score(2, now) == 0);
    }
    // 3. Speed hack at 3x: blocked and scored, then kicked.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        int blocked = Walk(e, 3, now, pos, 18.0f, 6.0f, 20.0, 100);
        EXPECT(blocked > 0);
        EXPECT(e.ViolationCount(3, CHECK_SPEED) > 0);
    }
    // 4. Teleport hack: client claims a spot 500 units away.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 4, now, pos, 5.0f, 6.0f, 1.0, 100);
        now += 100;
        EXPECT(e.OnMove(4, now, pos, Vec3(500, 0, 500), 6.0f, false) != ALLOW);
        EXPECT(e.ViolationCount(4, CHECK_TELEPORT) == 1);
    }
    // 5. Server-side teleport (GM summon, revival): baseline resets, no flag.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 5, now, pos, 5.0f, 6.0f, 1.0, 100);
        Vec3 newServer(3000, 80, 3000);
        now += 100;
        EXPECT(e.OnMove(5, now, newServer, Vec3(3000.5f, 80, 3000), 6.0f, false) == ALLOW);
        EXPECT(e.Score(5, now) == 0);
    }
    // 6. Flying uses the fly cap, so fast broom flight is fine.
    {
        unsigned now = 1000; Vec3 pos(0, 200, 0);
        EXPECT(Walk(e, 6, now, pos, 40.0f, 6.0f, 10.0, 100, true) == 0);
    }
    // 7. Packet flood: 1000 packets in one second. Scored once per window.
    {
        unsigned now = 1000; int blocked = 0;
        for (int i = 0; i < 1000; ++i) if (e.OnPacket(7, now, false, false) != ALLOW) ++blocked;
        EXPECT(blocked == 800);
        EXPECT(e.ViolationCount(7, CHECK_PACKET_FLOOD) == 1);
        now += 1000;
        EXPECT(e.OnPacket(7, now, false, false) == ALLOW);   // new window
    }
    // 8. Attack speed: 15 per second allowed, the 16th blocked.
    {
        unsigned now = 1000; int blocked = 0;
        for (int i = 0; i < 16; ++i) if (e.OnPacket(8, now + i * 10, false, true) != ALLOW) ++blocked;
        EXPECT(blocked == 1);
    }
    // 9. Attack range.
    {
        EXPECT(e.OnAttack(9, 1000, Vec3(0, 0, 0), Vec3(3, 0, 0), false) == ALLOW);
        EXPECT(e.OnAttack(9, 1000, Vec3(0, 0, 0), Vec3(100, 0, 0), false) != ALLOW);
        EXPECT(e.OnAttack(9, 1000, Vec3(0, 0, 0), Vec3(30, 0, 0), true) == ALLOW);
        EXPECT(e.OnAttack(9, 1000, Vec3(0, 0, 0), Vec3(20, 0, 0), false, 10.0f) == ALLOW);  // big boss
    }
    // 10. Kick after repeated teleports; score decays for honest players.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        int kickedAt = 0;
        for (int i = 1; i <= 6 && !kickedAt; ++i) { now += 1000; if (e.OnMove(10, now, pos, Vec3(900, 0, 900), 6.0f, false) == KICK) kickedAt = i; }
        EXPECT(kickedAt == 5);                                // 5 x 25 minus decay
        now += 1000;
        EXPECT(e.OnMove(10, now, pos, Vec3(900, 0, 900), 6.0f, false) == BLOCK);   // kick is sent once
        EXPECT(e.Score(10, now) >= 96);
        EXPECT(e.Score(10, now + 200000) == 0);
    }
    // 11. Log-only mode never blocks.
    {
        Config lc; lc.mode = MODE_LOG; e.SetConfig(lc);
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        EXPECT(e.OnMove(11, now, pos, Vec3(1, 0, 0), 6.0f, false) == ALLOW);
        EXPECT(e.OnMove(11, now + 100, pos, Vec3(900, 0, 900), 6.0f, false) == ALLOW);
        EXPECT(e.ViolationCount(11, CHECK_TELEPORT) == 1);
        e.SetConfig(c);
    }
    // 12. GetTickCount wraparound.
    {
        unsigned now = 0xFFFFFF00u; Vec3 pos(0, 0, 0);
        EXPECT(Walk(e, 12, now, pos, 6.0f, 6.0f, 2.0, 100) == 0);
    }
    // 13. NaN position is rejected.
    {
        float nan = std::sqrt(-1.0f);
        EXPECT(e.OnMove(13, 1000, Vec3(0, 0, 0), Vec3(nan, 0, 0), 6.0f, false) != ALLOW);
    }
    // ---- Server-authorized movement (review of the 2026-12-05 Watch-mode log) ----
    // 14. The logged case: an idle player summoned 45 units (below TeleportDistance)
    //     with the AddSetPos hook. A stale in-flight packet from the old spot is
    //     dropped, the new spot is accepted, nothing is scored.
    {
        unsigned now = 1000; Vec3 pos(100, 50, 100);
        Walk(e, 14, now, pos, 5.0f, 9.0f, 1.0, 100);
        now += 3000;                                            // idle: full allowance (24 units at 9 u/s)
        Vec3 summoned(pos.x + 45.0f, pos.y + 5.0f, pos.z);
        e.ServerMoved(14, now, summoned, 0);
        now += 50;
        EXPECT(e.OnMove(14, now, summoned, pos, 9.0f, false) == DROP);           // sent before the summon
        now += 100;
        EXPECT(e.OnMove(14, now, summoned, summoned, 9.0f, false) == ALLOW);
        Vec3 p2 = summoned;
        EXPECT(Walk(e, 14, now, p2, 6.0f, 9.0f, 3.0, 100) == 0);
        EXPECT(e.ViolationCount(14, CHECK_SPEED) == 0 && e.Score(14, now) == 0);
    }
    // 15. Same summon on a path without the hook: flagged once, then the baseline
    //     follows the server position, so the player is not flagged on every packet
    //     (the old engine kept the pre-summon baseline: 8 -> 20 in three seconds).
    {
        unsigned now = 1000; Vec3 pos(100, 50, 100);
        Walk(e, 15, now, pos, 5.0f, 9.0f, 1.0, 100);
        now += 3000;
        Vec3 summoned(pos.x + 45.0f, pos.y + 5.0f, pos.z);
        now += 100;
        EXPECT(e.OnMove(15, now, summoned, summoned, 9.0f, false) == BLOCK);
        Vec3 p2 = summoned;
        EXPECT(Walk(e, 15, now, p2, 6.0f, 9.0f, 3.0, 100) == 0);
        EXPECT(e.ViolationCount(15, CHECK_SPEED) == 1);
    }
    // 16. Long GM teleport (> TeleportDistance): stale packets near the old spot are
    //     dropped instead of scoring Teleport (25 points each).
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 16, now, pos, 5.0f, 6.0f, 1.0, 100);
        Vec3 far(2000, 40, 2000);
        e.ServerMoved(16, now, far, 0);
        for (int i = 0; i < 3; ++i) { now += 60; EXPECT(e.OnMove(16, now, far, Vec3(pos.x + 0.3f * i, 0, 0), 6.0f, false) == DROP); }
        now += 100;
        EXPECT(e.OnMove(16, now, far, Vec3(2000.5f, 40, 2000), 6.0f, false) == ALLOW);
        EXPECT(e.ViolationCount(16, CHECK_TELEPORT) == 0 && e.Score(16, now) == 0);
    }
    // 17. Map change: world key changes, stale old-map packets dropped, no hook needed.
    {
        unsigned now = 1000; Vec3 pos(500, 0, 500);
        for (int i = 0; i < 10; ++i) { now += 100; Vec3 n(pos.x + 0.5f, 0, pos.z); if (e.OnMove(17, now, pos, n, 6.0f, false, 1) == ALLOW) pos = n; }
        Vec3 town(6968, 100, 3328);
        now += 80;
        EXPECT(e.OnMove(17, now, town, Vec3(pos.x + 0.5f, 0, pos.z), 6.0f, false, 2) == DROP);
        now += 100;
        EXPECT(e.OnMove(17, now, town, Vec3(6968.4f, 100, 3328), 6.0f, false, 2) == ALLOW);
        EXPECT(e.Score(17, now) == 0);
    }
    // 18. Grace cannot be abused: during it, a far position is dropped (never applied
    //     in block modes) and the same claim after grace is flagged. Speed hacking
    //     right after a summon is still caught. Anti-cheat snap-backs open no grace.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 18, now, pos, 5.0f, 6.0f, 1.0, 100);
        Vec3 summoned(40, 0, 0);
        e.ServerMoved(18, now, summoned, 0);
        now += 100;
        EXPECT(e.OnMove(18, now, summoned, Vec3(300, 0, 0), 6.0f, false) == DROP);
        now += 2500;                                             // grace over
        EXPECT(e.OnMove(18, now, summoned, Vec3(300, 0, 0), 6.0f, false) == BLOCK);
        Vec3 p2 = summoned;
        EXPECT(Walk(e, 18, now, p2, 30.0f, 6.0f, 3.0, 100) > 0);  // 5x speed after the summon
        e.ServerMoved(18, now, p2, 0, false);                    // snap-back: no grace
        now += 100;
        EXPECT(e.OnMove(18, now, p2, Vec3(p2.x + 200, 0, 0), 6.0f, false) != DROP);
    }
    // 19. Landing from flight: the last segment was flown at fly speed and is judged
    //     at that speed, not at walking speed.
    {
        unsigned now = 1000; Vec3 pos(0, 200, 0);
        EXPECT(Walk(e, 19, now, pos, 40.0f, 6.0f, 2.0, 100, true) == 0);
        now += 1000;
        Vec3 landed(pos.x + 40.0f, pos.y - 20.0f, pos.z);       // 1 s of flight, now on the ground
        EXPECT(e.OnMove(19, now, pos, landed, 6.0f, false) == ALLOW);
    }
    // 20. A speed buff expiring mid-run: the interval is judged at the buffed speed.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        EXPECT(Walk(e, 20, now, pos, 12.0f, 12.0f, 3.0, 100) == 0);
        now += 1500;
        EXPECT(e.OnMove(20, now, pos, Vec3(pos.x + 18.0f, 0, 0), 6.0f, false) == ALLOW);
    }
    // 21. Reconnecting does not clear a suspicion score.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        for (int i = 0; i < 2; ++i) { now += 1000; e.OnMove(21, now, pos, Vec3(900, 0, 900), 6.0f, false); }
        const int before = e.Score(21, now);
        EXPECT(before >= 45);
        e.Remove(21, now);
        now += 10000;
        e.OnPacket(21, now, false, false);
        const int after = e.Score(21, now);
        EXPECT(after >= before - 11 && after <= before - 9);
    }
    // 22. Watch mode with the server applying every allowed position (as the
    //     WorldServer does): summon, stale packets, catch-up. Nothing is scored.
    {
        Config lc; lc.mode = MODE_LOG; e.SetConfig(lc);
        unsigned now = 1000; Vec3 server(100, 50, 100);
        for (int i = 0; i < 10; ++i) { now += 100; Vec3 n(server.x + 0.5f, 50, 100); if (e.OnMove(22, now, server, n, 9.0f, false) == ALLOW) server = n; }
        Vec3 old = server; Vec3 summoned(server.x + 45, 55, 100);
        server = summoned; e.ServerMoved(22, now, summoned, 0);
        now += 40;  if (e.OnMove(22, now, server, old, 9.0f, false) != BLOCK) server = old;         // stale: Watch lets it through
        now += 60;  if (e.OnMove(22, now, server, summoned, 9.0f, false) != BLOCK) server = summoned;
        for (int i = 0; i < 20; ++i) { now += 100; Vec3 n(server.x + 0.6f, 55, 100); if (e.OnMove(22, now, server, n, 9.0f, false) != BLOCK) server = n; }
        EXPECT(e.ViolationCount(22, CHECK_SPEED) == 0 && e.ViolationCount(22, CHECK_TELEPORT) == 0);
        e.SetConfig(c);
    }

    // 23. An attack request in flight during a summon is not scored as AttackRange;
    //     a far attack after the grace period still is.
    {
        unsigned now = 1000; Vec3 pos(0, 0, 0);
        Walk(e, 23, now, pos, 5.0f, 6.0f, 1.0, 100);
        Vec3 summoned(50, 0, 0), monster(pos.x + 5, 0, 0);
        e.ServerMoved(23, now, summoned, 0);
        EXPECT(e.OnAttack(23, now + 30, summoned, monster, false) == DROP);
        EXPECT(e.OnAttack(23, now + 3000, summoned, monster, false) != ALLOW && e.ViolationCount(23, CHECK_ATTACK_RANGE) == 1);
    }

    // 24. Findings from outside the movement checks (heartbeat, integrity) score and log.
    {
        const int before = g_reports;
        EXPECT(e.Report(24, 1000, CHECK_HEARTBEAT, "no answer to challenge 1") == BLOCK);
        EXPECT(e.Report(24, 3000, CHECK_INTEGRITY, "foreign module inject.dll") == BLOCK);
        EXPECT(e.ViolationCount(24, CHECK_HEARTBEAT) == 1 && e.ViolationCount(24, CHECK_INTEGRITY) == 1);
        EXPECT(e.Score(24, 3000) >= 22 && g_reports == before + 2);
        EXPECT(std::string(CheckName(CHECK_HEARTBEAT)) == "Heartbeat" && std::string(CheckName(CHECK_INTEGRITY)) == "Integrity");
    }

    e.Remove(1);
    EXPECT(e.Score(1, 5000) == 0);

    std::printf("%d passed, %d failed, %d reports\n", g_pass, g_fail, g_reports);
    return g_fail ? 1 : 0;
}
