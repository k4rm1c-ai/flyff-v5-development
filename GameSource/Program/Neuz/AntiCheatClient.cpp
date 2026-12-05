// See AntiCheatClient.h.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include "AntiCheatClient.h"
#include <algorithm>
#include <cctype>
#include <cwctype>

namespace FlyffAntiCheat {
namespace {

const unsigned long kModuleCacheMs = 10000;

std::string Lower(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

std::wstring LowerW(std::wstring s)
{
    for (wchar_t& c : s) c = (wchar_t)std::towlower(c);
    return s;
}

std::string DirOf(const std::string& path)
{
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? std::string(".") : path.substr(0, slash);
}

std::wstring DirOfW(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring(L".") : path.substr(0, slash);
}

// Normalised, lower-case folder with a trailing backslash, for prefix tests.
std::wstring FolderKey(std::wstring dir)
{
    for (wchar_t& c : dir) if (c == L'/') c = L'\\';
    wchar_t full[MAX_PATH * 2];
    const DWORD n = GetFullPathNameW(dir.c_str(), MAX_PATH * 2, full, nullptr);
    if (n && n < MAX_PATH * 2) dir = full;
    dir = LowerW(dir);
    if (dir.empty() || dir.back() != L'\\') dir += L'\\';
    return dir;
}

bool Under(const std::wstring& pathLower, const std::wstring& folderKey)
{
    return !folderKey.empty() && pathLower.compare(0, folderKey.size(), folderKey) == 0;
}

std::string Utf8(const std::wstring& w)
{
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

// SHA-256 of a file. False if it cannot be opened or read.
bool HashFile(const std::string& path, uint8_t out[kHashBytes])
{
    HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    Sha256 s;
    std::vector<uint8_t> buf(1 << 20);
    bool ok = true;
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(h, buf.data(), (DWORD)buf.size(), &got, nullptr)) { ok = false; break; }
        if (!got) break;
        s.Update(buf.data(), got);
    }
    CloseHandle(h);
    if (ok) s.Final(out);
    return ok;
}

} // namespace

ClientIntegrity::ClientIntegrity()
    : started_(false), hashed_(false), haveKey_(false), startTick_(0), startPerf_(0), perfFreq_(1),
      moduleScanTick_(0), moduleScanValid_(false), foreignCount_(0)
{
    std::memset(exeHash_, 0, sizeof(exeHash_));
    std::memset(dataHash_, 0, sizeof(dataHash_));
    std::memset(key_, 0, sizeof(key_));
    LARGE_INTEGER f;
    if (QueryPerformanceFrequency(&f) && f.QuadPart > 0) perfFreq_ = f.QuadPart;
}

ClientIntegrity::~ClientIntegrity()
{
    if (worker_.joinable()) worker_.join();
}

std::vector<std::string> ClientIntegrity::DefaultDataPatterns()
{
    // Item, monster, skill and quest tables plus the definitions they use: the
    // files a cheater edits to change client-side data.
    static const char* const patterns[] = {
        "*.inc", "*.h", "*.prj", "*.csv", "prop*.txt", "text*.txt", "school.txt"
    };
    return std::vector<std::string>(patterns, patterns + sizeof(patterns) / sizeof(patterns[0]));
}

void ClientIntegrity::Start(const char* exeDirOverride, const std::vector<std::string>* dataFilesOverride)
{
    bool expected = false;
    if (!started_.compare_exchange_strong(expected, true)) return;
    char exe[MAX_PATH * 2] = {};
    GetModuleFileNameA(nullptr, exe, (DWORD)sizeof(exe) - 1);
    const std::string dir = exeDirOverride && *exeDirOverride ? std::string(exeDirOverride) : DirOf(exe);
    std::vector<std::string> files = dataFilesOverride ? *dataFilesOverride : DefaultDataPatterns();
    const bool explicitList = dataFilesOverride != nullptr;
    worker_ = std::thread(&ClientIntegrity::HashWorker, this, dir, files, explicitList);
}

void ClientIntegrity::HashWorker(std::string dataDir, std::vector<std::string> entries, bool explicitList)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    uint8_t exeHash[kHashBytes] = {};
    char exe[MAX_PATH * 2] = {};
    GetModuleFileNameA(nullptr, exe, (DWORD)sizeof(exe) - 1);
    HashFile(exe, exeHash);

