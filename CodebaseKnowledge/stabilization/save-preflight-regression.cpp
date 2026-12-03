#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <vector>
using std::map;using std::string;
typedef unsigned long u_long;typedef unsigned int u_int;typedef DWORD DPID;typedef char CHAR;
#define __NPP_050308
#define __SSVRBANK
#define __PERIODIC_0513
const DWORD OT_MOVER=5,MAX_JOB=16,MAX_CHARACTER_LIST=3,FRESH_MODE=4;
const int METHOD_NONE=0;
struct CObj{static int method;static int GetMethod(){return method;}};int CObj::method=0;
struct D3DXVECTOR3{float x,y,z;};
struct CAr{
 const BYTE* b;size_t n,pos=0;bool over=false;
 CAr(void* p,u_int sz):b((BYTE*)p),n(sz){}
 bool IsOverrun(){return over;}u_int GetRemaining(){return over?0:(u_int)(n-pos);}
 template<class T>CAr& operator>>(T& v){if(GetRemaining()<sizeof(T)){over=true;v=T{};}else{memcpy(&v,b+pos,sizeof(T));pos+=sizeof(T);}return *this;}
 char* ReadString(char* out,size_t cap){int sz;*this>>sz;if(over||sz<0||(size_t)sz>=cap||GetRemaining()<(u_int)sz){over=true;out[0]=0;return nullptr;}memcpy(out,b+pos,sz);out[sz]=0;pos+=sz;return out;}
};
struct Lock{int held=0;};struct CMclAutoLock{Lock& l;CMclAutoLock(Lock& x):l(x){++l.held;}~CMclAutoLock(){--l.held;}};
struct Part{DWORD data=0;void Serialize(CAr& ar){ar>>data;}};
struct CMover{
 char m_szName[32]={},m_szBankPass[5]={};
 DWORD m_idPlayer=0xffffffff,m_dwType=OT_MOVER,m_dwFlyTime=0,m_dwWorldID=0,m_dwMode=FRESH_MODE,m_dwPeriodicTick=999;
 BOOL m_bPlayer=FALSE;int m_nJob=-1,decoded=0,accesses=0;
 BYTE m_nSlot=0;float m_fAngle=9;D3DXVECTOR3 m_vPos={0,0,0};
 Part m_UserTaskBar,m_Messenger;Lock m_AccessLock;
 void Serialize(CAr& ar){++decoded;ar>>m_dwType>>m_bPlayer>>m_idPlayer;ar.ReadString(m_szName,sizeof(m_szName));ar>>m_nJob>>m_nSlot;memset(m_szBankPass,0,sizeof(m_szBankPass));}
 void Access(){++accesses;}
};
struct DbManager{
 Lock m_AddRemoveLock;struct LegacyMap:map<string,CMover*>{BOOL Lookup(const char* key,CMover*& value){auto i=find(key);if(i==end())return FALSE;value=i->second;return TRUE;}} m_2Mover;
 struct Retired{DWORD id=0;int count(DWORD p){return id==p;}}m_retiredPlayerIds;
 int posts=0;void PostSavePlayer(const char*){++posts;}
}g_DbManager;
int logs=0;void WriteLog(const char*){++logs;}
struct CDPDatabaseSrvr{void OnSavePlayer(CAr&,DPID,DPID,DPID,LPBYTE,u_long);};

static BOOL ReadSaveSnapshot(CAr& ar,CMover& target,u_long expectedId,const char* expectedName
#ifdef __SSVRBANK
	,BYTE expectedSlot
#endif
	)
{
	target.Serialize(ar);
	if(ar.IsOverrun() || !target.m_bPlayer || target.m_dwType!=OT_MOVER || target.m_idPlayer!=expectedId ||
		strcmp(target.m_szName,expectedName)!=0 || target.m_nJob<0 || target.m_nJob>=MAX_JOB) return FALSE;
#ifdef __SSVRBANK
	if(target.m_nSlot!=expectedSlot || target.m_nSlot>=MAX_CHARACTER_LIST) return FALSE;
#endif
	target.m_UserTaskBar.Serialize(ar); if(ar.IsOverrun()) return FALSE;
	target.m_Messenger.Serialize(ar); if(ar.IsOverrun()) return FALSE;
	ar>>target.m_dwFlyTime;
	return !ar.IsOverrun() && ar.GetRemaining()==0;
}

