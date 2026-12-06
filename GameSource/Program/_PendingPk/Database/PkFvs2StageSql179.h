#ifndef V5_PK_FVS2_STAGE_SQL_179_H
#define V5_PK_FVS2_STAGE_SQL_179_H
#include "PkGroundWire161.h"
#include "../../_Database/SavePair179Fvs2.h"
#include <sstream>
#include <iomanip>
#include <locale>

namespace PkFvs2StageSql179 {
inline std::string Hex(const BYTE* bytes,size_t count) {
    static const char digits[]="0123456789abcdef";
    std::string result;result.reserve(count*2);
    for(size_t i=0;i<count;++i){result.push_back(digits[bytes[i]>>4]);
        result.push_back(digits[bytes[i]&15]);}
    return result;
}
inline BOOL Guid(const BYTE id[16],char text[37]) {
    if(!PkGroundWire161::HasId(id,16))return FALSE;
    sprintf_s(text,37,
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        id[0],id[1],id[2],id[3],id[4],id[5],id[6],id[7],
        id[8],id[9],id[10],id[11],id[12],id[13],id[14],id[15]);
    return TRUE;
}
inline std::string Date(__int64 ms) {
    const ULONGLONG epoch=116444736000000000ULL;
    if(ms<0 || (ULONGLONG)ms>(~0ULL-epoch)/10000ULL)return std::string();
    ULARGE_INTEGER ticks;ticks.QuadPart=epoch+(ULONGLONG)ms*10000ULL;
    FILETIME file={ticks.LowPart,ticks.HighPart};SYSTEMTIME time={0};
    if(!FileTimeToSystemTime(&file,&time) || time.wYear>9999)return std::string();
    char out[64];
    if(sprintf_s(out,sizeof(out),"'%04u-%02u-%02uT%02u:%02u:%02u.%03u'",
        (unsigned)time.wYear,(unsigned)time.wMonth,(unsigned)time.wDay,
        (unsigned)time.wHour,(unsigned)time.wMinute,(unsigned)time.wSecond,(unsigned)time.wMilliseconds)<0)
        return std::string();
    return out;
}
inline BOOL Drop(const PkGroundWire161::Drop& d,std::string& sql) {
    if(d.item.empty()||d.ownerSnapshot.empty())return FALSE;
    const std::string expiry=Date(d.expiresUnixMs);if(expiry.empty())return FALSE;
    char event[37];BYTE hash[32];
    if(!Guid(d.eventId,event)||
       !SavePair179::HashBytes(d.ownerSnapshot,hash))return FALSE;
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(9);
    out<<"EXEC dbo.PK_FVS2_DROP_STAGE_V1 '"<<event<<"',"<<d.ownerId<<","<<d.expectedRevision
       <<","<<d.itemId<<","<<d.itemSerial<<","<<(unsigned)d.payloadVersion
       <<",0x"<<Hex(&d.item[0],d.item.size())<<",0x"<<Hex(hash,32)
       <<","<<(unsigned)d.socketCount;
    for(int i=0;i<8;++i)out<<","<<d.cards[i];
    out<<","<<d.worldId<<","<<d.layer<<","<<d.x<<","<<d.y<<","<<d.z
       <<","<<expiry;
    if(d.payloadVersion==3)out<<",@card8="<<d.cards[8]<<",@card9="<<d.cards[9];
    sql=out.str();return sql.size()<=SaveJournal::MAX_STATEMENT_BYTES;
}
inline BOOL Claim(const PkGroundWire161::Claim& c,std::string& sql) {
    if(c.item.empty()||c.recipientSnapshot.empty())return FALSE;
    char event[37],claim[37];BYTE snapshotHash[32];
    if(!Guid(c.eventId,event)||!Guid(c.claimId,claim)||
       !SavePair179::HashBytes(c.recipientSnapshot,snapshotHash))return FALSE;
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 '"<<event<<"','"<<claim<<"',"
       <<c.claimantId<<","<<c.expectedRevision<<",0x"
       <<Hex(c.payloadSha256,32)<<",0x"<<Hex(snapshotHash,32);
    sql=out.str();return sql.size()<=SaveJournal::MAX_STATEMENT_BYTES;
}
}
#endif
