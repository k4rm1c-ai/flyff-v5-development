// Standalone Windows tests for Neuz/AntiCheatClient.cpp.
// Build: cl /EHsc /W4 /I..\_Common AntiCheatClientTest.cpp ..\Neuz\AntiCheatClient.cpp
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../Neuz/AntiCheatClient.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <atomic>
#include <thread>

using namespace FlyffAntiCheat;

static int g_pass = 0, g_fail = 0;
#define EXPECT(cond, ...) do { if (cond) ++g_pass; else { ++g_fail; std::printf("FAIL line %d: %s  ", __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::string TempDir(const char* leaf)
{
    char t[MAX_PATH]; GetTempPathA(MAX_PATH, t);
    std::string d = std::string(t) + leaf;
    CreateDirectoryA(d.c_str(), nullptr);
    return d;
}

static bool WriteFileBytes(const std::string& path, const std::string& data)
{
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f) return false;
    const bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
    fclose(f);
    return ok;
}

static bool FileSha(const std::string& path, uint8_t out[32])
{
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f) return false;
    Sha256 s; std::vector<uint8_t> b(1 << 16); size_t n;
    while ((n = fread(b.data(), 1, b.size(), f)) > 0) s.Update(b.data(), n);
    fclose(f); s.Final(out);
    return true;
}

// Expected dataHash, computed from the documented formula.
static std::string ExpectedData(const std::string& dir, std::vector<std::string> names)
{
    for (auto& n : names) for (auto& c : n) c = (char)tolower((unsigned char)c);
    std::sort(names.begin(), names.end());
    Sha256 t;
    for (auto& n : names) {
        uint8_t h[32] = {};
        FileSha(dir + "\\" + n, h);
        t.Update(n.data(), n.size()); const uint8_t z = 0; t.Update(&z, 1); t.Update(h, 32);
    }
    uint8_t o[32]; t.Final(o);
    return Hex(o, 32);
}

static bool WaitHashed(ClientIntegrity& ci, DWORD ms)
{
    const DWORD t0 = GetTickCount();
    while (!ci.HashingDone() && GetTickCount() - t0 < ms) Sleep(10);
    return ci.HashingDone();
}

static std::string CertutilSha256(const std::string& path)
{
    std::string cmd = "certutil -hashfile \"" + path + "\" SHA256 2>nul";
    FILE* p = _popen(cmd.c_str(), "r");
    if (!p) return "";
    char line[512]; std::string out;
    int i = 0;
    while (fgets(line, sizeof(line), p)) {
        if (++i == 2) { for (char* c = line; *c; ++c) if (isxdigit((unsigned char)*c)) out += (char)tolower((unsigned char)*c); }
    }
    _pclose(p);
    return out;
}

