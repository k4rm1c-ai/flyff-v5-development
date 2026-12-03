#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <map>
#include <string>
#include <sql.h>
#include <sqlext.h>
typedef unsigned long u_long;
#define __V050322_CACHEQUEST
#define __S1008_BUG_MESSENGER
#define DEBUGOUT(x) ((void)0)
const int MAX_QUEST=100,MAX_COMPLETE_QUEST=300,QS_END=255,MAX_FRIEND=200,MAX_FRIENDSTAT=12;
struct QUEST{BYTE m_nState;WORD m_wTime,m_wId;BYTE m_nKillNPCNum[2];BYTE m_bPatrol:1,m_bReserve2:1,m_bReserve3:1,m_bReserve4:1,m_bReserve5:1,m_bReserve6:1,m_bReserve7:1,m_bReserve8:1;};
typedef QUEST* LPQUEST;
struct QuestProp{int m_nEndCondLimitTime=12;BOOL m_bRepeat=FALSE;};
struct QuestProps{QuestProp p;QuestProp* GetAt(int id){return id==999?nullptr:&p;}};
struct Project{QuestProps m_aPropQuest;} prj;
struct CAr{
 std::vector<BYTE> b;size_t pos=0;bool over=false;
 CAr(const std::vector<BYTE>& bytes):b(bytes){}
 bool IsOverrun()const{return over;} size_t GetRemaining()const{return over?0:b.size()-pos;}
 void OnOverrun(void*,size_t){over=true;pos=b.size();}
 void Read(void* dst,size_t count){if(count>GetRemaining()){OnOverrun(nullptr,0);return;}if(count)memcpy(dst,b.data()+pos,count);pos+=count;}
 template<class T>CAr& operator>>(T& x){x=T{};Read(&x,sizeof(T));return *this;}
};
struct FRIEND{DWORD dwUserId=0,dwState=0;LONG nJob=0;BYTE nSex=0;};
struct CMessenger{std::map<u_long,FRIEND> m_aFriend,m_adifferntFriend;DWORD m_dwMyState=0;
 BOOL AddFriend(u_long id,LONG job,BYTE sex,DWORD state){return m_aFriend.emplace(id,FRIEND{id,state,job,sex}).second;}
 BOOL AddDefferntFriend(u_long id){return m_adifferntFriend.emplace(id,FRIEND{id,0,0,0}).second;}
};
struct CMover{
 QUEST quests[MAX_QUEST]{};WORD completed[MAX_COMPLETE_QUEST]{};
 LPQUEST m_aQuest=quests;WORD* m_aCompleteQuest=completed;BYTE m_nQuestSize=0,m_nCompleteQuestSize=0;
 u_long m_idPlayer=123;CMessenger m_Messenger;
 LPQUEST FindQuest(int id){for(int i=0;i<m_nQuestSize;i++)if(quests[i].m_wId==id)return quests+i;return nullptr;}
 BOOL IsCompleteQuest(int id){for(int i=0;i<m_nCompleteQuestSize;i++)if(completed[i]==id)return TRUE;return FALSE;}
 BOOL SetQuest(int,int,LPQUEST);BOOL SetQuest(LPQUEST);BOOL __SetQuest(LPQUEST,LPQUEST);
 void ReadQuestArchive(CAr&);
};
struct Row {int id,sex,job,state;};
struct MockQuery{std::vector<Row> direct,reverse;bool failExec1=false,failExec2=false,failFetch1=false,failFetch2=false,ended=false;int phase=0;size_t pos=0;Row row{};
 BOOL Exec(const char* sql){phase=strstr(sql,"'S1'")?1:2;pos=0;ended=false;return phase==1?!failExec1:!failExec2;}
 BOOL Fetch(){auto& a=phase==1?direct:reverse;if(pos<a.size()){row=a[pos++];return TRUE;}ended=!(phase==1?failFetch1:failFetch2);return FALSE;}
 BOOL FetchReachedEnd()const{return ended;}
 int GetInt(const char* c){if(!strcmp(c,"f_idPlayer"))return row.id;if(!strcmp(c,"m_dwSex"))return row.sex;if(!strcmp(c,"m_nJob"))return row.job;return row.state;}
};
struct DB_OVERLAPPED_PLUS{BOOL bLoadFailed=FALSE;char szQuery[128];};
typedef DB_OVERLAPPED_PLUS* LPDB_OVERLAPPED_PLUS;
struct AppInfo{DWORD dwSys=1;}g_appInfo;
struct CDbManager{void GetMessengerFriend(CMover*,MockQuery*,LPDB_OVERLAPPED_PLUS);};
struct CQuery{
 enum {MAXCOL=4,COLUMN_TEXT_CAPACITY=12000};
 char* Col[MAXCOL]={};SQLLEN lCol[MAXCOL]={};int nCol=1;
 BOOL m_bUsesDefaultColumnBuffers=TRUE,m_bFetchReachedEnd=FALSE,m_bTransactionFailed=FALSE,m_bInTransaction=FALSE;
 SQLHSTMT hStmt=(SQLHSTMT)1;
 int FindCol(char* s){return strcmp(s,"field")? -1:1;}
 BOOL GetBoundedStr(char*,char*,size_t);BOOL GetBoundedStrOrNull(char*,char*,size_t);BOOL Fetch();
 BOOL FailOperation(){if(m_bInTransaction)m_bTransactionFailed=TRUE;return FALSE;}
};
static SQLRETURN simulatedFetch=SQL_NO_DATA;static bool simulatedTruncation=false;
extern "C" SQLRETURN SQL_API SQLFetch(SQLHSTMT){return simulatedFetch;}
extern "C" SQLRETURN SQL_API SQLGetDiagRec(SQLSMALLINT,SQLHANDLE,SQLSMALLINT record,SQLCHAR* state,SQLINTEGER*,SQLCHAR*,SQLSMALLINT,SQLSMALLINT*){if(record==1&&simulatedTruncation){memcpy(state,"01004",6);return SQL_SUCCESS;}return SQL_NO_DATA;}