void CDPDatabaseSrvr::OnSavePlayer( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CHAR sPlayer[36]	= { 0, };
	DWORD dwWorldID;
	D3DXVECTOR3 vPos;
	BOOL bLogout = FALSE;

#ifdef __NPP_050308
	ar >> bLogout;
#endif

	ar.ReadString(sPlayer,sizeof(sPlayer));
#ifdef __S0105_ACCOUNT_CACHE
	BYTE nSlot;
	ar >> nSlot;
#endif // __S0105_ACCOUNT_CACHE
	ar >> dwWorldID >> vPos;
    if(ar.IsOverrun() || !sPlayer[0] || (bLogout!=FALSE && bLogout!=TRUE) ||
		!_finite(vPos.x)||!_finite(vPos.y)||!_finite(vPos.z)) return;
#ifdef __S0105_ACCOUNT_CACHE
    if( nSlot >= MAX_CHARACTER_LIST ) return;
#endif

	CMover* pMover = NULL;
	BOOL bFound;
	CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
#ifdef __MEM_RELEASE1209
	map<string, CMover*>::iterator it	= g_DbManager.m_2Mover.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Mover.end() ) )
	{
		pMover	= it->second;
		
	}
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE* AccountCache;
	map<string, ACCOUNT_CACHE*>::iterator it	= g_DbManager.m_2Account.find( sPlayer );
	if( bFound = ( it != g_DbManager.m_2Account.end() ) )
	{
		AccountCache	= it->second;
		pMover = AccountCache->pMover[nSlot];
	}
#else // __S0105_ACCOUNT_CACHE
	bFound	= g_DbManager.m_2Mover.Lookup( sPlayer, pMover );
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209

    if( !bFound || !pMover || g_DbManager.m_retiredPlayerIds.count(pMover->m_idPlayer) ) return;

	if(!lpBuf || CObj::GetMethod()!=METHOD_NONE || !ar.GetRemaining() || ar.GetRemaining()>uBufSize) return;
	const u_int remaining=ar.GetRemaining();
	LPBYTE snapshot=lpBuf+(uBufSize-remaining);
	CMclAutoLock moverLock(pMover->m_AccessLock);
	const u_long expectedId=pMover->m_idPlayer;
	char expectedName[sizeof(pMover->m_szName)]={0};
	if(strnlen(pMover->m_szName,sizeof(expectedName))>=sizeof(expectedName)) return;
	strcpy_s(expectedName,pMover->m_szName);
#ifdef __SSVRBANK
	const BYTE expectedSlot=pMover->m_nSlot;
#ifdef __S0105_ACCOUNT_CACHE
	if(expectedSlot!=nSlot) return;
#endif
#endif
	// Decode into an unattached DB-only mover first. No cache publication on malformed input.
	CMover pending;
	CAr preflight(snapshot,remaining);
	if(!ReadSaveSnapshot(preflight,pending,expectedId,expectedName
#ifdef __SSVRBANK
		,expectedSlot
#endif
		)) { WriteLog("OnSavePlayer: rejected malformed snapshot"); return; }
	// Replay the same checked wire bytes to preserve existing cache object identity and non-wire fields.
	char bankPass[sizeof(pMover->m_szBankPass)]; memcpy(bankPass,pMover->m_szBankPass,sizeof(bankPass));
	const BOOL applied=ReadSaveSnapshot(ar,*pMover,expectedId,expectedName
#ifdef __SSVRBANK
		,expectedSlot
#endif
		);
	memcpy(pMover->m_szBankPass,bankPass,sizeof(bankPass));
	if(!applied) { WriteLog("OnSavePlayer: validated replay failed; dirty publication suppressed"); return; }
	 pMover->m_fAngle=0.0f;
#ifdef __MEM_RELEASE1209
	pMover->Access();
#endif
#ifdef __S0105_ACCOUNT_CACHE
	if(bLogout) AccountCache->SetState(ACSTATE_INITIAL);
#endif
	pMover->m_dwWorldID		= dwWorldID;
	pMover->m_vPos	= vPos;
	
	// 여기서 MODE 변경-ATA2K
	pMover->m_dwMode &= ~FRESH_MODE;

#ifdef __S0105_ACCOUNT_CACHE
	for( int k = 0 ; k < 3 ; ++k )
	{
//		AccountCache->m_Bank[k] = pMover->m_Bank[k];
		AccountCache->m_Bank[k].Copy( pMover->m_Bank[k] );
		AccountCache->m_idPlayerBank[k] = pMover->m_idPlayerBank[k];
		AccountCache->m_dwGoldBank[k] = pMover->m_dwGoldBank[k];
	}
#endif // __S0105_ACCOUNT_CACHE

#ifdef __PERIODIC_0513
	if( bLogout )
		pMover->m_dwPeriodicTick	= 0;
#endif	// __PERIODIC_0513
	

#ifdef __S0105_ACCOUNT_CACHE
	g_DbManager.PostSavePlayer( sPlayer, nSlot );
#else // __S0105_ACCOUNT_CACHE
	g_DbManager.PostSavePlayer( sPlayer );
#endif // __S0105_ACCOUNT_CACHE
}


