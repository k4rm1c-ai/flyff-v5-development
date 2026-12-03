#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
typedef unsigned long u_long;
typedef DWORD DPID,OBJID;
const DPID DPID_UNKNOWN=0xffffffff,DPID_SERVERPLAYER=7;
const DWORD PACKETTYPE_CHANGEBANKPASS=123;
const int CHANGE_BANKPASS=9,APP_CONFIRM_BANK=10,APP_BANK_PASSWORD=11,TID_DIAG_0028=12;
const char* theLineFile="";
#define SAFE_DELETE(p) {delete (p); (p)=NULL;}
#define _T(x) (x)
struct CAr{
 std::vector<BYTE> b;size_t p=0;bool over=false;
 CAr(){} CAr(const std::vector<BYTE>& v):b(v){}
 bool IsOverrun(){return over;}size_t GetRemaining(){return over?0:b.size()-p;}void OnOverrun(void*,size_t){over=true;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){over=true;x=T{};}else{memcpy(&x,b.data()+p,sizeof(T));p+=sizeof(T);}return *this;}
 template<class T>CAr& operator<<(T x){const BYTE* q=(const BYTE*)&x;b.insert(b.end(),q,q+sizeof(x));return *this;}
 void ReadString(char* s,size_t cap){int len=0;*this>>len;if(over||len<0||(size_t)len>=cap||GetRemaining()<(size_t)len){over=true;s[0]=0;return;}memcpy(s,b.data()+p,len);s[len]=0;p+=len;}
 void WriteString(const char* s){*this<<(int)strlen(s);b.insert(b.end(),s,s+strlen(s));}
 LPBYTE GetBuffer(int* n){*n=(int)b.size();return b.data();}
};
#define BEFORESENDDUAL(ar,dw,d1,d2) CAr ar; int nBufSize; ar<<d1<<d2<<dw;
struct CDPDatabaseClient{
 BOOL accepted=TRUE;int calls=0;std::vector<BYTE> bytes;
 BOOL Send(LPVOID b,DWORD n,DPID to){++calls;if(to!=DPID_SERVERPLAYER)exit(9);bytes.assign((BYTE*)b,(BYTE*)b+n);return accepted;}
 BOOL SendChangeBankPass(const char*,const char*,u_long);
}g_dpDBClient;
struct CObj{bool valid=true;};
struct CUser:CObj{char m_szBankPass[5]="0123";u_long m_idPlayer=17;int locks=0,modes=0,last=-1;
 const char* GetName(){return "Test";}
 void Lock(const char*){++locks;}void Unlock(const char*){--locks;}
 void AddChangeBankPass(int n){++modes;last=n;}
};
bool IsValidObj(CObj* p){return p&&p->valid;}
struct UserMng{CUser* user=nullptr;CUser* GetUser(DPID,DPID){return user;}}g_UserMng;
int errors=0,logs=0;void WriteError(const char*){++errors;}void WriteLog(const char*,...){++logs;}
struct CDPSrvr{void OnChangeBankPass(CAr&,DPID,DPID,LPBYTE,u_long);};
struct Request{OVERLAPPED Overlapped={};BYTE lpBuf[64]={};u_long uBufSize=0;DPID dpid=0,dpidCache=0,dpidUser=0;int nQueryMode=0;};
typedef Request* LPDB_OVERLAPPED_PLUS;
struct Pool{int allocs=0,frees=0;bool fail=false;Request* live=nullptr;
 Request* Alloc(){++allocs;if(fail)return NULL;if(live)exit(8);return live=new Request;}
 void Free(Request* p){if(!p||p!=live)exit(7);++frees;delete p;live=nullptr;}
};
struct DbManager{Pool pool;Pool* m_pDbIOData=&pool;HANDLE m_hIOCPPut=nullptr;}g_DbManager;
struct CDPDatabaseSrvr{void OnChangeBankPass(CAr&,DPID,DPID,DPID,LPBYTE,u_long);};
struct CWndBank{};
struct CWndConfirmBank{int init=0;void Initialize(void*,int n){init=n;}};
struct CWndBankPassword{int mode=-1,init=0;void SetBankPassword(int m){mode=m;}void Initialize(void*,int n){init=n;}};
struct WndMng{CWndBank* m_pWndBank=nullptr;CWndConfirmBank* m_pWndConfirmBank=nullptr;CWndBankPassword* m_pWndBankPassword=nullptr;int messages=0;
 void OpenMessageBox(const char*){++messages;}
 void clear(){SAFE_DELETE(m_pWndBank);SAFE_DELETE(m_pWndConfirmBank);SAFE_DELETE(m_pWndBankPassword);messages=0;}
}g_WndMng;
struct Project{const char* GetText(int){return "test";}}prj;
struct CDPClient{void OnChangeBankPass(OBJID,CAr&);};

