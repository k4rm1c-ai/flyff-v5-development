/********************************************************************
	created:	2003/02/26
	created:	26:2:2003   16:49
	filename: 	c:\neurospace\program\_database\dbmanager.h
	file path:	c:\neurospace\program\_database
	file base:	dbmanager
	file ext:	h
	author:		Kim, pan-young
	
	purpose:	데이타 베이스 처리 클래스
*********************************************************************/

#ifndef _DB_MANAGER_H_
#define _DB_MANAGER_H_

#include "Query.h"
#include "SaveJournal.h"
#include "SaveDeliveryV1.h"
namespace TradeSavePairJournalV1 {struct Pair;}
#include "DPlay.h"
#include "Ar.h"
#include "DPMng.h"
#include "mempooler.h"
#include "misc.h"
#include "..\_Network\Objects\Obj.h"

const int	CHARACTERINFO_SIZE		= 8000;							// 캐릭터 구조체 크기
const DWORD DB_QUERY_TIME_LIMIT		= INFINITE;						// Database 쿼리 타임 아웃 한계(millisec)
//#if defined(__INTERNALSERVER)
//	const int	MAX_GETTHREAD_SIZE		= 1;
//	const int	MAX_PUTTHREAD_SIZE		= 1;
//	const int	MAX_UPDATETHREAD_SIZE	= 1;
//#else
	const int	MAX_GETTHREAD_SIZE		= 4;
	const int	MAX_PUTTHREAD_SIZE		= 4;
	const int	MAX_UPDATETHREAD_SIZE	= 1; // FIFO commits: no stale snapshot may overtake a newer one.
//#endif

const int	MAX_JOIN_SIZE			= 16;
const int	MAX_TASKBAR        = MAX_SHORTCUT_STRING * 2 + 44; 
const int	MAX_APPLETTASKBAR	 = MAX_TASKBAR * MAX_SLOT_APPLET; 
const int	MAX_ITEMTASKBAR    = MAX_TASKBAR * MAX_SLOT_ITEM_COUNT * MAX_SLOT_ITEM;   
const char	NullStr[2] = "$";

enum QUERYMODE
{ 
	DB_CONNECT, DB_THREAD_END, CREATEACCOUNT, CREATEPLAYER, LOGIN, 
	REMOVEPLAYER, SEL_ECT, SENDPLAYERLIST, JOIN, SAVEPLAYER, SAVECONCURRENTUSERNUMBER,
	SAVE_PLAY_TIME, LOG_PLAY_CONNECT, LOG_ITEM, LOG_PLAY_DEATH, LOG_LEVELUP, 
	LOG_SERVER_DEATH, LOG_UNIQUEITEM, LOG_QUEST,
	CREATE_GUILD, DESTROY_GUILD, ADD_GUILD_MEMBER, REMOVE_GUILD_MEMBER,
	UPDATE_GUILD_LOGO, UPDATE_GUILD_CONTRIBUTION, UPDATE_GUILD_NOTICE,
	UPDATE_GUILD_MEMBER_LEVEL, UPDATE_GUILD_AUTHORITY, UPDATE_GUILD_PENYA, GUILD_SETNAME,
	UPDATE_GUILD_REALPAY, GUILD_BANK_UPDAATE, GUILD_BANK_QUERY, GUILD_RANKING_UPDATE, GUILD_RANKING_UPDATE_DB,
	ADD_GUILD_VOTE, REMOVE_GUILD_VOTE, CLOSE_GUILD_VOTE, CAST_GUILD_VOTE, 
	LOG_GUILD_CREATE, LOG_GUILD_REMOVE,
	ACPT_GUILD_WAR, WAR_END, SURRENDER, WAR_DEAD, WAR_MASTER_ABSENT,
	REMOVE_FRIEND, ADD_PARTYNAME, CHANGE_BANKPASS, GAMEMA_CHAT,
	INSERT_FREQUENCY,
	LOG_PK_PVP,
	INSERT_TAG,				//쪽지 보내기 
	SCHOOL_REPORT,
	UPDATE_GUILD_CLASS, UPDATE_GUILD_NICKNAME,
	LOG_SCHOOL,
	QM_QUERYGUILDQUEST,
	QM_INSERTGUILDQUEST,
	QM_UPDATEGUILDQUEST,
	BS_TEST,
	QM_DELETEGUILDQUEST,
	WANTED_OP,
	QM_SET_PLAYER_NAME,
	QM_SNOOPGUILD,
};

typedef struct tagACCOUNT_INFO
{
	char	szAccount[36];
	char	szPassword[24];
	char	szPlayer[36];
	int		nPlayerSize;
	int		nPlayerSlot;
}	ACCOUNT_INFO, *LPACCOUNT_INFO;

