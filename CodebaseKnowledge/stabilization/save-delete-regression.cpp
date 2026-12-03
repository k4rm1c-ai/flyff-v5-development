#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <set>
#include <map>
typedef unsigned long u_long;
#define __GUILD0712
#undef ERROR_ILLEGAL_ACCESS
#undef ERROR_NO_SUCH_GROUP
#undef ERROR_FLYFF_DB_JOB_ING
#undef ERROR_WARTIME
const int ERROR_ILLEGAL_ACCESS=1,ERROR_FLYFF_DB_JOB_ING=2,ERROR_NO_SUCH_GROUP=3,ERROR_WARTIME=4;
struct CAr{const BYTE* b;size_t n,p=0;bool over=false;CAr(const BYTE* x,size_t y):b(x),n(y){}
 size_t GetRemaining(){return over?0:n-p;}bool IsOverrun(){return over;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){over=true;x=T{};}else{memcpy(&x,b+p,sizeof(T));p+=sizeof(T);}return *this;}
 void ReadString(char* s,size_t cap){int len=0;*this>>len;if(over||len<0||(size_t)len>=cap||GetRemaining()<(size_t)len){over=true;s[0]=0;return;}memcpy(s,b+p,len);s[len]=0;p+=len;}
};
struct Lock{int held=0;void Enter(){++held;}void Leave(){--held;}};
struct CMclAutoLock{Lock& l;CMclAutoLock(Lock& x):l(x){l.Enter();}~CMclAutoLock(){l.Leave();}};
struct Request{const BYTE* lpBuf;size_t uBufSize;char szQuery[256]={};DWORD dpid=9;struct {char szAccount[32]={},szPassword[32]={};}AccountInfo;};
typedef Request* LPDB_OVERLAPPED_PLUS;
struct Pool{int frees=0;void Free(Request*){++frees;}};
struct App{DWORD dwSys=1;}g_appInfo;
struct Login{int errors=0,last=0,lists=0;void SendError(int e,DWORD){++errors;last=e;}void SendPlayerList(char*,char*,DWORD,DWORD){++lists;}}g_dpLoginSrvr;
struct Core{int sends=0;void SendDelPlayer(u_long,u_long){++sends;}}g_dpCoreSrvr;
struct DbServer{int sends=0;void SendRemovePlayerID(u_long){++sends;}}g_DPDBSrvr;
void WriteLog(const char*,...){}
Lock s_cs;
bool formatOk=true;
BOOL DBQryCharacter(char*,size_t,const char*,u_long,DWORD,char*,char*){return formatOk;}
struct CQuery{int execs=0;bool execOK=true,fetchOK=true;int status=0;BOOL Exec(const char*);BOOL Fetch(){return fetchOK;}int GetInt(const char* n){return strcmp(n,"fError")==0?status:99;}};
struct CDbManager{
 Pool pool;Pool* m_pDbIOData=&pool;Lock m_AddRemoveLock,m_csSavePlayerset;std::set<int> m_savePlayerset;std::map<u_long,int> m_ulong2str;
 HANDLE m_hSaveSlots=nullptr,m_hSaveReady=nullptr;int retires=0;
 void RetirePlayerCache(u_long){if(m_AddRemoveLock.held!=1||WaitForSingleObject(m_hSaveSlots,0)!=WAIT_TIMEOUT)exit(7);++retires;}
 void RemovePlayer(CQuery*,LPDB_OVERLAPPED_PLUS);
}g_DbManager;
BOOL CQuery::Exec(const char*){++execs;if(g_DbManager.m_AddRemoveLock.held!=1||WaitForSingleObject(g_DbManager.m_hSaveSlots,0)!=WAIT_TIMEOUT)exit(8);return execOK;}

static const LONG SAVE_QUEUE_CAPACITY=64;
class SaveQueueIdleReservation
{
	HANDLE slots; LONG acquired;
	SaveQueueIdleReservation(const SaveQueueIdleReservation&);
	SaveQueueIdleReservation& operator=(const SaveQueueIdleReservation&);
public:
	explicit SaveQueueIdleReservation(HANDLE handle):slots(handle),acquired(0)
	{
		if(slots) while(acquired<SAVE_QUEUE_CAPACITY && WaitForSingleObject(slots,0)==WAIT_OBJECT_0) ++acquired;
	}
	~SaveQueueIdleReservation() { if(acquired) ReleaseSemaphore(slots,acquired,NULL); }
	BOOL IsIdle() const { return acquired==SAVE_QUEUE_CAPACITY; }
};