#define DB_COPY_PACKET( p, buf, size )	\
	do {	\
		if( (size) > sizeof( (p)->lpBuf ) )	\
		{	\
			WriteLog( "DB_COPY_PACKET: dropped %u byte packet", (u_long)(size) );	\
			g_DbManager.m_pDbIOData->Free( (p) );	\
			return;	\
		}	\
		memcpy( (p)->lpBuf, (buf), (size) );	\
	} while( 0 )
BOOL CDPDatabaseClient::SendChangeBankPass( const char* szName, const char *szNewPass, u_long uidPlayer )
{
	BEFORESENDDUAL( ar, PACKETTYPE_CHANGEBANKPASS, DPID_UNKNOWN, DPID_UNKNOWN );
	
	ar.WriteString( szName );
	ar.WriteString( szNewPass );
	ar << uidPlayer;

	LPBYTE buf=ar.GetBuffer(&nBufSize);
	return buf && nBufSize>0 && Send((LPVOID)buf,nBufSize,DPID_SERVERPLAYER);
}
void CDPSrvr::OnChangeBankPass( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	char szLastPass[10] ={0,};
	char szNewPass[10] ={0,};
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		ar.ReadString( szLastPass, sizeof( szLastPass ) );
		ar.ReadString( szNewPass, sizeof( szNewPass ) );

		if( ar.IsOverrun() || ar.GetRemaining()!=0 || strlen( szLastPass ) > 4 || strlen( szNewPass ) != 4 ||	// .masq//: SEC-09 new password is exactly 4 digits
			szNewPass[0] < '0' || szNewPass[0] > '9' || szNewPass[1] < '0' || szNewPass[1] > '9' || szNewPass[2] < '0' || szNewPass[2] > '9' || szNewPass[3] < '0' || szNewPass[3] > '9' )
		{
			WriteError("Invalid bank password change request");
			return;
		}

//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		// 여기서 비밀번호 확인작업
		if( 0 == strcmp( szLastPass, pUser->m_szBankPass ) )
		{
			// 패스워드가 바꿨으므로 DB와 클라이언트에 게 바뀠다고 보내줌
//			strncpy( pUser->m_szBankPass, szNewPass, 4 );
			if(g_dpDBClient.SendChangeBankPass(pUser->GetName(),szNewPass,pUser->m_idPlayer))
			{
				strcpy_s(pUser->m_szBankPass,szNewPass);
				pUser->AddChangeBankPass(1); // transport acceptance, not SQL acknowledgement
			}
			else
			{
				WriteError("Bank password change could not be sent");
				pUser->AddChangeBankPass(0);
			}
		}
		else
		{
			// 다시 입력하라고 알려줌
			// 패스워드가 틀렸음
			pUser->AddChangeBankPass( 0 );
		}
		pUser->Unlock( theLineFile );	// unlock1
	}
}
void CDPDatabaseSrvr::OnChangeBankPass( CAr & ar, DPID dpid, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	if(!lpBuf || !uBufSize) return;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = g_DbManager.m_pDbIOData->Alloc();
	if(!lpDbOverlappedPlus) { WriteLog("Bank password request allocation failed"); return; }
	DB_COPY_PACKET( lpDbOverlappedPlus, lpBuf, uBufSize );
	lpDbOverlappedPlus->uBufSize	= uBufSize;
	lpDbOverlappedPlus->dpid	= dpid;
	lpDbOverlappedPlus->dpidCache	= dpidCache;
	lpDbOverlappedPlus->dpidUser	= dpidUser;
	lpDbOverlappedPlus->nQueryMode	= CHANGE_BANKPASS;
	if(!PostQueuedCompletionStatus(g_DbManager.m_hIOCPPut,1,0,&lpDbOverlappedPlus->Overlapped))
	{
		WriteLog("Bank password request queue rejected");
		g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
	}	
}
void CDPClient::OnChangeBankPass( OBJID objid, CAr & ar )
{
	int nMode;
	ar >> nMode;
	if(ar.IsOverrun() || (nMode!=0 && nMode!=1)) { ar.OnOverrun(NULL,0); return; }

	SAFE_DELETE( g_WndMng.m_pWndBank );
	SAFE_DELETE( g_WndMng.m_pWndConfirmBank );
	SAFE_DELETE( g_WndMng.m_pWndBankPassword );
	if( nMode ) // 패스워드가 바꿨음..
	{
		g_WndMng.m_pWndConfirmBank = new CWndConfirmBank;
		g_WndMng.m_pWndConfirmBank->Initialize( NULL, APP_CONFIRM_BANK );
	}
	else	// 암호가 틀려서 못 바꿈
	{
		g_WndMng.m_pWndBankPassword = new CWndBankPassword;
		g_WndMng.m_pWndBankPassword->SetBankPassword( 1 );
		g_WndMng.m_pWndBankPassword->Initialize( NULL, APP_BANK_PASSWORD );				

		g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0028) ) );
