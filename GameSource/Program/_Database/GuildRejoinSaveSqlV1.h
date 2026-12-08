#pragma once
#include <string>
#include <vector>
#include <stdio.h>
#include "../_Common/GuildRejoinTransactionV1.h"
namespace GuildRejoinSaveSqlV1 {
static constexpr const char* Prefix="EXEC dbo.GUILD_REJOIN_DECIDE_V2 ";
struct Reset {unsigned owner,server;uint64_t revision;char expiry[13];uint8_t operation[16];unsigned slot,serial,count;};
inline bool HexId(const uint8_t id[16],char (&out)[33]){
    if(!GuildRejoinTransactionV1::ValidId(id))return false;
    const char* hex="0123456789abcdef";
    for(unsigned i=0;i<16;++i){out[2*i]=hex[id[i]>>4];out[2*i+1]=hex[id[i]&15];}
    out[32]=0;return true;
}
inline int Hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
inline bool Format(const Reset& r,char* out,size_t n){
    char id[33]={};
    if(!out||!n||!r.owner||r.owner>999999||!r.server||r.server>99||
        r.revision>=0x7ffffffffffffffeULL||!GuildRejoinTransactionV1::Minute(r.expiry)||
        !HexId(r.operation,id)||r.slot>=GuildRejoinTransactionV1::PhysicalSlots||
        !r.serial||!r.count||r.count>GuildRejoinTransactionV1::MaxCount)return false;
    const int written=snprintf(out,n,"%s%u,%u,%llu,'%s','%s',%u,%u,%u",Prefix,
        r.owner,r.server,(unsigned long long)r.revision,r.expiry,id,r.slot,r.serial,r.count);
    return written>0&&(size_t)written<n;
}
inline bool FromTag(const GuildRejoinTransactionV1::SaveTag& t,Reset& r){
    if(!GuildRejoinTransactionV1::Valid(t))return false;
    r={};r.owner=t.owner;r.server=t.server;r.revision=t.revision;memcpy(r.expiry,t.expiry,13);
    memcpy(r.operation,t.operation,16);r.slot=t.slot;r.serial=t.serial;r.count=t.count;return true;
}
inline bool Number(const std::string& s,size_t& at,uint64_t& value){
    value=0;const size_t start=at;
    while(at<s.size()&&s[at]>='0'&&s[at]<='9'){
        unsigned digit=(unsigned)(s[at++]-'0');
        if(value>(UINT64_MAX-digit)/10)return false;
        value=value*10+digit;
    }
    return at!=start;
}
inline bool Comma(const std::string& s,size_t& at){return at<s.size()&&s[at++]==',';}
inline bool Quoted(const std::string& s,size_t& at,char* out,size_t n){
    if(at>=s.size()||s[at++]!='\''||s.size()-at<n+1)return false;
    memcpy(out,s.data()+at,n);out[n]=0;at+=n;return s[at++]=='\'';
}
inline bool Parse(const std::string& s,Reset& r){
    r={};size_t at=strlen(Prefix);
    if(s.compare(0,at,Prefix)!=0||s.size()>220)return false;
    uint64_t owner=0,server=0,revision=0,slot=0,serial=0,count=0;
    char id[33]={};
    if(!Number(s,at,owner)||!Comma(s,at)||!Number(s,at,server)||!Comma(s,at)||
       !Number(s,at,revision)||!Comma(s,at)||!Quoted(s,at,r.expiry,12)||!Comma(s,at)||
       !Quoted(s,at,id,32)||!Comma(s,at)||!Number(s,at,slot)||!Comma(s,at)||
       !Number(s,at,serial)||!Comma(s,at)||!Number(s,at,count)||at!=s.size()||
       owner>999999||server>99||slot>UINT32_MAX||serial>UINT32_MAX||count>UINT32_MAX)return false;
    for(unsigned i=0;i<16;++i){
        int a=Hex(id[2*i]),b=Hex(id[2*i+1]);if(a<0||b<0)return false;
        r.operation[i]=(uint8_t)((a<<4)|b);
    }
    r.owner=(unsigned)owner;r.server=(unsigned)server;r.revision=revision;
    r.slot=(unsigned)slot;r.serial=(unsigned)serial;r.count=(unsigned)count;
    char exact[256]={};return Format(r,exact,sizeof(exact))&&s==exact;
}
enum Lookup {Absent,Present,Invalid};
inline bool U1(const std::string& s){
    // Native DBQryCharacter emits the stored procedure and named parameters.
    return s.compare(0,13,"CHARACTER_STR")==0&&s.find("'U1'")<64;
}
inline Lookup Find(const std::vector<std::string>& statements,unsigned owner,unsigned server,uint64_t rev,const uint8_t id[16],Reset& result){
    bool found=false;result={};
    for(size_t i=0;i<statements.size();++i){
        if(statements[i].compare(0,strlen(Prefix),Prefix)!=0)continue;
        if(found||i!=1||statements.size()<6||!Parse(statements[i],result)||
            result.owner!=owner||result.server!=server||result.revision!=rev||!id||
            memcmp(result.operation,id,16)||!U1(statements[2])||!U1(statements[3]))return Invalid;
        found=true;
    }
    return found?Present:Absent;
}
inline bool ReceiptSql(const Reset& r,char* out,size_t n){
    char id[33]={},valid[256]={};
    if(!Format(r,valid,sizeof(valid))||!HexId(r.operation,id))return false;
    const int written=snprintf(out,n,
        "SELECT outcome AS GuildRejoinOutcome FROM dbo.GUILD_REJOIN_RECEIPT_V2 WHERE owner_id=%u AND server_id=%u AND revision=%llu AND save_id='%s' AND expiry_minute='%s' AND item_slot=%u AND item_serial=%u AND item_count=%u",
        r.owner,r.server,(unsigned long long)r.revision,id,r.expiry,r.slot,r.serial,r.count);
    return written>0&&(size_t)written<n;
}
}
