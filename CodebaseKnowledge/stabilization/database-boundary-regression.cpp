#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
typedef unsigned long u_long;
struct CAr{
 const BYTE* data;size_t length,pos=0;bool over=false;
 CAr(const BYTE* d,size_t n):data(d),length(n){}
 size_t GetRemaining(){return over?0:length-pos;}bool IsOverrun(){return over;}
 template<class T>CAr& operator>>(T& v){if(GetRemaining()<sizeof(T)){over=true;v=T{};}else{memcpy(&v,data+pos,sizeof(T));pos+=sizeof(T);}return *this;}
 BOOL ReadString(char* out,size_t cap){int n=0;*this>>n;if(over||n<0||(size_t)n>=cap||GetRemaining()<(size_t)n){over=true;out[0]=0;return FALSE;}memcpy(out,data+pos,n);out[n]=0;pos+=n;return TRUE;}
};
struct Request{const BYTE* lpBuf;size_t uBufSize;char szQuery[128]={};};
typedef Request* LPDB_OVERLAPPED_PLUS;
struct Pool{int frees=0;void Free(Request*){++frees;}};
struct CQuery{int calls=0;bool ok=true;std::string query;BOOL Exec(const char* s){++calls;query=s;return ok;}};
struct App{DWORD dwSys=1;}g_appInfo;
std::string logged;
void WriteLog(const char* f,...){logged=f;}
struct CDbManager{Pool pool;Pool* m_pDbIOData=&pool;void ChangeBankPass(CQuery*,LPDB_OVERLAPPED_PLUS);};

#ifndef CHARACTER_QUERY_TEXT_H
#define CHARACTER_QUERY_TEXT_H
#include <cstdarg>
#include <cstdio>
#include <cstring>
namespace CharacterQueryText
{
    inline BOOL IsBankPin(const char* pin)
    {
        if(!pin || strlen(pin)!=4) return FALSE;
        for(size_t i=0;i<4;++i) if(pin[i]<'0' || pin[i]>'9') return FALSE;
        return TRUE;
    }
    // Every failure clears the result so a caller cannot execute a SQL prefix.
    inline BOOL Format(char* output, size_t capacity, const char* format, ...)
    {
        if( !output || !capacity ) return FALSE;
        va_list args;
        va_start(args, format);
        const int length = vsnprintf(output, capacity, format, args);
        va_end(args);
        if( length < 0 || (size_t)length >= capacity ) { output[0] = 0; return FALSE; }
        return TRUE;
    }
    inline BOOL Append(char* output, size_t capacity, const char* text)
    {
        if( !output || !capacity || !text ) return FALSE;
        const char* end = (const char*)memchr(output, 0, capacity);
        if( !end ) { output[0] = 0; return FALSE; }
        const size_t used = end - output;
        const size_t added = strlen(text);
        if( added >= capacity - used ) { output[0] = 0; return FALSE; }
        memcpy(output + used, text, added + 1);
        return TRUE;
    }
}
#endif

void CDbManager::ChangeBankPass( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead(lpDbOverlappedPlus->lpBuf,lpDbOverlappedPlus->uBufSize);
	char name[33]={0}, pin[5]={0}; u_long id=0;
	arRead.ReadString(name,sizeof(name)); arRead.ReadString(pin,sizeof(pin)); arRead>>id;
	if(arRead.IsOverrun() || arRead.GetRemaining()!=0 || !id || !CharacterQueryText::IsBankPin(pin))
	{ WriteLog("ChangeBankPass: invalid request"); m_pDbIOData->Free(lpDbOverlappedPlus); return; }
	if(!CharacterQueryText::Format(lpDbOverlappedPlus->szQuery,sizeof(lpDbOverlappedPlus->szQuery),"BANK_STR 'U', '%06d', '%02d', '%s'",id,g_appInfo.dwSys,pin) || !qry->Exec(lpDbOverlappedPlus->szQuery))
		WriteLog("ChangeBankPass: database update failed for player %lu",id);
	m_pDbIOData->Free(lpDbOverlappedPlus);
}

int passed=0;void check(bool v,const char* n){if(!v){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
template<class T>void put(std::vector<BYTE>& b,T x){auto p=(BYTE*)&x;b.insert(b.end(),p,p+sizeof(x));}
void str(std::vector<BYTE>& b,const std::string& x){put(b,(int)x.size());b.insert(b.end(),x.begin(),x.end());}
std::vector<BYTE> packet(std::string name="test",std::string pin="0123",u_long id=123){std::vector<BYTE> b;str(b,name);str(b,pin);put(b,id);return b;}
bool run(std::vector<BYTE> b,bool success,bool dbOK=true){CDbManager m;CQuery q;q.ok=dbOK;Request r{b.data(),b.size()};logged.clear();m.ChangeBankPass(&q,&r);return m.pool.frees==1&&q.calls==(success?1:0)&&(!success||q.query=="BANK_STR 'U', '000123', '01', '0123'")&&logged.find("0123")==std::string::npos;}
int main(){
 check(run(packet(),true),"valid PIN retains leading zero and SQL format");
 check(run(packet(),true,false),"DB failure frees once and omits PIN in log");
 check(run(packet("test","123"),false),"short PIN denied");
 check(run(packet("test","12345"),false),"long PIN denied");
 check(run(packet("test","a123"),false),"non-numeric PIN denied");
 check(run(packet("test","12'3"),false),"quote in PIN denied");
 check(run(packet("test",""),false),"empty PIN denied");
 check(run(packet("test","0123",0),false),"zero player ID denied");
 check(run(packet(std::string(33,'a')),false),"oversize name denied");
 auto b=packet();b.push_back(1);check(run(b,false),"trailing data denied");
 b=packet();for(size_t i=0;i<b.size();++i){std::vector<BYTE> t(b.begin(),b.begin()+i);if(!run(t,false))return 2;}check(true,"all truncated frame prefixes denied");
 check(!CharacterQueryText::IsBankPin(nullptr),"null PIN denied");
 char out[8]="stale";check(!CharacterQueryText::Format(out,sizeof(out),"%s","too long")&&!out[0],"truncated SQL text clears output");
 check(CharacterQueryText::Format(out,sizeof(out),"%s","1234567")&&!strcmp(out,"1234567"),"exact capacity SQL text");
 check(!CharacterQueryText::Append(out,sizeof(out),"x")&&!out[0],"append overflow clears output");
 printf("TOTAL %d\n",passed);
}
