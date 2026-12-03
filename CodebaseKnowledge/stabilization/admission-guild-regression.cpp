#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#define __MSVR
typedef unsigned DPID;
typedef unsigned long u_long;
const int MAX_GM_LEVEL=5, MAX_ACCOUNT=32, MAX_PASSWORD=32, ERROR_ILLEGAL_VER=1;
const DWORD PF_PENYA=4,PF_ITEM=8;
struct CGuildMember {int m_nMemberLv;};
struct CGuild {DWORD m_adwPower[MAX_GM_LEVEL]={0};CGuildMember member{0};CGuildMember* GetMember(u_long id){return id==10?&member:nullptr;}
BOOL	IsGetPenya( u_long idPlayer )	{	CGuildMember* member=GetMember(idPlayer); return member ? IsCmdCap(member->m_nMemberLv,PF_PENYA) : FALSE; }
BOOL	IsGetItem( u_long idPlayer )	{	CGuildMember* member=GetMember(idPlayer); return member ? IsCmdCap(member->m_nMemberLv,PF_ITEM) : FALSE; }
BOOL	IsCmdCap( int nMemberLv, DWORD dwPower )	{	return nMemberLv>=0 && nMemberLv<MAX_GM_LEVEL && (m_adwPower[nMemberLv]&dwPower) ? TRUE : FALSE;	}
};
struct CAr {std::vector<BYTE> bytes;size_t pos=0;bool over=false;
 CAr(const std::vector<BYTE>& x):bytes(x){}
 bool IsOverrun(){return over;}size_t GetRemaining(){return over?0:bytes.size()-pos;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){over=true;x=T{};pos=bytes.size();}else{memcpy(&x,bytes.data()+pos,sizeof(T));pos+=sizeof(T);}return *this;}
 bool ReadString(char* s,size_t cap){int n;*this>>n;if(over||n<0||(size_t)n>=cap||GetRemaining()<(size_t)n){over=true;*s=0;return false;}memcpy(s,bytes.data()+pos,n);s[n]=0;pos+=n;return true;}
};
const char* g_szMSG_VER="TEST";
struct CUser{DPID m_dpid=7;};
struct CMclAutoLock{CMclAutoLock(int&){}};
struct Manager{int m_AddRemoveLock=0,adds=0;bool allow=true,existing=false;CUser u;BOOL AddUser(const char*,DPID,DWORD){++adds;return allow;}CUser* GetUser(const char*){return existing?&u:nullptr;}}g_UserMng;
struct Client{int sends=0;void SendGetPlayerList(DPID,const char*,const char*,DWORD,u_long){++sends;}}g_dpDBClient;
void WriteError(const char*,...){} void WriteLog(const char*,...){}
struct CDPLoginSrvr{int dropped=0,errors=0;void DestroyPlayer(DPID){++dropped;}void SendError(int,DPID){++errors;}void GetPlayerAddr(DPID,char* s){strcpy_s(s,16,"127.0.0.1");}void OnAddConnection(CAr&,DPID);};
struct CUserTimer{DWORD m_dwDestroyTime=0;DPID m_dpidCache=1,m_dpidUser=2;void ScheduleDestory(DWORD);};
const DPID DPID_UNKNOWN=0xffffffff;