typedef struct tagDB_OVERLAPPED_PLUS							// 확장 OVERLAPPED 구조체
{
	OVERLAPPED	Overlapped;
	int			nQueryMode;
	char		szQuery[40960];
	ACCOUNT_INFO	AccountInfo;
	BYTE		lpBuf[8192];
	u_long		uBufSize;
	DPID		dpid;
	DPID		dpidCache;
	DPID		dpidUser;
	CAr			Ar;
	DWORD		dwAuthKey;
	BOOL bLoadFailed; // owned by Join; nested loaders only report failure
}	DB_OVERLAPPED_PLUS,	*LPDB_OVERLAPPED_PLUS;

// .masq//: SEC-10 a packet bigger than lpBuf would overrun the overlapped pool. Drop it.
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

/*

	@iGu        		  	CHAR(2) 			, 
	@im_idPlayer			CHAR(6) 			= '000001',
	@iserverindex  			CHAR(2) 			= '01',
	@im_idGuild				CHAR(6)				= '000001',
	@im_szGuild				CHAR(16)			='',
	@iLv_1					INT 						=0,
	@iLv_2					INT 						=0,
	@iLv_3					INT 						=0,
	@iLv_4					INT 						=0,
	@im_nLevel				INT 						=0,
	@im_nGuildGold			INT 						=0,
	@im_nGuildPxp			INT 						=0,
	@im_nWin				INT 						=0,
	@im_nLose				INT 						=0,
	@im_nSurrender			INT 						=0,
	@im_dwLogo				INT 						=0,
	@im_szNotice			VARCHAR(127)	=''
*/

// 길드쿼리문장을 만든다.
struct GUILD_QUERYINFO
{
	LPCTSTR	pszType;
	u_long	idPlayer;
	u_long	idGuild;
	LPCTSTR	pszGuild;
	DWORD   dwLv1;
	DWORD   dwLv2;
	DWORD   dwLv3;
	DWORD   dwLv4;
	WORD	nLevel;
	int     nGuildGold;
	int     nGuildPxp;
	int     nWin;
	int		nLose;
	int     nSurrender;
	DWORD   dwLogo;
	int		nClass;
	LPCTSTR pszNotice;

	GUILD_QUERYINFO(LPCTSTR pszQueryType)
	{
		pszType = pszQueryType;
		idPlayer = 1;
		idGuild = 1;
		pszGuild = "";
		dwLv1 = dwLv2 = dwLv3 = dwLv4 = 0;
		nLevel = 0;
		nGuildGold = 0;
		nGuildPxp = 0;
		nWin = 0;
		nLose = 0;
		nSurrender = 0;
		dwLogo = 0;
		nClass = 0;
		pszNotice = "";
	};
};

// 길드 투표 쿼리문장을 만든다.
struct VOTE_QUERYINFO
{
	LPCTSTR		pszType;
	u_long		idVote;
	u_long		idGuild;
	LPCTSTR		pszTitle;
	LPCTSTR		pszQuestion;
	LPCTSTR		pszSelections[4];
	BYTE		cbSelection;

	VOTE_QUERYINFO(LPCTSTR pszQueryType)
	{
		pszType = pszQueryType;
		idVote = 0;
		idGuild = 0;
		pszTitle = "";
		pszQuestion = "";
		for( int i=0; i<4; ++i )
			pszSelections[i] = "";

		cbSelection = 0;
	};
}; 

// 길드 Log 쿼리문장을 만든다.
struct GUILDLOG_QUERYINFO
{
	LPCTSTR		pszType;			// 로그 타입
	u_long		idGuild;			// 길드 아이디
	u_long		idPlayer;			// 당한자
	u_long		idDoPlayer;			// 시킨자
	int			nGuildGold;			// 길드 골드
	int			nGuildPxp;			// 길드 Pxp
	int			nGuildLv;			// 길드 레벨
	int			nLevel;				// 당한자 레벨
	int 		nItem;				// 아이템 아이디 / 거래 페냐량
#ifdef __SL0722
	int			nAbilityOption;		// 아이템 옵션
	int			nItem_count;		// 거래 갯수
	int			nUniqueNo;			// 유니크 넘버
	LPCTSTR		pszTime;			// 시각
#endif // __SL0722
	LPCTSTR		pszGuildBank;		// 길드 뱅크
	LPCTSTR		pszState;
	
	GUILDLOG_QUERYINFO(LPCTSTR pszQueryType)
	{
		pszType = pszQueryType;
		idGuild = 0;	
		idPlayer = 0;	
		idDoPlayer = 0;	
		nGuildGold = 0;	
		nGuildPxp = 0;	
		nGuildLv = 0;	
		nLevel = 0;		
		nItem = 0;
#ifdef __SL0722
		nAbilityOption = 0;
		nItem_count = 0 ;
		nUniqueNo = 0;
		pszTime = "";
#endif // __SL0722
		pszGuildBank = "";
		pszState = "";
	};
}; 

