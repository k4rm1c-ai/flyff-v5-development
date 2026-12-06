#ifndef V5_SAVE_PAIR_179_FVS2_FILE_H
#define V5_SAVE_PAIR_179_FVS2_FILE_H

#include "SavePair179Fvs2.h"
#include <windows.h>
#include <stdio.h>
#include <algorithm>
#include <set>

namespace SavePair179File {
// Only an explicitly guarded paired test or final build can publish FVS2 journals.
#if defined(__FV5_TEST_FVS2_236) || defined(__FV5_FINAL_FVS2)
static const BOOL ACTIVATION_READY=TRUE;
#else
static const BOOL ACTIVATION_READY=FALSE;
#endif
inline bool IdPath(const UnifiedJournal176::Record& r,ULONGLONG order,std::string& path) {
    if (!UnifiedJournal176::Valid(r) ||
        (r.kind!=UnifiedJournal176::EXP_ORDINARY && r.kind!=UnifiedJournal176::EXP_DEATH &&
         r.kind!=UnifiedJournal176::EXP_CLAIM && r.kind!=UnifiedJournal176::PK_DROP &&
         r.kind!=UnifiedJournal176::PK_CLAIM)) return false;
    char name[128];
    const unsigned char* id=r.saveId;
    sprintf_s(name,sizeof(name),"PendingSavesV2\\%016I64x-%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x.fvs2",
        (unsigned long long)order,
        id[0],id[1],id[2],id[3],id[4],id[5],id[6],id[7],
        id[8],id[9],id[10],id[11],id[12],id[13],id[14],id[15]);
    path=name;return true;
}
inline bool Directory() {
    if (!CreateDirectoryA("PendingSavesV2",NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    const DWORD attr=GetFileAttributesA("PendingSavesV2");
    return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY) && !(attr&FILE_ATTRIBUTE_REPARSE_POINT);
}
inline bool ReadExact(const std::string& path,std::vector<uint8_t>& bytes) {
    HANDLE h=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (h==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    bool ok=GetFileSizeEx(h,&size)!=0 && size.QuadPart>=160 && size.QuadPart<=UnifiedJournal176::MAX_BYTES;
    if (ok) {
        bytes.resize(static_cast<size_t>(size.QuadPart));
        DWORD got=0;
        ok=ReadFile(h,&bytes[0],static_cast<DWORD>(bytes.size()),&got,NULL)!=0 && got==bytes.size();
    }
    CloseHandle(h);
    return ok;
}
inline bool Persist(PLAYER_SAVE_JOB& job) {
    job.alreadyQueued=FALSE;
    std::vector<uint8_t> bytes; UnifiedJournal176::Record record;
    if (!SavePair179::EncodeJob(job,bytes) || !UnifiedJournal176::Decode(bytes,record) || !Directory()) return false;
    // Never mix an older FVS1 pending queue with the FVS2 worker.
    WIN32_FIND_DATAA oldData;
    HANDLE oldScan=FindFirstFileA("PendingSaves\\*.save",&oldData);
    if (oldScan!=INVALID_HANDLE_VALUE) { FindClose(oldScan); return false; }
    if (GetLastError()!=ERROR_FILE_NOT_FOUND && GetLastError()!=ERROR_PATH_NOT_FOUND) return false;
    HANDLE tempScan=FindFirstFileA("PendingSavesV2\\*.tmp",&oldData);
    if(tempScan!=INVALID_HANDLE_VALUE) { FindClose(tempScan); return false; }
    if(GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
    HANDLE pairScan=FindFirstFileA("PendingSavesV2\\*.tradepair",&oldData);
    if(pairScan!=INVALID_HANDLE_VALUE){FindClose(pairScan);return false;}
    if(GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
    // A retry must find the same UUID and exact bytes, independent of the
    // order prefix assigned when the first copy was published.
    WIN32_FIND_DATAA found;
    HANDLE scan=FindFirstFileA("PendingSavesV2\\*.fvs2",&found);
    if (scan!=INVALID_HANDLE_VALUE) {
        size_t existingCount=0;
        do {
            if(found.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
            if(++existingCount>64) { FindClose(scan); return false; }
            const std::string existingPath=std::string("PendingSavesV2\\")+found.cFileName;
            std::vector<uint8_t> existing;UnifiedJournal176::Record prior;
            if(!ReadExact(existingPath,existing) || !UnifiedJournal176::Decode(existing,prior)) { FindClose(scan); return false; }
            char* end=NULL;
            const ULONGLONG priorOrder=_strtoui64(found.cFileName,&end,16);
            std::string expected;
            if(!end || *end!='-' || priorOrder==0 || !IdPath(prior,priorOrder,expected) ||
               expected!=existingPath) { FindClose(scan); return false; }
            if(!memcmp(prior.saveId,record.saveId,16)) {
                FindClose(scan);
                if(existing!=bytes) return false;
                job.journalPath=existingPath;job.alreadyQueued=TRUE;return true;
            }
            if(priorOrder>SaveJournal::sequence) SaveJournal::sequence=priorOrder;
        } while(FindNextFileA(scan,&found));
        const DWORD scanError=GetLastError();FindClose(scan);
        if(scanError!=ERROR_NO_MORE_FILES) return false;
    } else if(GetLastError()!=ERROR_FILE_NOT_FOUND) return false;
    FILETIME now;GetSystemTimeAsFileTime(&now);
    const ULONGLONG stamp=(static_cast<ULONGLONG>(now.dwHighDateTime)<<32)|now.dwLowDateTime;
    SaveJournal::sequence=stamp>SaveJournal::sequence ? stamp : SaveJournal::sequence+1;
    std::string path;
    if (!IdPath(record,SaveJournal::sequence,path) || GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES) return false;
    const std::string temp=path+".tmp";
    HANDLE h=CreateFileA(temp.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,NULL);
    if (h==INVALID_HANDLE_VALUE) return false;
    DWORD written=0;
    const bool ok=WriteFile(h,&bytes[0],static_cast<DWORD>(bytes.size()),&written,NULL)!=0 &&
        written==bytes.size() && FlushFileBuffers(h)!=0;
    CloseHandle(h);
    if (!ok) { DeleteFileA(temp.c_str()); return false; }
    if (!MoveFileExA(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA(temp.c_str());
        std::vector<uint8_t> existing;
        if (!ReadExact(path,existing) || existing!=bytes) return false;
    }
    job.journalPath=path;return true;
}
inline bool Acknowledge(const PLAYER_SAVE_JOB& job) {
    if (job.journalPath.empty()) return false;
    const std::string done=job.journalPath+".done";
    if (!MoveFileExA(job.journalPath.c_str(),done.c_str(),MOVEFILE_WRITE_THROUGH)) return false;
    DeleteFileA(done.c_str());
    return true;
}
// Preserve rejected immutable bytes for operator review. A .rejected file
// is deliberately outside the automatic .fvs2 replay set.
inline bool PreserveRejected(const PLAYER_SAVE_JOB& job) {
    if(job.journalPath.empty())return false;
    const std::string prefix="PendingSavesV2\\";
    const std::string suffix=".fvs2";
    if(job.journalPath.compare(0,prefix.size(),prefix)!=0 ||
       job.journalPath.size()!=prefix.size()+16+1+32+suffix.size() ||
       job.journalPath.compare(job.journalPath.size()-suffix.size(),suffix.size(),suffix)!=0)
        return false;
    std::vector<uint8_t> expected,actual;
    UnifiedJournal176::Record record;
    if(!SavePair179::EncodeJob(job,expected) || !ReadExact(job.journalPath,actual) ||
       actual!=expected || !UnifiedJournal176::Decode(actual,record))return false;
    char* end=NULL;
    const char* filename=job.journalPath.c_str()+prefix.size();
    const ULONGLONG order=_strtoui64(filename,&end,16);
    std::string canonical;
    if(!order || !end || *end!='-' || !IdPath(record,order,canonical) ||
       canonical!=job.journalPath)return false;
    const std::string rejected=job.journalPath+".rejected";
    return MoveFileExA(job.journalPath.c_str(),rejected.c_str(),MOVEFILE_WRITE_THROUGH)!=0;
}
inline bool Recover(std::vector<PLAYER_SAVE_JOB*>& jobs,DWORD server) {
    if (!Directory()) return false;
    WIN32_FIND_DATAA data;
    HANDLE scan=FindFirstFileA("PendingSavesV2\\*",&data);
    if (scan==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
    std::vector<std::string> paths;
    do {
        if (data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        const std::string name=data.cFileName;
        if (name.size()>5 && name.substr(name.size()-5)==".fvs2") paths.push_back(std::string("PendingSavesV2\\")+name);
        else if (name.size()>4 && name.substr(name.size()-4)==".tmp") { FindClose(scan); return false; }
        else if (name.size()>=10 && _stricmp(name.c_str()+name.size()-10,".tradepair")==0) { FindClose(scan); return false; }
    } while (FindNextFileA(scan,&data));
    const DWORD scanError=GetLastError(); FindClose(scan);
    if (scanError!=ERROR_NO_MORE_FILES || paths.size()>64) return false;
    std::sort(paths.begin(),paths.end());
    std::set<std::string> seenSaveIds;
    ULONGLONG previousOrder=0;
    for (size_t i=0;i<paths.size();++i) {
        std::vector<uint8_t> bytes; UnifiedJournal176::Record record;
        if (!ReadExact(paths[i],bytes) || !UnifiedJournal176::Decode(bytes,record) || record.server!=server) return false;
        std::string expected;
        const char* name=strrchr(paths[i].c_str(),'\\');
        char* end=NULL;
        const ULONGLONG order=_strtoui64(name?name+1:paths[i].c_str(),&end,16);
        if(!order || order<=previousOrder || !end || *end!='-' || !IdPath(record,order,expected) || expected!=paths[i] ||
           !seenSaveIds.insert(std::string(reinterpret_cast<const char*>(record.saveId),16)).second) return false;
        previousOrder=order;
        if(order>SaveJournal::sequence) SaveJournal::sequence=order;
        PLAYER_SAVE_JOB* job=new PLAYER_SAVE_JOB;
        job->playerId=record.player;job->serverId=record.server;
        job->hasSaveFence=TRUE;job->expectedRevision=record.revision;
        job->expBefore=record.expBefore;job->expAfter=record.expAfter;job->sessionId=record.session;
        job->fvs2Kind=record.kind;
        if((record.kind==UnifiedJournal176::PK_DROP && record.expEvent) ||
           record.kind==UnifiedJournal176::EXP_DEATH || record.kind==UnifiedJournal176::EXP_CLAIM) {
            job->hasExpBoxTag=TRUE;
            job->expBoxTag=ExpBox125::Make(record.kind==UnifiedJournal176::EXP_CLAIM ?
                ExpBox125::CLAIM : ExpBox125::DEATH_LOSS,record.player,
                record.expEvent,record.revision,record.world,record.layer,
                record.x,record.y,record.z,record.amount,
                record.expBefore,record.expAfter,0,record.levelBefore,record.levelAfter,
                record.boundary,record.loss);
            if(!ExpBox125::Valid(job->expBoxTag)) { delete job; return false; }
        }
        memcpy(job->pkEventId,record.eventId,16);memcpy(job->pkClaimId,record.claimId,16);
        memcpy(job->saveId,record.saveId,16);
        job->statements=record.statements;job->expLog=record.log;job->journalPath=paths[i];
        jobs.push_back(job);
    }
    return true;
}
}
#endif
