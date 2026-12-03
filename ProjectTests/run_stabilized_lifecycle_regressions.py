"""Batch 025: stabilized lifecycle methods with native synchronization and synthetic cache/transport/serializer fixtures. No SQL or game processes."""
import importlib.util,json,pathlib,shutil,subprocess,sys,hashlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('native_helpers',ROOT/'Tests/run_native_regressions.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
STUBS=r'''
#include "StdAfx.h"
#include "ar.h"
#include <set>
#include <thread>
#include <atomic>
#include <algorithm>
using namespace std;
typedef DWORD DPID;
#define ERROR_ILLEGAL_ACCESS 107
#define ERROR_WARTIME 130
#define __MEM_RELEASE1209
#define __SSVRBANK
#define __GUILD0712
#define MAX_CHARACTER_LIST 3
#define SEX_MALE 0
#define SEX_FEMALE 1
#define JOB_VAGRANT 0
#define MI_MALE 11
#define MI_FEMALE 12
#define WI_WORLD_MADRIGAL 1
#define ERROR_FLYFF_DB_JOB_ING 133
#define FRESH_MODE 1
#define MAX_JOB 16
#define OT_MOVER 5
#define METHOD_NONE 0
struct CObj {static int GetMethod(){return METHOD_NONE;}};
#define SAFE_DELETE(p) do {delete p;p=NULL;}while(0)
static int checks=0,lockErrors=0,freed=0,deleted=0,queries=0,spawnCalls=0,logins=0,removals=0,guildRemovals=0;
static int lastError=0,errors=0;
static bool spawnValid=true;
static D3DXVECTOR3 spawn(10,20,30);
static string logs;
thread_local vector<int> held;
struct CMclCritSec {
 CRITICAL_SECTION section;int kind;
 CMclCritSec(int k=0):kind(k){InitializeCriticalSection(&section);}~CMclCritSec(){DeleteCriticalSection(&section);}
 void Enter(){if(kind==1&&find(held.begin(),held.end(),2)!=held.end())++lockErrors;EnterCriticalSection(&section);held.push_back(kind);}
 void Leave(){held.pop_back();LeaveCriticalSection(&section);}
};
struct CMclAutoLock {CMclCritSec& l;CMclAutoLock(CMclCritSec& v):l(v){l.Enter();}~CMclAutoLock(){l.Leave();}};
struct Bank {int value=0;void Clear(){value=0;}};
struct Record {DWORD value=0;void Serialize(CAr& ar){ar>>value;}};
struct CMover {
 DWORD m_idPlayer=0,m_dwGoldBank[3]={0},m_idPlayerBank[3]={0},m_dwFlyTime=0,m_dwWorldID=0,m_dwMode=0,state=0;
 char m_szName[32]={},m_szBankPass[5]={}; DWORD m_dwType=OT_MOVER; BOOL m_bPlayer=TRUE; int m_nJob=0; BYTE m_nSlot=0;
 float m_fAngle=0;D3DXVECTOR3 m_vPos;Bank m_Bank[3];Record m_UserTaskBar,m_Messenger;CMclCritSec m_AccessLock;
 CMover():m_AccessLock(3){}~CMover(){++deleted;}
 void Lock(){m_AccessLock.Enter();}void Unlock(){m_AccessLock.Leave();}void Access(){}
 void Serialize(CAr& ar){ar>>m_dwType>>m_bPlayer>>m_idPlayer;ar.ReadString(m_szName,sizeof(m_szName));ar>>m_nJob>>m_nSlot>>state;memset(m_szBankPass,0,sizeof(m_szBankPass));}
};
struct ACCOUNT_INFO {char szAccount[64],szPassword[64],szPlayer[64];};
struct DB_OVERLAPPED_PLUS {void* lpBuf;u_int uBufSize;ACCOUNT_INFO AccountInfo;char szQuery[40960];DPID dpid=1;};
typedef DB_OVERLAPPED_PLUS* LPDB_OVERLAPPED_PLUS;
struct Pool {void Free(LPDB_OVERLAPPED_PLUS){++freed;}};
struct CQuery {bool execute=true,fetch=true;int status=0;BOOL Exec(const char*){++queries;return execute;}BOOL Fetch(){return fetch;}int GetInt(const char* n){return !strcmp(n,"fError")?status:99;}};
struct Project {BOOL GetRandomBeginPos(DWORD,D3DXVECTOR3* p){++spawnCalls;*p=spawn;return spawnValid;}} prj;
struct App {DWORD dwSys=1;} g_appInfo;
struct Login {void SendError(int e,DPID){lastError=e;++errors;}template<class... T>void SendPlayerList(T...){++logins;}} g_dpLoginSrvr;
struct Database {template<class... T>void SendPlayerID(T...){}void SendRemovePlayerID(DWORD){++removals;}} g_DPDBSrvr;
struct Core {template<class... T>void SendDelPlayer(T...){++guildRemovals;}} g_dpCoreSrvr;
void WriteLog(const char* format,...){char b[1024];va_list args;va_start(args,format);vsnprintf(b,sizeof(b),format,args);va_end(args);logs+=b;logs+='\n';}
bool IsValidPlayerNameForDb(const char* value){return value&&*value;}
typedef set<string> SET_STRING;
struct CMyTrace {static const char* Key(const char* key){return key;}template<class... T>void Add(T...){}} g_MyTrace;
class CDbManager {
public:
 CMclCritSec m_AddRemoveLock,m_csSavePlayerset,s_cs;map<string,CMover*> m_2Mover;SET_STRING m_savePlayerset;
 map<string,ULONGLONG> m_saveVersions;set<u_long> m_retiredPlayerIds;map<u_long,string> m_ulong2str;Pool pool;Pool* m_pDbIOData=&pool;
 HANDLE m_hWait,m_hSaveSlots,m_hSaveReady;
 CDbManager():m_AddRemoveLock(1),m_csSavePlayerset(2),s_cs(0){m_hWait=CreateEvent(NULL,FALSE,FALSE,NULL);m_hSaveSlots=CreateSemaphore(NULL,64,64,NULL);m_hSaveReady=CreateEvent(NULL,TRUE,TRUE,NULL);}
 ~CDbManager(){for(auto& p:m_2Mover)delete p.second;CloseHandle(m_hWait);CloseHandle(m_hSaveSlots);CloseHandle(m_hSaveReady);}
 void CreatePlayer(CQuery*,LPDB_OVERLAPPED_PLUS);void RemovePlayer(CQuery*,LPDB_OVERLAPPED_PLUS);void RetirePlayerCache(u_long);void PostSavePlayer(char*);void FinishSavePublication(const std::string&,ULONGLONG);
 template<class... T>BOOL DBQryCharacter(char* sql,size_t cap,T...){return strcpy_s(sql,cap,"statement")==0;}
} g_DbManager;
class CDPDatabaseSrvr {public:void OnSavePlayer(CAr&,DPID,DPID,DPID,LPBYTE,u_long);};
'''
TESTS=r'''
void check(bool value,const char* label){++checks;if(!value){fprintf(stderr,"FAIL %s\n",label);exit(1);}}
void reset(){for(auto& p:g_DbManager.m_2Mover)delete p.second;g_DbManager.m_2Mover.clear();g_DbManager.m_savePlayerset.clear();g_DbManager.m_saveVersions.clear();g_DbManager.m_retiredPlayerIds.clear();g_DbManager.m_ulong2str.clear();freed=deleted=queries=spawnCalls=logins=removals=guildRemovals=errors=lastError=0;spawnValid=true;spawn=D3DXVECTOR3(10,20,30);logs.clear();}
void createPacket(CAr& ar,BYTE slot=0,BYTE sex=0,BYTE job=0){ar.WriteString("account");ar.WriteString("SECRET_PASSWORD");ar<<slot;ar.WriteString("Hero");ar<<(BYTE)0<<(BYTE)0<<(BYTE)0<<(BYTE)0<<(DWORD)0<<sex<<job<<(BYTE)0<<(DWORD)42;}
DB_OVERLAPPED_PLUS request(CAr& ar,int trim=0){DB_OVERLAPPED_PLUS r={};int size; r.lpBuf=ar.GetBuffer(&size);r.uBufSize=size-trim;strcpy(r.AccountInfo.szAccount,"account");return r;}
void deletePacket(CAr& ar,DWORD id){ar.WriteString("account");ar.WriteString("SECRET_PASSWORD");ar.WriteString("1234");ar<<id<<(DWORD)42;}
void savePacket(CAr& ar,const char* name){ar.WriteString(name);ar<<(DWORD)1<<D3DXVECTOR3(1,2,3)<<(DWORD)OT_MOVER<<(BOOL)TRUE<<(DWORD)7;ar.WriteString(name);ar<<(int)0<<(BYTE)0<<(DWORD)11<<(DWORD)12<<(DWORD)13<<(DWORD)14;}
CMover* cached(const char* name,DWORD id){auto* m=new CMover;m->m_idPlayer=id;strcpy_s(m->m_szName,name);strcpy_s(m->m_szBankPass,"0123");g_DbManager.m_2Mover[name]=m;return m;}
void extraLifecycle0(){reset();{auto* m=cached("Hero",7);g_DbManager.PostSavePlayer((char*)"Hero");CAr p;deletePacket(p,7);auto r=request(p);CQuery q;g_DbManager.RemovePlayer(&q,&r);check(queries==0&&g_DbManager.m_2Mover["Hero"]==m&&g_DbManager.m_savePlayerset.count("Hero")==1&&freed==1&&lastError==ERROR_FLYFF_DB_JOB_ING,"dirty save rejects deletion without losing pending state");g_DbManager.FinishSavePublication("Hero",1);auto retry=request(p);g_DbManager.RemovePlayer(&q,&retry);check(queries==1&&g_DbManager.m_2Mover.empty()&&g_DbManager.m_retiredPlayerIds.count(7)==1,"deletion succeeds after confirmed publication");}}
void extraLifecycle1(){reset();{auto* m=cached("Hero",7);check(WaitForSingleObject(g_DbManager.m_hSaveSlots,0)==WAIT_OBJECT_0,"simulate pending durable save");CAr p;deletePacket(p,7);auto r=request(p);CQuery q;g_DbManager.RemovePlayer(&q,&r);check(queries==0&&g_DbManager.m_2Mover["Hero"]==m&&freed==1,"outstanding durable job blocks deletion");ReleaseSemaphore(g_DbManager.m_hSaveSlots,1,NULL);auto retry=request(p);g_DbManager.RemovePlayer(&q,&retry);check(queries==1&&g_DbManager.m_2Mover.empty(),"retry succeeds after durable slot released");}}
void extraLifecycle2(){reset();{auto* m=cached("Hero",7);CAr p;savePacket(p,"Hero");int size;auto buf=p.GetBuffer(&size);CAr input(buf,size-1);CDPDatabaseSrvr d;d.OnSavePlayer(input,1,2,3,buf,size-1);check(m->state==0&&g_DbManager.m_savePlayerset.empty()&&!strcmp(m->m_szBankPass,"0123"),"truncated snapshot leaves cache and bank PIN unchanged");CAr valid(buf,size);d.OnSavePlayer(valid,1,2,3,buf,size);check(m->state==11&&g_DbManager.m_saveVersions["Hero"]==1&&!strcmp(m->m_szBankPass,"0123"),"valid retry publishes exactly once and preserves PIN");}}
void extraLifecycle3(){reset();{cached("Hero",7);CAr p;deletePacket(p,7);auto r=request(p);CQuery q;ResetEvent(g_DbManager.m_hSaveReady);g_DbManager.RemovePlayer(&q,&r);SetEvent(g_DbManager.m_hSaveReady);check(queries==0&&g_DbManager.m_2Mover.count("Hero")==1,"incomplete journal recovery blocks deletion");auto retry=request(p);g_DbManager.RemovePlayer(&q,&retry);check(queries==1&&g_DbManager.m_2Mover.empty(),"retry after recovery ready succeeds");}}
int main(){
 for(int mode=0;mode<4;++mode){reset();CAr p;createPacket(p,mode==0?3:0,mode==1?2:0,mode==2?1:0);auto r=request(p,mode==3?1:0);CQuery q;g_DbManager.CreatePlayer(&q,&r);check(queries==0&&spawnCalls==0&&freed==1&&errors==1,"invalid create request rejected before spawn/SQL and freed");}
 for(int mode=0;mode<4;++mode){reset();CAr p;createPacket(p);auto r=request(p);CQuery q;if(mode==0)spawnValid=false;else if(mode==1)spawn.x=numeric_limits<float>::quiet_NaN();else if(mode==2)spawn.y=numeric_limits<float>::infinity();else spawn.z=-numeric_limits<float>::infinity();g_DbManager.CreatePlayer(&q,&r);check(queries==0&&freed==1&&lastError==ERROR_FLYFF_DB_JOB_ING,"missing or nonfinite spawn fails closed");}
 for(BYTE sex=0;sex<2;++sex){reset();CAr p;createPacket(p,2,sex);auto r=request(p);CQuery q;q.execute=false;g_DbManager.CreatePlayer(&q,&r);check(queries==1&&spawnCalls==1&&freed==1,"valid create reaches SQL for both sexes and last valid slot");check(logs.find("SECRET_PASSWORD")==string::npos&&logs.find("statement")==string::npos,"failure log excludes credentials and SQL");}
 reset();{CAr p;createPacket(p);auto r=request(p);CQuery q;q.status=2;g_DbManager.CreatePlayer(&q,&r);check(lastError==ERROR_FLYFF_DB_JOB_ING&&logs.find("starter profile")!=string::npos,"starter profile error is not duplicate name");}
 for(int mode=0;mode<3;++mode){reset();cached("Hero",7);g_DbManager.m_ulong2str[7]="Hero";CAr p;deletePacket(p,7);auto r=request(p);CQuery q;if(mode==0)q.fetch=false;else if(mode==1)q.status=99;else q.status=1;g_DbManager.RemovePlayer(&q,&r);check(g_DbManager.m_2Mover.count("Hero")==1&&g_DbManager.m_retiredPlayerIds.empty()&&removals==0&&freed==1,"failed or unknown deletion never retires cache");}
 reset();{auto* a=cached("Hero",7);a->m_idPlayerBank[0]=7;a->m_idPlayerBank[1]=8;a->m_Bank[1].value=321;auto* b=cached("Sibling",8);b->m_idPlayerBank[0]=7;b->m_idPlayerBank[1]=8;b->m_Bank[0].value=99;b->m_Bank[1].value=456;g_DbManager.m_savePlayerset.insert("Hero");g_DbManager.m_saveVersions["Hero"]=5;
 atomic<bool> published(false);atomic<int> bankSnapshot(0);thread spool([&]{WaitForSingleObject(g_DbManager.m_hWait,INFINITE);CMclAutoLock cache(g_DbManager.m_AddRemoveLock);CMclAutoLock dirty(g_DbManager.m_csSavePlayerset);check(g_DbManager.m_2Mover.count("Hero")==1,"owner still cached until publication");bankSnapshot=a->m_Bank[1].value;published=true;g_DbManager.m_savePlayerset.erase("Hero");g_DbManager.m_saveVersions.erase("Hero");});
 g_DbManager.RetirePlayerCache(7);spool.join();check(published&&bankSnapshot==321&&g_DbManager.m_2Mover.count("Hero")==0,"pending sibling-bank snapshot published before primary free");check(g_DbManager.m_retiredPlayerIds.count(7)==1&&b->m_idPlayerBank[0]==0&&b->m_Bank[0].value==0&&b->m_idPlayerBank[1]==8&&b->m_Bank[1].value==456,"retirement clears only retired bank references");g_DbManager.PostSavePlayer((char*)"Hero");check(g_DbManager.m_savePlayerset.empty()&&g_DbManager.m_saveVersions.empty(),"late post cannot recreate removed dirty generation");}
 for(int mode=0;mode<2;++mode){reset();if(mode){cached("Hero",7);g_DbManager.m_retiredPlayerIds.insert(7);}CAr p;savePacket(p,"Hero");int size;auto buf=p.GetBuffer(&size);CAr input(buf,size);CDPDatabaseSrvr d;d.OnSavePlayer(input,1,2,3,buf,size);check(g_DbManager.m_savePlayerset.empty()&&(mode==0||g_DbManager.m_2Mover["Hero"]->state==0),"missing or retired OnSave rejected before mutation");}
 reset();{auto* m=cached("Hero",7);CAr p;savePacket(p,"Hero");int size;auto buf=p.GetBuffer(&size);CAr input(buf,size);CDPDatabaseSrvr d;d.OnSavePlayer(input,1,2,3,buf,size);check(m->state==11&&g_DbManager.m_savePlayerset.count("Hero")==1&&g_DbManager.m_saveVersions["Hero"]==1,"valid OnSave mutates and posts under cache ownership");}
 for(int status: {0,4}){reset();cached("Hero",7);g_DbManager.m_ulong2str[7]="Hero";CAr p;deletePacket(p,7);auto r=request(p);CQuery q;q.status=status;g_DbManager.RemovePlayer(&q,&r);check(g_DbManager.m_retiredPlayerIds.count(7)==1&&g_DbManager.m_2Mover.empty()&&removals==1&&freed==1,"verified D1 zero/four retires cache");}
 reset();{cached("Hero",7);g_DbManager.PostSavePlayer((char*)"Hero");const ULONGLONG captured=g_DbManager.m_saveVersions["Hero"];g_DbManager.PostSavePlayer((char*)"Hero");g_DbManager.FinishSavePublication("Hero",captured);check(g_DbManager.m_savePlayerset.count("Hero")==1&&g_DbManager.m_saveVersions["Hero"]==2,"concurrent update survives older publication completion");g_DbManager.FinishSavePublication("Hero",2);check(g_DbManager.m_savePlayerset.empty()&&g_DbManager.m_saveVersions.empty(),"matching publication clears dirty generation");thread stale([]{g_DbManager.FinishSavePublication("Hero",1);});stale.join();check(g_DbManager.m_savePlayerset.empty()&&g_DbManager.m_saveVersions.empty(),"stale completion cannot recreate erased dirty generation");}

 extraLifecycle0();
 extraLifecycle1();
 extraLifecycle2();
 extraLifecycle3();
 check(lockErrors==0,"cache-before-dirty lock order preserved");reset();printf("%d actual lifecycle assertions passed\n",checks);return 0;}
'''
def main():
 source=ROOT/'StabilizationSource/Program';build=ROOT/'Build/StabilizedLifecycleRegression';build.mkdir(parents=True,exist_ok=True)
 (build/'StdAfx.h').write_text(h.STDAFX);(build/'HeapMng.h').write_text(h.HEAP);(build/'D3DX9Math.h').write_text(h.DIRECTX);shutil.copyfile(source/'_Network/Misc/Include/ar.h',build/'ar.h')
 s=h.read(source/'_Database/DbManager.cpp');methods='\n'.join(h.function(s,x) for x in ['void CDbManager::CreatePlayer(','void CDbManager::RetirePlayerCache(','void CDbManager::RemovePlayer(','void CDbManager::PostSavePlayer( char* sPlayer )','void CDbManager::FinishSavePublication('])
 a=s.index('static const LONG SAVE_QUEUE_CAPACITY');b=s.index('void CDbManager::RemovePlayer(',a);methods=s[a:b]+'\n'+methods
 db=h.read(source/'DatabaseServer/DPDatabaseSrvr.cpp');methods+='\n'+h.function(db,'static BOOL ReadSaveSnapshot(')+'\n'+h.function(db,'void CDPDatabaseSrvr::OnSavePlayer(')
 cpp=build/'lifecycle.cpp';cpp.write_text(STUBS+'\n'+methods+'\n'+TESTS,encoding='latin1');cl,env=h.toolchain();exe=build/'lifecycle.exe'
 c=subprocess.run([str(cl),'/nologo','/std:c++17','/EHsc','/MT','/D_CRT_SECURE_NO_WARNINGS','/I'+str(build),str(cpp),str(source/'_Network/Misc/Src/ar.cpp'),'/Fe:'+str(exe),'/Fo'+str(build)+'\\'],cwd=build,env=env,capture_output=True,timeout=60)
 result={'compile_exit':c.returncode,'compile_output':(c.stdout+c.stderr).decode(errors='replace'),'source_sha256':{str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [source/'_Database/DbManager.cpp',source/'DatabaseServer/DPDatabaseSrvr.cpp']}}
 if c.returncode==0:
  t=subprocess.run([str(exe)],cwd=build,env=env,capture_output=True,timeout=30);result.update(test_exit=t.returncode,test_output=(t.stdout+t.stderr).decode(errors='replace'))
 (build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));return result.get('test_exit',c.returncode or 1)
if __name__=='__main__':sys.exit(main())
