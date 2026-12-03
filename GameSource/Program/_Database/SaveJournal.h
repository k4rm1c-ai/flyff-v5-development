#ifndef FLYFF_SAVE_JOURNAL_H
#define FLYFF_SAVE_JOURNAL_H

#include <vector>
#include <string>
#include <algorithm>
#include "../_Common/ExpBoxProtocol125.h"

// A save worker owns SQL text, never a mutable/deletable cache-object pointer.
struct PLAYER_SAVE_JOB
{
    DWORD playerId;
    DWORD serverId;
    std::vector<std::string> statements;
    std::string expLog;
    std::string journalPath;
    BOOL alreadyQueued; // transient: exact durable retry must not enter FIFO twice
    DWORD routeServer,routeCache,routeUser; // transient; recovery uses fresh join state
    BOOL hasExpBoxTag;
    ExpBox125::Tag expBoxTag;
    BOOL hasSaveFence;
    ULONGLONG expectedRevision, expBefore, expAfter, sessionId;
    BYTE saveId[16]; // B179: carried from World, not inferred from journal filename
    DWORD fvs2Kind; // UnifiedJournal176::Kind; legacy FVS1 never accepts PK jobs.
    BYTE pkEventId[16], pkClaimId[16];
    PLAYER_SAVE_JOB() : playerId(0), serverId(0), hasExpBoxTag(FALSE), hasSaveFence(FALSE),
        expectedRevision(0), expBefore(0), expAfter(0), sessionId(0), alreadyQueued(FALSE), routeServer(0),routeCache(0),routeUser(0), fvs2Kind(1) { memset(&expBoxTag, 0, sizeof(expBoxTag)); memset(saveId,0,sizeof(saveId)); memset(pkEventId,0,16); memset(pkClaimId,0,16); }
};

namespace SaveJournal
{
    const DWORD MAGIC = 0x31535646; // FVS1
    const DWORD VERSION = 1;
    const DWORD TAGGED_VERSION = 2;
    const DWORD FENCED_VERSION = 3;
    const DWORD SESSION_VERSION = 4;
    const size_t MAX_FILE_BYTES = 1024 * 1024;
    const DWORD MAX_STATEMENTS = 512;
    const DWORD MAX_STATEMENT_BYTES = 65535;
    static ULONGLONG sequence = 0; // The spool thread is the sole writer.