#ifdef __SSVRBANK
struct ADDBANK_QUERYINFO
{
	LPCTSTR		pszType;
	u_long		idPlayer;
	LPCTSTR		pszBank;
	LPCTSTR		pszBankIndex;
	LPCTSTR		pszObjIndexBank;
	DWORD		dwGoldBank;

	ADDBANK_QUERYINFO( LPCTSTR pszQueryType )
	{
		pszType = pszQueryType;
		idPlayer = 0;
		pszBank = "";
		pszBankIndex = "";
		pszObjIndexBank = "";
		dwGoldBank = 0;
	};
};
#endif // __SSVRBANK

struct WAR_QUERYINFO
{
	LPCTSTR	pszType;
	u_long	idWar;
	u_long	idGuild;
	u_long	idPlayer;
	u_long	f_idGuild;
	int		nWinPoint;
	int		f_nWinPoint;
	char	iState;

	WAR_QUERYINFO( LPCTSTR pszQueryType )
	{
		pszType = pszQueryType;
		idWar	= 0;
		idGuild		= 0;
		iState	= '0';
		f_idGuild	= 0;
		idPlayer	= 0;
		nWinPoint	= 0;
		f_nWinPoint	= 0;
	};
};

///////////////////////////////////////////////////////////////////////
// WANTED_QUERYINFO
///////////////////////////////////////////////////////////////////////

// 길드 투표 쿼리문장을 만든다.
struct WANTED_QUERYINFO
{
	LPCTSTR		pszType;
	u_long		idPlayer;
	int			nGold;
	long		nEnd;
	char		szMsg[WANTED_MSG_MAX + 1];

	WANTED_QUERYINFO(LPCTSTR pszQueryType)
	{
		pszType = pszQueryType;
		idPlayer = 0;
		nGold = 0;
		nEnd = 0;
		szMsg[0] = '\0';
	};
}; 




///////////////////////////////////////////////////////////////////////
// ACCOUNT_CACHE
///////////////////////////////////////////////////////////////////////

#ifdef __S0105_ACCOUNT_CACHE

enum ACSTATE
{
	ACSTATE_INITIAL,		// 초기상태 
	ACSTATE_LOADED,			// 로드된 상태 
	ACSTATE_LOGOUT,			// 유저가 게임을 종료한 상태 
};

struct ACCOUNT_CACHE
{
#ifdef _DEBUG
	std::vector< ACSTATE >			m_history;
#endif

	ACSTATE							m_state;
	time_t							m_tmLogout;
    DWORD m_loginAuthKey;
	BOOL							bActive[3];
	CMover*							pMover[3];
	u_long							m_idPlayerBank[3];
	CItemContainer< CItemElem  >	m_Bank[ 3 ] ;
	DWORD							m_dwGoldBank[ 3 ];
	
	void	Init();
	void	Clear();
	void	ClearMover( BYTE nSlot, u_long idPlayer );
	void    SetState( ACSTATE state );
	void	DumpHistory();
};

inline void ACCOUNT_CACHE::Init()
{
	SetState( ACSTATE_INITIAL );
	m_tmLogout = 0;
    m_loginAuthKey=0;

	int i = 0;
for( i = 0 ; i < 3 ; ++i )
	{
		bActive[i] = FALSE;
		pMover[i] = NULL;
		m_Bank[i].SetItemContainer( ITYPE_ITEM, MAX_BANK ) ;
		m_dwGoldBank[i] = 0;
		m_idPlayerBank[i] = 0;
	}
};

inline void ACCOUNT_CACHE::Clear()
{
	int i = 0;
for( i = 0 ; i < 3 ; ++i )
	{
		SAFE_DELETE( pMover[i] );
	}
};

inline void ACCOUNT_CACHE::ClearMover( BYTE nSlot, u_long idPlayer )
{
	m_Bank[nSlot].Clear();
	m_dwGoldBank[nSlot]	= 0;
	bActive[nSlot]	= FALSE;
	m_idPlayerBank[nSlot]	= idPlayer;
	SAFE_DELETE( pMover[nSlot] );
}

inline void ACCOUNT_CACHE::SetState( ACSTATE state )
{
#ifdef _DEBUG
	m_history.push_back( state );
#endif 
	m_state = state;
}

#ifdef _DEBUG
inline void ACCOUNT_CACHE::DumpHistory()
{
	TRACE("DUMP: ");

	int nCount = m_history.size();
	for( int i=0; i<nCount; ++i )
	{
		TRACE("%d ", m_history[i] );
	}

	TRACE("\nDUMP END");
}
#endif // _DEBUG

#endif // __S0105_ACCOUNT_CACHE

#ifdef __TOOMANY_PENDINGLOG1115
#define	MAX_PENDING		1024
#endif	// __TOOMANY_PENDINGLOG1115

