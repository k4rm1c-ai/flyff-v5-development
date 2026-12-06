#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include <set>

// Admit only the precise native auxiliary save grammars. These statements
// originate in BuildPlayerSave on the DatabaseServer, never in a client packet.
// Do not alter the save identity, owner snapshot, PK stage or commit fences.
namespace PkAuxSaveSqlV1 {
struct Reader {
    const std::string& s;
    size_t i;
    explicit Reader(const std::string& text):s(text),i(0){}
    bool Take(const char* text) {
        const std::string value(text);
        if(s.compare(i,value.size(),value)!=0)return false;
        i+=value.size();return true;
    }
    bool Number(uint32_t& out) {
        size_t start=i;uint64_t n=0;
        while(i<s.size() && s[i]>='0' && s[i]<='9') {
            n=n*10+(unsigned)(s[i++]-'0');
            if(n>0xffffffffULL || i-start>10)return false;
        }
        out=(uint32_t)n;return i>start;
    }
    bool Signed() {
        const bool neg=Take("-");uint32_t n=0;
        return Number(n) && n<=(neg?0x80000000u:0x7fffffffu);
    }
    bool QuotedNumber(uint32_t& n) {return Take("'")&&Number(n)&&Take("'");}
    bool Container(size_t maxBytes,bool numeric) {
        if(!Take("'"))return false;
        size_t start=i;bool terminated=false;
        while(i<s.size() && i-start<=maxBytes) {
            const unsigned char c=(unsigned char)s[i++];
            if(c=='\'') {
                if(i<s.size() && s[i]=='\'') {
                    if(numeric||terminated)return false;
                    ++i;continue;
                }
                return terminated;
            }
            if(terminated||c<32||c==127)return false;
            if(c=='$'){terminated=true;continue;}
            if(numeric && !(c=='-'||c=='/'||(c>='0'&&c<='9')))return false;
        }
        return false;
    }
    bool End() const{return i==s.size();}
};
inline bool Messenger(const std::string& sql,uint32_t owner,uint32_t server) {
    Reader q(sql);uint32_t a=0,b=0,f=0;
    if(q.Take("MESSENGER_STR @iGu='A1',@im_idPlayer="))
        return q.QuotedNumber(a)&&q.Take(",@iserverindex=")&&q.QuotedNumber(b)&&
            q.Take(",@if_idPlayer=")&&q.QuotedNumber(f)&&q.Take(",@im_dwState=")&&
            q.Signed()&&q.End()&&a==owner&&b==server&&f!=0;
    return q.Take("MESSENGER_STR 'A1',")&&q.QuotedNumber(a)&&q.Take(",")&&
        q.QuotedNumber(b)&&q.Take(",")&&q.QuotedNumber(f)&&q.End()&&
        a==owner&&b==server&&f!=0;
}
inline bool Bank(const std::string& sql,uint32_t owner,uint32_t server,uint32_t& bankOwner) {
    Reader q(sql);uint32_t b=0;
    return q.Take("ADD_BANK_STR @iGu='U1', @im_idPlayer=")&&q.QuotedNumber(bankOwner)&&
        q.Take(", @iserverindex=")&&q.QuotedNumber(b)&&q.Take(", @im_Bank=")&&q.Container(7499,false)&&
        q.Take(", @im_apIndex_Bank=")&&q.Container(511,true)&&
        q.Take(", @im_dwObjIndex_Bank=")&&q.Container(511,true)&&
        q.Take(", @im_dwGoldBank='")&&q.Signed()&&q.Take("'")&&q.End()&&
        bankOwner!=0&&bankOwner!=owner&&b==server;
}
inline bool BankSocketDelete(const std::string& sql,uint32_t& owner) {
    Reader q(sql);uint32_t kind=0,slot=0;
    return q.Take("DELETE FROM dbo.ITEM_SOCKET_V2_TBL WHERE owner_player_id=")&&q.Number(owner)&&
        q.Take(" AND container_kind=")&&q.Number(kind)&&q.Take(" AND bank_slot=")&&
        q.Number(slot)&&q.End()&&kind==1&&slot<=2;
}
inline bool Validate(const std::vector<std::string>& statements,uint32_t owner,uint32_t server) {
    if(!owner||!server||statements.size()<4)return false;
    const std::string del="DELETE FROM dbo.ITEM_SOCKET_V2_TBL ";
    const std::string ins="INSERT INTO dbo.ITEM_SOCKET_V2_TBL ";
    int phase=0;bool hasSocketDelete=false;
    std::set<uint32_t> banks,bankSockets;
    for(size_t i=2;i+1<statements.size();++i) {
        const std::string& sql=statements[i];
        if(sql.compare(0,del.size(),del)==0||sql.compare(0,ins.size(),ins)==0) {
            phase=2;
            uint32_t bankOwner=0;
            if(BankSocketDelete(sql,bankOwner))bankSockets.insert(bankOwner);
            if(sql.compare(0,del.size(),del)==0)hasSocketDelete=true;
            continue;
        }
        if(phase==0&&Messenger(sql,owner,server))continue;
        uint32_t bankOwner=0;
        if(phase<=1&&Bank(sql,owner,server,bankOwner)) {
            phase=1;
            if(!banks.insert(bankOwner).second||banks.size()>2)return false;
            continue;
        }
        return false;
    }
    // Native additional bank rows are accompanied by their V2 socket rows.
    for(std::set<uint32_t>::const_iterator it=banks.begin();it!=banks.end();++it)
        if(!bankSockets.count(*it))return false;
    return hasSocketDelete;
}
}