BOOL CMover::SetQuest( int nQuestId, int nState, LPQUEST lpReturnQuest )
{
	if(nQuestId<0||nQuestId>65535||nState<0||nState>255||!m_aQuest||!m_aCompleteQuest) return FALSE;
	QUEST newQuest;
	ZeroMemory( &newQuest, sizeof( QUEST ) );
	newQuest.m_wId = nQuestId;
	newQuest.m_nState = nState;

	LPQUEST lpQuest = FindQuest( nQuestId );
	// 이미 완료된 케스트라면 세팅 실패 
	if( lpQuest == NULL && IsCompleteQuest( newQuest.m_wId ) )
		return FALSE;
	if( lpReturnQuest )
		memcpy( lpReturnQuest, &newQuest, sizeof( QUEST ) );
	return __SetQuest( lpQuest, &newQuest );
}
BOOL CMover::SetQuest( LPQUEST lpNewQuest )
{
	if(!lpNewQuest||!m_aQuest||!m_aCompleteQuest) return FALSE;
	LPQUEST lpQuest = FindQuest( lpNewQuest->m_wId );
	// 이미 완료된 케스트라면 세팅 실패 
	if( lpQuest == NULL && IsCompleteQuest( lpNewQuest->m_wId ) )
		return FALSE;
	return __SetQuest( lpQuest, lpNewQuest );
}
BOOL CMover::__SetQuest( LPQUEST lpQuest, LPQUEST lpNewQuest )
{
	if(!lpNewQuest||!m_aQuest||!m_aCompleteQuest||m_nQuestSize>MAX_QUEST) return FALSE;
	const WORD questId=lpNewQuest->m_wId;
	const bool finishing=lpNewQuest->m_nState==QS_END;
	// 퀘스트를 발견 못했으면 새로 추가한다.
	if( lpQuest == NULL )
	{
		if( m_nQuestSize >= MAX_QUEST )
		{
#ifndef __BEAST
			DEBUGOUT("SetQuestCnt : 퀘스트 초과");
#endif
			return NULL;
		}
#ifdef __CLIENT
#ifdef __V041122_MUSIC
		PlayMusic( BGM_EV_START );
#else
		PlayMusic( BGM_EVENT03 );
#endif
#endif
		if( m_nCompleteQuestSize < MAX_COMPLETE_QUEST && m_nCompleteQuestSize < 255 ) 
			lpQuest = &m_aQuest[ m_nQuestSize++ ];
		else
			return FALSE;

		QuestProp* pQuestProp = prj.m_aPropQuest.GetAt( lpNewQuest->m_wId );
		if( pQuestProp && pQuestProp->m_nEndCondLimitTime  )
			lpNewQuest->m_wTime = pQuestProp->m_nEndCondLimitTime;
#ifdef __WORLDSERVER
		// 타이머 초기화 
		m_timerQuestLimitTime.Reset();
#endif
	}
	else
	// 퀘스트 완료다. 그렇다면 캐쉬에서 뒤져서 제거하자 
	if( finishing )
	{
		QuestProp* pProp = prj.m_aPropQuest.GetAt(questId);
		if(!pProp) return FALSE;
		// 대신, 완료 궤스트 배열에 넣어 보관한다.
		if( m_nCompleteQuestSize < MAX_COMPLETE_QUEST && m_nCompleteQuestSize < 255 ) 
		{
			int i = 0;
for( i = 0; i < m_nQuestSize; i++ )
			{
				if( m_aQuest[ i ].m_wId == questId )
				{
					for( ; i < m_nQuestSize - 1; i++ )
					{
						m_aQuest[ i ] = m_aQuest[ i + 1 ];
					}
					m_nQuestSize--;
					break;
				}
			}
			
			// 퀘스트 타입이 의뢰소라면 완료 배열에 들어가지 않는다. 
			//if( pProp->m_nQuestType != QT_REQUEST && pProp->m_bRepeat == FALSE )
			if( pProp->m_bRepeat == FALSE )
				m_aCompleteQuest[ m_nCompleteQuestSize++ ] = questId; 
			lpQuest = NULL;
		}
		else
			return FALSE;
	}
	if( lpQuest )
		memcpy( lpQuest, lpNewQuest, sizeof( QUEST ) );

#ifdef __CLIENT
	if( finishing )
#ifdef __V041122_MUSIC
		PlayMusic( BGM_EV_END );
#else
		PlayMusic( BGM_EVENT04 );
#endif
#endif
	return TRUE;
}

