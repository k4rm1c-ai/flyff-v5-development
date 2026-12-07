#ifndef FV5_PK_JOURNAL_TIME_V1_H
#define FV5_PK_JOURNAL_TIME_V1_H
#include "ExpBoxExpiryV1.h"
#include <stdint.h>
#include <string.h>
#include <string>
namespace PkJournalTimeV1 {
static constexpr uint64_t UnixEpochMs=11644473600000ULL;
static constexpr uint64_t MaxLifetimeMs=600000;
inline bool Active(int64_t expiryUnixMs,uint64_t nowFiletimeMs) {
    return expiryUnixMs>0&&nowFiletimeMs>=UnixEpochMs&&
        (uint64_t)expiryUnixMs>nowFiletimeMs-UnixEpochMs;
}
inline bool ValidAdmission(int64_t expiryUnixMs,uint64_t admitted,uint64_t now) {
    return admitted>=UnixEpochMs&&admitted<=now&&Active(expiryUnixMs,admitted)&&
        (uint64_t)expiryUnixMs-(admitted-UnixEpochMs)<=MaxLifetimeMs;
}
// The original immutable stage statement remains the save-ID hash preimage.
// Only a verified durable filename supplies the admission parameter.
inline bool Stage(const std::string& original,const std::string& path,
                  uint64_t now,std::string& statement) {
    statement.clear();
    if(original.compare(0,strlen("EXEC dbo.PK_FVS2_DROP_STAGE_V1 "),"EXEC dbo.PK_FVS2_DROP_STAGE_V1 ")!=0&&
       original.compare(0,strlen("EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 "),"EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 ")!=0)
        return false;
    uint64_t admitted=0;
    if(original.find("@admitted_filetime_ms")!=std::string::npos||
       !ExpBoxExpiryV1::AdmissionMs(path,admitted)||admitted<UnixEpochMs||admitted>now)return false;
    statement=original+",@admitted_filetime_ms="+std::to_string(admitted);
    if(statement.size()>65535){statement.clear();return false;}
    return true;
}
}
#endif