int passed=0;void check(bool b,const char* n){if(!b){printf("FAIL %s\n",n);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",n);}
template<class T>void put(std::vector<BYTE>& a,T v){BYTE* p=(BYTE*)&v;a.insert(a.end(),p,p+sizeof(v));}
void str(std::vector<BYTE>& a,const char* s){put(a,(int)strlen(s));a.insert(a.end(),s,s+strlen(s));}
std::vector<BYTE> packet(DWORD id=7,const char* name="Hero",BYTE slot=1,BOOL player=TRUE,DWORD type=OT_MOVER,int job=2,BOOL logout=TRUE,float pos=1){
 std::vector<BYTE> b;put(b,logout);str(b,"Hero");put(b,(DWORD)42);put(b,D3DXVECTOR3{pos,2,3});
 put(b,type);put(b,player);put(b,id);str(b,name);put(b,job);put(b,slot);put(b,(DWORD)123);put(b,(DWORD)234);put(b,(DWORD)345);return b;
}
void setup(CMover& m){g_DbManager.m_2Mover.clear();g_DbManager.m_retiredPlayerIds.id=0;g_DbManager.posts=0;CObj::method=METHOD_NONE;strcpy_s(m.m_szName,"Hero");strcpy_s(m.m_szBankPass,"0123");m.m_idPlayer=7;m.m_bPlayer=TRUE;m.m_nSlot=1;m.m_nJob=1;m.m_dwWorldID=1;m.m_dwFlyTime=12;g_DbManager.m_2Mover["Hero"]=&m;}
void run(std::vector<BYTE> b,bool raw=true){CDPDatabaseSrvr d;CAr ar(b.data(),(u_int)b.size());d.OnSavePlayer(ar,1,2,3,raw?b.data():nullptr,(u_long)b.size());}
bool unchanged(const CMover& m){return m.decoded==0&&m.m_idPlayer==7&&m.m_nJob==1&&m.m_dwWorldID==1&&m.m_dwFlyTime==12&&!strcmp(m.m_szBankPass,"0123")&&m.m_dwPeriodicTick==999&&g_DbManager.posts==0&&m.m_AccessLock.held==0&&g_DbManager.m_AddRemoveLock.held==0;}
bool reject(std::vector<BYTE> b){CMover m;setup(m);run(b);return unchanged(m);}
int main(){
 {CMover m;setup(m);run(packet());check(m.decoded==1&&m.m_idPlayer==7&&m.m_nJob==2&&m.m_dwWorldID==42&&m.m_vPos.z==3&&m.m_dwFlyTime==345&&m.m_UserTaskBar.data==123&&m.m_Messenger.data==234&&m.m_fAngle==0&&!(m.m_dwMode&FRESH_MODE)&&g_DbManager.posts==1,"valid snapshot applied once and published");check(!strcmp(m.m_szBankPass,"0123")&&m.m_dwPeriodicTick==0&&m.accesses==0&&m.m_AccessLock.held==0&&g_DbManager.m_AddRemoveLock.held==0,"bank PIN and cache ownership preserved on logout");}
 {CMover m;setup(m);run(packet(7,"Hero",1,TRUE,OT_MOVER,2,FALSE));check(m.m_dwPeriodicTick==999&&g_DbManager.posts==1,"non-logout preserves periodic state");}
 check(reject(packet(8)),"mismatched character ID rejected without cache mutation");
 check(reject(packet(7,"Other")),"mismatched character name rejected");
 check(reject(packet(7,"Hero",2)),"mismatched character slot rejected");
 check(reject(packet(7,"Hero",255)),"invalid slot rejected");
 check(reject(packet(7,"Hero",1,FALSE)),"non-player snapshot rejected");
 check(reject(packet(7,"Hero",1,TRUE,99)),"invalid object type rejected");
 check(reject(packet(7,"Hero",1,TRUE,OT_MOVER,MAX_JOB)),"invalid job rejected");
 check(reject(packet(7,"Hero",1,TRUE,OT_MOVER,-1)),"negative job rejected");
 check(reject(packet(7,"Hero",1,TRUE,OT_MOVER,2,9)),"invalid logout flag rejected");
 auto b=packet();b.push_back(99);check(reject(b),"extra frame byte rejected before publication");
 b=packet();for(size_t i=0;i<b.size();++i)if(!reject(std::vector<BYTE>(b.begin(),b.begin()+i)))return 2;check(true,"every truncated frame prefix leaves cache intact");
 {CMover m;setup(m);g_DbManager.m_retiredPlayerIds.id=7;run(packet());check(unchanged(m),"retired character cannot be updated");}
 {CMover m;setup(m);run(packet(),false);check(unchanged(m),"missing packet backing rejected");}
 {CMover m;setup(m);CObj::method=1;run(packet());check(unchanged(m),"partial serializer mode rejected");}
 printf("TOTAL %d\n",passed);
}