    // Resolve the file list (explicit names, or patterns in the data folder).
    std::vector<std::string> names;
    if (explicitList) names = entries;
    else {
        for (const std::string& pattern : entries) {
            WIN32_FIND_DATAA fd;
            HANDLE f = FindFirstFileA((dataDir + "\\" + pattern).c_str(), &fd);
            if (f == INVALID_HANDLE_VALUE) continue;
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) names.push_back(fd.cFileName);
            } while (FindNextFileA(f, &fd));
            FindClose(f);
        }
    }
    for (std::string& n : names) n = Lower(n);
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());

    // dataHash = SHA-256 over (name, 0, SHA-256 of the file) for each file in order;
    // a missing file contributes 32 zero bytes.
    Sha256 total;
    for (const std::string& n : names) {
        uint8_t h[kHashBytes] = {};
        HashFile(dataDir + "\\" + n, h);
        total.Update(n.data(), n.size());
        const uint8_t zero = 0;
        total.Update(&zero, 1);
        total.Update(h, kHashBytes);
    }
    uint8_t dataHash[kHashBytes];
    total.Final(dataHash);

    std::lock_guard<std::mutex> g(lock_);
    std::memcpy(exeHash_, exeHash, kHashBytes);
    std::memcpy(dataHash_, dataHash, kHashBytes);
    dataFiles_ = names;
    hashed_.store(true);
}

std::vector<std::string> ClientIntegrity::DataFiles() const
{
    std::lock_guard<std::mutex> g(lock_);
    return dataFiles_;
}

void ClientIntegrity::OnSessionKey(const uint8_t key[kKeyBytes])
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    std::lock_guard<std::mutex> g(lock_);
    std::memcpy(key_, key, kKeyBytes);
    haveKey_ = true;
    startTick_ = GetTickCount();
    startPerf_ = now.QuadPart;
}

void ClientIntegrity::RescanModules()
{
    std::lock_guard<std::mutex> g(lock_);
    moduleScanValid_ = false;
}

// Loaded modules outside the exe folder (subfolders included) and the Windows folder.
void ClientIntegrity::ScanModules(uint16_t* count, std::vector<std::string>* names)
{
    *count = 0;
    names->clear();
    wchar_t exe[MAX_PATH * 2] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH * 2 - 1);
    const std::wstring exeKey = FolderKey(DirOfW(exe));
    wchar_t win[MAX_PATH] = {};
    GetWindowsDirectoryW(win, MAX_PATH);
    const std::wstring winKey = FolderKey(win);

    HANDLE snap = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 5 && snap == INVALID_HANDLE_VALUE; ++attempt) {
        snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
        if (snap == INVALID_HANDLE_VALUE && GetLastError() != ERROR_BAD_LENGTH) break;
    }
    if (snap == INVALID_HANDLE_VALUE) return;
    MODULEENTRY32W me;
    me.dwSize = sizeof(me);
    unsigned found = 0;
    for (BOOL ok = Module32FirstW(snap, &me); ok; ok = Module32NextW(snap, &me)) {
        const std::wstring path = LowerW(me.szExePath);
        if (Under(path, exeKey) || Under(path, winKey)) continue;
        ++found;
        if (names->size() < kMaxForeignNames) {
            std::string n = Utf8(me.szModule);
            if (n.size() > kMaxNameChars) n.resize(kMaxNameChars);
            names->push_back(n);
        }
    }
    CloseHandle(snap);
    *count = (uint16_t)(found > 0xFFFF ? 0xFFFF : found);
}

bool ClientIntegrity::Answer(const Challenge& c, Report* out, uint8_t mac[kMacBytes])
{
    if (!out || !mac) return false;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const unsigned long tick = GetTickCount();

    std::unique_lock<std::mutex> g(lock_);
    if (!haveKey_) return false;
    if (!moduleScanValid_ || tick - moduleScanTick_ >= kModuleCacheMs) {
        uint16_t count = 0;
        std::vector<std::string> names;
        g.unlock();                                 // the snapshot can take a few ms
        ScanModules(&count, &names);
        g.lock();
        foreignCount_ = count;
        foreignNames_ = names;
        moduleScanTick_ = tick;
        moduleScanValid_ = true;
        if (!haveKey_) return false;
    }

    Report r;
    r.version = kProtocolVersion;
    r.seq = c.seq;
    if (hashed_.load()) {
        std::memcpy(r.exeHash, exeHash_, kHashBytes);
        std::memcpy(r.dataHash, dataHash_, kHashBytes);
    }
    r.tickMs = (uint32_t)(tick - startTick_);
    r.perfMs = (uint32_t)((now.QuadPart - startPerf_) * 1000 / perfFreq_);
    BOOL remote = FALSE;
    CheckRemoteDebuggerPresent(GetCurrentProcess(), &remote);
    r.debugger = (uint8_t)((IsDebuggerPresent() ? 1 : 0) | (remote ? 2 : 0));
    r.foreignModules = foreignCount_;
    r.foreignNames = foreignNames_;
    uint8_t key[kKeyBytes];
    std::memcpy(key, key_, kKeyBytes);
    g.unlock();

    ComputeMac(key, c, r, mac);
    *out = r;
    return true;
}

} // namespace FlyffAntiCheat