void CDbManager::RemovePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	u_long idPlayer;
	char szNo[255] = {0,};
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount, sizeof(lpDbOverlappedPlus->AccountInfo.szAccount) );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword, sizeof(lpDbOverlappedPlus->AccountInfo.szPassword) );
	arRead.ReadString( szNo, sizeof(szNo) );

	arRead >> idPlayer;
	DWORD dwAuthKey;
	arRead >> dwAuthKey;
    if( arRead.IsOverrun() || arRead.GetRemaining()!=0 || !idPlayer )
    {
        g_dpLoginSrvr.SendError(ERROR_ILLEGAL_ACCESS, lpDbOverlappedPlus->dpid);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }

	// CHARACTER_STR 'D1',@im_idPlayer,@iserverindex,@iaccount (isblock)
	// CHARACTER_STR 'D1','000001','01','D'
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "D1", idPlayer, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, szNo )) { g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING,lpDbOverlappedPlus->dpid); m_pDbIOData->Free(lpDbOverlappedPlus); return; }

    int deletionStatus=-1;
#ifdef __GUILD0712
    u_long removedGuild=0;
#endif
    {
        CMclAutoLock cacheLock(m_AddRemoveLock);
        SaveQueueIdleReservation reservation(m_hSaveSlots);
        BOOL dirty=FALSE;
        { CMclAutoLock pendingLock(m_csSavePlayerset); dirty=!m_savePlayerset.empty(); }
        if(!m_hSaveReady || WaitForSingleObject(m_hSaveReady,0)!=WAIT_OBJECT_0 || !reservation.IsIdle() || dirty)
        {
            WriteLog("RemovePlayer: save pipeline busy; retry deletion for player %lu",idPlayer);
            g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING,lpDbOverlappedPlus->dpid);
            m_pDbIOData->Free(lpDbOverlappedPlus); return;
        }
        // All durable jobs have committed and retired, and no new cache save can publish.
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog("RemovePlayer: database operation failed for player %lu", idPlayer);
        g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING, lpDbOverlappedPlus->dpid);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

    if( !qry->Fetch() )
    {
        WriteLog("RemovePlayer: deletion result missing for player %lu", idPlayer);
        g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING, lpDbOverlappedPlus->dpid);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
    deletionStatus = qry->GetInt("fError");
    if( deletionStatus != 0 && deletionStatus != 4 )
    {
        WriteLog("RemovePlayer: deletion not confirmed for player %lu (status=%d)", idPlayer, deletionStatus);
        if( deletionStatus == 1 ) g_dpLoginSrvr.SendError(ERROR_NO_SUCH_GROUP, lpDbOverlappedPlus->dpid);
#ifdef __GUILD0712
        else if( deletionStatus == 3 ) g_dpLoginSrvr.SendError(ERROR_WARTIME, lpDbOverlappedPlus->dpid);
#endif
        else if( deletionStatus != 2 ) g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING, lpDbOverlappedPlus->dpid);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
#ifdef __GUILD0712
    removedGuild = deletionStatus == 4 ? qry->GetInt("fText") : 0;
#endif
    RetirePlayerCache(idPlayer);
    } // release queue reservation and cache lock before external notifications
#ifdef __GUILD0712
    if( deletionStatus == 4 ) g_dpCoreSrvr.SendDelPlayer(idPlayer, removedGuild);
#endif

	s_cs.Enter();
	m_ulong2str.erase( idPlayer );
	s_cs.Leave();

	g_DPDBSrvr.SendRemovePlayerID( idPlayer );
	g_dpLoginSrvr.SendPlayerList( lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, lpDbOverlappedPlus->dpid, dwAuthKey );
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}