int main()
{
    std::printf("AntiCheatClient tests (%d-bit)\n", (int)(sizeof(void*) * 8));
    const std::string dir = TempDir("acp2-client-data");
    WriteFileBytes(dir + "\\propItem.txt", "item table v1\r\n");
    WriteFileBytes(dir + "\\defineItem.h", "#define II_TEST 1\r\n");
    {   // 50 MB file to prove Start() does not block
        std::string big(50u << 20, 'x');
        WriteFileBytes(dir + "\\big.dat", big);
    }
    const std::vector<std::string> files = { "propItem.txt", "defineItem.h", "big.dat" };

    uint8_t key[kKeyBytes];
    for (size_t i = 0; i < kKeyBytes; ++i) key[i] = (uint8_t)(i * 7 + 3);
    Challenge c; c.seq = 41; for (size_t i = 0; i < kNonceBytes; ++i) c.nonce[i] = (uint8_t)(0xA0 + i);

    ClientIntegrity ci;
    Report r; uint8_t mac[kMacBytes];
    EXPECT(!ci.Answer(c, &r, mac), "answer before a key");

    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    ci.Start(dir.c_str(), &files);
    QueryPerformanceCounter(&t1);
    const double startMs = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
    EXPECT(startMs < 50.0, "Start took %.1f ms", startMs);

    ci.OnSessionKey(key);
    EXPECT(ci.Answer(c, &r, mac), "answer after key");
    if (!ci.HashingDone()) {
        EXPECT(Hex(r.exeHash, 32) == std::string(64, '0'), "zero exe hash while hashing");
        std::printf("  (answered while hashing: hashes zero)\n");
    }
    EXPECT(WaitHashed(ci, 60000), "hashing finished");

    // exe hash vs an independent computation and certutil
    char exe[MAX_PATH]; GetModuleFileNameA(nullptr, exe, MAX_PATH);
    uint8_t mine[32]; FileSha(exe, mine);
    EXPECT(ci.Answer(c, &r, mac), "answer");
    EXPECT(Hex(r.exeHash, 32) == Hex(mine, 32), "exe hash %s vs %s", Hex(r.exeHash, 32).c_str(), Hex(mine, 32).c_str());
    const std::string cu = CertutilSha256(exe);
    std::printf("  certutil SHA256 %s %s\n", cu.c_str(), cu == Hex(mine, 32) ? "(matches)" : "(MISMATCH)");
    EXPECT(cu.empty() || cu == Hex(mine, 32), "certutil cross-check");

    // data hash
    const std::string want = ExpectedData(dir, files);
    EXPECT(Hex(r.dataHash, 32) == want, "data hash %s vs %s", Hex(r.dataHash, 32).c_str(), want.c_str());
    EXPECT(ci.DataFiles().size() == 3, "3 data files");

    // MAC verifies as the server computes it; seq echoed; version
    uint8_t check[kMacBytes]; ComputeMac(key, c, r, check);
    EXPECT(SameBytes(check, mac, kMacBytes), "MAC verifies");
    EXPECT(r.seq == 41 && r.version == kProtocolVersion, "seq/version");
    Challenge other = c; other.nonce[0] ^= 1;
    ComputeMac(key, other, r, check);
    EXPECT(!SameBytes(check, mac, kMacBytes), "MAC bound to the nonce");

    // clocks advance with real time
    Report r1, r2; uint8_t mac1[kMacBytes], mac2[kMacBytes];
    ci.Answer(c, &r1, mac1);
    Sleep(500);
    EXPECT(ci.Answer(c, &r2, mac2), "answer 2");
    const uint32_t dt = r2.tickMs - r1.tickMs, dp = r2.perfMs - r1.perfMs;
    EXPECT(dt >= 400 && dt <= 1200, "tickMs advanced %u", dt);
    EXPECT(dp >= 450 && dp <= 1200, "perfMs advanced %u", dp);
    EXPECT(r2.debugger == 0, "no debugger (bits %u)", (unsigned)r2.debugger);
    const uint16_t foreignBefore = r2.foreignModules;

    // a DLL loaded from outside the exe and Windows folders is reported by name
    char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH);
    const std::string fdir = TempDir("acp2-foreign");
    const std::string fdll = fdir + "\\acqa_foreign_test.dll";
    CopyFileA((std::string(sys) + "\\dbghelp.dll").c_str(), fdll.c_str(), FALSE);
    HMODULE hm = LoadLibraryA(fdll.c_str());
    EXPECT(hm != nullptr, "foreign dll loaded (err %lu)", GetLastError());
    Report r3; uint8_t mac3[kMacBytes];
    ci.Answer(c, &r3, mac3);
    EXPECT(r3.foreignModules == foreignBefore, "module scan cached (%u)", (unsigned)r3.foreignModules);
    ci.RescanModules();
    ci.Answer(c, &r3, mac3);
    bool named = false;
    for (auto& n : r3.foreignNames) if (_stricmp(n.c_str(), "acqa_foreign_test.dll") == 0) named = true;
    EXPECT(r3.foreignModules == foreignBefore + 1 && named, "foreign module reported (%u, first %s)",
           (unsigned)r3.foreignModules, r3.foreignNames.empty() ? "-" : r3.foreignNames[0].c_str());
    ComputeMac(key, c, r3, check);
    EXPECT(SameBytes(check, mac3, kMacBytes), "MAC covers foreign names");
    if (hm) FreeLibrary(hm);

    // data hash changes when a listed file changes
    WriteFileBytes(dir + "\\propItem.txt", "item table v2 (edited)\r\n");
    {
        ClientIntegrity c2;
        c2.Start(dir.c_str(), &files);
        c2.OnSessionKey(key);
        EXPECT(WaitHashed(c2, 60000), "hashing 2");
        Report rr; uint8_t mm[kMacBytes]; c2.Answer(c, &rr, mm);
        EXPECT(Hex(rr.dataHash, 32) != Hex(r.dataHash, 32), "edited data detected");
        EXPECT(Hex(rr.dataHash, 32) == ExpectedData(dir, files), "edited data hash formula");
    }

    // default patterns pick the right files and skip client-written ones
    {
        const std::string d2 = TempDir("acp2-client-defaults");
        const char* keep[] = { "propItem.txt", "propMover.txt", "textClient.inc", "defineItem.h", "Masquerade.prj", "propObj.csv", "textEmotion.txt", "school.txt" };
        const char* skip[] = { "error.txt", "connect.txt", "DisconnectLog.txt", "neuz.ini", "regInfo.dat", "Neuz.log", "credit.txt" };
        for (auto n : keep) WriteFileBytes(d2 + "\\" + n, n);
        for (auto n : skip) WriteFileBytes(d2 + "\\" + n, n);
        ClientIntegrity c3;
        c3.Start(d2.c_str());
        EXPECT(WaitHashed(c3, 60000), "hashing 3");
        const auto used = c3.DataFiles();
        EXPECT(used.size() == sizeof(keep) / sizeof(keep[0]), "default list size %u", (unsigned)used.size());
        for (auto n : skip) {
            std::string l(n); for (auto& ch : l) ch = (char)tolower((unsigned char)ch);
            EXPECT(std::find(used.begin(), used.end(), l) == used.end(), "client-written file %s skipped", n);
        }
    }

    // concurrent answers are safe and all verify
    {
        std::atomic<int> bad(0);
        auto work = [&]() {
            for (int i = 0; i < 500; ++i) {
                Challenge cc = c; cc.seq = (uint32_t)i;
                Report rr; uint8_t mm[kMacBytes], vv[kMacBytes];
                if (!ci.Answer(cc, &rr, mm)) { ++bad; continue; }
                ComputeMac(key, cc, rr, vv);
                if (!SameBytes(mm, vv, kMacBytes) || rr.seq != (uint32_t)i) ++bad;
                if (i % 100 == 0) ci.RescanModules();
            }
        };
        std::thread a(work), b(work), d(work), e(work);
        a.join(); b.join(); d.join(); e.join();
        EXPECT(bad.load() == 0, "%d bad concurrent answers", bad.load());
    }

    DeleteFileA((dir + "\\big.dat").c_str());
    std::printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
