// Standalone tests for WorldServer/AntiCheatHeartbeat.h (anti-cheat phase 2).
// Build: cl /EHsc /W4 /I..\WorldServer AntiCheatHeartbeatTest.cpp   (or g++ -std=c++11 -I../WorldServer)
#include "AntiCheatHeartbeat.h"
#include <cstdio>

using namespace FlyffAntiCheat;

static int g_fail = 0, g_pass = 0;
#define EXPECT(cond) do { if (cond) ++g_pass; else { ++g_fail; std::printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

static unsigned g_seed = 12345;
static void Rng(uint8_t* p, size_t n) { for (size_t i = 0; i < n; ++i) { g_seed = g_seed * 1103515245u + 12345u; p[i] = (uint8_t)(g_seed >> 16); } }

static bool Has(const std::vector<Finding>& f, Finding::Kind k) { for (size_t i = 0; i < f.size(); ++i) if (f[i].kind == k) return true; return false; }

// A simulated client: real key, real MAC, clocks running at `rate` x server time.
struct Client {
    uint8_t key[kKeyBytes];
    unsigned start;
    double rate;
    uint8_t exe[kHashBytes], data[kHashBytes];
    uint8_t debugger;
    std::vector<std::string> foreign;
    Client() : start(0), rate(1.0), debugger(0) { std::memset(exe, 0x11, sizeof(exe)); std::memset(data, 0x22, sizeof(data)); }
    void Answer(const Challenge& c, unsigned now, Report* r, uint8_t mac[kMacBytes]) const
    {
        r->seq = c.seq;
        std::memcpy(r->exeHash, exe, kHashBytes);
        std::memcpy(r->dataHash, data, kHashBytes);
        r->tickMs = (unsigned)((double)(unsigned)(now - start) * rate);
        r->perfMs = r->tickMs;
        r->debugger = debugger;
        r->foreignModules = (uint16_t)foreign.size();
        r->foreignNames = foreign;
        ComputeMac(key, c, *r, mac);
    }
};

// Runs a session for `seconds`, answering every challenge `lagMs` later.
// Returns every finding.
static std::vector<Finding> Run(Heartbeat& h, unsigned long id, Client& cl, unsigned& now, unsigned seconds, unsigned lagMs = 200)
{
    std::vector<Finding> all;
    const unsigned end = now + seconds * 1000;
    while ((int)(end - now) > 0) {
        Challenge c;
        std::vector<Finding> f;
        if (h.Poll(id, now, &c, &f)) {
            Report r; uint8_t mac[kMacBytes];
            cl.Answer(c, now + lagMs, &r, mac);
            std::vector<Finding> g = h.OnResponse(id, now + lagMs, r, mac);
            all.insert(all.end(), g.begin(), g.end());
        }
        all.insert(all.end(), f.begin(), f.end());
        now += 1000;
    }
    return all;
}

static Client Join(Heartbeat& h, unsigned long id, unsigned now)
{
    Client cl;
    h.StartSession(id, now, cl.key);
    cl.start = now;
    return cl;
}

