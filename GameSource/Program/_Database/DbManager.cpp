#include "StdAfx.h"
#include "../_Common/GameNamePolicyV1.h"
#include "../_Common/PlayerRenameCacheV1.h"
#include "GuildRejoinSaveSqlV1.h"
#include "GuildRenameSaveSqlV1.h"
#include "CharacterHandoffV1.h"
#include "SessionCleanupV1.h"
#include "ExpBoxExpiryV1.h"
#include "PkJournalTimeV1.h"
#include "ExpBoxChannelV1.h"
#include "MonsterCollectionStateV1.h"
#include <float.h>
#include "CharacterQueryText.h"
#include "defineObj.h"
#include "dbmanager.h"
#include "SocketPersistence129.h"
#include "PkAuxSaveSqlV1.h"
#include "dploginsrvr.h"
#include "dpcoresrvr.h"
#include "dpdatabasesrvr.h"
#include "..\_Network\Objects\Obj.h"
#include "misc.h"
#include "mytrace.h"
#include "SaveAudit069.h"
#include "ExpBoxJoin173.h"
#include "SavePair179Fvs2.h"
#include "SavePair179Fvs2File.h"
#include "TradeSavePairJournalV1.h"
#include "Fvs2TestProfile236.h"
#include "SaveRetryOwnership187.h"

#ifdef __NEWGUILD
#include "party.h"
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#include "dpaccountclient.h"
extern	CDPAccountClient	g_dpAccountClient;

#ifdef __SCHOOL0701
#include "eveschool.h"
#endif	// __SCHOOL0701

#if defined( __VERIFY_PLAYER ) || defined( __PROVIDE ) || defined( __S0707_ITEM_CONV ) || defined(__RECOVER0816)
#define	MAX_QUERY_SIZE	1024 * 64
#include "resource.h"
BOOL	CALLBACK	VerifyPlayerDlgProc( HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam );
#endif	// __VERIFY_PLAYER OR __PROVIDE

extern  CDPCoreSrvr			g_dpCoreSrvr;
extern	CDPLoginSrvr		g_dpLoginSrvr;
extern	CDPDatabaseSrvr		g_DPDBSrvr;
extern	CProject			prj;
extern	APP_INFO			g_appInfo;
extern	CMyTrace			g_MyTrace;

template <size_t N> static BOOL AppendSaveText(char (&destination)[N], const char* text)
{
    size_t used = strnlen(destination, N);
    size_t length = text ? strlen(text) : 0;
    if (used >= N || length >= N - used) return FALSE;
    memcpy(destination + used, text, length + 1);
    return TRUE;
}

#define	VERIFYSTRING( lpString, lpszPlayer )	\
		if( FALSE == VerifyString( lpString, __FILE__, __LINE__, lpszPlayer, lpDbOverlappedPlus ) )		return;

// .masq//: SQL-01 / CLI-01. Server-side character name check. The client's rules were the only guard,
// so a modified client could put a quote into CHARACTER_STR. Allow 3-16 bytes of ASCII letters/digits
// or high-byte (DBCS/native) characters, same as Neuz; reject quotes, spaces, punctuation and controls.
// Follow-up: bound parameters for CHARACTER_STR (SQL-02).
static BOOL IsValidPlayerNameForDb(const char* name)
{
    return GameNamePolicyV1::Valid(name)?TRUE:FALSE;
}

// .masq//: Join authority. CHARACTER_TBL.m_chAuthority is the source of truth,
// including an explicit AUTH_GENERAL ('F') on an admin account. Account
// m_chLoginAuthority is used only when the character value is missing,
// blank, or not one of the authorization.h characters (D/F/G/H/J/L/O/P).
static BOOL IsKnownAuthorization( char chAuthority )
{
	switch( chAuthority )
	{
	case AUTH_OBSERVER:
	case AUTH_GENERAL:
	case AUTH_LOGCHATTING:
	case AUTH_JOURNALIST:
	case AUTH_HELPER:
	case AUTH_GAMEMASTER:
	case AUTH_OPERATOR:
	case AUTH_ADMINISTRATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

static char ResolveJoinAuthorization( char chCharacter, char chLogin )
{
	if( IsKnownAuthorization( chCharacter ) )
		return chCharacter;
	if( IsKnownAuthorization( chLogin ) )
		return chLogin;
	return AUTH_GENERAL;
}

#ifdef __NEWGUILD
#define	VERIFY_GUILD_STRING( lpString, lpszGuild )	\
if( FALSE == VerifyString( lpString, __FILE__, __LINE__, lpszGuild ) )		return;
#endif


CMclCritSec	s_cs;
CDbManager & g_DbManager = CDbManager::GetInstance();							// CDbManager 클래스 생성

// MAX_TASKBAR 300일경우 MAX_APPLETTASKBAR = 5400, MAX_ITEMTASKBAR = 10800
// MAX_TASKBAR 172일경우 MAX_APPLETTASKBAR = 3096, MAX_ITEMTASKBAR = 6192
extern const int MAX_TASKBAR; 
extern const int MAX_APPLETTASKBAR; 
extern const int MAX_ITEMTASKBAR;   
extern const char NullStr[2];

#ifdef __TOOMANY_PENDINGLOG1115
	LONG	CDbManager::m_lPending	= 0;
#endif	// __TOOMANY_PENDINGLOG1115

CDbManager & CDbManager::GetInstance()
{
	static CDbManager DbManager;
	return DbManager;
}

CDbManager::CDbManager()
{
	memset( (void*)m_aszJoin, 0, sizeof(char) * MAX_JOIN_SIZE * MAX_PLAYER );
	m_nJoin	= 0;
    m_hSaveReady = CreateEvent(NULL, TRUE, FALSE, NULL);
    m_hSaveSlots = NULL;
    if (!m_hSaveReady) ExitProcess(ERROR_NOT_ENOUGH_MEMORY);

#ifndef __J0413
	CreateDbWorkers();
#endif	// __J0413

//#if !defined(__MEM_RELEASE1209) && !defined(__S0105_ACCOUNT_CACHE)
	m_2Mover.SetSize( 2048, 8192, 2048 );
//#endif	// __MEM_RELEASE1209

	m_idPlayer	= 0;
	m_pDbIOData		= new MemPooler<DB_OVERLAPPED_PLUS>( 1024 );

#ifdef __S0105_ACCOUNT_CACHE
	m_pAccountMemPooler		= new MemPooler<ACCOUNT_CACHE>( 1024 );
#endif // __S0105_ACCOUNT_CACHE

#ifdef __S1108_BACK_END_SYSTEM
	m_hWorker	= m_hCloseWorker	= NULL;
#endif // __S1108_BACK_END_SYSTEM
}

CDbManager::~CDbManager()
{
	Clear();	
}


void CDbManager::Clear( void )
{
	CloseDbWorkers();
    CLOSE_HANDLE(m_hSaveReady);

	CMclAutoLock Lock( m_AddRemoveLock );

#ifdef __MEM_RELEASE1209
	for( map<string, CMover*>::iterator i = m_2Mover.begin(); i != m_2Mover.end(); ++i )
		delete i->second;
	m_2Mover.clear();
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE* AccountCache;
	for( map<string, ACCOUNT_CACHE*>::iterator i = m_2Account.begin(); i != m_2Account.end(); ++i )
	{
		AccountCache = i->second;
		AccountCache->Clear();
//		int j = 0;
//	for( j = 0 ; j < 3 ; ++j )
//		{
//			SAFE_DELETE( AccountCache->pMover[j] );
//		}
		m_pAccountMemPooler->Free( AccountCache );
	}
	m_2Account.clear();
#else // __S0105_ACCOUNT_CACHE
	CMoverBucket* pBucket	= m_2Mover.GetFirstActive();
	while( pBucket )
	{
		delete pBucket->m_value;
		pBucket		= pBucket->pNext;
	}
	m_2Mover.RemoveAll();
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209

	SAFE_DELETE( m_pDbIOData );
#ifdef __S0105_ACCOUNT_CACHE
	SAFE_DELETE( m_pAccountMemPooler );
#endif 
}

static void ReportMutationFailure(LPDB_OVERLAPPED_PLUS job,DWORD key,LONG error)
{
    g_dpLoginSrvr.SendError(error,job->dpid,key);
    if(LegacyLoginIngressV1::ValidKey(key) && job->AccountInfo.szAccount[0] &&
       job->AccountInfo.szPassword[0])
        g_dpLoginSrvr.SendPlayerList(job->AccountInfo.szAccount,job->AccountInfo.szPassword,job->dpid,key);
}

void CDbManager::CreatePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount, sizeof(lpDbOverlappedPlus->AccountInfo.szAccount) );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword, sizeof(lpDbOverlappedPlus->AccountInfo.szPassword) );

	BYTE nSlot, nFace, nCostume, nSkinSet, nHairMesh;
	DWORD dwHairColor;
	BYTE nSex, nJob, nHeadMesh;

	//	 CHARACTER_STR 'I1',@im_idPlayer,@iserverindex,@iaccount,@im_szName,@iplayerslot,@idwWorldID,@im_dwIndex,@im_vPos_x,@im_vPos_y,@im_vPos_z,
	//	 @im_szCharacterKey,@im_dwSkinSet,@im_dwHairMesh,@im_dwHairColor,@im_dwHeadMesh,@im_dwSex
	// 	 CHARACTER_STR 'I1','','01','beat','샛별공주',0,0,0,0,0,0,'',0,0,0,0,0
	arRead >> nSlot;
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPlayer, sizeof(lpDbOverlappedPlus->AccountInfo.szPlayer) );
	arRead >> nFace >> nCostume >> nSkinSet >> nHairMesh;
	arRead >> dwHairColor;
	arRead >> nSex >> nJob >> nHeadMesh;

	DWORD dwAuthKey=0;
	arRead >> dwAuthKey;
    if( arRead.IsOverrun() || arRead.GetRemaining()!=0 || !LegacyLoginIngressV1::ValidKey(dwAuthKey) ||
        !IsValidPlayerNameForDb(lpDbOverlappedPlus->AccountInfo.szPlayer) || nSlot >= MAX_CHARACTER_LIST
        || (nSex != SEX_MALE && nSex != SEX_FEMALE) || nJob != JOB_VAGRANT )
    {
        WriteLog("CreatePlayer: rejected malformed request or invalid slot/sex/job");
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_ILLEGAL_ACCESS);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
	DWORD dwIndex	= ( nSex == SEX_FEMALE ? MI_FEMALE : MI_MALE );
	D3DXVECTOR3	vPos(0.0f, 0.0f, 0.0f);
	DWORD dwWorldID	= WI_WORLD_MADRIGAL;
#ifdef __SCHOOL0701
	if( !g_appInfo.dwSys )
		dwWorldID	= WI_WORLD_EVENT01;
#endif	// __SCHOOL0701

    if( prj.GetRandomBeginPos(dwWorldID, &vPos) == FALSE
        || !_finite(vPos.x) || !_finite(vPos.y) || !_finite(vPos.z) )
    {
        WriteLog("CreatePlayer: no valid spawn position for world %lu", dwWorldID);
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }

	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "I1", 0, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPlayer, nSlot, dwWorldID,
		dwIndex, vPos.x, vPos.y, vPos.z, '\0', nSkinSet, nHairMesh,
		dwHairColor,
		nHeadMesh, nSex  )) { ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING); m_pDbIOData->Free(lpDbOverlappedPlus); return; }

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog("CreatePlayer: database operation failed (server=%lu)", g_appInfo.dwSys);
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

#ifdef __Chogiha
	// 초기화 작업할때 쓰인다~~~~ 평상시 안씀
	WriteToFile(nSkinSet, nHairMesh, nSex, nJob, nHeadMesh, dwHairColor, lpDbOverlappedPlus->AccountInfo.szPlayer );
#endif

	if( qry->Fetch() )
	{
		int nError;
		u_long nidPlayer;
		nError = qry->GetInt( "fError" );
		if( nError == 1 )
		{
			nidPlayer = qry->GetInt( "m_idPlayer" );	

			s_cs.Enter();
			m_ulong2str.insert( map<u_long, string>::value_type( nidPlayer, lpDbOverlappedPlus->AccountInfo.szPlayer ) );
			s_cs.Leave();
			
#ifdef __S0105_ACCOUNT_CACHE
			m_AddRemoveLock.Enter();

			m_2AccountPtr.insert( map<u_long, string>::value_type( nidPlayer, lpDbOverlappedPlus->AccountInfo.szAccount ) );
//			ACCOUNT_CACHE* AccountCache;
			map<string, ACCOUNT_CACHE*>::iterator it	= m_2Account.find( lpDbOverlappedPlus->AccountInfo.szAccount );
			if( it != m_2Account.end() )
			{
				it->second->ClearMover( nSlot, nidPlayer );
//				AccountCache = it->second;
//				AccountCache->m_Bank[nSlot].Clear();
//				AccountCache->m_dwGoldBank[nSlot] = 0;
//				AccountCache->bActive[nSlot] = FALSE;
//				AccountCache->m_idPlayerBank[nSlot] = nidPalyer;
			}

			m_AddRemoveLock.Leave();
#endif // __S0105_ACCOUNT_CACHE
			g_DPDBSrvr.SendPlayerID( nidPlayer, lpDbOverlappedPlus->AccountInfo.szPlayer );

			g_dpLoginSrvr.SendPlayerList( lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, lpDbOverlappedPlus->dpid, dwAuthKey );
		}
        else if( nError == 2 )
        {
            WriteLog("CreatePlayer: starter profile missing or invalid (server=%lu, sex=%u)", g_appInfo.dwSys, (unsigned)nSex);
            ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
        }
		else
		{
			// 캐릭터 중복
			ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_USER_EXISTS);
		}
	}
	else ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

// 캐릭터를 삭제하는 것 같음.......
// Retire only after every cached dirty snapshot for this owner was published.
// Published jobs stay in FIFO order, including writes to surviving sibling banks.
void CDbManager::RetirePlayerCache( u_long idPlayer )
{
    unsigned waits = 0;
    for( ;; )
    {
        BOOL pending = FALSE;
        {
            CMclAutoLock cacheLock(m_AddRemoveLock);
            std::vector<std::pair<std::string, CMover*> > cached;
            SET_STRING ownerKeys;
#ifdef __S0105_ACCOUNT_CACHE
            for( map<string, ACCOUNT_CACHE*>::iterator account = m_2Account.begin(); account != m_2Account.end(); ++account )
                for( int slot = 0; slot < MAX_CHARACTER_LIST; ++slot )
                {
                    CMover* mover = account->second->pMover[slot];
                    if( mover ) cached.push_back(std::make_pair(account->first, mover));
                    if( (mover && mover->m_idPlayer == idPlayer) || account->second->m_idPlayerBank[slot] == idPlayer )
                        ownerKeys.insert(account->first);
                }
#else
#ifdef __MEM_RELEASE1209
            for( map<string, CMover*>::iterator item = m_2Mover.begin(); item != m_2Mover.end(); ++item )
                cached.push_back(std::make_pair(item->first, item->second));
#else
            for( CMoverBucket* bucket = m_2Mover.GetFirstActive(); bucket; bucket = bucket->pNext )
                cached.push_back(std::make_pair(std::string(bucket->m_pKey), bucket->m_value));
#endif
            for( size_t item = 0; item < cached.size(); ++item )
                if( cached[item].second && cached[item].second->m_idPlayer == idPlayer ) ownerKeys.insert(cached[item].first);
#endif
            CMclAutoLock pendingLock(m_csSavePlayerset);
            for( SET_STRING::iterator key = ownerKeys.begin(); key != ownerKeys.end(); ++key )
                if( m_savePlayerset.find(*key) != m_savePlayerset.end() ) pending = TRUE;
            if( !pending )
            {
                m_retiredPlayerIds.insert(idPlayer);
                for( SET_STRING::iterator key = ownerKeys.begin(); key != ownerKeys.end(); ++key )
                {
                    m_savePlayerset.erase(*key);
                    m_saveVersions.erase(*key);
                }
                // Remove only the retired owner's bank metadata, preserving siblings.
#ifdef __SSVRBANK
                for( size_t item = 0; item < cached.size(); ++item )
                    if( cached[item].second )
                        for( int slot = 0; slot < MAX_CHARACTER_LIST; ++slot )
                            if( cached[item].second->m_idPlayerBank[slot] == idPlayer )
                            {
                                cached[item].second->m_Bank[slot].Clear();
                                cached[item].second->m_dwGoldBank[slot] = 0;
                                cached[item].second->m_idPlayerBank[slot] = 0;
                            }
#endif
#ifdef __S0105_ACCOUNT_CACHE
                m_2AccountPtr.erase(idPlayer);
                for( map<string, ACCOUNT_CACHE*>::iterator account = m_2Account.begin(); account != m_2Account.end(); ++account )
                    for( int slot = 0; slot < MAX_CHARACTER_LIST; ++slot )
                    {
                        if( account->second->pMover[slot] && account->second->pMover[slot]->m_idPlayer == idPlayer )
                            account->second->ClearMover((BYTE)slot, 0);
                        else if( account->second->m_idPlayerBank[slot] == idPlayer )
                        {
                            account->second->m_Bank[slot].Clear();
                            account->second->m_dwGoldBank[slot] = 0;
                            account->second->m_idPlayerBank[slot] = 0;
                        }
                    }
#else
                for( size_t item = 0; item < cached.size(); ++item )
                    if( cached[item].second && cached[item].second->m_idPlayer == idPlayer )
                    {
#ifdef __MEM_RELEASE1209
                        m_2Mover.erase(cached[item].first);
#else
                        m_2Mover.RemoveKey(cached[item].first.c_str());
#endif
                        delete cached[item].second;
                    }
#endif
                return;
            }
        }
        if( !(waits++ % 3000) )
            WriteLog("Player %lu deletion waiting for pending snapshot publication", idPlayer);
        SetEvent(m_hWait);
        Sleep(10); // No cache, mover, or dirty lock is held while the spooler drains.
    }
}


// Global deletion barrier: bank snapshots can touch sibling characters.
// Never wait for the spooler while holding the cache ownership lock.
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
    // Transfer exactly one reserved semaphore unit to the common FIFO worker.
    BOOL TransferOne(){if(!IsIdle())return FALSE;--acquired;return TRUE;}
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
	DWORD dwAuthKey=0;
	arRead >> dwAuthKey;
    if( arRead.IsOverrun() || arRead.GetRemaining()!=0 || !idPlayer || !LegacyLoginIngressV1::ValidKey(dwAuthKey) )
    {
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_ILLEGAL_ACCESS);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }

	// CHARACTER_STR 'D1',@im_idPlayer,@iserverindex,@iaccount (isblock)
	// CHARACTER_STR 'D1','000001','01','D'
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "D1", idPlayer, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, szNo )) { ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING); m_pDbIOData->Free(lpDbOverlappedPlus); return; }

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
            ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
            m_pDbIOData->Free(lpDbOverlappedPlus); return;
        }
        // All durable jobs have committed and retired, and no new cache save can publish.
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog("RemovePlayer: database operation failed for player %lu", idPlayer);
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

    if( !qry->Fetch() )
    {
        WriteLog("RemovePlayer: deletion result missing for player %lu", idPlayer);
        ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
        g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
    deletionStatus = qry->GetInt("fError");
    if( deletionStatus != 0 && deletionStatus != 4 )
    {
        WriteLog("RemovePlayer: deletion not confirmed for player %lu (status=%d)", idPlayer, deletionStatus);
        if( deletionStatus == 1 ) ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_NO_SUCH_GROUP);
#ifdef __GUILD0712
        else if( deletionStatus == 3 ) ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_WARTIME);
#endif
        else ReportMutationFailure(lpDbOverlappedPlus,dwAuthKey,ERROR_FLYFF_DB_JOB_ING);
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

BOOL CDbManager::DBQryCharacter( char* qryCharacter, size_t queryCapacity, char* Gu, u_long idPlaeyr, int nserverindex, char* szAccount, char* szName,
								int nPlayerslot, DWORD dwWorldID, DWORD dwIndex, float vPos_x, float vPos_y,
								float vPos_z, char* szCharacterKey, DWORD dwSkinSet, DWORD dwHairMesh, DWORD dwHairColor,
								DWORD dwHeadMesh, DWORD dwSex, 	float vScale_x, DWORD dwMotion, float fAngle,
								int nHitPoint, int nManaPoint, int nFatiguePoint, DWORD dwRideItemIdx, DWORD dwGold,
								int nJob, char* szActMover, int nStr, int nSta, int nDex,
								int nInt, int nLevel, EXPINTEGER nExp1, EXPINTEGER nExp2, char* szJobSkill,
								char* szLicenseSkill, char* aJobLv, DWORD dwExpertLv, int nidMarkingWorld, float vMarkingPos_x,
								float vMarkingPos_y, float vMarkingPos_z, int nRemainGP, int nRemainLP, int nFlightLv,
								int nFxp, int nTxp, char* szQuestCntArray, char szAuthority, DWORD dwMode,
								int nidparty, int nNumKill, int nidMuerderer, int nSlaughter, int nFame,
								EXPINTEGER nDeathExp, int nDeathLevel, DWORD dwFlyTime, DWORD dwMessengerState,
								int nTotalPlayTime, char* szCard, char* szIndex_Card, char* szObjIndexCard, char* szCube,
								char* szIndex_Cube, char* szObjIndex_Cube, char* szInventory, char* dzapIndex, char* szadwEquipment,
								char* szdwObjIndex, char* szSlotApplet, char* szSlotItem, char* szSlotQueue, int nActionPoint,
								char* szBank, char* m_apIndex_Bank, char* sadwObjIndex_Bank, DWORD dwGoldBank,
								int nFuel
#ifdef __XACCFUEL0708
								, int tmAccFuel
#endif // __XACCFUEL0708
#ifdef __SM_CODE_0729SAVE
								, char* szSMTime
#endif // __SM_CODE_0729SAVE
#ifdef __SSKILLINFLUENCE
								, char* szSkillInfluence
#endif // __SSKILLINFLUENCE
#ifdef __11_MONTH_JOB_PRO
								, DWORD m_dwSkillPoint
#endif // __11_MONTH_JOB_PRO
#ifdef __V050322_CACHEQUEST
								, char* m_aCompleteQuest
#endif // __V050322_CACHEQUEST
								)
{
    BOOL formatted = TRUE;
#ifdef __V050322_CACHEQUEST
	formatted = formatted && CharacterQueryText::Format(qryCharacter, queryCapacity, "CHARACTER_STR '%s'", Gu );
	char strCharacter[40960];
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",'%06d','%02d','%s','%s',%d,%d,%d,%f,%f",
		idPlaeyr, nserverindex, szAccount, szName,nPlayerslot, dwWorldID, dwIndex, vPos_x, vPos_y );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%f,'%s',%d,%d,%d,%d,%d,%f,%d,%f",
		vPos_z,szCharacterKey, dwSkinSet, dwHairMesh, dwHairColor, dwHeadMesh, dwSex, vScale_x, dwMotion, fAngle );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d,%d,%d,%d,%d,%d,'%s',%d,%d,%d",
		nHitPoint, nManaPoint, nFatiguePoint, dwRideItemIdx, dwGold, nJob, szActMover, nStr, nSta, nDex );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

#ifdef __EXPEXPAND1104
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d,%d,%I64d,%I64d,'%s','%s','%s',%d,%d,%f",
#else // __EXPEXPAND1104
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d,%d,%d,%d,'%s','%s','%s',%d,%d,%f",
#endif // __EXPEXPAND1104
		nInt, nLevel, nExp1, nExp2, szJobSkill, szLicenseSkill, aJobLv, dwExpertLv, nidMarkingWorld, vMarkingPos_x );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);
	
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%f,%f,%d,%d,%d,%d,%d,'%s','%c',%d",
		vMarkingPos_y, vMarkingPos_z, nRemainGP, nRemainLP,	nFlightLv, nFxp, nTxp, szQuestCntArray, szAuthority, dwMode );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

#ifdef __EXPEXPAND1104
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d,%d,%d,%d,%d,%I64d,%d,%d,%d,%d",
#else // __EXPEXPAND1104
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
#endif // __EXPEXPAND1104
		nidparty, nNumKill, nidMuerderer, nSlaughter, nFame, nDeathExp, nDeathLevel, dwFlyTime, dwMessengerState, nTotalPlayTime );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",'%s','%s','%s','%s','%s','%s','%s','%s','%s','%s'",
		szCard, szIndex_Card, szObjIndexCard, szCube, szIndex_Cube, szObjIndex_Cube, szInventory, dzapIndex, szadwEquipment, szdwObjIndex );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",'%s','%s','%s',%d,'%s','%s','%s',%d,%d",
		szSlotApplet, szSlotItem, szSlotQueue, nActionPoint, szBank, m_apIndex_Bank, sadwObjIndex_Bank, dwGoldBank, nFuel );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);

#ifdef __XACCFUEL0708
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",%d", tmAccFuel );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);	
#endif // __XACCFUEL0708

#ifdef __SM_CODE_0729SAVE
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",'%s'", szSMTime );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);	
#endif // __SM_CODE_0729SAVE

#ifdef __SSKILLINFLUENCE
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",@iSkillInfluence='%s'", szSkillInfluence );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);	
#endif // __SSKILLINFLUENCE

#ifdef __SSKILLINFLUENCE
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",@im_dwSkillPoint=%d", m_dwSkillPoint );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);	
#endif // __SSKILLINFLUENCE

#ifdef __V050322_CACHEQUEST
	formatted = formatted && CharacterQueryText::Format(strCharacter, sizeof(strCharacter), ",@im_aCompleteQuest='%s'", m_aCompleteQuest );
	formatted = formatted && CharacterQueryText::Append(qryCharacter, queryCapacity, strCharacter);	
#endif // __V050322_CACHEQUEST

#else // __V050322_CACHEQUEST
	formatted = formatted && CharacterQueryText::Format(qryCharacter, queryCapacity,
	#ifdef __XACCFUEL0708
		#ifdef __11_MONTH_JOB_PRO
			#ifdef __SM_CODE_0729SAVE
				#ifdef __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@iSkillInfluence='%s',@im_dwSkillPoint=%d",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@iSkillInfluence='%s',@im_dwSkillPoint=%d",
					#endif	// __EXPEXPAND1104
				#else // __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@im_dwSkillPoint=%d",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@im_dwSkillPoint=%d",
					#endif	// __EXPEXPAND1104
				#endif // __SSKILLINFLUENCE
			#else // __SM_CODE_0729SAVE
				#ifdef __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@iSkillInfluence='%s',@im_dwSkillPoint=%d",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@iSkillInfluence='%s',@im_dwSkillPoint=%d",
					#endif	// __EXPEXPAND1104
				#else // __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@im_dwSkillPoint=%d",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@im_dwSkillPoint=%d",
					#endif	// __EXPEXPAND1104
				#endif // __SSKILLINFLUENCE
			#endif // __SM_CODE_0729SAVE
		#else // __11_MONTH_JOB_PRO
			#ifdef __SM_CODE_0729SAVE
				#ifdef __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@iSkillInfluence='%s'",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s',@iSkillInfluence='%s'",
					#endif	// __EXPEXPAND1104
				#else // __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s'",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d,%d,'%s'",
					#endif	// __EXPEXPAND1104
				#endif // __SSKILLINFLUENCE
			#else // __SM_CODE_0729SAVE
				#ifdef __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@iSkillInfluence='%s'",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d,@iSkillInfluence='%s'",
					#endif	// __EXPEXPAND1104
				#else // __SSKILLINFLUENCE
					#ifdef __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d",
					#else	// __EXPEXPAND1104
							"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d, %d",
					#endif	// __EXPEXPAND1104
				#endif // __SSKILLINFLUENCE
			#endif // __SM_CODE_0729SAVE
		#endif // __11_MONTH_JOB_PRO
	#else // __XACCFUEL0708
		#ifdef __EXPEXPAND1104
				"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%I64d,%I64d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %I64d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d",
		#else	// __EXPEXPAND1104
				"CHARACTER_STR '%s','%06d','%02d','%s','%s',  %d,%d,%d,%f,%f,  %f,'%s',%d,%d,%d,  %d,%d,%f,%d,%f,  %d,%d,%d,%d,%d,  %d,'%s',%d,%d,%d,  %d,%d,%d,%d,'%s',  '%s','%s',%d,%d,%f,  %f,%f,%d,%d,%d,  %d,%d,'%s','%c',%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,  %d,'%s','%s','%s','%s',  '%s','%s','%s','%s','%s',  '%s','%s','%s','%s',%d,  '%s','%s','%s',%d,  %d",
		#endif	// __EXPEXPAND1104
	#endif // __XACCFUEL0708
			Gu, idPlaeyr, nserverindex, szAccount, szName,
			nPlayerslot, dwWorldID, dwIndex, vPos_x, vPos_y,
			vPos_z,szCharacterKey, dwSkinSet, dwHairMesh, dwHairColor,
			dwHeadMesh, dwSex, vScale_x, dwMotion, fAngle,
			nHitPoint, nManaPoint, nFatiguePoint, dwRideItemIdx, dwGold,
			nJob, szActMover, nStr, nSta, nDex,
			nInt, nLevel, nExp1, nExp2, szJobSkill,
			szLicenseSkill, aJobLv, dwExpertLv, nidMarkingWorld, vMarkingPos_x,
			vMarkingPos_y, vMarkingPos_z, nRemainGP, nRemainLP,	nFlightLv,
			nFxp, nTxp, szQuestCntArray, szAuthority, dwMode, nidparty,
			nNumKill, nidMuerderer, nSlaughter, nFame,
			nDeathExp, nDeathLevel, dwFlyTime, dwMessengerState,
			nTotalPlayTime, szCard, szIndex_Card, szObjIndexCard, szCube,
			szIndex_Cube, szObjIndex_Cube, szInventory, dzapIndex, szadwEquipment,
			szdwObjIndex, szSlotApplet, szSlotItem, szSlotQueue, nActionPoint,
			szBank, m_apIndex_Bank, sadwObjIndex_Bank, dwGoldBank, nFuel
	#ifdef __XACCFUEL0708
			, tmAccFuel
	#endif // __XACCFUEL0708
	#ifdef __SM_CODE_0729SAVE
			, szSMTime
	#endif // __SM_CODE_0729SAVE
	#ifdef __SSKILLINFLUENCE
			, szSkillInfluence
	#endif // __SSKILLINFLUENCE
	#ifdef __11_MONTH_JOB_PRO
			, m_dwSkillPoint
	#endif // __11_MONTH_JOB_PRO
			);	
#endif // __V050322_CACHEQUEST
	
    if( !formatted ) { if(qryCharacter && queryCapacity) qryCharacter[0] = 0; return FALSE; }
    return TRUE;
}

// 플레이어 리스트를 보냄(한계정에 있는 모든 플레이어)
void CDbManager::SendPlayerList( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
    CQuerySensitiveDiagnostics sensitive(*qry);
	BEFORESENDSOLE( ar, PACKETTYPE_PLAYER_LIST, lpDbOverlappedPlus->dpid );
	ar << lpDbOverlappedPlus->dwAuthKey;	
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "S2", 0, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword  )) { g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING,lpDbOverlappedPlus->dpid); m_pDbIOData->Free(lpDbOverlappedPlus); return; }

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog("SendPlayerList: database lookup failed");
		g_dpLoginSrvr.SendError(ERROR_FLYFF_DB_JOB_ING,lpDbOverlappedPlus->dpid);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	u_long ulOffSet = ar.GetOffset();
	ar << (INT)0;
	
	lpDbOverlappedPlus->bLoadFailed=FALSE;
	bool seenSlot[3]={false};
	int countPlayer = 0;
    CharacterHandoffV1::Roster roster=CharacterHandoffV1::Empty();
	u_long uidPlayer[5];
	BYTE nslot[5];
	BYTE MessengerSlot[5];
	DWORD	dwMessengerState[5];
	int countMessenger = 0;

#ifdef __BUGFIX_TRANS0414
	DWORD	adwWorldId[3];
	D3DXVECTOR3	avPos[3];
	memset( adwWorldId, 0, sizeof(adwWorldId) );
#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE* pAccount		= NULL;
	g_DbManager.m_AddRemoveLock.Enter();
	map<string, ACCOUNT_CACHE*>::iterator i1	= g_DbManager.m_2Account.find( lpDbOverlappedPlus->AccountInfo.szAccount );
	if( i1 != g_DbManager.m_2Account.end() )
	{
		pAccount	= i1->second;
		int i = 0;
for( i = 0; i < 3; i++ )
		{
			if( pAccount->bActive[i] && pAccount->pMover[i] )
			{
				adwWorldId[i]	= pAccount->pMover[i]->m_dwWorldID;
				avPos[i]	= pAccount->pMover[i]->m_vPos;
			}
		}
	}
	g_DbManager.m_AddRemoveLock.Leave();