//		g_WndMng.OpenMessageBox( "암호가 틀렸습니다. 다시 입력해주세요" );
	}
}

int passed=0;void check(bool b,const char* n){if(!b){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
void world(CUser& u,const char* old,const char* pin,bool truncated=false){g_UserMng.user=&u;CAr a;a.WriteString(old);a.WriteString(pin);if(truncated)a.b.pop_back();CDPSrvr w;w.OnChangeBankPass(a,1,2,NULL,0);}
void resetWorld(){g_dpDBClient=CDPDatabaseClient{};errors=0;}
void resetDb(){auto& d=g_DbManager;if(d.m_hIOCPPut)CloseHandle(d.m_hIOCPPut);if(d.pool.live)exit(6);d.pool=Pool{};d.m_hIOCPPut=nullptr;logs=0;}
void db(BYTE* b,u_long n){CAr a;CDPDatabaseSrvr d;d.OnChangeBankPass(a,4,5,6,b,n);}
void ui(int mode,bool truncated=false){CAr a;a<<mode;if(truncated)a.b.pop_back();CDPClient c;c.OnChangeBankPass(1,a);}
int main(){
 resetWorld();{CUser u;world(u,"0123","4567");check(!strcmp(u.m_szBankPass,"4567")&&u.last==1&&u.modes==1&&u.locks==0&&g_dpDBClient.calls==1,"accepted transport updates local PIN");CAr a(g_dpDBClient.bytes);DPID c=0,d=0;DWORD type=0,id=0;char name[32],pin[5];a>>c>>d>>type;a.ReadString(name,sizeof(name));a.ReadString(pin,sizeof(pin));a>>id;check(!a.IsOverrun()&&!a.GetRemaining()&&c==DPID_UNKNOWN&&d==DPID_UNKNOWN&&type==PACKETTYPE_CHANGEBANKPASS&&!strcmp(name,"Test")&&!strcmp(pin,"4567")&&id==17,"existing outgoing field ordering preserved");}
 resetWorld();{CUser u;g_dpDBClient.accepted=FALSE;world(u,"0123","4567");check(!strcmp(u.m_szBankPass,"0123")&&u.last==0&&u.locks==0&&g_dpDBClient.calls==1&&errors==1,"immediate send failure preserves old PIN");}
 resetWorld();{CUser u;world(u,"9999","4567");check(!strcmp(u.m_szBankPass,"0123")&&u.last==0&&!g_dpDBClient.calls&&u.locks==0,"wrong old PIN never sends");}
 resetWorld();{CUser u;world(u,"0123","abcd");check(!strcmp(u.m_szBankPass,"0123")&&!u.modes&&!g_dpDBClient.calls,"nonnumeric PIN denied");}
 resetWorld();{CUser u;world(u,"0123","4567",true);check(!strcmp(u.m_szBankPass,"0123")&&!u.modes&&!g_dpDBClient.calls,"truncated PIN denied");}
 resetDb();{BYTE b[4]={1,2,3,4};db(NULL,4);db(b,0);check(!g_DbManager.pool.allocs,"null or empty request never allocates");}
 resetDb();{BYTE b[4]={};g_DbManager.pool.fail=true;db(b,4);check(g_DbManager.pool.allocs==1&&!g_DbManager.pool.frees&&logs==1,"allocation failure handled");}
 resetDb();{BYTE b[65]={};db(b,65);check(g_DbManager.pool.allocs==1&&g_DbManager.pool.frees==1&&!g_DbManager.pool.live,"oversize request freed once");}
 resetDb();{BYTE b[4]={};db(b,4);check(g_DbManager.pool.allocs==1&&g_DbManager.pool.frees==1&&!g_DbManager.pool.live&&logs==1,"invalid completion port frees request");}
 resetDb();{BYTE b[4]={1,2,3,4};g_DbManager.m_hIOCPPut=CreateIoCompletionPort(INVALID_HANDLE_VALUE,NULL,0,0);db(b,4);DWORD bytes=0;ULONG_PTR key=0;LPOVERLAPPED ov=nullptr;Request* q=g_DbManager.pool.live;check(q&&GetQueuedCompletionStatus(g_DbManager.m_hIOCPPut,&bytes,&key,&ov,0)&&bytes==1&&key==0&&ov==&q->Overlapped&&!g_DbManager.pool.frees&&q->uBufSize==4&&q->dpid==4&&q->dpidCache==5&&q->dpidUser==6&&q->nQueryMode==CHANGE_BANKPASS&&!memcmp(q->lpBuf,b,4),"successful enqueue transfers exact request ownership");g_DbManager.pool.Free(q);}
 resetDb();g_WndMng.clear();g_WndMng.m_pWndBank=new CWndBank;auto* original=g_WndMng.m_pWndBank;ui(7);check(g_WndMng.m_pWndBank==original&&!g_WndMng.m_pWndConfirmBank&&!g_WndMng.messages,"invalid UI mode preserves window state");ui(1,true);check(g_WndMng.m_pWndBank==original&&!g_WndMng.m_pWndConfirmBank,"truncated UI mode preserves window state");
 ui(1);check(!g_WndMng.m_pWndBank&&g_WndMng.m_pWndConfirmBank&&g_WndMng.m_pWndConfirmBank->init==APP_CONFIRM_BANK&&!g_WndMng.messages,"success UI preserves existing transition");
 ui(0);check(!g_WndMng.m_pWndConfirmBank&&g_WndMng.m_pWndBankPassword&&g_WndMng.m_pWndBankPassword->mode==1&&g_WndMng.m_pWndBankPassword->init==APP_BANK_PASSWORD&&g_WndMng.messages==1,"failure UI preserves existing transition");g_WndMng.clear();
 printf("TOTAL %d\n",passed);
}