    inline void Put(std::vector<BYTE>& bytes, DWORD value)
    {
        const BYTE* first = reinterpret_cast<const BYTE*>(&value);
        bytes.insert(bytes.end(), first, first + sizeof(value));
    }
    inline void Put64(std::vector<BYTE>& bytes, ULONGLONG value)
    {
        const BYTE* first = reinterpret_cast<const BYTE*>(&value);
        bytes.insert(bytes.end(), first, first + sizeof(value));
    }
    inline DWORD Checksum(const BYTE* bytes, size_t length)
    {
        DWORD hash = 2166136261UL;
        for (size_t i = 0; i < length; ++i) hash = (hash ^ bytes[i]) * 16777619UL;
        return hash;
    }
    inline BOOL Get(const std::vector<BYTE>& bytes, size_t& offset, DWORD& value)
    {
        if (offset > bytes.size() || bytes.size() - offset < sizeof(value)) return FALSE;
        memcpy(&value, &bytes[offset], sizeof(value));
        offset += sizeof(value);
        return TRUE;
    }
    inline BOOL Get64(const std::vector<BYTE>& bytes, size_t& offset, ULONGLONG& value)
    {
        if (offset > bytes.size() || bytes.size() - offset < sizeof(value)) return FALSE;
        memcpy(&value, &bytes[offset], sizeof(value)); offset += sizeof(value); return TRUE;
    }
    inline BOOL Encode(const PLAYER_SAVE_JOB& job, std::vector<BYTE>& bytes)
    {
        if (job.fvs2Kind != 1) return FALSE;
        if (!job.playerId || job.statements.empty() || job.statements.size() > MAX_STATEMENTS
            || job.expLog.size() > 4096) return FALSE;
        if (job.hasExpBoxTag && (!ExpBox125::Valid(job.expBoxTag) || job.expBoxTag.owner != job.playerId ||
            (job.expBoxTag.kind != ExpBox125::DEATH_LOSS && job.expBoxTag.kind != ExpBox125::CLAIM))) return FALSE;
        if (job.hasSaveFence && (job.expectedRevision > 0x7fffffffffffffffULL ||
            job.expBefore > 0x7fffffffffffffffULL || job.expAfter > 0x7fffffffffffffffULL ||
            (job.hasExpBoxTag && (job.expBoxTag.revision != job.expectedRevision ||
                job.expBoxTag.expBefore != job.expBefore || job.expBoxTag.expAfter != job.expAfter)))) return FALSE;
        bytes.clear();
        Put(bytes, MAGIC); Put(bytes, job.hasSaveFence ? (job.sessionId ? SESSION_VERSION : FENCED_VERSION) : job.hasExpBoxTag ? TAGGED_VERSION : VERSION);
        Put(bytes, job.playerId); Put(bytes, job.serverId);
        Put(bytes, static_cast<DWORD>(job.statements.size()));
        Put(bytes, static_cast<DWORD>(job.expLog.size()));
        for (size_t i = 0; i < job.statements.size(); ++i)
        {
            const std::string& sql = job.statements[i];
            if (sql.empty() || sql.size() > MAX_STATEMENT_BYTES || sql.find('\0') != std::string::npos) return FALSE;
            Put(bytes, static_cast<DWORD>(sql.size()));
            bytes.insert(bytes.end(), sql.begin(), sql.end());
            if (bytes.size() > MAX_FILE_BYTES - 4100) return FALSE;
        }
        bytes.insert(bytes.end(), job.expLog.begin(), job.expLog.end());
        if (job.hasSaveFence)
        {
            Put(bytes, job.hasExpBoxTag ? 1 : 0);
            Put64(bytes, job.expectedRevision); Put64(bytes, job.expBefore); Put64(bytes, job.expAfter);
            if(job.sessionId) Put64(bytes,job.sessionId);
        }
        if (job.hasExpBoxTag)
        {
            const BYTE* tag = reinterpret_cast<const BYTE*>(&job.expBoxTag);
            bytes.insert(bytes.end(), tag, tag + sizeof(job.expBoxTag));
        }
        Put(bytes, Checksum(&bytes[0], bytes.size()));
        return TRUE;
    }
    inline BOOL Decode(const std::vector<BYTE>& bytes, PLAYER_SAVE_JOB& job)
    {
        if (bytes.size() < 28 || bytes.size() > MAX_FILE_BYTES) return FALSE;
        DWORD magic, version, player, server, count, logSize, checksum;
        size_t offset = 0;
        if (!Get(bytes, offset, magic) || !Get(bytes, offset, version) || !Get(bytes, offset, player)
            || !Get(bytes, offset, server) || !Get(bytes, offset, count) || !Get(bytes, offset, logSize)
            || magic != MAGIC || (version != VERSION && version != TAGGED_VERSION && version != FENCED_VERSION && version != SESSION_VERSION) ||
            !player || !count || count > MAX_STATEMENTS || logSize > 4096) return FALSE;
        PLAYER_SAVE_JOB parsed;
        parsed.playerId = player; parsed.serverId = server;
        for (DWORD i = 0; i < count; ++i)
        {
            DWORD length;
            if (!Get(bytes, offset, length) || !length || length > MAX_STATEMENT_BYTES
                || offset > bytes.size() || bytes.size() - offset < length) return FALSE;
            parsed.statements.push_back(std::string(reinterpret_cast<const char*>(&bytes[offset]), length));
            if (parsed.statements.back().find('\0') != std::string::npos) return FALSE;
            offset += length;
        }
        const size_t minTail = static_cast<size_t>(logSize) + sizeof(DWORD) +
            (version == FENCED_VERSION || version == SESSION_VERSION ? sizeof(DWORD) + (version == SESSION_VERSION ? 4 : 3) * sizeof(ULONGLONG) : 0);
        if (offset > bytes.size() || bytes.size() - offset < minTail) return FALSE;
        const size_t tagSize = version == TAGGED_VERSION ? sizeof(ExpBox125::Tag) :
            (version == FENCED_VERSION || version == SESSION_VERSION) && bytes.size() - offset == minTail + sizeof(ExpBox125::Tag) ? sizeof(ExpBox125::Tag) : 0;
        if (bytes.size() - offset != minTail + tagSize) return FALSE;
        parsed.expLog.assign(reinterpret_cast<const char*>(&bytes[offset]), logSize);
        if (parsed.expLog.find('\0') != std::string::npos) return FALSE;
        offset += logSize;
        if (version == FENCED_VERSION || version == SESSION_VERSION)
        {
            DWORD flags;
            if (!Get(bytes, offset, flags) || flags > 1 || (flags == 1) != (tagSize != 0) ||
                !Get64(bytes, offset, parsed.expectedRevision) ||
                !Get64(bytes, offset, parsed.expBefore) || !Get64(bytes, offset, parsed.expAfter) ||
                parsed.expectedRevision > 0x7fffffffffffffffULL || parsed.expBefore > 0x7fffffffffffffffULL ||
                parsed.expAfter > 0x7fffffffffffffffULL ||
                (version == SESSION_VERSION && (!Get64(bytes,offset,parsed.sessionId) || !parsed.sessionId))) return FALSE;
            parsed.hasSaveFence = TRUE;
        }
        if (tagSize)
        {
            if (!ExpBox125::Decode(&bytes[offset], tagSize, parsed.expBoxTag) || parsed.expBoxTag.owner != player ||
                (parsed.expBoxTag.kind != ExpBox125::DEATH_LOSS && parsed.expBoxTag.kind != ExpBox125::CLAIM)) return FALSE;
            parsed.hasExpBoxTag = TRUE;
            offset += tagSize;
        }
        if (parsed.hasSaveFence && parsed.hasExpBoxTag &&
            (parsed.expBoxTag.revision != parsed.expectedRevision ||
             parsed.expBoxTag.expBefore != parsed.expBefore || parsed.expBoxTag.expAfter != parsed.expAfter)) return FALSE;
        if (!Get(bytes, offset, checksum) || checksum != Checksum(&bytes[0], bytes.size() - sizeof(DWORD))) return FALSE;
        job = parsed;
        return TRUE;
    }
    inline BOOL Persist(PLAYER_SAVE_JOB& job)
    {
        std::vector<BYTE> bytes;
        if (!Encode(job, bytes)) return FALSE;
        if (!CreateDirectoryA("PendingSaves", NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return FALSE;
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        ULONGLONG stamp = (static_cast<ULONGLONG>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
        sequence = stamp > sequence ? stamp : sequence + 1;
        char path[MAX_PATH], temporary[MAX_PATH];
        sprintf_s(path, sizeof(path), "PendingSaves\\%016I64x.save", sequence);
        sprintf_s(temporary, sizeof(temporary), "%s.tmp", path);
        HANDLE file = CreateFileA(temporary, GENERIC_WRITE, 0, NULL, CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL);
        if (file == INVALID_HANDLE_VALUE) return FALSE;
        DWORD written = 0;
        BOOL ok = WriteFile(file, &bytes[0], static_cast<DWORD>(bytes.size()), &written, NULL)
            && written == bytes.size() && FlushFileBuffers(file);
        CloseHandle(file);
        if (!ok) { DeleteFileA(temporary); return FALSE; }
        // Only complete, flushed records have the .save extension used by recovery.
        if (!MoveFileExA(temporary, path, MOVEFILE_WRITE_THROUGH)) { DeleteFileA(temporary); return FALSE; }
        job.journalPath = path;
        return TRUE;
    }
    inline BOOL Acknowledge(const PLAYER_SAVE_JOB& job)
    {
        const std::string done = job.journalPath + ".done";
        // Do not process a newer job until this committed record is durably retired.
        if (!MoveFileExA(job.journalPath.c_str(), done.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return FALSE;
        DeleteFileA(done.c_str()); // .done records are never replayed, even if cleanup fails.
        return TRUE;
    }
    inline BOOL Recover(std::vector<PLAYER_SAVE_JOB*>& jobs, DWORD serverId)
    {
        std::vector<std::string> paths;
        WIN32_FIND_DATAA data;
        HANDLE scan = FindFirstFileA("PendingSaves\\*.save", &data);
        if (scan == INVALID_HANDLE_VALUE)
            return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
        do { if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) paths.push_back(std::string("PendingSaves\\") + data.cFileName); }
        while (FindNextFileA(scan, &data));
        DWORD scanError = GetLastError();
        FindClose(scan);
        if (scanError != ERROR_NO_MORE_FILES) return FALSE;
        if (paths.size() > 64) return FALSE; // Matches bounded live queue capacity.
        std::sort(paths.begin(), paths.end());
        for (size_t i = 0; i < paths.size(); ++i)
        {
            HANDLE file = CreateFileA(paths[i].c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            if (file == INVALID_HANDLE_VALUE) return FALSE;
            LARGE_INTEGER size;
            BOOL valid = GetFileSizeEx(file, &size) && size.QuadPart >= 28 && size.QuadPart <= MAX_FILE_BYTES;
            std::vector<BYTE> bytes(valid ? static_cast<size_t>(size.QuadPart) : 0);
            DWORD received = 0;
            if (valid) valid = ReadFile(file, &bytes[0], static_cast<DWORD>(bytes.size()), &received, NULL) && received == bytes.size();
            CloseHandle(file);
            PLAYER_SAVE_JOB* job = new PLAYER_SAVE_JOB;
            if (!valid || !Decode(bytes, *job) || job->serverId != serverId) { delete job; return FALSE; }
            job->journalPath = paths[i];
            jobs.push_back(job);
            const char* name = strrchr(paths[i].c_str(), '\\');
            ULONGLONG stamp = _strtoui64(name ? name + 1 : paths[i].c_str(), NULL, 16);
            if (stamp > sequence) sequence = stamp;
        }
        return TRUE;
    }
}
#endif