#ifdef __MEM_RELEASE1209
#include <map>
using	namespace	std;
#else	// __MEM_RELEASE1209
typedef CMyMap2<CMover*>	C2Mover;
typedef CMyBucket2<CMover*> CMoverBucket;
#endif	// __MEM_RELEASE1209
typedef	set<string>			SET_STRING;
typedef map<u_long, string>	ULONG2STRING;

#ifdef __NEWGUILD
class CGuildMng;
#endif	// __NEWGUILD

class CDbManager
{

public:
#ifdef __MEM_RELEASE1209
	map<string, CMover*>	m_2Mover;
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
	map<string, ACCOUNT_CACHE*>	m_2Account;
#else // __S0105_ACCOUNT_CACHE
	C2Mover			m_2Mover;
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209
	
	CMclCritSec		m_AddRemoveLock;
	ULONG2STRING	m_ulong2str;
	ULONG2STRING	m_2PartyNamePtr;
	CMclCritSec		m_joinLock;
	char			m_aszJoin[MAX_JOIN_SIZE][MAX_PLAYER];
	int				m_nJoin;
	CMclCritSec		m_csSavePlayerset;
    CMclCritSec m_csJournalPublish; // Persist and IOCP enqueue order across producers
    CMclCritSec m_csSaveDelivery; // acquired before cache lock; worker never holds cache lock here
    SaveDeliveryV1::Book<PLAYER_SAVE_JOB> m_saveDelivery;
	map<string, ULONGLONG> m_saveVersions; // protected by m_csSavePlayerset
    map<DWORD, ExpBox125::Tag> m_pendingExpBoxTags; // protected by m_AddRemoveLock
    set<u_long> m_retiredPlayerIds; // protected by m_AddRemoveLock
    void RetirePlayerCache(u_long idPlayer);
    void FinishSavePublication(const std::string& name, ULONGLONG version);
#ifdef __S0105_ACCOUNT_CACHE
	map<string, int>	m_savePlayerset;
	ULONG2STRING	m_2AccountPtr;
#else // __S0105_ACCOUNT_CACHE
	SET_STRING		m_savePlayerset;
#endif // __S0105_ACCOUNT_CACHE
	HANDLE			m_hIOCPGet;
	HANDLE			m_hIOCPPut;
	HANDLE			m_hIOCPUpdate;
	HANDLE			m_hIOCPGuild;			// 길드 업뎃용 
#ifdef __S1108_BACK_END_SYSTEM
	HANDLE			m_hWorker;
	HANDLE			m_hCloseWorker;
#endif // __S1108_BACK_END_SYSTEM

	MemPooler<DB_OVERLAPPED_PLUS>*	m_pDbIOData;
	
#ifdef __S0105_ACCOUNT_CACHE
	MemPooler<ACCOUNT_CACHE>*		m_pAccountMemPooler;
#endif // __S0105_ACCOUNT_CACHE
#ifdef __J0826
	CMclCritSec		m_csCreatePlayer;
#endif	// __J0826

#ifdef __NEWGUILD
//	GUILD_RANKING	m_Ranking[RANK_END][];
#endif

public:
	static CDbManager & GetInstance();
	~CDbManager();