void CDPLoginSrvr::OnAddConnection( CAr & ar, DPID dpid )
{
char lpszAddress[16], lpszAccount[MAX_ACCOUNT], lpszPassword[MAX_PASSWORD], lpVer[32];
	DWORD dwAuthKey;

	// .masq//: SEC-03. Bounded reads; a bad length drops the socket before login.
	if( !ar.ReadString( lpVer, sizeof(lpVer) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	ar >> dwAuthKey;
	if( !ar.ReadString( lpszAccount, sizeof(lpszAccount) ) || !ar.ReadString( lpszPassword, sizeof(lpszPassword) ) )
	{
		DestroyPlayer( dpid );
		return;
	}
	DWORD dwID;
	ar >> dwID;
	if(ar.IsOverrun()||ar.GetRemaining()!=0||!lpszAccount[0]) { DestroyPlayer(dpid); return; }
	if(strcmp(lpVer,g_szMSG_VER)!=0) { SendError(ERROR_ILLEGAL_VER,dpid); return; }

	GetPlayerAddr( dpid, lpszAddress );

	CMclAutoLock Lock( g_UserMng.m_AddRemoveLock );
//	CUser* pUser	= g_UserMng.GetUser( lpszAccount );
/*
	if( pUser )
	{
		DestroyPlayer( pUser->m_dpid );
		g_UserMng.RemoveUser( pUser->m_dpid );
		TRACE( "^%s\n", lpszAccount );
	}
*/
//	if( NULL == pUser )
//	{
		if( g_UserMng.AddUser( lpszAccount, dpid, dwAuthKey ) )
		{
#ifdef __MSVR
			g_dpDBClient.SendGetPlayerList( dpid, lpszAccount, lpszPassword, dwAuthKey, (u_long)dwID );
#endif	// __MSVR
		}
		else
		{
			WriteError( "OnAddUser(): AddUser() return 0, %s", lpszAccount );
			CUser* pUser	= g_UserMng.GetUser( lpszAccount );
			if( pUser )
				DestroyPlayer( pUser->m_dpid );	// disconnect existing player
			else
//			{
				WriteLog( "OnAddUser(): pUser is NULL, %s", lpszAccount );	// ^
//				g_dpDBClient.SendCloseError( lpszAccount );
//			}
			DestroyPlayer( dpid );
		}
//	}
}
void CUserTimer::ScheduleDestory( DWORD dwDestoryTime  )
{
	m_dpidCache		= DPID_UNKNOWN;		// 다른 플레이어와 간섭되는 것을 방지시킨다.
	m_dpidUser		= DPID_UNKNOWN;

	m_dwDestroyTime = dwDestoryTime ? dwDestoryTime : 1; // zero is reserved for unscheduled
}
bool expired(DWORD now,DWORD deadline){return (LONG)(now - deadline) > 0;}

int passed=0;void check(bool v,const char* s){if(!v){printf("FAIL %s\n",s);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",s);}
template<class T>void push(std::vector<BYTE>& b,T v){auto p=(BYTE*)&v;b.insert(b.end(),p,p+sizeof(T));}
void str(std::vector<BYTE>& b,const std::string& s){push(b,(int)s.size());b.insert(b.end(),s.begin(),s.end());}
std::vector<BYTE> packet(std::string version="TEST",std::string account="sample"){std::vector<BYTE> b;str(b,version);push(b,(DWORD)42);str(b,account);str(b,"synthetic");push(b,(DWORD)1);return b;}
void reset(){g_UserMng=Manager{};g_dpDBClient=Client{};}
int main(){
 CGuild g;g.m_adwPower[0]=PF_PENYA|PF_ITEM;
 check(g.IsGetPenya(10)&&g.IsGetItem(10),"valid member permission");
 check(!g.IsGetPenya(99)&&!g.IsGetItem(99),"missing guild member denies permission");
 g.member.m_nMemberLv=-1;check(!g.IsGetPenya(10)&&!g.IsGetItem(10),"negative rank denies");
 g.member.m_nMemberLv=5;check(!g.IsGetPenya(10)&&!g.IsGetItem(10),"rank upper bound denies");
 g.member.m_nMemberLv=4;g.m_adwPower[4]=PF_ITEM;check(!g.IsGetPenya(10)&&g.IsGetItem(10),"last rank preserves mask");
 check(!g.IsCmdCap(0,0)&&!g.IsCmdCap(-1,PF_ITEM)&&!g.IsCmdCap(5,PF_ITEM),"invalid or empty mask denied");
 {reset();CDPLoginSrvr s;CAr a(packet());s.OnAddConnection(a,1);check(g_UserMng.adds==1&&g_dpDBClient.sends==1&&!s.dropped&&!s.errors,"valid login registers once");}
 {reset();CDPLoginSrvr s;CAr a(packet("WRONG"));s.OnAddConnection(a,1);check(g_UserMng.adds==0&&g_dpDBClient.sends==0&&s.errors==1,"version mismatch rejected before registration");}
 {reset();CDPLoginSrvr s;auto b=packet();b.pop_back();CAr a(b);s.OnAddConnection(a,1);check(!g_UserMng.adds&&s.dropped==1,"truncated login frame denied");}
 {reset();CDPLoginSrvr s;auto b=packet();b.push_back(0);CAr a(b);s.OnAddConnection(a,1);check(!g_UserMng.adds&&s.dropped==1,"extra login frame data denied");}
 {reset();CDPLoginSrvr s;CAr a(packet("TEST",""));s.OnAddConnection(a,1);check(!g_UserMng.adds&&s.dropped==1,"empty account denied");}
 {reset();CDPLoginSrvr s;CAr a(packet(std::string(32,'x')));s.OnAddConnection(a,1);check(!g_UserMng.adds&&s.dropped==1,"oversized version denied");}
 {reset();CDPLoginSrvr s;g_UserMng.allow=false;g_UserMng.existing=true;CAr a(packet());s.OnAddConnection(a,1);check(g_UserMng.adds==1&&!g_dpDBClient.sends&&s.dropped==2,"duplicate account retains existing teardown behavior");}
 {CUserTimer t;t.ScheduleDestory(0);check(t.m_dwDestroyTime==1&&t.m_dpidCache==DPID_UNKNOWN&&t.m_dpidUser==DPID_UNKNOWN,"timer zero reserved sentinel");t.ScheduleDestory(100);check(t.m_dwDestroyTime==100,"ordinary timer preserved");}
 check(!expired(100,100)&&expired(101,100)&&!expired(99,100),"deadline strict comparison preserved");
 check(!expired(0xfffffff0,5)&&expired(6,5)&&expired(2,0xfffffff0),"DWORD timer rollover");
 printf("TOTAL %d\n",passed);
}