void CMover::ReadQuestArchive(CAr& ar){
BYTE questCount=0;
				QUEST pendingQuests[MAX_QUEST];
				ar >> questCount;
				if(ar.IsOverrun()||questCount>MAX_QUEST||!m_aQuest||
					ar.GetRemaining()<(size_t)questCount*sizeof(QUEST))
				{ ar.OnOverrun(NULL,0); return; }
				ar.Read(pendingQuests,sizeof(QUEST)*questCount);
#ifdef __V050322_CACHEQUEST
				BYTE completedCount=0;
				WORD pendingCompleted[MAX_COMPLETE_QUEST];
				ar >> completedCount;
				if(ar.IsOverrun()||completedCount>MAX_COMPLETE_QUEST||!m_aCompleteQuest||
					ar.GetRemaining()<(size_t)completedCount*sizeof(WORD))
				{ ar.OnOverrun(NULL,0); return; }
				ar.Read(pendingCompleted,sizeof(WORD)*completedCount);
#endif
				if(ar.IsOverrun()) return;
				memcpy(m_aQuest,pendingQuests,sizeof(QUEST)*questCount);
				m_nQuestSize=questCount;
#ifdef __V050322_CACHEQUEST
				memcpy(m_aCompleteQuest,pendingCompleted,sizeof(WORD)*completedCount);
				m_nCompleteQuestSize=completedCount;
#endif
}
void CDbManager::GetMessengerFriend( CMover* pMover, MockQuery *qry, LPDB_OVERLAPPED_PLUS request )
{
	CMessenger pending;
	pending.m_dwMyState=pMover->m_Messenger.m_dwMyState;
	sprintf(request->szQuery,"MESSENGER_STR 'S1','%06d','%02d'",pMover->m_idPlayer,g_appInfo.dwSys);
	if(!qry->Exec(request->szQuery)) { request->bLoadFailed=TRUE; return; }
	while(qry->Fetch())
	{
		u_long id=(u_long)qry->GetInt("f_idPlayer");
		int sex=qry->GetInt("m_dwSex"),job=qry->GetInt("m_nJob");
		if(!id||id==pMover->m_idPlayer||sex<0||sex>255||job<0||
			pending.m_aFriend.size()>=MAX_FRIEND)
		{ request->bLoadFailed=TRUE; return; }
#ifdef __S1008_BUG_MESSENGER
		int state=qry->GetInt("m_dwState");
		if(state<0||state>=MAX_FRIENDSTAT||!pending.AddFriend(id,job,(BYTE)sex,(DWORD)state))
#else
		if(!pending.AddFriend(id,job,(BYTE)sex))
#endif
		{ request->bLoadFailed=TRUE; return; }
	}
	if(!qry->FetchReachedEnd()) { request->bLoadFailed=TRUE; return; }
	sprintf(request->szQuery,"MESSENGER_STR 'S2','%06d','%02d'",pMover->m_idPlayer,g_appInfo.dwSys);
	if(!qry->Exec(request->szQuery)) { request->bLoadFailed=TRUE; return; }
	while(qry->Fetch())
	{
		u_long id=(u_long)qry->GetInt("f_idPlayer");
		if(!id||id==pMover->m_idPlayer||pending.m_adifferntFriend.size()>=MAX_FRIEND||!pending.AddDefferntFriend(id))
		{ request->bLoadFailed=TRUE; return; }
	}
	if(!qry->FetchReachedEnd()) { request->bLoadFailed=TRUE; return; }
	pMover->m_Messenger.m_aFriend.swap(pending.m_aFriend);
	pMover->m_Messenger.m_adifferntFriend.swap(pending.m_adifferntFriend);
}