int passed=0;void check(bool b,const char* s){if(!b){printf("FAIL %s\n",s);exit(1);}++passed;printf("PASS %s\n",s);}
template<class T>void put(std::vector<BYTE>& b,T n){const BYTE* p=(const BYTE*)&n;b.insert(b.end(),p,p+sizeof(n));}
void str(std::vector<BYTE>& b,const char* s){put(b,(int)strlen(s));b.insert(b.end(),s,s+strlen(s));}
std::vector<BYTE> packet(){std::vector<BYTE> b;str(b,"test");str(b,"synthetic");str(b,"0000");put(b,(u_long)7);put(b,(DWORD)9);return b;}
void reset(){auto& m=g_DbManager;if(m.m_hSaveSlots)CloseHandle(m.m_hSaveSlots);if(m.m_hSaveReady)CloseHandle(m.m_hSaveReady);m.m_hSaveSlots=CreateSemaphore(NULL,SAVE_QUEUE_CAPACITY,SAVE_QUEUE_CAPACITY,NULL);m.m_hSaveReady=CreateEvent(NULL,TRUE,TRUE,NULL);m.retires=0;m.pool.frees=0;m.m_savePlayerset.clear();m.m_ulong2str[7]=1;g_dpLoginSrvr=Login{};g_dpCoreSrvr=Core{};g_DPDBSrvr=DbServer{};formatOk=true;}
void run(CQuery& q,std::vector<BYTE> b){Request r{b.data(),b.size()};g_DbManager.RemovePlayer(&q,&r);}
bool idle(){SaveQueueIdleReservation r(g_DbManager.m_hSaveSlots);return r.IsIdle()!=FALSE;}
bool rejected(CQuery& q){return q.execs==0&&g_DbManager.retires==0&&g_DbManager.pool.frees==1&&g_dpLoginSrvr.errors==1&&g_DPDBSrvr.sends==0&&g_DbManager.m_AddRemoveLock.held==0;}
int main(){auto& m=g_DbManager;
 reset();{SaveQueueIdleReservation r(m.m_hSaveSlots);check(r.IsIdle()&&WaitForSingleObject(m.m_hSaveSlots,0)==WAIT_TIMEOUT,"idle queue exclusively reserved");}check(idle(),"reservation releases all permits");
 reset();WaitForSingleObject(m.m_hSaveSlots,0);{SaveQueueIdleReservation r(m.m_hSaveSlots);check(!r.IsIdle(),"active durable job prevents reservation");}ReleaseSemaphore(m.m_hSaveSlots,1,NULL);check(idle(),"partial acquisition restores permits");
 {SaveQueueIdleReservation r(NULL);check(!r.IsIdle(),"missing semaphore fails closed");}
 reset();{CQuery q;run(q,packet());check(q.execs==1&&m.retires==1&&m.pool.frees==1&&g_dpLoginSrvr.lists==1&&g_DPDBSrvr.sends==1&&m.m_ulong2str.count(7)==0&&idle(),"confirmed deletion retires only under exclusive reservation");}
 reset();{CQuery q;q.status=4;run(q,packet());check(m.retires==1&&g_dpCoreSrvr.sends==1&&idle(),"guild deletion confirmation retains notification");}
 reset();{m.m_savePlayerset.insert(1);CQuery q;run(q,packet());check(rejected(q)&&idle(),"dirty cache rejects deletion before SQL");}
 reset();{WaitForSingleObject(m.m_hSaveSlots,0);CQuery q;run(q,packet());check(rejected(q),"outstanding journal job rejects deletion");ReleaseSemaphore(m.m_hSaveSlots,1,NULL);check(idle(),"busy deletion does not lose permits");}
 reset();{ResetEvent(m.m_hSaveReady);CQuery q;run(q,packet());check(rejected(q)&&idle(),"incomplete recovery rejects deletion");}
 reset();{formatOk=false;CQuery q;run(q,packet());check(rejected(q)&&idle(),"format failure rejects before SQL");}
 reset();{CQuery q;q.execOK=false;run(q,packet());check(q.execs==1&&m.retires==0&&m.pool.frees==1&&idle(),"SQL failure preserves cache and releases reservation");}
 reset();{CQuery q;q.fetchOK=false;run(q,packet());check(q.execs==1&&m.retires==0&&m.pool.frees==1&&idle(),"missing result preserves cache");}
 reset();{CQuery q;q.status=1;run(q,packet());check(m.retires==0&&g_dpLoginSrvr.last==ERROR_NO_SUCH_GROUP&&idle(),"rejected delete preserves cache");}
 reset();{CQuery q;auto b=packet();b.pop_back();run(q,b);check(rejected(q)&&idle(),"truncated request never executes SQL");}
 CloseHandle(m.m_hSaveSlots);CloseHandle(m.m_hSaveReady);printf("TOTAL %d\n",passed);
}
