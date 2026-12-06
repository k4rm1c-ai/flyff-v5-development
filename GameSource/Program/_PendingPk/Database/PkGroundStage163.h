#ifndef V5_PK_GROUND_STAGE_163_H
#define V5_PK_GROUND_STAGE_163_H
#include "PkGroundWire161.h"
#include "../_Database/FencedSave159.h"
#include <sstream>
#include <iomanip>
#include <locale>
namespace PkGroundStage163 {
inline std::string SqlDate(__int64 unixMs) {
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"DATEADD(MILLISECOND,"<<(unixMs%86400000LL)<<",DATEADD(DAY,"<<(unixMs/86400000LL)
     <<",CONVERT(datetime2(3),'19700101',112)))";
    return s.str();
}
inline BOOL DropSql(const PkGroundWire161::Drop& d,std::string& sql) {
    char id[39];if(d.payloadVersion>2 || !FencedSave159::GuidText(d.eventId,id)||d.item.empty())return FALSE;
    std::ostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(9);
    s<<"EXEC dbo.PK_DROP_STAGE_V1 '"<<id<<"',"<<d.ownerId<<","<<d.expectedRevision
     <<","<<d.itemId<<","<<d.itemSerial<<","<<(unsigned)d.payloadVersion
     <<",0x"<<FencedSave159::Hex(&d.item[0],d.item.size())<<","<<(unsigned)d.socketCount;
    for(int i=0;i<8;++i)s<<","<<d.cards[i];
    BYTE digest[32];if(!FencedSave159::HashBytes(&d.ownerSnapshot[0],d.ownerSnapshot.size(),digest))return FALSE;
    s<<","<<d.worldId<<","<<d.layer<<","<<d.x<<","<<d.y<<","<<d.z
     <<","<<SqlDate(d.createdUnixMs)<<","<<SqlDate(d.expiresUnixMs)
     <<",0x"<<FencedSave159::Hex(digest,32);
    sql=s.str();return sql.size()<=SaveJournal::MAX_STATEMENT_BYTES;
}
inline BOOL ClaimSql(const PkGroundWire161::Claim& c,std::string& sql) {
    char event[39],claim[39];
    if(!FencedSave159::GuidText(c.eventId,event)||!FencedSave159::GuidText(c.claimId,claim))return FALSE;
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"EXEC dbo.PK_CLAIM_STAGE_V1 '"<<event<<"','"<<claim<<"',"
     <<c.claimantId<<","<<c.expectedRevision<<",0x"
     <<FencedSave159::Hex(c.payloadSha256,32);
    BYTE digest[32];if(!FencedSave159::HashBytes(&c.recipientSnapshot[0],c.recipientSnapshot.size(),digest))return FALSE;
    s<<",0x"<<FencedSave159::Hex(digest,32);
    sql=s.str();return sql.size()<=SaveJournal::MAX_STATEMENT_BYTES;
}
}
#endif
