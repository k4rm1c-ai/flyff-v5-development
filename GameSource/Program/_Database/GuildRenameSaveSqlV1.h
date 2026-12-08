#pragma once
#include "GuildRejoinSaveSqlV1.h"
#include "../_Common/GuildRenameTransactionV1.h"
namespace GuildRenameSaveSqlV1 {
static constexpr const char* Prefix="EXEC dbo.GUILD_RENAME_DECIDE_V1 ";
struct Rename {unsigned owner,server,guild;uint64_t revision;uint8_t operation[16];char previous[48],desired[48];unsigned slot,serial,count;};
inline std::string Quote(const char* s){
    std::string out="'";
    for(;*s;++s){out+=*s;if(*s=='\'')out+='\'';}
    return out+"'";
}
inline bool ReadQuote(const std::string& s,size_t& at,char (&out)[48]){
    if(at>=s.size()||s[at++]!='\'')return false;
    unsigned n=0;
    while(at<s.size()){
        char c=s[at++];
        if(c=='\''){
            if(at<s.size()&&s[at]=='\''){++at;}
            else {out[n]=0;return n>0;}
        }
        if(n>=47||(unsigned char)c<32||(unsigned char)c==127)return false;
        out[n++]=c;
    }
    return false;
}
inline bool Valid(const Rename& r){
    return r.owner&&r.owner<=999999&&r.server&&r.server<=99&&r.guild&&r.guild<=999999&&
        r.revision<0x7ffffffffffffffeULL&&GuildRenameTransactionV1::Id(r.operation)&&
        GuildRenameTransactionV1::OldName(r.previous)&&GuildRenameTransactionV1::NewName(r.desired)&&
        !GuildRenameTransactionV1::SameName(r.previous,r.desired)&&r.slot<119&&r.serial&&r.count&&r.count<=99;
}
inline bool Format(const Rename& r,char* out,size_t n){
    char id[33]={};
    if(!out||!n||!Valid(r)||!GuildRejoinSaveSqlV1::HexId(r.operation,id))return false;
    const int written=snprintf(out,n,"%s%u,%u,%u,%llu,'%s',%s,%s,%u,%u,%u",Prefix,
        r.owner,r.server,r.guild,(unsigned long long)r.revision,id,
        Quote(r.previous).c_str(),Quote(r.desired).c_str(),r.slot,r.serial,r.count);
    return written>0&&(size_t)written<n;
}
inline bool FromTag(const GuildRenameTransactionV1::SaveTag& t,Rename& r){
    if(!GuildRenameTransactionV1::Valid(t))return false;
    r={};r.owner=t.owner;r.server=t.server;r.guild=t.guild;r.revision=t.revision;
    memcpy(r.operation,t.operation,16);memcpy(r.previous,t.previous,48);memcpy(r.desired,t.desired,48);
    r.slot=t.slot;r.serial=t.serial;r.count=t.count;return true;
}
inline bool Parse(const std::string& s,Rename& r){
    r={};size_t at=strlen(Prefix);
    if(s.compare(0,at,Prefix)!=0||s.size()>384)return false;
    using GuildRejoinSaveSqlV1::Number;using GuildRejoinSaveSqlV1::Comma;using GuildRejoinSaveSqlV1::Quoted;
    uint64_t owner=0,server=0,guild=0,rev=0,slot=0,serial=0,count=0;char id[33]={};
    if(!Number(s,at,owner)||!Comma(s,at)||!Number(s,at,server)||!Comma(s,at)||
        !Number(s,at,guild)||!Comma(s,at)||!Number(s,at,rev)||!Comma(s,at)||
        !Quoted(s,at,id,32)||!Comma(s,at)||!ReadQuote(s,at,r.previous)||!Comma(s,at)||
        !ReadQuote(s,at,r.desired)||!Comma(s,at)||!Number(s,at,slot)||!Comma(s,at)||
        !Number(s,at,serial)||!Comma(s,at)||!Number(s,at,count)||at!=s.size()||
        owner>UINT32_MAX||server>UINT32_MAX||guild>UINT32_MAX||slot>UINT32_MAX||serial>UINT32_MAX||count>UINT32_MAX)return false;
    for(unsigned i=0;i<16;++i){
        int a=GuildRejoinSaveSqlV1::Hex(id[2*i]),b=GuildRejoinSaveSqlV1::Hex(id[2*i+1]);
        if(a<0||b<0)return false;r.operation[i]=(uint8_t)((a<<4)|b);
    }
    r.owner=(unsigned)owner;r.server=(unsigned)server;r.guild=(unsigned)guild;r.revision=rev;
    r.slot=(unsigned)slot;r.serial=(unsigned)serial;r.count=(unsigned)count;
    char exact[384]={};return Format(r,exact,sizeof(exact))&&s==exact;
}
inline GuildRejoinSaveSqlV1::Lookup Find(const std::vector<std::string>& statements,unsigned owner,unsigned server,uint64_t rev,const uint8_t id[16],Rename& result){
    using namespace GuildRejoinSaveSqlV1;
    bool found=false;result={};
    for(size_t i=0;i<statements.size();++i){
        if(statements[i].compare(0,strlen(GuildRenameSaveSqlV1::Prefix),GuildRenameSaveSqlV1::Prefix)!=0)continue;
        if(found||i!=1||statements.size()<6||!Parse(statements[i],result)||result.owner!=owner||
            result.server!=server||result.revision!=rev||!id||memcmp(result.operation,id,16)||
            !U1(statements[2])||!U1(statements[3]))return Invalid;
        found=true;
    }
    return found?Present:Absent;
}
inline bool ReceiptSql(const Rename& r,char* out,size_t n){
    char id[33]={};
    if(!Valid(r)||!GuildRejoinSaveSqlV1::HexId(r.operation,id))return false;
    const int written=snprintf(out,n,
        "SELECT outcome AS GuildRenameOutcome,publication_id FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=%u AND server_id=%u AND guild_id=%u AND revision=%llu AND save_id='%s' AND previous_name=%s AND desired_name=%s AND item_slot=%u AND item_serial=%u AND item_count=%u",
        r.owner,r.server,r.guild,(unsigned long long)r.revision,id,Quote(r.previous).c_str(),Quote(r.desired).c_str(),r.slot,r.serial,r.count);
    return written>0&&(size_t)written<n;
}
}