#endif
#endif	// __BUGFIX_TRANS0414
	
	while( qry->Fetch() )
	{
		int nError = 0;
		nError = qry->GetInt( "fError" );
		if( nError == 1 || nError == 2 )	// 1 : 암호틀림 2 : 계정없음
		{
			WriteLog("Character list authentication rejected code=%d [%s:%d]",nError,__FILE__,__LINE__);
//			qry->Clear();
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}

		int islot = qry->GetInt("playerslot");
		if(islot<0||islot>=3||countPlayer>=3||seenSlot[islot])
		{ m_pDbIOData->Free(lpDbOverlappedPlus); return; }
		seenSlot[islot]=true;
		nslot[countPlayer] = (BYTE)islot;
		CMover mover;
		mover.InitProp();

		DWORD dwWorldID;
		int nBlock = 0;

#ifdef __BUGFIX_TRANS0414
		if( adwWorldId[islot] > 0 )
		{
			dwWorldID	= adwWorldId[islot];
			mover.m_vPos	= avPos[islot];
		}
		else
		{
			dwWorldID = qry->GetInt( "dwWorldID" );
			mover.m_vPos.x = qry->GetFloat( "m_vPos_x");
			mover.m_vPos.y = qry->GetFloat( "m_vPos_y");
			mover.m_vPos.z = qry->GetFloat( "m_vPos_z");
		}
#else	// __BUGFIX_TRANS0414
		dwWorldID = qry->GetInt( "dwWorldID" );
#endif	// __BUGFIX_TRANS0414

		countPlayer++;

		if(!qry->GetBoundedStr("m_szName",mover.m_szName,sizeof(mover.m_szName)))
        {m_pDbIOData->Free(lpDbOverlappedPlus);return;}

		char strEnd_Time[13] = {0,};
		qry->GetStr("BlockTime", strEnd_Time );
		CTime tEnd_Time;

		GetStrTime(&tEnd_Time, strEnd_Time);

		CTime NowTime = CTime::GetCurrentTime();
		if( NowTime > tEnd_Time )
		{
			// 접속이 가능한 상태
			nBlock = 1;
		}

		{
			mover.m_dwIndex = (DWORD)qry->GetInt("m_dwIndex");
			mover.m_idPlayer	= (DWORD)qry->GetInt( "m_idPlayer" );
            if(!CharacterHandoffV1::Add(roster,mover.m_idPlayer,mover.m_szName))
            {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
			mover.m_idparty = (DWORD)qry->GetInt("m_idparty");
#ifdef __NEWGUILD
			mover.m_idGuild		= (DWORD)qry->GetInt( "m_idGuild" );
#ifdef __GUILDWAR
			mover.m_idWar	= (DWORD)qry->GetInt( "m_idWar" );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
			mover.m_dwSkinSet = (DWORD)qry->GetInt("m_dwSkinSet");
			mover.m_dwHairMesh = (DWORD)qry->GetInt("m_dwHairMesh");
			mover.m_dwHeadMesh = (DWORD)qry->GetInt("m_dwHeadMesh");
			mover.m_dwHairColor = (DWORD)qry->GetInt("m_dwHairColor");
			mover.SetSex( (BYTE) qry->GetInt("m_dwSex") );
			mover.m_nJob = (LONG)qry->GetInt("m_nJob");
			mover.m_nLevel = (LONG)qry->GetInt("m_nLevel");
#ifndef __BUGFIX_TRANS0414
			mover.m_vPos.x = qry->GetFloat( "m_vPos_x");
			mover.m_vPos.y = qry->GetFloat( "m_vPos_y");
			mover.m_vPos.z = qry->GetFloat( "m_vPos_z");
#endif	// __BUGFIX_TRANS0414
			mover.m_nStr = qry->GetInt( "m_nStr");
			mover.m_nSta = qry->GetInt( "m_nSta");
			mover.m_nDex = qry->GetInt( "m_nDex");
			mover.m_nInt = qry->GetInt( "m_nInt");
#ifdef __NPP_050308   
			mover.m_nSlaughter = qry->GetInt( "m_nSlaughter");
#endif  
			if(mover.m_nJob<0||mover.m_nJob>=MAX_JOB)
			{ m_pDbIOData->Free(lpDbOverlappedPlus); return; }
			GetJobLv(&mover,qry,lpDbOverlappedPlus);
			if(!lpDbOverlappedPlus->bLoadFailed) GetInventoryForList(&mover,qry,lpDbOverlappedPlus);
			if(!lpDbOverlappedPlus->bLoadFailed) GetEquipment(&mover,qry,lpDbOverlappedPlus);
			if(lpDbOverlappedPlus->bLoadFailed)
			{ m_pDbIOData->Free(lpDbOverlappedPlus); return; }

			CAr arbuf;

			arbuf << islot;
			arbuf << nBlock;
			arbuf << dwWorldID;
			arbuf << mover.m_dwIndex;
			arbuf.WriteString( mover.m_szName );
			arbuf << mover.m_vPos;
			arbuf << mover.m_idPlayer;
			arbuf << mover.m_idparty;
#ifdef __NEWGUILD
			arbuf << mover.m_idGuild;
#ifdef __GUILDWAR
			arbuf << mover.m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
			arbuf << mover.m_dwSkinSet;
			arbuf << mover.m_dwHairMesh;
			arbuf << mover.m_dwHairColor;
			arbuf << mover.m_dwHeadMesh;
			arbuf << mover.GetSex();
			arbuf << mover.m_nJob;
			arbuf << mover.m_nLevel;
			arbuf << mover.m_aJobLv[mover.m_nJob];
			arbuf << mover.m_nStr;
			arbuf << mover.m_nSta;
			arbuf << mover.m_nDex;
			arbuf << mover.m_nInt;
#ifdef __NPP_050308
			arbuf << mover.m_nSlaughter;
#else
			arbuf << (BOOL)FALSE;
#endif
			MessengerSlot[countMessenger] = islot;
			uidPlayer[countMessenger] = mover.m_idPlayer;
			dwMessengerState[countMessenger] = qry->GetInt( "m_nMessengerState" );
			countMessenger++;

			u_long uOffset	= arbuf.GetOffset();
			arbuf << (int)0;	// reserve
			
			int countbuf = 0;
//			CItemElem* pItemElem;
			int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i++ )
			{
#ifdef __VOPTEQUIP
				CItemElem* pItemElem	= mover.m_Inventory.GetEquip( i );
				if( pItemElem )
				{
					ItemProp* pItemProp	= prj.GetItemProp( pItemElem->m_dwItemId );
					if( pItemProp )
					{
						if( pItemProp->dwParts == i || pItemProp->dwPartsub == i ||
							( pItemProp->dwParts == PARTS_RWEAPON && i == PARTS_LWEAPON ) )
						{
							arbuf << pItemElem->m_dwItemId;
							countbuf++;
						}
					}
				}
#else
				DWORD dwId	= mover.m_adwEquipment[i];
				if( dwId != NULL_ID )
				{
					pItemElem	= mover.m_Inventory.GetAtId( dwId );
					if( pItemElem )
					{
						arbuf << pItemElem->m_dwItemId;
						countbuf++;
					}
					else
					{
						WriteLog( "%s, %d\t%s, Equipment[%d] = %d", __FILE__, __LINE__, mover.m_szName, i, dwId );
					}
					
				}
#endif
			}
			int nBufsize;
			BYTE* pBuf = arbuf.GetBuffer( &nBufsize );
			*( pBuf + uOffset ) = countbuf;
			ar.Write( pBuf, nBufsize );
			//SAFE_DELETE();
		} 
	} // while	
    if(!qry->FetchReachedEnd() || roster.count!=(uint32_t)countPlayer)
    {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
	int nBufsize;
	BYTE* pBuf = ar.GetBuffer( &nBufsize );
	*( pBuf + ulOffSet ) = countPlayer;


	ar << countMessenger;
	int i = 0;
for( i = 0 ; i < countMessenger ; i++ )
	{
		CMover cMoverBuf;
		cMoverBuf.InitProp();
		cMoverBuf.m_idPlayer = uidPlayer[i];
		GetMessengerFriend( &cMoverBuf, qry, lpDbOverlappedPlus );
		cMoverBuf.m_Messenger.m_dwMyState = dwMessengerState[i];
		ar << MessengerSlot[i];
		cMoverBuf.m_Messenger.Serialize( ar );		
	}

    ar.Write(&roster,sizeof(roster));
	SEND( ar, &g_dpLoginSrvr, DPID_ALLPLAYERS );
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::Join( CQuery* qry, CQuery* qry1, CQuery* qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	lpDbOverlappedPlus->bLoadFailed = FALSE;
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	BYTE nSlot=0;
	u_long uidPlayer=0;
	DWORD dwAuthKey=0;
	arRead >> dwAuthKey;	// o

	if(!LegacyLoginIngressV1::ReadField(arRead,lpDbOverlappedPlus->AccountInfo.szAccount,32) ||
       !LegacyLoginIngressV1::ReadField(arRead,lpDbOverlappedPlus->AccountInfo.szPassword,32))
    { m_pDbIOData->Free(lpDbOverlappedPlus);return; }
	arRead >> nSlot >> uidPlayer;
    ULONGLONG saveNonce=0;arRead.Read(&saveNonce,sizeof(saveNonce));
	lpDbOverlappedPlus->AccountInfo.nPlayerSlot = nSlot;


//	char lpOutputString[128]	= { 0, };
//	sprintf( lpOutputString, "DATABASESERVER.EXE\t// JOIN\t// %d", uidPlayer );
//	OutputDebugString( lpOutputString );


	arRead >> lpDbOverlappedPlus->dpid >> lpDbOverlappedPlus->dpidCache >> lpDbOverlappedPlus->dpidUser;
#ifdef __BILLING0712
	DWORD dwBillingClass;
	arRead >> dwBillingClass;
#endif	// __BILLING0712

	if( arRead.IsOverrun() || arRead.GetRemaining() != 0 || nSlot >= 3 || !LegacyLoginIngressV1::ValidKey(uidPlayer) || !LegacyLoginIngressV1::ValidKey(dwAuthKey) || !saveNonce )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	DWORD dwWorldID;
	char Authorization;
	char szBankPass[5] = {0,};
	DWORD	dwPlayTime = 0;
    DWORD dwFlyTime = 0;
    // The recovery sentinel ensures every old v1 journal has retired before
    // a new session receives its authoritative EXP revision.
    if(!m_hSaveReady || WaitForSingleObject(m_hSaveReady,INFINITE)!=WAIT_OBJECT_0)
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    SaveQueueIdleReservation saveIdle(m_hSaveSlots);
    BOOL dirty=FALSE;
    { CMclAutoLock dirtyLock(m_csSavePlayerset); dirty=!m_savePlayerset.empty(); }
    if(!saveIdle.IsIdle() || dirty)
    { WriteLog("Join: save queue not drained for player %u; retry",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
    SocketPersistence129::JoinSnapshotLock socketSnapshot;
    if (!socketSnapshot.IsHeld())
    { WriteLog("Join: socket snapshot lock failed for player %u",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
    const SaveDeliveryV1::Binding saveBinding={uidPlayer,saveNonce,
        {lpDbOverlappedPlus->dpid,lpDbOverlappedPlus->dpidCache,lpDbOverlappedPlus->dpidUser}};
    // Hold the existing delivery lock through registration: a disconnect
    // cannot recycle this connection's pending authorization.
    CMclAutoLock deliveryLock(m_csSaveDelivery);
    if(!m_saveDelivery.ConsumeJoin(saveBinding,dwAuthKey,nSlot,lpDbOverlappedPlus->AccountInfo.szAccount,GetTickCount()))
    {
        WriteLog("SAVE_DELIVERY_JOIN_AUTHORITY_MISSING owner=%u",uidPlayer);
        m_pDbIOData->Free(lpDbOverlappedPlus);return;
    }
    CQuery expStateQuery;
    if(!expStateQuery.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,DB_ADMIN_PASS_CHARACTER01))
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    // Verify character ownership against authoritative SQL, not the cached
    // mover or the requested character ID alone.
    char ownershipSql[384],sqlAccount[MAX_ACCOUNT]={0};
    if(uidPlayer>999999 || g_appInfo.dwSys>99 ||
       !CharacterQueryText::Format(ownershipSql,sizeof(ownershipSql),
         "SELECT account,playerslot FROM dbo.CHARACTER_TBL WHERE m_idPlayer='%06u' AND serverindex='%02u'",
         (unsigned)uidPlayer,(unsigned)g_appInfo.dwSys) ||
       !expStateQuery.Exec(ownershipSql) || !expStateQuery.Fetch() ||
       !expStateQuery.GetBoundedStr("account",sqlAccount,sizeof(sqlAccount)))
    { m_pDbIOData->Free(lpDbOverlappedPlus);return; }
    const int sqlSlot=expStateQuery.GetInt("playerslot");
    const auto requestedAccount=SaveDeliveryV1::Book<PLAYER_SAVE_JOB>::Account(lpDbOverlappedPlus->AccountInfo.szAccount);
    const bool owned=!requestedAccount.empty() &&
        requestedAccount==SaveDeliveryV1::Book<PLAYER_SAVE_JOB>::Account(sqlAccount) && sqlSlot==(int)nSlot;
    if(!owned || expStateQuery.Fetch() || !expStateQuery.FetchReachedEnd() || !expStateQuery.DrainResults())
    { WriteLog("SAVE_DELIVERY_JOIN_OWNER_MISMATCH owner=%u",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
    char expStateSql[256];
    sprintf_s(expStateSql,sizeof(expStateSql),
        "SELECT revision,exp_value FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=%u",uidPlayer);
    if(!expStateQuery.Exec(expStateSql) || !expStateQuery.Fetch())
    { WriteLog("Join: EXP revision missing for player %u",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
    const __int64 expJoinRevision=expStateQuery.GetInt64("revision");
    const __int64 expJoinValue=expStateQuery.GetInt64("exp_value");
    if(expJoinRevision<0 || expJoinValue<0 || !expStateQuery.DrainResults())
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    ExpBoxJoin173::Row expJoinBox=ExpBoxJoin173::Empty(uidPlayer,(uint64_t)expJoinRevision);
    ULONGLONG expJoinDeadline=0;
    DWORD expJoinChannel=0;
    char expBoxSql[1024];
    sprintf_s(expBoxSql,sizeof(expBoxSql),
        "SELECT e.event_id,e.world_id,e.layer_id,e.pos_x,e.pos_y,e.pos_z,e.amount,e.claimed,ISNULL(e.origin_channel_key,0) AS origin_channel_key,"
        "ISNULL(DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'16010101',112),"
        "DATEADD(MINUTE,15,i.committed_utc)),0) AS deadline_ms,"
        "DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'16010101',112),SYSUTCDATETIME()) AS now_ms "
        "FROM dbo.EXP_BOX_EVENT_V1 e LEFT JOIN dbo.EXP_BOX_APPLIED_V1 a "
        "ON a.owner_player_id=e.owner_player_id AND a.event_id=e.event_id AND a.operation=1 AND a.outcome=1 "
        "LEFT JOIN dbo.SAVE_IDEMPOTENCY_V2 i ON i.owner_player_id=a.owner_player_id "
        "AND i.revision=a.revision_after-1 WHERE e.owner_player_id=%u",uidPlayer);
    if(!expStateQuery.Exec(expBoxSql)) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    if(expStateQuery.Fetch())
    {
        const __int64 event=expStateQuery.GetInt64("event_id");
        const __int64 amount=expStateQuery.GetInt64("amount");
        const int claimed=expStateQuery.GetInt("claimed");
        const int boxWorld=expStateQuery.GetInt("world_id");
        const int boxLayer=expStateQuery.GetInt("layer_id");
        if(event<=0 || amount<=0 || boxWorld<=0 || boxLayer<0 || (claimed!=0 && claimed!=1))
        { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
        const LONGLONG deadline=expStateQuery.GetInt64("deadline_ms");
        const LONGLONG sqlNow=expStateQuery.GetInt64("now_ms");
        const int origin=expStateQuery.GetInt("origin_channel_key");
        if(!claimed && deadline>0 && sqlNow>0 && origin>0 &&
            ExpBoxChannelV1::Valid((DWORD)origin) &&
            ExpBoxExpiryV1::Active((uint64_t)deadline,(uint64_t)sqlNow)){
            expJoinDeadline=(ULONGLONG)deadline;
            expJoinChannel=(DWORD)origin;
            expJoinBox.hasBox=1;expJoinBox.event=(uint64_t)event;
            expJoinBox.world=(DWORD)boxWorld;
            expJoinBox.layer=(DWORD)boxLayer;
            expJoinBox.x=expStateQuery.GetFloat("pos_x");
            expJoinBox.y=expStateQuery.GetFloat("pos_y");
            expJoinBox.z=expStateQuery.GetFloat("pos_z");
            expJoinBox.amount=(uint64_t)amount;
        }
        else if(!claimed && deadline<=0)
            WriteLog("EXP_BOX_EXPIRY_MISSING_TIMESTAMP owner=%u event=%I64d",uidPlayer,event);
        else if(!claimed && deadline>sqlNow && !ExpBoxChannelV1::Valid((DWORD)origin))
            WriteLog("EXP_BOX_CHANNEL_MISSING owner=%u event=%I64d",uidPlayer,event);
    }
    if(!expStateQuery.DrainResults() || !ExpBoxJoin173::Valid(expJoinBox,uidPlayer,(uint64_t)expJoinRevision))
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    MonsterCollectionV1::State collectionJoin=MonsterCollectionV1::Empty(uidPlayer);
    char collectionSql[320];
    sprintf_s(collectionSql,sizeof(collectionSql),
        "SELECT small_kills,normal_kills,captain_kills,giant_kills,unlocked "
        "FROM dbo.MONSTER_COLLECTION_PROGRESS_V1 WHERE owner_player_id=%u AND stage=1",uidPlayer);
    if(!expStateQuery.Exec(collectionSql))
    {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
    if(expStateQuery.Fetch())
    {
        collectionJoin.smallCount=(DWORD)expStateQuery.GetInt("small_kills");
        collectionJoin.normalCount=(DWORD)expStateQuery.GetInt("normal_kills");
        collectionJoin.captainCount=(DWORD)expStateQuery.GetInt("captain_kills");
        collectionJoin.giantCount=(DWORD)expStateQuery.GetInt("giant_kills");
        collectionJoin.unlocked=(DWORD)expStateQuery.GetInt("unlocked");
    }
    else if(!expStateQuery.FetchReachedEnd())
    {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
    if(!expStateQuery.DrainResults() || !MonsterCollectionV1::Valid(collectionJoin,uidPlayer))
    {m_pDbIOData->Free(lpDbOverlappedPlus);return;}

    // CHARACTER_STR 'S1',@im_idPlayer,@iserverindex
	// CHARACTER_STR 'S1','000001','01'
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "S8", uidPlayer, g_appInfo.dwSys  )) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }

	if(FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "Join: character lookup failed, player=%u", uidPlayer );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
	if( qry->Fetch() )
	{
		if(!qry->GetBoundedStr("m_szName",lpDbOverlappedPlus->AccountInfo.szPlayer,sizeof(lpDbOverlappedPlus->AccountInfo.szPlayer))||
			!lpDbOverlappedPlus->AccountInfo.szPlayer[0]||(u_long)qry->GetInt("m_idPlayer")!=uidPlayer||
			!qry->GetBoundedStrOrNull("m_BankPw",szBankPass,sizeof(szBankPass)))
		{ m_pDbIOData->Free(lpDbOverlappedPlus); return; }

		m_joinLock.Enter();
		strcpy( m_aszJoin[m_nJoin], lpDbOverlappedPlus->AccountInfo.szPlayer );
		m_nJoin		= ( m_nJoin + 1 ) % MAX_JOIN_SIZE;
		m_joinLock.Leave();

		dwWorldID  = qry->GetInt( "dwWorldID");
		// Prefer the character row. Do not promote an explicit 'F' from the account.
		Authorization = ResolveJoinAuthorization(
			qry->GetChar( "m_chAuthority" ),
			qry->GetChar( "m_chLoginAuthority" ) );

#ifdef __SSEGHOPE
		Authorization = 'P';
#endif // __SSEGHOPE

		WriteLog( "Join: account=%s player=%s Authorization=%c",
			lpDbOverlappedPlus->AccountInfo.szAccount,
			lpDbOverlappedPlus->AccountInfo.szPlayer,
			Authorization );

		
		
		dwPlayTime = qry->GetInt( "TotalPlayTime" );
		dwFlyTime = qry->GetInt( "m_dwFlyTime" );
		int nMaximumLevel = qry->GetInt( "m_nMaximumLevel" );
		
#ifdef __ADDNEWGUILD
		char tGuildMember[15] = {0,};
		if(!qry->GetBoundedStrOrNull("m_tGuildMember",tGuildMember,sizeof(tGuildMember)))
		{ m_pDbIOData->Free(lpDbOverlappedPlus); return; }
#endif // __ADDNEWGUILD

        if(!m_saveDelivery.CanRegisterAuthoritative(saveBinding,(ULONGLONG)expJoinRevision,(ULONGLONG)expJoinValue,lpDbOverlappedPlus->AccountInfo.szAccount))
        {
            WriteLog("SAVE_DELIVERY_JOIN_HELD owner=%u",uidPlayer);
            m_pDbIOData->Free(lpDbOverlappedPlus);return;
        }
		CMover* pMover;
		CMclAutoLock	Lock( m_AddRemoveLock );
        if( m_retiredPlayerIds.find(uidPlayer) != m_retiredPlayerIds.end() )
        {
            g_DbManager.m_pDbIOData->Free(lpDbOverlappedPlus);
            return;
        }

#ifdef __S0114_RELOADPRO	
		SET_STRING::iterator itO;
		itO = g_dpAccountClient.m_OutAccount_List.find( lpDbOverlappedPlus->AccountInfo.szAccount );
		if( itO != g_dpAccountClient.m_OutAccount_List.end() )
		{
			// 아직 실시간 데이터 수정중인 캐릭터
			BEFORESENDDUAL( ar, PACKETTYPE_RELOAD_PROJECT, lpDbOverlappedPlus->dpidCache, lpDbOverlappedPlus->dpidUser );
			SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );			
			return;
		}
#endif // __S0114_RELOADPRO
#if defined(__FV5_FINAL_FVS2) && !defined(__S0105_ACCOUNT_CACHE)
    // This new authenticated session owns an idle reserved queue and the
    // native snapshot lock. Invalidate any old character-keyed cached mover
    // before the existing complete SQL inventory/bank/socket load branch.
    {
        CMclAutoLock dirtyLock(m_csSavePlayerset);
        if(!m_savePlayerset.empty())
        {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
        CMover* previous=NULL;
#ifdef __MEM_RELEASE1209
        auto previousIt=m_2Mover.find(lpDbOverlappedPlus->AccountInfo.szPlayer);
        if(previousIt!=m_2Mover.end()){
            previous=previousIt->second;
            if(!previous || previous->m_idPlayer!=uidPlayer)
            {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
            m_2Mover.erase(previousIt);delete previous;
        }
#else
        if(m_2Mover.Lookup(lpDbOverlappedPlus->AccountInfo.szPlayer,previous)){
            if(!previous || previous->m_idPlayer!=uidPlayer ||
               !m_2Mover.RemoveKey(lpDbOverlappedPlus->AccountInfo.szPlayer))
            {m_pDbIOData->Free(lpDbOverlappedPlus);return;}
            delete previous;
        }
#endif
    }
#endif
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( lpDbOverlappedPlus->AccountInfo.szPlayer );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209

#ifdef __S0105_ACCOUNT_CACHE
		BOOL bCache = FALSE;

		ACCOUNT_CACHE* AccountCache;
		map<string, ACCOUNT_CACHE*>::iterator it	= m_2Account.find( lpDbOverlappedPlus->AccountInfo.szAccount );
		if( it != m_2Account.end() )
		{
			AccountCache = it->second;
			if( CanJoin( lpDbOverlappedPlus->AccountInfo.szAccount, AccountCache ) == FALSE )
			{
				g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
				return;		// 로그인 하지 못한다.
			}

			bCache = TRUE;
			if( AccountCache->bActive[nSlot] == FALSE )			// 처음으로 할당할 것인가?
			{
				SAFE_DELETE( AccountCache->pMover[nSlot] );
				AccountCache->pMover[nSlot]	= new CMover;
			}
		}
		else
		{
			AccountCache	= m_pAccountMemPooler->Alloc();
			AccountCache->Init();
			AccountCache->pMover[nSlot]	= new CMover;
		}
		AccountCache->SetState( ACSTATE_LOADED );
        AccountCache->m_loginAuthKey=dwAuthKey;
		pMover	= AccountCache->pMover[nSlot];

		if( bCache && AccountCache->bActive[nSlot] )
		{
#else // __S0105_ACCOUNT_CACHE
//{{AFX
		if( m_2Mover.Lookup( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover ) )
		{
//}}AFX
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209

			CMclAutoLock	Lock1( pMover->m_AccessLock );

#ifdef __MEM_RELEASE1209
			pMover->Access();
#endif	// __MEM_RELEASE1209

#ifdef __NEWGUILD
			pMover->m_idGuild	= (u_long)qry->GetInt( "m_idGuild" );
#ifdef __GUILDWAR
			pMover->m_idWar		= (u_long)qry->GetInt( "m_idWar" );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __S0105_ACCOUNT_CACHE
			GetBank( bCache, AccountCache, qry, lpDbOverlappedPlus, nSlot, pMover->m_idPlayer );
#else // __S0105_ACCOUNT_CACHE
#ifdef __SSVRBANK
			GetBank( pMover, qry, lpDbOverlappedPlus, nSlot );
#endif // __SSVRBANK
#endif // __S0105_ACCOUNT_CACHE
			if( !lpDbOverlappedPlus->bLoadFailed ) GetMessengerFriend( pMover, qry, lpDbOverlappedPlus );
			if( lpDbOverlappedPlus->bLoadFailed )
			{
				m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
			}
#ifndef __NOLOG
#ifdef __SSVRBANK
			SendItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#ifdef __S0105_ACCOUNT_CACHE
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus, AccountCache );
#else // __S0105_ACCOUNT_CACHE
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#endif // __S0105_ACCOUNT_CACHE
#else // __SSVRBANK
			SendItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#endif // __SSVRBANK
#endif	// __NOLOG

#ifdef __S0701
			pMover->RemoveItemIK3();
#endif // __S0701

			pMover->m_dwAuthorization = (DWORD)Authorization;

#ifdef __S0105_ACCOUNT_CACHE
			for( int k = 0 ; k < 3 ; ++k )
			{
//				pMover->m_Bank[k] = AccountCache->m_Bank[k];
				pMover->m_Bank[k].Copy( AccountCache->m_Bank[k] );
				pMover->m_idPlayerBank[k] = AccountCache->m_idPlayerBank[k];
				pMover->m_dwGoldBank[k] = AccountCache->m_dwGoldBank[k];
			}
#endif // __S0105_ACCOUNT_CACHE
			
			BEFORESENDDUAL( ar, PACKETTYPE_JOIN, lpDbOverlappedPlus->dpidCache, lpDbOverlappedPlus->dpidUser );
			ar << dwAuthKey;
            ar.Write(&saveNonce,sizeof(saveNonce));ar << uidPlayer;

			PLAY_ACCOUNT playAccount;
			_tcscpy( playAccount.lpszAccount, lpDbOverlappedPlus->AccountInfo.szAccount );
			GetLocalTime( &playAccount.m_stLogin );

#ifdef __BILLING0712
			playAccount.dwBillingClass	= dwBillingClass;
#endif	// __BILLING0712
			
			ar << playAccount;
#ifdef __BUGFIX_TRANS0414
			ar << pMover->m_dwWorldID;
#else	// __BUGFIX_TRANS0414
			ar << dwWorldID;
#endif	// __BUGFIX_TRANS0414
			ar << pMover->m_dwIndex;
			pMover->Serialize( ar );
			pMover->m_UserTaskBar.Serialize( ar );
			pMover->m_Messenger.Serialize( ar );
			char szPartyName[36] = {0,};
			GetMyPartyName( qry, lpDbOverlappedPlus, pMover->m_idPlayer, szPartyName );
			ar.WriteString( szPartyName );
			ar.WriteString( szBankPass );

			ar << dwPlayTime;
			ar << dwFlyTime;
			ar << nMaximumLevel;

			TAG_ENTRY tags[MAX_TAGS];
			int count = SelectTag( qry, lpDbOverlappedPlus, pMover->m_idPlayer, tags);
			WriteTag(ar, count, tags);	// 쪽지 쓰기 

#ifdef __ADDNEWGUILD
			ar.WriteString( tGuildMember );
#endif // __ADDNEWGUILD
            if((__int64)pMover->m_nExp1!=expJoinValue)
            { WriteLog("Join: EXP revision mismatch for player %u",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
            ar.Write(&expJoinRevision,sizeof(expJoinRevision)); ar.Write(&expJoinValue,sizeof(expJoinValue)); ar.Write(&expJoinBox,sizeof(expJoinBox)); ar.Write(&expJoinDeadline,sizeof(expJoinDeadline)); ar.Write(&expJoinChannel,sizeof(expJoinChannel)); ar.Write(&collectionJoin,sizeof(collectionJoin));
            if(!m_saveDelivery.RegisterAuthoritative(saveBinding,(ULONGLONG)expJoinRevision,(ULONGLONG)expJoinValue,lpDbOverlappedPlus->AccountInfo.szAccount))
            {WriteError("SAVE_DELIVERY_REGISTER_INVARIANT");m_pDbIOData->Free(lpDbOverlappedPlus);return;}
			SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );

#ifdef __PERIODIC_0513
			PutExpLog( qrylog, pMover, 'I' );
#endif	// __PERIODIC_0513
		}
		else
		{
#ifndef __S0105_ACCOUNT_CACHE
			pMover = new CMover;
#endif // __S0105_ACCOUNT_CACHE
			
#ifdef __SSVRBANK
			pMover->m_nSlot = nSlot;
#endif // __SSVRBANK

			pMover->m_dwIndex	= (DWORD)qry->GetInt( "m_dwIndex" );
			pMover->InitProp();

			pMover->m_idPlayer	= (u_long)qry->GetInt( "m_idPlayer" );

			const auto DiscardFailedJoinMover = [&](CMover* failed) {
#ifndef __S0105_ACCOUNT_CACHE
				delete failed;
#else
				// This inactive configuration retains cache ownership; do not double-delete.
				AccountCache->bActive[nSlot] = FALSE;
				if( !bCache ) { SAFE_DELETE( AccountCache->pMover[nSlot] ); m_pAccountMemPooler->Free( AccountCache ); }
#endif
			};
			// Only Join owns this request. Stop after the first failed loader.
			#define CHECK_JOIN_LOAD() do { if( lpDbOverlappedPlus->bLoadFailed ) { \
				DiscardFailedJoinMover( pMover ); m_pDbIOData->Free( lpDbOverlappedPlus ); return; } } while(0)
			GetInventory( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
#ifdef __S0105_ACCOUNT_CACHE
#ifdef __SSVRBANK
			GetBank( bCache, AccountCache, qry, lpDbOverlappedPlus, nSlot, pMover->m_idPlayer );
#else // __SSVRBANK
			GetBank( pMover, qry, lpDbOverlappedPlus, nSlot );
#endif // __SSVRBANK
#else // __S0105_ACCOUNT_CACHE
			GetBank( pMover, qry, lpDbOverlappedPlus, nSlot );
#endif // __S0105_ACCOUNT_CACHE
			CHECK_JOIN_LOAD();
            if (!SocketPersistence129::Load(pMover->m_Inventory,pMover->m_idPlayer,0,0)) lpDbOverlappedPlus->bLoadFailed=TRUE;
#ifdef __S0105_ACCOUNT_CACHE
            for (int socketBank=0;socketBank<3;++socketBank)
                if (AccountCache->m_idPlayerBank[socketBank] &&
                    !SocketPersistence129::Load(AccountCache->m_Bank[socketBank],AccountCache->m_idPlayerBank[socketBank],1,(BYTE)socketBank))
                    lpDbOverlappedPlus->bLoadFailed=TRUE;
#else
#ifdef __SSVRBANK
            for (int socketBank=0;socketBank<3;++socketBank)
                if (pMover->m_idPlayerBank[socketBank] &&
                    !SocketPersistence129::Load(pMover->m_Bank[socketBank],pMover->m_idPlayerBank[socketBank],1,(BYTE)socketBank))
                    lpDbOverlappedPlus->bLoadFailed=TRUE;
#else
            if (!SocketPersistence129::Load(pMover->m_Bank,pMover->m_idPlayer,1,0)) lpDbOverlappedPlus->bLoadFailed=TRUE;
#endif
#endif
            CHECK_JOIN_LOAD();
			GetEquipment( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetTaskBar( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetCardCube( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetBaseCharacter( pMover, qry, lpDbOverlappedPlus, Authorization );
			CHECK_JOIN_LOAD();
			GetSkill( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetJobLv( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetQuest( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetSMMode( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			GetSKillInfluence( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			pMover->m_Messenger.m_dwMyState = (DWORD)qry->GetInt( "m_nMessengerState" );
			if(pMover->m_Messenger.m_dwMyState>=MAX_FRIENDSTAT) lpDbOverlappedPlus->bLoadFailed=TRUE;
			CHECK_JOIN_LOAD();
			GetMessengerFriend( pMover, qry, lpDbOverlappedPlus );
			CHECK_JOIN_LOAD();
			#undef CHECK_JOIN_LOAD
#ifndef __NOLOG
#ifdef __SSVRBANK
			SendItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#ifdef __S0105_ACCOUNT_CACHE
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus, AccountCache );
#else // __S0105_ACCOUNT_CACHE
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#endif // __S0105_ACCOUNT_CACHE
#else // __SSVRBANK
			SendItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );			
#endif // __SSVRBANK
#endif	// __NOLOG

#ifdef __S0701
			pMover->RemoveItemIK3();
#endif // __S0701

#ifdef __MEM_RELEASE1209
			bool bResult	= m_2Mover.insert( map<string, CMover*>::value_type( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover ) ).second;
#else	// __MEM_RELEASE1209
#ifdef __S0105_ACCOUNT_CACHE
			ULONG2STRING::iterator iter1 = m_2AccountPtr.find( pMover->m_idPlayer );
			if( iter1 == m_2AccountPtr.end() )
			{
				m_2AccountPtr.insert( map<u_long, string>::value_type( pMover->m_idPlayer, lpDbOverlappedPlus->AccountInfo.szAccount ) );
			}

			if( !bCache )
			{
				bool bResult	= m_2Account.insert( map<string, ACCOUNT_CACHE*>::value_type( lpDbOverlappedPlus->AccountInfo.szAccount, AccountCache ) ).second;
			}

			AccountCache->bActive[nSlot]	= TRUE;
#else // __S0105_ACCOUNT_CACHE
			m_2Mover.SetAt( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover );
#endif // __S0105_ACCOUNT_CACHE
#endif	// __MEM_RELEASE1209


#ifdef __S0105_ACCOUNT_CACHE
			for( int k = 0 ; k < 3 ; ++k )
			{
//				pMover->m_Bank[k] = AccountCache->m_Bank[k];
				pMover->m_Bank[k].Copy( AccountCache->m_Bank[k] );
				pMover->m_idPlayerBank[k] = AccountCache->m_idPlayerBank[k];
				pMover->m_dwGoldBank[k] = AccountCache->m_dwGoldBank[k];
			}
#endif // __S0105_ACCOUNT_CACHE

			BEFORESENDDUAL( ar, PACKETTYPE_JOIN, lpDbOverlappedPlus->dpidCache, lpDbOverlappedPlus->dpidUser );

			ar << dwAuthKey;
            ar.Write(&saveNonce,sizeof(saveNonce));ar << uidPlayer;

			PLAY_ACCOUNT playAccount;
			_tcscpy( playAccount.lpszAccount, lpDbOverlappedPlus->AccountInfo.szAccount );
			GetLocalTime( &playAccount.m_stLogin );
#ifdef __BILLING0712
			playAccount.dwBillingClass	= dwBillingClass;
#endif	// __BILLING0712
			ar << playAccount;
#ifdef __BUGFIX_TRANS0414
			pMover->m_dwWorldID		= dwWorldID;
#endif	// __BUGFIX_TRANS0414
			ar << dwWorldID;
			ar << pMover->m_dwIndex;
			pMover->Serialize( ar );			
			pMover->m_UserTaskBar.Serialize( ar );
			pMover->m_Messenger.Serialize( ar );
			char szPartyName[36] = {0,};
			GetMyPartyName( qry, lpDbOverlappedPlus, pMover->m_idPlayer, szPartyName );
			ar.WriteString( szPartyName );
			ar.WriteString( szBankPass );

			ar << dwPlayTime;
			ar << dwFlyTime;
			ar << nMaximumLevel;
			
			TAG_ENTRY tags[MAX_TAGS];
			int count = SelectTag( qry, lpDbOverlappedPlus, pMover->m_idPlayer, tags);
			WriteTag(ar, count, tags);	// 쪽지 쓰기 

#ifdef __ADDNEWGUILD
			ar.WriteString( tGuildMember );
#endif // __ADDNEWGUILD
            if((__int64)pMover->m_nExp1!=expJoinValue)
            { WriteLog("Join: EXP revision mismatch for player %u",uidPlayer);m_pDbIOData->Free(lpDbOverlappedPlus);return; }
            ar.Write(&expJoinRevision,sizeof(expJoinRevision)); ar.Write(&expJoinValue,sizeof(expJoinValue)); ar.Write(&expJoinBox,sizeof(expJoinBox)); ar.Write(&expJoinDeadline,sizeof(expJoinDeadline)); ar.Write(&expJoinChannel,sizeof(expJoinChannel)); ar.Write(&collectionJoin,sizeof(collectionJoin));
            if(!m_saveDelivery.RegisterAuthoritative(saveBinding,(ULONGLONG)expJoinRevision,(ULONGLONG)expJoinValue,lpDbOverlappedPlus->AccountInfo.szAccount))
            {WriteError("SAVE_DELIVERY_REGISTER_INVARIANT");m_pDbIOData->Free(lpDbOverlappedPlus);return;}
			SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );

#ifdef __PERIODIC_0513
			PutExpLog( qrylog, pMover, 'I' );
#endif	// __PERIODIC_0513
		}
#ifdef __ADDNEWGUILD
		g_dpCoreSrvr.SendMemberTime( pMover->m_idPlayer, tGuildMember );
#endif // __ADDNEWGUILD
	}
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}




void CDbManager::SavePlayTime( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	DWORD dwTime;
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount, sizeof(lpDbOverlappedPlus->AccountInfo.szAccount) );
#ifdef __J0519
	u_long idPlayer;
	arRead >> idPlayer;
#else	// __J0519
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPlayer, sizeof(lpDbOverlappedPlus->AccountInfo.szPlayer) );
#endif	// __J0519
	arRead >> dwTime; // 시각
	if(arRead.IsOverrun() || arRead.GetRemaining()!=0) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
	dwTime /= 1000;

#ifdef __J0519
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "U3", idPlayer, g_appInfo.dwSys, '\0', "", dwTime  )) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
#else	// __J0519
	// CHARACTER_STR 'U2','','01','','seghope',10234
	if( !IsValidPlayerNameForDb( lpDbOverlappedPlus->AccountInfo.szPlayer ) )
	{
		WriteLog( "U2: rejected invalid name from %s", lpDbOverlappedPlus->AccountInfo.szAccount );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	if(!DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "U2", 0, g_appInfo.dwSys, '\0', lpDbOverlappedPlus->AccountInfo.szPlayer, dwTime  )) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
#endif	// __J0519

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s\r\n\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szPlayer );
	}

	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __S0105_ACCOUNT_CACHE
void CDbManager::PostSavePlayer( char* sPlayer, BYTE nSlot )
{
    CMclAutoLock cacheLock(m_AddRemoveLock);
    map<string, ACCOUNT_CACHE*>::iterator owner = m_2Account.find(sPlayer);
    if( owner == m_2Account.end() || nSlot >= MAX_CHARACTER_LIST || !owner->second->pMover[nSlot]
        || m_retiredPlayerIds.count(owner->second->pMover[nSlot]->m_idPlayer) ) return;

	map<string, int>::iterator i;
	
	m_csSavePlayerset.Enter();
    ++m_saveVersions[sPlayer];
	
	i	= m_savePlayerset.find( sPlayer );
	m_savePlayerset[sPlayer] = nSlot;
	
	if( m_savePlayerset.size() == 1 )
		SetEvent( m_hWait );
	
#ifdef __J
	g_MyTrace.Add( CMyTrace::Key( "size" ), FALSE, "spooling... %d", m_savePlayerset.size() );
#endif	// __J
	
	m_csSavePlayerset.Leave();
}
#else // __S0105_ACCOUNT_CACHE
void CDbManager::PostSavePlayer( char* sPlayer )
{
    CMclAutoLock cacheLock(m_AddRemoveLock);
    CMover* owner = NULL;
#ifdef __MEM_RELEASE1209
    map<string, CMover*>::iterator found = m_2Mover.find(sPlayer);
    if( found != m_2Mover.end() ) owner = found->second;
#else
    m_2Mover.Lookup(sPlayer, owner);
#endif
    if( !owner || m_retiredPlayerIds.count(owner->m_idPlayer) ) return;

	SET_STRING::iterator i;
	
	m_csSavePlayerset.Enter();
    ++m_saveVersions[sPlayer];
	
	i	= m_savePlayerset.find( sPlayer );
	if( i == m_savePlayerset.end() )
		m_savePlayerset.insert( sPlayer );
	
	if( m_savePlayerset.size() == 1 )
		SetEvent( m_hWait );
	
#ifdef __J
	g_MyTrace.Add( CMyTrace::Key( "size" ), FALSE, "spooling... %d", m_savePlayerset.size() );
#endif	// __J
	
	m_csSavePlayerset.Leave();
}
#endif // __S0105_ACCOUNT_CACHE

void CDbManager::FinishSavePublication( const std::string& name, ULONGLONG version )
{
    CMclAutoLock lock(m_csSavePlayerset);
    // A gameplay update during journal publication stays dirty; a retired
    // generation must not be recreated by a stale spooler completion.
    map<string, ULONGLONG>::iterator current = m_saveVersions.find(name);
    if( current != m_saveVersions.end() && current->second == version )
    {
        m_savePlayerset.erase(name);
        m_saveVersions.erase(current);
    }
    g_MyTrace.Add(CMyTrace::Key("size"), FALSE, "spooling... %d", m_savePlayerset.size());
}

BOOL CDbManager::BuildPlayerSave(CMover* pMover, PLAYER_SAVE_JOB& job, char* szQuery, size_t queryCapacity)
{
    if (!pMover || !szQuery || !queryCapacity) return FALSE;
    CMclAutoLock Lock(pMover->m_AccessLock);
    job.playerId = pMover->m_idPlayer;
    job.serverId = g_appInfo.dwSys;
    job.statements.clear();
    job.expLog.clear();

	*szQuery		= '\0';
	char cActMover[50] = {0,};
	sprintf(cActMover, "%d,%d", pMover->m_pActMover->m_dwState, pMover->m_pActMover->m_dwStateFlag);
			
#ifdef __11_MONTH_JOB_PRO
	char JobSkill[1024] = {0,};
	char LicenseSkill[1024] = {0,};
	int i = 0;
	for( i = 0 ; i < (MAX_JOB_SKILL + MAX_EXPERT_SKILL + MAX_PRO_SKILL) ; i++)
	{
		char OneJobSkill[50] = {0,};
		char OneLicenseSkill[50] = {0,};

		sprintf(OneJobSkill, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
		if (!AppendSaveText(JobSkill, OneJobSkill)) return FALSE;

		sprintf(OneLicenseSkill, "%d,%d,%d,%d/", pMover->m_aLicenseSkill[i].dwExp, pMover->m_aLicenseSkill[i].dwLevel, pMover->m_aLicenseSkill[i].dwSkill, pMover->m_aLicenseSkill[i].bStop );
		if (!AppendSaveText(LicenseSkill, OneLicenseSkill)) return FALSE;
	}
	if (!AppendSaveText(JobSkill, NullStr)) return FALSE;
	if (!AppendSaveText(LicenseSkill, NullStr)) return FALSE;
#else // __11_MONTH_JOB_PRO
	char JobSkill[500] = {0,};
	char LicenseSkill[500] = {0,};
	int i = 0;
	for( i = 0 ; i < (MAX_JOB_SKILL + MAX_EXPERT_SKILL) ; i++)
	{
		char OneJobSkill[50] = {0,};
		char OneLicenseSkill[50] = {0,};
		sprintf(OneJobSkill, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
		if (!AppendSaveText(JobSkill, OneJobSkill)) return FALSE;

		sprintf(OneLicenseSkill, "%d,%d,%d,%d/", pMover->m_aLicenseSkill[i].dwExp, pMover->m_aLicenseSkill[i].dwLevel, pMover->m_aLicenseSkill[i].dwSkill, pMover->m_aLicenseSkill[i].bStop );
		if (!AppendSaveText(LicenseSkill, OneLicenseSkill)) return FALSE;
	}
	if (!AppendSaveText(JobSkill, NullStr)) return FALSE;
	if (!AppendSaveText(LicenseSkill, NullStr)) return FALSE;
#endif // __11_MONTH_JOB_PRO
		
	char JobLv[500] = {0,};
	for( i = 0 ; i < MAX_JOB ; i++)
	{
		char OneJobLv[20] = {0,};
		sprintf(OneJobLv, "%d/", pMover->m_aJobLv[i]);
		if (!AppendSaveText(JobLv, OneJobLv)) return FALSE;
	}
	if (!AppendSaveText(JobLv, NullStr)) return FALSE;

#ifdef __V050322_CACHEQUEST
	char QuestCnt[3072]	= { 0, };
	for( i = 0; i < pMover->m_nQuestSize; i++ )
	{
		char sPerQuest[128];
		sprintf( sPerQuest, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
			pMover->m_aQuest[i].m_wId, pMover->m_aQuest[i].m_nState, pMover->m_aQuest[i].m_wTime,
			pMover->m_aQuest[i].m_nKillNPCNum[0], pMover->m_aQuest[i].m_nKillNPCNum[1],
			pMover->m_aQuest[i].m_bPatrol, pMover->m_aQuest[i].m_bReserve2,	pMover->m_aQuest[i].m_bReserve3, pMover->m_aQuest[i].m_bReserve4,
			pMover->m_aQuest[i].m_bReserve5, pMover->m_aQuest[i].m_bReserve6, pMover->m_aQuest[i].m_bReserve7, pMover->m_aQuest[i].m_bReserve8
			);
		if (!AppendSaveText(QuestCnt, sPerQuest)) return FALSE;
	}
	if (!AppendSaveText(QuestCnt, NullStr)) return FALSE;

	char m_aCompleteQuest[1024] = { 0, };
	for( i = 0; i < pMover->m_nCompleteQuestSize; i++ )
	{
		char OneCompleteQuest[20] = {0,};
		sprintf(OneCompleteQuest, "%d/", pMover->m_aCompleteQuest[i]);
		if (!AppendSaveText(m_aCompleteQuest, OneCompleteQuest)) return FALSE;
	}
	if (!AppendSaveText(m_aCompleteQuest, NullStr)) return FALSE;
#else // __V050322_CACHEQUEST
	char QuestCnt[1024]	= { 0, };
	for( i = 0; i < pMover->m_nQuestSize; i++ )
	{
		char sPerQuest[32];
		sprintf( sPerQuest, "%d,%d,%d/",
			pMover->m_aQuest[i].m_wId, pMover->m_aQuest[i].m_nState, pMover->m_aQuest[i].m_wTime );
		if (!AppendSaveText(QuestCnt, sPerQuest)) return FALSE;
	}
	if (!AppendSaveText(QuestCnt, NullStr)) return FALSE;
#endif // __V050322_CACHEQUEST
	char Inven[32768] = {0,};
	char m_apIndex[500] = {0,};
	char sadwObjIndex[512]	= { 0, };
	int ch = 0;
#if defined(__S0709) && defined(__XCLOAK614) && defined(__UPGRADEBASE) && defined(__S1201_NEW_SM_CODE) && defined(__VOPTEQUIP)
	if(!SaveContainerChecked(pMover->m_Inventory,Inven,sizeof(Inven),m_apIndex,sizeof(m_apIndex),sadwObjIndex,sizeof(sadwObjIndex))) return FALSE;
#else
	for( ch = 0; ch < pMover->m_Inventory.m_dwItemMax; ch++ )	// 0-504
	{	
		char OneItem[512]	= { 0, };
		if( pMover->m_Inventory.m_apItem[ch].IsEmpty() == FALSE )
		{
#ifdef __XCLOAK614
			ItemProp *pProp = prj.GetItemProp( pMover->m_Inventory.m_apItem[ch].m_dwItemId );
			if( pProp )
			{
				if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
				{
#ifdef __S1201_NEW_SM_CODE
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
#else // __S1201_NEW_SM_CODE
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
#endif // __S1201_NEW_SM_CODE
						pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
						pMover->m_Inventory.m_apItem[ch].m_bEquip, 0/*pMover->m_Inventory.m_apItem[ch].m_nTrade*/, pMover->m_Inventory.m_apItem[ch].m_szItemText,
						pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
						pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
						pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
						pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption(), 
#ifdef __UPGRADEBASE
						pMover->m_Inventory.m_apItem[ch].m_bItemResist, pMover->m_Inventory.m_apItem[ch].m_nResistAbilityOption,
#endif // __UPGRADEBASE
						pMover->m_Inventory.m_apItem[ch].m_idGuild

#ifdef __S1201_NEW_SM_CODE
						,pMover->m_Inventory.m_apItem[ch].m_nResistSMItemId
#endif // __S1201_NEW_SM_CODE
						);
				}
				else
				{
#ifdef __S1201_NEW_SM_CODE
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
#else // __S1201_NEW_SM_CODE
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
#endif // __S1201_NEW_SM_CODE
						pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
						pMover->m_Inventory.m_apItem[ch].m_bEquip, 0/*pMover->m_Inventory.m_apItem[ch].m_nTrade*/, pMover->m_Inventory.m_apItem[ch].m_szItemText,
						pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
						pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
						pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
						pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
						,pMover->m_Inventory.m_apItem[ch].m_bItemResist, pMover->m_Inventory.m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE
#ifdef __S1201_NEW_SM_CODE
						,pMover->m_Inventory.m_apItem[ch].m_nResistSMItemId
#endif // __S1201_NEW_SM_CODE
						);
				}
				if (!AppendSaveText(Inven, OneItem)) return FALSE;
			}
			else
				Error( "SavePlayer Inventory: << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Inventory.m_apItem[ch].m_dwItemId );

#else // __XCLOAK614

#ifdef __UPGRADEBASE
			sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
			sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
				pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
				pMover->m_Inventory.m_apItem[ch].m_bEquip, 0/*pMover->m_Inventory.m_apItem[ch].m_nTrade*/, pMover->m_Inventory.m_apItem[ch].m_szItemText,
				pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
				pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
				pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
				pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
				,pMover->m_Inventory.m_apItem[ch].m_bItemResist, pMover->m_Inventory.m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE			
				);
			if (!AppendSaveText(Inven, OneItem)) return FALSE;
#endif // __XCLOAK614
		}
		char Onem_apIndex[10] = {0,};
		sprintf(Onem_apIndex, "%d/", pMover->m_Inventory.m_apIndex[ch]);
		if (!AppendSaveText(m_apIndex, Onem_apIndex)) return FALSE;

		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Inventory.m_apItem[ch].m_dwObjIndex );
		if (!AppendSaveText(sadwObjIndex, sPerObjIndex)) return FALSE;
	}
	if (!AppendSaveText(Inven, NullStr)) return FALSE;
	if (!AppendSaveText(m_apIndex, NullStr)) return FALSE;
	if (!AppendSaveText(sadwObjIndex, NullStr)) return FALSE;
#endif

#ifdef __S0105_ACCOUNT_CACHE

	ULONG2STRING::iterator iter1 = m_2AccountPtr.find( pMover->m_idPlayer );
	if( iter1 == m_2AccountPtr.end() )
	{
		Error( "Error :: Get Playerid->Account Find : %d", pMover->m_idPlayer );
		return FALSE;
	}

	ACCOUNT_CACHE* AccountCache;
	map<string, ACCOUNT_CACHE*>::iterator it	= m_2Account.find( iter1->second );
	if( it == m_2Account.end() )
	{
		Error( "Error :: Get Account->AccountCache Find : %s", iter1->second );
		return FALSE;
	}		
	else
	{
		AccountCache = it->second;
	}
				
	char Bank[3][7500] = {0,};
	char m_apIndex_Bank[3][512] = {0,};
	char sadwObjIndex_Bank[3][512]	= { 0, };
	for( int k = 0 ; k < 3 ; ++k )
	{
		
#if defined(__S0709) && defined(__XCLOAK614) && defined(__UPGRADEBASE) && defined(__S1201_NEW_SM_CODE) && defined(__VOPTEQUIP)
		if(!SaveContainerChecked(AccountCache->m_Bank[k],Bank[k],sizeof(Bank[k]),m_apIndex_Bank[k],sizeof(m_apIndex_Bank[k]),sadwObjIndex_Bank[k],sizeof(sadwObjIndex_Bank[k]))) return FALSE;
#else
		SaveBank( pMover, &AccountCache->m_Bank[k], Bank[k], m_apIndex_Bank[k], sadwObjIndex_Bank[k] );
#endif
	}
#else // __S0105_ACCOUNT_CACHE
#ifdef __SSVRBANK
	char Bank[3][7500] = {0,};
	char m_apIndex_Bank[3][512] = {0,};
	char sadwObjIndex_Bank[3][512]	= { 0, };
	for( int k = 0 ; k < 3 ; ++k )
	{
		
#if defined(__S0709) && defined(__XCLOAK614) && defined(__UPGRADEBASE) && defined(__S1201_NEW_SM_CODE) && defined(__VOPTEQUIP)
		if(!SaveContainerChecked(pMover->m_Bank[k],Bank[k],sizeof(Bank[k]),m_apIndex_Bank[k],sizeof(m_apIndex_Bank[k]),sadwObjIndex_Bank[k],sizeof(sadwObjIndex_Bank[k]))) return FALSE;
#else
		SaveBank( pMover, &pMover->m_Bank[k], Bank[k], m_apIndex_Bank[k], sadwObjIndex_Bank[k] );
#endif
	}
#else // __SSVRBANK
	char Bank[7500] = {0,};
	char m_apIndex_Bank[512] = {0,};
	char sadwObjIndex_Bank[512]	= { 0, };
	
#if defined(__S0709) && defined(__XCLOAK614) && defined(__UPGRADEBASE) && defined(__S1201_NEW_SM_CODE) && defined(__VOPTEQUIP)
		if(!SaveContainerChecked(pMover->m_Bank,Bank,sizeof(Bank),m_apIndex_Bank,sizeof(m_apIndex_Bank),sadwObjIndex_Bank,sizeof(sadwObjIndex_Bank))) return FALSE;
#else
		SaveBank( pMover, &pMover->m_Bank, Bank, m_apIndex_Bank, sadwObjIndex_Bank );
#endif
#endif // __SSVRBANK
#endif // __S0105_ACCOUNT_CACHE
	
/*
#ifdef __SSVRBANK
	char Bank[3][7500] = {0,};
	char m_apIndex_Bank[3][512] = {0,};
	char sadwObjIndex_Bank[3][512]	= { 0, };

	for( int k = 0 ; k < 3 ; ++k )
	{
		for( ch = 0; ch < pMover->m_Bank[k].m_dwItemMax; ch++ )	// 0-504
		{	
			char OneItem[512]	= { 0, };
			if( pMover->m_Bank[k].m_apItem[ch].IsEmpty() == FALSE )
			{
	#ifdef __XCLOAK614
				ItemProp *pProp = prj.GetItemProp( pMover->m_Bank[k].m_apItem[ch].m_dwItemId );
				if( pProp )
				{
					if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
					{
	#ifdef __S1201_NEW_SM_CODE
	#ifdef __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#endif // __UPGRADEBASE
	#else // __S1201_NEW_SM_CDOE
	#ifdef __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#endif // __UPGRADEBASE
	#endif // __S1201_NEW_SM_CODE
							pMover->m_Bank[k].m_apItem[ch].m_dwObjId, pMover->m_Bank[k].m_apItem[ch].m_dwItemId,
							pMover->m_Bank[k].m_apItem[ch].m_bEquip, 0, pMover->m_Bank[k].m_apItem[ch].m_szItemText,
							pMover->m_Bank[k].m_apItem[ch].m_nItemNum, pMover->m_Bank[k].m_apItem[ch].m_nRepairNumber,
							pMover->m_Bank[k].m_apItem[ch].m_nHitPoint, pMover->m_Bank[k].m_apItem[ch].m_nMaxHitPoint,
							pMover->m_Bank[k].m_apItem[ch].m_nMaterial, pMover->m_Bank[k].m_apItem[ch].m_bStolenGoods,
							pMover->m_Bank[k].m_apItem[ch].m_dwSerialNumber, pMover->m_Bank[k].m_apItem[ch].GetOption(),
	#ifdef __UPGRADEBASE
							pMover->m_Bank[k].m_apItem[ch].m_bItemResist, pMover->m_Bank[k].m_apItem[ch].m_nResistAbilityOption,
	#endif // __UPGRADEBASE
							pMover->m_Bank[k].m_apItem[ch].m_idGuild
	#ifdef __S1201_NEW_SM_CODE
							, pMover->m_Bank[k].m_apItem[ch].m_nResistSMItemId
	#endif // __S1201_NEW_SM_CODE
							);
					}
					else
					{
	#ifdef __S1201_NEW_SM_CODE
	#ifdef __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#endif // __UPGRADEBASE
	#else // __S1201_NEW_SM_CODE
	#ifdef __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
	#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
	#endif // __UPGRADEBASE
	#endif // __S1201_NEW_SM_CODE
							pMover->m_Bank[k].m_apItem[ch].m_dwObjId, pMover->m_Bank[k].m_apItem[ch].m_dwItemId,
							pMover->m_Bank[k].m_apItem[ch].m_bEquip, 0, pMover->m_Bank[k].m_apItem[ch].m_szItemText,
							pMover->m_Bank[k].m_apItem[ch].m_nItemNum, pMover->m_Bank[k].m_apItem[ch].m_nRepairNumber,
							pMover->m_Bank[k].m_apItem[ch].m_nHitPoint, pMover->m_Bank[k].m_apItem[ch].m_nMaxHitPoint,
							pMover->m_Bank[k].m_apItem[ch].m_nMaterial, pMover->m_Bank[k].m_apItem[ch].m_bStolenGoods,
							pMover->m_Bank[k].m_apItem[ch].m_dwSerialNumber, pMover->m_Bank[k].m_apItem[ch].GetOption()
	#ifdef __UPGRADEBASE
							, pMover->m_Bank[k].m_apItem[ch].m_bItemResist, pMover->m_Bank[k].m_apItem[ch].m_nResistAbilityOption
	#endif // __UPGRADEBASE
	#ifdef __S1201_NEW_SM_CODE
							, pMover->m_Bank[k].m_apItem[ch].m_nResistSMItemId
	#endif // __S1201_NEW_SM_CODE
							);
					}
					strncat(Bank[k], OneItem, sizeof(OneItem));
				}
				else
					Error( "SavePlayer Bank: << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Bank[k].m_apItem[ch].m_dwItemId );
				
	#else // __XCLOAK614
				sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
					pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
					pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
					pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
					pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
					pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
					pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption() );
				if (!AppendSaveText(Bank, OneItem)) return FALSE;
	#endif // __XCLOAK614
			}
			char Onem_apIndex[10] = {0,};
			sprintf(Onem_apIndex, "%d/", pMover->m_Bank[k].m_apIndex[ch]);
			strncat(m_apIndex_Bank[k], Onem_apIndex, sizeof(Onem_apIndex));
			
			char sPerObjIndex[16]	= { 0, };
			sprintf( sPerObjIndex, "%d/", pMover->m_Bank[k].m_apItem[ch].m_dwObjIndex );
			strcat( sadwObjIndex_Bank[k], sPerObjIndex );
		}
		strncat(Bank[k], NullStr, sizeof(NullStr));
		strncat(m_apIndex_Bank[k], NullStr, sizeof(NullStr));
		strcat( sadwObjIndex_Bank[k], NullStr );
	}
#else // __SSVRBANK
	char Bank[7500] = {0,};
	char m_apIndex_Bank[512] = {0,};
	char sadwObjIndex_Bank[512]	= { 0, };
	
	for( ch = 0; ch < pMover->m_Bank.m_dwItemMax; ch++ )	// 0-504
	{	
		char OneItem[512]	= { 0, };
		if( pMover->m_Bank.m_apItem[ch].IsEmpty() == FALSE )
		{
#ifdef __XCLOAK614
			ItemProp *pProp = prj.GetItemProp( pMover->m_Bank.m_apItem[ch].m_dwItemId );
			if( pProp )
			{
				if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
				{
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
						pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
						pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
						pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
						pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
						pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
						pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption(),
#ifdef __UPGRADEBASE
						pMover->m_Bank.m_apItem[ch].m_bItemResist, pMover->m_Bank.m_apItem[ch].m_nResistAbilityOption,
#endif // __UPGRADEBASE
						pMover->m_Bank.m_apItem[ch].m_idGuild );
				}
				else
				{
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
						sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
						pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
						pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
						pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
						pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
						pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
						pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
						, pMover->m_Bank.m_apItem[ch].m_bItemResist, pMover->m_Bank.m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE
						);
				}
				if (!AppendSaveText(Bank, OneItem)) return FALSE;
			}
			else
				Error( "SavePlayer Bank: << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Bank.m_apItem[ch].m_dwItemId );
			
#else // __XCLOAK614

#ifdef __UPGRADEBASE
			sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
			sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
				pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
				pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
				pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
				pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
				pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
				pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
				, pMover->m_Bank.m_apItem[ch].m_bItemResist, pMover->m_Bank.m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE
				);
			if (!AppendSaveText(Bank, OneItem)) return FALSE;
#endif // __XCLOAK614
		}
		char Onem_apIndex[10] = {0,};
		sprintf(Onem_apIndex, "%d/", pMover->m_Bank.m_apIndex[ch]);
		if (!AppendSaveText(m_apIndex_Bank, Onem_apIndex)) return FALSE;
		
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Bank.m_apItem[ch].m_dwObjIndex );
		if (!AppendSaveText(sadwObjIndex_Bank, sPerObjIndex)) return FALSE;
	}
	if (!AppendSaveText(Bank, NullStr)) return FALSE;
	if (!AppendSaveText(m_apIndex_Bank, NullStr)) return FALSE;
	if (!AppendSaveText(sadwObjIndex_Bank, NullStr)) return FALSE;
#endif // __SSVRBANK
*/
	char Equipment[500] = {0,};
	for( i = 0 ; i < MAX_HUMAN_PARTS ; i++)
	{
		char OneEquipment[20] = {0,};
		sprintf(OneEquipment, "%d/", pMover->m_adwEquipment[i]);
		if (!AppendSaveText(Equipment, OneEquipment)) return FALSE;
	}
	if (!AppendSaveText(Equipment, NullStr)) return FALSE;
		
#ifdef __OPTIMIZEMOVERITEM1203
	char Card[2]	= "$";
	char sCardIndex[2]	= "$";
	char sCardObjIndex[2]	= "$";
	char Cube[2]	= "$";
	char sCubeIndex[2]	= "$";
	char sCubeObjIndex[2]	= "$";
#else	// __OPTIMIZEMOVERITEM1203
	char Card[4000]		= { 0, };
	char sCardIndex[512]	= { 0, };
	char sCardObjIndex[512]		= { 0, };
	for( ch = 0 ; ch < pMover->m_Card.m_dwItemMax ; ch++ )
	{
		char OneCard[500] = {0,};
		if( pMover->m_Card.m_apItem[ch].IsEmpty() == FALSE)
		{
			sprintf(OneCard, "%d,%d,%d,%d,%s/",
				pMover->m_Card.m_apItem[ch].m_dwObjId, pMover->m_Card.m_apItem[ch].m_dwItemId,
				pMover->m_Card.m_apItem[ch].m_bEquip, 0/*pMover->m_Card.m_apItem[ch].m_nTrade*/, pMover->m_Card.m_apItem[ch].m_szItemText);
			if (!AppendSaveText(Card, OneCard)) return FALSE;
		}
		char sPerIndex[16] = {0,};
		sprintf( sPerIndex, "%d/", pMover->m_Card.m_apIndex[ch] );
		if (!AppendSaveText(sCardIndex, sPerIndex)) return FALSE;
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Card.m_apItem[ch].m_dwObjIndex );
		if (!AppendSaveText(sCardObjIndex, sPerObjIndex)) return FALSE;
	}
	if (!AppendSaveText(Card, NullStr)) return FALSE;
	if (!AppendSaveText(sCardIndex, NullStr)) return FALSE;
	if (!AppendSaveText(sCardObjIndex, NullStr)) return FALSE;

	char Cube[4000] = {0,};
	char sCubeIndex[512]	= { 0, };
	char sCubeObjIndex[512]	= { 0, };
	for( ch = 0 ; ch < pMover->m_Cube.m_dwItemMax ; ch++ )
	{
		char OneCube[500] = {0,};
		if( pMover->m_Cube.m_apItem[ch].IsEmpty() == FALSE)
		{
			sprintf(OneCube, "%d,%d,%d,%d,%s/",
				pMover->m_Cube.m_apItem[ch].m_dwObjId, pMover->m_Cube.m_apItem[ch].m_dwItemId,
				pMover->m_Cube.m_apItem[ch].m_bEquip, 0/*pMover->m_Cube.m_apItem[ch].m_nTrade*/, pMover->m_Cube.m_apItem[ch].m_szItemText);
			if (!AppendSaveText(Cube, OneCube)) return FALSE;
		}
		char sPerIndex[16] = {0,};
		sprintf( sPerIndex, "%d/", pMover->m_Cube.m_apIndex[ch] );
		if (!AppendSaveText(sCubeIndex, sPerIndex)) return FALSE;
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Cube.m_apItem[ch].m_dwObjIndex );
		if (!AppendSaveText(sCubeObjIndex, sPerObjIndex)) return FALSE;
	}
	if (!AppendSaveText(Cube, NullStr)) return FALSE;
	if (!AppendSaveText(sCubeIndex, NullStr)) return FALSE;
	if (!AppendSaveText(sCubeObjIndex, NullStr)) return FALSE;
#endif	// __OPTIMIZEMOVERITEM1203
	
	char AppletTaskBar[MAX_APPLETTASKBAR] = { 0, }; 
	char OneAppletTaskBar[MAX_TASKBAR] = { 0, };
	for( ch = 0 ; ch < MAX_SLOT_APPLET ; ch++ )
	{
		if( pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut != SHORTCUT_NONE )
		{
			sprintf( OneAppletTaskBar, "%d,%d,%d,%d,%d,%d,%d", ch, 
				pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwId, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwType,
				pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwIndex, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwUserId, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwData );

			if( pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut == SHORTCUT_CHAT)
				SetStrDBFormat( OneAppletTaskBar, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_szString );

			if (!AppendSaveText(AppletTaskBar, OneAppletTaskBar)) return FALSE;
			if (!AppendSaveText(AppletTaskBar, "/")) return FALSE;
		}
	}
	if (!AppendSaveText(AppletTaskBar, NullStr)) return FALSE;

	char ItemTaskBar[MAX_ITEMTASKBAR] = { 0, };   
	char OneItemTaskBar[MAX_TASKBAR] = { 0, };
	for( ch = 0; ch < MAX_SLOT_ITEM_COUNT; ch++ )
	{
		int j = 0;
	for( j = 0; j < MAX_SLOT_ITEM; j++ )
		{
			if( pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut != SHORTCUT_NONE )
			{
				sprintf( OneItemTaskBar, "%d,%d,%d,%d,%d,%d,%d,%d", ch, j,
				pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwId, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwType,
				pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwIndex, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwUserId, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwData );

				if( pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut == SHORTCUT_CHAT )
					SetStrDBFormat( OneItemTaskBar, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_szString );

				if (!AppendSaveText(ItemTaskBar, OneItemTaskBar)) return FALSE;
				if (!AppendSaveText(ItemTaskBar, "/")) return FALSE;
			}
		}
	}
	if (!AppendSaveText(ItemTaskBar, NullStr)) return FALSE;
		
	char SkillTaskBar[1024] = { 0, };
	for( ch = 0; ch < MAX_SLOT_QUEUE; ch++ )
	{
		char OneSkillTaskBar[256] = { 0, };
		if( pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
		{
			sprintf( OneSkillTaskBar, "%d,%d,%d,%d,%d,%d,%d/", ch,
			pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwId, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwType,
			pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwIndex, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwUserId, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwData );
			if (!AppendSaveText(SkillTaskBar, OneSkillTaskBar)) return FALSE;
		}			
	}
	if (!AppendSaveText(SkillTaskBar, NullStr)) return FALSE;


#ifdef __SM_CODE_0729SAVE
	BOOL bSMSave = FALSE;
	char szSMTime[3072] = { 0, };
	for( ch = 0 ; ch < SM_MAX ; ++ch )
	{
		if( 0 < pMover->m_dwSMTime[ch] )
		{
			bSMSave = TRUE;
		}
		char OneSMTime[256] = { 0, };
		if( ch == SM_MAX_HP50 )
		{
			sprintf( OneSMTime, "%d,%d,", pMover->m_dwSMTime[ch], pMover->m_nPlusMaxHitPoint );
		}
#ifdef __S1201_NEW_SM_CODE
		else
		if( ch == SM_RESIST_ATTACK_LEFT )
		{
			sprintf( OneSMTime, "%d,%d,", pMover->m_dwSMTime[ch], pMover->m_nAttackResistLeft );
		}
		else
		if( ch == SM_RESIST_ATTACK_RIGHT )
		{
			sprintf( OneSMTime, "%d,%d,", pMover->m_dwSMTime[ch], pMover->m_nAttackResistRight );
		}
		else
		if( ch == SM_RESIST_DEFENSE )
		{
			sprintf( OneSMTime, "%d,%d,", pMover->m_dwSMTime[ch], pMover->m_nDefenseResist );
		}
#else // __S1201_NEW_SM_CODE
		else
		if( ch == SM_RESIST_ATTACK_LEFT || ch == SM_RESIST_ATTACK_RIGHT || ch == SM_RESIST_DEFENSE )
		{
			sprintf( OneSMTime, "%d,%d,", pMover->m_dwSMTime[ch], (BYTE)0xff );
		}
#endif // __S1201_NEW_SM_CODE
		else
		{
			sprintf( OneSMTime, "%d,", pMover->m_dwSMTime[ch] );
		}
		if (!AppendSaveText(szSMTime, OneSMTime)) return FALSE;
	}
	if (!AppendSaveText(szSMTime, NullStr)) return FALSE;

	if( bSMSave == FALSE )
	{
		memset( szSMTime, 0, sizeof( szSMTime ) );
	}
#endif // __SM_CODE_0729SAVE

#ifdef __SSKILLINFLUENCE
	char szSkillInfluence[3072] = { 0, };
	for( ch = 0 ; ch < MAX_SKILLINFLUENCE ; ++ ch )
	{
		char OneSkillInfluence[256] = { 0, };

#ifdef __XITEMBUFF
		sprintf( OneSkillInfluence, "%d,%d,%d,%d/", pMover->m_SkillState.m_aSkillInfluence[ch].wType, pMover->m_SkillState.m_aSkillInfluence[ch].wID, pMover->m_SkillState.m_aSkillInfluence[ch].dwLevel, pMover->m_SkillState.m_aSkillInfluence[ch].tmCount );
#else
		sprintf( OneSkillInfluence, "%d,%d,%d/", pMover->m_SkillState.m_aSkillInfluence[ch].dwSkill, pMover->m_SkillState.m_aSkillInfluence[ch].dwLevel, pMover->m_SkillState.m_aSkillInfluence[ch].tmCount );
#endif
		if (!AppendSaveText(szSkillInfluence, OneSkillInfluence)) return FALSE;
	}
	if (!AppendSaveText(szSkillInfluence, NullStr)) return FALSE;
#endif // __SSKILLINFLUENCE

#ifdef __PERIODIC_0513
    // Capture optional telemetry separately; never replay it inside the state transaction.
    const DWORD logTick = GetTickCount();
    if (!pMover->m_dwPeriodicTick || static_cast<LONG>(logTick - pMover->m_dwPeriodicTick) >= 0)
    {
        char logSql[1024] = {0};
        DBQryLog(logSql, "L1", pMover->m_idPlayer, g_appInfo.dwSys,
            pMover->m_nExp1, pMover->m_nLevel, pMover->m_nJob,
            pMover->m_aJobLv[pMover->m_nJob], pMover->m_nFlightLv,
            pMover->m_nStr, pMover->m_nDex, pMover->m_nInt, pMover->m_nSta,
            pMover->m_nRemainGP, pMover->m_nRemainLP,
            pMover->m_dwPeriodicTick == 0 ? 'O' : 'P', 0, '\0', 0, 0, 0, pMover->GetGold(), 0);
        job.expLog = logSql;
        pMover->m_dwPeriodicTick = logTick + MIN(120);
    }
#endif	// __PERIODIC_0513

	// CHARACTER_STR 'U1','000001','01' ...
	if( !DBQryCharacter( szQuery, queryCapacity, "U1", pMover->m_idPlayer, g_appInfo.dwSys,
		"", pMover->m_szName, 0, pMover->m_dwWorldID, 
		pMover->m_dwIndex, pMover->m_vPos.x, pMover->m_vPos.y, pMover->m_vPos.z,
		pMover->m_szCharacterKey, pMover->m_dwSkinSet, pMover->m_dwHairMesh, pMover->m_dwHairColor,
		pMover->m_dwHeadMesh, pMover->GetSex(), pMover->m_vScale.x, pMover->m_dwMotion, pMover->m_fAngle, 
//		pMover->m_nHitPoint, pMover->m_nManaPoint, pMover->m_nFatiguePoint, pMover->m_dwRideItemIdx, pMover->m_dwGold,
		pMover->m_nHitPoint, pMover->m_nManaPoint, pMover->m_nFatiguePoint, pMover->m_dwRideItemIdx, pMover->GetGold(),
		pMover->m_nJob, cActMover, pMover->m_nStr, pMover->m_nSta, pMover->m_nDex, pMover->m_nInt,
		pMover->m_nLevel, pMover->m_nExp1, pMover->m_nExp2, JobSkill, LicenseSkill, JobLv, pMover->m_dwExpertLv, pMover->m_idMarkingWorld,
		pMover->m_vMarkingPos.x, pMover->m_vMarkingPos.y, pMover->m_vMarkingPos.z, pMover->m_nRemainGP, pMover->m_nRemainLP, pMover->m_nFlightLv,
		pMover->m_nFxp, pMover->m_nTxp, QuestCnt, 'F', pMover->m_dwMode, pMover->m_idparty,
		pMover->m_nNumKill, pMover->m_idMurderer, pMover->m_nSlaughter, pMover->m_nFame,
		pMover->m_nDeathExp, pMover->m_nDeathLevel, pMover->m_dwFlyTime, pMover->m_Messenger.m_dwMyState,
		0, Card, sCardIndex, sCardObjIndex, Cube, sCubeIndex, sCubeObjIndex, Inven, m_apIndex, Equipment, 
		sadwObjIndex, AppletTaskBar, ItemTaskBar, SkillTaskBar, pMover->m_UserTaskBar.m_nActionPoint, 
#ifdef __S0105_ACCOUNT_CACHE
		Bank[pMover->m_nSlot], m_apIndex_Bank[pMover->m_nSlot], sadwObjIndex_Bank[pMover->m_nSlot], AccountCache->m_dwGoldBank[pMover->m_nSlot], pMover->m_nFuel
#else // __S0105_ACCOUNT_CACHE
#ifdef __SSVRBANK
		Bank[pMover->m_nSlot], m_apIndex_Bank[pMover->m_nSlot], sadwObjIndex_Bank[pMover->m_nSlot], pMover->m_dwGoldBank[pMover->m_nSlot], pMover->m_nFuel
#else // __SSVRBANK
		Bank, m_apIndex_Bank, sadwObjIndex_Bank, pMover->m_dwGoldBank, pMover->m_nFuel
#endif // __SSVRBANK
#endif // __S0105_ACCOUNT_CACHE
#ifdef __XACCFUEL0708
		, pMover->m_tmAccFuel
#endif // __XACCFUEL0708
#ifdef __SM_CODE_0729SAVE
		, szSMTime
#endif // __SM_CODE_0729SAVE
#ifdef __SSKILLINFLUENCE
		, szSkillInfluence
#endif // __SSKILLINFLUENCE
#ifdef __11_MONTH_JOB_PRO
		, pMover->m_dwSkillPoint
#endif // __11_MONTH_JOB_PRO
#ifdef __V050322_CACHEQUEST
		, m_aCompleteQuest
#endif // __V050322_CACHEQUEST
		) ) return FALSE;

    job.statements.push_back(szQuery);
    BuildMessengerSave(pMover, job, szQuery);

#ifdef __S0105_ACCOUNT_CACHE
	// 다른 서버 Bank 저장
	for( i = 0 ; i < 3 ; ++i )
	{
		if( AccountCache->m_idPlayerBank[i] != 0 && i != pMover->m_nSlot )
		{
			ADDBANK_QUERYINFO BankQuery( "U1" );
			BankQuery.idPlayer = AccountCache->m_idPlayerBank[i];
			BankQuery.dwGoldBank = AccountCache->m_dwGoldBank[i];
			BankQuery.pszBank = Bank[i];
			BankQuery.pszBankIndex = m_apIndex_Bank[i];
			BankQuery.pszObjIndexBank = sadwObjIndex_Bank[i];
			DBQryAddBankSave( szQuery, BankQuery );
			job.statements.push_back(szQuery);
		}
	}
#else // __S0105_ACCOUNT_CACHE
#ifdef __SSVRBANK
	// 다른 서버 Bank 저장
	for( i = 0 ; i < 3 ; ++i )
	{
		if( pMover->m_idPlayerBank[i] != 0 && i != pMover->m_nSlot )
		{
			ADDBANK_QUERYINFO BankQuery( "U1" );
			BankQuery.idPlayer = pMover->m_idPlayerBank[i];
			BankQuery.dwGoldBank = pMover->m_dwGoldBank[i];
			BankQuery.pszBank = Bank[i];
			BankQuery.pszBankIndex = m_apIndex_Bank[i];
			BankQuery.pszObjIndexBank = sadwObjIndex_Bank[i];
			DBQryAddBankSave( szQuery, BankQuery );
			job.statements.push_back(szQuery);
		}
	}
#endif // __SSVRBANK
#endif // __S0105_ACCOUNT_CACHE
    if (!SocketPersistence129::Append(job,pMover->m_Inventory,pMover->m_idPlayer,0,0)) return FALSE;
#ifdef __S0105_ACCOUNT_CACHE
    for (int socketBank=0;socketBank<3;++socketBank)
        if (AccountCache->m_idPlayerBank[socketBank] &&
            !SocketPersistence129::Append(job,AccountCache->m_Bank[socketBank],AccountCache->m_idPlayerBank[socketBank],1,(BYTE)socketBank)) return FALSE;
#else
#ifdef __SSVRBANK
    for (int socketBank=0;socketBank<3;++socketBank)
        if (pMover->m_idPlayerBank[socketBank] &&
            !SocketPersistence129::Append(job,pMover->m_Bank[socketBank],pMover->m_idPlayerBank[socketBank],1,(BYTE)socketBank)) return FALSE;
#else
    if (!SocketPersistence129::Append(job,pMover->m_Bank,pMover->m_idPlayer,1,0)) return FALSE;
#endif
#endif
    if (job.statements.size()>SaveJournal::MAX_STATEMENTS) return FALSE;
    map<DWORD, ExpBox125::Tag>::const_iterator tagged = m_pendingExpBoxTags.find(pMover->m_idPlayer);
    if (tagged != m_pendingExpBoxTags.end())
    {
        const ExpBox125::Tag& t = tagged->second;
        if (!ExpBox125::Valid(t) || (t.kind != ExpBox125::DEATH_LOSS && t.kind != ExpBox125::CLAIM) ||
            t.owner != pMover->m_idPlayer || t.expAfter != (uint64_t)pMover->m_nExp1) return FALSE;
        char expBoxSql[512];
        sprintf_s(expBoxSql, sizeof(expBoxSql),
            "EXEC dbo.EXP_BOX_APPLY_V2 %u,%I64u,%u,%I64u,%I64u,%I64u,%I64u,%u,%u,%.9g,%.9g,%.9g,%u,%u,%I64u,%I64u",
            t.owner,t.event,t.kind,t.revision,t.expBefore,t.expAfter,t.amount,
            t.world,t.layer,t.x,t.y,t.z,t.levelBefore,t.levelAfter,t.boundary,t.loss);
        job.statements.push_back(expBoxSql);
        job.hasExpBoxTag = TRUE;
        job.expBoxTag = t;
        job.fvs2Kind = t.kind == ExpBox125::DEATH_LOSS ?
            UnifiedJournal176::EXP_DEATH : UnifiedJournal176::EXP_CLAIM;
    }
    return !job.statements.empty();
}


BOOL CDbManager::BuildFencedSave(CMover* mover, const ExpBox125::SaveEnvelope& envelope, PLAYER_SAVE_JOB& job)
{
    if (!mover || !ExpBox125::Valid(envelope) || envelope.owner != mover->m_idPlayer ||
        envelope.expAfter != (uint64_t)mover->m_nExp1) return FALSE;
    char query[65536];
    if (!BuildPlayerSave(mover,job,query,sizeof(query))) return FALSE;
    char sql[512];
    sprintf_s(sql,sizeof(sql),"EXEC dbo.EXP_BOX_SAVE_GUARD_V1 %u,%I64u,%I64u,%I64u",
        envelope.owner,envelope.revision,envelope.expBefore,envelope.expAfter);
    job.statements.insert(job.statements.begin(),sql);
    if (!job.hasExpBoxTag)
    {
        sprintf_s(sql,sizeof(sql),"EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 %u,%I64u,%I64u,%I64u",
            envelope.owner,envelope.revision,envelope.expBefore,envelope.expAfter);
        job.statements.push_back(sql);
    }
    job.hasSaveFence=TRUE;
    job.expectedRevision=envelope.revision;
    job.expBefore=envelope.expBefore;
    job.expAfter=envelope.expAfter;
    job.sessionId=envelope.sessionId;
    memcpy(job.saveId,envelope.saveId,16);
    return job.statements.size()<=SaveJournal::MAX_STATEMENTS;
}

BOOL CDbManager::OpenPlayerID( void )
{
	// CHARACTER_STR 'S3','',@iserverindex
	CQuery qry;

	if( qry.Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		AfxMessageBox( "Error : Not Connect Character DB" );
		return FALSE;
	}
	char szQuery[40960];

	char szPlayer[36];
	u_long id	=0;
	
	if(!DBQryCharacter(szQuery,sizeof(szQuery),"S3",0,g_appInfo.dwSys)) return FALSE;
	
	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}


	while( qry.Fetch() )
	{
		qry.GetStr( "m_szName", szPlayer );
		id	= qry.GetInt( "m_idPlayer" );
		m_ulong2str.insert( map<u_long, string>::value_type( id, szPlayer ) );
	}
	m_idPlayer	= id;
	return TRUE;
}

BOOL CDbManager::GetPartyName( void )
{
	CQuery qry;
	
	if( qry.Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		return FALSE;
	}
	
	char szQuery[256], szPartyName[36];
	u_long id	=0;

	
	sprintf( szQuery,
		"PARTY_STR 'S2','','%02d'",
		g_appInfo.dwSys );

	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}
	
	while( qry.Fetch() )
	{
		qry.GetStr( "partyname", szPartyName );
		id	= qry.GetInt( "m_idPlayer" );
		m_2PartyNamePtr.insert( map<u_long, string>::value_type( id, szPartyName ) );
	}
	m_idPlayer	= id;
	return TRUE;	
}

BOOL CDbManager::SetMessenger( void )
{
	CQuery qry;
	
	if( qry.Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		return FALSE;
	}
	
	char szQuery[256];
	
	sprintf( szQuery,
		"MESSENGER_STR 'D1','','%02d'",
		g_appInfo.dwSys );
	
	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}
	return TRUE;	
}

BOOL CDbManager::GetMyPartyName( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, u_long uidPlayer, char * szPartyName )
{
	sprintf( lpDbOverlappedPlus->szQuery,
		"PARTY_STR 'S1','%06d','%02d'",
		uidPlayer, g_appInfo.dwSys );
	
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		return FALSE;
	}
	
	if( qry->Fetch() )
	{
		qry->GetStr( "partyname", szPartyName );
	}
	return TRUE;
}

void CDbManager::LogPlayConnect( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int		iServer_No;				// 서버 번호
	DWORD	iMap_No;				// 맵 번호
	char	cIP[16] = { 0, };		// 접속한 넘의 아이피
	DWORD	dConnectTime;
	DWORD	dSeed;					// 돈
	SYSTEMTIME	siIn;
	u_long	uidPlayer;
	
	iServer_No	= g_appInfo.dwSys;
	arRead >> iMap_No;
	arRead.Read( &siIn, sizeof(SYSTEMTIME) );
	arRead.ReadString(cIP);
	arRead >> dSeed;
	arRead >> uidPlayer;

	CTime tIn( siIn ), tOut	= CTime::GetCurrentTime();
	CTimeSpan tConnect	= tOut - tIn;
	
	CString strOut = tOut.Format( "%Y%m%d%H%M%S" );

	CString strIn	= tIn.Format( "%Y%m%d%H%M%S" );
	dConnectTime	= (DWORD)tConnect.GetTotalSeconds();
	char timebuf[15] = {0,};
	strncpy( timebuf, (LPCTSTR)strIn, 14 );
	
//	LOG_STR 'L5', @im_idPlayer,@iserverindex,0,0,0,0,0, 0,0,0,0,0,0,'',	0,'',0,0,0,0,0,	'',0,0,0,'',0,0, 10,@iStart_Time,@iTotalPlayTime,@iremoteIP
//	LOG_STR 'L5', '000001','01',0,0,0,0,0, 0,0,0,0,0,0,'0',0,'',0,0,0,0,0,'',0,0,0,'',0,0, 10, '20030930123123',100,'61.33.151.12'
	DBQryLog( lpDbOverlappedPlus->szQuery, "L5", uidPlayer, g_appInfo.dwSys, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'A', iMap_No, '\0',
		0.0f, 0.0f, 0.0f, 0, 0, '\0', dSeed, 0, 0, '\0', 0, 0, 0, timebuf, dConnectTime, cIP );

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%d, %s", __FILE__, __LINE__, uidPlayer, lpDbOverlappedPlus->szQuery );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __J0315
void CDbManager::InsertFrequency( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	BYTE nType;
	int cb;
	FREQUENCY aFrequency[10];
	memset( aFrequency, 0, sizeof(FREQUENCY) * 10 );
	ar >> nType >> cb;
	ar.Read( aFrequency, sizeof(FREQUENCY)*cb );
	// nType 'R' = LOG_RESPAWN_TBL = LF, 'S' = LOG_SKILL_FREQUENCY_TBL = LE

	if( (char)nType == 'R' )
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "LF", 0, 0, 
			aFrequency[0].dwId, aFrequency[0].lFrequency, aFrequency[1].dwId, aFrequency[1].lFrequency,
			aFrequency[2].dwId, aFrequency[2].lFrequency, aFrequency[3].dwId, aFrequency[3].lFrequency,
			aFrequency[4].dwId, aFrequency[4].lFrequency, aFrequency[5].dwId, (char)nType, aFrequency[5].lFrequency,
			'\0', 0, 0, 0,
			aFrequency[6].dwId, aFrequency[6].lFrequency, '\0', aFrequency[7].dwId, aFrequency[7].lFrequency,
			aFrequency[8].dwId, '\0', aFrequency[8].lFrequency, aFrequency[9].dwId, aFrequency[9].lFrequency );	
	}
	else
	if( (char)nType == 'S' )
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "LE", 0, 0, 
			aFrequency[0].dwId, aFrequency[0].lFrequency, aFrequency[1].dwId, aFrequency[1].lFrequency,
			aFrequency[2].dwId, aFrequency[2].lFrequency, aFrequency[3].dwId, aFrequency[3].lFrequency,
			aFrequency[4].dwId, aFrequency[4].lFrequency, aFrequency[5].dwId, (char)nType, aFrequency[5].lFrequency,
			'\0', 0, 0, 0,
			aFrequency[6].dwId, aFrequency[6].lFrequency, '\0', aFrequency[7].dwId, aFrequency[7].lFrequency,
			aFrequency[8].dwId, '\0', aFrequency[8].lFrequency, aFrequency[9].dwId, aFrequency[9].lFrequency
			);	
	}

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, qry );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __J0315

