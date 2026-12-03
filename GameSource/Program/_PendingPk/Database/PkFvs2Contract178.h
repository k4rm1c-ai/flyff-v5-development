#ifndef V5_PK_FVS2_CONTRACT_178_H
#define V5_PK_FVS2_CONTRACT_178_H

#include <string>
#include <vector>
#include <string.h>

// Immutable journal description for a future FVS2 PK worker. The order is
// significant: begin/lock, U1, socket rewrite, revision advance, commit.
namespace PkFvs2Contract178 {
enum Kind { DROP=1, CLAIM=2 };
struct Job {
    Kind kind;
    unsigned char eventId[16],claimId[16],payloadSha256[32],snapshotSha256[32];
    unsigned long playerId;
    unsigned long long expectedRevision;
    std::string stageSql,u1Sql,advanceSql;
    std::vector<std::string> socketSql;
    Job():kind(DROP),playerId(0),expectedRevision(0) {
        memset(eventId,0,16);memset(claimId,0,16);
        memset(payloadSha256,0,32);memset(snapshotSha256,0,32);
    }
};
inline bool Has(const unsigned char* p,unsigned n) {
    if(!p)return false;for(unsigned i=0;i<n;++i)if(p[i])return true;return false;
}
inline bool Prefix(const std::string& text,const char* prefix) {
    return text.compare(0,strlen(prefix),prefix)==0;
}
inline bool SafeSql(const std::string& text) {
    return !text.empty()&&text.size()<=65535&&text.find('\0')==std::string::npos;
}
inline bool Valid(const Job& j) {
    if((j.kind!=DROP&&j.kind!=CLAIM)||!j.playerId||
       j.expectedRevision>=0x7fffffffffffffffULL||!Has(j.eventId,16)||
       !Has(j.payloadSha256,32)||!Has(j.snapshotSha256,32)||
       (j.kind==CLAIM&&!Has(j.claimId,16))||
       (j.kind==DROP&&Has(j.claimId,16))||!SafeSql(j.stageSql)||
       !SafeSql(j.u1Sql)||!SafeSql(j.advanceSql)||
       !Prefix(j.stageSql,j.kind==DROP ? "EXEC dbo.PK_FVS2_DROP_STAGE_V1 " :
                                   "EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 ")||
       !Prefix(j.u1Sql,"CHARACTER_STR 'U1'")||
       !Prefix(j.advanceSql,"EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 ")||
       j.socketSql.empty()||j.socketSql.size()>256)return false;
    for(size_t i=0;i<j.socketSql.size();++i)
        if(!SafeSql(j.socketSql[i])||
           (!Prefix(j.socketSql[i],"DELETE FROM dbo.ITEM_SOCKET_V2_TBL ")&&
            !Prefix(j.socketSql[i],"INSERT INTO dbo.ITEM_SOCKET_V2_TBL ")))
            return false;
    return true;
}
}
#endif