int main()
{
    Heartbeat h(Rng);
    HeartbeatConfig cfg;
    h.SetConfig(cfg);

    // 1. Honest client: 10 minutes, never flagged; about 20 challenges answered.
    {
        unsigned now = 1000; Client cl = Join(h, 1, now);
        std::vector<Finding> f = Run(h, 1, cl, now, 600);
        EXPECT(f.empty());
        EXPECT(h.LastExeHash(1) == std::string(64, '1'));
    }
    // 2. No answer: MissingResponse once the deadline passes.
    {
        unsigned now = 1000; Client cl = Join(h, 2, now);
        Challenge c; std::vector<Finding> f;
        now += cfg.firstChallengeMs;
        EXPECT(h.Poll(2, now, &c, &f) && c.seq == 1);
        now += cfg.timeoutMs - 1000; EXPECT(!h.Poll(2, now, &c, &f) && f.empty());
        now += 2000; h.Poll(2, now, &c, &f);
        EXPECT(Has(f, Finding::MissingResponse));
    }
    // 3. Bad MAC (wrong key): reported, and it does not count as an answer.
    {
        unsigned now = 1000; Client cl = Join(h, 3, now);
        cl.key[0] ^= 1;
        Challenge c; std::vector<Finding> f;
        now += cfg.firstChallengeMs; h.Poll(3, now, &c, &f);
        Report r; uint8_t mac[kMacBytes]; cl.Answer(c, now + 100, &r, mac);
        EXPECT(Has(h.OnResponse(3, now + 100, r, mac), Finding::BadMac));
        now += cfg.timeoutMs + 1000; f.clear(); h.Poll(3, now, &c, &f);
        EXPECT(Has(f, Finding::MissingResponse));
    }
    // 4. Replay and wrong sequence number.
    {
        unsigned now = 1000; Client cl = Join(h, 4, now);
        Challenge c; std::vector<Finding> f;
        now += cfg.firstChallengeMs; h.Poll(4, now, &c, &f);
        Report r; uint8_t mac[kMacBytes]; cl.Answer(c, now + 100, &r, mac);
        EXPECT(h.OnResponse(4, now + 100, r, mac).empty());
        EXPECT(Has(h.OnResponse(4, now + 200, r, mac), Finding::UnexpectedResponse));     // replay
        now += cfg.intervalMs; h.Poll(4, now, &c, &f);
        Report r2 = r; r2.seq = c.seq + 5; uint8_t mac2[kMacBytes]; ComputeMac(cl.key, c, r2, mac2);
        EXPECT(Has(h.OnResponse(4, now + 100, r2, mac2), Finding::UnexpectedResponse));   // wrong seq
    }
    // 5. Unknown exe with an allow-list; accepted when the list is empty (case 1).
    {
        HeartbeatConfig c2 = cfg; c2.allowedExeHashes.push_back(std::string(64, 'a')); h.SetConfig(c2);
        unsigned now = 1000; Client cl = Join(h, 5, now);
        std::vector<Finding> f = Run(h, 5, cl, now, 40);
        EXPECT(Has(f, Finding::UnknownExe));
        std::memset(cl.exe, 0xaa, kHashBytes);
        EXPECT(!Has(Run(h, 5, cl, now, 60), Finding::UnknownExe));
        h.SetConfig(cfg);
    }
    // 6. All-zero hashes (client still hashing): never UnknownExe/DataMismatch at
    //    first, even with allow-lists; reported once after the 2-minute grace.
    {
        HeartbeatConfig c2 = cfg; c2.allowedExeHashes.push_back(std::string(64, 'a')); c2.allowedDataHashes.push_back(std::string(64, 'b')); h.SetConfig(c2);
        unsigned now = 1000; Client cl = Join(h, 6, now);
        std::memset(cl.exe, 0, kHashBytes); std::memset(cl.data, 0, kHashBytes);
        std::vector<Finding> f = Run(h, 6, cl, now, 100);
        EXPECT(!Has(f, Finding::UnknownExe) && !Has(f, Finding::DataMismatch));
        f = Run(h, 6, cl, now, 120);
        int n = 0; for (size_t i = 0; i < f.size(); ++i) if (f[i].kind == Finding::UnknownExe) ++n;
        EXPECT(n == 1);
        h.SetConfig(cfg);
    }
    // 7. Data mismatch.
    {
        HeartbeatConfig c2 = cfg; c2.allowedDataHashes.push_back(std::string(64, 'b')); h.SetConfig(c2);
        unsigned now = 1000; Client cl = Join(h, 7, now);
        EXPECT(Has(Run(h, 7, cl, now, 40), Finding::DataMismatch));
        h.SetConfig(cfg);
    }
    // 8. Speed-hack tool: clocks at 1.5x. Flagged only once the window has passed, and once.
    {
        unsigned now = 1000; Client cl = Join(h, 8, now); cl.rate = 1.5;
        std::vector<Finding> early = Run(h, 8, cl, now, 50);     // first answer at 10 s, second at 40 s: 30 s window
        EXPECT(!Has(early, Finding::ClockDrift));
        std::vector<Finding> late = Run(h, 8, cl, now, 120);
        int n = 0; for (size_t i = 0; i < late.size(); ++i) if (late[i].kind == Finding::ClockDrift) ++n;
        EXPECT(n == 1);
    }
    // 9. 3% clock difference plus answer-time jitter: not flagged.
    {
        unsigned now = 1000; Client cl = Join(h, 9, now); cl.rate = 1.03;
        std::vector<Finding> f;
        const unsigned end = now + 600000;
        unsigned k = 0;
        while ((int)(end - now) > 0) {
            Challenge c; std::vector<Finding> p;
            if (h.Poll(9, now, &c, &p)) {
                const unsigned lag = 50 + (k++ * 977) % 1500;     // 50..1550 ms
                Report r; uint8_t mac[kMacBytes]; cl.Answer(c, now + lag, &r, mac);
                std::vector<Finding> g = h.OnResponse(9, now + lag, r, mac); f.insert(f.end(), g.begin(), g.end());
            }
            f.insert(f.end(), p.begin(), p.end());
            now += 1000;
        }
        EXPECT(f.empty());
    }
    // 10. Debugger and foreign modules.
    {
        unsigned now = 1000; Client cl = Join(h, 10, now); cl.debugger = 3; cl.foreign.push_back("inject.dll");
        std::vector<Finding> f = Run(h, 10, cl, now, 40);
        EXPECT(Has(f, Finding::Debugger) && Has(f, Finding::ForeignModules));
        bool named = false; for (size_t i = 0; i < f.size(); ++i) if (f[i].kind == Finding::ForeignModules && f[i].detail.find("inject.dll") != std::string::npos) named = true;
        EXPECT(named);
        HeartbeatConfig c2 = cfg; c2.flagDebugger = false; c2.maxForeignModules = 1; h.SetConfig(c2);
        EXPECT(Run(h, 10, cl, now, 40).empty());
        h.SetConfig(cfg);
    }
    // 11. GetTickCount wraparound in the middle of a session.
    {
        unsigned now = 0xFFFF0000u; Client cl = Join(h, 11, now);
        EXPECT(Run(h, 11, cl, now, 300).empty());
    }
    // 12. EndSession clears state: no challenges, answers are unexpected.
    {
        unsigned now = 1000; Client cl = Join(h, 12, now);
        Challenge c; std::vector<Finding> f;
        now += cfg.firstChallengeMs; h.Poll(12, now, &c, &f);
        h.EndSession(12);
        EXPECT(!h.HasSession(12) && h.LastExeHash(12).empty());
        EXPECT(!h.Poll(12, now + 60000, &c, &f) && f.empty());
        Report r; uint8_t mac[kMacBytes]; cl.Answer(c, now, &r, mac);
        EXPECT(Has(h.OnResponse(12, now, r, mac), Finding::UnexpectedResponse));
    }
    // 13. API used by the WorldServer glue: Heartbeat::Config, SetRng, restart, unknown ids.
    {
        Heartbeat h2; h2.SetRng(Rng);
        Heartbeat::Config c2 = h2.GetConfig(); c2.intervalMs = 5000; h2.SetConfig(c2);
        EXPECT(h2.GetConfig().intervalMs == 5000 && h2.GetConfig().timeoutMs == 20000 && h2.GetConfig().maxClockRatio == 1.10);
        unsigned now = 1000; Client cl = Join(h2, 30, now);
        Challenge c; std::vector<Finding> f;
        EXPECT(h2.Poll(30, now + c2.firstChallengeMs, &c, &f) && c.seq == 1);
        uint8_t k2[kKeyBytes]; h2.StartSession(30, now + 20000, k2);                    // restart
        EXPECT(!SameBytes(k2, cl.key, kKeyBytes));
        EXPECT(!h2.Poll(30, now + 20000 + c2.firstChallengeMs - 1, &c, &f));            // fresh schedule
        EXPECT(h2.Poll(30, now + 20000 + c2.firstChallengeMs, &c, &f) && c.seq == 1);
        EXPECT(!h2.Poll(999, now, &c, &f) && f.empty());
        Report r; uint8_t mac[kMacBytes] = {};
        std::vector<Finding> u = h2.OnResponse(999, now, r, mac);
        EXPECT(u.size() == 1 && u[0].kind == Finding::UnexpectedResponse);
    }
    // 14. Session keys are random per session.
    {
        uint8_t a[kKeyBytes], b[kKeyBytes];
        h.StartSession(13, 1000, a); h.StartSession(14, 1000, b);
        EXPECT(!SameBytes(a, b, kKeyBytes));
    }

    std::printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