void CDbManager::AddPartyName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long uidPlayer;
	TCHAR	sParty[33];		
	arRead >> uidPlayer;
    if(!CharacterQueryText::ReadText(arRead,sParty)||arRead.GetRemaining()!=0||
       !uidPlayer||!GameNamePolicyV1::Valid(sParty)){
        m_pDbIOData->Free(lpDbOverlappedPlus);return;
    }

	sprintf( lpDbOverlappedPlus->szQuery,
		"PARTY_STR 'A1','%06d','%02d','%s'",
		uidPlayer, g_appInfo.dwSys, sParty );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
	ULONG2STRING::iterator iter = m_2PartyNamePtr.find( uidPlayer );
	if( iter != m_2PartyNamePtr.end() )
		m_2PartyNamePtr.erase( iter );

	m_2PartyNamePtr.insert( map<u_long, string>::value_type( uidPlayer, sParty ) );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::RemoveFriend( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	u_long uidPlayer, uidFriend;		
	arRead >> uidPlayer >> uidFriend;

	// 친구 삭제
	/*  MESSENGER_STR 'D1',@im_idPlayer,@iserverindex,@if_idPlayer
		MESSENGER_STR 'D1','000001','01','000002' */
	sprintf( lpDbOverlappedPlus->szQuery,
		"MESSENGER_STR 'D1','%06d','%02d','%06d'",
		uidPlayer, g_appInfo.dwSys, uidFriend);

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}