	void	SendPlayerList( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	Join( CQuery* qry, CQuery* qry1, CQuery* qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	CreatePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __S0105_ACCOUNT_CACHE
	void	PostSavePlayer( char* sPlayer, BYTE nSlot );
#else // __S0105_ACCOUNT_CACHE
	void	PostSavePlayer( char* sPlayer );
#endif // __S0105_ACCOUNT_CACHE
    BOOL BuildPlayerSave(CMover* pMover, PLAYER_SAVE_JOB& job, char* szQuery, size_t queryCapacity);
    BOOL BuildFencedSave(CMover* pMover, const ExpBox125::SaveEnvelope& envelope, PLAYER_SAVE_JOB& job);
    enum SAVE_RESULT { SAVE_RETRY=0, SAVE_APPLIED=1, SAVE_DUPLICATE=2, SAVE_STALE=3 };
    SAVE_RESULT ExecutePlayerSave(CQuery& query, const PLAYER_SAVE_JOB& job);
    // Internal transaction body; caller owns a single active SQL transaction and
    // native snapshot lock. Never call directly from a network handler.
    SAVE_RESULT ExecutePlayerSaveBody(CQuery& query, const PLAYER_SAVE_JOB& job);
    SAVE_RESULT ExecuteTradeSavePair(CQuery& query,const BYTE tradeId[16],
                                    const PLAYER_SAVE_JOB& first,const PLAYER_SAVE_JOB& second);
    BOOL PublishSaveWithReservedSlot(PLAYER_SAVE_JOB*& job,BOOL sendReceipt=FALSE);
    BOOL TryPublishImmutableSave(PLAYER_SAVE_JOB*& job,BOOL sendReceipt=FALSE);
    // Only an authenticated paired snapshot receiver may call this entry.
    BOOL TryPublishTradePair(TradeSavePairJournalV1::Pair*& pair);
    BOOL PairSchemaReady(CQuery& query);
    void ProcessTradePair(CQuery& query,TradeSavePairJournalV1::Pair* pair,bool startupReplay);

	void	RemovePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	SavePlayTime( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );	
	void	LogItem(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	ChangeBankPass( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	Gamema_Chat( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	SerializePlayerID( CAr & ar );
	u_long	GetPlayerID( LPCSTR lpszPlayer );
	BOOL	OpenPlayerID( void );
	BOOL	GetPartyName( void );
	BOOL	SetMessenger( void );
	BOOL	GetMyPartyName( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, u_long uidPlayer, char * szPartyName );
	void	SaveConcurrentUserNumber( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );

#ifdef __J0315
	void	InsertFrequency( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __J0315
#ifdef __NEWGUILD
	void	CreateGuild( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	DestroyGuild( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	AddGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	RemoveGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	OpenGuild( void );
//	void	OpenGuildBank(DPID dpid);
	void	UpdateGuildMemberLv( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );

#ifdef __ADDNEWGUILD
	void	UpdateGuildClass( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildNickName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif // __ADDNEWGUILD

#ifdef __TOOMANY_PENDINGLOG1115
	static	LONG	m_lPending;
	static	BOOL	IsTooManyPending( void );
	static	void	AddPending( void )	{	InterlockedIncrement( &m_lPending );	}
	static	void	ReleasePending( void )	{	InterlockedDecrement( &m_lPending );	}
#endif	// __TOOMANY_PENDINGLOG1115

	void	UpdateGuildLogo( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildContribution( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildNotice( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildAuthority( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildPenya( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildRealPay( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildSetName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	UpdateGuildBankUpdate( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	OpenQueryGuildBank( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	OpenQueryGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	
	void	AddGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	RemoveGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	CloseGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	CastGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __GUILDWAR
	void	AcptWar( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __SL0722
	void	WarEnd( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#else // __SL0722
	void	WarEnd( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif // __SL0722
	void	Surrender( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	WarDead( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	WarMasterAbsent( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __GUILDWAR

#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
	void	UpdateGuildRanking( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#	ifdef __H0809_GUILDRANK__
	void	UpdateGuildRankingDB( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#	endif//__H0809_GUILDRANK__
#endif

	void	RemoveFriend( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	AddPartyName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	BOOL	CreateDbWorkers( void );
	void	CloseDbWorkers( void );
	void	GetThread( void );
	void	PutThread( void );
	void	SPThread( void );
	void	UpdateThread( void );
	void	GuildThread( void );
#ifdef __S1108_BACK_END_SYSTEM
	void	BackSystem( void );
#endif // __S1108_BACK_END_SYSTEM
#ifdef __S0105_ACCOUNT_CACHE
	void	GetBank( BOOL bCache, ACCOUNT_CACHE* AccountCache, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, int nSlot, u_long uidPlayer );
#else // __S0105_ACCOUNT_CACHE
	void	GetBank( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, int nSlot );
#endif // __S0105_ACCOUNT_CACHE
	void	GetInventory( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void GetInventoryForList(CMover* pMover,CQuery* qry,LPDB_OVERLAPPED_PLUS request);
	void	GetEquipment( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetTaskBar( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetCardCube( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetBaseCharacter( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, DWORD dwAuthorization );
	void	GetSkill( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetJobLv( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetQuest( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetSMMode( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetSKillInfluence( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifndef __AEONCRM
	void	SaveBank( CMover* pMover, CItemContainer< CItemElem  >*  PlayerBank, char* szBank, char* szapIndex_Bank, char* szdwObjIndex_Bank );
	BOOL SaveContainerChecked(CItemContainer<CItemElem>& container,char* items,size_t itemCapacity,char* indexes,size_t indexCapacity,char* objects,size_t objectCapacity);
#endif // __AEONCRM

	static	UINT	_GetThread( LPVOID pParam );
	static	UINT	_PutThread( LPVOID pParam );
	static	UINT	_SPThread( LPVOID pParam );
	static	UINT	_UpdateThread( LPVOID pParam );
	static	UINT	_GuildThread( LPVOID pParam );
#ifdef __S1108_BACK_END_SYSTEM
	static  UINT	_BackSystem( LPVOID pParam );
#endif // __S1108_BACK_END_SYSTEM
	void	Clear( void );

	BOOL	DBQryCharacter( char* qryCharacter, size_t queryCapacity, char* Gu, u_long idPlaeyr, int nserverindex, char* szAccount = '\0', char* szName = '\0',
		int nPlayerslot = 0, DWORD dwWorldID = 0, DWORD dwIndex = 0, float vPos_x = 0.0f, float vPos_y = 0.0f,
		float vPos_z = 0.0f, char* szCharacterKey = '\0', DWORD dwSkinSet = 0, DWORD dwHairMesh = 0, DWORD dwHairColor = 0,
		DWORD dwHeadMesh = 0, DWORD dwSex = 0, float vScale_x = 0.0f, DWORD dwMotion = 0, float fAngle = 0.0f,
		int nHitPoint = 0, int nManaPoint = 0, int nFatiguePoint = 0, DWORD dwRideItemIdx = 0, DWORD dwGold = 0,
		int nJob = 0, char* szActMover = '\0', int nStr = 0, int nSta = 0, int nDex = 0,
		int nInt = 0, int nLevel = 0, EXPINTEGER nExp1 = 0, EXPINTEGER nExp2 = 0, char* szJobSkill = '\0',
		char* szLicenseSkill = '\0', char* aJobLv = '\0', DWORD dwExpertLv = 0, int nidMarkingWorld = 0, float vMarkingPos_x = 0.0f,
		float vMarkingPos_y = 0.0f, float vMarkingPos_z = 0.0f, int nRemainGP = 0, int nRemainLP = 0, int nFlightLv = 0,
		int nFxp = 0, int nTxp = 0, char* szQuestCntArray = '\0', char szAuthority = 'F', DWORD dwMode = 0,
		int nidparty = 0, int nNumKill = 0, int nidMuerderer = 0, int nSlaughter = 0, int nFame = 0,
		EXPINTEGER nDeathExp = 0, int nDeathLevel = 0, DWORD dwFlyTime = 0, DWORD dwMessengerState = 0,
		int nTotalPlayTime = 0, char* szCard = '\0', char* szIndex_Card = '\0', char* szObjIndexCard = '\0', char* szCube = '\0',
		char* szIndex_Cube = '\0', char* szObjIndex_Cube = '\0', char* szInventory = '\0', char* dzapIndex = '\0', char* szadwEquipment = '\0',
		char* szdwObjIndex = '\0', char* szSlotApplet = '\0', char* szSlotItem = '\0', char* szSlotQueue = '\0', int nActionPoint = 0,
		char* szBank = '\0', char* m_apIndex_Bank = '\0', char* sadwObjIndex_Bank = '\0', DWORD dwGoldBank = 0,
		int nFuel = 0
#ifdef __XACCFUEL0708
		, int tmAccFuel = 0
#endif // __XACCFUEL0708
#ifdef __SM_CODE_0729SAVE		
		, char* szSMTime = '\0'
#endif // __SM_CODE_0729SAVE
#ifdef __SSKILLINFLUENCE
		, char* szSkillInfluence = '\0'
#endif // __SSKILLINFLUENCE
#ifdef __11_MONTH_JOB_PRO
		, DWORD m_dwSkillPoint = 0
#endif // __11_MONTH_JOB_PRO
#ifdef __V050322_CACHEQUEST
		, char* m_aCompleteQuest = '\0'
#endif // __V050322_CACHEQUEST
								
		);
	void	DBQryLog( char* qryLog, char* Gu, u_long idPlayer, int nserverindex, EXPINTEGER nExp1 = 0, int nLevel = 0,
						  int nJob = 0, int JobLv = 0, int FlightLv = 0, int nStr = 0, int nDex = 0,
						  int nInt = 0, int nSta = 0, int nRemainGP = 0, int nRemainLP = 0, char szState = 'A',
						  int WorldID = 0, char* szkilled_szName = '\0', float vPos_x = 0.0f, float vPos_y = 0.0f, float vPos_z = 0.0f,
						  int nAttackPower = 0, int nMax_HP = 0, char *uGetidPlayer = '\0', DWORD dwGold = 0, int nRemainGold = 0,
						  int nItem_UniqueNo = 0, char *szItem_Name = '\0', int Item_durability = 0, int Item_count = 0, int ItemAddLv = 0,
						  char* szStart_Time = '\0', int TotalPlayerTime = 0, char *szRemoteIP = '\0', int nQuest_Index = 0, u_long uKill_idPlayer = 0 );	

#ifdef __NEWGUILD
	void	DBQryGuild( char* szSql, const char* szType, u_long idPlayer = 0, u_long idGuild = 0, const char* szGuild = "" );
	void	DBQryGuild( char* szSql, const GUILD_QUERYINFO & info);
	void	DBQryVote( char* szSql, const VOTE_QUERYINFO& info );
	void	DBQryGuildLog( char* szSql, const GUILDLOG_QUERYINFO& info );
#ifdef __GUILDWAR
	void	DBQryWar( char* szSql, const WAR_QUERYINFO & info );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __S0910_NEWITEM_LOG
	void	DBQryNewItemLog( char* qryLog, const LogItemInfo& info );
#endif // __S0910_NEWITEM_LOG
#ifdef __SSVRBANK
	void	DBQryAddBankSave( char* szSql, const ADDBANK_QUERYINFO & info );
#endif // __SSVRBANK
	
#ifdef __S0709
	int		GetOneItem( CItemElem* pItemElem, char* pstrItem, int *pLocation );
	int		GetOneCard( CCardElem* pCardElem, char* pstrCard, int *pLocation );
	int		GetOneCube( CCubeElem* pCubeElem, char* pstrItem, int *pLocation );
	void	GetOneSkill( LPSKILL pSkill, char* pstrSkill, int *pLocation );
	void	GetOneQuest( LPQUEST pQuest, char* pstrQuest, int *pLocation );
#endif // __S0709

#ifdef __CONV_SKILL
	void	ConvSkill( void );
#endif	// __CONV_SKILL

#ifdef __CONV_SKILL_11_MONTH_JOB1
	void	ConvSkill_11_MONTH_POINT( void );
#endif // __CONV_SKILL_11_MONTH_JOB1
#ifdef __CONV_SKILL_11_MONTH_JOB2
	void	ConvSkill_11_MONTH( void );
#endif // __CONV_SKILL_11_MONTH_JOB2

#ifdef __CONV_SKILL_STOP
	void	ConvSkillStop( void );
#endif // __CONV_SKILL_STOP

#ifdef __VERIFY_PLAYER
	BOOL	VerifyPlayer( void );
#endif	// __VERIFY_PLAYER
	
#ifdef __S0707_ITEM_CONV
	BOOL	ConvItem( void );
#endif // __S0707_ITEM_CONV

#ifdef __RECOVER0816
	BOOL	RecoverCharacter( void );
#endif	// __RECOVER0816

#ifdef __PROVIDE
	BOOL	Provide( void );
	BOOL	Provide( CQuery* pQuery, char* szSql, u_long idPlayer, DWORD*adwItemId, DWORD* adwNum, short cb );
#ifdef __PROVIDEEX
	BOOL	ProvideEx();
#endif	// __PROVIDEEX
#endif	// __PROVIDE

#ifdef __INITITEMHITPOINT
	BOOL	InitItemHitPoint( void );
#endif	// __INITITEMHITPOINT

	BOOL	SetLogoutState( LPCTSTR lpszAccount,DWORD authKey=0 );
	BOOL	OpenWanted( CAr& ar );

private:
			CDbManager();
	void BuildMessengerSave(CMover* pMover, PLAYER_SAVE_JOB& job, char* szQuery);
	BOOL	IsAbnormalPlayerData( CMover* pMover );
	BOOL	NormalizePlayerData( CMover* pMover );
	int		SelectTag( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, u_long uidPlayer, TAG_ENTRY* tags );
	void	WriteTag( CAr &ar, int count, const TAG_ENTRY* tags );
	void	InsertTag( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	GetStrTime( CTime *time, const char *strbuf );
	BOOL	VerifyString( const char* lpString, const char* lpFileName, int nLine, const char* lpName, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus = NULL );
	BOOL	SN( void );
	void	LogPlayConnect(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogPlayDeath(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogLevelUp(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogServerDeath(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogUniqueItem(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogQuest(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus);
	void	LogPkPvp( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __SCHOOL0701
	void	LogSchool( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif // __SCHOOL0701

#ifdef __J0519
	void	SetPlayerName( CQuery* pQueryChar, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __J0519
#ifdef __J0601
	void	SnoopGuild( CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __J0601

#ifdef __PERIODIC_0513
	void	PutExpLog( CQuery* pQueryLog, CMover* pMover, char ch );
#endif	// __PERIOD_0513
/*
#ifdef __SERVERBATTLE0828
	void	JoinBattleServer( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __SERVERBATTLE0828
*/
#ifdef __GUILDQUEST0826
	void	QueryGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	InsertGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus ); 
	void	UpdateGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __REMOVEGUILDQUEST0302
	void	DeleteGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif	// __REMOVEGUILDQUEST0302
#endif	// __GUILDQUEST0826

#ifdef __SSVRBANK
	void	SendItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery * qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __S0105_ACCOUNT_CACHE
	void	RemoveItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, ACCOUNT_CACHE* AccountCache );
#else // __S0105_ACCOUNT_CACHE
	void	RemoveItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery * qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif // __S0105_ACCOUNT_CACHE
#else // __SSVRBANK
	void	SendItemtoCharacter( CMover* pMover, CQuery *qry, CQuery *qry1, CQuery * qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	void	RemoveItemtoCharacter( CMover* pMover, CQuery *qry, CQuery *qry1, CQuery * qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#endif // __SSVRBANK
	void	GetMessengerFriend( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );

#ifdef __SCHOOL0701
	void	SchoolReport( CQuery* pQuery, LPDB_OVERLAPPED_PLUS po );
#endif	// __SCHOOL0701

	BOOL	GetSendItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption, int &nCharged );
	DWORD	SendItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nCharged );
#ifdef __S0105_ACCOUNT_CACHE
	DWORD	RemoveItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, char chState, int nSlot, ACCOUNT_CACHE* AccountCache );
#else // __S0105_ACCOUNT_CACHE
	DWORD	RemoveItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, char chState, int nSlot  );
#endif // __S0105_ACCOUNT_CACHE
	DWORD	RemoveItemInventory( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption );
#ifdef __S0105_ACCOUNT_CACHE
	DWORD	RemoveItemBank( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nSlot, ACCOUNT_CACHE* AccountCache );
#else // __S0105_ACCOUNT_CACHE
	DWORD	RemoveItemBank( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nSlot );
#endif // __S0105_ACCOUNT_CACHE
	BOOL	GetRemoveItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption, char &chState );	

	BOOL	SendPenya( CQuery *pQry, char* szSql, CMover* pMover, int nPenya, int nNo );
	BOOL	SendItemDeleteQuery( CQuery *pQry, char* szSql, int nNo );
	BOOL	ItemLogQuery( CQuery *pQryLog, char *szQueryState, const LogItemInfo& info, u_long uIdPlayer, int nNo, char *szItemName );
#ifdef __S0105_ACCOUNT_CACHE
	BOOL	RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, int nItem_Count, int nNo, char chState, int nSlot, ACCOUNT_CACHE* AccountCache );
#else // __S0105_ACCOUNT_CACHE
	BOOL	RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, int nItem_Count, int nNo, char chState, int nSlot );
#endif // __S0105_ACCOUNT_CACHE
	BOOL	RemoveItemDeleteQuery( CQuery *pQry, char* szSql, int nNo );

#ifdef __S1108_BACK_END_SYSTEM
	void	GetGemeSettingtime( CQuery* pQuery, int nChat = 0 );
	BOOL	GetBaseGameSetting( CQuery* pQuery, char* lpstrTime = '\0' );
	void	GetMonsterRespawnSetting( CQuery* pQuery, int& nRemoveMaxRespawn, int aRemoveRespawn[] = NULL, char* lpstrTime = '\0' );
	void	GetMonsterPropSetting( CQuery* pQuery, char* lpstrTime = '\0' );
	BOOL	AddMonsterRespawn( MONSTER_RESPAWN BufMonsterRespawn );
	BOOL	RemoveMonsterRespawn( int nIndex, int &nMaxRemove, int aRemoveRespawn[] );
	BOOL	AddMonsterProp( MONSTER_PROP BufMonsterProp );
	BOOL	RemoveMonsterProp( MONSTER_PROP BufMonsterProp );
	BOOL	GetGMChat( CQuery* pQuery, char * lpstrTime, int& nChatCount );
#endif // __S1108_BACK_END_SYSTEM
#ifdef __MEM_RELEASE1209
public:
	int		MemRelease( void );
#endif	// __MEM_RELEASE1209

	BOOL	OnWantedQuery( CQuery* pQuery, WANTED_QUERYINFO& info );
	void	SerializeWanted( CQuery* pQuery, CAr& ar );
	void	WantedOperation( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifndef __AEONCRM
#ifdef __S0105_ACCOUNT_CACHE
	BOOL	CanJoin( LPCTSTR szAccount, ACCOUNT_CACHE* pAccountCache );
#else
	BOOL	CanJoin(LPCTSTR szAccount);
#endif
#endif // __AEONCRM

private:
	void	GetStrFromDBFormat( char* szDst, const char* szSrc, int& n );
	void	SetStrDBFormat( char* szDst, const char* szSrc );
	
	u_long			m_idPlayer;
	HANDLE			m_hThreadGet[MAX_GETTHREAD_SIZE];
	HANDLE			m_hThreadPut[MAX_PUTTHREAD_SIZE];
	HANDLE			m_hSPThread;
	HANDLE			m_hCloseSPThread;
	HANDLE			m_hThreadUpdate[MAX_UPDATETHREAD_SIZE];
	HANDLE			m_hThreadGuild;
	HANDLE			m_hWait;
	HANDLE m_hSaveReady;
	HANDLE m_hSaveSlots;
};

inline BOOL CDbManager::VerifyString( const char* lpString, const char* lpFileName, int nLine, const char* lpName, LPDB_OVERLAPPED_PLUS lpOverlapped )
{
	int len		= strlen( lpString );
	if( len > 0 && lpString[len-1] == '$' )
		return TRUE;
	WriteLog( "%s, %d\t%s", lpFileName, nLine, lpName );
	if( NULL != lpOverlapped )
		m_pDbIOData->Free( lpOverlapped );
	return FALSE;
}

extern CDbManager & g_DbManager;

#endif
