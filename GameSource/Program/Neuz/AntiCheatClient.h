#ifndef FLYFF_ANTICHEAT_CLIENT_H
#define FLYFF_ANTICHEAT_CLIENT_H

// Anti-cheat phase 2, client side: collects the integrity report the WorldServer
// asks for in each heartbeat challenge (see ../_Common/AntiCheatProtocol.h).
// The client only reports; the server decides.
//
// Win32 + standard C++ only (no game headers): compiles standalone for tests and
// in Neuz with PrecompiledHeader NotUsing, as MBCS or Unicode.
//
// Use:
//   Start()          once at startup (hashes the exe and data files on a
//                    background thread; returns immediately)
//   OnSessionKey()   when the WorldServer sends the session key (each join)
//   Answer()         for each challenge; send the Report and the MAC back

#include "../_Common/AntiCheatProtocol.h"
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace FlyffAntiCheat {

class ClientIntegrity {
public:
    ClientIntegrity();
    ~ClientIntegrity();                     // waits for the hashing thread
    ClientIntegrity(const ClientIntegrity&) = delete;
    ClientIntegrity& operator=(const ClientIntegrity&) = delete;

    // Starts hashing in the background. exeDirOverride: folder the data files are
    // taken from (default: the running exe's folder). dataFilesOverride: explicit
    // relative file names instead of the default patterns. Only the first call
    // has an effect.
    void Start(const char* exeDirOverride = nullptr, const std::vector<std::string>* dataFilesOverride = nullptr);

    // Stores the session key and restarts the session clocks (tickMs/perfMs).
    void OnSessionKey(const uint8_t key[kKeyBytes]);

    // Fills the report for `c` and its MAC. False only before a session key exists.
    // Until hashing finishes, exeHash and dataHash are all zero ("still hashing").
    bool Answer(const Challenge& c, Report* out, uint8_t mac[kMacBytes]);

    bool HashingDone() const { return hashed_.load(); }
    std::vector<std::string> DataFiles() const;   // the files in dataHash, sorted (after hashing)
    void RescanModules();                          // drop the 10 s module-scan cache

    // Default data files: patterns in the exe folder (not recursive). These are
    // the tables and definitions the client parses at startup; files the client
    // writes itself (logs, ini, connect.txt, error.txt, regInfo.dat) are excluded.
    static std::vector<std::string> DefaultDataPatterns();

private:
    void HashWorker(std::string dataDir, std::vector<std::string> files, bool explicitList);
    void ScanModules(uint16_t* count, std::vector<std::string>* names);

    mutable std::mutex lock_;
    std::thread worker_;
    std::atomic<bool> started_;
    std::atomic<bool> hashed_;
    uint8_t exeHash_[kHashBytes];
    uint8_t dataHash_[kHashBytes];
    std::vector<std::string> dataFiles_;

    bool haveKey_;
    uint8_t key_[kKeyBytes];
    unsigned long startTick_;
    long long startPerf_;
    long long perfFreq_;

    unsigned long moduleScanTick_;
    bool moduleScanValid_;
    uint16_t foreignCount_;
    std::vector<std::string> foreignNames_;
};

} // namespace FlyffAntiCheat

#endif