void CDbManager::GetMessengerFriend( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS request )
{
	CMessenger pending;
	pending.m_dwMyState=pMover->m_Messenger.m_dwMyState;
	sprintf(request->szQuery,"MESSENGER_STR 'S1','%06d','%02d'",pMover->m_idPlayer,g_appInfo.dwSys);
	if(!qry->Exec(request->szQuery)) { request->bLoadFailed=TRUE; return; }
	while(qry->Fetch())
	{
		int rawId=qry->GetInt("f_idPlayer");
		if(rawId<=0) { request->bLoadFailed=TRUE; return; }
		u_long id=(u_long)rawId;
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
		int rawId=qry->GetInt("f_idPlayer");
		if(rawId<=0) { request->bLoadFailed=TRUE; return; }
		u_long id=(u_long)rawId;
		if(!id||id==pMover->m_idPlayer||pending.m_adifferntFriend.size()>=MAX_FRIEND||!pending.AddDefferntFriend(id))
		{ request->bLoadFailed=TRUE; return; }
	}
	if(!qry->FetchReachedEnd()) { request->bLoadFailed=TRUE; return; }
	pMover->m_Messenger.m_aFriend.swap(pending.m_aFriend);
	pMover->m_Messenger.m_adifferntFriend.swap(pending.m_adifferntFriend);
}

void CDbManager::BuildMessengerSave(CMover* pMover, PLAYER_SAVE_JOB& job, char* szQuery)
{
	for( C2FriendPtr::iterator i	= pMover->m_Messenger.m_aFriend.begin(); i != pMover->m_Messenger.m_aFriend.end(); ++i )
	{
		LPFRIEND pFriend = (LPFRIEND)i->second;
		pFriend->dwUserId;

		if( pFriend->bSave )
		{
			// 메신저 추가시 성별하고 직업은 DB에서 자체적으로 Join을 해서 성별과 직업을 가지고 옴
#ifdef __S1008_BUG_MESSENGER
			sprintf( szQuery,
				"MESSENGER_STR @iGu='A1',@im_idPlayer='%06d',@iserverindex='%02d',@if_idPlayer='%06d',@im_dwState=%d", 
				pMover->m_idPlayer, g_appInfo.dwSys, pFriend->dwUserId, pFriend->dwState ); 
#else // __S1008_BUG_MESSENGER
			sprintf( szQuery,
				"MESSENGER_STR 'A1','%06d','%02d','%06d'", //, %d, %d",
				pMover->m_idPlayer, g_appInfo.dwSys, pFriend->dwUserId); //, pFriend->nSex, pFriend->nJob );			
#endif // __S1008_BUG_MESSENGER

			job.statements.push_back(szQuery);
		}
	}
}

