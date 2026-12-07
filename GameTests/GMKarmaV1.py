"""Focused test of the native GM karma command, with isolated actors."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def main():
    source=(SRC/'_Interface/FuncTextCmd.cpp').read_text(encoding='latin1')
    a=source.index('static BOOL GMKarmaCommand(')
    b=source.index('\nBEGINE_TEXTCMDFUNC_MAP',a)
    handler=source[a:b]
    for cmd in ('AddKarma','DecKarma','SetKarma','ShowKarma'):
        assert 'ON_TEXTCMDFUNC(TextCmd_'+cmd+',' in source
    harness=r"""
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include "GMKarmaV1.h"
#define __WORLDSERVER
#define __NPP_050308
#define AUTH_GAMEMASTER 'L'
#define CHANGE_SLAUGHTER_SET 3
#define theLineFile 0
#define DPID_UNKNOWN 0xffffffffu
#define TRUE 1
using BOOL=int;using DWORD=uint32_t;
constexpr int FINISHED=1;
struct CString:std::string{
 using std::string::string;using std::string::operator=;
 CString()=default;CString(const std::string& s):std::string(s){}
 bool IsEmpty()const{return empty();}
 operator const char*()const{return c_str();}
};
struct CScanner{
 uintptr_t dwValue=0;std::vector<CString> args;size_t index=0;int tok=0;CString Token;bool error=false;
 void GetToken(){if(index>=args.size()){Token="";tok=FINISHED;}else{Token=args[index++];tok=0;}}
 bool HasTokenError(){return error;}
};
struct Lock{};
struct CMclAutoLock{CMclAutoLock(Lock&){}};
struct CUser{
 unsigned m_dwAuthorization='L',m_idPlayer=1,m_dpidCache=1,m_dwTimeout4Save=0;
 uint64_t m_expRevision=5,m_expCommittedRevision=5;
 bool m_expStateReady=true,m_expStaleDiscard=false,m_expLogoutPending=false,m_expAwaitingReceipt=false,m_expAwaitingCommit=false,dead=false,valid=true,world=true;
 struct {bool awaitingLoss=false,resolved=false;}m_expDeath;
 struct {bool active=false;}m_expPendingClaim;
 int karma=0,locked=0,updates=0;
 std::string name="GM";std::vector<std::string> messages;
 bool IsPlayer(){return true;}bool GetWorld(){return world;}bool IsDie(){return dead;}
 int GetKarma(){return karma;}const char* GetName(){return name.c_str();}
 void Lock(int){++locked;}void Unlock(int){--locked;}
 void ChangeSlaughter(int,void*,int n){karma=n;++updates;}
 void AddText(const char* t){messages.emplace_back(t);}
};
static bool IsValidObj(CUser* u){return u&&u->valid;}
CUser self,other;
struct Project{
 Lock m_AddRemoveLock;
 DWORD GetPlayerID(const char* s){return !_stricmp(s,"Karmic")?2:0;}
 CUser* GetUserByID(DWORD n){return n==2?&other:nullptr;}
}prj;
struct DB{bool reserved=false,claim=false;bool HasPkReservation179(DWORD){return reserved;}bool HasPkClaim180(DWORD){return claim;}}g_dpDBClient;
unsigned audits=0;
template<class...A>void WriteLog(const char*,A...){++audits;}
""" + handler + r"""
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static void call(GMKarmaV1::Mode m,std::initializer_list<CString> args){CScanner s;s.dwValue=(uintptr_t)&self;s.args=args;GMKarmaCommand(s,m);}
int main(){
 using namespace GMKarmaV1;
 other.name="Karmic";other.m_idPlayer=2;other.m_dwAuthorization='F';
 call(Add,{"1000"});CHECK(self.karma==1000);
 call(Add,{"Karmic","1000"});CHECK(other.karma==1000);
 call(Decrease,{"1000"});CHECK(self.karma==0);
 call(Decrease,{"Karmic","1000"});CHECK(other.karma==0);
 call(Set,{"5000"});CHECK(self.karma==5000);
 call(Set,{"Karmic","5000"});CHECK(other.karma==5000);
 call(Show,{});CHECK(self.messages.back()=="GM: karma 5000.");
 call(Show,{"Karmic"});CHECK(self.messages.back()=="Karmic: karma 5000.");
 call(Set,{"-","50000"});CHECK(self.karma==-50000);
 call(Set,{"Karmic","-","2060"});CHECK(other.karma==-2060);
 call(Decrease,{"1"});CHECK(self.karma==-50000);
 call(Add,{"Karmic","-","5"});CHECK(other.karma==-2060);
 call(Set,{"Karmic","50001"});CHECK(other.karma==-2060);
 call(Set,{"Karmic","10junk"});CHECK(other.karma==-2060);
 call(Set,{"Karmic","10","junk"});CHECK(other.karma==-2060);
 call(Set,{"Missing","10"});CHECK(other.karma==-2060);
 other.m_dwAuthorization='P';call(Set,{"Karmic","0"});CHECK(other.karma==-2060);other.m_dwAuthorization='F';
 self.m_dwAuthorization='F';call(Set,{"0"});CHECK(self.karma==-50000);self.m_dwAuthorization='L';
 other.m_expAwaitingCommit=true;call(Set,{"Karmic","0"});CHECK(other.karma==-2060);other.m_expAwaitingCommit=false;
 g_dpDBClient.reserved=true;call(Set,{"Karmic","0"});CHECK(other.karma==-2060);g_dpDBClient.reserved=false;
 other.m_expDeath.resolved=true;call(Set,{"Karmic","0"});CHECK(other.karma==-2060);other.m_expDeath.resolved=false;
 call(Set,{"Karmic","0"});CHECK(other.karma==0&&other.m_dwTimeout4Save==1);
 CHECK(self.locked==0&&other.locked==0&&audits==9);
 for(int i=-Limit;i<=Limit;++i){
  int parsed=0;CHECK(Parse(std::to_string(i).c_str(),parsed)&&parsed==i);
  int r=0;CHECK(Adjust(Set,0,i,r)&&r==i);
 }
 int v=0;CHECK(!Parse("999999999999999999",v)&&!Parse("1.5",v)&&!Parse("--10",v));
 CHECK(!Adjust(Add,INT_MAX,1,v)&&!Adjust(Set,INT_MIN,0,v));
 printf("PASS %u checks: actual command handler, simulated actors and scanner tokens\n",checks);return 0;
}
"""
    vcvars=Path(r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat')
    def run(arch):
        with TemporaryDirectory(prefix='fv5-karma-') as td:
            p=Path(td);(p/'fixture.cpp').write_text(harness,encoding='ascii')
            cmd=f'call "{vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (p/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=p,capture_output=True,text=True,timeout=90)
            print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('Karma test failed')
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