BOOL CQuery::GetBoundedStr(char *sCol, char *buf, size_t capacity)
{
	if( !buf || !capacity ) return FALSE;
	buf[0] = 0;
	if( !sCol || !m_bUsesDefaultColumnBuffers ) return FALSE;
	int n = FindCol(sCol);
	if( n < 1 || n > nCol || n > MAXCOL || !Col[n-1] ) return FALSE;
	const SQLLEN length = lCol[n-1];
	if( length < 0 || length >= COLUMN_TEXT_CAPACITY || (size_t)length >= capacity ) return FALSE;
	if( Col[n-1][length] != 0 || memchr(Col[n-1], 0, (size_t)length) ) return FALSE;
	memcpy(buf, Col[n-1], (size_t)length + 1);
	return TRUE;
}

BOOL CQuery::GetBoundedStrOrNull(char *sCol,char *buf,size_t capacity)
{
	if(!buf||!capacity) return FALSE;
	buf[0]=0;
	if(!sCol||!m_bUsesDefaultColumnBuffers) return FALSE;
	int col=FindCol(sCol);
	if(col<1||col>nCol||col>MAXCOL) return FALSE;
	if(lCol[col-1]==SQL_NULL_DATA)
	{
		if(capacity<5) return FALSE;
		memcpy(buf,"NULL",5); return TRUE;
	}
	return GetBoundedStr(sCol,buf,capacity);
}

BOOL CQuery::Fetch()
{
	m_bFetchReachedEnd = FALSE;
    if (!hStmt || m_bTransactionFailed) return FALSE;
	SQLRETURN result = SQLFetch( hStmt );

	switch( result )
	{
    case SQL_SUCCESS_WITH_INFO:
        // A truncated SQL_C_CHAR field must never become a valid partial save.
        for( SQLSMALLINT record = 1; ; ++record )
        {
            SQLCHAR state[6] = {0};
            SQLINTEGER nativeError = 0;
            SQLCHAR message[256] = {0};
            SQLSMALLINT messageLength = 0;
            SQLRETURN diagnostic = SQLGetDiagRec(SQL_HANDLE_STMT, hStmt, record,
                state, &nativeError, message, sizeof(message), &messageLength);
            if( !SQL_SUCCEEDED(diagnostic) ) break;
            if( strcmp((const char*)state, "01004") == 0 ) return FailOperation();
        }
    case SQL_SUCCESS:
        if( m_bUsesDefaultColumnBuffers )
            for( int column = 0; column < nCol; ++column )
                if( lCol[column] != SQL_NULL_DATA
                    && (lCol[column] < 0 || lCol[column] >= COLUMN_TEXT_CAPACITY) )
                    return FailOperation();
        return TRUE;

	case SQL_NO_DATA_FOUND:		// == SQL_NO_DATA
		m_bFetchReachedEnd = TRUE;
		return FALSE;
	}

#ifdef __INTERNALSERVER
	PrintDiag( NULL, SQL_HANDLE_STMT );
#endif

    if (m_bInTransaction) m_bTransactionFailed = TRUE;
	return FALSE;
}