#ifdef __SSVRBANK
void CDbManager::SendItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
#else // __SSVRBANK
void CDbManager::SendItemtoCharacter( CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
#endif // __SSVRBANK
{
//	while(1) 
//	{
		// CHARACTER_STR 'S4',@im_idPlayer,@iserverindex
		DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "S4", pMover->m_idPlayer, g_appInfo.dwSys );

		if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			return;
		}
		
		while( qry->Fetch() )
		{
			char OneItem[MAX_PATH];
			int nNo, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, nCharged;
			nCharged = 1;


			if( GetSendItem( qry, nNo, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, nCharged ) == FALSE )
				return;

			if( 0 == strcmp( OneItem, "penya" ) )				// 페냐인지 확인
			{
				// Penya 지급
				if( SendPenya( qry1, lpDbOverlappedPlus->szQuery, pMover, Item_Count, nNo ) == FALSE )
				{
					WriteLog( "SendItem::SendPenya PlayerName = %s, Item_Count = %d Qry = %s", pMover->m_szName, Item_Count, lpDbOverlappedPlus->szQuery );
					return;
				}

#ifndef __NOLOG
				LogItemInfo aLogItem;
				aLogItem.SendName = pMover->m_szName;
				aLogItem.RecvName = "DB";
//				aLogItem.Gold = pMover->m_dwGold - Item_Count;
//				aLogItem.Gold2 = pMover->m_dwGold;
				aLogItem.Gold = pMover->GetGold() - Item_Count;
				aLogItem.Gold2 = pMover->GetGold();
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = Item_Count;
				aLogItem.Action = "U";
				if( ItemLogQuery( qrylog, "LC", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
					return;
#endif // __NOLOG

			}
			else	// 아이템 지급
			{
				DWORD dwSerialNumber = SendItem( qry1, lpDbOverlappedPlus->szQuery, nNo, pMover, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, nCharged );
				if( dwSerialNumber != 0 )
				{
#ifndef __NOLOG
					LogItemInfo aLogItem;
					aLogItem.SendName = pMover->m_szName;
					aLogItem.RecvName = "DB";
//					aLogItem.Gold = pMover->m_dwGold;
//					aLogItem.Gold2 = pMover->m_dwGold;
					aLogItem.Gold = pMover->GetGold();
					aLogItem.Gold2 = pMover->GetGold();
					aLogItem.ItemName = OneItem;
					aLogItem.itemNumber = Item_Count;
					aLogItem.ItemNo = dwSerialNumber;
					aLogItem.nAbilityOption = m_nAbilityOption;
					aLogItem.nItemResist = nItemResist;
					aLogItem.nResistAbilityOption = nResistAbilityOption;
					aLogItem.Action = "U";
					if( ItemLogQuery( qrylog, "LC", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
						return;
#endif // __NOLOG
				}
				else
				{
					return;
				}
			}
		}
//		else
//		{
//			return;
//		}
//	}
}

BOOL CDbManager::GetSendItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption, int &nCharged )
{
	nNo = pQry->GetInt( "m_nNo" );										// 유니크 넘버
	pQry->GetStr( "Item_Name", pOneItem );								// 이름

	nItem_Count				= pQry->GetInt( "Item_count" );				// 갯수
	nAbilityOption			= pQry->GetInt( "m_nAbilityOption" );		// AbilityOption ( + ) Option
	nItemResist				= pQry->GetInt( "m_bItemResist" );			// 속성값	
	nResistAbilityOption	= pQry->GetInt( "m_nResistAbilityOption" );	// 속성에 대한 Option값
#ifdef __PIERCING_SM_TIME
	nCharged				= pQry->GetInt( "m_bCharged" );				// 상용화 아이템인지 확인 0 : 상용화, 1 : 상용화 아님
	if( 0 < nCharged )
		nCharged = 0;
	else
		nCharged = 1;
#endif // __PIERCING_SM_TIME

	if( 0 == strcmp( pOneItem, "NULL") )
	{
		WriteLog( "Send NULL Item_Name : %s", pOneItem );
		return FALSE;
	}

	if( nItem_Count == -100 || nItem_Count == 0 )
		nItem_Count = 1;

	if( nAbilityOption == -100 )
		nAbilityOption = 0;

	if( nItemResist == -100 )
		nItemResist = 0;

	if( nResistAbilityOption == -100 )
		nResistAbilityOption = 0;

	return TRUE;
}

BOOL CDbManager::SendPenya( CQuery *pQry, char* szSql, CMover* pMover, int nPenya, int nNo )
{
	if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
		return FALSE;
 
//	ULONGLONG ullSumGold = pMover->m_dwGold + nPenya;
//	DWORD dwError = 0xffffffff;
//	if( dwError < ullSumGold )
//	{
//		pMover->m_dwGold = dwError;
//	}
//	else
//	{
//		pMover->m_dwGold = ullSumGold;
//	}
	pMover->AddGold( nPenya, FALSE );
	return TRUE;
}

DWORD CDbManager::SendItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nCharged )
{
	DWORD dwSerialNumber = 0;
#ifdef __S0604
	BOOL bIndex = TRUE;
	// 인덱스로도 GetItemProp이 되게
	int i = 0;
for( i = 0 ; i < strlen( szItemName ) && bIndex == TRUE ; i++ )
	{
		if( FALSE == isdigit( szItemName[i] ) )
		{
			bIndex = FALSE;
		}
	}
	ItemProp* pItemProp = NULL;
	if( bIndex )
		pItemProp		= prj.GetItemProp( _ttoi( szItemName ) );	
	else
		pItemProp		= prj.GetItemProp( szItemName );	
#else // __S0604
	ItemProp* pItemProp		= prj.GetItemProp( szItemName );	
#endif // __S0604
	// 만약 강화 아이템을 넣어야 한다면, Item_Send 테이블에 강화 정도를 나타내는 컬럼을 추가하여 읽은 후, 이 함수 마지막 인자(현재 0)를  그 값으로 대체한다.
	if( pItemProp )
	{
		dwSerialNumber = xRand();
		if( pMover->AddItem( ITYPE_ITEM, pItemProp->dwID, nItemCount, nAbilityOption, dwSerialNumber, nItemResist, nResistAbilityOption, nCharged ) == FALSE ) // 실재로 아이템을 넣음
		{
			FILEOUT( "..\\SendItem.log", "Error Full IdPlayer = %d, PlayerName = %s, ItemName : %s", pMover->m_idPlayer, pMover->m_szName,  szItemName );
			return 0;
		}

		if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
		{
//			FILEOUT( "..\\SendItem.log", "Success IdPlayer = %d, PlayerName = %s, ItemName : %s", pMover->m_idPlayer, pMover->m_szName,  szItemName );
			return 0;
		}
	}
	else
	{
		if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
		{
			FILEOUT( "..\\SendItem.log", "Error Not PropElem IdPlayer = %d, PlayerName = %s, ItemName : %s", pMover->m_idPlayer, pMover->m_szName,  szItemName );
			return 0;
		}
	}
	return dwSerialNumber;
}

BOOL CDbManager::SendItemDeleteQuery( CQuery *pQry, char* szSql, int nNo )
{
    char deleteQuery[256];
	DBQryCharacter( deleteQuery, sizeof(deleteQuery), "S5", 0, 0, "", "", nNo );
	
	if( FALSE == pQry->Exec( deleteQuery ) )
	{
		WriteLog( "SendItemDeleteQuery :: nNo = %d", nNo );
		return FALSE;
	}
	
	if( pQry->Fetch() )
	{
		int nError	= pQry->GetInt( "fError" );
		if( nError == 0 )
		{
			return FALSE;
		}
	}
	return TRUE;
}

BOOL CDbManager::ItemLogQuery( CQuery *pQryLog, char *szQueryState, const LogItemInfo& info, u_long uIdPlayer, int nNo, char *szItemName )
{
	char szQuerylog[4096] = { 0, };

	DBQryLog( szQuerylog, szQueryState, uIdPlayer , g_appInfo.dwSys, nNo, 0, 0, 0, 0, info.nItemResist, info.nResistAbilityOption, 0, 0, 0, 0, 'A', 0, '\0',
		0.0f, 0.0f, 0.0f, 0, 0, "\0", 0, 0, 0, szItemName, 0, info.itemNumber );
			
	if( FALSE == pQryLog->Exec( szQuerylog ) )
	{
		WriteLog( "%s, %d\tSendItemLogQuery LC = %s", __FILE__, __LINE__, szQuerylog );
		return FALSE;
	}
	
	DBQryNewItemLog( szQuerylog, info );
	
	if( FALSE == pQryLog->Exec( szQuerylog ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
		return FALSE;
	}
	return TRUE;
}

#ifdef __SSVRBANK
#ifdef __S0105_ACCOUNT_CACHE
void CDbManager::RemoveItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, ACCOUNT_CACHE* AccountCache )
#else // __S0105_ACCOUNT_CACHE
void CDbManager::RemoveItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
#endif // __S0105_ACCOUNT_CACHE
#else // __SSVRBANK
void CDbManager::RemoveItemtoCharacter( CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
#endif // __SSVRBANK
{
#ifndef __SSVRBANK
	int nSlot = 0;
#endif // __SSVRBANK
//	while(1) 
//	{
		//  CHARACTER_STR 'S6',@im_idPlayer,@iserverindex
		DBQryCharacter( lpDbOverlappedPlus->szQuery, sizeof(lpDbOverlappedPlus->szQuery), "S6", pMover->m_idPlayer, g_appInfo.dwSys );
		
		if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			return;
		}
		
		while( qry->Fetch() )
		{
			char chState;
			char OneItem[MAX_PATH];
			int nNo, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption;
			int dwSerialNumber;
			BOOL bIsPenya = FALSE;
			
			if( GetRemoveItem( qry, nNo, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, chState ) == FALSE )
				return;


			if( 0 == strcmp( OneItem, "penya" ) )				// 페냐인지 확인
			{
#ifdef __S0105_ACCOUNT_CACHE
				if( RemovePenya( qry1, lpDbOverlappedPlus->szQuery, pMover, Item_Count, nNo, chState, nSlot, AccountCache ) == FALSE )
#else // __S0105_ACCOUNT_CACHE
				if( RemovePenya( qry1, lpDbOverlappedPlus->szQuery, pMover, Item_Count, nNo, chState, nSlot ) == FALSE )
#endif // __S0105_ACCOUNT_CACHE
				{
					WriteLog( "RemoveItem::RemovePenya PlayerName = %s, Item_Count = %d, State = %c, Qry1 = %s", pMover->m_szName, Item_Count, chState, lpDbOverlappedPlus->szQuery );
					return;
				}
				bIsPenya = TRUE;
			}
			else												// 아이템 삭제
			{
#ifdef __S0105_ACCOUNT_CACHE
				dwSerialNumber = RemoveItem( qry1, lpDbOverlappedPlus->szQuery, nNo, pMover, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, chState, nSlot, AccountCache );
#else // __S0105_ACCOUNT_CACHE
				dwSerialNumber = RemoveItem( qry1, lpDbOverlappedPlus->szQuery, nNo, pMover, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, chState, nSlot );
#endif // __S0105_ACCOUNT_CACHE
			}

			if( bIsPenya )				// 페냐인지 확인
			{
				sprintf( OneItem, "SEED" );
				dwSerialNumber = 0;
			}
			else
			{
				if( dwSerialNumber == 0 )
					return;
			}

			LogItemInfo aLogItem;

			if( chState == 'I' )
				aLogItem.Action = "I";
			else
				aLogItem.Action = "K";

			aLogItem.SendName = pMover->m_szName;
			aLogItem.RecvName = "DB";
			aLogItem.ItemName = OneItem;
//			aLogItem.Gold2 = pMover->m_dwGold;
			aLogItem.Gold2 = pMover->GetGold();
			aLogItem.itemNumber = Item_Count;
			aLogItem.nItemResist = nItemResist;
			aLogItem.nResistAbilityOption = nResistAbilityOption;
			
			if( bIsPenya )
			{
//				aLogItem.Gold = pMover->m_dwGold + Item_Count;
				aLogItem.Gold = pMover->GetGold() + Item_Count;
			}
			else
			{
//				aLogItem.Gold = pMover->m_dwGold;
				aLogItem.Gold = pMover->GetGold();
				aLogItem.ItemNo = dwSerialNumber;
				aLogItem.nAbilityOption = m_nAbilityOption;
			}
			if( ItemLogQuery( qrylog, "LD", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
				return;
		}
//		else
//		{
//			return;
//		}
//	}
}

BOOL CDbManager::RemoveItemDeleteQuery( CQuery *pQry, char* szSql, int nNo )
{
    char deleteQuery[256];
	DBQryCharacter( deleteQuery, sizeof(deleteQuery), "S7", 0, 0, "", "", nNo );

	if( FALSE == pQry->Exec( deleteQuery ) )
	{
		WriteLog( "RemoveItemDeleteQuery :: nNo = %d", nNo );
		return FALSE;
	}

	if( pQry->Fetch() )
	{
		int nError	= pQry->GetInt( "fError" );
		if( nError == 0 )
		{
			return FALSE;
		}
	}
	
	return TRUE;
}

BOOL CDbManager::CreateDbWorkers( void )
{
	DWORD dwThreadId;

	m_hIOCPGet	= CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// select
	ASSERT( m_hIOCPGet );
	int i = 0;
	for( i = 0; i < MAX_GETTHREAD_SIZE; i++ )
	{
		m_hThreadGet[i]		= chBEGINTHREADEX( NULL, 0, _GetThread, (LPVOID)this, 0, &dwThreadId ); 
		ASSERT( m_hThreadGet[i] );
		SetThreadPriority( m_hThreadGet[i], THREAD_PRIORITY_BELOW_NORMAL );
//		Sleep( 1000 );
	}
	m_hIOCPPut	= CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// insert log
	ASSERT( m_hIOCPPut );
	for( i = 0; i < MAX_PUTTHREAD_SIZE; i++ )
	{
		m_hThreadPut[i]		= chBEGINTHREADEX( NULL, 0, _PutThread, (LPVOID)this, 0, &dwThreadId ); 
		ASSERT( m_hThreadPut[i] );
		SetThreadPriority( m_hThreadPut[i], THREAD_PRIORITY_BELOW_NORMAL );
//		Sleep( 1000 );
	}

	m_hIOCPGuild = CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// 길드용
	m_hThreadGuild = chBEGINTHREADEX( NULL, 0, _GuildThread, (LPVOID)this, 0, &dwThreadId ); 

	m_hCloseSPThread	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hSPThread	= chBEGINTHREADEX( NULL, 0, _SPThread, (LPVOID)this, 0, &dwThreadId ); 
	ASSERT( m_hSPThread );
    if (!m_hSPThread) ExitProcess(ERROR_NOT_ENOUGH_MEMORY);
    // Network startup cannot serve stale characters while recovery is pending.
    WaitForSingleObject(m_hSaveReady, INFINITE);
	
#ifdef __S1108_BACK_END_SYSTEM
	m_hCloseWorker	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hWorker	= chBEGINTHREADEX( NULL, 0, _BackSystem, this, 0, &dwThreadId );
	ASSERT( m_hWorker );
#endif // __S1108_BACK_END_SYSTEM

	return TRUE;
}

void CDbManager::CloseDbWorkers( void )
{
	if( NULL != m_hIOCPGet )
	{
		int i = 0;
		for( i = 0; i < MAX_GETTHREAD_SIZE; i++ )
			PostQueuedCompletionStatus( m_hIOCPGet, 0, NULL, NULL );
		WaitForMultipleObjects( MAX_GETTHREAD_SIZE, m_hThreadGet, TRUE, INFINITE );
		CLOSE_HANDLE( m_hIOCPGet );
		for( i = 0; i < MAX_GETTHREAD_SIZE; i++ )
			CLOSE_HANDLE( m_hThreadGet[i] );
	}
	if( NULL != m_hIOCPPut )
	{
		int i = 0;
		for( i = 0; i < MAX_PUTTHREAD_SIZE; i++ )
			PostQueuedCompletionStatus( m_hIOCPPut, 0, NULL, NULL );
		WaitForMultipleObjects( MAX_PUTTHREAD_SIZE, m_hThreadPut, TRUE, INFINITE );
		CLOSE_HANDLE( m_hIOCPPut );
		for( i = 0; i < MAX_PUTTHREAD_SIZE; i++ )
			CLOSE_HANDLE( m_hThreadPut[i] );
	}

	if( m_hIOCPGuild )
	{
		PostQueuedCompletionStatus( m_hIOCPGuild, 0, NULL, NULL );
		WaitForSingleObject( m_hThreadGuild, INFINITE );
		CLOSE_HANDLE( m_hIOCPGuild );
		CLOSE_HANDLE( m_hThreadGuild );
	}


#ifdef __S1108_BACK_END_SYSTEM
	CLOSE_THREAD( m_hWorker, m_hCloseWorker );
#endif // __S1108_BACK_END_SYSTEM

	CLOSE_THREAD( m_hSPThread, m_hCloseSPThread );
}

UINT CDbManager::_GetThread( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->GetThread();
	return 0;
}

UINT CDbManager::_PutThread( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->PutThread();
	return 0;
}

UINT CDbManager::_SPThread( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->SPThread();
	return 0;
}

UINT CDbManager::_UpdateThread( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->UpdateThread();
	return 0;
}

UINT CDbManager::_GuildThread( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->GuildThread();
	return 0;
}

#ifdef __S1108_BACK_END_SYSTEM
UINT CDbManager::_BackSystem( LPVOID pParam )
{
	CDbManager* pDbManager	= (CDbManager*)pParam;
	pDbManager->BackSystem();
	return 0;
}
#endif // __S1108_BACK_END_SYSTEM

void CDbManager::GetThread( void )
{
	CQuery* pQuery	= new CQuery;
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		WriteLog( "%s, %d CharacterDB Connect", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		return;
	}
	
	CQuery* pQuery1	= new CQuery;
	if( FALSE == pQuery1->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		WriteLog( "%s, %d CharacterDB Connect", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		SAFE_DELETE( pQuery1 );
		return;
	}

#ifdef __NOLOG
	CQuery* pQueryLog	= NULL;
#else	// __NOLOG
	CQuery* pQueryLog = new CQuery;
	if( FALSE == pQueryLog->Connect( 3, DSN_NAME_LOG, DB_ADMIN_ID_LOG, DB_ADMIN_PASS_LOG ) )
	{
		WriteLog( "%s, %d LogDB Connect", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		SAFE_DELETE( pQuery1 );
		SAFE_DELETE( pQueryLog );
		return;
	}
#endif	// __NOLOG

	BOOL bReturnValue	= FALSE;
	DWORD dwBytesTransferred	= 0;
	LPDWORD lpCompletionKey		= NULL;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus	= NULL;
	
	while( true )
	{
		bReturnValue	= GetQueuedCompletionStatus( m_hIOCPGet, &dwBytesTransferred, (LPDWORD)&lpCompletionKey, (LPOVERLAPPED*)&lpDbOverlappedPlus, INFINITE );
		if( FALSE == bReturnValue )
		{
			ASSERT( 0 );
		}
		if( dwBytesTransferred == 0 )
		{
			SAFE_DELETE( pQuery );
			SAFE_DELETE( pQuery1 );
			SAFE_DELETE( pQueryLog );
			return;
		}

		switch( lpDbOverlappedPlus->nQueryMode )
		{
			case SENDPLAYERLIST:
				SendPlayerList( pQuery, lpDbOverlappedPlus );
				break;
			case JOIN:
				Join( pQuery, pQuery1, pQueryLog, lpDbOverlappedPlus );
				break;
			case CREATEPLAYER:
				CreatePlayer( pQuery, lpDbOverlappedPlus );
				break;
			case REMOVEPLAYER:
				RemovePlayer( pQuery, lpDbOverlappedPlus );
				break;
			default:
				{
					WriteLog( "%s, %d\t%d", __FILE__, __LINE__, lpDbOverlappedPlus->nQueryMode );
					return;			
				}
		}
	}
}

void CDbManager::PutThread( void )	// log
{
	CQuery* pQueryChar	= new CQuery;
#ifndef __NOLOG
	CQuery* pQueryLog	= new CQuery;
#else	// __NOLOG
	CQuery* pQueryLog	= NULL;
#endif	// __NOLOG
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		SAFE_DELETE( pQueryChar );
		return;
	}
#ifndef __NOLOG
	if( FALSE == pQueryLog->Connect( 3, DSN_NAME_LOG, DB_ADMIN_ID_LOG, DB_ADMIN_PASS_LOG ) )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQueryLog );
		return;
	}
#endif	// __NOLOG
	BOOL bReturnValue	= FALSE;
	DWORD dwBytesTransferred	= 0;
	LPDWORD lpCompletionKey		= NULL;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus	= NULL;
	
	while( true )
	{
		bReturnValue	= GetQueuedCompletionStatus( m_hIOCPPut, &dwBytesTransferred, (LPDWORD)&lpCompletionKey, (LPOVERLAPPED*)&lpDbOverlappedPlus, INFINITE );
		if( FALSE == bReturnValue )
		{
			ASSERT( 0 );
		}
		if( dwBytesTransferred == 0 )
		{
			SAFE_DELETE( pQueryChar );
#ifndef __NOLOG
			SAFE_DELETE( pQueryLog );
#endif	// __NOLOG
//#ifdef __SERVERBATTLE0828
//			SAFE_DELETE( pQueryEvent );
//#endif	// __SERVERBATTLE0828
			return;
		}

		switch( lpDbOverlappedPlus->nQueryMode )
		{
#ifndef __NOLOG
			case SAVECONCURRENTUSERNUMBER:
				SaveConcurrentUserNumber( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_PLAY_CONNECT:
				LogPlayConnect( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_ITEM:
				LogItem( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_PLAY_DEATH:
				LogPlayDeath( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_LEVELUP:
				LogLevelUp( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_SERVER_DEATH:
				LogServerDeath( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_UNIQUEITEM:
				LogUniqueItem( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_QUEST:
				LogQuest( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case GAMEMA_CHAT:
				Gamema_Chat( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
			case LOG_PK_PVP:
				LogPkPvp( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
#ifdef __SCHOOL0701
			case LOG_SCHOOL:
				LogSchool( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
#endif // __SCHOOL0701

#endif	// __NOLOG

#ifdef __J0519
			case QM_SET_PLAYER_NAME:
				SetPlayerName( pQueryChar, lpDbOverlappedPlus );
				break;
#endif	// __J0519

#ifdef __J0601
			case QM_SNOOPGUILD:
				SnoopGuild( pQueryLog, lpDbOverlappedPlus );
				break;
#endif	// __J0601

			case SAVE_PLAY_TIME:
				SavePlayTime( pQueryChar, lpDbOverlappedPlus );
				break;
			case REMOVE_FRIEND:
				RemoveFriend( pQueryChar, lpDbOverlappedPlus );
				break;
			case ADD_PARTYNAME:
				AddPartyName( pQueryChar, lpDbOverlappedPlus );
				break;
			case CHANGE_BANKPASS:
				ChangeBankPass( pQueryChar, lpDbOverlappedPlus );
				break;

			case INSERT_TAG:
				InsertTag( pQueryChar, lpDbOverlappedPlus );
				break;

#ifndef __NOLOG
#ifdef __SCHOOL0701
			case SCHOOL_REPORT:
				SchoolReport( pQueryLog, lpDbOverlappedPlus );
#ifdef __TOOMANY_PENDINGLOG1115
				CDbManager::ReleasePending();
#endif	// __TOOMANY_PENDINGLOG1115
				break;
#endif	// __SCHOOL0701
#endif	// __NOLOG
/*
#ifdef __SERVERBATTLE0828
			case JOIN_BATTLESERVER:
//				JoinBattleServer( pQueryEvent, lpDbOverlappedPlus );
				break;
#endif	// __SERVERBATTLE0828
*/
			default:
				WriteLog( "%s, %d\t%d", __FILE__, __LINE__, lpDbOverlappedPlus->nQueryMode );
				m_pDbIOData->Free( lpDbOverlappedPlus );
				break;
		} // end of switch 
	} // end of while
}

CDbManager::SAVE_RESULT CDbManager::ExecutePlayerSave(CQuery& query, const PLAYER_SAVE_JOB& job)
{
    CQueryTransaction transaction(query);
    if(!transaction.IsActive() || !SocketPersistence129::AcquireLock(query,"Transaction"))return SAVE_RETRY;
    // SQL Server filtered-index DML requires these connection options.
    // The PK drop procedure also requires QUOTED_IDENTIFIER ON at creation;
    // repair its metadata separately before deploying this build.
    if(job.fvs2Kind==UnifiedJournal176::PK_DROP || job.fvs2Kind==UnifiedJournal176::PK_CLAIM)
    {
        if(!query.Exec("SET ANSI_NULLS ON;SET QUOTED_IDENTIFIER ON;SET ANSI_WARNINGS ON;"
                       "SET ANSI_PADDING ON;SET ARITHABORT ON;SET CONCAT_NULL_YIELDS_NULL ON;"
                       "SET NUMERIC_ROUNDABORT OFF;")||!query.DrainResults())return SAVE_RETRY;
    }
    const SAVE_RESULT outcome=ExecutePlayerSaveBody(query,job);
#ifdef __FV5_SAVE_PAIR179
    // A recovered offline journal may retire an exact historical receipt.
    // A live route must never acknowledge an old revision as current.
    if(outcome==SAVE_DUPLICATE && job.hasSaveFence && job.routeServer &&
       (job.fvs2Kind==UnifiedJournal176::EXP_ORDINARY ||
        job.fvs2Kind==UnifiedJournal176::EXP_DEATH ||
        job.fvs2Kind==UnifiedJournal176::EXP_CLAIM))
    {
        char inspection[2048];
        if(!SavePair179::InspectReceiptSql(job,inspection,sizeof(inspection)) ||
           !query.Exec(inspection) || !query.Fetch())return SAVE_RETRY;
        const int state=query.GetInt("ReceiptInspection");
        if(!query.DrainResults())return SAVE_RETRY;
        if(state==SavePair179::CommittedCurrent)return SAVE_DUPLICATE;
        if(state==SavePair179::CommittedHistorical || state==SavePair179::ReceiptConflict)
            return SAVE_STALE;
        return SAVE_RETRY;
    }
#endif
    if(outcome!=SAVE_APPLIED)return outcome;
    return transaction.Commit()?SAVE_APPLIED:SAVE_RETRY;
}

CDbManager::SAVE_RESULT CDbManager::ExecutePlayerSaveBody(CQuery& query,const PLAYER_SAVE_JOB& job)
{
    if(!query.TransactionUsable())return SAVE_RETRY;
    GuildRejoinSaveSqlV1::Reset rejoin={};
    const auto rejoinKind=GuildRejoinSaveSqlV1::Find(job.statements,job.playerId,job.serverId,job.expectedRevision,job.saveId,rejoin);
    GuildRenameSaveSqlV1::Rename rename={};
    const auto renameKind=GuildRenameSaveSqlV1::Find(job.statements,job.playerId,job.serverId,job.expectedRevision,job.saveId,rename);
    const bool rejoinOp=rejoinKind==GuildRejoinSaveSqlV1::Present;
    const bool renameOp=renameKind==GuildRejoinSaveSqlV1::Present;
    const bool guildOp=rejoinOp||renameOp;
    if(rejoinKind==GuildRejoinSaveSqlV1::Invalid||renameKind==GuildRejoinSaveSqlV1::Invalid||
       (rejoinOp&&renameOp)||(guildOp&&(!job.hasSaveFence||job.hasExpBoxTag||
         job.fvs2Kind!=UnifiedJournal176::EXP_ORDINARY)))return SAVE_STALE;
#ifdef __FV5_SAVE_PAIR179
    const bool exactIdentityRequired=job.hasSaveFence!=FALSE;
#else
    const bool exactIdentityRequired=false;
#endif
#if defined(__FV5_TEST_FVS2_236) || defined(__FV5_FINAL_FVS2)
    char activeSaveDatabase[256] = {0};
    if (!query.Exec("SELECT CAST(DB_NAME() AS varchar(128)) AS ActiveDatabase") ||
        !query.Fetch()) return SAVE_RETRY;
    query.GetStr("ActiveDatabase", activeSaveDatabase);
    if (!query.DrainResults() || strcmp(activeSaveDatabase, Fvs2TestProfile236::ExpectedDatabase()) != 0) {
        WriteLog("FVS2 profile refused: connected save database changed");
        return SAVE_RETRY;
    }
#endif
#ifdef __FV5_SAVE_PAIR179
    if(job.hasSaveFence) {
        if(job.hasExpBoxTag && job.fvs2Kind!=UnifiedJournal176::PK_DROP &&
           job.fvs2Kind!=UnifiedJournal176::EXP_DEATH &&
           job.fvs2Kind!=UnifiedJournal176::EXP_CLAIM) return SAVE_RETRY;
        char saveIdentitySql[256];
        if(!SavePair179::BeginSql(job,saveIdentitySql,sizeof(saveIdentitySql)) ||
           !query.Exec(saveIdentitySql) || !query.Fetch()) return SAVE_RETRY;
        const int identityOutcome=query.GetInt("SaveIdOutcome");
        if(!query.DrainResults()) return SAVE_RETRY;
        if(identityOutcome==SAVE_DUPLICATE) return SAVE_DUPLICATE;
        if(identityOutcome==SAVE_STALE) return SAVE_STALE;
        if(identityOutcome!=SAVE_APPLIED) return SAVE_RETRY;
    }
#endif
    if(job.fvs2Kind==UnifiedJournal176::PK_DROP || job.fvs2Kind==UnifiedJournal176::PK_CLAIM)
    {
        // One transaction: exact stage, absolute U1, native auxiliary saves, V2 socket rows, revision advance.
        const bool drop=job.fvs2Kind==UnifiedJournal176::PK_DROP;
        const char* stage=drop ? "EXEC dbo.PK_FVS2_DROP_STAGE_V1 " :
                                 "EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 ";
        const char* u1="CHARACTER_STR 'U1'";
        const char* advance=job.hasExpBoxTag ? "EXEC dbo.EXP_BOX_APPLY_V2 " : "EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 ";
        if(!job.hasSaveFence || (job.hasExpBoxTag && (!drop || !ExpBox125::Valid(job.expBoxTag) || job.expBoxTag.kind!=ExpBox125::DEATH_LOSS || job.expBoxTag.owner!=job.playerId || job.expBoxTag.revision!=job.expectedRevision || job.expBoxTag.expBefore!=job.expBefore || job.expBoxTag.expAfter!=job.expAfter)) || job.statements.size()<4 ||
           job.statements[0].compare(0,strlen(stage),stage)!=0 ||
           job.statements[1].compare(0,strlen(u1),u1)!=0 ||
           job.statements.back().compare(0,strlen(advance),advance)!=0 ||
           !PkAuxSaveSqlV1::Validate(job.statements,job.playerId,job.serverId))
            return SAVE_STALE;
        std::string timedStage;
        if(!PkJournalTimeV1::Stage(job.statements[0],job.journalPath,
                ExpBoxExpiryV1::UtcNowMs(),timedStage))return SAVE_STALE;
        if(!query.Exec(timedStage.c_str()) || !query.Fetch())return SAVE_RETRY;
        const int stageOutcome=query.GetInt("PkOutcome");
        if(!query.DrainResults())return SAVE_RETRY;
        if(stageOutcome!=SAVE_APPLIED)
            return (SAVE_RESULT)SavePair179::DownstreamOutcome(stageOutcome,exactIdentityRequired);
        for(size_t i=1;i<job.statements.size();++i)
        {
            const bool last=i+1==job.statements.size();
            if(!query.Exec(job.statements[i].c_str()))return SAVE_RETRY;
            if(i==1 && (!query.Fetch() || query.GetInt("fError")!=1))return SAVE_RETRY;
            if(last)
            {
                if(!query.Fetch())return SAVE_RETRY;
                const int finalOutcome=query.GetInt(job.hasExpBoxTag ? "ExpBoxOutcome" : "SaveFenceOutcome");
                if(!query.DrainResults())return SAVE_RETRY;
                if(finalOutcome!=SAVE_APPLIED)
                    return exactIdentityRequired ? (SAVE_RESULT)SavePair179::DownstreamOutcome(finalOutcome,true) : SAVE_RETRY;
                continue;
            }
            if(!query.DrainResults())return SAVE_RETRY;
        }
        return SAVE_APPLIED;
    }
    if (job.hasExpBoxTag && (job.expBoxTag.owner != job.playerId ||
        (job.expBoxTag.kind != ExpBox125::DEATH_LOSS && job.expBoxTag.kind != ExpBox125::CLAIM))) return SAVE_RETRY;
    if (job.hasSaveFence && (job.statements.size() < 3 ||
        (job.hasExpBoxTag && (job.expBoxTag.revision != job.expectedRevision ||
         job.expBoxTag.expBefore != job.expBefore || job.expBoxTag.expAfter != job.expAfter)))) return SAVE_RETRY;
    int guildDecision=0;
    for (size_t i = 0; i < job.statements.size(); ++i)
    {
        if(guildOp&&(i==2||i==3)){
            if(guildDecision!=1&&guildDecision!=3)return SAVE_RETRY;
            if((i==2&&guildDecision==1)||(i==3&&guildDecision==3))continue;
        }
        const char* statement=job.statements[i].c_str();
        std::string timedClaim;
        if(job.hasExpBoxTag && job.expBoxTag.kind==ExpBox125::CLAIM &&
            i+1==job.statements.size())
        {
            uint64_t admission=0;
            const char* prefix="EXEC dbo.EXP_BOX_APPLY_V2 ";
            if(job.fvs2Kind!=UnifiedJournal176::EXP_CLAIM ||
                job.statements[i].compare(0,strlen(prefix),prefix)!=0 ||
                !ExpBoxExpiryV1::AdmissionMs(job.journalPath,admission))
                return SAVE_STALE;
            char parameter[80];
            sprintf_s(parameter,sizeof(parameter),",@admitted_filetime_ms=%I64u",(ULONGLONG)admission);
            timedClaim=job.statements[i]+parameter;
            statement=timedClaim.c_str();
        }
        if (!query.Exec(statement)) return SAVE_RETRY;
        if (job.hasSaveFence && i == 0)
        {
            if (!query.Fetch()) return SAVE_RETRY;
            const int guard = query.GetInt("SaveFenceOutcome");
            if (guard != SAVE_APPLIED && guard != SAVE_DUPLICATE && guard != SAVE_STALE) return SAVE_RETRY;
            if (!query.DrainResults()) return SAVE_RETRY;
            if(exactIdentityRequired && guard==SAVE_DUPLICATE)return SAVE_STALE;
            if (guard == SAVE_DUPLICATE && job.hasExpBoxTag)
            {
                // Matching EXP/revision alone does not prove this event was
                // claimed. Require the exact journaled event before ack.
                char exactSql[320];
                sprintf_s(exactSql,sizeof(exactSql),
                    "SELECT COUNT(*) AS ExactEvent FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=%u AND event_id=%I64u AND operation=%u AND revision_after=%I64u",
                    job.playerId,job.expBoxTag.event,job.expBoxTag.kind,job.expectedRevision+1);
                if(!query.Exec(exactSql) || !query.Fetch())return SAVE_RETRY;
                const int exact=query.GetInt("ExactEvent");
                if(!query.DrainResults())return SAVE_RETRY;
                return exact==1 ? SAVE_DUPLICATE : SAVE_STALE;
            }
            if (guard != SAVE_APPLIED) return (SAVE_RESULT)guard; // Roll back before U1.
            continue;
        }
        if(guildOp&&i==1)
        {
            if(!query.Fetch())return SAVE_RETRY;
            guildDecision=query.GetInt(renameOp?"GuildRenameOutcome":"GuildRejoinOutcome");
            if(!query.DrainResults()||(guildDecision!=1&&guildDecision!=3))return SAVE_RETRY;
            continue;
        }
        const char* collectionPrefix="EXEC dbo.MONSTER_COLLECTION_SAVE_V1 ";
        if(job.statements[i].compare(0,strlen(collectionPrefix),collectionPrefix)==0)
        {
            if(!job.hasSaveFence || i+2!=job.statements.size() || !query.Fetch())return SAVE_RETRY;
            const int collectionOutcome=query.GetInt("CollectionOutcome");
            if(!query.DrainResults())return SAVE_RETRY;
            if(collectionOutcome!=SAVE_APPLIED)
                return collectionOutcome==SAVE_STALE?SAVE_STALE:SAVE_RETRY;
            continue;
        }
        const size_t u1Index = guildOp?(guildDecision==1?3:2):(job.hasSaveFence ? 1 : 0);
        if (i == u1Index && (!job.hasExpBoxTag || job.expBoxTag.kind == ExpBox125::DEATH_LOSS) &&
            (!query.Fetch() || query.GetInt("fError") != 1)) return SAVE_RETRY;
        if (i + 1 == job.statements.size() && (job.hasExpBoxTag || job.hasSaveFence))
        {
            if (!query.Fetch()) return SAVE_RETRY;
            const int outcome = query.GetInt(job.hasExpBoxTag ? "ExpBoxOutcome" : "SaveFenceOutcome");
            if (outcome < SAVE_APPLIED || outcome > SAVE_STALE || !query.DrainResults()) return SAVE_RETRY;
            if (outcome != SAVE_APPLIED)
                return (SAVE_RESULT)SavePair179::DownstreamOutcome(outcome,exactIdentityRequired); // Rollback U1.
        }
        if (!query.DrainResults()) return SAVE_RETRY;
    }
    return SAVE_APPLIED;
}

// Candidate database primitive. No independent owner save may be admitted for
// this pair. World/DB admission and durable pair-file replay must use this
// entry point before exposing the result to either player.
CDbManager::SAVE_RESULT CDbManager::ExecuteTradeSavePair(CQuery& query,const BYTE tradeId[16],
    const PLAYER_SAVE_JOB& first,const PLAYER_SAVE_JOB& second)
{
#ifdef __FV5_SAVE_PAIR179
    const PLAYER_SAVE_JOB* low=NULL; const PLAYER_SAVE_JOB* high=NULL;
    char sql[512];
    if(!SavePair179::TradePairSql(tradeId,first,second,low,high,sql,sizeof(sql)))return SAVE_STALE;
    CQueryTransaction transaction(query);
    if(!transaction.IsActive() || !SocketPersistence129::AcquireLock(query,"Transaction"))return SAVE_RETRY;
#if defined(__FV5_TEST_FVS2_236) || defined(__FV5_FINAL_FVS2)
    char active[256]={0};
    if(!query.Exec("SELECT CAST(DB_NAME() AS varchar(128)) AS ActiveDatabase") || !query.Fetch())return SAVE_RETRY;
    query.GetStr("ActiveDatabase",active);
    if(!query.DrainResults() || strcmp(active,Fvs2TestProfile236::ExpectedDatabase())!=0)return SAVE_RETRY;
#endif
    if(!query.Exec(sql)||!query.Fetch())return SAVE_RETRY;
    const int paired=query.GetInt("TradePairOutcome");
    if(!query.DrainResults())return SAVE_RETRY;
    if(paired==SAVE_STALE)return SAVE_STALE;
    if(paired!=SAVE_APPLIED && paired!=SAVE_DUPLICATE)return SAVE_RETRY;
    const SAVE_RESULT a=ExecutePlayerSaveBody(query,*low);
    if(a==SAVE_RETRY || a==SAVE_STALE)return a;
    // A fresh pair cannot absorb an independently committed participant.
    if((int)a!=paired)return SAVE_STALE;
    const SAVE_RESULT b=ExecutePlayerSaveBody(query,*high);
    if(b==SAVE_RETRY || b==SAVE_STALE)return b;
    if((int)b!=paired)return SAVE_STALE;
    if(paired==SAVE_DUPLICATE)return SAVE_DUPLICATE; // exact pair AND both exact owner receipts
    return transaction.Commit()?SAVE_APPLIED:SAVE_RETRY;
#else
    return SAVE_RETRY;
#endif
}

BOOL CDbManager::PublishSaveWithReservedSlot(PLAYER_SAVE_JOB*& job,BOOL sendReceipt)
{
    if(!job || !m_hIOCPUpdate || (sendReceipt && !job->hasSaveFence))return FALSE;
    CMclAutoLock publicationLock(m_csJournalPublish);
    SaveRetry187::Publication publication=SaveRetry187::QUEUE_NEW;
#ifdef __FV5_SAVE_PAIR179
    if(job->hasSaveFence) {
        if(!SavePair179File::ACTIVATION_READY || !SavePair179File::Persist(*job))return FALSE;
        publication=SaveRetry187::Classify(*job,m_hSaveSlots);
        if(publication==SaveRetry187::SLOT_ERROR)ExitProcess(ERROR_INVALID_HANDLE);
    } else
#endif
    if(!SaveJournal::Persist(*job))return FALSE;
    // The journal is durable. Emit the existing acceptance before enqueue.
    // The worker cannot free this job or send its commit ahead of acceptance.
    return SaveRetry187::FinishPublication(job,publication,
        [&](const PLAYER_SAVE_JOB& accepted) {
            if(sendReceipt)
                g_DPDBSrvr.SendSaveReceiptV3(accepted.routeServer,accepted.routeCache,
                    accepted.routeUser,accepted.playerId,accepted.expectedRevision,
                    accepted.expAfter,accepted.sessionId,TRUE,accepted.saveId);
        },
        [&](PLAYER_SAVE_JOB* queued) -> BOOL {
            if(!PostQueuedCompletionStatus(m_hIOCPUpdate,1,
                reinterpret_cast<ULONG_PTR>(queued),NULL))
            {
                WriteLog("Durable save could not enter FIFO; recovery will replay %s",
                    queued->journalPath.c_str());
                ExitProcess(ERROR_INVALID_HANDLE);
            }
            return TRUE;
        });
}

BOOL CDbManager::TryPublishImmutableSave(PLAYER_SAVE_JOB*& job,BOOL sendReceipt)
{
    if(!job || !m_hSaveReady || WaitForSingleObject(m_hSaveReady,0)!=WAIT_OBJECT_0 ||
       !m_hSaveSlots || WaitForSingleObject(m_hSaveSlots,0)!=WAIT_OBJECT_0)return FALSE;
    if(PublishSaveWithReservedSlot(job,sendReceipt))return TRUE;
    ReleaseSemaphore(m_hSaveSlots,1,NULL);
    return FALSE;
}

// The pair schema remains a deliberate activation prerequisite. Never
// enqueue a paired operation into an installation without its receipt table.
BOOL CDbManager::PairSchemaReady(CQuery& query)
{
    if(!query.Exec("SELECT CASE WHEN OBJECT_ID('dbo.TRADE_SAVE_PAIR_V1','U') IS NOT NULL "
                   "AND OBJECT_ID('dbo.TRADE_SAVE_PAIR_BEGIN_V1','P') IS NOT NULL THEN 1 ELSE 0 END AS PairReady")
       || !query.Fetch())return FALSE;
    const bool ready=query.GetInt("PairReady")==1;
    return query.DrainResults()&&ready;
}

BOOL CDbManager::TryPublishTradePair(TradeSavePairJournalV1::Pair*& pair)
{
#if defined(__FV5_SAVE_PAIR179) && defined(__FV5_TRADE_PAIR_LIVE_READY)
    if(!pair || !pair->live || !m_hSaveReady || WaitForSingleObject(m_hSaveReady,0)!=WAIT_OBJECT_0 ||
       !m_hIOCPUpdate || !SavePair179File::ACTIVATION_READY)return FALSE;
    CMclAutoLock deliveryLock(m_csSaveDelivery);
    if(m_saveDelivery.Outstanding()!=0 ||
       !TradeSavePairJournalV1::Matches(pair->low,pair->lowRequest,pair->id) ||
       !TradeSavePairJournalV1::Matches(pair->high,pair->highRequest,pair->id))return FALSE;
    SaveDeliveryV1::Entry<PLAYER_SAVE_JOB>* first=NULL;SaveDeliveryV1::Entry<PLAYER_SAVE_JOB>* second=NULL;
    if(!m_saveDelivery.PairEntries(pair->lowRequest,pair->highRequest,first,second))return FALSE;
    SaveQueueIdleReservation idle(m_hSaveSlots);
    if(!idle.IsIdle())return FALSE;
    {
        CMclAutoLock cacheLock(m_AddRemoveLock);
        CMclAutoLock dirtyLock(m_csSavePlayerset);
        if(!m_savePlayerset.empty())return FALSE;
    }
    CQuery query;
    if(!query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,DB_ADMIN_PASS_CHARACTER01) ||
       !PairSchemaReady(query))return FALSE;
    CMclAutoLock publicationLock(m_csJournalPublish);
    if(!TradeSavePairJournalV1::Persist(*pair))return FALSE;
    if(!m_saveDelivery.AdmitPair(pair->lowRequest,pair->highRequest) || !idle.TransferOne() ||
       !PostQueuedCompletionStatus(m_hIOCPUpdate,3,reinterpret_cast<ULONG_PTR>(pair),NULL))
    {
        WriteError("TRADE_PAIR_DURABLE_ADMISSION_INVARIANT: recover the retained pair on restart");
        ExitProcess(ERROR_INVALID_DATA);
    }
    pair=NULL;return TRUE;
#else
    return FALSE;
#endif
}

// The same FIFO owns both participants. The recovered case has no live route
// and must finish before the readiness barrier; conflicts retain exact bytes.
void CDbManager::ProcessTradePair(CQuery& query,TradeSavePairJournalV1::Pair* raw,bool startupReplay)
{
    std::unique_ptr<TradeSavePairJournalV1::Pair> pair(raw);
    if(!pair)ExitProcess(ERROR_INVALID_DATA);
    SAVE_RESULT outcome=SAVE_RETRY;
    unsigned failures=0;
    while((outcome=ExecuteTradeSavePair(query,pair->id,pair->low,pair->high))==SAVE_RETRY)
    {
        if(!(failures++%30))WriteLog("Trade pair SQL retry; durable paired journal retained.");
        Sleep(1000);
    }
    if(startupReplay && outcome==SAVE_STALE)
    {
        WriteError("Trade pair startup conflict; original paired journal retained.");
        ExitProcess(ERROR_INVALID_DATA);
    }
    {
        CMclAutoLock deliveryLock(m_csSaveDelivery);
        // Finish registry state as one operation. No individual owner commit
        // is published by this worker. A matched World result consumer is
        // required before live trade admission may be connected.
        if(pair->live)
        {
            const bool ok=outcome==SAVE_APPLIED||outcome==SAVE_DUPLICATE;
            const SaveDeliveryV1::Result lo={(DWORD)outcome,
                ok?(int64_t)(pair->low.expectedRevision+1):-1,ok?(int64_t)pair->low.expAfter:-1,0,0};
            const SaveDeliveryV1::Result hi={(DWORD)outcome,
                ok?(int64_t)(pair->high.expectedRevision+1):-1,ok?(int64_t)pair->high.expAfter:-1,0,0};
            bool notify=false;
            if(!m_saveDelivery.CompletePair(pair->lowRequest,pair->highRequest,lo,hi,&notify))
            {WriteError("TRADE_PAIR_TERMINAL_INVARIANT");ExitProcess(ERROR_INVALID_DATA);}
            // A caller is not enabled until paired projection/terminal
            // publication is wired. Stop rather than acknowledge half a pair.
            WriteError("TRADE_PAIR_LIVE_PUBLICATION_NOT_ACTIVATED");
            ExitProcess(ERROR_INVALID_DATA);
        }
    }
    for(;;)
    {
        bool retired=false;
        {
            CMclAutoLock publicationLock(m_csJournalPublish);
            retired=TradeSavePairJournalV1::Retire(*pair,outcome!=SAVE_STALE);
        }
        if(retired)break;
        WriteLog("Trade pair journal retirement retry");Sleep(1000);
    }
    ReleaseSemaphore(m_hSaveSlots,1,NULL);
}

void CDbManager::UpdateThread(void)
{
    CQuery query;
    // Cache connection information even when SQL is initially unavailable.
    query.Connect(3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01);
#ifdef __PERIODIC_0513
    CQuery log;
    log.Connect(3, DSN_NAME_LOG, DB_ADMIN_ID_LOG, DB_ADMIN_PASS_LOG);
#endif
    bool startupReplay=true;
    for (;;)
    {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        LPOVERLAPPED overlapped = NULL;
        if (!GetQueuedCompletionStatus(m_hIOCPUpdate, &bytes, &key, &overlapped, INFINITE))
        {
            WriteLog("Save worker: completion queue failed; pending journal records retained");
            Sleep(1000);
            continue;
        }
        if (!bytes) return;
        if (bytes == 2 && !key) { startupReplay=false; SetEvent(m_hSaveReady); continue; }
        if(bytes==3)
        {
            ProcessTradePair(query,reinterpret_cast<TradeSavePairJournalV1::Pair*>(key),startupReplay);
            continue;
        }
        PLAYER_SAVE_JOB* job = reinterpret_cast<PLAYER_SAVE_JOB*>(key);
        if (!job) continue;
        DWORD failures = 0;
        // These batches contain absolute character/bank snapshots and idempotent
        // messenger upserts. One FIFO worker prevents stale retry overtaking.
        SAVE_RESULT saveResult;
        while ((saveResult = ExecutePlayerSave(query, *job)) == SAVE_RETRY)
        {
            if (!(failures++ % 30))
            {
                SaveAudit069::Record(job->serverId, job->playerId, failures, "sql_retrying", job->journalPath.c_str());
                WriteLog("Save pending for player %u; journal retained at %s. Restore SQL connectivity; graceful shutdown waits for commit.",
                    job->playerId, job->journalPath.c_str());
            }
            Sleep(1000);
        }
        SaveAudit069::Record(job->serverId, job->playerId, failures + 1,
            saveResult == SAVE_APPLIED ? "sql_committed" : saveResult == SAVE_DUPLICATE ? "sql_duplicate" : "sql_stale",
            job->journalPath.c_str());
        // A cold recovered conflict has no live owner to reconcile it.
        // Preserve its original pending bytes and stop initialization before
        // later queued snapshots or the save-ready marker can run.
        if(SavePair179::HoldStartupReplay(startupReplay,job->hasSaveFence!=FALSE,(int)saveResult))
        {
            SaveAudit069::Record(job->serverId,job->playerId,failures+1,
                "startup_conflict_held",job->journalPath.c_str());
            WriteError("FVS2 startup conflict: owner=%u; pending journal retained at %s. Authoritative recovery review required.",
                job->playerId,job->journalPath.c_str());
            SaveAudit069::Flush(2000);
            ExitProcess(ERROR_INVALID_DATA); // existing fail-closed startup policy, before networking
        }
        ULONGLONG deathDeadline=0;
        if(job->hasSaveFence && job->routeServer && job->fvs2Kind==UnifiedJournal176::EXP_DEATH &&
           job->hasExpBoxTag && job->expBoxTag.amount && saveResult!=SAVE_STALE)
        {
            char deadlineSql[768];
            sprintf_s(deadlineSql,sizeof(deadlineSql),
                "SELECT ISNULL(MAX(DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'16010101',112),"
                "DATEADD(MINUTE,15,i.committed_utc))),0) AS deadline_ms "
                "FROM dbo.EXP_BOX_APPLIED_V1 a JOIN dbo.SAVE_IDEMPOTENCY_V2 i "
                "ON i.owner_player_id=a.owner_player_id AND i.revision=a.revision_after-1 "
                "WHERE a.owner_player_id=%u AND a.event_id=%I64u AND a.operation=1 AND a.outcome=1 "
                "AND a.revision_after=%I64u",job->playerId,job->expBoxTag.event,job->expectedRevision+1);
            unsigned retries=0;
            for(;;)
            {
                const BOOL fetched=query.Exec(deadlineSql) && query.Fetch();
                const LONGLONG value=fetched?query.GetInt64("deadline_ms"):0;
                if(fetched && query.DrainResults())
                {
                    if(value>0)deathDeadline=(ULONGLONG)value;
                    else WriteLog("EXP_BOX_EXPIRY_MISSING_TIMESTAMP owner=%u event=%I64u",job->playerId,job->expBoxTag.event);
                    break;
                }
                query.DrainResults();
                if(!(retries++%30))WriteLog("EXP_BOX_EXPIRY_TIMESTAMP_RETRY owner=%u event=%I64u",job->playerId,job->expBoxTag.event);
                Sleep(1000);
            }
        }
        GuildRejoinSaveSqlV1::Reset rejoinReset={};
        GuildRenameSaveSqlV1::Rename renameResult={};
        DWORD guildRejoinOutcome=0;
        ULONGLONG guildRenamePublication=0;
        const bool renameOp=GuildRenameSaveSqlV1::Find(job->statements,job->playerId,job->serverId,
            job->expectedRevision,job->saveId,renameResult)==GuildRejoinSaveSqlV1::Present;
        const bool rejoinOp=GuildRejoinSaveSqlV1::Find(job->statements,job->playerId,job->serverId,
            job->expectedRevision,job->saveId,rejoinReset)==GuildRejoinSaveSqlV1::Present;
        if((saveResult==SAVE_APPLIED||saveResult==SAVE_DUPLICATE)&&(renameOp||rejoinOp))
        {
            char receiptSql[768]={};
            if(!(renameOp?GuildRenameSaveSqlV1::ReceiptSql(renameResult,receiptSql,sizeof(receiptSql)):
                 GuildRejoinSaveSqlV1::ReceiptSql(rejoinReset,receiptSql,sizeof(receiptSql))))
                ExitProcess(ERROR_INVALID_DATA);
            for(;;){
                const bool found=query.Exec(receiptSql)&&query.Fetch();
                const int decision=found?query.GetInt(renameOp?"GuildRenameOutcome":"GuildRejoinOutcome"):0;
                const LONGLONG publication=found&&renameOp?query.GetInt64("publication_id"):0;
                if(found&&query.DrainResults()&&(decision==1||decision==3)&&(!renameOp||publication>0)){
                    guildRejoinOutcome=(DWORD)decision;
                    if(renameOp&&decision==1)guildRenamePublication=(ULONGLONG)publication;
                    break;
                }
                query.DrainResults();
                WriteError("GUILD_SCROLL_DURABLE_RECEIPT_RETRY owner=%u",job->playerId);Sleep(1000);
            }
        }
        bool preservedRejection=false;
#ifdef __FV5_SAVE_PAIR179
        preservedRejection=job->hasSaveFence && saveResult==SAVE_STALE;
#endif
        for(;;)
        {
            BOOL retired=FALSE;
            {
                // Serialize enumeration/persistence against terminal rename.
                // Never hold this lock across the retry sleep or delivery lock.
                CMclAutoLock publicationLock(m_csJournalPublish);
#ifdef __FV5_SAVE_PAIR179
                if(job->hasSaveFence)
                    retired=preservedRejection ? SavePair179File::PreserveRejected(*job) : SavePair179File::Acknowledge(*job);
                else
#endif
                    retired=SaveJournal::Acknowledge(*job);
            }
            if(retired)break;
            WriteLog("Player %u terminal journal retirement failed. Newer writes paused to preserve replay order.",job->playerId);
            Sleep(1000);
        }
        if(guildRejoinOutcome==1&&job->routeServer){
            if(renameOp)g_dpCoreSrvr.SendGuildRenameCommittedV1(renameResult.guild,guildRenamePublication,renameResult.previous,renameResult.desired);
            else if(rejoinOp)g_dpCoreSrvr.SendGuildRejoinResetV1(job->playerId,rejoinReset.expiry);
        }
        const std::string terminalPath=preservedRejection?job->journalPath+".rejected":job->journalPath;
        SaveAudit069::Record(job->serverId,job->playerId,failures+1,
            preservedRejection?"journal_rejected_preserved":"journal_retired",terminalPath.c_str());
        if(job->hasSaveFence && job->routeServer &&
           (job->fvs2Kind==UnifiedJournal176::EXP_ORDINARY ||
            job->fvs2Kind==UnifiedJournal176::EXP_DEATH ||
            job->fvs2Kind==UnifiedJournal176::EXP_CLAIM))
        {
            LONGLONG currentRevision=-1,currentExp=-1;
            if(saveResult==SAVE_STALE)
            {
                char stateSql[256];
                sprintf_s(stateSql,sizeof(stateSql),
                    "SELECT revision,exp_value FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=%u",job->playerId);
                if(query.Exec(stateSql) && query.Fetch())
                { currentRevision=query.GetInt64("revision"); currentExp=query.GetInt64("exp_value"); }
                query.DrainResults();
            }
            else if(saveResult==SAVE_APPLIED || saveResult==SAVE_DUPLICATE)
            { currentRevision=(LONGLONG)(job->expectedRevision+1); currentExp=(LONGLONG)job->expAfter; }
            {
                CMclAutoLock deliveryLock(m_csSaveDelivery);
                SaveDeliveryV1::Identity id={{job->playerId,job->sessionId,
                    {job->routeServer,job->routeCache,job->routeUser}},job->expectedRevision,job->expAfter,{}};
                memcpy(id.id.data(),job->saveId,16);
                const ULONGLONG claimEvent=(saveResult!=SAVE_STALE && job->hasExpBoxTag &&
                    job->expBoxTag.kind==ExpBox125::CLAIM)?job->expBoxTag.event:0;
                if(guildRejoinOutcome==1){
                    if(renameOp)g_DPDBSrvr.ApplyGuildRejoinCacheV1(job->playerId,renameResult.slot,renameResult.serial,renameResult.count,GuildRenameTransactionV1::ScrollItem);
                    else g_DPDBSrvr.ApplyGuildRejoinCacheV1(job->playerId,rejoinReset.slot,rejoinReset.serial,rejoinReset.count);
                }
                const SaveDeliveryV1::Result result={(DWORD)saveResult,currentRevision,currentExp,deathDeadline,claimEvent,guildRejoinOutcome,guildRenamePublication};
                bool notify=false;
                if(!m_saveDelivery.Complete(id,result,&notify))
                    WriteError("SAVE_DELIVERY_TERMINAL_NOT_REGISTERED owner=%u",job->playerId);
                if(notify)
                {
                    g_DPDBSrvr.SendSaveCommitV3(job->routeServer,job->routeCache,job->routeUser,
                job->playerId,job->expectedRevision,job->expAfter,job->sessionId,(DWORD)saveResult,currentRevision,currentExp,job->saveId,deathDeadline,(BYTE)guildRejoinOutcome);
            // Claim result is sent only after SQL completion and journal retirement.
            if(job->hasExpBoxTag && job->expBoxTag.kind==ExpBox125::CLAIM &&
               (saveResult==SAVE_APPLIED || saveResult==SAVE_DUPLICATE))
            {
                ExpBoxClaim174::Result claim={ExpBoxClaim174::MAGIC,1,(uint16_t)sizeof(ExpBoxClaim174::Result),
                    job->playerId,job->expBoxTag.event,job->expectedRevision,job->sessionId,
                    (DWORD)saveResult,job->expectedRevision+1};
                g_DPDBSrvr.SendExpBoxClaimResultV1(job->routeServer,job->routeCache,job->routeUser,claim);
                    }
                }
            }
        }
        if(job->routeServer && (job->fvs2Kind==UnifiedJournal176::PK_DROP ||
           job->fvs2Kind==UnifiedJournal176::PK_CLAIM))
            g_DPDBSrvr.SendPkGroundResultV1(job->routeServer,job->routeCache,job->routeUser,
                job->pkEventId,job->pkClaimId,job->fvs2Kind,(DWORD)saveResult,
                job->expectedRevision+1,saveResult!=SAVE_STALE,TRUE);
#ifdef __PERIODIC_0513
        // Telemetry is deliberately outside state retries and not replayed twice.
        if (saveResult!=SAVE_STALE && !job->expLog.empty() && !log.Exec(job->expLog.c_str()))
            WriteLog("Player %u saved; optional experience log could not be written", job->playerId);
#endif
        delete job;
        ReleaseSemaphore(m_hSaveSlots, 1, NULL);
    }
}

void CDbManager::SPThread(void)
{
#if defined(__FV5_TEST_FVS2_236) || defined(__FV5_FINAL_FVS2)
    if (strcmp(DSN_NAME_CHARACTER01, Fvs2TestProfile236::ExpectedDsn()) != 0 ||
        !Fvs2TestProfile236::CharacterDsnMatchesProfile()) {
        WriteLog("FVS2 profile refused: configured character DSN mapping changed");
        ExitProcess(ERROR_ACCESS_DENIED);
    }
    CQuery copiedProfileQuery;
    char activeStartupDatabase[256] = {0};
    if (!copiedProfileQuery.Connect(3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01) ||
        !copiedProfileQuery.Exec("SELECT CAST(DB_NAME() AS varchar(128)) AS ActiveDatabase") ||
        !copiedProfileQuery.Fetch()) {
        WriteLog("FVS2 profile refused: configured SQL connection unavailable");
        ExitProcess(ERROR_ACCESS_DENIED);
    }
    copiedProfileQuery.GetStr("ActiveDatabase", activeStartupDatabase);
    if (!copiedProfileQuery.DrainResults() || strcmp(activeStartupDatabase, Fvs2TestProfile236::ExpectedDatabase()) != 0) {
        WriteLog("FVS2 profile refused: connected character database changed");
        ExitProcess(ERROR_ACCESS_DENIED);
    }
#ifdef __FV5_FINAL_FVS2
    // Refuse to open the FIFO against the old wall-clock-only PK procedures.
    // Never let a missing migration become an endless recovery retry.
    if(!copiedProfileQuery.Exec(
        "SELECT CASE WHEN (SELECT COUNT(*) FROM sys.sql_modules m "
        "WHERE m.object_id IN(OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'),"
        "OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1')) AND m.uses_quoted_identifier=1 AND m.uses_ansi_nulls=1)=2 "
        "AND (SELECT COUNT(*) FROM sys.parameters p WHERE p.object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'))=26 "
        "AND (SELECT COUNT(*) FROM sys.parameters p WHERE p.object_id=OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1'))=7 "
        "AND (SELECT COUNT(*) FROM sys.parameters p WHERE p.object_id IN("
        "OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'),OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1')) "
        "AND p.name='@admitted_filetime_ms' AND TYPE_NAME(p.user_type_id)='bigint')=2 "
        "THEN 1 ELSE 0 END AS PkAdmissionReady") || !copiedProfileQuery.Fetch())
    {WriteError("PK admission-time schema check unavailable; pending journals retained");ExitProcess(ERROR_INVALID_DATA);}
    const BOOL pkReady=copiedProfileQuery.GetInt("PkAdmissionReady")==1;
    if(!copiedProfileQuery.DrainResults()||!pkReady)
    {WriteError("PK admission-time migration required before FVS2 recovery; pending journals retained");ExitProcess(ERROR_INVALID_DATA);}
#endif
#endif
    m_hIOCPUpdate = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    m_hWait = CreateEvent(NULL, FALSE, FALSE, NULL);
    m_hSaveSlots = CreateSemaphore(NULL, SAVE_QUEUE_CAPACITY, SAVE_QUEUE_CAPACITY, NULL);
    if (!m_hIOCPUpdate || !m_hWait || !m_hSaveSlots)
    {
        WriteLog("Cannot create durable save queue");
        ExitProcess(ERROR_NOT_ENOUGH_MEMORY);
    }
    std::vector<PLAYER_SAVE_JOB*> recovered;
    if (!SaveJournal::Recover(recovered, g_appInfo.dwSys))
    {
        for (size_t i = 0; i < recovered.size(); ++i) delete recovered[i];
        WriteLog("PendingSaves recovery failed: corrupt, unreadable, or wrong-server record. DatabaseServer stopped without discarding journals.");
        ExitProcess(ERROR_INVALID_DATA);
    }
#ifdef __FV5_SAVE_PAIR179
    std::vector<PLAYER_SAVE_JOB*> fvs2Pending;
    std::vector<TradeSavePairJournalV1::Pair> pairPending;
    bool pairPresent=false;
    if(!TradeSavePairJournalV1::Pending(pairPresent))
        ExitProcess(ERROR_INVALID_DATA);
    BOOL fvs2ScanOk=FALSE;
    if(pairPresent)
    {
        CQuery pairProfile;
        if(!SavePair179File::ACTIVATION_READY || !recovered.empty() ||
           !pairProfile.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,DB_ADMIN_PASS_CHARACTER01) ||
           !PairSchemaReady(pairProfile) ||
           !TradeSavePairJournalV1::Recover(g_appInfo.dwSys,pairPending) || pairPending.size()!=1)
        {WriteError("Trade pair startup admission refused; durable files retained");ExitProcess(ERROR_INVALID_DATA);}
        fvs2ScanOk=TRUE;
    }
    else fvs2ScanOk=SavePair179File::Recover(fvs2Pending,g_appInfo.dwSys);
    const BOOL mixedQueue=SavePair179File::ACTIVATION_READY && !recovered.empty();
    if(!fvs2ScanOk || mixedQueue || (!SavePair179File::ACTIVATION_READY && !fvs2Pending.empty())) {
        for(size_t i=0;i<fvs2Pending.size();++i) delete fvs2Pending[i];
        WriteLog("FVS2 pending or mixed FVS1/FVS2 queue requires paired activation; startup halted");
        ExitProcess(ERROR_INVALID_DATA);
    }
    if(SavePair179File::ACTIVATION_READY)
        recovered.insert(recovered.end(),fvs2Pending.begin(),fvs2Pending.end());
#endif
    DWORD threadId;
    m_hThreadUpdate[0] = chBEGINTHREADEX(NULL, 0, _UpdateThread, this, 0, &threadId);
    if (!m_hThreadUpdate[0]) ExitProcess(ERROR_NOT_ENOUGH_MEMORY);
    for (size_t i = 0; i < recovered.size(); ++i)
    {
        WaitForSingleObject(m_hSaveSlots, INFINITE);
        if (!PostQueuedCompletionStatus(m_hIOCPUpdate, 1, reinterpret_cast<ULONG_PTR>(recovered[i]), NULL))
            ExitProcess(ERROR_INVALID_HANDLE); // Durable records are kept for the next start.
    }
#ifdef __FV5_SAVE_PAIR179
    for(auto& pair:pairPending)
    {
        auto* pending=new TradeSavePairJournalV1::Pair(std::move(pair));
        WaitForSingleObject(m_hSaveSlots,INFINITE);
        if(!PostQueuedCompletionStatus(m_hIOCPUpdate,3,reinterpret_cast<ULONG_PTR>(pending),NULL))
            ExitProcess(ERROR_INVALID_HANDLE);
    }
#endif
    if (!PostQueuedCompletionStatus(m_hIOCPUpdate, 2, 0, NULL)) ExitProcess(ERROR_INVALID_HANDLE);
    BOOL closing = FALSE;
    DWORD preparedWaits=0;
    for (;;)
    {
        if (!closing && WaitForSingleObject(m_hCloseSPThread, 0) == WAIT_OBJECT_0) closing = TRUE;
        // The original packet may no longer be retryable after a World link
        // disconnect. Retry the exact already-validated immutable job here.
        size_t prepared=0;
        {
            CMclAutoLock deliveryLock(m_csSaveDelivery);
            prepared=m_saveDelivery.RetryPreparedJobs([&](PLAYER_SAVE_JOB*& job,bool notify){
                return TryPublishImmutableSave(job,notify?TRUE:FALSE)!=FALSE;
            });
        }
        if(prepared)
        {
            if(!(preparedWaits++%30))
                WriteLog("Save delivery: %u prepared job(s) awaiting durable admission",(unsigned)prepared);
        }
        else preparedWaits=0;
        std::string name;
        BYTE slot = 0;
        ULONGLONG version = 0;
        {
            CMclAutoLock lock(m_csSavePlayerset);
            if (!m_savePlayerset.empty())
            {
#ifdef __S0105_ACCOUNT_CACHE
                name = m_savePlayerset.begin()->first;
                slot = static_cast<BYTE>(m_savePlayerset.begin()->second);
#else
                name = *m_savePlayerset.begin();
#endif
                version = m_saveVersions[name];
            }
        }
        if (name.empty())
        {
            if (closing)
            {
                if(!prepared)break;
                Sleep(1000); // drain prepared jobs rather than discard them
                continue;
            }
            HANDLE events[2] = {m_hCloseSPThread, m_hWait};
            if (WaitForMultipleObjects(2, events, FALSE, 1000) == WAIT_OBJECT_0) closing = TRUE;
            continue;
        }
        // Apply backpressure outside cache locks during SQL outages.
        WaitForSingleObject(m_hSaveSlots, INFINITE);
        PLAYER_SAVE_JOB* job = new PLAYER_SAVE_JOB;
        BOOL built = FALSE;
        char query[65536];
        {
            // Hold ownership only while constructing the immutable snapshot.
            // No network/database I/O happens while this cache-map lock is held.
            CMclAutoLock cacheLock(m_AddRemoveLock);
            CMover* mover = NULL;
#ifdef __S0105_ACCOUNT_CACHE
            map<string, ACCOUNT_CACHE*>::iterator found = m_2Account.find(name);
            if (found != m_2Account.end() && slot < 3) mover = found->second->pMover[slot];
#else
#ifdef __MEM_RELEASE1209
            map<string, CMover*>::iterator found = m_2Mover.find(name);
            if (found != m_2Mover.end()) mover = found->second;
#else
            m_2Mover.Lookup(name.c_str(), mover);
#endif
#endif
            if (mover) built = BuildPlayerSave(mover, *job, query, sizeof(query));
        }
        const BOOL hasTag=built && job->hasExpBoxTag;
        const DWORD owner=job->playerId;
        const ULONGLONG event=hasTag?job->expBoxTag.event:0;
        if (!built || !PublishSaveWithReservedSlot(job))
        {
            WriteLog("Cannot prepare/persist save for %s; dirty entry retained", name.c_str());
            delete job;
            ReleaseSemaphore(m_hSaveSlots, 1, NULL);
            Sleep(1000);
            continue;
        }
        if(hasTag)
        {
            CMclAutoLock cacheLock(m_AddRemoveLock);
            map<DWORD,ExpBox125::Tag>::iterator tagged=m_pendingExpBoxTags.find(owner);
            if(tagged!=m_pendingExpBoxTags.end() && tagged->second.event==event)
                m_pendingExpBoxTags.erase(tagged);
        }
        FinishSavePublication(name, version);
    }
    // FIFO sentinel is after all recovered/new jobs. Pending writes are never
    // discarded just because shutdown was requested; restore SQL if it waits.
    PostQueuedCompletionStatus(m_hIOCPUpdate, 0, 0, NULL);
    WaitForSingleObject(m_hThreadUpdate[0], INFINITE);
    if (!SaveAudit069::Flush(2000)) WriteLog("Save audit flush incomplete at shutdown");
    CLOSE_HANDLE(m_hThreadUpdate[0]);
    CLOSE_HANDLE(m_hIOCPUpdate);
    CLOSE_HANDLE(m_hWait);
    CLOSE_HANDLE(m_hSaveSlots);
}

#ifdef __NEWGUILD
void CDbManager::CreateGuild( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
//	u_long idPlayer, idGuild;
	int nSize;
	GUILD_MEMBER_INFO info[MAX_PTMEMBER_SIZE];
	u_long idGuild;
	char szGuild[MAX_G_NAME];
//	ar >> idPlayer >> idGuild;
    ar >> nSize;
    if (ar.IsOverrun() || nSize <= 0 || nSize > MAX_PTMEMBER_SIZE
        || static_cast<size_t>(nSize) > ar.GetRemaining() / sizeof(GUILD_MEMBER_INFO))
    {
        m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
	ar.Read( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar >> idGuild;
    if (!CharacterQueryText::ReadText(ar,szGuild) || ar.IsOverrun() || ar.GetRemaining()!=0 || !idGuild || szGuild[0])
    {
        m_pDbIOData->Free(lpDbOverlappedPlus);
        return;
    }
    for (int member = 0; member < nSize; ++member)
    {
        if (!info[member].idPlayer) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
        for (int prior = 0; prior < member; ++prior)
            if (info[prior].idPlayer == info[member].idPlayer) { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    }

	GUILD_QUERYINFO qi1( "A1" );
	qi1.idGuild	= idGuild;
	qi1.pszGuild	= szGuild;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi1 );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	if( pQuery->Fetch() )
	{
		int nError	= pQuery->GetInt( "nError" );
		if( nError != 1 )
		{
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
	}
	int i = 0;
	for( i = 0; i < nSize; i++ )
	{
		if( info[i].idPlayer != 0 )
		{
			GUILD_QUERYINFO qi2( "A2" );
//			qi2.idPlayer	= idPlayer;
			qi2.idPlayer	= info[i].idPlayer;
			qi2.idGuild	= idGuild;
			qi2.nLevel		= ( i == 0? GUD_MASTER: GUD_ROOKIE );
			DBQryGuild( lpDbOverlappedPlus->szQuery, qi2 );
			if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
			{
//				WriteLog( "CreateGuild(): A2" );
			}
		}
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO qi( "L3" );
	qi.idGuild = idGuild;
	qi.idPlayer = info[0].idPlayer;
	qi.pszState = "S";
	qi.pszGuildBank = szGuild;
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	GUILDLOG_QUERYINFO LogQi( "L1" );
	LogQi.idGuild = idGuild;
	LogQi.idDoPlayer = info[0].idPlayer;
	LogQi.pszState = "G";

	for( i = 0; i < nSize; i++ )
	{
		if( info[i].idPlayer != 0 )
		{
			LogQi.idPlayer = info[i].idPlayer;
			DBQryGuildLog( lpDbOverlappedPlus->szQuery, LogQi );
			if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
			{
				m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
			}
		}
	}
	
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::DestroyGuild( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild, idMaster;
	ar >> idGuild;
	ar >> idMaster;

	GUILD_QUERYINFO info( "D1" );
	info.idGuild	= idGuild;
	DBQryGuild( lpDbOverlappedPlus->szQuery, info );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO qi( "L3" );
	qi.idGuild = idGuild;
	qi.idPlayer = idMaster;
	qi.pszState = "E";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
	
void CDbManager::AddGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer, idGuild, DoidPlayer;
	ar >> idPlayer >> idGuild >> DoidPlayer;
	GUILD_QUERYINFO qi( "A2" );
	qi.idPlayer	= idPlayer;
	qi.idGuild	= idGuild;
	qi.nLevel		= GUD_ROOKIE;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO LogQi( "L1" );
	LogQi.idGuild = idGuild;
	LogQi.idPlayer = idPlayer;
	LogQi.idDoPlayer = DoidPlayer;
	LogQi.pszState = "J";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, LogQi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#endif // __NOLOG

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::RemoveGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer, idGuild, DoidPlayer;
	ar >> idPlayer >> idGuild >> DoidPlayer;

	GUILD_QUERYINFO qi( "D2" );
	qi.idPlayer	= idPlayer;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO LogQi( "L1" );
	LogQi.idGuild = idGuild;
	LogQi.idPlayer = idPlayer;
	LogQi.idDoPlayer = DoidPlayer;
	if( idPlayer == DoidPlayer )
		LogQi.pszState = "L";
	else
		LogQi.pszState = "R";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, LogQi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildMemberLv( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	int nMemberLv;
	ar >> idPlayer >> nMemberLv;

	GUILD_QUERYINFO qi( "U2" );
	qi.idPlayer	= idPlayer;
	qi.nLevel	= nMemberLv;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __ADDNEWGUILD
void CDbManager::UpdateGuildClass( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	int nClass;
	ar >> idPlayer >> nClass;
	
	GUILD_QUERYINFO qi( "U9" );
	qi.idPlayer	= idPlayer;
	qi.nClass	= nClass;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildNickName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	char strNickName[MAX_GM_ALIAS] = { 0, };
	ar >> idPlayer;
	ar.ReadString( strNickName );
	
	GUILD_QUERYINFO qi( "UA" );
	qi.idPlayer	= idPlayer;
	qi.pszGuild = strNickName;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif // __ADDNEWGUILD

void CDbManager::OpenGuild( void )
{
//	0
	g_GuildMng.Clear();
#ifdef __GUILDWAR
	g_GuildWarMng.Clear();
#endif	// __GUILDWAR
//	1
	CQuery* pQuery	= new CQuery;
	if( pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		char s[128];
		sprintf( s, "DB open failed: %s", DSN_NAME_CHARACTER01 );
		AfxMessageBox( s );
		SAFE_DELETE( pQuery );
		return;
	}

	char szSql[1024];
	//  길드 가져오기 모두 다~~~
	DBQryGuild( szSql, "S1" );	// ORDER BY
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[1024];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		SAFE_DELETE( pQuery );
		return;
	}

	while( pQuery->Fetch() )
	{
		CGuild* pGuild	= new CGuild;
		
		pGuild->m_idGuild						= (u_long)pQuery->GetInt( "m_idGuild" );
		pGuild->m_nLevel						= pQuery->GetInt( "m_nLevel" );
		pGuild->m_dwContributionPxp				= (DWORD)pQuery->GetInt( "m_nGuildPxp" );
		pGuild->m_dwLogo						= (DWORD)pQuery->GetInt( "m_dwLogo" );
		//  권한
		pGuild->m_adwPower[GUD_MASTER]			= 0x000000FF;
		pGuild->m_adwPower[GUD_KINGPIN]			= (DWORD)pQuery->GetInt( "Lv_1" );
		pGuild->m_adwPower[GUD_CAPTAIN]			= (DWORD)pQuery->GetInt( "Lv_2" );
		pGuild->m_adwPower[GUD_SUPPORTER]		= (DWORD)pQuery->GetInt( "Lv_3" );
		pGuild->m_adwPower[GUD_ROOKIE]			= (DWORD)pQuery->GetInt( "Lv_4" );
		
		//  월급량
		pGuild->m_adwPenya[GUD_MASTER]			= (DWORD)pQuery->GetInt( "Pay_0" );
		pGuild->m_adwPenya[GUD_KINGPIN]			= (DWORD)pQuery->GetInt( "Pay_1" );
		pGuild->m_adwPenya[GUD_CAPTAIN]			= (DWORD)pQuery->GetInt( "Pay_2" );
		pGuild->m_adwPenya[GUD_SUPPORTER]		= (DWORD)pQuery->GetInt( "Pay_3" );
		pGuild->m_adwPenya[GUD_ROOKIE]			= (DWORD)pQuery->GetInt( "Pay_4" );
				
		pGuild->m_bActive						= ( pQuery->GetChar( "isuse" ) == 'F' );

		pQuery->GetStr( "m_szNotice", pGuild->m_szNotice );
		pQuery->GetStr( "m_szGuild", pGuild->m_szGuild );
		StringTrimRight( pGuild->m_szGuild );
		
		pGuild->m_nGoldGuild					= (DWORD)pQuery->GetInt( "m_nGuildGold" );
#ifdef __GUILDWAR
		pGuild->m_nWin	= pQuery->GetInt( "m_nWin" );
		pGuild->m_nSurrender	= pQuery->GetInt( "m_nSurrender" );
		pGuild->m_nLose	= pQuery->GetInt( "m_nLose" );
#endif	// __GUILDWAR
		g_GuildMng.AddGuild( pGuild );
	}
	// 길드 멤버 가지고 오기 ~~ 길드에 따른 멤버들의 정보
	DBQryGuild( szSql, "S2" );
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[128];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		SAFE_DELETE( pQuery );
		return;
	}

	u_long idGuild;
	while( pQuery->Fetch() )
	{
		CGuildMember* pMember	= new CGuildMember;
		pMember->m_idPlayer			= (u_long)pQuery->GetInt( "m_idPlayer" );
		pMember->m_nMemberLv		= pQuery->GetInt( "m_nMemberLv" );
		pMember->m_nGiveGold		= pQuery->GetInt( "m_nGiveGold" );
		pMember->m_dwGivePxpCount	= (DWORD)pQuery->GetInt( "m_nGivePxp" );
		pMember->m_nPay				= pQuery->GetInt( "m_nPay" );
		pMember->m_nWin				= pQuery->GetInt( "m_nWin" );
		pMember->m_nLose			= pQuery->GetInt( "m_nLose" );
		pMember->m_nJob				= pQuery->GetInt( "m_nJob" );
		pMember->m_dwSex			= (DWORD)pQuery->GetInt( "m_dwSex" );
		pMember->m_nLevel			= pQuery->GetInt( "m_nLevel" );
#ifdef __GUILDVOTE
		pMember->m_idSelectedVote	= pQuery->GetInt( "m_idVote" );
#endif
#ifdef __ADDNEWGUILD
		pMember->m_nClass			= pQuery->GetInt( "m_nClass" );
#endif // __ADDNEWGUILD
		
		pQuery->GetStr( "m_szAlias", pMember->m_szAlias );		
		idGuild						= (u_long)pQuery->GetInt( "m_idGuild" );
		CGuild* pGuild	= g_GuildMng.GetGuild( idGuild );
		if( pGuild )
		{
			pGuild->AddMember( pMember );
			if( pMember->m_nMemberLv == GUD_MASTER )
				pGuild->m_idMaster	= pMember->m_idPlayer;
		}
		else
		{
			WriteLog( "OpenGuild(): Player's guild not found - %d, %d", pMember->m_idPlayer, idGuild );
			SAFE_DELETE( pMember );
		}
	}
#ifdef __GUILDVOTE
	//	 GUILD 투표 전부 가져오기  GUILD_VOTE_STR 'S1',	@iserverindex
	VOTE_QUERYINFO info("S1");
	DBQryVote( szSql, info );	
	if( pQuery->Exec( szSql ) )
	{
		VOTE_INSERTED_INFO info;

		BYTE cbStatus;
		BYTE cbCounts[4];

		while( pQuery->Fetch() )
		{
			info.idGuild	= (u_long)pQuery->GetInt( "m_idGuild" );			
			info.idVote		= (u_long)pQuery->GetInt( "m_idVote" );			

			CGuild* pGuild	= g_GuildMng.GetGuild( info.idGuild );
			if( pGuild == NULL )
			{
				WriteLog( "OpenGuild(): vote[%d] guild[%d] not found", info.idVote, info.idGuild );
				continue;
			}

			cbStatus =  pQuery->GetInt( "m_cbStatus" ); // cbStatus - 투표중:1, 투표완료:2  
			pQuery->GetStr( "m_szTitle", info.szTitle );	
			pQuery->GetStr( "m_szQuestion", info.szQuestion );	
			pQuery->GetStr( "m_szString1", info.szSelections[0] );	
			pQuery->GetStr( "m_szString2", info.szSelections[1] );	
			pQuery->GetStr( "m_szString3", info.szSelections[2] );	
			pQuery->GetStr( "m_szString4", info.szSelections[3] );	

			cbCounts[0]	= (BYTE)pQuery->GetInt( "m_cbCount1" );			
			cbCounts[1]	= (BYTE)pQuery->GetInt( "m_cbCount2" );			
			cbCounts[2]	= (BYTE)pQuery->GetInt( "m_cbCount3" );			
			cbCounts[3]	= (BYTE)pQuery->GetInt( "m_cbCount4" );			
			
			pGuild->AddVote( info, cbStatus == 2, cbCounts );
		}
	} 
	else
	{
		WriteLog( "OpenGuild(): VOTE QUERY ERROR");
		TRACE("ERROR: OpenGuild(): VOTE QUERY Exec()\n");
	}
#endif // __GUILDVOTE

#ifdef __H0621_GUILDRANK__
	// 길드 랭킹정보 받아오기
	CGuildRank* pGuildRank = CGuildRank::Instance();
	pGuildRank->GetRanking( pQuery, szSql );
#endif

#ifdef __GUILDWAR
	WAR_QUERYINFO wqi( "S1" );
	DBQryWar( szSql, wqi );
	
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[128];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		SAFE_DELETE( pQuery );
		return;
	}

	char sTime[13]	= { 0, };
	while( pQuery->Fetch() )
	{
		CGuildWar* pWar	= new CGuildWar;
		pWar->m_idWar	= (u_long)pQuery->GetInt( "m_idWar" );
		pWar->m_Decl.idGuild	= (u_long)pQuery->GetInt( "m_idGuild" );
		pWar->m_Decl.nSize	= (u_long)pQuery->GetInt( "m_nCount" );
		pWar->m_Decl.nSurrender	= (u_long)pQuery->GetInt( "m_nSurrender" );
		pWar->m_Decl.nDead	= (u_long)pQuery->GetInt( "m_nDeath" );
		pWar->m_Decl.nAbsent	= (u_long)pQuery->GetInt( "m_nAbsent" );
		pWar->m_Acpt.idGuild	= (u_long)pQuery->GetInt( "f_idGuild" );
		pWar->m_Acpt.nSize	= (u_long)pQuery->GetInt( "f_nCount" );
		pWar->m_Acpt.nSurrender	= (u_long)pQuery->GetInt( "f_nSurrender" );
		pWar->m_Acpt.nDead	= (u_long)pQuery->GetInt( "f_nDeath" );
		pWar->m_Acpt.nAbsent	= (u_long)pQuery->GetInt( "f_nAbsent" );
		pWar->m_nFlag	= pQuery->GetChar( "State" );
		pQuery->GetStr( "StartTime", sTime );
		GetStrTime( &pWar->m_time, sTime );
		g_GuildWarMng.AddWar( pWar );
#ifdef __GUILD0712
		CGuild* pDecl	= g_GuildMng.GetGuild( pWar->m_Decl.idGuild );
		if( pDecl )
			pDecl->m_idEnemyGuild	= pWar->m_Acpt.idGuild;
		CGuild* pAcpt	= g_GuildMng.GetGuild( pWar->m_Acpt.idGuild );
		if( pAcpt )
			pAcpt->m_idEnemyGuild	= pWar->m_Decl.idGuild;
#endif	// __GUILD0712
	}

#ifdef __GUILD0712
	WAR_QUERYINFO wqi2( "S2" );
	DBQryWar( szSql, wqi2 );
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[128];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		return;
	}
	if( pQuery->Fetch() )
		g_GuildWarMng.m_id	= pQuery->GetInt( "Max_m_idWar" );
#endif	// __GUILD0712
#endif	// __GUILDWAR
	SAFE_DELETE( pQuery );
}


void CDbManager::UpdateGuildLogo( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	DWORD dwLogo;
	ar >> idGuild >> dwLogo;

	GUILD_QUERYINFO info("U3");
	info.idGuild = idGuild;
	info.dwLogo = dwLogo;

	DBQryGuild( lpDbOverlappedPlus->szQuery, info);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildContribution( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	BYTE nLevelUp;  // 레벨업 1 : 0( 했으면 1 )
	LONG nMemberLv;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	CONTRIBUTION_CHANGED_INFO cci;
	ar >> cci;
	ar >> nLevelUp;
	ar >> nMemberLv;

	GUILD_QUERYINFO info("U4");
	info.idGuild	= cci.idGuild;          // 길드 업뎃 
	info.nGuildPxp	= cci.dwGuildPxpCount;	// 길드 Pxp
	info.nGuildGold = cci.dwGuildPenya;		// 길드 Penya
	info.nLevel		= cci.nGuildLevel;		// 길드 레벨
	info.idPlayer	= cci.idPlayer;			// 길드멤버 업뎃 
	info.dwLv1		= cci.dwPenya;			// 공헌 Penya
	info.dwLv2		= cci.dwPxpCount;		// 공헌 Pxp

	DBQryGuild( lpDbOverlappedPlus->szQuery, info);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#ifndef __NOLOG
	if( info.dwLv1 != 0 )	
	{
		// 돈을 넣었을경우
		GUILDLOG_QUERYINFO qi( "L2" );	// 길드 창고 로그
		qi.idGuild = info.idGuild;
		qi.idPlayer = info.idPlayer;
		qi.nGuildGold = info.nGuildGold;
		qi.nItem	= info.dwLv1;
		if( nLevelUp )
		{
			qi.pszState = "L";
		}
		else
		{
			qi.pszState = "I";
		}
		DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
		if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
		GUILDLOG_QUERYINFO qi1( "L4" );	// 길드 공헌 로그
		qi1.idGuild = info.idGuild;
		qi1.idPlayer = info.idPlayer;
		qi1.nGuildGold = info.nGuildGold;
		qi1.nLevel = nMemberLv;
		qi1.nGuildLv = info.nLevel;
		qi1.nGuildPxp = info.nGuildPxp;
		if( nLevelUp )
		{
			qi1.pszState = "L";
		}
		else
		{
			qi1.pszState = "G";
		}
		DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi1 );
		if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
	}
	else
	{
		// Pxp를 넣었을 경우
		GUILDLOG_QUERYINFO qi2( "L4" );
		qi2.idGuild = info.idGuild;
		qi2.idPlayer = info.idPlayer;
		qi2.nGuildGold = info.nGuildGold;
		qi2.nLevel = nMemberLv;
		qi2.nGuildLv = info.nLevel;
		qi2.nGuildPxp = info.nGuildPxp;
		if( nLevelUp )
		{
			qi2.pszState = "L";
		}
		else
		{
			qi2.pszState = "P";
		}
		DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi2 );
		if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
	}
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildNotice( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
    CAr ar(lpDbOverlappedPlus->lpBuf,lpDbOverlappedPlus->uBufSize);
    u_long idGuild=0;
    char szNotice[MAX_BYTE_NOTICE]={0};
    ar>>idGuild;
    if(!idGuild || !CharacterQueryText::ReadText(ar,szNotice) || ar.GetRemaining()!=0)
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    GUILD_QUERYINFO info("U5");
    info.idGuild=idGuild;
    info.pszNotice=szNotice;
    DBQryGuild(lpDbOverlappedPlus->szQuery,info);
    const QUERY_TEXT_PARAM params[]={{szNotice,sizeof(szNotice),127}};
    if(!pQuery->ExecTextParams(lpDbOverlappedPlus->szQuery,1,params))
        WriteLog("UpdateGuildNotice: database operation failed");
    m_pDbIOData->Free(lpDbOverlappedPlus);
}

void CDbManager::UpdateGuildAuthority( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	DWORD adwAuthority[MAX_GM_LEVEL];

	ar >> idGuild;
	ar.Read( adwAuthority, sizeof(DWORD) * MAX_GM_LEVEL );
	
	GUILD_QUERYINFO info("U1");
	info.idGuild = idGuild;
	info.dwLv1 = adwAuthority[GUD_KINGPIN];
	info.dwLv2 = adwAuthority[GUD_CAPTAIN];
	info.dwLv3 = adwAuthority[GUD_SUPPORTER];
	info.dwLv4 = adwAuthority[GUD_ROOKIE];
	
	DBQryGuild( lpDbOverlappedPlus->szQuery, info);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildPenya( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	DWORD adwPenya[MAX_GM_LEVEL];
	ar >> idGuild;
	ar.Read( adwPenya, sizeof(DWORD) * MAX_GM_LEVEL );
	
	GUILD_QUERYINFO info("U6");
	info.idGuild = idGuild;
	info.dwLogo = adwPenya[GUD_MASTER];
	info.dwLv1 = adwPenya[GUD_KINGPIN];
	info.dwLv2 = adwPenya[GUD_CAPTAIN];
	info.dwLv3 = adwPenya[GUD_SUPPORTER];
	info.dwLv4 = adwPenya[GUD_ROOKIE];
	
	DBQryGuild( lpDbOverlappedPlus->szQuery, info);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildRealPay( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	DWORD dwGold;
	DWORD dwPay;
	ar >> idGuild >> dwGold >> dwPay;
		
	GUILD_QUERYINFO info("U7");
	info.idGuild = idGuild;
	info.dwLv1 = dwGold;

	DBQryGuild( lpDbOverlappedPlus->szQuery, info );
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO qi( "L2" );
	qi.idGuild = idGuild;
	qi.nGuildGold = dwGold;
	qi.nItem	= dwPay;
	qi.pszState = "P";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildSetName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	char szName[ MAX_G_NAME ];
	ar >> idGuild;
    u_long owner=0;ar>>owner;
    if(!CharacterQueryText::ReadText(ar,szName)||ar.GetRemaining()!=0||
       !idGuild||!owner||!GameNamePolicyV1::Valid(szName)){
        m_pDbIOData->Free(lpDbOverlappedPlus);return;
    }

    DWORD outcome=3;
    char sql[256]={};
    if(CharacterQueryText::Format(sql,sizeof(sql),"EXEC dbo.GUILD_INITIAL_NAME_V1 %u,%u,%u,'%s'",
        (DWORD)owner,g_appInfo.dwSys,(DWORD)idGuild,szName)&&pQuery->Exec(sql)&&pQuery->Fetch()){
        const int decision=pQuery->GetInt("GuildInitialNameOutcome");
        if(pQuery->DrainResults()&&decision==1)outcome=1;
    }
    m_pDbIOData->Free(lpDbOverlappedPlus);
    g_dpCoreSrvr.SendGuildInitialNameResultV1(idGuild,owner,outcome,szName);
}

void CDbManager::OpenQueryGuildBank( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr	ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	// 2. 쿼리문을 생성후 실행한다.
	char szSql[128];
	sprintf(szSql, "GUILD_BANK_STR 'S1','0','%02d'", g_appInfo.dwSys);
	if( FALSE == pQuery->Exec( szSql ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	// 3. 월드 서버에 전송할 패킷을 생성한다.
	BEFORESENDDUAL( ar2, PACKETTYPE_GUILD_BANK, DPID_UNKNOWN, DPID_UNKNOWN );

	// 4. 로딩할 길드창고 데이터를 스택에 생성한다.
	CItemContainer<CItemElem>	GuildBank;	// 길드 창고
	int							nGoldGuild; // 길드 Credit
	int							nGuildId	= 0;
	int							nBufsize	= 0;
	int							nCount		= 0;
	u_long						ulOffSet	= ar2.GetOffset();

	GuildBank.SetItemContainer( ITYPE_ITEM, MAX_GUILDBANK );

	// 5. 쿼리한 결과를 저장한다.
	ar2 << static_cast<int>(0);
	for ( ; pQuery->Fetch() == TRUE ; ++nCount )
	{
		GuildBank.Clear();
		
		nGuildId		= pQuery->GetInt( "m_idGuild" );
		nGoldGuild		= pQuery->GetInt( "m_nGuildGold" );
		
		int		CountStr		= 0;
		int		IndexItem		= 0;
		int		itemCount		= 0;
		
		char m_apIndex[512]		= { 0, };
		pQuery->GetStr( "m_apIndex", m_apIndex );
		VERIFY_GUILD_STRING( m_apIndex, g_GuildMng.GetGuild(nGuildId)->m_szGuild );
		while( '$' != m_apIndex[CountStr] )
		{
			GuildBank.m_apIndex[itemCount]	= (DWORD)GetIntFromStr( m_apIndex, &CountStr );
			itemCount++;
		}
		
		CountStr	= 0;
		int IndexObjIndex	= 0;
		char ObjIndex[512]	= {0,};
		pQuery->GetStr( "m_dwObjIndex", ObjIndex );
		VERIFY_GUILD_STRING( ObjIndex, g_GuildMng.GetGuild(nGuildId)->m_szGuild );
		while( '$' != ObjIndex[CountStr] )
		{
			GuildBank.m_apItem[IndexObjIndex].m_dwObjIndex	= (DWORD)GetIntFromStr( ObjIndex, &CountStr );
			IndexObjIndex++;
		}
		
		
		CountStr		= 0;
		IndexItem		= 0;
		char	Bank[7500]		= { 0, };
		pQuery->GetStr( "m_GuildBank", Bank );
		VERIFY_GUILD_STRING( Bank, g_GuildMng.GetGuild(nGuildId)->m_szGuild );
		while( '$' != Bank[CountStr] )
		{
#ifdef __S0709
			CItemElem BufItemElem;
			IndexItem = GetOneItem( &BufItemElem, Bank, &CountStr );
			if( IndexItem == -1 )
			{
				Error( "OpenQuery::GuildBank : << 프로퍼티 없음. %d, %d", nGuildId, BufItemElem.m_dwItemId );
			}
			else
			{
				if( IndexItem >= MAX_GUILDBANK )
				{
					Error( "OpenQueryGuildBank::GuildBank : << IndexItem %d, %d", nGuildId, IndexItem );
					Error( "GuildBank = %s", Bank );
					return;
				}
				GuildBank.m_apItem[IndexItem] = BufItemElem;
			}
#else // __S0709
			IndexItem	= (DWORD)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_dwItemType		= 0;
			GuildBank.m_apItem[IndexItem].m_dwObjId			= IndexItem;
			GuildBank.m_apItem[IndexItem].m_dwItemId		= (DWORD)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_bEquip			= GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nTrade			= GetIntFromStr( Bank, &CountStr );
			GetStrFromStr( Bank, GuildBank.m_apItem[IndexItem].m_szItemText, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nItemNum		= GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nRepairNumber	= (BYTE)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nHitPoint		= GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nMaxHitPoint	= GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nMaterial		= GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_bStolenGoods	= (BYTE)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_dwSerialNumber	= (DWORD)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].SetOption( GetIntFromStr( Bank, &CountStr ) );

#ifdef __UPGRADEBASE
			GuildBank.m_apItem[IndexItem].m_bItemResist	= (BYTE)GetIntFromStr( Bank, &CountStr );
			GuildBank.m_apItem[IndexItem].m_nResistAbilityOption	= GetIntFromStr( Bank, &CountStr );
#endif // __UPGRADEBASE
			
#ifdef __XCLOAK614
			ItemProp *pProp = prj.GetItemProp( GuildBank.m_apItem[IndexItem].m_dwItemId );
			if( pProp )
			{
				if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
				{
					GuildBank.m_apItem[IndexItem].m_idGuild = (u_long)GetIntFromStr( Bank, &CountStr );
				} 
			}
			else
				Error( "Join::Bank : << 프로퍼티 없음. %s -> %d", g_GuildMng.GetGuild(nGuildId)->m_szGuild, GuildBank.m_apItem[IndexItem].m_dwItemId );
#endif // __XCLOAK614
#endif // __S0709
		}
		ar2 << nGuildId;
		ar2 << nGoldGuild;
		GuildBank.Serialize(ar2);
	}
	// 패킷 헤더를 설정한다.
	BYTE* pBuf = ar2.GetBuffer( &nBufsize );
	*(UNALIGNED int*)( pBuf + ulOffSet )	= nCount;
	// 패킷을 월드서버에 전송한다.
	SEND( ar2, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildBankUpdate( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr							ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	CItemContainer<CItemElem>	GuildBank;	// 길드 창고
	int							nGoldGuild; // 길드 Credit
	int							nGuildId	= 0;
	BYTE						cbUpdateContribution;
	u_long						idPlayer, idLogPlayer;
	int							nMode;		// GUILD_PUT_ITEM, GUILD_GET_ITEM, GUILD_PUT_PENYA, GUILD_GET_PENYA, GUILD_CLOAK
	DWORD						dwItemId;	// 아이템 아이디
#ifdef __SL0722
#ifdef __ITEMNUM1025
	short						nItemCount; // 아이템 갯수
#else // __ITEMNUM1025
	int							nItemCount; // 아이템 갯수
#endif // __ITEMNUM1025
	int							nAbilityOption;	// 옵션
	DWORD						dwSerialNumber;	// 유니크 넘버
#endif // __SL0722
	DWORD						dwPenya;	// 거래 페냐량
	GuildBank.SetItemContainer( ITYPE_ITEM, MAX_GUILDBANK );

	ar >> nGuildId;
	ar >> nGoldGuild;
	GuildBank.Serialize(ar);
	ar >> cbUpdateContribution;	// 길드멤버 공헌페냐를 변경해야 하는가?
	ar >> idPlayer;				// 뱅크를 업뎃한 플레이어
	ar >> nMode;
	ar >> dwItemId;
#ifdef __SL0722
	ar >> nAbilityOption;
	ar >> dwSerialNumber;
	ar >> nItemCount;
#endif // __SL0722
	ar >> dwPenya;

	idLogPlayer = idPlayer;		// 로그에 남길 주체자
	if( cbUpdateContribution != 1 )	// 망토를 산경우에는 공헌도를 감소하지 않는다.
		idPlayer = 0;

	char NullStr[2]				= "$";
	char Bank[7500]				= {0,};
	char m_apIndex_Bank[512]	= {0,};
	char sadwObjIndex_Bank[512]	= { 0, };
	for( int ch = 0; ch < GuildBank.m_dwItemMax; ch++ )	// 0-504
	{	
		char OneItem[512]	= { 0, };
		if( GuildBank.m_apItem[ch].IsEmpty() == FALSE )
		{
#ifdef __XCLOAK614
			ItemProp *pProp = prj.GetItemProp( GuildBank.m_apItem[ch].m_dwItemId );
			if( pProp )
			{
				if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
				{
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
						GuildBank.m_apItem[ch].m_dwObjId, GuildBank.m_apItem[ch].m_dwItemId,
						GuildBank.m_apItem[ch].m_bEquip, 0, GuildBank.m_apItem[ch].m_szItemText,
						GuildBank.m_apItem[ch].m_nItemNum, GuildBank.m_apItem[ch].m_nRepairNumber,
						GuildBank.m_apItem[ch].m_nHitPoint, GuildBank.m_apItem[ch].m_nMaxHitPoint,
						GuildBank.m_apItem[ch].m_nMaterial, GuildBank.m_apItem[ch].m_bStolenGoods,
						GuildBank.m_apItem[ch].m_dwSerialNumber, GuildBank.m_apItem[ch].GetOption(),
#ifdef __UPGRADEBASE
						GuildBank.m_apItem[ch].m_bItemResist, GuildBank.m_apItem[ch].m_nResistAbilityOption,
#endif // __UPGRADEBASE
						GuildBank.m_apItem[ch].m_idGuild );
				}
				else
				{
#ifdef __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
#else // __UPGRADEBASE
					sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
#endif // __UPGRADEBASE
						GuildBank.m_apItem[ch].m_dwObjId, GuildBank.m_apItem[ch].m_dwItemId,
						GuildBank.m_apItem[ch].m_bEquip, 0, GuildBank.m_apItem[ch].m_szItemText,
						GuildBank.m_apItem[ch].m_nItemNum, GuildBank.m_apItem[ch].m_nRepairNumber,
						GuildBank.m_apItem[ch].m_nHitPoint, GuildBank.m_apItem[ch].m_nMaxHitPoint,
						GuildBank.m_apItem[ch].m_nMaterial, GuildBank.m_apItem[ch].m_bStolenGoods,
						GuildBank.m_apItem[ch].m_dwSerialNumber, GuildBank.m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
						,GuildBank.m_apItem[ch].m_bItemResist, GuildBank.m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE
						);
				}
				strncat(Bank, OneItem, sizeof(OneItem));
			}
			else
				Error( "Guild Bank: << 프로퍼티 없음. 길드 아이디 %d -> %d", nGuildId, GuildBank.m_apItem[ch].m_dwItemId );
			
#else // __XCLOAK614
			sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
				GuildBank.m_apItem[ch].m_dwObjId, GuildBank.m_apItem[ch].m_dwItemId,
				GuildBank.m_apItem[ch].m_bEquip, 0, GuildBank.m_apItem[ch].m_szItemText,
				GuildBank.m_apItem[ch].m_nItemNum, GuildBank.m_apItem[ch].m_nRepairNumber,
				GuildBank.m_apItem[ch].m_nHitPoint, GuildBank.m_apItem[ch].m_nMaxHitPoint,
				GuildBank.m_apItem[ch].m_nMaterial, GuildBank.m_apItem[ch].m_bStolenGoods,
				GuildBank.m_apItem[ch].m_dwSerialNumber, GuildBank.m_apItem[ch].GetOption() );
			strncat(Bank, OneItem, sizeof(OneItem));
#endif // __XCLOAK614
		}
		char Onem_apIndex[10] = {0,};
		sprintf(Onem_apIndex, "%d/", GuildBank.m_apIndex[ch]);
		strncat(m_apIndex_Bank, Onem_apIndex, sizeof(Onem_apIndex));
		
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", GuildBank.m_apItem[ch].m_dwObjIndex );
		strcat( sadwObjIndex_Bank, sPerObjIndex );
	}
	strncat(Bank, NullStr, sizeof(NullStr));
	strncat(m_apIndex_Bank, NullStr, sizeof(NullStr));
	strcat( sadwObjIndex_Bank, NullStr );

	sprintf(lpDbOverlappedPlus->szQuery, "GUILD_BANK_STR 'U1','%06d','%02d','%d','%s','%s','%s', '%06d'", nGuildId, g_appInfo.dwSys, nGoldGuild, m_apIndex_Bank, sadwObjIndex_Bank, Bank, idPlayer );
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		AfxMessageBox( lpDbOverlappedPlus->szQuery );
		return;
	}
#ifndef __NOLOG
	GUILDLOG_QUERYINFO qi( "L2" );
	qi.idGuild = nGuildId;
	qi.idPlayer = idLogPlayer;
	qi.nGuildGold = nGoldGuild;

	switch( nMode )
	{
#ifdef __SL0722
	case GUILD_PUT_ITEM:
		qi.pszState = "A";		// 아이템 넣기
		qi.nItem	= dwItemId;
		qi.nAbilityOption = nAbilityOption;
		qi.nUniqueNo = dwSerialNumber;
		qi.nItem_count = nItemCount;
		break;
	case GUILD_GET_ITEM:
		qi.pszState = "D";		// 아이템 빼기
		qi.nItem	= dwItemId;
		qi.nAbilityOption = nAbilityOption;
		qi.nUniqueNo = dwSerialNumber;
		qi.nItem_count = nItemCount;
		break;
	case GUILD_CLOAK:
		qi.pszState = "C";		// 망토 생성
		qi.nItem	= dwItemId;
		qi.nAbilityOption = nAbilityOption;
		qi.nUniqueNo = dwSerialNumber;
		qi.nItem_count = nItemCount;
		break;
#else // __SL0722
	case GUILD_PUT_ITEM:
		qi.pszState = "A";		// 아이템 넣기
		qi.nItem	= dwItemId;
		break;
	case GUILD_GET_ITEM:
		qi.pszState = "D";		// 아이템 빼기
		qi.nItem	= dwItemId;
		break;
	case GUILD_CLOAK:
		qi.pszState = "C";		// 망토 생성
		qi.nItem	= dwItemId;
		break;
#endif // __SL0722
	case GUILD_GET_PENYA:
		qi.pszState = "O";		// 돈 빼기
		qi.nItem	= dwPenya;
		break;
	}
	qi.pszGuildBank = Bank;
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

// TODO:try-catch
void CDbManager::AddGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int i;
    u_long idGuild=0;
    char szTitle[MAX_BYTE_VOTETITLE]={0};
    char szQuestion[MAX_BYTE_VOTEQUESTION]={0};
    char szSelections[4][MAX_BYTE_VOTESELECT]={0};
    ar>>idGuild;
    if(!idGuild || !CharacterQueryText::ReadText(ar,szTitle) || !CharacterQueryText::ReadText(ar,szQuestion))
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    for(i=0;i<4;++i)
        if(!CharacterQueryText::ReadText(ar,szSelections[i]))
        { m_pDbIOData->Free(lpDbOverlappedPlus); return; }
    if(ar.GetRemaining()!=0)
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }

    sprintf( lpDbOverlappedPlus->szQuery, 
		     "{call GUILD_VOTE_STR('A1', '%02d', '%06d', %d, ?, ?, ?, ?, ?, ?, %d)}",
			 g_appInfo.dwSys, idGuild, 0, 0);

	const QUERY_TEXT_PARAM params[]={
        {szTitle,sizeof(szTitle),MAX_BYTE_VOTETITLE},
        {szQuestion,sizeof(szQuestion),MAX_BYTE_VOTEQUESTION},
        {szSelections[0],sizeof(szSelections[0]),MAX_BYTE_VOTESELECT},
        {szSelections[1],sizeof(szSelections[1]),MAX_BYTE_VOTESELECT},
        {szSelections[2],sizeof(szSelections[2]),MAX_BYTE_VOTESELECT},
        {szSelections[3],sizeof(szSelections[3]),MAX_BYTE_VOTESELECT}
    };
    u_long idVote=0;
    if(pQuery->ExecTextParams(lpDbOverlappedPlus->szQuery,6,params) && pQuery->Fetch())
    {
        const int value=pQuery->GetInt("m_idVote");
        if(value>0)idVote=(u_long)value;
    }
    // 성공이던지, 실패이던지 패킷을 보낸다.
	VOTE_INSERTED_INFO	info;
	info.idGuild = idGuild;
	info.idVote = idVote;
	memcpy(info.szTitle, szTitle, MAX_BYTE_VOTETITLE);
	memcpy(info.szQuestion, szQuestion, MAX_BYTE_VOTEQUESTION);
	for( i=0; i<4; ++i )
		memcpy( info.szSelections[i], szSelections[i], MAX_BYTE_VOTESELECT );
	g_dpCoreSrvr.SendAddVoteResult( info );

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

// 투표제거 
void CDbManager::RemoveGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idVote;
	ar >> idVote;

	VOTE_QUERYINFO info("D1");
	info.idVote = idVote;

	DBQryVote( lpDbOverlappedPlus->szQuery, info );  
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

// 투표 종료 
void CDbManager::CloseGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idVote;
	ar >> idVote;

	VOTE_QUERYINFO info("U2");
	info.idVote = idVote;

	DBQryVote( lpDbOverlappedPlus->szQuery, info );  
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

//투표하기 
void CDbManager::CastGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idVote;
	BYTE cbSelection;
	ar >> idVote;
	ar >> cbSelection;	
	
	VOTE_QUERYINFO info("U1");
	info.idVote = idVote;
	info.cbSelection = cbSelection;

	DBQryVote( lpDbOverlappedPlus->szQuery, info );  
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}



#ifdef __GUILDWAR
void CDbManager::AcptWar( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "ACPT_GUILD_WAR\n" );
	u_long idWar, idDecl, idAcpt;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idDecl >> idAcpt;
	
//	GUILD_WAR_STR 'A1',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild
	WAR_QUERYINFO wqi( "A1" );
	wqi.idGuild	= idDecl;
	wqi.idWar	= idWar;
	wqi.iState	= WF_WARTIME;
	wqi.f_idGuild	= idAcpt;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __SL0722
void CDbManager::WarEnd( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "WAR_END\n" );
	u_long idWar, idDecl, idAcpt;
	int nWptDecl, nWptAcpt, nType;
	char GuildWarStartTime[15] = {0,};
	int nWinPointDecl, nWinPointAcpt, nGetPointDecl, nGetPointAcpt;
	
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idDecl >> idAcpt >> nWptDecl >> nWptAcpt >> nType;
	ar.ReadString( GuildWarStartTime );
	ar >> nWinPointDecl >> nWinPointAcpt >> nGetPointDecl >> nGetPointAcpt;
	
	//	GUILD_WAR_STR 'U3',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild 
	WAR_QUERYINFO wqi( "U3" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idDecl;
	wqi.nWinPoint	= nWptDecl;
	wqi.f_idGuild	= idAcpt;
	wqi.f_nWinPoint	= nWptAcpt;
	switch( nType )
	{
	case WR_DECL_GN:
		wqi.iState	= '1';
		break;
	case WR_DECL_SR:
		wqi.iState	= '2';
		break;
	case WR_ACPT_GN:
		wqi.iState	= '3';
		break;
	case WR_ACPT_SR:
		wqi.iState	= '4';
		break;
	default:
		wqi.iState	= '9';
		break;
	}
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );

#ifndef __NOLOG
//	@im_idGuild,@im_idPlayer(f_idPlayer),@iserverindex,@im_nGuildGold(m_nCurExp),@im_nLevel(m_nGetExp), 
//	@im_GuildLv(m_nCurPenya),@iGuildPoint(m_nGetPenya),'',@iState,@im_Item(m_idWar),'',0,0,0,@is_date
//	LOG_GUILD_STR 'L5','000001', '000001','01',100,10,100,10,'','1',9,'',0,0,0,'20040717123012' @iState : 1 승 2
	LPCTSTR szState[2];

	switch( nType )
	{
	case WR_DECL_GN:
		szState[0]	= "1";
		szState[1]	= "5";
		break;
	case WR_DECL_SR:
		szState[0]	= "2";
		szState[1]	= "6";
		break;
	case WR_ACPT_GN:
		szState[0]	= "5";
		szState[1]	= "1";
		break;
	case WR_ACPT_SR:
		szState[0]	= "6";
		szState[1]	= "2";
		break;
	default:
		szState[0]	= "9";
		szState[1]	= "9";
		break;
	}

	GUILDLOG_QUERYINFO qi( "L5" );
	qi.idGuild = idDecl;
	qi.idPlayer = idAcpt;
	qi.nGuildGold = nWinPointDecl;
	qi.nLevel = nGetPointDecl;
	qi.nGuildLv = 0;
	qi.nGuildPxp = 0;
	qi.nItem = idWar;
	qi.pszTime = GuildWarStartTime;
	qi.pszState = szState[0];

	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	pQueryLog->Exec( lpDbOverlappedPlus->szQuery );
	qi.idGuild = idAcpt;
	qi.idPlayer = idDecl;
	qi.nGuildGold = nWinPointAcpt;
	qi.nLevel = nGetPointAcpt;
	qi.nGuildLv = 0;
	qi.nGuildPxp = 0;
	qi.pszState = (char*)wqi.iState;
	qi.nItem = idWar;
	qi.pszTime = GuildWarStartTime;
	qi.pszState = szState[1];
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	pQueryLog->Exec( lpDbOverlappedPlus->szQuery );
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#else // __SL0722
void CDbManager::WarEnd( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "WAR_END\n" );
	u_long idWar, idDecl, idAcpt;
	int nWptDecl, nWptAcpt, nType;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idDecl >> idAcpt >> nWptDecl >> nWptAcpt >> nType;

	//	GUILD_WAR_STR 'U3',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild 
	WAR_QUERYINFO wqi( "U3" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idDecl;
	wqi.nWinPoint	= nWptDecl;
	wqi.f_idGuild	= idAcpt;
	wqi.f_nWinPoint	= nWptAcpt;
	switch( nType )
	{
		case WR_DECL_GN:
			wqi.iState	= '1';
			break;
		case WR_DECL_SR:
			wqi.iState	= '2';
			break;
		case WR_ACPT_GN:
			wqi.iState	= '3';
			break;
		case WR_ACPT_SR:
			wqi.iState	= '4';
			break;
		default:
			wqi.iState	= '9';
			break;
	}
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif // __SL0722

void CDbManager::Surrender( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "SURRENDER\n" );
	u_long idWar, idPlayer, idGuild;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idPlayer >> idGuild;

// GUILD_WAR_STR 'U1',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild,@im_idPlayer
	WAR_QUERYINFO wqi( "U1" );
	wqi.idGuild	= idGuild;
	wqi.idWar	= idWar;
	wqi.idPlayer	= idPlayer;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::WarDead( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	u_long idWar, idGuild;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idGuild;

//	GUILD_WAR_STR 'U2',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	WAR_QUERYINFO wqi( "U2" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idGuild;
	
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::WarMasterAbsent( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	u_long idWar, idGuild;
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idGuild;

//	GUILD_WAR_STR 'U4',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	WAR_QUERYINFO wqi( "U4" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idGuild;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDbManager::UpdateGuildRanking( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr	ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	// 길드 랭크 정보를 받아온다.
	CGuildRank* pGuildRank = CGuildRank::Instance();
	pGuildRank->GetRanking( pQuery, lpDbOverlappedPlus->szQuery );
	
	// 길드 랭크 정보가 Refresh 되었을때..
	// Core서버에게 정보를 보내준다.
	g_DPDBSrvr.SendUpdateGuildRankFinish();

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __H0809_GUILDRANK__
void CDbManager::UpdateGuildRankingDB( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr	ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	// 길드 랭크 정보를 받아온다.
	CGuildRank* pGuildRank = CGuildRank::Instance();
	pGuildRank->RankingDBUpdate( pQuery, lpDbOverlappedPlus->szQuery );
	pGuildRank->GetRanking( pQuery, lpDbOverlappedPlus->szQuery );
	
	// 길드 랭크 정보가 Refresh 되었을때..
	// Core서버에게 정보를 보내준다.
	g_DPDBSrvr.SendUpdateGuildRankFinish();
	
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif//__H0809_GUILDRANK__
#endif

// 쪽지를 ar에 기록한다.
void CDbManager::WriteTag(CAr &ar, int count, const TAG_ENTRY* tags)
{
	short nTagCount = count;
	ar << nTagCount;

	const TAG_ENTRY * pEntry;
	for( short i=0; i<nTagCount; ++i )
	{
		pEntry = &tags[i];

		ar << pEntry->idFrom;					// 보낸사람 
		ar << pEntry->dwDate;					// 보낸시각 
		ar.WriteString( pEntry->szString );		// 쪽지 내용 
	}
}

int CDbManager::SelectTag( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, u_long uidPlayer, TAG_ENTRY* tags)
{
	// TAG_STR 'S1','000001','01' 
	sprintf( lpDbOverlappedPlus->szQuery,
		"TAG_STR 'S1','%06d','%02d'",
		uidPlayer, g_appInfo.dwSys );
	
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		return 0;
	}

	int count = 0;			
	while( qry->Fetch() )
	{
		TAG_ENTRY *pEntry = &tags[count];

		pEntry->idFrom = qry->GetInt( "f_idPlayer" );	// 보낸사람 
		pEntry->dwDate = qry->GetInt( "CreateTime" );	// 보낸시각 
		if(!qry->GetBoundedStrOrNull("m_Message",pEntry->szString,sizeof(pEntry->szString)))continue;	// 메세지 

		if( ++count >= MAX_TAGS )
			break;
	}
	return count;
}

void CDbManager::InsertTag( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idFrom=0;
	u_long idTo=0;
	char szString[256]={0};
	arRead >> idFrom >> idTo;
	if(!idFrom || !idTo || !CharacterQueryText::ReadText(arRead,szString) || arRead.GetRemaining()!=0)
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }

	TRACE("CDbManager::InsertTag validated request\n");
	//TAG_STR 'A1','000001','01','000002','안녕하세요?'
	sprintf( lpDbOverlappedPlus->szQuery,
		"{call TAG_STR('A1', '%06d', '%02d', '%06d', ?)}", idTo, g_appInfo.dwSys, idFrom);

	const QUERY_TEXT_PARAM params[]={{szString,sizeof(szString),255}};
    if(!qry->ExecTextParams(lpDbOverlappedPlus->szQuery,1,params))
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		TRACE("CDbManager::InsertTag -> qry->Exec %s\n", lpDbOverlappedPlus->szQuery);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	if( qry->Fetch() )
	{
		int nError = qry->GetInt( "fError" );
		if (nError == 1)	
			g_dpCoreSrvr.SendTagResult(idFrom, 0);	// 쪽지가 20개를 초과했어요
		else
			g_dpCoreSrvr.SendTagResult(idFrom, 1);	// 성공 
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __SCHOOL0701
void CDbManager::SchoolReport( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "SCHOOL_REPORT\n" );
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	SCHOOL_ENTRY school[MAX_SCHOOL];
	ar.Read( &school, sizeof(SCHOOL_ENTRY) * MAX_SCHOOL );
/*
	[200407_1_SCHOOL_TBL]  저장하기
	 ex ) 
	 [200407_1_SCHOOL_STR] @iranking,@im_szGuild,@isurvivor
	 [200407_1_SCHOOL_STR] 1,'대원외국어고등학교',12
*/
	int i = 0;
for( i = 0; i < MAX_SCHOOL; i++ )
	{
		if( lstrlen( school[i].lpName ) > 0 )
		{
			sprintf( lpDbOverlappedPlus->szQuery,
				"EVENT_FINAL_STR %d, '%s', %d",
				( i + 1 ), school[i].lpName, school[i].nSurvivor );
			if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
				WriteLog( "%s", lpDbOverlappedPlus->szQuery );
		}
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __SCHOOL0701

// szDst에 comma를 붙이고 16진수로 변환된 문자열을 붙인다.
void CDbManager::SetStrDBFormat( char* szDst, const char* szSrc )
{
	char* pCur = szDst + strlen( szDst );
	*pCur++ = ',';

	while( *szSrc )
	{
		sprintf( pCur, "%2X",  (BYTE)*szSrc );
		pCur += 2;
		szSrc++;
	}
	*pCur = '\0';
}

#ifdef __NEWGUILD
inline void CDbManager::DBQryGuild( char* szSql, const char* szType, u_long idPlayer, u_long idGuild, const char* szGuild )
{
	sprintf( szSql, "GUILD_STR '%s', '%06d', '%02d', '%06d', '%s'", szType, idPlayer, g_appInfo.dwSys, idGuild, szGuild );
}

void CDbManager::DBQryGuild( char* szSql, const GUILD_QUERYINFO& info )
{
	if( info.pszType[0] == 'U' && info.pszType[1] == '5' )
	{
		sprintf( szSql, "{ call GUILD_STR('%s',"
			"'%06d','%02d','%06d','%s',%d,%d,%d,%d,"
			"%d,%d,%d,%d,%d,%d,"
			"%d,?,%d) }", 
			info.pszType,
			info.idPlayer, g_appInfo.dwSys, info.idGuild, info.pszGuild,info.dwLv1, info.dwLv2, info.dwLv3, info.dwLv4,
			info.nLevel, info.nGuildGold, info.nGuildPxp, info.nWin, info.nLose, info.nSurrender,
			info.dwLogo, info.nClass );
		
	}
	else
	{
		sprintf( szSql, "GUILD_STR '%s',"
			"@im_idPlayer='%06d',@iserverindex='%02d',@im_idGuild='%06d',@im_szGuild='%s',@iLv_1=%d,@iLv_2=%d,@iLv_3=%d,@iLv_4=%d,"
			"@im_nLevel=%d,@im_nGuildGold=%d,@im_nGuildPxp=%d,@im_nWin=%d,@im_nLose=%d,@im_nSurrender=%d,"
			"@im_dwLogo=%d,@im_szNotice='%s',@im_nClass=%d", 
			info.pszType,
			info.idPlayer, g_appInfo.dwSys, info.idGuild, info.pszGuild,info.dwLv1, info.dwLv2, info.dwLv3, info.dwLv4,
			info.nLevel, info.nGuildGold, info.nGuildPxp, info.nWin, info.nLose, info.nSurrender,
			info.dwLogo, info.pszNotice, info.nClass
			);
		
	}


	TRACE("%s\n", szSql);
}

void CDbManager::DBQryVote( char* szSql, const VOTE_QUERYINFO& info )
{
	sprintf( szSql, "GUILD_VOTE_STR '%s', '%02d', '%06d', %d,"
		            "'%s', '%s', '%s', '%s', '%s', '%s', %d",
			info.pszType, g_appInfo.dwSys, info.idGuild, info.idVote, 
			info.pszTitle, info.pszQuestion, 
			info.pszSelections[0], info.pszSelections[1], info.pszSelections[2], info.pszSelections[3],
			info.cbSelection );
	TRACE("%s\n", szSql);
}

void CDbManager::DBQryGuildLog( char* szSql, const GUILDLOG_QUERYINFO& info )
{
#ifdef __SL0722
	sprintf( szSql, "LOG_GUILD_STR '%s', @im_idGuild='%06d', @im_idPlayer='%06d', @iserverindex='%02d',"
		"@im_nGuildGold=%d, @im_nLevel=%d, @im_GuildLv=%d, @iGuildPoint=%d,"
		"@iDo_m_idPlayer='%06d', @iState='%s', @im_Item=%d, @im_GuildBank='%s',"
		"@im_nAbilityOption=%d, @iItem_count=%d, @iItem_UniqueNo=%d, @is_date='%s'",
		info.pszType, info.idGuild, info.idPlayer, g_appInfo.dwSys,
		info.nGuildGold, info.nLevel, info.nGuildLv, info.nGuildPxp,
		info.idDoPlayer, info.pszState, info.nItem, info.pszGuildBank,
		info.nAbilityOption, info.nItem_count, info.nUniqueNo, info.pszTime );
#else // __SL0722
	sprintf( szSql, "LOG_GUILD_STR '%s', @im_idGuild='%06d', @im_idPlayer='%06d', @iserverindex='%02d',"
		"@im_nGuildGold=%d, @im_nLevel=%d, @im_GuildLv=%d, @iGuildPoint=%d,"
		"@iDo_m_idPlayer='%06d', @iState='%s', @im_Item=%d, @im_GuildBank='%s'",
		info.pszType, info.idGuild, info.idPlayer, g_appInfo.dwSys,
		info.nGuildGold, info.nLevel, info.nGuildLv, info.nGuildPxp,
		info.idDoPlayer, info.pszState, info.nItem, info.pszGuildBank );
#endif // __SL0722
	if( strlen(szSql) < 512 )
		TRACE("%s\n", szSql);
}

#ifdef __GUILDWAR
void CDbManager::DBQryWar( char* szSql, const WAR_QUERYINFO & info )
{
	sprintf( szSql, "GUILD_WAR_STR '%s', @im_idGuild='%06d', @iserverindex='%02d', @im_idWar='%06d', @iState='%c', @if_idGuild='%06d', @im_idPlayer='%06d', @im_nWinPoint = %d, @if_nWinPoint = %d",
		info.pszType, info.idGuild, g_appInfo.dwSys, info.idWar, info.iState, info.f_idGuild, info.idPlayer, info.nWinPoint, info.f_nWinPoint );
}
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __SSVRBANK
void CDbManager::DBQryAddBankSave( char* szSql, const ADDBANK_QUERYINFO & info )
{
	sprintf( szSql, "ADD_BANK_STR @iGu='%s', @im_idPlayer='%06d', @iserverindex='%02d', @im_Bank='%s', @im_apIndex_Bank='%s', @im_dwObjIndex_Bank='%s', @im_dwGoldBank='%d'",
		info.pszType, info.idPlayer , g_appInfo.dwSys, info.pszBank, info.pszBankIndex, info.pszObjIndexBank, info.dwGoldBank );
	if( strlen(szSql) < 512 )
		TRACE("%s\n", szSql );
}
#endif // __SSVRBANK

#ifdef __GUILDQUEST0826
void CDbManager::QueryGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "PACKETTYPE_QUERYGUILDQUEST\n" );
//	GUILD_QUEST_STR 'S1', @im_idGuild,@iserverindex
	char	pszSql[128];
	sprintf( pszSql, "GUILD_QUEST_STR 'S1', @im_idGuild = '', @iserverindex = '%02d'", g_appInfo.dwSys );
	if( !pQuery->Exec( pszSql ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	int nCount	= 0;
	u_long idGuild	= 0, idCurr;
	GUILDQUEST pQuest[MAX_GUILD_QUEST];
	BYTE nQuestSize;

	BEFORESENDDUAL( ar, PACKETTYPE_QUERYGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	u_long uOffset	= ar.GetOffset();
	ar << static_cast<int>( 0 );	// nCount

	while( pQuery->Fetch() )
	{
		idCurr	= (u_long)pQuery->GetInt( "m_idGuild" );
		if( idCurr != idGuild )
		{
			if( idGuild != 0 )
			{
				ar << idGuild << nQuestSize;
				ar.Write( (void*)pQuest, sizeof(GUILDQUEST) * nQuestSize );
				nCount++;
			}
			nQuestSize	= 0;
			idGuild		= idCurr;
		}
		pQuest[nQuestSize].nId	= pQuery->GetInt( "n_Id" );
		pQuest[nQuestSize].nState	= pQuery->GetInt( "nState" );
		nQuestSize++;
	}

	if( idGuild != 0 )
	{
		ar << idGuild << nQuestSize;
		ar.Write( (void*)pQuest, sizeof(GUILDQUEST) * nQuestSize );
		nCount++;
	}

	int nBufferSize;
	BYTE* pBuffer	= ar.GetBuffer( &nBufferSize );
	*(UNALIGNED int*)( pBuffer + uOffset )	= nCount;
	SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::InsertGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "PACKETTYPE_SETGUILDQUEST\n" );
//	GUILD_QUEST_STR 'A1', @im_idGuild,@iserverindex,@in_Id
//	GUILD_QUEST_STR 'A1', '000001','01',0
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idGuild;
	int nId;
	ar >> idGuild >> nId;

	char	pszSql[128];
	sprintf( pszSql, "GUILD_QUEST_STR 'A1', @im_idGuild = '%06d', @iserverindex = '%02d', @in_Id = %d",
		idGuild, g_appInfo.dwSys, nId );

	if( !pQuery->Exec( pszSql ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "PACKETTYPE_UPDATEGUILDQUEST\n" );
//	GUILD_QUEST_STR 'U1', @im_idGuild,@iserverindex,@in_Id,@in_State
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idGuild;
	int nId, nState;
	ar >> idGuild >> nId >> nState;
	
	char	pszSql[128];
	sprintf( pszSql, "GUILD_QUEST_STR 'U1', @im_idGuild = '%06d', @iserverindex = '%02d', @in_Id = %d, @in_State = %d",
		idGuild, g_appInfo.dwSys, nId, nState );

	if( !pQuery->Exec( pszSql ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __REMOVEGUILDQUEST0302
void CDbManager::DeleteGuildQuest( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "PACKETTYPE_DELETEGUILDQUEST\n" );
//	GUILD_QUEST_STR 'U1', @im_idGuild,@iserverindex,@in_Id,@in_State
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idGuild;
	int nId;
	ar >> idGuild >> nId;
	
	char	pszSql[128];
	sprintf( pszSql, "GUILD_QUEST_STR 'D1', @im_idGuild = '%06d', @iserverindex = '%02d', @in_Id = %d",
		idGuild, g_appInfo.dwSys, nId );

	if( !pQuery->Exec( pszSql ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __REMOVEGUILDQUEST0302
#endif	// __GUILDQUEST0826

#ifdef __SERVERBATTLE0828
/*
void CDbManager::JoinBattleServer( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	static	char	lpServerString[3][100]	=
		{	"페가수스",	"시리우스",	"아쿠아리스"	};

	TRACE( "PACKETTYPE_JOIN_BATTLESERVER\n" );

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idPlayer;
	ar >> idPlayer;

	if( g_appInfo.dwSys < 1 || g_appInfo.dwSys > 3 )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	EVENT_COMMON_STR '000001','01','1 서버' 식으로 호출해주시면 됩니다.
	sprintf( lpDbOverlappedPlus->szQuery, "EVENT_COMMON_STR '%06d','%02d', '%s'"
		, idPlayer, g_appInfo.dwSys, lpServerString[g_appInfo.dwSys-1] );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
		WriteLog( "%s", lpDbOverlappedPlus->szQuery );

	m_pDbIOData->Free( lpDbOverlappedPlus );
}
*/
#endif	// __SERVERBATTLE0828

void CDbManager::GuildThread( void )
{
	CQuery* pQuery	= new CQuery;
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		WriteLog( "%s, %d GuildDB Connect", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		return;
	}

#ifndef __NOLOG
	CQuery* pQueryLog	= new CQuery;
#else	// __NOLOG
	CQuery* pQueryLog	= NULL;
#endif	// __NOLOG

#ifndef __NOLOG
	if( FALSE == pQueryLog->Connect( 3, DSN_NAME_LOG, DB_ADMIN_ID_LOG, DB_ADMIN_PASS_LOG ) )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		SAFE_DELETE( pQueryLog );
		return;
	}
#endif	// __NOLOG

	BOOL bReturnValue	= FALSE;
	DWORD dwBytesTransferred	= 0;
	LPDWORD lpCompletionKey		= NULL;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus	= NULL;
	
	while( true )
	{
		bReturnValue	= GetQueuedCompletionStatus( m_hIOCPGuild, &dwBytesTransferred, (LPDWORD)&lpCompletionKey, (LPOVERLAPPED*)&lpDbOverlappedPlus, INFINITE );
		if( FALSE == bReturnValue )
			continue;

		if( dwBytesTransferred == 0 )
		{
			SAFE_DELETE( pQuery );
			SAFE_DELETE( pQueryLog );
			return;
		}

		switch( lpDbOverlappedPlus->nQueryMode )
		{
#ifdef __NEWGUILD
			case CREATE_GUILD:
				CreateGuild( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case DESTROY_GUILD:
				DestroyGuild( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case ADD_GUILD_MEMBER:
				AddGuildMember( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case REMOVE_GUILD_MEMBER:
				RemoveGuildMember( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_MEMBER_LEVEL:
				UpdateGuildMemberLv( pQuery, lpDbOverlappedPlus );
				break;
	#ifdef __ADDNEWGUILD
			case UPDATE_GUILD_CLASS:
				UpdateGuildClass( pQuery, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_NICKNAME:
				UpdateGuildNickName( pQuery, lpDbOverlappedPlus );
				break;
	#endif // __ADDNEWGUILD
			case UPDATE_GUILD_LOGO:
				UpdateGuildLogo( pQuery, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_CONTRIBUTION:
				UpdateGuildContribution( pQuery, pQueryLog, lpDbOverlappedPlus ); 
				break;
			case UPDATE_GUILD_NOTICE:
				UpdateGuildNotice( pQuery, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_AUTHORITY:
				UpdateGuildAuthority( pQuery, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_PENYA:
				UpdateGuildPenya( pQuery, lpDbOverlappedPlus );
				break;
			case UPDATE_GUILD_REALPAY:
				UpdateGuildRealPay( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case GUILD_SETNAME:
				UpdateGuildSetName( pQuery, lpDbOverlappedPlus );
				break;
			case GUILD_BANK_UPDAATE:
				UpdateGuildBankUpdate( pQuery, pQueryLog, lpDbOverlappedPlus );
				break;
			case GUILD_BANK_QUERY:
				OpenQueryGuildBank( pQuery, lpDbOverlappedPlus );
				break;

			case ADD_GUILD_VOTE:
				AddGuildVote( pQuery, lpDbOverlappedPlus );
				break;
			case REMOVE_GUILD_VOTE:
				RemoveGuildVote( pQuery, lpDbOverlappedPlus );
				break;
			case CLOSE_GUILD_VOTE:
				CloseGuildVote( pQuery, lpDbOverlappedPlus );
				break;
			case CAST_GUILD_VOTE:
				CastGuildVote( pQuery, lpDbOverlappedPlus );
				break;

	#ifdef __GUILDWAR
			case ACPT_GUILD_WAR:
				AcptWar( pQuery, lpDbOverlappedPlus );
				break;
			case WAR_END:
		#ifdef __SL0722
				WarEnd( pQuery, pQueryLog, lpDbOverlappedPlus );
		#else // __SL0722
				WarEnd( pQuery, lpDbOverlappedPlus );
		#endif // __SL0722
				break;
			case SURRENDER:
				Surrender( pQuery, lpDbOverlappedPlus );
				break;
			case WAR_MASTER_ABSENT:
				WarMasterAbsent( pQuery, lpDbOverlappedPlus );
				break;
			case WAR_DEAD:
				WarDead( pQuery, lpDbOverlappedPlus );
				break;
	#endif	// __GUILDWAR

	#if defined(__H0621_GUILDRANK__)
			case GUILD_RANKING_UPDATE:
				UpdateGuildRanking( pQuery, lpDbOverlappedPlus );
				break;
		#ifdef __H0809_GUILDRANK__
			case GUILD_RANKING_UPDATE_DB:
				UpdateGuildRankingDB( pQuery, lpDbOverlappedPlus );
				break;
		#endif//__H0809_GUILDRANK__
	#endif//__H0621_GUILDRANK__

	#ifdef __GUILDQUEST0826
			case QM_QUERYGUILDQUEST:
				QueryGuildQuest( pQuery, lpDbOverlappedPlus );
				break;
			case QM_INSERTGUILDQUEST:
				InsertGuildQuest( pQuery, lpDbOverlappedPlus );
				break;
			case QM_UPDATEGUILDQUEST:
				UpdateGuildQuest( pQuery, lpDbOverlappedPlus );
				break;
		#ifdef __REMOVEGUILDQUEST0302
			case QM_DELETEGUILDQUEST:
				DeleteGuildQuest( pQuery, lpDbOverlappedPlus );
				break;
		#endif	// __REMOVEGUILDQUEST0302
	#endif	// __GUILDQUEST0826
#endif	// __NEWGUILD
#ifdef __NPP_050308 
			case WANTED_OP:
				WantedOperation( pQuery, lpDbOverlappedPlus );
				break;
#endif	// __NPP_050308 
		}
	}
}

#ifdef __TOOMANY_PENDINGLOG1115
BOOL CDbManager::IsTooManyPending( void )
{
	if( CDbManager::m_lPending > MAX_PENDING )
	{
		WriteError( "PENDING//0" );
		return TRUE;
	}
	AddPending();
	return FALSE;
}
#endif	// __TOOMANY_PENDINGLOG1115

void CDbManager::SerializePlayerID( CAr & ar )
{
	ASSERT( ar.IsStoring() );
	
	CMclAutoLock	Lock( s_cs );
	
	ar << (u_long)m_ulong2str.size();
	for( ULONG2STRING::iterator i = m_ulong2str.begin(); i != m_ulong2str.end(); ++i )
	{
		ar << (*i).first;
		ar.WriteString( (*i).second.data() );
	}
}

u_long CDbManager::GetPlayerID( LPCSTR lpszPlayer )
{
	CMclAutoLock	Lock( s_cs );
	m_idPlayer++;
	m_ulong2str.insert( map<u_long, string>::value_type( m_idPlayer, lpszPlayer ) );
	return( m_idPlayer );
}

#ifdef __NPP_050308

void CDbManager::SerializeWanted( CQuery* pQuery, CAr& out )
{
	int		nCount = 0;
	char	szPlayer[64];
	__int64 penya;
	CTime	date;

	u_long	idPlayer;
	char	szMsg[WANTED_MSG_MAX + 1] = "";
//	int		nGold;
//	long	nEnd;

	u_long uOffset	= out.GetOffset();
	out << nCount;	

	char szBuffer[32];
	char szDate[13] = {0,};
	while( pQuery->Fetch() )
	{
		idPlayer = pQuery->GetInt( "m_idPlayer" );		// 
		pQuery->GetStr( "m_szName", szPlayer );			// 현상범 이름 
		penya = pQuery->GetInt64( "penya" );			// 현상금액 
		pQuery->GetStr( "s_date", szDate );				// 만기일 
		pQuery->GetStr( "szMsg", szBuffer );			// 십자평 

		GetStrTime( &date, szDate );
		memcpy( szMsg, szBuffer, WANTED_MSG_MAX );		// 잘못된 데이타를 막기위한 코드 
		szMsg[WANTED_MSG_MAX] = '\0';

		out << idPlayer;
		out.WriteString( szPlayer );
		out << penya;
		out << (long)date.GetTime(); 
		out.WriteString( szMsg );

		nCount++;
	}

	int nBufferSize;
	BYTE* pBuffer	= out.GetBuffer( &nBufferSize );
	*(UNALIGNED int*)( pBuffer + uOffset )	= nCount;
}

BOOL CDbManager::OnWantedQuery( CQuery* pQuery, WANTED_QUERYINFO& info )
{
    if(!pQuery || !info.pszType)return FALSE;
    if(strcmp(info.pszType,"S1") && strcmp(info.pszType,"D1") && strcmp(info.pszType,"A1"))return FALSE;
    char szQuery[1024];
    if(!CharacterQueryText::Format(szQuery,sizeof(szQuery),
        "{call WANTED_STR('%s', '%06d', '%02d', '%d', ?)}",
        info.pszType,info.idPlayer,g_appInfo.dwSys,info.nGold))return FALSE;
    const QUERY_TEXT_PARAM params[]={{info.szMsg,sizeof(info.szMsg),WANTED_MSG_MAX}};
    return pQuery->ExecTextParams(szQuery,1,params);
}

BOOL CDbManager::OpenWanted( CAr& ar )
{
	CQuery qry;
	if( qry.Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		AfxMessageBox( "Error : Not Connect Character DB" );
		return FALSE;
	}

	WANTED_QUERYINFO info( NULL );
	info.pszType = "S1";
	if( OnWantedQuery( &qry, info ) )
	{
		SerializeWanted( &qry, ar );
		return TRUE;
	}
	else
		return FALSE;
}

//	WANTED_STR @iGu,@m_idPlayer,@serverindex,@penya,@szMsg
//	@iGu = 'S1' 현상범 리스트 얻기 (@m_idPlayer,@serverindex ) 
//	@iGu = 'A1' 현상금 걸기 (@m_idPlayer,@serverindex,@penya,@szMsg ) 
//	@iGu = 'D1' 현상범 제거 (@m_idPlayer,@serverindex) 
//	현상금 시스템 디비 처리를 한다.
void CDbManager::WantedOperation( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	BYTE	byReqType;
	u_long	idPlayer;
	int		nGold;
	long	nEnd;
	char	szMsg[WANTED_MSG_MAX + 1] = "";

	ar >> byReqType;
	ar >> idPlayer;
	ar >> nGold;
	ar >> nEnd;					// 사용하지 않는다.
	if(!CharacterQueryText::ReadText(ar,szMsg) || ar.GetRemaining()!=0 ||
       (byReqType!=CT_WANTED_REQ_LIST && byReqType!=CT_WANTED_SET) ||
       (byReqType==CT_WANTED_SET && (!idPlayer || nGold<0)))
    { m_pDbIOData->Free(lpDbOverlappedPlus); return; }

	m_pDbIOData->Free( lpDbOverlappedPlus );

	WANTED_QUERYINFO info( NULL );
	switch( byReqType )
	{
	case CT_WANTED_REQ_LIST:
		info.pszType = "S1";
		break;
	case CT_WANTED_SET:
		if( nGold == 0 )
		{
			info.pszType	= "D1";
			info.idPlayer	= idPlayer;
		}
		else
		{
			info.pszType	= "A1";
			info.idPlayer	= idPlayer;
			info.nGold		= nGold;
			strcpy( info.szMsg, szMsg );
		}
		break;
	default:
		ASSERT( FALSE );
		break;
	}

#ifdef __INTERNALSERVER
	OnWantedQuery( pQuery, info );
#else
	if( OnWantedQuery( pQuery, info ) )
	{
		if( byReqType == CT_WANTED_REQ_LIST )
		{
			BEFORESEND( out, PACKETTYPE_TC_LIST );
			SerializeWanted( pQuery, out );
			SEND( out, &g_dpCoreSrvr, DPID_ALLPLAYERS );
		}
	}
#endif
}
#endif // __NPP_050308

#ifdef __S0105_ACCOUNT_CACHE
BOOL CDbManager::CanJoin( LPCTSTR szAccount, ACCOUNT_CACHE* pAccountCache )
#else
BOOL CDbManager::CanJoin(LPCTSTR szAccount)
#endif
{ 
#if defined(__NPP_050308) && defined(__S0105_ACCOUNT_CACHE) 
	switch( pAccountCache->m_state )
	{
	case ACSTATE_INITIAL:
		return TRUE;
	case ACSTATE_LOGOUT:
		{
			time_t t = pAccountCache->m_tmLogout + TIMEWAIT_CLOSE + 5;	// +5 여유분 
			if( ::time( NULL ) > t )	// 로그아웃 후 15초가 지나면 로그인 허용 
				return TRUE;						
			else
			{
				WriteLog( "CanJoin(%s) logout:%d check:%d\n", szAccount, pAccountCache->m_tmLogout, t ); 
				return FALSE;
			}
			break;
		}
	default:
		WriteLog( "CanJoin(%s) state:%d\n", szAccount, pAccountCache->m_state ); 
		break;
	}
	return FALSE;
#else
	return TRUE;
#endif // defined(__NPP_050308) && defined(__S0105_ACCOUNT_CACHE) 
}


// lpszAccount 계정을 로그아웃 상태로 설정한다.
BOOL CDbManager::SetLogoutState( LPCTSTR lpszAccount,DWORD authKey )
{
    if(lpszAccount && !LegacyLoginIngressV1::ValidKey(authKey))return FALSE;
#if defined(__NPP_050308) && defined(__S0105_ACCOUNT_CACHE) 
	CMclAutoLock	Lock( m_AddRemoveLock );

	ACCOUNT_CACHE* AccountCache;

	if( lpszAccount )
	{
		map<string, ACCOUNT_CACHE*>::iterator it = m_2Account.find( lpszAccount );
		if( it != m_2Account.end() )
		{
			AccountCache = it->second;
            if(!SessionCleanupV1::CacheAccept(true,AccountCache->m_loginAuthKey,authKey))return FALSE;
			if( AccountCache->m_state != ACSTATE_LOGOUT )
			{
				AccountCache->SetState( ACSTATE_LOGOUT );
				AccountCache->m_tmLogout = time( NULL );
			}
		}
		else
		{
		#ifdef __INTERNALSERVER
			time_t cur = time(NULL);
			WriteLog( "SetLogoutState(%s) not exist - %s\n", lpszAccount, ctime( &cur ));
		#endif
		}
	}
	else
	{
		map<string, ACCOUNT_CACHE*>::iterator it = m_2Account.begin();
		while( it != m_2Account.end() )
		{
			AccountCache = it->second;
			AccountCache->SetState( ACSTATE_LOGOUT );
			AccountCache->m_tmLogout = time( NULL );

			++it;
		}
	}

#endif // __S0105_ACCOUNT_CACHE
    return TRUE;
}

#ifdef __PERIODIC_0513
void CDbManager::PutExpLog( CQuery* pQueryLog, CMover* pMover, char ch )
{
	BOOL bPut	= ( ch != 'P' );
	DWORD dwTick	= GetTickCount();
	if( !bPut )
	{
		if( pMover->m_dwPeriodicTick < dwTick )
			bPut	= TRUE;
	}
	if( bPut )
	{
		pMover->m_dwPeriodicTick	= dwTick + MIN( 120 );

		char szSql[1024]	= { 0, };
		DBQryLog( szSql, "L1", pMover->m_idPlayer, g_appInfo.dwSys,
			pMover->m_nExp1, pMover->m_nLevel,
			pMover->m_nJob, pMover->m_aJobLv[pMover->m_nJob], pMover->m_nFlightLv,
			pMover->m_nStr, pMover->m_nDex, pMover->m_nInt, pMover->m_nSta,
			pMover->m_nRemainGP, pMover->m_nRemainLP,
			ch, 0, '\0', 0, 0, 0, pMover->GetGold(), 0 );

		if( FALSE == pQueryLog->Exec( szSql ) )
		{
			//
			return;
		}
	}
}
#endif	// __PERIODIC_0513

#ifdef __J0519
void CDbManager::SetPlayerName( CQuery* pQueryChar, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

    u_long idPlayer=0;
    DWORD dwData=0;
    char lpszPlayer[MAX_PLAYER]={};
	ar >> idPlayer;
	ar.ReadString( lpszPlayer, sizeof(lpszPlayer) );
	ar >> dwData;
	
	BOOL f	= FALSE;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || !idPlayer || !IsValidPlayerNameForDb( lpszPlayer ) )
	{
		WriteLog( "SetPlayerName: rejected invalid name for %u", idPlayer );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		g_dpCoreSrvr.SendSetPlayerName( idPlayer, "", dwData, FALSE );
		return;
	}
    {
        CMclAutoLock deliveryLock(m_csSaveDelivery);
        CMclAutoLock cacheLock(m_AddRemoveLock);
        CMover* owner=NULL;
        PlayerRenameCacheV1::Match match(idPlayer,lpszPlayer);
#ifdef __S0105_ACCOUNT_CACHE
        for(auto& account:m_2Account)if(account.second)
            for(int slot=0;slot<MAX_CHARACTER_LIST;++slot){
                CMover* m=account.second->pMover[slot];if(!m)continue;
                match.Observe(m->m_idPlayer,m->m_szName);
                if(m->m_idPlayer==idPlayer)owner=m;
            }
#elif defined(__MEM_RELEASE1209)
        for(auto& row:m_2Mover)if(row.second){
            match.Observe(row.second->m_idPlayer,row.first.c_str());
            if(row.second->m_idPlayer==idPlayer)owner=row.second;
        }
#else
        for(CMoverBucket* row=m_2Mover.GetFirstActive();row;row=row->pNext)if(row->m_value){
            match.Observe(row->m_value->m_idPlayer,row->m_pKey);
            if(row->m_value->m_idPlayer==idPlayer)owner=row->m_value;
        }
#endif
        if(!owner||!match.Ready()||m_retiredPlayerIds.count(idPlayer)||
            !m_saveDelivery.CanRenameOwner(idPlayer)||m_pendingExpBoxTags.count(idPlayer)){
            m_pDbIOData->Free(lpDbOverlappedPlus);
            g_dpCoreSrvr.SendSetPlayerName(idPlayer,lpszPlayer,dwData,FALSE);return;
        }
        CMclAutoLock moverLock(owner->m_AccessLock);
        const BOOL formatted=DBQryCharacter(lpDbOverlappedPlus->szQuery,sizeof(lpDbOverlappedPlus->szQuery),"U4",idPlayer,g_appInfo.dwSys,NULL,lpszPlayer);
	if( formatted && pQueryChar->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		if( pQueryChar->Fetch() )
			f	= (BOOL)pQueryChar->GetInt( "fError" );
		char lpOutputString[128]	= { 0, };
		sprintf( lpOutputString, "DATABASESERVER.EXE\t// QM_SET_PLAYER_NAME\t//1(%d)", f );
		OutputDebugString( lpOutputString );
	}
	else
	{
		OutputDebugString( "DATABASESERVER.EXE\t// QM_SET_PLAYER_NAME\t//0(0)" );
	}

        if(f){
            // SQL accepted the name. Move the SAME cached mover, not a copy,
            // and keep inventory/bank/buff state and the delivery owner ID.
#if !defined(__S0105_ACCOUNT_CACHE)
#ifdef __MEM_RELEASE1209
            if(!m_2Mover.emplace(lpszPlayer,owner).second||m_2Mover.erase(match.oldKey)!=1){
                WriteError("PLAYER_RENAME_CACHE_REKEY_FAILED owner=%u",idPlayer);ExitProcess(ERROR_INVALID_DATA);
            }
#else
            m_2Mover.SetAt(lpszPlayer,owner);
            if(!m_2Mover.RemoveKey(match.oldKey.c_str())){
                WriteError("PLAYER_RENAME_CACHE_REKEY_FAILED owner=%u",idPlayer);ExitProcess(ERROR_INVALID_DATA);
            }
#endif
#endif
            strcpy_s(owner->m_szName,sizeof(owner->m_szName),lpszPlayer);
            WriteLog("PLAYER_RENAME_CACHE_REKEYED owner=%u",idPlayer);
        }
    }
    m_pDbIOData->Free(lpDbOverlappedPlus);

    if(f){
        s_cs.Enter();
		m_ulong2str.erase( idPlayer );
		m_ulong2str.insert( map<u_long, string>::value_type( idPlayer, lpszPlayer ) );
		s_cs.Leave();
	}

	g_dpCoreSrvr.SendSetPlayerName( idPlayer, lpszPlayer, dwData, f );
}
#endif	// __J0519

#ifdef __J0601
void CDbManager::SnoopGuild( CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild, idPlayer;
	char lpszChat[1024]		= { 0, };
	ar >> idGuild >> idPlayer;
	ar.ReadString( lpszChat );

	CString strChat	= lpszChat;
	strChat.Replace( "--", "" );
	strChat.Replace( "'", "" );
	strChat.Replace( "/*", "" );
	strChat.Replace( "*/", "" );

	OutputDebugString( "DATABASESERVER.EXE\t// QM_SNOOPGUILD" );
	// LOG_GAMEMASTER_STR '%s','%s','%s'
	sprintf( lpDbOverlappedPlus->szQuery, "LOG_GAMEMASTER_STR  '%06d','%02d','%s','%06d'", idPlayer, g_appInfo.dwSys, strChat, idGuild );
	if ( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );

	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __J0601