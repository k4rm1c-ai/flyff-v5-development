"""Extract and execute actual SendPlayerCount with deterministic transport/config stubs."""
import argparse, importlib.util, json, pathlib, subprocess, hashlib, sys
REPAIR=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('native_helpers',REPAIR/'Tests/run_native_regressions.py')
helpers=importlib.util.module_from_spec(spec);spec.loader.exec_module(helpers)
STUBS=r'''
#include <windows.h>
#include <map>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using std::map;
#define NULL_ID 0xffffffff
#define DPID_UNKNOWN 0xffffffff
typedef DWORD DPID;
struct SERVER_DESC { DWORD dwParent,dwID; LONG lCount; };
typedef SERVER_DESC* LPSERVER_DESC;
struct Lock { int depth=0; void Enter(){++depth;} void Leave(){--depth;} };
struct Account { Lock m_AddRemoveLock; std::map<DWORD,DWORD> m_2IdofServer; } g_AccountMng;
struct Server { DWORD m_dwSizeofServerset=0; SERVER_DESC m_aServerset[128]; } g_dpSrvr;
struct CAr { std::vector<int> payload; CAr& operator<<(int value){payload.push_back(value);return *this;} void Write(void* data,size_t size){int* p=(int*)data;payload.insert(payload.end(),p,p+size/sizeof(int));} };
struct Sent { DWORD to;std::vector<int> payload; };
std::vector<Sent> sent;
int diagnostics=0;
void WriteLog(const char*,...){++diagnostics;}
void capture(CAr& ar,DWORD destination){sent.push_back({destination,ar.payload});}
#define BEFORESEND(ar,type) CAr ar
#define SEND(ar,owner,destination) capture(ar,destination)
class CDPDBSrvr { public:void SendPlayerCount(); };
'''
TESTS=r'''
int checks=0;
void check(bool value,const char* label){++checks;if(!value){printf("FAIL %s\n",label);exit(1);}}
void reset(){g_dpSrvr=Server();sent.clear();diagnostics=0;g_AccountMng.m_2IdofServer.clear();g_AccountMng.m_2IdofServer[41]=1;g_AccountMng.m_2IdofServer[42]=2;}
void root(DWORD id){auto& d=g_dpSrvr.m_aServerset[g_dpSrvr.m_dwSizeofServerset++];d={NULL_ID,id,0};}
void child(DWORD parent,int count){auto& d=g_dpSrvr.m_aServerset[g_dpSrvr.m_dwSizeofServerset++];d={parent,1,count};}
int main(){CDPDBSrvr server;
reset();root(1);server.SendPlayerCount();check(sent.size()==1&&sent[0].payload.size()==1&&sent[0].payload[0]==0,"zero children valid");
reset();root(1);for(int i=0;i<64;++i)child(1,100+i);server.SendPlayerCount();check(sent.size()==1&&sent[0].payload.size()==65&&sent[0].payload[0]==64&&sent[0].payload[64]==163,"64 children wire count and values");
reset();root(1);for(int i=0;i<65;++i)child(1,i);server.SendPlayerCount();check(sent.empty()&&diagnostics==1,"65 children rejected without send");
reset();root(1);child(1,99);root(2);server.SendPlayerCount();check(sent.size()==2&&sent[0].payload==std::vector<int>({1,99})&&sent[1].payload==std::vector<int>({0}),"trailing root valid with zero count");
reset();child(1,99);server.SendPlayerCount();check(sent.empty()&&diagnostics==1,"initial child rejected");
reset();g_dpSrvr.m_dwSizeofServerset=129;server.SendPlayerCount();check(sent.empty()&&diagnostics==1,"descriptor table overflow rejected");
reset();root(1);child(1,88);root(2);for(int i=0;i<65;++i)child(2,i);server.SendPlayerCount();check(sent.empty()&&diagnostics==1,"invalid later group sends no earlier partial update");
check(g_AccountMng.m_AddRemoveLock.depth==0,"lock balanced");printf("%d SendPlayerCount assertions passed\n",checks);return 0;}
'''
def main():
 p=argparse.ArgumentParser();p.add_argument('--source',type=pathlib.Path,default=REPAIR/'Source/Program/AccountServer/dpdbsrvr.cpp');p.add_argument('--build-dir',type=pathlib.Path,default=REPAIR/'Build/PlayerCountRegression');args=p.parse_args()
 build=args.build_dir.resolve();build.mkdir(parents=True,exist_ok=True)
 body=helpers.function(helpers.read(args.source),'void CDPDBSrvr::SendPlayerCount( void )')
 cpp=build/'player_count.cpp';cpp.write_text(STUBS+'\n'+body+'\n'+TESTS,encoding='latin1')
 cl,env=helpers.toolchain();exe=build/'player_count.exe'
 c=subprocess.run([str(cl),'/nologo','/EHsc','/std:c++14','/MT',str(cpp),'/Fe:'+str(exe),'/Fo'+str(build)+'\\'],cwd=build,env=env,capture_output=True,timeout=60)
 result={'source':str(args.source.resolve()),'source_sha256':hashlib.sha256(args.source.read_bytes()).hexdigest(),'compile_exit':c.returncode,'compile_output':(c.stdout+c.stderr).decode(errors='replace')}
 if c.returncode==0:
  t=subprocess.run([str(exe)],cwd=build,env=env,capture_output=True,timeout=15);result.update(test_exit=t.returncode,test_output=(t.stdout+t.stderr).decode(errors='replace'))
 (build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));return result.get('test_exit',c.returncode or 1)
if __name__=='__main__':sys.exit(main())