static int passed=0;
void check(bool ok,const char* label){if(!ok){printf("FAIL %s\n",label);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",label);}
template<class T>void append(std::vector<BYTE>& b,const T& x){auto p=(const BYTE*)&x;b.insert(b.end(),p,p+sizeof(x));}
void fillCompleted(CMover& m,int count){m.m_nCompleteQuestSize=(BYTE)count;for(int i=0;i<count;i++)m.completed[i]=(WORD)(i+1000);}
void seed(CMover& m){m.m_nQuestSize=2;m.quests[0].m_wId=20;m.quests[0].m_nState=1;m.quests[1].m_wId=21;m.quests[1].m_nState=2;}
void checkFailedArchive(CMover& m,std::vector<BYTE> b,const char* name){BYTE n=m.m_nQuestSize,c=m.m_nCompleteQuestSize;WORD id=m.quests[0].m_wId;CAr a(b);m.ReadQuestArchive(a);check(a.IsOverrun()&&n==m.m_nQuestSize&&c==m.m_nCompleteQuestSize&&id==m.quests[0].m_wId,name);}
void messengerFixture(CMover& m){m.m_Messenger.AddFriend(1,1,0,2);m.m_Messenger.AddDefferntFriend(2);m.m_Messenger.m_dwMyState=3;}
void failedMessenger(MockQuery& q,const char* name){CMover m;messengerFixture(m);CDbManager db;DB_OVERLAPPED_PLUS req;db.GetMessengerFriend(&m,&q,&req);check(req.bLoadFailed&&m.m_Messenger.m_aFriend.size()==1&&m.m_Messenger.m_aFriend.count(1)&&m.m_Messenger.m_adifferntFriend.count(2)&&m.m_Messenger.m_dwMyState==3,name);}
int main(){
 {CMover m;seed(m);fillCompleted(m,254);check(m.SetQuest(20,QS_END,nullptr)&&m.m_nCompleteQuestSize==255&&m.completed[254]==20&&m.m_nQuestSize==1,"quest completion at byte boundary");
 check(!m.SetQuest(21,QS_END,nullptr)&&m.m_nCompleteQuestSize==255&&m.m_nQuestSize==1,"quest completion cannot wrap count");}
 {CMover m;seed(m);fillCompleted(m,255);check(!m.SetQuest(22,1,nullptr)&&m.m_nQuestSize==2,"new quest at completed capacity rejected");}
 {CMover m;seed(m);m.quests[0].m_wId=999;check(!m.SetQuest(999,QS_END,nullptr)&&m.m_nQuestSize==2&&m.quests[0].m_wId==999,"missing quest property leaves active state");}
 {CMover m;seed(m);m.quests[0].m_nState=QS_END;check(m.SetQuest(m.quests)&&m.completed[0]==20&&m.quests[0].m_wId==21,"aliasing quest completion uses original identity");}
 {CMover m;check(!m.SetQuest(-1,1,nullptr)&&!m.SetQuest(65536,1,nullptr)&&!m.SetQuest(1,256,nullptr)&&!m.SetQuest((LPQUEST)nullptr)&&m.m_nQuestSize==0,"quest ID state and null guards");}
 {CMover m;check(m.SetQuest(12,1,nullptr)&&m.m_nQuestSize==1&&m.quests[0].m_wTime==12,"valid timed quest creation");}
 {CMover m;seed(m);prj.m_aPropQuest.p.m_bRepeat=TRUE;check(m.SetQuest(20,QS_END,nullptr)&&m.m_nQuestSize==1&&m.m_nCompleteQuestSize==0,"repeat quest does not add completed record");prj.m_aPropQuest.p.m_bRepeat=FALSE;}
 {CMover m;seed(m);fillCompleted(m,3);QUEST q{};q.m_wId=55;q.m_nState=4;std::vector<BYTE> bytes;append(bytes,(BYTE)1);append(bytes,q);append(bytes,(BYTE)255);for(int i=0;i<255;i++)append(bytes,(WORD)(i+1));CAr ar(bytes);m.ReadQuestArchive(ar);check(!ar.IsOverrun()&&ar.GetRemaining()==0&&m.m_nQuestSize==1&&m.quests[0].m_wId==55&&m.m_nCompleteQuestSize==255&&m.completed[254]==255,"binary quest valid byte-count layout");
 checkFailedArchive(m,{101},"binary quest excess count rejected");
 checkFailedArchive(m,{1},"binary quest short active row rejected");
 std::vector<BYTE> shortCompleted;append(shortCompleted,(BYTE)1);append(shortCompleted,q);append(shortCompleted,(BYTE)2);append(shortCompleted,(WORD)1);checkFailedArchive(m,shortCompleted,"binary completed list truncation preserves both lists");
 CAr empty(std::vector<BYTE>{0,0});m.ReadQuestArchive(empty);check(!empty.IsOverrun()&&m.m_nQuestSize==0&&m.m_nCompleteQuestSize==0,"empty quest archive clears counts");}
 {CMover m;m.m_aQuest=nullptr;CAr a(std::vector<BYTE>{0,0});m.ReadQuestArchive(a);check(a.IsOverrun(),"missing quest allocation rejected");}
 {CMover m;messengerFixture(m);MockQuery q;q.direct={{4,0,1,2},{5,1,2,1}};q.reverse={{6,0,1,0}};CDbManager db;DB_OVERLAPPED_PLUS req;db.GetMessengerFriend(&m,&q,&req);check(!req.bLoadFailed&&m.m_Messenger.m_aFriend.size()==2&&m.m_Messenger.m_aFriend.at(4).dwState==2&&m.m_Messenger.m_adifferntFriend.count(6)&&m.m_Messenger.m_dwMyState==3,"messenger successful two-query commit");}
 {MockQuery q;q.failExec1=true;failedMessenger(q,"messenger first query failure preserves state");}
 {MockQuery q;q.direct={{4,0,1,2}};q.failFetch1=true;failedMessenger(q,"messenger direct fetch failure preserves state");}
 {MockQuery q;q.direct={{4,0,1,2}};q.failExec2=true;failedMessenger(q,"messenger reverse query failure preserves state");}
 {MockQuery q;q.direct={{4,0,1,2}};q.reverse={{5,0,1,0}};q.failFetch2=true;failedMessenger(q,"messenger reverse fetch failure preserves state");}
 {MockQuery q;q.direct={{4,0,1,2},{4,1,1,1}};failedMessenger(q,"messenger duplicate direct record");}
 {MockQuery q;q.reverse={{5,0,1,0},{5,0,1,0}};failedMessenger(q,"messenger duplicate reverse record");}
 {MockQuery q;q.direct={{4,0,1,12}};failedMessenger(q,"messenger invalid state");}
 {MockQuery q;q.direct={{123,0,1,0}};failedMessenger(q,"messenger self record");}
 {MockQuery q;for(int i=0;i<201;i++)q.reverse.push_back({1000+i,0,0,0});failedMessenger(q,"messenger reverse capacity");}
 {MockQuery q;q.direct={{4,256,1,0}};failedMessenger(q,"messenger sex byte narrowing");}
 {CMover m;messengerFixture(m);MockQuery q;CDbManager db;DB_OVERLAPPED_PLUS req;db.GetMessengerFriend(&m,&q,&req);check(!req.bLoadFailed&&m.m_Messenger.m_aFriend.empty()&&m.m_Messenger.m_adifferntFriend.empty(),"messenger empty results commit");}
 CQuery q;char out[8];char data[]="abc";q.Col[0]=data;q.lCol[0]=SQL_NULL_DATA;
 check(q.GetBoundedStrOrNull("field",out,sizeof(out))&&strcmp(out,"NULL")==0,"optional SQL NULL compatibility");
 check(!q.GetBoundedStr("field",out,sizeof(out)),"required SQL text still rejects NULL");
 check(!q.GetBoundedStrOrNull("field",out,4),"optional SQL NULL capacity");
 q.lCol[0]=3;check(q.GetBoundedStrOrNull("field",out,sizeof(out))&&strcmp(out,"abc")==0,"optional normal text uses bounded read");
 simulatedFetch=SQL_NO_DATA;check(!q.Fetch()&&q.m_bFetchReachedEnd,"fetch distinguishes clean exhaustion");
 simulatedFetch=SQL_ERROR;check(!q.Fetch()&&!q.m_bFetchReachedEnd,"fetch error clears clean exhaustion flag");
 simulatedFetch=SQL_SUCCESS;check(q.Fetch()&&!q.m_bFetchReachedEnd,"fetch successful row");
 simulatedFetch=SQL_SUCCESS_WITH_INFO;simulatedTruncation=true;check(!q.Fetch()&&!q.m_bFetchReachedEnd,"fetch truncated row is not clean exhaustion");
 simulatedTruncation=false;q.lCol[0]=12000;simulatedFetch=SQL_SUCCESS;check(!q.Fetch()&&!q.m_bFetchReachedEnd,"fetch excessive column length");
 printf("TOTAL %d\n",passed);
}
