#include "StdAfx.h"
#include <ctype.h>
#include "defineObj.h"
#include "dbmanager.h"
#include "dploginsrvr.h"
#include "dpcoresrvr.h"
#include "dpdatabasesrvr.h"
#include "..\_Network\Objects\Obj.h"
#include "misc.h"
#include "mytrace.h"
// Optional legacy maintenance writers use unchecked inventory concatenation.
// They must not be compiled with the 88-slot on-disk layout.
#if defined(__INVENTORY_88_SLOTS) && (defined(__INITITEMHITPOINT) || defined(__PROVIDE) || defined(__VERIFY_PLAYER) || defined(__S0707_ITEM_CONV) || defined(__RECOVER0816))
#error Legacy inventory maintenance writer is incompatible with 88 slots; use the versioned inventory migration.
#endif


#ifdef __J1216
#include "company.h"
extern	CCompanyMng		g_CompanyMng;
#endif	// __J1216
#ifdef __NEWGUILD
#include "party.h"
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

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

#define	VERIFYSTRING( lpString, lpszPlayer )	\
		if( FALSE == VerifyString( lpString, __FILE__, __LINE__, lpszPlayer, lpDbOverlappedPlus ) )		return;

#ifdef __NEWGUILD
#define	VERIFY_GUILD_STRING( lpString, lpszGuild )	\
if( FALSE == VerifyString( lpString, __FILE__, __LINE__, lpszGuild ) )		return;
#endif


CMclCritSec	s_cs;
CDbManager & g_DbManager = CDbManager::GetInstance();							// CDbManager 클래스 생성

void GetStrFromDBFormat( char* szDst, const char* szSrc, int& n );
void SetStrDBFormat( char* szDst, const char* szSrc );

// MAX_TASKBAR 300일경우 MAX_APPLETTASKBAR = 5400, MAX_ITEMTASKBAR = 10800
// MAX_TASKBAR 172일경우 MAX_APPLETTASKBAR = 3096, MAX_ITEMTASKBAR = 6192
const int MAX_TASKBAR        = MAX_SHORTCUT_STRING * 2 + 44; 
const int MAX_APPLETTASKBAR	 = MAX_TASKBAR * MAX_SLOT_APPLET; 
const int MAX_ITEMTASKBAR    = MAX_TASKBAR * MAX_SLOT_ITEM_COUNT * MAX_SLOT_ITEM;   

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

#ifndef __J0413
	CreateDbWorkers();
#endif	// __J0413

#ifndef __MEM_RELEASE1209
	m_2Mover.SetSize( 2048, 8192, 2048 );
#endif	// __MEM_RELEASE1209

	m_idPlayer	= 0;
	m_pDbIOData		= new MemPooler<DB_OVERLAPPED_PLUS>( 1024 );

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

	CMclAutoLock Lock( m_AddRemoveLock );

#ifdef __S0105_ACCOUNT_CACHE
	ACCOUNT_CACHE AccountCache;
	for( map<string, ACCOUNT_CACHE>::iterator i = m_DBAccount.begin(); i != m_DBAccount.end(); ++i )
	{
		AccountCache = i->second;		
		int i = 0;
for( i = 0 ; i < 3 ; ++i )
		{
			delete AccountCache.pMover[0];
		}
		
	}
	m_DBAccount.clear();
#else // __S0105_ACCOUNT_CACHE
#ifdef __MEM_RELEASE1209
	for( map<string, CMover*>::iterator i = m_2Mover.begin(); i != m_2Mover.end(); ++i )
		delete i->second;
	m_2Mover.clear();
#else	// __MEM_RELEASE1209
	CMoverBucket* pBucket	= m_2Mover.GetFirstActive();
	while( pBucket )
	{
		delete pBucket->m_value;
		pBucket		= pBucket->pNext;
	}
	m_2Mover.RemoveAll();
#endif	// __MEM_RELEASE1209
#endif // __S0105_ACCOUNT_CACHE

	SAFE_DELETE( m_pDbIOData );
}

void CDbManager::CreatePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword );

	BYTE nSlot, nFace, nCostume, nSkinSet, nHairMesh;
	DWORD dwHairColor;
	BYTE nSex, nJob, nHeadMesh;


	//	 CHARACTER_STR 'I1',@im_idPlayer,@iserverindex,@iaccount,@im_szName,@iplayerslot,@idwWorldID,@im_dwIndex,@im_vPos_x,@im_vPos_y,@im_vPos_z,
	//	 @im_szCharacterKey,@im_dwSkinSet,@im_dwHairMesh,@im_dwHairColor,@im_dwHeadMesh,@im_dwSex
	// 	 CHARACTER_STR 'I1','','01','beat','샛별공주',0,0,0,0,0,0,'',0,0,0,0,0
	
	arRead >> nSlot;
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPlayer );

	arRead >> nFace >> nCostume >> nSkinSet >> nHairMesh;
	arRead >> dwHairColor;
	arRead >> nSex >> nJob >> nHeadMesh;

	DWORD dwAuthKey;
	arRead >> dwAuthKey;
	DWORD dwIndex	= ( nSex == SEX_FEMALE ? MI_FEMALE : MI_MALE );
	D3DXVECTOR3	vPos;
	DWORD dwWorldID	= WI_WORLD_MADRIGAL;
#ifdef __SCHOOL0701
	if( !g_appInfo.dwSys )
		dwWorldID	= WI_WORLD_EVENT01;
#endif	// __SCHOOL0701

	if( prj.GetRandomBeginPos( dwWorldID, &vPos ) == FALSE ) {
		ASSERT( 0 );
	}

	DBQryCharacter( lpDbOverlappedPlus->szQuery, "I1", 0, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPlayer, nSlot, dwWorldID,
		dwIndex, vPos.x, vPos.y, vPos.z, '\0', nSkinSet, nHairMesh,
		dwHairColor,
		nHeadMesh, nSex );

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		ASSERT( 0 );
		WriteLog( "%s, %d\r\n\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

#ifdef __Chogiha
	// 초기화 작업할때 쓰인다~~~~ 평상시 안씀
	WriteToFile(nSkinSet, nHairMesh, nSex, nJob, nHeadMesh, dwHairColor, lpDbOverlappedPlus->AccountInfo.szPlayer );
#endif

	if( SQL_NO_DATA != qry->Fetch() )
	{
		int nError;
		u_long nidPalyer;
		nError = qry->GetInt( "fError" );
		if( nError == 1 )
		{
			nidPalyer = qry->GetInt( "m_idPlayer" );	

			s_cs.Enter();
			m_ulong2str.insert( map<u_long, string>::value_type( nidPalyer, lpDbOverlappedPlus->AccountInfo.szPlayer ) );
			s_cs.Leave();
			g_DPDBSrvr.SendPlayerID( nidPalyer, lpDbOverlappedPlus->AccountInfo.szPlayer );

			g_dpLoginSrvr.SendPlayerList( lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, lpDbOverlappedPlus->dpid, dwAuthKey );
		}
		else
		{
			// 캐릭터 중복
			g_dpLoginSrvr.SendError( ERROR_USER_EXISTS, lpDbOverlappedPlus->dpid );
		}
	}
//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

// 캐릭터를 삭제하는 것 같음.......
void CDbManager::RemovePlayer( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	u_long idPlayer;
	char szNo[255] = {0,};
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword );
	arRead.ReadString( szNo );

	arRead >> idPlayer;
	DWORD dwAuthKey;
	arRead >> dwAuthKey;

	// CHARACTER_STR 'D1',@im_idPlayer,@iserverindex,@iaccount (isblock)
	// CHARACTER_STR 'D1','000001','01','D'
//	qry->Clear();

	DBQryCharacter( lpDbOverlappedPlus->szQuery, "D1", idPlayer, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, szNo);

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s\r\n\t%s, %s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword );
//		qry->Clear();
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	if( SQL_NO_DATA != qry->Fetch() )
	{
		int nError = 0;
		nError = qry->GetInt( "fError" );
		switch( nError )
		{
			case 1:	// 주민번호틀림
				g_dpLoginSrvr.SendError( ERROR_NO_SUCH_GROUP, lpDbOverlappedPlus->dpid );
//				qry->Clear();
				g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
			case 2:	// 계정없음
//				qry->Clear();
				g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
#ifdef __GUILD0712
			case 3:	// 길드전 참가
				{
					g_dpLoginSrvr.SendError( ERROR_WARTIME, lpDbOverlappedPlus->dpid );
//					qry->Clear();
					g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
					return;
//					break;
				}
			case 4:	// 길드 소속
				{
					u_long idGuild	= qry->GetInt( "fText" );
					g_dpCoreSrvr.SendDelPlayer( idPlayer, idGuild );
					break;
				}
#endif	// __GUILD0712
		}
	}

	s_cs.Enter();
	m_ulong2str.erase( idPlayer );
	s_cs.Leave();

	g_DPDBSrvr.SendRemovePlayerID( idPlayer );
	g_dpLoginSrvr.SendPlayerList( lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, lpDbOverlappedPlus->dpid, dwAuthKey );

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}


void CDbManager::ChangeBankPass( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	char szName[33];
	char szNewPass[5];
	u_long uidPlayer;
	arRead.ReadString( szName );
	arRead.ReadString( szNewPass );
	arRead >> uidPlayer;

	//BANK_STR 'U','000001','01','1234'
	sprintf( lpDbOverlappedPlus->szQuery,
		"BANK_STR 'U', '%06d', '%02d', '%s'", uidPlayer, g_appInfo.dwSys, szNewPass );

	
//	qry->Clear();

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
//		qry->Clear();
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::Gamema_Chat( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	char szGamema[1024];
	u_long uidPlayer;

	arRead >> uidPlayer;
	arRead.ReadString( szGamema );
	
	CString strBuf = szGamema;
	strBuf.Replace( "--", "" );
	strBuf.Replace( "'", "" );
	strBuf.Replace( "/*", "" );
	strBuf.Replace( "*/", "" );

	// LOG_GAMEMASTER_STR '%s','%s','%s'
	sprintf( lpDbOverlappedPlus->szQuery,
		"LOG_GAMEMASTER_STR '%06d','%02d','%s'", uidPlayer, g_appInfo.dwSys, strBuf );

//	qry->Clear();
	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
//		qry->Clear();
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::DBQryCharacter( char* qryCharacter, char* Gu, u_long idPlaeyr, int nserverindex, char* szAccount, char* szName,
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
								)
{
	sprintf( qryCharacter,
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
	
	if( strlen(qryCharacter) > 40960 )
		ASSERT(0);
}

void CDbManager::DBQryLog( char* qryLog, char* Gu, u_long idPlayer, int nserverindex, EXPINTEGER nExp1, int nLevel,
						  int nJob, int JobLv, int FlightLv, int nStr, int nDex,
						  int nInt, int nSta, int nRemainGP, int nRemainLP, char szState,
						  int WorldID, char* szkilled_szName, float vPos_x, float vPos_y, float vPos_z,
						  int nAttackPower, int nMax_HP, char *uGetidPlayer, DWORD dwGold, int nRemainGold,
						  int nItem_UniqueNo, char *szItem_Name, int Item_durability, int Item_count, int ItemAddLv,
						  char* szStart_Time, int TotalPlayerTime, char *szRemoteIP, int nQuest_Index, u_long uKill_idPlayer )
{
#ifdef __EXPEXPAND1104
	sprintf( qryLog, "LOG_STR '%s','%06d','%02d',%I64d,%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,'%c',  %d,'%s',%f,%f,%f,  %d,%d,'%s',%d,%d,  %d,'%s',%d,%d,%d,  '%s',%d,'%s',%d,'%02d'",
#else	// __EXPEXPAND1104
	sprintf( qryLog, "LOG_STR '%s','%06d','%02d',%d,%d,  %d,%d,%d,%d,%d,  %d,%d,%d,%d,'%c',  %d,'%s',%f,%f,%f,  %d,%d,'%s',%d,%d,  %d,'%s',%d,%d,%d,  '%s',%d,'%s',%d,'%02d'",
#endif	// __EXPEXPAND1104
		Gu, idPlayer, nserverindex, nExp1, nLevel,
		nJob, JobLv, FlightLv, nStr, nDex,
		nInt, nSta, nRemainGP, nRemainLP, szState,
		WorldID, szkilled_szName, vPos_x, vPos_y, vPos_z,
		nAttackPower, nMax_HP, uGetidPlayer, dwGold, nRemainGold,
		nItem_UniqueNo, szItem_Name, Item_durability, Item_count, ItemAddLv,
		szStart_Time, TotalPlayerTime, szRemoteIP, nQuest_Index, uKill_idPlayer );	
	if( strlen(qryLog) > 40960 )
		ASSERT(0);
	
}

#ifdef __S0910_NEWITEM_LOG
void CDbManager::DBQryNewItemLog( char* qryLog, const LogItemInfo& info )
{
	sprintf( qryLog, "LOG_ITEM_STR "
		"@im_szName = '%s',@iserverindex = '%02d',@im_GetszName = '%s',@idwWorldID = %d,@im_dwGold = %d,@im_nRemainGold =%d,"
		"@iItem_UniqueNo = %d,@iItem_Name = '%s',@iItem_durability = %d,@im_nAbilityOption = %d,@Im_GetdwGold = %d,"
		"@iItem_count = %d,@iState = '%s',@im_nSlot0 = %d,@im_nSlot1 = %d,@im_bItemResist = %d,@im_nResistAbilityOption = %d",
	 info.SendName, g_appInfo.dwSys, info.RecvName, info.WorldId, info.Gold, info.Gold2, 
	 info.ItemNo, info.ItemName, info.Negudo, info.nAbilityOption, info.Gold_1,
	 info.itemNumber, info.Action, info.nSlot, info.nSlot1, info.nItemResist, info.nResistAbilityOption );	
	if( strlen(qryLog) > 40960 )
		ASSERT(0);
	TRACE("%s\n", qryLog);
}
#endif // __S0910_NEWITEM_LOG
// 플레이어 리스트를 보냄(한계정에 있는 모든 플레이어)
void CDbManager::SendPlayerList( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	BEFORESENDSOLE( ar, PACKETTYPE_PLAYER_LIST, lpDbOverlappedPlus->dpid );
	ar << lpDbOverlappedPlus->dwAuthKey;	
//	qry->Clear();
	DBQryCharacter( lpDbOverlappedPlus->szQuery, "S2", 0, g_appInfo.dwSys, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword );

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s\r\n\t%s, %s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword );
//		qry->Clear();
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	u_long ulOffSet = ar.GetOffset();
	ar << (INT)0;
	
	int countPlayer = 0;
	u_long uidPlayer[5];
	BYTE nslot[5];
	BYTE MessengerSlot[5];
	DWORD	dwMessengerState[5];
	int countMessenger = 0;
	
	while( SQL_NO_DATA != qry->Fetch() )
	{
		int nError = 0;
		nError = qry->GetInt( "fError" );
		if( nError == 1 || nError == 2 )	// 1 : 암호틀림 2 : 계정없음
		{
			WriteLog( "%s, %d\t%s, %s, %d", __FILE__, __LINE__, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, nError );
//			qry->Clear();
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}

		int islot = qry->GetInt("playerslot");
		nslot[countPlayer] = (BYTE)islot;
		CMover mover;
		mover.InitProp();

		DWORD dwWorldID;
		int nBlock = 0;
		dwWorldID = qry->GetInt( "dwWorldID" );
		countPlayer++;
		qry->GetStr( "m_szName", mover.m_szName);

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

#ifndef __NEWGUILD
		CMover* pMover;
		CMclAutoLock	Lock( m_AddRemoveLock );
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( mover.m_szName );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209
		if( m_2Mover.Lookup( mover.m_szName, pMover) )
		{
#endif	// __MEM_RELEASE1209
			CAr arbuf;
			arbuf << islot;
			arbuf << nBlock;
			arbuf << dwWorldID;
			arbuf << pMover->m_dwIndex;
			arbuf.WriteString( pMover->m_szName );
			arbuf << pMover->m_vPos;
			arbuf << pMover->m_idPlayer;
			arbuf << pMover->m_idparty;
#ifdef __J1216
			arbuf << pMover->m_idCompany;
#endif	// __J1216
			arbuf << pMover->m_dwSkinSet;
			arbuf << pMover->m_dwHairMesh;
			arbuf << pMover->m_dwHairColor;
			arbuf << pMover->m_dwHeadMesh;
			arbuf << pMover->GetSex();
			arbuf << pMover->m_nJob;
			arbuf << pMover->m_nLevel;
			arbuf << pMover->m_aJobLv[pMover->m_nJob];
			arbuf << pMover->m_nStr;
			arbuf << pMover->m_nSta;
			arbuf << pMover->m_nDex;
			arbuf << pMover->m_nInt;
			arbuf << (BOOL)TRUE;
			pMover->m_Messenger.Serialize( arbuf );

			u_long uOffset	= arbuf.GetOffset();
			arbuf << (INT)0;	// reserve

			int countbuf = 0;
			CItemElem* pItemElem; 
			int j = 0;
	for( j = 0; j < MAX_HUMAN_PARTS; j++ )
			{
#ifdef __VOPTEQUIP
				pItemElem	= pMover->m_Inventory.GetEquip( j );
				if( pItemElem )
				{
					arbuf << pItemElem->m_dwItemId;
					countbuf++;
				}
				/*
				else
				{
					WriteLog( "%s, %d\t%s, Equipment[%d] = %d", __FILE__, __LINE__, pMover->m_szName, j, dwId );
				}
				*/
#else	
				DWORD dwId	= pMover->m_adwEquipment[j];
				if( dwId != NULL_ID )
				{
					pItemElem	= pMover->m_Inventory.GetAtId( dwId );
					if( pItemElem )
					{
						arbuf << pItemElem->m_dwItemId;
						countbuf++;
					}
					else
					{
						WriteLog( "%s, %d\t%s, Equipment[%d] = %d", __FILE__, __LINE__, pMover->m_szName, j, dwId );
					}					
				}
#endif
			}
			int nBufsize;
			BYTE* pBuf = arbuf.GetBuffer( &nBufsize );
			*( pBuf + uOffset ) = countbuf;
			ar.Write( pBuf, nBufsize );
		}
		else
#endif	// __NEWGUILD
		{
			mover.m_dwIndex = (DWORD)qry->GetInt("m_dwIndex");
			mover.m_idPlayer	= (DWORD)qry->GetInt( "m_idPlayer" );
			mover.m_idparty = (DWORD)qry->GetInt("m_idparty");
#ifdef __J1216
			mover.m_idCompany	= (DWORD)qry->GetInt( "m_idCompany" );
#endif	// __J1216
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
			mover.m_vPos.x = qry->GetFloat( "m_vPos_x");
			mover.m_vPos.y = qry->GetFloat( "m_vPos_y");
			mover.m_vPos.z = qry->GetFloat( "m_vPos_z");
			mover.m_nStr = qry->GetInt( "m_nStr");
			mover.m_nSta = qry->GetInt( "m_nSta");
			mover.m_nDex = qry->GetInt( "m_nDex");
			mover.m_nInt = qry->GetInt( "m_nInt");

			int CountStr	= 0;
			int IndexJobLv	= 0;
			char JobLv[500]		= { 0, };
			qry->GetStr( "m_aJobLv", JobLv );
			VERIFYSTRING( JobLv, mover.m_szName );	// if false, return
			while( '$' != JobLv[CountStr] )
			{
				mover.m_aJobLv[IndexJobLv] = (DWORD)GetIntFromStr(JobLv, &CountStr);
				IndexJobLv++;
			}
			
			CountStr	= 0;
			int IndexItem		= 0;
			char Inven[32768]	= { 0, };
			qry->GetStr( "m_Inventory", Inven );
			VERIFYSTRING( Inven, mover.m_szName );
			while( '$' != Inven[CountStr] )
			{
#ifdef __S0709
				CItemElem BufItemElem;
				IndexItem = GetOneItem( &BufItemElem, Inven, &CountStr );
				if( IndexItem == -1 )
				{
					Error( "Inventory : << 프로퍼티 없음. %s, %d", mover.m_szName, BufItemElem.m_dwItemId );
				}
				else
				{
					if( IndexItem >= MAX_INVENTORY + MAX_HUMAN_PARTS )
					{
						Error( "SendPlayerList::Inventory : << IndexItem %s, %d", mover.m_szName, IndexItem );
						Error( "Inventory = %s", Inven );
//						qry->Clear();
						g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
						return;
					}
					mover.m_Inventory.m_apItem[IndexItem] = BufItemElem;
				}
#else // __S0709
				IndexItem	= (DWORD)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_dwItemType	= 0;
				mover.m_Inventory.m_apItem[IndexItem].m_dwObjId		= IndexItem;
				mover.m_Inventory.m_apItem[IndexItem].m_dwItemId	= (DWORD)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_bEquip	= GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nTrade	= GetIntFromStr( Inven, &CountStr );
				GetStrFromStr( Inven, mover.m_Inventory.m_apItem[IndexItem].m_szItemText, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nItemNum	= GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nRepairNumber	= (BYTE)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nHitPoint	= GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nMaxHitPoint	= GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nMaterial	= GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_bStolenGoods	= (BYTE)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_dwSerialNumber	= (DWORD)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].SetOption( GetIntFromStr( Inven, &CountStr ) );
#ifdef __UPGRADEBASE
				mover.m_Inventory.m_apItem[IndexItem].m_bItemResist	= (BYTE)GetIntFromStr( Inven, &CountStr );
				mover.m_Inventory.m_apItem[IndexItem].m_nResistAbilityOption	= GetIntFromStr( Inven, &CountStr );
#endif // __UPGRADEBASE

#ifdef __XCLOAK614
				ItemProp *pProp = prj.GetItemProp( mover.m_Inventory.m_apItem[IndexItem].m_dwItemId );
				if( pProp )
				{
					if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
					{
						mover.m_Inventory.m_apItem[IndexItem].m_idGuild = (u_long)GetIntFromStr( Inven, &CountStr );
					} 
				}
				else
					Error( "SendPlayerList::Inventory : << 프로퍼티 없음. %s -> %d", mover.m_szName, mover.m_Inventory.m_apItem[IndexItem].m_dwItemId );
#endif // __XCLOAK614
#endif // __S0709
			}
#ifdef __VOPTEQUIP
			CountStr	= 0;
			int iIndex	= 0;
			char sIndex[512]	= { 0, };
			qry->GetStr( "m_apIndex", sIndex );
			VERIFYSTRING( sIndex, mover.m_szName );
			while( '$' != sIndex[CountStr] )
			{
				mover.m_Inventory.m_apIndex[iIndex]	= (DWORD)GetIntFromStr( sIndex, &CountStr );
				iIndex++;
			}
#endif	// __VOPTEQUIP
			CountStr	= 0;
			int IndexEquipment	= 0;
			char Equipment[500]	= {0,};
			qry->GetStr( "m_adwEquipment", Equipment );
			VERIFYSTRING( Equipment, mover.m_szName );
			while( '$' != Equipment[CountStr] )
			{
				if(IndexEquipment < MAX_HUMAN_PARTS)
					mover.m_adwEquipment[IndexEquipment] = (DWORD)GetIntFromStr(Equipment, &CountStr);
				IndexEquipment++;
			}

			CAr arbuf;

			arbuf << islot;
			arbuf << nBlock;
			arbuf << dwWorldID;
			arbuf << mover.m_dwIndex;
			arbuf.WriteString( mover.m_szName );
			arbuf << mover.m_vPos;
			arbuf << mover.m_idPlayer;
			arbuf << mover.m_idparty;
#ifdef __J1216
			arbuf << mover.m_idCompany;
#endif	// __J1216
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

			arbuf << (BOOL)FALSE;
			MessengerSlot[countMessenger] = islot;
			uidPlayer[countMessenger] = mover.m_idPlayer;
			dwMessengerState[countMessenger] = qry->GetInt( "m_nMessengerState" );
			countMessenger++;

			u_long uOffset	= arbuf.GetOffset();
			arbuf << (int)0;	// reserve
			
			int countbuf = 0;
			CItemElem* pItemElem;
			int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i++ )
			{
#ifdef __VOPTEQUIP
				pItemElem	= mover.m_Inventory.GetEquip( i );
				if( pItemElem )
				{
					arbuf << pItemElem->m_dwItemId;
					countbuf++;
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

		} // else
	} // while	

//	qry->Clear();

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

	SEND( ar, &g_dpLoginSrvr, DPID_ALLPLAYERS );

//	qry->Clear();
	
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::Join( CQuery* qry, CQuery* qry1, CQuery* qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	BYTE nSlot;
	u_long uidPlayer;
	DWORD dwAuthKey;
	arRead >> dwAuthKey;	// o

	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword );
	arRead >> nSlot >> uidPlayer;
	lpDbOverlappedPlus->AccountInfo.nPlayerSlot = nSlot;

	arRead >> lpDbOverlappedPlus->dpid >> lpDbOverlappedPlus->dpidCache >> lpDbOverlappedPlus->dpidUser;
#ifdef __BILLING0712
	DWORD dwBillingClass;
	arRead >> dwBillingClass;
#endif	// __BILLING0712

	DWORD dwWorldID;
	char Authorization;
	char szBankPass[5] = {0,};
	DWORD	dwPlayTime = 0;
	DWORD	dwFlyTime = 0;

	// CHARACTER_STR 'S1',@im_idPlayer,@iserverindex
	// CHARACTER_STR 'S1','000001','01'
	DBQryCharacter( lpDbOverlappedPlus->szQuery, "S1", uidPlayer, g_appInfo.dwSys );

//	qry->Clear();

	if(FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		ASSERT( 0 );
		WriteLog( "%s, %d\t%s\r\n\t%s, %s, %d", __FILE__, __LINE__,
			lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword, uidPlayer );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
	if( SQL_NO_DATA != qry->Fetch() )
	{
		qry->GetStr( "m_szName", lpDbOverlappedPlus->AccountInfo.szPlayer );

		m_joinLock.Enter();
		strcpy( m_aszJoin[m_nJoin], lpDbOverlappedPlus->AccountInfo.szPlayer );
		m_nJoin		= ( m_nJoin + 1 ) % MAX_JOIN_SIZE;
		m_joinLock.Leave();

		dwWorldID  = qry->GetInt( "dwWorldID");
		Authorization = qry->GetChar("m_chLoginAuthority");
		if( Authorization == 'F' )
		{
			Authorization = qry->GetChar("m_chAuthority");	
		}
		
#ifdef __SSEGHOPE
		Authorization = 'P';
#endif // __SSEGHOPE

		qry->GetStr( "m_BankPw",szBankPass );
		
		dwPlayTime = qry->GetInt( "TotalPlayTime" );
		dwFlyTime = qry->GetInt( "m_dwFlyTime" );
		int nMaximumLevel = qry->GetInt( "m_nMaximumLevel" );
		
#ifdef __ADDNEWGUILD
		char tGuildMember[15] = {0,};
		qry->GetStr( "m_tGuildMember", tGuildMember );
#endif // __ADDNEWGUILD

		CMover* pMover;
 		CMclAutoLock	Lock( m_AddRemoveLock );
#ifdef __S0105_ACCOUNT_CACHE
		ACCOUNT_CACHE AccountCache;
		map<string, ACCOUNT_CACHE>::iterator it	= m_DBAccount.find( lpDbOverlappedPlus->AccountInfo.szPlayer );
		if( it != m_DBAccount.end() )
		{
			AccountCache	= it->second;
			pMover = AccountCache.pMover[nSlot];
#else // __S0105_ACCOUNT_CACHE
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( lpDbOverlappedPlus->AccountInfo.szPlayer );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209
		if( m_2Mover.Lookup( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover ) )
		{
#endif	// __MEM_RELEASE1209
#endif // __S0105_ACCOUNT_CACHE

#ifdef __BUGFIX_TRANS1116
			CMclAutoLock	Lock1( pMover->m_AccessLock );
#endif	// __BUGFIX_TRANS1116

#ifdef __MEM_RELEASE1209
			pMover->Access();
#endif	// __MEM_RELEASE1209

#ifdef __NEWGUILD
			pMover->m_idGuild	= (u_long)qry->GetInt( "m_idGuild" );
#ifdef __GUILDWAR
			pMover->m_idWar		= (u_long)qry->GetInt( "m_idWar" );
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __SSVRBANK
			char Bank[3][7500]		= { 0, };
			char m_apIndexBank[3][512]		= { 0, };
			char ObjIndexBank[3][512]	= { 0, };
			int CountStr	= 0;
			int itemCount	= 0;
			int	IndexItem	= 0;
			int IndexObjIndex	= 0;


			// 뱅크 초기화 작업
			int i = 0;
for( i = 0 ; i < 3 ; ++i )
			{
				pMover->m_Bank[i].Clear();
				pMover->m_dwGoldBank[i] = 0;
				if( nSlot != i )
					pMover->m_idPlayerBank[i] = 0;
			}

			pMover->m_idPlayerBank[nSlot] = pMover->m_idPlayer;
			u_long	uidPlayerBuf[2];
			uidPlayerBuf[0] = (u_long)qry->GetInt( "m_idPlayer_1" );
			uidPlayerBuf[1] = (u_long)qry->GetInt( "m_idPlayer_2" );
			if( 0 < uidPlayerBuf[0] )
			{
				BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_1" );
				if( nSlotBuf < 3 )
				{
					pMover->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[0];
					qry->GetStr( "m_Bank_1", Bank[nSlotBuf] );
					qry->GetStr( "m_apIndex_Bank_1", m_apIndexBank[nSlotBuf] );
					qry->GetStr( "m_dwObjIndex_Bank_1", ObjIndexBank[nSlotBuf] );
					pMover->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_1" );
					VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				}
				else
				{
					Error( "Join::Slot Not. PlayerSlot1 Id = %d", pMover->m_idPlayer );
				}
			}
			
			if( 0 < uidPlayerBuf[1] )
			{
				BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_2" );
				if( nSlotBuf < 3 )
				{
					pMover->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[1];
					qry->GetStr( "m_Bank_2", Bank[nSlotBuf] );
					qry->GetStr( "m_apIndex_Bank_2", m_apIndexBank[nSlotBuf] );
					qry->GetStr( "m_dwObjIndex_Bank_2", ObjIndexBank[nSlotBuf] );
					pMover->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_2" );
					VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				}
				else
				{
					Error( "Join::Slot Not. PlayerSlot2 Id = %d", pMover->m_idPlayer );
				}
			}
			
			qry->GetStr( "m_Bank", Bank[nSlot] );
			qry->GetStr( "m_apIndex_Bank", m_apIndexBank[nSlot] );
			qry->GetStr("m_dwObjIndex_Bank", ObjIndexBank[nSlot] );
			pMover->m_dwGoldBank[nSlot]	= qry->GetInt( "m_dwGoldBank" );
			VERIFYSTRING( Bank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			VERIFYSTRING( m_apIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			VERIFYSTRING( ObjIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			
			for( i = 0 ; i < 3 ; ++i )
			{
				if( pMover->m_idPlayerBank[i] != 0 )
				{
					CountStr	= 0;
					IndexItem	= 0;			
					while( '$' != Bank[i][CountStr] )
					{
						CItemElem BufItemElem;
						IndexItem = GetOneItem( &BufItemElem, Bank[i], &CountStr );
						if( IndexItem == -1 )
						{
							Error( "Join::Bank : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
							Error( "Bank = %s", Bank[i] );
						}
						else
						{
							if( IndexItem >= MAX_BANK )
							{
								Error( "Join::Bank : << IndexItem %s, [%d] = %d", pMover->m_szName, i, IndexItem );
								Error( "Bank = %s", Bank[i] );
								return;
							}
							

							pMover->m_Bank[i].m_apItem[IndexItem] = BufItemElem;
						}
					}
					
					CountStr	= 0;
					itemCount	= 0;
					while( '$' != m_apIndexBank[i][CountStr] )
					{
						pMover->m_Bank[i].m_apIndex[itemCount]		= (DWORD)GetIntFromStr( m_apIndexBank[i], &CountStr );
						itemCount++;
					}
					
					CountStr	= 0;
					IndexObjIndex	= 0;
					while( '$' != ObjIndexBank[i][CountStr] )
					{
						pMover->m_Bank[i].m_apItem[IndexObjIndex].m_dwObjIndex		= (DWORD)GetIntFromStr( ObjIndexBank[i], &CountStr );
						IndexObjIndex++;
					}
					
				}
			}
#endif // __SSVRBANK

			GetMessengerFriend( pMover, qry, lpDbOverlappedPlus );
#ifndef __NOLOG
#ifdef __SSVRBANK
			SendItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#else // __SSVRBANK
			SendItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
#endif // __SSVRBANK
#endif	// __NOLOG

#ifdef __S0701
			pMover->RemoveItemIK3();
#endif // __S0701

			pMover->m_dwAuthorization = (DWORD)Authorization;
			
			BEFORESENDDUAL( ar, PACKETTYPE_JOIN, lpDbOverlappedPlus->dpidCache, lpDbOverlappedPlus->dpidUser );
			ar << dwAuthKey;

			PLAY_ACCOUNT playAccount;
			_tcscpy( playAccount.lpszAccount, lpDbOverlappedPlus->AccountInfo.szAccount );
			GetLocalTime( &playAccount.m_stLogin );

#ifdef __BILLING0712
			playAccount.dwBillingClass	= dwBillingClass;
#endif	// __BILLING0712
			
			ar << playAccount;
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

#ifdef	__TAG0525
			TAG_ENTRY tags[MAX_TAGS];
			int count = SelectTag( qry, lpDbOverlappedPlus, pMover->m_idPlayer, tags);
			WriteTag(ar, count, tags);	// 쪽지 쓰기 
#endif	// __TAG0525

#ifdef __ADDNEWGUILD
			ar.WriteString( tGuildMember );
#endif // __ADDNEWGUILD
			
			SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );
		}
		else
		{
			pMover = new CMover;
			
#ifdef __SSVRBANK
			pMover->m_nSlot = nSlot;
#endif // __SSVRBANK

			pMover->m_dwIndex	= (DWORD)qry->GetInt( "m_dwIndex" );
			pMover->InitProp();

			pMover->m_idPlayer	= (u_long)qry->GetInt( "m_idPlayer" );

			int CountStr	= 0;
			int IndexItem	= 0;
			char Inven[32768]	= { 0, };
			qry->GetStr("m_Inventory", Inven);
			VERIFYSTRING( Inven, lpDbOverlappedPlus->AccountInfo.szPlayer );	// if false, return
			while('$' != Inven[CountStr])
			{
#ifdef __S0709
				CItemElem BufItemElem;
				IndexItem = GetOneItem( &BufItemElem, Inven, &CountStr );
				if( IndexItem == -1 )
				{
					Error( "Inventory : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
				}
				else
				{
					if( IndexItem >= MAX_INVENTORY + MAX_HUMAN_PARTS)
					{
						Error( "Join::Inventory : << IndexItem %s, %d", pMover->m_szName, IndexItem );
						Error( "Inventory = %s", Inven );
						return;
					}
					pMover->m_Inventory.m_apItem[IndexItem] = BufItemElem;
				}
#else // __S0709				
				IndexItem = (DWORD)GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_dwItemType = 0;
				pMover->m_Inventory.m_apItem[IndexItem].m_dwObjId = IndexItem;
				pMover->m_Inventory.m_apItem[IndexItem].m_dwItemId = (DWORD)GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_bEquip = GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nTrade = GetIntFromStr(Inven, &CountStr);
				GetStrFromStr(Inven, pMover->m_Inventory.m_apItem[IndexItem].m_szItemText, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nItemNum = GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nRepairNumber		= (BYTE)GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nHitPoint = GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nMaxHitPoint = GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_nMaterial = GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_bStolenGoods = (BYTE)GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].m_dwSerialNumber = (DWORD)GetIntFromStr(Inven, &CountStr);
				pMover->m_Inventory.m_apItem[IndexItem].SetOption( GetIntFromStr( Inven, &CountStr ) );

#ifdef __UPGRADEBASE
				pMover->m_Inventory.m_apItem[IndexItem].m_bItemResist	= (BYTE)GetIntFromStr( Inven, &CountStr );
				pMover->m_Inventory.m_apItem[IndexItem].m_nResistAbilityOption	= GetIntFromStr( Inven, &CountStr );
#endif // __UPGRADEBASE

#ifdef __XCLOAK614
				ItemProp *pProp = prj.GetItemProp( pMover->m_Inventory.m_apItem[IndexItem].m_dwItemId );
				if( pProp )
				{
					if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
					{
						pMover->m_Inventory.m_apItem[IndexItem].m_idGuild = (u_long)GetIntFromStr( Inven, &CountStr );
					} 
				}
				else
					Error( "Join::Inventory : << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Inventory.m_apItem[IndexItem].m_dwItemId );				
#endif // __XCLOAK614
#endif // __S0709
			}

			CountStr	= 0;
			int itemCount	= 0;
			char m_apIndex[512]		= { 0, };
			qry->GetStr( "m_apIndex", m_apIndex );
			VERIFYSTRING( m_apIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != m_apIndex[CountStr] )
			{
				pMover->m_Inventory.m_apIndex[itemCount]	= (DWORD)GetIntFromStr( m_apIndex, &CountStr );
				itemCount++;
			}

			CountStr	= 0;
			int IndexObjIndex	= 0;
			char ObjIndex[512]	= {0,};
			qry->GetStr( "m_dwObjIndex", ObjIndex );
			VERIFYSTRING( ObjIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != ObjIndex[CountStr] )
			{
				pMover->m_Inventory.m_apItem[IndexObjIndex].m_dwObjIndex	= (DWORD)GetIntFromStr( ObjIndex, &CountStr );
				IndexObjIndex++;
			}

#ifdef __SSVRBANK
			char Bank[3][7500]		= { 0, };
			char m_apIndexBank[3][512]		= { 0, };
			char ObjIndexBank[3][512]	= { 0, };
			
			pMover->m_idPlayerBank[nSlot] = pMover->m_idPlayer;
			u_long	uidPlayerBuf[2];
			uidPlayerBuf[0] = (u_long)qry->GetInt( "m_idPlayer_1" );
			uidPlayerBuf[1] = (u_long)qry->GetInt( "m_idPlayer_2" );
			if( 0 < uidPlayerBuf[0] )
			{
				BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_1" );
				if( nSlotBuf < 3 )
				{
					pMover->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[0];
					qry->GetStr( "m_Bank_1", Bank[nSlotBuf] );
					qry->GetStr( "m_apIndex_Bank_1", m_apIndexBank[nSlotBuf] );
					qry->GetStr( "m_dwObjIndex_Bank_1", ObjIndexBank[nSlotBuf] );
					pMover->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_1" );
					VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				}
				else
				{
					Error( "Join::Slot Not. PlayerSlot1 Id = %d", pMover->m_idPlayer );
				}
			}

			if( 0 < uidPlayerBuf[1] )
			{
				BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_2" );
				if( nSlotBuf < 3 )
				{
					pMover->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[1];
					qry->GetStr( "m_Bank_2", Bank[nSlotBuf] );
					qry->GetStr( "m_apIndex_Bank_2", m_apIndexBank[nSlotBuf] );
					qry->GetStr( "m_dwObjIndex_Bank_2", ObjIndexBank[nSlotBuf] );
					pMover->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_2" );
					VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
					VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				}
				else
				{
					Error( "Join::Slot Not. PlayerSlot2 Id = %d", pMover->m_idPlayer );
				}
			}

			qry->GetStr( "m_Bank", Bank[nSlot] );
			qry->GetStr( "m_apIndex_Bank", m_apIndexBank[nSlot] );
			qry->GetStr("m_dwObjIndex_Bank", ObjIndexBank[nSlot] );
			pMover->m_dwGoldBank[nSlot]	= qry->GetInt( "m_dwGoldBank" );
			VERIFYSTRING( Bank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			VERIFYSTRING( m_apIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			VERIFYSTRING( ObjIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
			
			int i = 0;
for( i = 0 ; i < 3 ; ++i )
			{
				if( pMover->m_idPlayerBank[i] != 0 )
				{
					CountStr	= 0;
					IndexItem	= 0;
					
					while( '$' != Bank[i][CountStr] )
					{
						CItemElem BufItemElem;
						IndexItem = GetOneItem( &BufItemElem, Bank[i], &CountStr );
						if( IndexItem == -1 )
						{
							Error( "Join::Bank : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
						}
						else
						{
							if( IndexItem >= MAX_BANK )
							{
								Error( "Join::Bank : << IndexItem %s, [%d] = %d", pMover->m_szName, i, IndexItem );
								Error( "Bank = %s", Bank[i] );
								return;
							}
							pMover->m_Bank[i].m_apItem[IndexItem] = BufItemElem;
						}
					}
					
					CountStr	= 0;
					itemCount	= 0;
					while( '$' != m_apIndexBank[i][CountStr] )
					{
						pMover->m_Bank[i].m_apIndex[itemCount]		= (DWORD)GetIntFromStr( m_apIndexBank[i], &CountStr );
						itemCount++;
					}
					
					CountStr	= 0;
					IndexObjIndex	= 0;
					while( '$' != ObjIndexBank[i][CountStr] )
					{
						pMover->m_Bank[i].m_apItem[IndexObjIndex].m_dwObjIndex		= (DWORD)GetIntFromStr( ObjIndexBank[i], &CountStr );
						IndexObjIndex++;
					}

				}
			}
#else // __SSVRBANK
			CountStr	= 0;
			IndexItem	= 0;
			char Bank[7500]		= { 0, };
			qry->GetStr( "m_Bank", Bank );
			VERIFYSTRING( Bank, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != Bank[CountStr] )
			{
#ifdef __S0709
				CItemElem BufItemElem;
				IndexItem = GetOneItem( &BufItemElem, Bank, &CountStr );
				if( IndexItem == -1 )
				{
					Error( "Join::Bank : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
				}
				else
				{
					pMover->m_Bank.m_apItem[IndexItem] = BufItemElem;
				}
#else // __S0709	
				IndexItem	= (DWORD)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_dwItemType		= 0;
				pMover->m_Bank.m_apItem[IndexItem].m_dwObjId	= IndexItem;
				pMover->m_Bank.m_apItem[IndexItem].m_dwItemId	= (DWORD)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_bEquip		= GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nTrade		= GetIntFromStr( Bank, &CountStr );
				GetStrFromStr( Bank, pMover->m_Bank.m_apItem[IndexItem].m_szItemText, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nItemNum	= GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nRepairNumber	= (BYTE)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nHitPoint	= GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nMaxHitPoint	= GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nMaterial	= GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_bStolenGoods	= (BYTE)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_dwSerialNumber		= (DWORD)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].SetOption( GetIntFromStr( Bank, &CountStr ) );

#ifdef __UPGRADEBASE
				pMover->m_Bank.m_apItem[IndexItem].m_bItemResist	= (BYTE)GetIntFromStr( Bank, &CountStr );
				pMover->m_Bank.m_apItem[IndexItem].m_nResistAbilityOption	= GetIntFromStr( Bank, &CountStr );
#endif // __UPGRADEBASE

#ifdef __XCLOAK614
				ItemProp *pProp = prj.GetItemProp( pMover->m_Bank.m_apItem[IndexItem].m_dwItemId );
				if( pProp )
				{
					if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
					{
						pMover->m_Bank.m_apItem[IndexItem].m_idGuild = (u_long)GetIntFromStr( Bank, &CountStr );
					} 
				}
				else
					Error( "Join::Bank : << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Bank.m_apItem[IndexItem].m_dwItemId );
#endif // __XCLOAK614
#endif // __S0709
			}

			*m_apIndex	= '\0';
			CountStr	= 0;
			itemCount	= 0;
			qry->GetStr( "m_apIndex_Bank", m_apIndex );
			VERIFYSTRING( m_apIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != m_apIndex[CountStr] )
			{
				pMover->m_Bank.m_apIndex[itemCount]		= (DWORD)GetIntFromStr( m_apIndex, &CountStr );
				itemCount++;
			}

			*ObjIndex	= '\0';
			CountStr	= 0;
			IndexObjIndex	= 0;
			qry->GetStr("m_dwObjIndex_Bank", ObjIndex);
			VERIFYSTRING( ObjIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != ObjIndex[CountStr] )
			{
				pMover->m_Bank.m_apItem[IndexObjIndex].m_dwObjIndex		= (DWORD)GetIntFromStr( ObjIndex, &CountStr );
				IndexObjIndex++;
			}
			pMover->m_dwGoldBank	= qry->GetInt( "m_dwGoldBank" );
#endif // __SSVRBANK

			CountStr	= 0;
			int IndexEquipment	= 0;
			char Equipment[500]		= {0,};
			qry->GetStr( "m_adwEquipment", Equipment );
			VERIFYSTRING( Equipment, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != Equipment[CountStr] )
			{
				if( IndexEquipment < MAX_HUMAN_PARTS )
					pMover->m_adwEquipment[IndexEquipment]	= (DWORD)GetIntFromStr( Equipment, &CountStr );
				IndexEquipment++;
			}

			CountStr	= 0;
			int nIndex	= 0;
			char AppletTaskBar[MAX_APPLETTASKBAR]	= { 0, };
			qry->GetStr( "m_aSlotApplet", AppletTaskBar );
			VERIFYSTRING( AppletTaskBar, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != AppletTaskBar[CountStr] )
			{
				nIndex	= GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwShortcut	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwId	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwType	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwIndex	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwUserId	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwData	= (DWORD)GetIntFromStr( AppletTaskBar, &CountStr );
				if( pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_dwShortcut == SHORTCUT_CHAT )
					GetStrFromDBFormat( pMover->m_UserTaskBar.m_aSlotApplet[nIndex].m_szString, AppletTaskBar, CountStr );
			}

			CountStr	= 0;
			nIndex	= 0;
			int nSlotIndex	= 0;
			char ItemTaskBar[MAX_ITEMTASKBAR]	= { 0, };
			qry->GetStr( "m_aSlotItem", ItemTaskBar );
			VERIFYSTRING( ItemTaskBar, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != ItemTaskBar[CountStr] )
			{
				nSlotIndex	= GetIntFromStr( ItemTaskBar, &CountStr );
				nIndex	= GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwId	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwType	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwIndex	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwUserId	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwData	= (DWORD)GetIntFromStr( ItemTaskBar, &CountStr );
				if( pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_dwShortcut == SHORTCUT_CHAT )
					GetStrFromDBFormat( pMover->m_UserTaskBar.m_aSlotItem[nSlotIndex][nIndex].m_szString, ItemTaskBar, CountStr );
			}

			CountStr	= 0;
			nIndex	= 0;
			char SkillTaskBar[1024]		= { 0, };
			qry->GetStr( "m_aSlotQueue", SkillTaskBar );
			VERIFYSTRING( SkillTaskBar, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != SkillTaskBar[CountStr] )
			{
				nIndex	= GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwShortcut	= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwId	= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwType		= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwIndex	= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwUserId	= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
				pMover->m_UserTaskBar.m_aSlotQueue[nIndex].m_dwData		= (DWORD)GetIntFromStr( SkillTaskBar, &CountStr );
			}

			pMover->m_UserTaskBar.m_nActionPoint = qry->GetInt( "m_SkillBar" );

#ifndef __OPTIMIZEMOVERITEM1203
			CountStr	= 0;
			int IndexCard		= 0;
			char Card[4096]		= {0,};
			qry->GetStr( "m_Card", Card );
			VERIFYSTRING( Card, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != Card[CountStr] )
			{
#ifdef __S0709
				CCardElem BufCardElem;
				IndexCard = GetOneCard( &BufCardElem, Card, &CountStr );
				if( IndexCard == -1 )
				{
					Error( "Join::Card : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufCardElem.m_dwItemId );
				}
				else
				{
					pMover->m_Card.m_apItem[IndexCard] = BufCardElem;
				}
#else // __S0709
				IndexCard	= (DWORD)GetIntFromStr( Card, &CountStr );
				pMover->m_Card.m_apItem[IndexCard].m_dwItemType		= 1;
				pMover->m_Card.m_apItem[IndexCard].m_dwObjId	= IndexCard;
				pMover->m_Card.m_apItem[IndexCard].m_dwItemId	= (DWORD)GetIntFromStr( Card, &CountStr );
				pMover->m_Card.m_apItem[IndexCard].m_bEquip		= GetIntFromStr( Card, &CountStr );
				pMover->m_Card.m_apItem[IndexCard].m_nTrade		= GetIntFromStr( Card, &CountStr );
				GetStrFromStr( Card, pMover->m_Card.m_apItem[IndexCard].m_szItemText, &CountStr );
//				pMover->m_Card.m_apIndex[dwIndex]	= IndexCard;
#endif // __S0709
			}
			
			CountStr	= 0;
			itemCount	= 0;
			char sIndex[512]	= { 0, };
			qry->GetStr( "m_apIndex_Card", sIndex );
			VERIFYSTRING( sIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != sIndex[CountStr] )
			{
				pMover->m_Card.m_apIndex[itemCount]		= (DWORD)GetIntFromStr( sIndex, &CountStr );
				itemCount++;
			}

			CountStr	= 0;
			itemCount	= 0;
			char sObjIndex[512]		= { 0, };
			qry->GetStr("m_dwObjIndex_Card", sObjIndex );
			VERIFYSTRING( sObjIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != sObjIndex[CountStr] )
			{
				pMover->m_Card.m_apItem[itemCount].m_dwObjIndex		= (DWORD)GetIntFromStr( sObjIndex, &CountStr );
				itemCount++;
			}

			CountStr	= 0;
			int IndexCube		= 0;
			char Cube[4096]		= { 0, };
			qry->GetStr( "m_Cube", Cube );
			VERIFYSTRING( Cube, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != Cube[CountStr] )
			{
#ifdef __S0709
				CCubeElem BufCubeElem;
				IndexCube = GetOneCube( &BufCubeElem, Cube, &CountStr );
				if( IndexCube == -1 )
				{
					Error( "Join::Cube : << 프로퍼티 없음. %s, %d", pMover->m_szName, BufCubeElem.m_dwItemId );
				}
				else
				{
					pMover->m_Cube.m_apItem[IndexCube] = BufCubeElem;
				}
#else // __S0709
				IndexCube	= (DWORD)GetIntFromStr( Cube, &CountStr );
				pMover->m_Cube.m_apItem[IndexCube].m_dwItemType		= 2;
				pMover->m_Cube.m_apItem[IndexCube].m_dwObjId	= IndexCube;
//				pMover->m_Cube.m_apItem[IndexCube].m_dwObjIndex	= dwIndex	= (DWORD)GetIntFromStr( Cube, &CountStr );
				pMover->m_Cube.m_apItem[IndexCube].m_dwItemId	= (DWORD)GetIntFromStr( Cube, &CountStr );
				pMover->m_Cube.m_apItem[IndexCube].m_bEquip		= GetIntFromStr( Cube, &CountStr );
				pMover->m_Cube.m_apItem[IndexCube].m_nTrade		= GetIntFromStr( Cube, &CountStr );
				GetStrFromStr( Cube, pMover->m_Cube.m_apItem[IndexCube].m_szItemText, &CountStr );
//				pMover->m_Cube.m_apIndex[dwIndex]	= IndexCube;
#endif // __S0709
			}

			*sIndex		= '\0';
			qry->GetStr( "m_apIndex_Cube", sIndex );
			CountStr = 0;
			itemCount = 0;
			VERIFYSTRING( sIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != sIndex[CountStr] )
			{
				pMover->m_Cube.m_apIndex[itemCount]		= (DWORD)GetIntFromStr( sIndex, &CountStr );
				itemCount++;
			}

			CountStr	= 0;
			itemCount	= 0;
			*sObjIndex	= '\0';
			qry->GetStr("m_dwObjIndex_Cube", sObjIndex );
			VERIFYSTRING( sObjIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
			while( '$' != sObjIndex[CountStr] )
			{
				pMover->m_Cube.m_apItem[itemCount].m_dwObjIndex		= (DWORD)GetIntFromStr( sObjIndex, &CountStr );
				itemCount++;
			}
#endif	// __OPTIMIZEMOVERITEM1203

			qry->GetStr( "m_szName", pMover->m_szName );
			pMover->m_vScale.x	= qry->GetFloat( "m_vScale_x" );
			pMover->m_dwMotion	= (DWORD)qry->GetInt( "m_dwMotion" );
			pMover->m_vPos.x	= qry->GetFloat( "m_vPos_x" );
			pMover->m_vPos.y	= qry->GetFloat( "m_vPos_y" );
			pMover->m_vPos.z	= qry->GetFloat( "m_vPos_z" );
			pMover->m_fAngle	= qry->GetFloat( "m_fAngle" );
			qry->GetStr( "m_szCharacterKey", pMover->m_szCharacterKey );
			pMover->m_nHitPoint		= (LONG)qry->GetInt( "m_nHitPoint" );
			pMover->m_nManaPoint	= (LONG)qry->GetInt( "m_nManaPoint" );
			pMover->m_nFatiguePoint		= (LONG)qry->GetInt( "m_nFatiguePoint" );
			pMover->m_dwSkinSet		= (DWORD)qry->GetInt( "m_dwSkinSet" );
			pMover->m_dwHairMesh	= (DWORD)qry->GetInt( "m_dwHairMesh" );
			pMover->m_dwHairColor	= (DWORD)qry->GetInt( "m_dwHairColor" );
			pMover->m_dwHeadMesh	= (DWORD)qry->GetInt( "m_dwHeadMesh" );
			pMover->SetSex( (BYTE)qry->GetInt( "m_dwSex" ) );
			pMover->m_dwRideItemIdx		= (DWORD)qry->GetInt( "m_dwRideItemIdx" );
			pMover->m_dwGold	= (DWORD)qry->GetInt( "m_dwGold" );
			pMover->m_nJob	= (LONG)qry->GetInt( "m_nJob" );
			pMover->m_idparty = (u_long)qry->GetInt( "m_idparty" );
#ifdef __J1216
			pMover->m_idCompany		= (u_long)qry->GetInt( "m_idCompany" );
#endif	// __J1216
#ifdef __NEWGUILD
			pMover->m_idGuild	= (u_long)qry->GetInt( "m_idGuild" );
#ifdef __GUILDWAR
			pMover->m_idWar		= (u_long)qry->GetInt( "m_idWar" );
#endif	// __GUILDWAR
#endif	// __NEWGUILD
			pMover->m_nNumKill	= qry->GetInt( "m_nNumKill" );
			pMover->m_idMurderer	= (u_long)qry->GetInt( "m_idMuerderer" );
			pMover->m_nSlaughter	= qry->GetInt( "m_nSlaughter" );
			pMover->m_nFame		= qry->GetInt( "m_nFame" );
			
			CountStr	= 0;
			char ActMover[50]	= {0,};
			qry->GetStr( "m_pActMover", ActMover );
			pMover->m_pActMover->m_dwState	= (DWORD)GetIntFromStr( ActMover, &CountStr );
			pMover->m_pActMover->m_dwStateFlag	= (DWORD)GetIntFromStr( ActMover, &CountStr );
			
			CountStr	= 0;
			IndexEquipment	= 0;
			pMover->m_nStr	= (LONG)qry->GetInt( "m_nStr" );
			pMover->m_nSta	= (LONG)qry->GetInt( "m_nSta" );
			pMover->m_nDex	= (LONG)qry->GetInt( "m_nDex" );
			pMover->m_nInt	= (LONG)qry->GetInt( "m_nInt" );
			pMover->m_nLevel	= (LONG)qry->GetInt( "m_nLevel" );

			pMover->m_nExp1		= qry->GetExpInteger( "m_nExp1" );
			pMover->m_nExp2		= qry->GetExpInteger( "m_nExp2" );

			pMover->m_nFuel		= qry->GetInt( "m_nFuel" );
#ifdef __XACCFUEL0708
			pMover->m_tmAccFuel	= qry->GetInt( "m_tmAccFuel" );
#endif // __XACCFUEL0708

			CountStr	= 0;
			int IndexJobSkill	= 0;
			char JobSkill[1024]	= {0,};
			qry->GetStr( "m_aJobSkill", JobSkill );
			VERIFYSTRING( JobSkill, pMover->m_szName );
			while( '$' != JobSkill[CountStr] )
			{
#ifdef __S0709
				SKILL BufSkill;
				GetOneSkill( &BufSkill, JobSkill, &CountStr );
				pMover->m_aJobSkill[IndexJobSkill] = BufSkill;
#else // __S0709
				pMover->m_aJobSkill[IndexJobSkill].dwExp	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
				pMover->m_aJobSkill[IndexJobSkill].dwLevel	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
				pMover->m_aJobSkill[IndexJobSkill].dwSkill	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
				pMover->m_aJobSkill[IndexJobSkill].bStop	= (BOOL)GetIntFromStr( JobSkill, &CountStr );
#endif // __S0709
				IndexJobSkill++;
			}

			CountStr	= 0;
			int IndexLicenseSkill	= 0;
			char LicenseSkill[1024]	= {0,};
			qry->GetStr( "m_aLicenseSkill", LicenseSkill );
			VERIFYSTRING( LicenseSkill, pMover->m_szName );
			while( '$' != LicenseSkill[CountStr] )
			{
#ifdef __S0709
				SKILL BufSkill;
				GetOneSkill( &BufSkill, LicenseSkill, &CountStr );
				pMover->m_aLicenseSkill[IndexLicenseSkill] = BufSkill;
#else // __S0709
				pMover->m_aLicenseSkill[IndexLicenseSkill].dwExp	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
				pMover->m_aLicenseSkill[IndexLicenseSkill].dwLevel	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
				pMover->m_aLicenseSkill[IndexLicenseSkill].dwSkill	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
				pMover->m_aLicenseSkill[IndexLicenseSkill].bStop	= (BOOL)GetIntFromStr( LicenseSkill, &CountStr );
#endif // __S0709
				IndexLicenseSkill++;
			}
			
			CountStr	= 0;
			int IndexJobLv	= 0;
			char JobLv[500]		= {0,};
			qry->GetStr( "m_aJobLv", JobLv );
			VERIFYSTRING( JobLv, pMover->m_szName );
			while( '$' != JobLv[CountStr] )
			{
				pMover->m_aJobLv[IndexJobLv]	= (DWORD)GetIntFromStr( JobLv, &CountStr );
				IndexJobLv++;
			}

			CountStr	= 0;
			int IndexQuest	= 0;
			char QuestCnt[1024]		= {0,};
			qry->GetStr( "m_lpQuestCntArray", QuestCnt );
			VERIFYSTRING( QuestCnt, pMover->m_szName );
			while( '$' != QuestCnt[CountStr] )
			{
#ifdef __S0709
				QUEST BufQuest;
				GetOneQuest( &BufQuest, QuestCnt, &CountStr );
				pMover->m_aQuest[IndexQuest] = BufQuest;
#else // __S0709
				pMover->m_aQuest[IndexQuest].m_wId	= (WORD)GetIntFromStr( QuestCnt, &CountStr );
				pMover->m_aQuest[IndexQuest].m_nState	= (BYTE)GetIntFromStr( QuestCnt, &CountStr );
				pMover->m_aQuest[IndexQuest].m_wTime	= (WORD)GetIntFromStr( QuestCnt, &CountStr );
				if( pMover->m_aQuest[IndexQuest].m_wId == 0xff )
					pMover->m_aQuest[IndexQuest].m_wId = 0xffff;
#endif // __S0709
				IndexQuest++;
			}

			pMover->m_nQuestSize = IndexQuest;

#ifdef	__SM_CODE_0729SAVE
			CountStr	= 0;
			int IndexSM	= 0;
			char SMCnt[3072]		= {0,};
			qry->GetStr( "m_dwSMTime", SMCnt );
			if( 0 != strcmp( SMCnt, "NULL" ) ) 
			{
				VERIFYSTRING( SMCnt, pMover->m_szName );
				while( '$' != SMCnt[CountStr] )
				{
					pMover->m_dwSMTime[IndexSM] = (DWORD)GetIntFromStr( SMCnt, &CountStr );
					if( IndexSM == SM_MAX_HP50 )
					{
						pMover->m_nPlusMaxHitPoint = (LONG)GetIntFromStr( SMCnt, &CountStr );
					}
#ifdef __S1201_NEW_SM_CODE
					else
					if( IndexSM == SM_RESIST_ATTACK_LEFT )
					{
						pMover->m_nAttackResistLeft = (BYTE)GetIntFromStr( SMCnt, &CountStr );
					}
					else
					if( IndexSM == SM_RESIST_ATTACK_RIGHT )
					{
						pMover->m_nAttackResistRight = (BYTE)GetIntFromStr( SMCnt, &CountStr );
					}
					else
					if( IndexSM == SM_RESIST_DEFENSE )
					{
						pMover->m_nDefenseResist = (BYTE)GetIntFromStr( SMCnt, &CountStr );
					}
#endif // __S1201_NEW_SM_CODE
					++IndexSM;
				}			
			}
#endif // __SM_CODE_0729SAVE

#ifdef __SSKILLINFLUENCE
			CountStr	= 0;
			int iSkillIndex = 0;
			char szSKillInfluence[3072]		= {0,};
			qry->GetStr( "SkillInfluence", szSKillInfluence );
			VERIFYSTRING( szSKillInfluence, pMover->m_szName );
			while( '$' != szSKillInfluence[CountStr] )
			{
				pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].dwSkill = (DWORD)GetIntFromStr( szSKillInfluence, &CountStr );
				pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].dwLevel = (DWORD)GetIntFromStr( szSKillInfluence, &CountStr );
#ifdef __XINFL1005
				pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].tmCount = GetIntFromStr( szSKillInfluence, &CountStr );
#else
				pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].nCount = GetIntFromStr( szSKillInfluence, &CountStr );
#endif
				++iSkillIndex;
			}			
#endif // __SSKILLINFLUENCE

#ifdef __11_MONTH_JOB_PRO
			pMover->m_dwSkillPoint = (DWORD)qry->GetInt( "m_dwSkillPoint" );
#endif // __11_MONTH_JOB_PRO
			
			pMover->m_dwExpertLv	= (DWORD)qry->GetInt( "m_dwExpertLv");
			pMover->m_idMarkingWorld	= (DWORD)qry->GetInt( "m_idMarkingWorld");
			pMover->m_vMarkingPos.x		= qry->GetFloat( "m_vMarkingPos_x" );
			pMover->m_vMarkingPos.y		= qry->GetFloat( "m_vMarkingPos_y" );
			pMover->m_vMarkingPos.z		= qry->GetFloat( "m_vMarkingPos_z" );
			pMover->m_nRemainGP = (long)qry->GetInt( "m_nRemainGP" );
			pMover->m_nRemainLP = (long)qry->GetInt( "m_nRemainLP" );
			pMover->m_nFlightLv		= (long)qry->GetInt( "m_nFlightLv" );
			pMover->m_nFxp	= (long)qry->GetInt( "m_nFxp" );
			pMover->m_nTxp	= (long)qry->GetInt( "m_nTxp" );
			pMover->m_dwAuthorization	= (DWORD)Authorization;
			pMover->m_dwMode	= (DWORD)qry->GetInt( "m_dwMode" );
			pMover->m_bPlayer	= 1;
			
			pMover->m_Messenger.m_dwMyState = (DWORD)qry->GetInt( "m_nMessengerState" );

			pMover->m_nDeathExp	= qry->GetExpInteger( "m_nDeathExp" );
			pMover->m_nDeathLevel = qry->GetInt( "m_nDeathLevel" );

//			qry->Clear();

			GetMessengerFriend( pMover, qry, lpDbOverlappedPlus );
#ifndef __NOLOG
#ifdef __SSVRBANK
			SendItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( nSlot, pMover, qry, qry1, qrylog, lpDbOverlappedPlus );			
#else // __SSVRBANK
			SendItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );
			RemoveItemtoCharacter( pMover, qry, qry1, qrylog, lpDbOverlappedPlus );			
#endif // __SSVRBANK
#endif	// __NOLOG

#ifdef __S0701
			pMover->RemoveItemIK3();
#endif // __S0701
		
#ifdef __S0105_ACCOUNT_CACHE
			bool bResult	= m_DBAccount.insert( map<string, ACCOUNT_CACHE>::value_type( lpDbOverlappedPlus->AccountInfo.szPlayer, AccountCache ) ).second;
#else // __S0105_ACCOUNT_CACHE
#ifdef __MEM_RELEASE1209
			bool bResult	= m_2Mover.insert( map<string, CMover*>::value_type( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover ) ).second;
#else	// __MEM_RELEASE1209
			m_2Mover.SetAt( lpDbOverlappedPlus->AccountInfo.szPlayer, pMover );
#endif	// __MEM_RELEASE1209
#endif // __S0105_ACCOUNT_CACHE

			BEFORESENDDUAL( ar, PACKETTYPE_JOIN, lpDbOverlappedPlus->dpidCache, lpDbOverlappedPlus->dpidUser );

			ar << dwAuthKey;

			PLAY_ACCOUNT playAccount;
			_tcscpy( playAccount.lpszAccount, lpDbOverlappedPlus->AccountInfo.szAccount );
			GetLocalTime( &playAccount.m_stLogin );
#ifdef __BILLING0712
			playAccount.dwBillingClass	= dwBillingClass;
#endif	// __BILLING0712
			
			ar << playAccount;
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
			
#ifdef	__TAG0525
			TAG_ENTRY tags[MAX_TAGS];
			int count = SelectTag( qry, lpDbOverlappedPlus, pMover->m_idPlayer, tags);
			WriteTag(ar, count, tags);	// 쪽지 쓰기 
#endif	// __TAG0525

#ifdef __ADDNEWGUILD
			ar.WriteString( tGuildMember );
#endif // __ADDNEWGUILD

			SEND( ar, &g_DPDBSrvr, lpDbOverlappedPlus->dpid );
		}
#ifdef __ADDNEWGUILD
		g_dpCoreSrvr.SendMemberTime( pMover->m_idPlayer, tGuildMember );
#endif // __ADDNEWGUILD
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}


void CDbManager::SavePlayTime( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	DWORD dwTime;
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount );
	arRead.ReadString( lpDbOverlappedPlus->AccountInfo.szPlayer );
	arRead >> dwTime; // 시각
	dwTime /= 1000;

//	qry->Clear();
	// CHARACTER_STR 'U2','','01','','seghope',10234
	DBQryCharacter( lpDbOverlappedPlus->szQuery, "U2", 0, g_appInfo.dwSys, '\0', lpDbOverlappedPlus->AccountInfo.szPlayer, dwTime );

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s\r\n\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szPlayer );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();

	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __S0105_ACCOUNT_CACHE
void CDbManager::PostSavePlayer( SAVEPLAYERSET SavePlayerSet )
#else // __S0105_ACCOUNT_CACHE
void CDbManager::PostSavePlayer( char* sPlayer )
{
#ifdef __S0105_ACCOUNT_CACHE
	SET_SAVEPLAYER::iterator i;
	
	m_csSavePlayerset.Enter();
	
	i	= m_savePlayerset.find( sPlayer );
	if( i == m_savePlayerset.end() )
		m_savePlayerset.insert( sPlayer );
	
	if( m_savePlayerset.size() == 1 )
		SetEvent( m_hWait );
	
#ifdef __J
	g_MyTrace.Add( CMyTrace::Key( "size" ), FALSE, "spooling... %d", m_savePlayerset.size() );
#endif	// __J
	
	m_csSavePlayerset.Leave();
#else // __S0105_ACCOUNT_CACHE
	SET_STRING::iterator i;
	
	m_csSavePlayerset.Enter();

	i	= m_savePlayerset.find( sPlayer );
	if( i == m_savePlayerset.end() )
		m_savePlayerset.insert( sPlayer );

	if( m_savePlayerset.size() == 1 )
		SetEvent( m_hWait );

#ifdef __J
	g_MyTrace.Add( CMyTrace::Key( "size" ), FALSE, "spooling... %d", m_savePlayerset.size() );
#endif	// __J

	m_csSavePlayerset.Leave();
#endif // __S0105_ACCOUNT_CACHE
}
#endif // __S0105_ACCOUNT_CACHE

void CDbManager::SavePlayer( CQuery *qry, CMover* pMover, char* szQuery )
{
	CMclAutoLock	Lock( pMover->m_AccessLock );

	*szQuery		= '\0';
	char NullStr[2] = "$";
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
		strncat(JobSkill, OneJobSkill, sizeof(OneJobSkill));

		sprintf(OneLicenseSkill, "%d,%d,%d,%d/", pMover->m_aLicenseSkill[i].dwExp, pMover->m_aLicenseSkill[i].dwLevel, pMover->m_aLicenseSkill[i].dwSkill, pMover->m_aLicenseSkill[i].bStop );
		strncat(LicenseSkill, OneLicenseSkill, sizeof(OneLicenseSkill));
	}
	strncat(JobSkill, NullStr, sizeof(NullStr));
	strncat(LicenseSkill, NullStr, sizeof(NullStr));
#else // __11_MONTH_JOB_PRO
	char JobSkill[500] = {0,};
	char LicenseSkill[500] = {0,};
	int i = 0;
for( i = 0 ; i < (MAX_JOB_SKILL + MAX_EXPERT_SKILL) ; i++)
	{
		char OneJobSkill[50] = {0,};
		char OneLicenseSkill[50] = {0,};
		sprintf(OneJobSkill, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
		strncat(JobSkill, OneJobSkill, sizeof(OneJobSkill));

		sprintf(OneLicenseSkill, "%d,%d,%d,%d/", pMover->m_aLicenseSkill[i].dwExp, pMover->m_aLicenseSkill[i].dwLevel, pMover->m_aLicenseSkill[i].dwSkill, pMover->m_aLicenseSkill[i].bStop );
		strncat(LicenseSkill, OneLicenseSkill, sizeof(OneLicenseSkill));
	}
	strncat(JobSkill, NullStr, sizeof(NullStr));
	strncat(LicenseSkill, NullStr, sizeof(NullStr));
#endif // __11_MONTH_JOB_PRO
		
	char JobLv[500] = {0,};
	for( i = 0 ; i < MAX_JOB ; i++)
	{
		char OneJobLv[20] = {0,};
		sprintf(OneJobLv, "%d/", pMover->m_aJobLv[i]);
		strncat(JobLv, OneJobLv, sizeof(OneJobLv));
	}
	strncat(JobLv, NullStr, sizeof(NullStr));

	char QuestCnt[1024]	= { 0, };
	for( i = 0; i < pMover->m_nQuestSize; i++ )
	{
		char sPerQuest[32];
		sprintf( sPerQuest, "%d, %d, %d/",
			pMover->m_aQuest[i].m_wId, pMover->m_aQuest[i].m_nState, pMover->m_aQuest[i].m_wTime );
		strncat( QuestCnt, sPerQuest, sizeof(sPerQuest) );
	}
	strcat( QuestCnt, NullStr );
	char Inven[32768] = {0,};
	char m_apIndex[500] = {0,};
	char sadwObjIndex[512]	= { 0, };
	
	for( int ch = 0; ch < pMover->m_Inventory.m_dwItemMax; ch++ )	// 0-504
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
				strncat(Inven, OneItem, sizeof(OneItem));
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
			strncat(Inven, OneItem, sizeof(OneItem));
#endif // __XCLOAK614
		}
		char Onem_apIndex[10] = {0,};
		sprintf(Onem_apIndex, "%d/", pMover->m_Inventory.m_apIndex[ch]);
		strncat(m_apIndex, Onem_apIndex, sizeof(Onem_apIndex));

		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Inventory.m_apItem[ch].m_dwObjIndex );
		strcat( sadwObjIndex, sPerObjIndex );
	}
	strncat(Inven, NullStr, sizeof(NullStr));
	strncat(m_apIndex, NullStr, sizeof(NullStr));
	strcat( sadwObjIndex, NullStr );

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
				strncat(Bank, OneItem, sizeof(OneItem));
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
				strncat(Bank, OneItem, sizeof(OneItem));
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
			strncat(Bank, OneItem, sizeof(OneItem));
#endif // __XCLOAK614
		}
		char Onem_apIndex[10] = {0,};
		sprintf(Onem_apIndex, "%d/", pMover->m_Bank.m_apIndex[ch]);
		strncat(m_apIndex_Bank, Onem_apIndex, sizeof(Onem_apIndex));
		
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Bank.m_apItem[ch].m_dwObjIndex );
		strcat( sadwObjIndex_Bank, sPerObjIndex );
	}
	strncat(Bank, NullStr, sizeof(NullStr));
	strncat(m_apIndex_Bank, NullStr, sizeof(NullStr));
	strcat( sadwObjIndex_Bank, NullStr );
#endif // __SSVRBANK


	char Equipment[500] = {0,};
	for( i = 0 ; i < MAX_HUMAN_PARTS ; i++)
	{
		char OneEquipment[20] = {0,};
		sprintf(OneEquipment, "%d/", pMover->m_adwEquipment[i]);
		strncat(Equipment, OneEquipment, sizeof(OneEquipment));
	}
	strncat(Equipment, NullStr, sizeof(NullStr));
		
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
			strncat(Card, OneCard, sizeof(OneCard));
		}
		char sPerIndex[16] = {0,};
		sprintf( sPerIndex, "%d/", pMover->m_Card.m_apIndex[ch] );
		strncat( sCardIndex, sPerIndex, sizeof(sPerIndex) );
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Card.m_apItem[ch].m_dwObjIndex );
		strcat( sCardObjIndex, sPerObjIndex );
	}
	strncat(Card, NullStr, sizeof(NullStr));
	strcat( sCardIndex, NullStr );
	strcat( sCardObjIndex, NullStr );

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
			strncat(Cube, OneCube, sizeof(OneCube));
		}
		char sPerIndex[16] = {0,};
		sprintf( sPerIndex, "%d/", pMover->m_Cube.m_apIndex[ch] );
		strncat( sCubeIndex, sPerIndex, sizeof(sPerIndex) );
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", pMover->m_Cube.m_apItem[ch].m_dwObjIndex );
		strcat( sCubeObjIndex, sPerObjIndex );
	}
	strncat(Cube, NullStr, sizeof(NullStr));
	strcat( sCubeIndex, NullStr );
	strcat( sCubeObjIndex, NullStr );
#endif	// __OPTIMIZEMOVERITEM1203
	
	char AppletTaskBar[MAX_APPLETTASKBAR] = { 0, }; 
	char OneAppletTaskBar[MAX_TASKBAR] = { 0, };
	for( ch = 0 ; ch < MAX_SLOT_APPLET ; ch++ )
	{
#ifdef __BUGFIX_SHORTCUTCHAT	
		if( pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut != SHORTCUT_NONE )
#else // __BUGFIX_SHORTCUTCHAT
		if( pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut != SHORTCUT_NONE &&
			pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut != SHORTCUT_CHAT )
#endif // __BUGFIX_SHORTCUTCHAT
		{
			sprintf( OneAppletTaskBar, "%d,%d,%d,%d,%d,%d,%d", ch, 
				pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwId, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwType,
				pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwIndex, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwUserId, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwData );

#ifdef __BUGFIX_SHORTCUTCHAT	
			if( pMover->m_UserTaskBar.m_aSlotApplet[ch].m_dwShortcut == SHORTCUT_CHAT)
				SetStrDBFormat( OneAppletTaskBar, pMover->m_UserTaskBar.m_aSlotApplet[ch].m_szString );
#endif // __BUGFIX_SHORTCUTCHAT	

			strncat( AppletTaskBar, OneAppletTaskBar, sizeof(OneAppletTaskBar));
			strcat( AppletTaskBar, "/" );
		}
	}
	strcat( AppletTaskBar, NullStr );

	char ItemTaskBar[MAX_ITEMTASKBAR] = { 0, };   
	char OneItemTaskBar[MAX_TASKBAR] = { 0, };
	for( ch = 0; ch < MAX_SLOT_ITEM_COUNT; ch++ )
	{
		int j = 0;
	for( j = 0; j < MAX_SLOT_ITEM; j++ )
		{
#ifdef __BUGFIX_SHORTCUTCHAT	
			if( pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut != SHORTCUT_NONE )
#else // __BUGFIX_SHORTCUTCHAT	
			if( pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut != SHORTCUT_NONE &&
				pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut != SHORTCUT_CHAT )
#endif // __BUGFIX_SHORTCUTCHAT	
			{
				sprintf( OneItemTaskBar, "%d,%d,%d,%d,%d,%d,%d,%d", ch, j,
				pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwId, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwType,
				pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwIndex, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwUserId, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwData );

#ifdef __BUGFIX_SHORTCUTCHAT	
				if( pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_dwShortcut == SHORTCUT_CHAT )
					SetStrDBFormat( OneItemTaskBar, pMover->m_UserTaskBar.m_aSlotItem[ch][j].m_szString );
#endif // __BUGFIX_SHORTCUTCHAT	

				strncat( ItemTaskBar, OneItemTaskBar, sizeof(OneItemTaskBar) );
				strcat( ItemTaskBar, "/" );
			}
		}
	}
	strcat( ItemTaskBar, NullStr );
		
	char SkillTaskBar[1024] = { 0, };
	for( ch = 0; ch < MAX_SLOT_QUEUE; ch++ )
	{
		char OneSkillTaskBar[256] = { 0, };
		if( pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
		{
			sprintf( OneSkillTaskBar, "%d,%d,%d,%d,%d,%d,%d/", ch,
			pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwShortcut, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwId, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwType,
			pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwIndex, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwUserId, pMover->m_UserTaskBar.m_aSlotQueue[ch].m_dwData );
			strncat( SkillTaskBar, OneSkillTaskBar, sizeof( OneSkillTaskBar ) );
		}			
	}
	strcat( SkillTaskBar, NullStr );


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
#endif // __S1201_NEW_SM_CODE
		else
		{
			sprintf( OneSMTime, "%d,", pMover->m_dwSMTime[ch] );
		}
		strcat( szSMTime, OneSMTime );
	}
	strcat( szSMTime, NullStr );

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
#ifdef __XINFL1005
		sprintf( OneSkillInfluence, "%d,%d,%d/", pMover->m_SkillState.m_aSkillInfluence[ch].dwSkill, pMover->m_SkillState.m_aSkillInfluence[ch].dwLevel, pMover->m_SkillState.m_aSkillInfluence[ch].tmCount );
#else
		sprintf( OneSkillInfluence, "%d,%d,%d/", pMover->m_SkillState.m_aSkillInfluence[ch].dwSkill, pMover->m_SkillState.m_aSkillInfluence[ch].dwLevel, pMover->m_SkillState.m_aSkillInfluence[ch].nCount );
#endif
		strcat( szSkillInfluence, OneSkillInfluence );
	}
	strcat( szSkillInfluence, NullStr );
#endif // __SSKILLINFLUENCE

	// CHARACTER_STR 'U1','000001','01' ...
	DBQryCharacter( szQuery, "U1", pMover->m_idPlayer, g_appInfo.dwSys,
		"", pMover->m_szName, 0, pMover->m_dwWorldID, 
		pMover->m_dwIndex, pMover->m_vPos.x, pMover->m_vPos.y, pMover->m_vPos.z,
		pMover->m_szCharacterKey, pMover->m_dwSkinSet, pMover->m_dwHairMesh, pMover->m_dwHairColor,
		pMover->m_dwHeadMesh, pMover->GetSex(), pMover->m_vScale.x, pMover->m_dwMotion, pMover->m_fAngle, 
		pMover->m_nHitPoint, pMover->m_nManaPoint, pMover->m_nFatiguePoint, pMover->m_dwRideItemIdx, pMover->m_dwGold,
		pMover->m_nJob, cActMover, pMover->m_nStr, pMover->m_nSta, pMover->m_nDex, pMover->m_nInt,
		pMover->m_nLevel, pMover->m_nExp1, pMover->m_nExp2, JobSkill, LicenseSkill, JobLv, pMover->m_dwExpertLv, pMover->m_idMarkingWorld,
		pMover->m_vMarkingPos.x, pMover->m_vMarkingPos.y, pMover->m_vMarkingPos.z, pMover->m_nRemainGP, pMover->m_nRemainLP, pMover->m_nFlightLv,
		pMover->m_nFxp, pMover->m_nFxp, QuestCnt, 'F', pMover->m_dwMode, pMover->m_idparty,
		pMover->m_nNumKill, pMover->m_idMurderer, pMover->m_nSlaughter, pMover->m_nFame,
		pMover->m_nDeathExp, pMover->m_nDeathLevel, pMover->m_dwFlyTime, pMover->m_Messenger.m_dwMyState,
		0, Card, sCardIndex, sCardObjIndex, Cube, sCubeIndex, sCubeObjIndex, Inven, m_apIndex, Equipment, 
		sadwObjIndex, AppletTaskBar, ItemTaskBar, SkillTaskBar, pMover->m_UserTaskBar.m_nActionPoint, 
#ifdef __SSVRBANK
		Bank[pMover->m_nSlot], m_apIndex_Bank[pMover->m_nSlot], sadwObjIndex_Bank[pMover->m_nSlot], pMover->m_dwGoldBank[pMover->m_nSlot], pMover->m_nFuel
#else // __SSVRBANK
		Bank, m_apIndex_Bank, sadwObjIndex_Bank, pMover->m_dwGoldBank, pMover->m_nFuel
#endif // __SSVRBANK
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
		);	

	if( FALSE == qry->Exec( szQuery ) )
	{
		FILE* f;
		if( ( f = fopen( "..\\error.log","a" ) ) )
			fprintf( f, "%s, %d\r\n\t%s\r\n", __FILE__, __LINE__, szQuery );
		fclose( f );
		return;
	}

	if( SQL_NO_DATA != qry->Fetch() )
	{
		int nError	= qry->GetInt( "fError" );
		if( nError != 1 )
		{
			WriteLog( "%s, %d\t%s, %d", __FILE__, __LINE__, pMover->m_szName, nError );
			return;
		}
	}
	SaveMessengerFriend( qry, pMover, szQuery );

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
			if( FALSE == qry->Exec( szQuery ) )
			{
				FILE* f;
				if( ( f = fopen( "..\\error.log","a" ) ) )
					fprintf( f, "%s, %d\r\n\t%s\r\n", __FILE__, __LINE__, szQuery );
				fclose( f );
				return;
			}
		}
	}
#endif // __SSVRBANK
}

void CDbManager::SaveConcurrentUserNumber( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

//	qry->Clear();
	
	int cbSize;
	int anCount[64];
	ar >> cbSize;
//	memset( (void*)anCount, 0, sizeof(int) * 64 );
	ar.Read( (void*)anCount, sizeof(int) * cbSize );
//	LOG_USER_CNT_STR '00', 0, 0, 0, 0
	sprintf( lpDbOverlappedPlus->szQuery, "LOG_USER_CNT_STR '%02d'", g_appInfo.dwSys );

	char szCount[10];
	int i = 0;
for( i = 0; i < cbSize; i++ )
	{
		sprintf( szCount, ", %d", anCount[i] );
		strcat( lpDbOverlappedPlus->szQuery, szCount );
	}

	qry->Exec( lpDbOverlappedPlus->szQuery );

//	qry->Clear();

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

u_long CDbManager::GetPlayerID( LPCSTR lpszPlayer )
{
	CMclAutoLock	Lock( s_cs );
	m_idPlayer++;
	m_ulong2str.insert( map<u_long, string>::value_type( m_idPlayer, lpszPlayer ) );
	return( m_idPlayer );
}

BOOL CDbManager::OpenPlayerID( void )
{
	// CHARACTER_STR 'S3','',@iserverindex
	CQuery qry;

	if( qry.Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		return FALSE;
	}
	char szQuery[40960];

#ifdef __J1216
	DBQryCompany( szQuery, "S1", g_appInfo.dwSys );

	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}

	u_long idPlayer, idCompany;
	char szCompany[MAX_COMPANY_NAME];
	while( SQL_NO_DATA != qry.Fetch() )
	{
		idCompany	= (u_long)qry.GetInt( "m_idCompany" );
		qry.GetStr( "m_szCompany", szCompany );
		idPlayer	= (u_long)qry.GetInt( "m_leaderid" );
		g_CompanyMng.CreateCompany( idPlayer, szCompany, idCompany );
	}
	int nMax	= qry.GetInt( "maxid" );
	if( nMax < 0 )
		g_CompanyMng.m_id	= 0;
	else
		g_CompanyMng.m_id	= (u_long)nMax;

//	qry.Clear();
#endif	// __J1216

	char szPlayer[36];
	u_long id	=0;
	
	DBQryCharacter( szQuery, "S3", 0, g_appInfo.dwSys );
	
	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}

#ifdef __J1216
	CCompany* pCompany;
#endif	// __J1216

	while( SQL_NO_DATA != qry.Fetch() )
	{
		qry.GetStr( "m_szName", szPlayer );
		id	= qry.GetInt( "m_idPlayer" );
		m_ulong2str.insert( map<u_long, string>::value_type( id, szPlayer ) );
#ifdef __J1216
		idCompany	= qry.GetInt( "m_idCompany" );
		pCompany	= g_CompanyMng.GetCompany( idCompany );
		if( pCompany )
			pCompany->AddMember( id );
#endif	// __J1216
	}
	m_idPlayer	= id;
//	qry.Clear();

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
	
	while( SQL_NO_DATA != qry.Fetch() )
	{
		qry.GetStr( "partyname", szPartyName );
		id	= qry.GetInt( "m_idPlayer" );
		m_2PartyNamePtr.insert( map<u_long, string>::value_type( id, szPartyName ) );
	}
	m_idPlayer	= id;
//	qry.Clear();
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
		"MESSENGER_STR 'D2'");
	
	if( FALSE == qry.Exec( szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
		return FALSE;
	}
	
//	qry.Clear();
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
	
	if( SQL_NO_DATA != qry->Fetch() )
	{
		qry->GetStr( "partyname", szPartyName );
	}
//	qry->Clear();

	return TRUE;
}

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

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::LogItem(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	// 이곳이 Database server의 핸들러 부분이라면, 
	//	ACTION + 캐릭터1 + 캐릭터2 + 장소 + 시드1 + 시드2 + 잔액1 + 잔액2 +
	//	아이템개수1 + 아이템개수2 + ( 아이템고유번호 + 아이템이름 + 개수 )1 + .... + ( 아이템고유번호 + 아이템이름 + 개수 )2 + .....
	char chAction[2];
	char lpszPlayer1[36], lpszPlayer2[36], lpszItemText[36];
	arRead.ReadString(chAction);
	char chswitch = chAction[0];
	arRead.ReadString( lpszPlayer1 );
	arRead.ReadString( lpszPlayer2 );
	DWORD dwWorldID;
	arRead >> dwWorldID;
	
	int iSeed1, iSeed2;
	int iReMainder1, iReMainder2;
	arRead >> iSeed1 >> iSeed2;

	switch( chswitch )
	{
	case 'T':
		{
			arRead >> iReMainder1 >> iReMainder2;
			
			u_long uSize1, uSize2;
			arRead >> uSize1 >> uSize2;
			int i = 0;
for( i = 0; i < uSize1; i++ )
			{
				memset( lpszItemText, 0, sizeof( lpszItemText ) );
				DWORD dwID;
				short nItemNum = 0;
				int	  nAbilityOption = 0;
				int	  nItemResist = 0;
				int	  nResistAbilityOption = 0;
				int   nNegudo = 0;
				arRead >> dwID;
				arRead.ReadString( lpszItemText );
				arRead >> nItemNum;
				arRead >> nAbilityOption;

#ifdef __S0910_NEWITEM_LOG
				arRead >> nItemResist;
				arRead >> nResistAbilityOption;
				arRead >> nNegudo;

				LogItemInfo aLogItem;
				aLogItem.SendName = lpszPlayer1;
				aLogItem.RecvName = lpszPlayer2;
				aLogItem.WorldId = dwWorldID;
				aLogItem.Gold = iReMainder1 + iSeed1;
				aLogItem.Gold2 = iReMainder1 + iSeed1;
				aLogItem.ItemNo = dwID;
				aLogItem.ItemName = lpszItemText;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = nAbilityOption;
				aLogItem.nItemResist = nItemResist;
				aLogItem.nResistAbilityOption = nResistAbilityOption;
				aLogItem.Negudo = nNegudo;
				aLogItem.Gold_1 = iReMainder2;
				aLogItem.Action = chAction;
				DBQryNewItemLog( lpDbOverlappedPlus->szQuery, aLogItem );
#else // __S0910_NEWITEM_LOG
				DBQryLog( lpDbOverlappedPlus->szQuery, "L3", 0,  g_appInfo.dwSys, iReMainder2, 0, 0, 0, 0,
					0, 0, 0, 0, 0, 0, chswitch, dwWorldID, lpszPlayer1, 0.0f, 0.0f, 0.0f, 0, 0,
					lpszPlayer2, iReMainder1 + iSeed1, iReMainder1 + iSeed1, dwID, lpszItemText, 0, nItemNum, nAbilityOption );
#endif // __S0910_NEWITEM_LOG
				
				// 여기에서 DB기록 - lpszPlayer1이 lpszPlayer2에게 준 아이템
				
//				qry->Clear();

				/*
				LOG_STR 'L3', @im_idPlayer,@iserverindex,0,0,0,0,0,
				0,0,0,0,0,0,@iState,
				@idwWorldID,@ikilled_m_szName(m_szName),0,0,0,0,0,
				@im_GetszName,@im_dwGold,@im_nRemainGold,@iItem_UniqueNo,@iItem_Name,@iItem_durability,@iItem_count
				 */



			//	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
				if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
				{
					WriteLog( "%s, %d\t%s, %s", __FILE__, __LINE__, lpszPlayer1, lpszPlayer2 );
					g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
					return;
				}

//				qry->Clear();
			}
			for( i = 0; i < uSize2; i++ )
			{
				memset( lpszItemText, 0, sizeof( lpszItemText ) );
				DWORD dwID;
				short nItemNum = 0;
				int	  nAbilityOption = 0;
				int	  nItemResist = 0;
				int	  nResistAbilityOption = 0;
				int   nNegudo = 0;
				
				arRead >> dwID;
				arRead.ReadString( lpszItemText );
				arRead >> nItemNum;
				arRead >> nAbilityOption;

#ifdef __S0910_NEWITEM_LOG
				arRead >> nItemResist;
				arRead >> nResistAbilityOption;
				arRead >> nNegudo;

				LogItemInfo aLogItem;
				aLogItem.SendName = lpszPlayer2;
				aLogItem.RecvName = lpszPlayer1;
				aLogItem.WorldId = dwWorldID;
				aLogItem.Gold = iReMainder2 + iSeed2;
				aLogItem.Gold2 = iReMainder2 + iSeed2;
				aLogItem.ItemNo = dwID;
				aLogItem.ItemName = lpszItemText;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = nAbilityOption;
				aLogItem.nItemResist = nItemResist;
				aLogItem.nResistAbilityOption = nResistAbilityOption;
				aLogItem.Negudo = nNegudo;
				aLogItem.Gold_1 = iReMainder1;
				aLogItem.Action = chAction;
				DBQryNewItemLog( lpDbOverlappedPlus->szQuery, aLogItem );
#else // __S0910_NEWITEM_LOG
				
//				qry->Clear();
				DBQryLog( lpDbOverlappedPlus->szQuery, "L3", 0,  g_appInfo.dwSys, iReMainder1, 0, 0, 0, 0,
					0, 0, 0, 0, 0, 0, chswitch, dwWorldID, lpszPlayer2, 0.0f, 0.0f, 0.0f, 0, 0,
					lpszPlayer1, iReMainder2 + iSeed2, iReMainder2 + iSeed2, dwID, lpszItemText, 0, nItemNum, nAbilityOption );
#endif // __S0910_NEWITEM_LOG

				if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
				{
					WriteLog( "%s, %d\t%s, %s", __FILE__, __LINE__, lpszPlayer1, lpszPlayer2 );
					g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
					return;
				}

//				qry->Clear();
				// 여기에서 DB기록 - lpszPlayer2이 lpszPlayer1에게 준 아이템
			}
			if( iSeed1 > 0 )
			{
#ifdef __S0910_NEWITEM_LOG
				LogItemInfo aLogItem;
				aLogItem.SendName = lpszPlayer1;
				aLogItem.RecvName = lpszPlayer2;
				aLogItem.WorldId = dwWorldID;
				aLogItem.Gold = iReMainder1 + iSeed1;
				aLogItem.Gold2 = iReMainder1;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = iSeed1;
				aLogItem.Gold_1 = iReMainder2;
				aLogItem.Action = chAction;
				DBQryNewItemLog( lpDbOverlappedPlus->szQuery, aLogItem );
#else // __S0910_NEWITEM_LOG
				DBQryLog( lpDbOverlappedPlus->szQuery, "L3", 0,  g_appInfo.dwSys, iReMainder2, 0, 0, 0, 0,
					0, 0, 0, 0, 0, 0, chswitch, dwWorldID, lpszPlayer1, 0.0f, 0.0f, 0.0f, 0, 0,
					lpszPlayer2, iReMainder1 + iSeed1, iReMainder1, 0, "SEED", 0, iSeed1 );
#endif // __S0910_NEWITEM_LOG

				if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
				{
					WriteLog( "%s, %d\t%s, %s", __FILE__, __LINE__, lpszPlayer1, lpszPlayer2 );
					g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
					return;
				}

//				qry->Clear();
			}
			if( iSeed2 > 0 )
			{
#ifdef __S0910_NEWITEM_LOG
				LogItemInfo aLogItem;
				aLogItem.SendName = lpszPlayer2;
				aLogItem.RecvName = lpszPlayer1;
				aLogItem.WorldId = dwWorldID;
				aLogItem.Gold = iReMainder2 + iSeed2;
				aLogItem.Gold2 = iReMainder2;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = iSeed2;
				aLogItem.Gold_1 = iReMainder1;
				aLogItem.Action = chAction;
				DBQryNewItemLog( lpDbOverlappedPlus->szQuery, aLogItem );
#else // __S0910_NEWITEM_LOG
				DBQryLog( lpDbOverlappedPlus->szQuery, "L3", 0,  g_appInfo.dwSys, iReMainder1, 0, 0, 0, 0,
					0, 0, 0, 0, 0, 0, chswitch, dwWorldID, lpszPlayer2, 0.0f, 0.0f, 0.0f, 0, 0,
					lpszPlayer1, iReMainder2 + iSeed2, iReMainder2, 0, "SEED", 0, iSeed2 );
#endif // __S0910_NEWITEM_LOG

				if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
				{
					WriteLog( "%s, %d\t%s, %s", __FILE__, __LINE__, lpszPlayer1, lpszPlayer2 );
					g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
					return;
				}	
				
//				qry->Clear();
			}
			break;
		}
	default:
		{
			memset( lpszItemText, 0, sizeof( lpszItemText ) );
			DWORD dwID;
			DWORD nItemNum = 0;
			DWORD strong = 0; // 내구도
			int	  nAbilityOption = 0;
			DWORD dwGold_1 = 0;
			int nSlot = 0;
			int nSlot1 = 0;
			int nItemResist = 0;
			int nResistAbilityOption = 0;
			
			arRead >> dwID;
			arRead >> strong;
			arRead.ReadString( lpszItemText );
			arRead >> nItemNum;
			arRead >> nAbilityOption;
			arRead >> dwGold_1;

#ifdef __S0910_NEWITEM_LOG
			arRead >> nSlot;
			arRead >> nSlot1;
			arRead >> nItemResist;
			arRead >> nResistAbilityOption;

			LogItemInfo aLogItem;
			aLogItem.SendName = lpszPlayer1;
			aLogItem.RecvName = lpszPlayer2;
			aLogItem.WorldId = dwWorldID;
			aLogItem.Gold = iSeed1;
			aLogItem.Gold2 = iSeed2;
			aLogItem.ItemNo = dwID;
			aLogItem.ItemName = lpszItemText;
			aLogItem.itemNumber = nItemNum;
			aLogItem.nAbilityOption = nAbilityOption;
			aLogItem.nItemResist = nItemResist;
			aLogItem.nResistAbilityOption = nResistAbilityOption;
			aLogItem.Negudo = strong;
			aLogItem.Gold_1 = dwGold_1;
			aLogItem.nSlot = nSlot;
			aLogItem.nSlot1 = nSlot1;
			aLogItem.Action = chAction;
			DBQryNewItemLog( lpDbOverlappedPlus->szQuery, aLogItem );
#else // __S0910_NEWITEM_LOG

//			qry->Clear();

			DBQryLog( lpDbOverlappedPlus->szQuery, "L3", 0, g_appInfo.dwSys, dwGold_1, 0, 0, 0, 0,
				0, 0, 0, 0, 0, 0, chswitch, dwWorldID, lpszPlayer1, 0.0f, 0.0f, 0.0f, 0, 0,
				lpszPlayer2, iSeed1, iSeed2, dwID, lpszItemText, strong, nItemNum, nAbilityOption );

#endif // __S0910_NEWITEM_LOG

			if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
			{
				WriteLog( "LogItem %s, %d\t%s, %s", __FILE__, __LINE__, lpszPlayer1, lpszPlayer2 );
				if( strlen( lpDbOverlappedPlus->szQuery ) < 4096 )
					WriteLog( " LogItem Qyery => %s", lpDbOverlappedPlus->szQuery );
				g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
			}

//			qry->Clear();
			break;
		}
	}
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::LogPlayDeath(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	char		cPlay[17] = { 0, };					// 캐릭터 아이디
	int			iServer_No;							// 서버 번호
	DWORD		dWorld_No;							// 월드 번호
	D3DXVECTOR3	Pos;								// 좌표
	int			iLevel;								// 레벨
	int			iAttackDmg;							// 최대공격력
	int			iMaxHP;								// 최대 HP
	char		cMurder[17] = { 0, };				// 살인자 (몬스터나 캐릭, 트릭)
	u_long		uidPlayer;


	arRead.ReadString(cPlay);
	iServer_No	= g_appInfo.dwSys;
	arRead >> dWorld_No;
	arRead >> Pos;
	arRead >> iLevel;
	arRead >> iAttackDmg;
	arRead >> iMaxHP;
	arRead.ReadString( cMurder );
	arRead >> uidPlayer;
	
	DBQryLog( lpDbOverlappedPlus->szQuery, "L2", uidPlayer, iServer_No, 0, iLevel, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 'A', dWorld_No, cMurder, Pos.x, Pos.y, Pos.z, iAttackDmg, iMaxHP );

	/// 레벨을 추가해야함
	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%d", __FILE__, __LINE__, uidPlayer );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::LogLevelUp(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	char		cPlay[17] = {0,};					// 캐릭터 아이디
	int			iServer_No;							// 서버 번호
	int			iLevel;								// 캐릭터 레벨
	int			iPlayJob;							// 직업_No
	int			iJobLevel;							// 직업 레벨
	int			iStr;								// 힘
	int			iDex;								// 민첩
	int			iInt;								// 지능
	int			iSta;								// 체력
	int			iGP;								// GP(성장포인트)
	int			iLP;								// LP(교육포인트)
	EXPINTEGER	iExp1;								// Exp(경험치)
	int			iFlightLevel;						// 비행레벨
	char		cAction;							// 행동( 몬스터를 죽여서 렙업을 하여였는지, 퀘스트를 이용하여 렙업을 하였는지를 나타냄
	u_long		uidPlayer;							
	DWORD		dwGold;
	DWORD		dwPlayerTime;	

	iServer_No	= g_appInfo.dwSys;

	arRead >> iExp1;
	arRead >> iFlightLevel;
	arRead >> iLevel;
	arRead >> iPlayJob;
	arRead >> iJobLevel;
	arRead >> iStr;
	arRead >> iDex;
	arRead >> iInt;
	arRead >> iSta;
	arRead >> iGP;
	arRead >> iLP;
	arRead >> dwGold;
	arRead >> dwPlayerTime;
	
	int iAction;
	arRead >> iAction;
	arRead >> uidPlayer;
	switch( iAction )
	{
	case 1:					// 레벨 업
		cAction = 'L';
		break;
	case 2:					// 스탯 업
		cAction = 'S';
		break;
	case 3:					// 잡(직업)레벨 업
		cAction = 'J';
		break;
	case 4:					// 전직
		cAction = 'C';
		break;
	case 5:					// 경험치 렙 5이상 20%단위
		cAction = 'E';
		break;
	case 6:
		cAction = 'D';		// 경험치 다운시 렙따
		break;
	case 7:
		cAction = 'M';		// 경험치 다운
		break;
	case 8:
		cAction = '1';		// 로드라이트
		break;
	case 9:
		cAction = '2';		// 로드스타
		break;
	case 10:
		cAction = '3';		// 누군가가 부활을 해주었따
		break;		
	default:
		{
			WriteLog( "%s, %d\t%c", __FILE__, __LINE__, iAction );
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
	}

	DBQryLog( lpDbOverlappedPlus->szQuery, "L1", uidPlayer, iServer_No, iExp1, iLevel, iPlayJob, iJobLevel, iFlightLevel, iStr, iDex, iInt, iSta, iGP, iLP, cAction, 0, '\0', 0, 0, 0, dwGold, dwPlayerTime );

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%d, %s", __FILE__, __LINE__, uidPlayer, lpDbOverlappedPlus->szQuery );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::LogServerDeath(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int			iServer_No;							// 서버 번호
	SYSTEMTIME	siStart;
		
	iServer_No	= g_appInfo.dwSys;
	arRead.Read( &siStart, sizeof(SYSTEMTIME) );


	CTime tStart( siStart );
	CString strStart = tStart.Format( "%Y%m%d%H%M%S" );

	DBQryLog( lpDbOverlappedPlus->szQuery, "L8", 0, iServer_No, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 'A',
		0, '\0', 0.0f, 0.0f, 0.0f, 0, 0,
		0, 0, 0, 0, '\0', 0, 0,
		0, strStart.GetBuffer( strStart.GetLength() ) );

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::LogUniqueItem(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int			iServer_No;							// 서버 번호
	char		cCrateMan[17] = {0,};				// 생성자
	int			iWorld;								// 월드번호
	D3DXVECTOR3	Pos;								// 좌표
	char		cUniqueName[51] = {0,};				// 아이템 명
	int			cItemAddLevel;						// 아이템 추가레벨
	u_long		uidPlayer;
	

	iServer_No	= g_appInfo.dwSys;
	arRead.ReadString( cCrateMan );
	arRead >> iWorld;
	arRead >> Pos;
	arRead.ReadString( cUniqueName );
	arRead >> cItemAddLevel;
	arRead >> uidPlayer;
	
	DBQryLog( lpDbOverlappedPlus->szQuery, "L4", uidPlayer, iServer_No, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 'A',
		iWorld, '\0', Pos.x, Pos.y, Pos.z, 0, 0, '\0', 0, 0, 0, cUniqueName, 0, 0, cItemAddLevel );

	qry->Exec( lpDbOverlappedPlus->szQuery );

//	qry->Clear();
	g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );

}

void CDbManager::LogQuest(CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus)
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int Action;
	char cName[17] = {0,};
	int iServer_No;
	int nQuest;
	CTime		tQuest	= CTime::GetCurrentTime();	// 날짜
	u_long	uidPlayer;
	
	iServer_No	= g_appInfo.dwSys;
	CString strQuestTime	= tQuest.Format( "%Y%m%d%H%M%S" );

	arRead >> Action;
	arRead.ReadString( cName );
	arRead >> nQuest;
	arRead >> uidPlayer;
	
//	qry->Clear();
	if( Action == 1 ) // 퀘스트 시작
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "L6", uidPlayer, iServer_No, 0, 0, 0, 0, 0, 
			0, 0, 0, 0, 0, 0, 'C', 0, '\0', 0.0f, 0.0f, 0.0f, 0, 0, 0,
			0, 0, 0, '\0', 0, 0, 0, strQuestTime.GetBuffer( strQuestTime.GetLength() ), 0, '\0', nQuest );

		if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}

//		qry->Clear();
	}
	else	// 퀘스트 완료
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "L7", uidPlayer, iServer_No, 0, 0, 0, 0, 0, 
			0, 0, 0, 0, 0, 0, 'A', 0, '\0', 0.0f, 0.0f, 0.0f, 0, 0, 0,
			0, 0, 0, '\0', 0, 0, 0, strQuestTime.GetBuffer( strQuestTime.GetLength() ), 0, '\0', nQuest );

		if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}

//		qry->Clear();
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

//	qry->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __J0315

void CDbManager::LogPkPvp( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int nSendBuf = 0;
	u_long uidPlayer, uLoseidPlayer;
	int iServer_No, iLoseServer_No;
	int nLevel, nLoseLevel;
	int nPoint;
	int nSlaughter, nLoseSlaughter;
	int nFame, nLoseFame;
	int nKillNum, nLoseKillNum;
	char chState;
	D3DXVECTOR3 vPos, vLosePos;

	arRead >> nSendBuf;
	arRead >> nPoint;
	arRead >> chState;
	
	if( nSendBuf == 1 || nSendBuf == 3 )
	{
		arRead >> uLoseidPlayer;
		arRead >> iLoseServer_No;
		arRead >> nLoseLevel;
		arRead >> vLosePos;
		arRead >> nLoseSlaughter;
		arRead >> nLoseFame;
		arRead >> nLoseKillNum;
	}
	
	if( nSendBuf == 2 || nSendBuf == 3 )
	{
		arRead >> uidPlayer;
		arRead >> iServer_No;
		arRead >> nLevel;
		arRead >> vPos;
		arRead >> nSlaughter;
		arRead >> nFame;
		arRead >> nKillNum;
	}

	if( nSendBuf == 3 )
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "LA", uidPlayer, g_appInfo.dwSys, nLoseLevel, nLevel, nPoint, nSlaughter, nKillNum,
			nFame, nLoseSlaughter, nLoseFame, 0, 0, 0, chState, 0, '\0', vPos.x, 0.0f, vPos.z, 0, 0,
			'\0', 0, 0, 0, '\0', 0, 0, 0, 
			'\0', 0, '\0', 0, uLoseidPlayer );
	}
	else
	if( nSendBuf == 1 )
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "LA", 0, g_appInfo.dwSys, nLoseLevel, 0, nPoint, 0, nLoseKillNum,
			0, nLoseSlaughter, nLoseFame, 0, 0, 0, chState, 0, '\0', vLosePos.x, 0.0f, vLosePos.z, 0, 0,
			'\0', 0, 0, 0, '\0', 0, 0, 0, 
			'\0', 0, '\0', 0, uLoseidPlayer );
	}
	else
	{
		DBQryLog( lpDbOverlappedPlus->szQuery, "LA", uidPlayer, g_appInfo.dwSys, 0, nLevel, nPoint, nSlaughter, nKillNum,
			nFame, 0, 0, 0, 0, 0, chState, 0, '\0', vPos.x, 0.0f, vPos.z, 0, 0,
			'\0', 0, 0, 0, '\0', 0, 0, 0, 
			'\0', 0, '\0', 0, uLoseidPlayer );
	}

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, qry );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	qry->Clear();

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __SCHOOL0701
void CDbManager::LogSchool( CQuery* qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	u_long uidPlayer;
	char szName[128];
		
	arRead >> uidPlayer;
	arRead.ReadString( szName );
	
	//LOG_SCHOOL_STR @im_idPlayer = '000001',@iserverindex = '00'
	sprintf( lpDbOverlappedPlus->szQuery, "LOG_SCHOOL_STR @im_idPlayer = '%06d',@iserverindex = '%02d', @im_szName = '%s'", uidPlayer, g_appInfo.dwSys, szName );

	if ( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, qry );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
			
//	qry->Clear();
		
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif // __SCHOOL0701

void CDbManager::SaveSelectPlayer(CMover *pCacheMover, CMover* Mover, LPSTR pStrBuf)
{
	char NullStr[2] = "$";
	char chbuf[500];
	sprintf( pStrBuf, "UPDATE [Character] SET " );

	if( pCacheMover->m_dwIndex != Mover->m_dwIndex )	{
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwIndex = %d, ", Mover->m_dwIndex);
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_vScale.x != Mover->m_vScale.x ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_vScale_x = %f, ", Mover->m_vScale.x);
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_dwMotion != Mover->m_dwMotion ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwMotion = %d, ", Mover->m_dwMotion);
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_vPos != Mover->m_vPos ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_vPos_x = %f, m_vPos_y = %f, m_vPos_z = %f, m_fAngle = %f, ", Mover->m_vPos.x, Mover->m_vPos.y, Mover->m_vPos.z, Mover->m_fAngle );
		strcat( pStrBuf, chbuf );
	}

	if( 0 != strcmp( pCacheMover->m_szCharacterKey, Mover->m_szCharacterKey ) ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_szCharacterKey = '%s', ", Mover->m_szCharacterKey );
		strcat( pStrBuf, chbuf );
	}

/*	if( pCacheMover->m_idPlayer != Mover->m_idPlayer ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_idPlayer = %d, ", Mover->m_idPlayer );
		strcat( pStrBuf, chbuf );
	}
*/	
	if( pCacheMover->m_nHitPoint != Mover->m_nHitPoint ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nHitPoint = %d, ", Mover->m_nHitPoint );
		strcat( pStrBuf, chbuf );
	}	

	if( pCacheMover->m_nManaPoint != Mover->m_nManaPoint ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nManaPoint = %d, ", Mover->m_nManaPoint );
		strcat( pStrBuf, chbuf );
	}		

	if( pCacheMover->m_nFatiguePoint != Mover->m_nFatiguePoint ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nFatiguePoint = %d, ", Mover->m_nFatiguePoint );
		strcat( pStrBuf, chbuf );
	}		
	
	if( pCacheMover->m_dwSkinSet != Mover->m_dwSkinSet ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwSkinSet = %d, ", Mover->m_dwSkinSet );
		strcat( pStrBuf, chbuf );
	}		
	
	if( pCacheMover->m_dwHairMesh != Mover->m_dwHairMesh ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwHairMesh = %d, ", Mover->m_dwHairMesh );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_dwHairColor != Mover->m_dwHairColor ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwHairColor = %d, ", Mover->m_dwHairColor );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_dwHeadMesh != Mover->m_dwHeadMesh ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwHeadMesh = %d, ", Mover->m_dwHeadMesh );
		strcat( pStrBuf, chbuf );
	}
	
	if( pCacheMover->GetSex() != Mover->GetSex() ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwSex = %d, ", Mover->GetSex() );
		strcat( pStrBuf, chbuf );
	}	
	
	if( pCacheMover->m_dwRideItemIdx != Mover->m_dwRideItemIdx ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwRideItemIdx = %d, ", Mover->m_dwRideItemIdx );
		strcat( pStrBuf, chbuf );
	}	
	
	if( pCacheMover->m_dwGold != Mover->m_dwGold ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwGold = %d, ", Mover->m_dwGold );
		strcat( pStrBuf, chbuf );
	}	
	
	if( pCacheMover->m_nJob != Mover->m_nJob ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nJob = %d, ", Mover->m_nJob );
		strcat( pStrBuf, chbuf );
	}	
	
	if( pCacheMover->m_pActMover->m_dwState != Mover->m_pActMover->m_dwState || pCacheMover->m_pActMover->m_dwStateFlag != Mover->m_pActMover->m_dwStateFlag )
	{
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf(chbuf, "m_pActMover = '%d,%d', ", Mover->m_pActMover->m_dwState, Mover->m_pActMover->m_dwStateFlag);
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nStr != Mover->m_nStr ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nStr = %d, ", Mover->m_nStr );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nSta != Mover->m_nSta ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nSta = %d, ", Mover->m_nSta );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nDex != Mover->m_nDex ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nDex = %d, ", Mover->m_nDex );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nInt != Mover->m_nInt ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nInt = %d, ", Mover->m_nInt );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nLevel != Mover->m_nLevel ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nLevel = %d, ", Mover->m_nLevel );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nExp1 != Mover->m_nExp1 ) {
		memset( chbuf, 0, sizeof(chbuf) );
#ifdef __EXPEXPAND1104
		sprintf( chbuf, "m_nExp1 = %I64d, ", Mover->m_nExp1 );
#else	// __EXPEXPAND1104
		sprintf( chbuf, "m_nExp1 = %d, ", Mover->m_nExp1 );
#endif	// __EXPEXPAND1104
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nExp2 != Mover->m_nExp2 ) {
		memset( chbuf, 0, sizeof(chbuf) );
#ifdef __EXPEXPAND1104
		sprintf( chbuf, "m_nExp2 = %I64d, ", Mover->m_nExp2 );
#else	// __EXPEXPAND1104
		sprintf( chbuf, "m_nExp2 = %d, ", Mover->m_nExp2 );
#endif	// __EXPEXPAND1104
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_dwExpertLv != Mover->m_dwExpertLv ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwExpertLv = %d, ", Mover->m_dwExpertLv );
		strcat( pStrBuf, chbuf );
	}
	
	if( pCacheMover->m_idMarkingWorld != Mover->m_idMarkingWorld ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_idMarkingWorld = %d, ", Mover->m_idMarkingWorld );
		strcat( pStrBuf, chbuf );
	}
	
	if( pCacheMover->m_vMarkingPos != Mover->m_vMarkingPos ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_vMarkingPos_x = %f, m_vMarkingPos_y = %f, m_vMarkingPos_z = %f, ", Mover->m_vMarkingPos.x, Mover->m_vMarkingPos.y, Mover->m_vMarkingPos.z );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nRemainGP != Mover->m_nRemainGP ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nRemainGP = %d, ", Mover->m_nRemainGP );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nRemainLP != Mover->m_nRemainLP ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nRemainLP = %d, ", Mover->m_nRemainLP );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nFlightLv != Mover->m_nFlightLv ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nFlightLv = %d, ", Mover->m_nFlightLv );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nFxp != Mover->m_nFxp ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nFxp = %d, ", Mover->m_nFxp );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nTxp != Mover->m_nTxp ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nTxp = %d, ", Mover->m_nTxp );
		strcat( pStrBuf, chbuf );
	}
	if( pCacheMover->m_dwMode != Mover->m_dwMode )  {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_dwMode = %d, ", Mover->m_dwMode );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_idparty != Mover->m_idparty ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_idparty = %d, ", Mover->m_idparty );
		strcat( pStrBuf, chbuf );
	}

	if( pCacheMover->m_nNumKill != Mover->m_nNumKill ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nNumKill = %d, ", Mover->m_nNumKill );
		strcat( pStrBuf, chbuf );
	}
	if( pCacheMover->m_idMurderer != Mover->m_idMurderer ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_idMurderer = %d, ", Mover->m_idMurderer );
		strcat( pStrBuf, chbuf );
	}
	if( pCacheMover->m_nSlaughter != Mover->m_nSlaughter ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nSlaughter = %d, ", Mover->m_nSlaughter );
		strcat( pStrBuf, chbuf );
	}
	if( pCacheMover->m_nFame != Mover->m_nFame ) {
		memset( chbuf, 0, sizeof(chbuf) );
		sprintf( chbuf, "m_nFame = %d, ", Mover->m_nFame );
		strcat( pStrBuf, chbuf );
	}

#ifdef __NEWQUEST
	char QuestCnt[1024]	= { 0, };
	int i = 0;
for( i = 0; i < Mover->m_nQuestSize; i++ )
	{
		char sPerQuest[32];
		sprintf( sPerQuest, "%d, %d, %d/",
			Mover->m_aQuest[i].m_wId, Mover->m_aQuest[i].m_nState, Mover->m_aQuest[i].m_wTime );
		strncat( QuestCnt, sPerQuest, sizeof(sPerQuest) );
	}
	strcat( QuestCnt, NullStr );
#else	// __NEWQUEST
	char QuestCnt[500] = {0,};
	int i = 0;
for( i = 0 ; i < Mover->m_nQuestSize ; i++ )
	{
		char OneQuest[2] = {0,};
		sprintf(OneQuest, "%x,", Mover->m_lpQuestCntArray[i] );
		strncat(QuestCnt, OneQuest, sizeof(OneQuest));
	}
	strncat( QuestCnt, NullStr, sizeof(NullStr));
#endif	// __NEWQUEST

	char JobSkill[500] = {0,};
	for( i = 0 ; i < (MAX_JOB_SKILL + MAX_EXPERT_SKILL) ; i++)
	{
		char OneJobSkill[50] = {0,};
		sprintf(OneJobSkill, "%d,%d,%d/", Mover->m_aJobSkill[i].dwExp, Mover->m_aJobSkill[i].dwLevel, Mover->m_aJobSkill[i].dwSkill);
		strncat(JobSkill, OneJobSkill, sizeof(OneJobSkill));
	}
	strncat(JobSkill, NullStr, sizeof(NullStr));
	
	
	char LicenseSkill[500] = {0,};
	for( i = 0 ; i < (MAX_JOB_SKILL + MAX_EXPERT_SKILL) ; i++)
	{
		char OneLicenseSkill[50] = {0,};
		sprintf(OneLicenseSkill, "%d,%d,%d/", Mover->m_aLicenseSkill[i].dwExp, Mover->m_aLicenseSkill[i].dwLevel, Mover->m_aLicenseSkill[i].dwSkill);
		strncat(LicenseSkill, OneLicenseSkill, sizeof(OneLicenseSkill));
	}
	strncat(LicenseSkill, NullStr, sizeof(NullStr));
	
	char JobLv[500] = {0,};
	for( i = 0 ; i < MAX_JOB ; i++)
	{
		char OneJobLv[20] = {0,};
		sprintf(OneJobLv, "%d/", Mover->m_aJobLv[i]);
		strncat(JobLv, OneJobLv, sizeof(OneJobLv));
	}
	strncat(JobLv, NullStr, sizeof(NullStr));
	
	char m_Gabege[2500] = {0,};
	sprintf( m_Gabege, "m_aJobSkill = '%s', m_aLicenseSkill = '%s', m_aJobLv = '%s', m_lpQuestCntArray = '%s', ", JobSkill, LicenseSkill, JobLv, QuestCnt );
	strcat( pStrBuf, m_Gabege );
}

void CDbManager::GetStrTime( CTime *time, char *strbuf )
{
	char cYear[5] = {0,};
	char cMonth[3] = {0,};
	char cDay[3] = {0,};
	char cHour[3] = {0,};
	char cMin[3] = {0,};
	
	strncpy(cYear, strbuf, 4);
	strncpy(cMonth, strbuf + 4, 2 );
	strncpy(cDay, strbuf + 6, 2 );
	strncpy(cHour, strbuf + 8, 2 );
	strncpy(cMin, strbuf + 10, 2 );

	CTime Timebuf( atoi(cYear), atoi(cMonth), atoi(cDay), atoi(cHour), atoi(cMin), 0 );
	*time = Timebuf;
}

void CDbManager::AddPartyName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long uidPlayer;
	TCHAR	sParty[33];		
	arRead >> uidPlayer;
	arRead.ReadString( sParty );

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

//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::RemoveFriend( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	
	u_long uidPlayer, uidFriend;		
	arRead >> uidPlayer >> uidFriend;

	// 친구 삭제
	/*
	MESSENGER_STR 'D1',@im_idPlayer,@iserverindex,@if_idPlayer
	MESSENGER_STR 'D1','000001','01','000002'
	 */
	sprintf( lpDbOverlappedPlus->szQuery,
		"MESSENGER_STR 'D1','%06d','%02d','%06d'",
		uidPlayer, g_appInfo.dwSys, uidFriend);

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}


void CDbManager::GetMessengerFriend( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	pMover->m_Messenger.Clear();
	
//	qry->Clear();
	// 내가 등록한 아이디 가지고 오기
	sprintf( lpDbOverlappedPlus->szQuery,
		"MESSENGER_STR 'S1','%06d','%02d'",
		pMover->m_idPlayer, g_appInfo.dwSys );
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
//		qry->Clear();
		return;
	}

	while( SQL_NO_DATA != qry->Fetch() )
	{
		u_long uFriendId;
		BYTE nSex;
		LONG nJob;
		DWORD dwState;
		
		uFriendId = qry->GetInt("f_idPlayer");
		nSex = qry->GetInt( "m_dwSex" );
		nJob = qry->GetInt( "m_nJob" );
#ifdef __S1008_BUG_MESSENGER
		dwState = qry->GetInt( "m_dwState" );
		pMover->m_Messenger.AddFriend( uFriendId, nJob, nSex, dwState );
#else // __S1008_BUG_MESSENGER
		pMover->m_Messenger.AddFriend( uFriendId, nJob, nSex );
#endif // __S1008_BUG_MESSENGER
	}

//	qry->Clear();

	// 나를 동록한 아이디 가지고 오기
	sprintf( lpDbOverlappedPlus->szQuery,
		"MESSENGER_STR 'S2','%06d','%02d'",
		pMover->m_idPlayer, g_appInfo.dwSys );
	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
//		qry->Clear();
		return;
	}
	
	while( SQL_NO_DATA != qry->Fetch() )
	{
		u_long uFriendId;
		uFriendId = qry->GetInt("f_idPlayer");
		pMover->m_Messenger.AddDefferntFriend( uFriendId );
	}

//	qry->Clear();
}

void CDbManager::SaveMessengerFriend( CQuery *qry, CMover* pMover, char* szQuery )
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

			if( FALSE == qry->Exec( szQuery ) )
			{
				WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuery );
//				qry->Clear();
				return;
			}

//			qry->Clear();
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
		DBQryCharacter( lpDbOverlappedPlus->szQuery, "S4", pMover->m_idPlayer, g_appInfo.dwSys );

		if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			return;
		}
		
		while( SQL_NO_DATA != qry->Fetch() )
		{
			char OneItem[MAX_PATH];
			int nNo, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption;

			if( GetSendItem( qry, nNo, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption ) == FALSE )
				return;

			if( 0 == strcmp( OneItem, "penya" ) )				// 페냐인지 확인
			{
				// Penya 지급
#ifdef __RESIST_S0910
				if( SendPenya( qry1, lpDbOverlappedPlus->szQuery, pMover, Item_Count, nNo ) == FALSE )
#else // __RESIST_S0910
				if( SendPenya( qry1, lpDbOverlappedPlus->szQuery, pMover, OneItem, m_nAbilityOption, Item_Count ) == FALSE )
#endif // __RESIST_S0910
				{
					WriteLog( "SendItem::SendPenya PlayerName = %s, Item_Count = %d Qry = %s", pMover->m_szName, Item_Count, lpDbOverlappedPlus->szQuery );
					return;
				}

#ifndef __NOLOG
#ifdef __RESIST_S0910
				LogItemInfo aLogItem;
				aLogItem.SendName = pMover->m_szName;
				aLogItem.RecvName = "DB";
				aLogItem.Gold = pMover->m_dwGold - Item_Count;
				aLogItem.Gold2 = pMover->m_dwGold;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = Item_Count;
				aLogItem.Action = "U";
				if( ItemLogQuery( qrylog, "LC", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
					return;
#else // __RESIST_S0910
				char szQuerylog[4096] = { 0, };
				DBQryLog( szQuerylog, "LC", pMover->m_idPlayer, g_appInfo.dwSys, nNo, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'A', 0, '\0',
					0.0f, 0.0f, 0.0f, 0, 0, "\0", 0, 0, 0, OneItem, 0, Item_Count );
				
				if( FALSE == qrylog->Exec( szQuerylog ) )
				{
					WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
					return;
				}
				DBQryLog( szQuerylog, "L3", 0,  g_appInfo.dwSys, 0, 0, 0, 0, 0,
					0, 0, 0, 0, 0, 0, 'U', 0, pMover->m_szName, 0.0f, 0.0f, 0.0f, 0, 0,
					"DB", pMover->m_dwGold - Item_Count, pMover->m_dwGold, 0, "SEED", 0, Item_Count, 0 );

				if( FALSE == qrylog->Exec( szQuerylog ) )
				{
					WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
					return;
				}
#endif // __RESIST_S0910
#endif // __NOLOG

			}
			else	// 아이템 지급
			{
				DWORD dwSerialNumber = SendItem( qry1, lpDbOverlappedPlus->szQuery, nNo, pMover, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption );
				if( dwSerialNumber != 0 )
				{
#ifndef __NOLOG
#ifdef __RESIST_S0910
					LogItemInfo aLogItem;
					aLogItem.SendName = pMover->m_szName;
					aLogItem.RecvName = "DB";
					aLogItem.Gold = pMover->m_dwGold;
					aLogItem.Gold2 = pMover->m_dwGold;
					aLogItem.ItemName = OneItem;
					aLogItem.itemNumber = Item_Count;
					aLogItem.ItemNo = dwSerialNumber;
					aLogItem.nAbilityOption = m_nAbilityOption;
					aLogItem.nItemResist = nItemResist;
					aLogItem.nResistAbilityOption = nResistAbilityOption;
					aLogItem.Action = "U";
					if( ItemLogQuery( qrylog, "LC", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
						return;
#else // __RESIST_S0910
					char szQuerylog[4096] = { 0, };
					DBQryLog( szQuerylog, "LC", pMover->m_idPlayer, g_appInfo.dwSys, nNo, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'A', 0, '\0',
						0.0f, 0.0f, 0.0f, 0, 0, "\0", 0, 0, 0, OneItem, 0, Item_Count );
					
					if( FALSE == qrylog->Exec( szQuerylog ) )
					{
						WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
						return;
					}
					
					DBQryLog( szQuerylog, "L3", 0,  g_appInfo.dwSys, 0, 0, 0, 0, 0,
						0, 0, 0, 0, 0, 0, 'U', 0, pMover->m_szName, 0.0f, 0.0f, 0.0f, 0, 0,
						"DB", pMover->m_dwGold, pMover->m_dwGold, dwSerialNumber, OneItem, 0, Item_Count, m_nAbilityOption );
					
					if( FALSE == qrylog->Exec( szQuerylog ) )
					{
						WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
						return;
					}
#endif // __RESIST_S0910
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

BOOL CDbManager::GetSendItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption )
{
	nNo = pQry->GetInt( "m_nNo" );									// 유니크 넘버
	pQry->GetStr( "Item_Name", pOneItem );							// 이름

	nItem_Count	= pQry->GetInt( "Item_count" );						// 갯수
	nAbilityOption = pQry->GetInt( "m_nAbilityOption" );			// AbilityOption ( + ) Option
#ifdef __RESIST_S0910
	nItemResist = pQry->GetInt( "m_bItemResist" );					// 속성값	
	nResistAbilityOption = pQry->GetInt( "m_nResistAbilityOption" );// 속성에 대한 Option값
#endif // __RESIST_S0910

	if( 0 == strcmp( pOneItem, "NULL") )
	{
		WriteLog( "Send NULL Item_Name : %s", pOneItem );
		return FALSE;
	}

	if( nItem_Count == -100 || nItem_Count == 0 )
		nItem_Count = 1;

	if( nAbilityOption == -100 )
		nAbilityOption = 0;

#ifdef __RESIST_S0910
	if( nItemResist == -100 )
		nItemResist = 0;

	if( nResistAbilityOption == -100 )
		nResistAbilityOption = 0;
#endif // __RESIST_S0910

	return TRUE;
}

#ifdef __RESIST_S0910
BOOL CDbManager::SendPenya( CQuery *pQry, char* szSql, CMover* pMover, int nPenya, int nNo )
#else // __RESIST_S0910
BOOL CDbManager::SendPenya( CQuery *pQry, char* szSql, CMover* pMover, char* szOneItem, int nAbilityOption, int nItem_Count )
#endif // __RESIST_S0910
{
#ifdef __RESIST_S0910
	if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
#else // __RESIST_S0910
	if( SendItemDeleteQuery( pQry, szSql, pMover->m_idPlayer, szOneItem, nAbilityOption, nItem_Count ) == FALSE )
#endif // __RESIST_S0910
		return FALSE;

#ifdef __RESIST_S0910
	ULONGLONG ullSumGold = pMover->m_dwGold + nPenya;
#else // __RESIST_S0910
	ULONGLONG ullSumGold = pMover->m_dwGold + nItem_Count;
#endif // __RESIST_S0910
	DWORD dwError = 0xffffffff;
	if( dwError < ullSumGold )
	{
		pMover->m_dwGold = dwError;
	}
	else
	{
		pMover->m_dwGold = ullSumGold;
	}

	return TRUE;
}

DWORD CDbManager::SendItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption )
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
#ifdef __RESIST_S0910
		if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
#else // __RESIST_S0910
		if( SendItemDeleteQuery( pQry, szSql, pMover->m_idPlayer, szItemName, nAbilityOption, nItemCount ) == FALSE )
#endif // __RESIST_S0910
			return 0;

		dwSerialNumber = xRand();
#ifdef __RESIST_S0910
		if( pMover->AddItem( ITYPE_ITEM, pItemProp->dwID, nItemCount, nAbilityOption, dwSerialNumber, nItemResist, nResistAbilityOption ) == FALSE ) // 실재로 아이템을 넣음
#else // __RESIST_S0910
		if( pMover->AddItem( ITYPE_ITEM, pItemProp->dwID, nItemCount, nAbilityOption, dwSerialNumber ) == FALSE ) // 실재로 아이템을 넣음
#endif // __RESIST_S0910
		{
			WriteLog( "Full IdPlayer = %d, PlayerName = %s, Inventory : %s", pMover->m_idPlayer, pMover->m_szName,  szItemName );
			return 0;
		}
	}
	else
	{
#ifdef __RESIST_S0910
		if( SendItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
#else // __RESIST_S0910
		if( SendItemDeleteQuery( pQry, szSql, pMover->m_idPlayer, szItemName, nAbilityOption, nItemCount ) == FALSE )
#endif // __RESIST_S0910
			return 0;
	
		WriteLog( "Not IdPlayer = %d, PlayerName = %s, Item Prop : %s", pMover->m_idPlayer, pMover->m_szName, szItemName );
	}
	return dwSerialNumber;
}



#ifdef __RESIST_S0910
BOOL CDbManager::SendItemDeleteQuery( CQuery *pQry, char* szSql, int nNo )
#else // __RESIST_S0910
BOOL CDbManager::SendItemDeleteQuery( CQuery *pQry, char* szSql, u_long uidPlayer,	char* szOneItem, int nAbilityOption, int nItem_Count )
#endif // __RESIST_S0910

{
#ifdef __RESIST_S0910
	DBQryCharacter( szSql, "S5", 0, 0, "", "", nNo );
#else // __RESIST_S0910
	DBQryCharacter( szSql, "S5", uidPlayer, g_appInfo.dwSys, szOneItem, "", nAbilityOption, nItem_Count );
#endif // __RESIST_S0910
	
	if( FALSE == pQry->Exec( szSql ) )
	{
#ifdef __RESIST_S0910
		WriteLog( "SendItemDeleteQuery :: nNo = %d", nNo );
#else // __RESIST_S0910
		WriteLog( "SendItemDeleteQuery :: uidPlayer = %d, ItemName = %s", uidPlayer, szOneItem );
#endif // __RESIST_S0910
		return FALSE;
	}
	
	if( SQL_NO_DATA != pQry->Fetch() )
	{
		int nError	= pQry->GetInt( "fError" );
		if( nError == 0 )
		{
			return FALSE;
		}
	}
	return TRUE;
}

#ifdef __RESIST_S0910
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
#endif // __RESIST_S0910

#ifdef __SSVRBANK
void CDbManager::RemoveItemtoCharacter( int nSlot, CMover* pMover, CQuery *qry, CQuery *qry1, CQuery *qrylog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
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
		DBQryCharacter( lpDbOverlappedPlus->szQuery, "S6", pMover->m_idPlayer, g_appInfo.dwSys );
		
		if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
			return;
		}
		
		while( SQL_NO_DATA != qry->Fetch() )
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
#ifdef __RESIST_S0910
				if( RemovePenya( qry1, lpDbOverlappedPlus->szQuery, pMover, Item_Count, nNo, chState, nSlot ) == FALSE )
#else // __RESIST_S0910
				if( RemovePenya( qry1, lpDbOverlappedPlus->szQuery, pMover, OneItem, m_nAbilityOption, Item_Count, chState, nSlot ) == FALSE )
#endif // __RESIST_S0910
				{
					WriteLog( "RemoveItem::RemovePenya PlayerName = %s, Item_Count = %d, State = %c, Qry1 = %s", pMover->m_szName, Item_Count, chState, lpDbOverlappedPlus->szQuery );
					return;
				}
				bIsPenya = TRUE;
			}
			else												// 아이템 삭제
			{
				dwSerialNumber = RemoveItem( qry1, lpDbOverlappedPlus->szQuery, nNo, pMover, OneItem, Item_Count, m_nAbilityOption, nItemResist, nResistAbilityOption, chState, nSlot );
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

#ifdef __RESIST_S0910
			LogItemInfo aLogItem;

			if( chState == 'I' )
				aLogItem.Action = "I";
			else
				aLogItem.Action = "K";

			aLogItem.SendName = pMover->m_szName;
			aLogItem.RecvName = "DB";
			aLogItem.ItemName = OneItem;
			aLogItem.Gold2 = pMover->m_dwGold;
			aLogItem.itemNumber = Item_Count;
			aLogItem.nItemResist = nItemResist;
			aLogItem.nResistAbilityOption = nResistAbilityOption;
			
			if( bIsPenya )
			{
				aLogItem.Gold = pMover->m_dwGold + Item_Count;
			}
			else
			{
				aLogItem.Gold = pMover->m_dwGold;
				aLogItem.ItemNo = dwSerialNumber;
				aLogItem.nAbilityOption = m_nAbilityOption;
			}
			if( ItemLogQuery( qrylog, "LD", aLogItem, pMover->m_idPlayer, nNo, OneItem ) == FALSE )
				return;
#else // __RESIST_S0910
			char szQuerylog[4096] = { 0, };

			char chQuerySate;
			if( chState == 'I' )
				chQuerySate = 'I';
			else
				chQuerySate = 'K';

			DBQryLog( szQuerylog, "LD", pMover->m_idPlayer, g_appInfo.dwSys, nNo, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'A', 0, '\0',
				0.0f, 0.0f, 0.0f, 0, 0, "\0", 0, 0, 0, OneItem, 0, Item_Count );
			
			if( FALSE == qrylog->Exec( szQuerylog ) )
			{
				WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
				return;
			}

			DBQryLog( szQuerylog, "L3", 0,  g_appInfo.dwSys, 0, 0, 0, 0, 0,
				0, 0, 0, 0, 0, 0, chQuerySate, 0, pMover->m_szName, 0.0f, 0.0f, 0.0f, 0, 0,
				"DB", pMover->m_dwGold, pMover->m_dwGold, dwSerialNumber, OneItem, 0, Item_Count, m_nAbilityOption );
			
			if( FALSE == qrylog->Exec( szQuerylog ) )
			{
				WriteLog( "%s, %d\t%s", __FILE__, __LINE__, szQuerylog );
				return;
			}
#endif // __RESIST_S0910
		}
//		else
//		{
//			return;
//		}
//	}
}

BOOL CDbManager::GetRemoveItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption, char &chState )
{
	nNo = pQry->GetInt( "m_nNo" );									// 유니크 넘버
	pQry->GetStr( "Item_Name", pOneItem );							// 이름
	
	nItem_Count	= pQry->GetInt( "Item_count" );						// 갯수
	nAbilityOption = pQry->GetInt( "m_nAbilityOption" );			// AbilityOption ( + ) Option
	chState = pQry->GetChar( "State" );
#ifdef __RESIST_S0910
	nItemResist = pQry->GetInt( "m_bItemResist" );					// 속성값	
	nResistAbilityOption = pQry->GetInt( "m_nResistAbilityOption" );// 속성에 대한 Option값
#endif // __RESIST_S0910
	
	if( 0 == strcmp( pOneItem, "NULL") )
	{
		WriteLog( "Remove NULL Item_Name : %s", pOneItem );
		return FALSE;
	}

	if( chState != 'I' && chState != 'B' )
	{
		WriteLog( "Remove Not Data State : %c", chState );
		return FALSE;
	}
	
	if( nItem_Count == -100 || nItem_Count == 0 )
		nItem_Count = 1;
	
	if( nAbilityOption == -100 )
		nAbilityOption = 0;
	
#ifdef __RESIST_S0910
	if( nItemResist == -100 )
		nItemResist = 0;
	
	if( nResistAbilityOption == -100 )
		nResistAbilityOption = 0;
#endif // __RESIST_S0910

	
	return TRUE;
}

#ifdef __RESIST_S0910
BOOL CDbManager::RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, int nItem_Count, int nNo, char chState, int nSlot )
#else // __RESIST_S0910
BOOL CDbManager::RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, char* szOneItem, int nAbilityOption, int nItem_Count, char chState, int nSlot )
#endif // __RESIST_S0910
{
#ifdef __RESIST_S0910
	if( RemoveItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
#else // __RESIST_S0910
	if( RemoveItemDeleteQuery( pQry, szSql, pMover->m_idPlayer, szOneItem, nAbilityOption, nItem_Count, chState ) == FALSE )
#endif // __RESIST_S0910
		return FALSE;

	if( chState == 'I' )	// Inventory
	{
		DWORD dwBackUpGold = pMover->m_dwGold;
		pMover->m_dwGold	-= nItem_Count;
		if( dwBackUpGold < pMover->m_dwGold )
			pMover->m_dwGold	= dwBackUpGold;
	}
	else					// Bank
	{
#ifdef __SSVRBANK
		DWORD dwBackUpBankGold = pMover->m_dwGoldBank[nSlot];
		pMover->m_dwGoldBank[nSlot] -= nItem_Count;
		
		if( dwBackUpBankGold < pMover->m_dwGoldBank[nSlot] )
			pMover->m_dwGoldBank[nSlot]	= dwBackUpBankGold;
#else // __SSVRBANK
		DWORD dwBackUpBankGold = pMover->m_dwGoldBank;
		pMover->m_dwGoldBank -= nItem_Count;
		
		if( dwBackUpBankGold < pMover->m_dwGoldBank )
			pMover->m_dwGoldBank	= dwBackUpBankGold;
#endif // __SSVRBANK		
	}

	return TRUE;
}

DWORD CDbManager::RemoveItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, char chState, int nSlot )
{
	DWORD dwSerialNumber;
#ifdef __S0604
	BOOL bIndex = TRUE;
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
	
	if( pItemProp )
	{
#ifdef __RESIST_S0910
		if( RemoveItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
#else // __RESIST_S0910
		if( RemoveItemDeleteQuery( pQry, szSql, pMover->m_idPlayer, szItemName, nAbilityOption, nItemCount, chState ) == FALSE )
#endif // __RESIST_S0910
			return 0;

		if( chState == 'I' )
		{
			dwSerialNumber = RemoveItemInventory( pItemProp, pMover, nAbilityOption, nItemResist, nResistAbilityOption );
		}
		else
		{
			dwSerialNumber = RemoveItemBank( pItemProp, pMover, nAbilityOption, nItemResist, nResistAbilityOption, nSlot );
		}
		
		if( dwSerialNumber == 0 )
			return 0;
		else
			return dwSerialNumber;
	}
	else
	{	// Not PropItem		
		return 0;
	}
	return 0;
}

DWORD CDbManager::RemoveItemInventory( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption )
{
	DWORD dwSerialNumber = 0;
#ifdef __RESIST_S0910
	CItemElem *pItemElem = pMover->m_Inventory.GetItem( pItemProp, nAbilityOption, nItemResist, nResistAbilityOption );
#else // __RESIST_S0910
	CItemElem *pItemElem = pMover->m_Inventory.GetItem( pItemProp, nAbilityOption );
#endif // __RESIST_S0910
	
	if( pItemElem != NULL ) // 인벤토리에 아이템이 있음을 검사.
	{
		dwSerialNumber = pItemElem->m_dwSerialNumber;
		if( pMover->m_Inventory.IsEquip( pItemElem->m_dwObjId ) )	// 장비를 착용하고 있는지 검사
		{
			if( pMover->m_Inventory.UnEquip( pItemProp->dwParts ) ) // 장비 해제
			{
				pMover->m_adwEquipment[ pItemProp->dwParts ]	= NULL_ID;
				pMover->m_Inventory.RemoveAt( pItemElem->m_dwObjIndex );
				return dwSerialNumber;
			}
			else
			{	// UnEquip 실패시 
				WriteLog( "Not UnEquip : %s, %s ", pMover->m_szName, pItemProp->szName );
				return 0;
			}
		}
		else
		{	// 장비를 착용하고 잇지 않으므로 삭제
			pMover->m_Inventory.RemoveAt( pItemElem->m_dwObjIndex );
			return dwSerialNumber;
		}
	}
	else
	{
		WriteLog( "Not Inventory : %s, %s ", pMover->m_szName, pItemProp->szName );
		return 99999;
	}
	return 0;
}

DWORD CDbManager::RemoveItemBank( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nSlot )
{
	DWORD dwSerialNumber = 0;
#ifdef __SSVRBANK
#ifdef __RESIST_S0910
	CItemElem *pItemElem = pMover->m_Bank[nSlot].GetItem( pItemProp, nAbilityOption, nItemResist, nResistAbilityOption );
#else // __RESIST_S0910
	CItemElem *pItemElem = pMover->m_Bank[nSlot].GetItem( pItemProp, nAbilityOption );
#endif // __RESIST_S0910

	if( pItemElem != NULL ) // 인벤토리에 아이템이 있음을 검사.
	{
		dwSerialNumber = pItemElem->m_dwSerialNumber;
		pMover->m_Bank[nSlot].RemoveAt( pItemElem->m_dwObjIndex );
		return dwSerialNumber;
	}
#else // __SSVRBANK
	CItemElem *pItemElem = pMover->m_Bank.GetItem( pItemProp, nAbilityOption );
	if( pItemElem != NULL ) // 인벤토리에 아이템이 있음을 검사.
	{
		dwSerialNumber = pItemElem->m_dwSerialNumber;
		pMover->m_Bank.RemoveAt( pItemElem->m_dwObjIndex );
		return dwSerialNumber;
	}
#endif // __SSVRBANK
	else
	{
		WriteLog( "Item Not Bank : %s, %s ", pMover->m_szName, pItemProp->szName );
		return 99999;
	}
	return 0;
}

#ifdef __RESIST_S0910
BOOL CDbManager::RemoveItemDeleteQuery( CQuery *pQry, char* szSql, int nNo )
#else // __RESIST_S0910
BOOL CDbManager::RemoveItemDeleteQuery( CQuery *pQry, char* szSql, u_long uidPlayer, char* szOneItem, int nAbilityOption, int nItem_Count, char chState )
#endif // __RESIST_S0910
{
#ifdef __RESIST_S0910
	DBQryCharacter( szSql, "S7", 0, 0, "", "", nNo );
#else // __RESIST_S0910
	if( chState == 'I' )
		DBQryCharacter( szSql, "S7", uidPlayer, g_appInfo.dwSys, szOneItem, "I", nAbilityOption, nItem_Count );
	else
		DBQryCharacter( szSql, "S7", uidPlayer, g_appInfo.dwSys, szOneItem, "B", nAbilityOption, nItem_Count );
#endif // __RESIST_S0910

	if( FALSE == pQry->Exec( szSql ) )
	{
#ifdef __RESIST_S0910
		WriteLog( "RemoveItemDeleteQuery :: nNo = %d", nNo );
#else // __RESIST_S0910
		WriteLog( "RemoveItemDeleteQuery :: uidPlayer = %d, ItemName = %s, chState = %c", uidPlayer, szOneItem, chState );
#endif // __RESIST_S0910
		return FALSE;
	}

	if( SQL_NO_DATA != pQry->Fetch() )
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
	}
	m_hIOCPPut	= CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// insert log
	ASSERT( m_hIOCPPut );
	for( i = 0; i < MAX_PUTTHREAD_SIZE; i++ )
	{
		m_hThreadPut[i]		= chBEGINTHREADEX( NULL, 0, _PutThread, (LPVOID)this, 0, &dwThreadId ); 
		ASSERT( m_hThreadPut[i] );
		SetThreadPriority( m_hThreadPut[i], THREAD_PRIORITY_BELOW_NORMAL );
	}

	m_hIOCPGuild = CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// 길드용
	m_hThreadGuild = chBEGINTHREADEX( NULL, 0, _GuildThread, (LPVOID)this, 0, &dwThreadId ); 

	m_hCloseSPThread	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hSPThread	= chBEGINTHREADEX( NULL, 0, _SPThread, (LPVOID)this, 0, &dwThreadId ); 
	ASSERT( m_hSPThread );
	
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

#ifdef __SERVERBATTLE0828
	CQuery* pQueryEvent	= new CQuery;
	if( FALSE == pQueryEvent->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 )	/* .masq//: was a hardcoded "character00" DSN + password. NewDbManager.cpp is not in any .vcxproj */ )
	{
		AfxMessageBox( "DSN: character00" );
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQueryLog );
		SAFE_DELETE( pQueryEvent );
		return;
	}
#endif	// __SERVERBATTLE0828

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
#ifdef __SERVERBATTLE0828
			SAFE_DELETE( pQueryEvent );
#endif	// __SERVERBATTLE0828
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

			case SAVE_PLAY_TIME:
				SavePlayTime( pQueryChar, lpDbOverlappedPlus );
				break;
#ifdef __J1216
			case CREATE_COMPANY:
				CreateCompany( pQueryChar, lpDbOverlappedPlus );
				break;
			case DESTROY_COMPANY:
				DestroyCompany( pQueryChar, lpDbOverlappedPlus );
				break;
			case ADD_COMPANY_MEMBER:
				AddCompanyMember( pQueryChar, lpDbOverlappedPlus );
				break;
			case REMOVE_COMPANY_MEMBER:
				RemoveCompanyMember( pQueryChar, lpDbOverlappedPlus );
				break;
#endif	// __J1216


			case REMOVE_FRIEND:
				RemoveFriend( pQueryChar, lpDbOverlappedPlus );
				break;
			case ADD_PARTYNAME:
				AddPartyName( pQueryChar, lpDbOverlappedPlus );
				break;
			case CHANGE_BANKPASS:
				ChangeBankPass( pQueryChar, lpDbOverlappedPlus );
				break;

#ifdef	__TAG0525
			case INSERT_TAG:
				InsertTag( pQueryChar, lpDbOverlappedPlus );
				break;
#endif	// __TAG0525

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
#ifdef __SERVERBATTLE0828
			case JOIN_BATTLESERVER:
				JoinBattleServer( pQueryEvent, lpDbOverlappedPlus );
				break;
#endif	// __SERVERBATTLE0828
			default:
				WriteLog( "%s, %d\t%d", __FILE__, __LINE__, lpDbOverlappedPlus->nQueryMode );
				m_pDbIOData->Free( lpDbOverlappedPlus );
				break;
		} // end of switch 
	} // end of while
}

void CDbManager::UpdateThread( void )
{
	CQuery* pQuery	= new CQuery;
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		WriteLog( "%s, %d", __FILE__, __LINE__ );
		SAFE_DELETE( pQuery );
		return;
	}

	BOOL bReturnValue	= FALSE;
	DWORD dwBytesTransferred	= 0;
	LPDWORD lpCompletionKey		= NULL;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus	= NULL;
	char* szQuery	= new char[40960];
	CMover* pMover	= NULL;
	
	while( true )
	{
		bReturnValue	= GetQueuedCompletionStatus( m_hIOCPUpdate, &dwBytesTransferred, (LPDWORD)&lpCompletionKey, (LPOVERLAPPED*)&lpDbOverlappedPlus, INFINITE );
		if( FALSE == bReturnValue )
		{
			ASSERT( 0 );
		}
		if( dwBytesTransferred == 0 )
		{
			SAFE_DELETE( pQuery );
			SAFE_DELETE_ARRAY( szQuery );
			return;
		}

		SetEvent( m_hWait );

		pMover	= (CMover*)dwBytesTransferred;
		SavePlayer( pQuery, pMover, szQuery );
	}
}

void CDbManager::SPThread( void )
{
	DWORD dwThreadId;
	m_hIOCPUpdate	= CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );	// insert log
	ASSERT( m_hIOCPUpdate );
	int i = 0;
for( i = 0; i < MAX_UPDATETHREAD_SIZE; i++ )
	{
		m_hThreadUpdate[i]		= chBEGINTHREADEX( NULL, 0, _UpdateThread, (LPVOID)this, 0, &dwThreadId ); 
		ASSERT( m_hThreadUpdate[i] );
		SetThreadPriority( m_hThreadUpdate[i], THREAD_PRIORITY_BELOW_NORMAL );
	}

	m_hWait		= CreateEvent( NULL, FALSE, FALSE, NULL );

	DWORD dw;
	CMover* pMover;
	BOOL bFound;
	SET_STRING::iterator i2;
	char sPlayer[36]	= { 0, };

	HANDLE lpHandles[2];
	lpHandles[0]	= m_hCloseSPThread;
	lpHandles[1]	= m_hWait;

	while( 1 )
	{
		dw	= WaitForMultipleObjects( 2, lpHandles, FALSE, INFINITE );
		switch( dw )
		{
			case WAIT_OBJECT_0:
					goto lbl_exit;
			case WAIT_OBJECT_0 + 1:
				{
					CMclAutoLock	Lock( m_csSavePlayerset );
					if( m_savePlayerset.empty() )
						continue;
					i2	= m_savePlayerset.begin();
					m_AddRemoveLock.Enter();
#ifdef __MEM_RELEASE1209
					map<string, CMover*>::iterator it	= m_2Mover.find( i2->data() );
					if( bFound = ( it != m_2Mover.end() ) )
						pMover	= it->second;
#else	// __MEM_RELEASE1209
					bFound	= m_2Mover.Lookup( i2->data(), pMover );
#endif	// __MEM_RELEASE1209
					m_AddRemoveLock.Leave();
					m_savePlayerset.erase( i2 );
					ASSERT( bFound );
					PostQueuedCompletionStatus( m_hIOCPUpdate, (DWORD)pMover, (DWORD)0, NULL );
					g_MyTrace.Add( CMyTrace::Key( "size" ), FALSE, "spooling... %d", m_savePlayerset.size() );
					break;
				}
			default:
				ASSERT( 0 );
				break;
		}
	}

lbl_exit:
	if( NULL != m_hIOCPUpdate )
	{
		m_csSavePlayerset.Enter();	// flush
		for( i2	= m_savePlayerset.begin(); i2 != m_savePlayerset.end(); ++i )
		{
			m_AddRemoveLock.Enter();
#ifdef __MEM_RELEASE1209
			map<string, CMover*>::iterator it	= m_2Mover.find( i2->data() );
			if( bFound = ( it != m_2Mover.end() ) )
				pMover	= it->second;
#else	// __MEM_RELEASE1209
			bFound	= m_2Mover.Lookup( i2->data(), pMover );
#endif	// __MEM_RELEASE1209
			m_AddRemoveLock.Leave();
			ASSERT( bFound );
			PostQueuedCompletionStatus( m_hIOCPUpdate, (DWORD)pMover, (DWORD)0, NULL );
		}
		m_savePlayerset.clear();
		m_csSavePlayerset.Leave();

		int i = 0;
for( i = 0; i < MAX_UPDATETHREAD_SIZE; i++ )
			PostQueuedCompletionStatus( m_hIOCPUpdate, 0, NULL, NULL );
		WaitForMultipleObjects( MAX_UPDATETHREAD_SIZE, m_hThreadUpdate, TRUE, INFINITE );
		CLOSE_HANDLE( m_hIOCPUpdate );
		for( i = 0; i < MAX_UPDATETHREAD_SIZE; i++ )
			CLOSE_HANDLE( m_hThreadUpdate[i] );
	}
}


BOOL CDbManager::IsAbnormalPlayerData( CMover* pMover )
{
	DWORD dwId;
	int nMax	= pMover->m_Inventory.m_dwItemMax;
	int nNumberofIndex	= pMover->m_Inventory.m_dwIndexNum;

	int i = 0;
for( i = 0; i < nMax; i++ )
	{
		dwId	= pMover->m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
		{
			if( pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex != i )
				return TRUE;
		}
	}

	DWORD dwObjIndex;
	for( i = 0; i < nMax; i++ )
	{
		dwObjIndex	= pMover->m_Inventory.m_apItem[i].m_dwObjIndex;
		if( dwObjIndex != NULL_ID )
		{
			if( pMover->m_Inventory.m_apIndex[dwObjIndex] != i )
				return TRUE;
		}
		if( FALSE == pMover->m_Inventory.m_apItem[i].IsEmpty() )
		{
			ItemProp* pItemProp
				= prj.GetItemProp( pMover->m_Inventory.m_apItem[i].m_dwItemId );
			if( !pItemProp	/*It have not property*/
				|| pItemProp->dwItemKind3 == IK3_VIRTUAL/*It is monster's virtual weapon*/ )
				return TRUE;
		}
	}

	DWORD adwEquipment[MAX_HUMAN_PARTS];
	memset( adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );
	for( i = nNumberofIndex; i < nMax; i++ )
	{
		dwId	= pMover->m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
			adwEquipment[i - nNumberofIndex]	= dwId;
	}
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( adwEquipment[i] != pMover->m_adwEquipment[i] )
			return TRUE;
	}

	return FALSE;
}

BOOL CDbManager::NormalizePlayerData( CMover* pMover )
{
	int nMax	= pMover->m_Inventory.m_dwItemMax;
	int nNumberofIndex	= pMover->m_Inventory.m_dwIndexNum;
	DWORD dwId;
	int i = 0;
for( i = 0; i < nMax; i++ )
	{
		dwId	= pMover->m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
		{
			if( pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex != i )
			{

				DWORD dwIndex	= NULL_ID;
				int j = 0;
	for( j = 0; j < nMax; j++ )
				{	
					if( pMover->m_Inventory.m_apItem[j].m_dwObjIndex == i )
					{
						dwIndex	= j;
						break;
					}
				}
				if( dwIndex != NULL_ID )
				{
					pMover->m_Inventory.m_apIndex[i]	= dwIndex;
				}
				else
				{
					if( i >= nNumberofIndex )
					{
						pMover->m_Inventory.m_apIndex[i]	= NULL_ID;
					}
					else
					{
						for( j = 0; j < nMax; j++ )
						{
							if( pMover->m_Inventory.m_apItem[j].m_dwObjIndex == NULL_ID )
							{
								pMover->m_Inventory.m_apItem[j].m_dwObjIndex	= i;
								pMover->m_Inventory.m_apIndex[i]	= j;
								break;
							}
						}
						if( j == nMax ) {
							ASSERT( 0 );
							return FALSE;
						}
					}
				}

			}
		}
	}

	DWORD dwObjIndex;
	for( i = 0; i < nMax; i++ )
	{
		dwObjIndex	= pMover->m_Inventory.m_apItem[i].m_dwObjIndex;
		if( dwObjIndex != NULL_ID )
		{
			if( pMover->m_Inventory.m_apIndex[dwObjIndex] != i )
				pMover->m_Inventory.m_apItem[i].m_dwObjIndex	= NULL_ID;
		}
	}

	DWORD adwEquipment[MAX_HUMAN_PARTS];
	memset( adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );
	for( i = nNumberofIndex; i < nMax; i++ )
	{
		dwId	= pMover->m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
			adwEquipment[i - nNumberofIndex]	= dwId;
	}
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( pMover->m_adwEquipment[i] != adwEquipment[i] )
			pMover->m_adwEquipment[i]	= adwEquipment[i];			
	}
	return TRUE;
}



#ifdef __J1216
void CDbManager::CreateCompany( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idCompany, idPlayer;
	char szCompany[MAX_COMPANY_NAME];
	ar >> idCompany;
	ar.ReadString( szCompany );
	ar >> idPlayer;

	g_CompanyMng.m_AddRemoveLock.Enter();
	if( idCompany != g_CompanyMng.CreateCompany( idPlayer, szCompany, idCompany ) )
	{
		//
	}
	g_CompanyMng.m_AddRemoveLock.Leave();

//	pQuery->Clear();
	DBQryCompany( lpDbOverlappedPlus->szQuery, "A1", g_appInfo.dwSys, idCompany, idPlayer, szCompany );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		// log
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();
	
	m_pDbIOData->Free( lpDbOverlappedPlus );

	CMover* pMover;
	m_AddRemoveLock.Enter();
	ULONG2STRING::iterator i	= m_ulong2str.find( idPlayer );
	if( i != m_ulong2str.end() )
	{
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( i->second.data() );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209
		if( m_2Mover.Lookup( i->second.data(), pMover ) )
		{
#endif	// __MEM_RELEASE1209
			pMover->m_idCompany	= idCompany;
		}
	}
	m_AddRemoveLock.Leave();
}

void CDbManager::DestroyCompany( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idCompany;
	ar >> idCompany;

	// CDbManger, CCompanyMng, CMover
	m_AddRemoveLock.Enter();
	g_CompanyMng.m_AddRemoveLock.Enter();
	CCompany* pCompany	= g_CompanyMng.GetCompany( idCompany );
	if( pCompany )
	{
		CCompanyMember* pMember;
		CMover* pMover;
		for( map<u_long, CCompanyMember*>::iterator i = pCompany->m_mapMemberPtr.begin();
			i != pCompany->m_mapMemberPtr.end(); ++i )
		{
			pMember		= i->second;
			ULONG2STRING::iterator i	= m_ulong2str.find( pMember->m_idPlayer );
			if( i != m_ulong2str.end() )
			{
#ifdef __MEM_RELEASE1209
				map<string, CMover*>::iterator it	= m_2Mover.find( i->second.data() );
				if( it != m_2Mover.end() )
				{
					pMover	= it->second;
#else	// __MEM_RELEASE1209
				if( m_2Mover.Lookup( i->second.data(), pMover ) )
				{
#endif	// __MEM_RELEASE1209
					pMover->m_idCompany	= 0;
				}
			}
		}
		
		if( FALSE == g_CompanyMng.DestroyCompany( idCompany ) )
		{
			//
		}
	}
	g_CompanyMng.m_AddRemoveLock.Leave();
	m_AddRemoveLock.Leave();

//	pQuery->Clear();
	
	DBQryCompany( lpDbOverlappedPlus->szQuery, "D1", g_appInfo.dwSys, idCompany );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::AddCompanyMember( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idCompany, idMember;
	ar >> idCompany >> idMember;

	g_CompanyMng.m_AddRemoveLock.Enter();
	CCompany* pCompany	= g_CompanyMng.GetCompany( idCompany );
	if( pCompany )
	{
		pCompany->AddMember( idMember );
	}
	else
	{
		//
	}
	g_CompanyMng.m_AddRemoveLock.Leave();


//	pQuery->Clear();
	
	DBQryCompany( lpDbOverlappedPlus->szQuery, "A2", g_appInfo.dwSys, idCompany, idMember );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();

	m_pDbIOData->Free( lpDbOverlappedPlus );


	CMover* pMover;
	m_AddRemoveLock.Enter();
	ULONG2STRING::iterator i	= m_ulong2str.find( idMember );
	if( i != m_ulong2str.end() )
	{
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( i->second.data() );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209
		if( m_2Mover.Lookup( i->second.data(), pMover ) )
		{
#endif	// __MEM_RELEASE1209
			pMover->m_idCompany	= idCompany;
		}
	}
	m_AddRemoveLock.Leave();
}

void CDbManager::RemoveCompanyMember( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idCompany, idMember;
	ar >> idCompany >> idMember;

	g_CompanyMng.m_AddRemoveLock.Enter();
	CCompany* pCompany	= g_CompanyMng.GetCompany( idCompany );
	if( pCompany )
	{
		if( FALSE == pCompany->RemoveMember( idMember ) )
		{
			//
		}
	}
	else
	{
		//
	}
	g_CompanyMng.m_AddRemoveLock.Leave();

//	pQuery->Clear();
	
	DBQryCompany( lpDbOverlappedPlus->szQuery, "D2", g_appInfo.dwSys, idMember );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();

	m_pDbIOData->Free( lpDbOverlappedPlus );

	CMover* pMover;
	m_AddRemoveLock.Enter();
	ULONG2STRING::iterator i	= m_ulong2str.find( idMember );
	if( i != m_ulong2str.end() )
	{
#ifdef __MEM_RELEASE1209
		map<string, CMover*>::iterator it	= m_2Mover.find( i->second.data() );
		if( it != m_2Mover.end() )
		{
			pMover	= it->second;
#else	// __MEM_RELEASE1209
		if( m_2Mover.Lookup( i->second.data(), pMover ) )
		{
#endif	// __MEM_RELEASE1209
			pMover->m_idCompany	= 0;
		}
	}
	m_AddRemoveLock.Leave();
}
#endif	// __J1216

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
	ar.Read( info, sizeof(GUILD_MEMBER_INFO)*nSize );
	ar >> idGuild;
	ar.ReadString( szGuild );
//	pQuery->Clear();

	GUILD_QUERYINFO qi1( "A1" );
	qi1.idGuild	= idGuild;
	qi1.pszGuild	= szGuild;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi1 );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	if( SQL_NO_DATA != pQuery->Fetch() )
	{
		int nError	= pQuery->GetInt( "nError" );
		if( nError != 1 )
		{
//			pQuery->Clear();
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
	}
	int i = 0;
for( i = 0; i < nSize; i++ )
	{
		if( info[i].idPlayer != 0 )
		{
//			pQuery->Clear();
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
//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
	GUILDLOG_QUERYINFO qi( "L3" );
	qi.idGuild = idGuild;
	qi.idPlayer = info[0].idPlayer;
	qi.pszState = "S";
	qi.pszGuildBank = szGuild;
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();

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
//				pQueryLog->Clear();
				m_pDbIOData->Free( lpDbOverlappedPlus );
				return;
			}
//			pQueryLog->Clear();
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

//	pQuery->Clear();
	GUILD_QUERYINFO info( "D1" );
	info.idGuild	= idGuild;
	DBQryGuild( lpDbOverlappedPlus->szQuery, info );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
	GUILDLOG_QUERYINFO qi( "L3" );
	qi.idGuild = idGuild;
	qi.idPlayer = idMaster;
	qi.pszState = "E";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();
#endif // __NOLOG

	m_pDbIOData->Free( lpDbOverlappedPlus );
}
	
void CDbManager::AddGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer, idGuild, DoidPlayer;
	ar >> idPlayer >> idGuild >> DoidPlayer;

//	pQuery->Clear();

	GUILD_QUERYINFO qi( "A2" );
	qi.idPlayer	= idPlayer;
	qi.idGuild	= idGuild;
	qi.nLevel		= GUD_ROOKIE;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
	GUILDLOG_QUERYINFO LogQi( "L1" );
	LogQi.idGuild = idGuild;
	LogQi.idPlayer = idPlayer;
	LogQi.idDoPlayer = DoidPlayer;
	LogQi.pszState = "J";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, LogQi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();
#endif // __NOLOG

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::RemoveGuildMember( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer, idGuild, DoidPlayer;
	ar >> idPlayer >> idGuild >> DoidPlayer;
//	pQuery->Clear();

	GUILD_QUERYINFO qi( "D2" );
	qi.idPlayer	= idPlayer;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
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
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();
#endif // __NOLOG
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildMemberLv( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	int nMemberLv;
	ar >> idPlayer >> nMemberLv;
//	pQuery->Clear();

	GUILD_QUERYINFO qi( "U2" );
	qi.idPlayer	= idPlayer;
	qi.nLevel	= nMemberLv;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );

	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __ADDNEWGUILD
void CDbManager::UpdateGuildClass( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	int nClass;
	ar >> idPlayer >> nClass;
//	pQuery->Clear();
	
	GUILD_QUERYINFO qi( "U9" );
	qi.idPlayer	= idPlayer;
	qi.nClass	= nClass;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildNickName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idPlayer;
	char strNickName[MAX_GM_ALIAS] = { 0, };
	ar >> idPlayer;
	ar.ReadString( strNickName );
//	pQuery->Clear();
	
	GUILD_QUERYINFO qi( "UA" );
	qi.idPlayer	= idPlayer;
	qi.pszGuild = strNickName;
	DBQryGuild( lpDbOverlappedPlus->szQuery, qi );
	
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif // __ADDNEWGUILD
/*
void CDbManager::OpenGuildBank(DPID dpid)
{
	// 1. 쿼리객체를 생성후 연결한다.
	CQuery* pQuery	= new CQuery;
	if( pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) == FALSE )
	{
		char s[128];
		sprintf( s, "DB open failed: %s", DSN_NAME_CHARACTER01 );
		AfxMessageBox( s );
		return;
	}
	
	// 2. 쿼리문을 생성후 실행한다.
	char szSql[128];
	sprintf(szSql, "GUILD_BANK_STR 'S1','0','%02d'", g_appInfo.dwSys);
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[128];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		return;
	}

	// 3. 월드 서버에 전송할 패킷을 생성한다.
	BEFORESENDDUAL( ar, PACKETTYPE_GUILD_BANK, DPID_UNKNOWN, DPID_UNKNOWN );


	// 4. 로딩할 길드창고 데이터를 스택에 생성한다.
	CItemContainer<CItemElem>	GuildBank;	// 길드 창고
	int							nGoldGuild; // 길드 Credit
	int							nGuildId	= 0;
	int							nBufsize	= 0;
	int							nCount		= 0;
	u_long						ulOffSet	= ar.GetOffset();
	

	GuildBank.SetItemContainer( ITYPE_ITEM, MAX_GUILDBANK );


	// 5. 쿼리한 결과를 저장한다.
	ar << static_cast<int>(0);
	for ( ;SQL_NO_DATA != pQuery->Fetch(); ++nCount )
	{
		nGuildId		= pQuery->GetInt( "m_idGuild" );
		nGoldGuild		= pQuery->GetInt( "m_nGoldGuild" );
		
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
				Error( "Open::GuildBank : << 프로퍼티 없음. %d, %d", nGuildId, BufItemElem.m_dwItemId );
			}
			else
			{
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
			GuildBank.m_apItem[IndexItem].m_nAbilityOption	= GetIntFromStr( Bank, &CountStr );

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

		ar << nGuildId;
		ar << nGoldGuild;
		GuildBank.Serialize(ar);


		GuildBank.Clear();
	}

	// 패킷 헤더를 설정한다.
	BYTE* pBuf = ar.GetBuffer( &nBufsize );
	pBuf[ulOffSet] = nCount;

	// 패킷을 월드서버에 전송한다.
	SEND( ar, &g_DPDBSrvr, dpid );


	// 쿼리 객체를 삭제한다.
	pQuery->Clear();
	SAFE_DELETE( pQuery );
}
*/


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

	char szSql[128];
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

	while( SQL_NO_DATA != pQuery->Fetch() )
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

//	pQuery->Clear();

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
	while( SQL_NO_DATA != pQuery->Fetch() )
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
//	pQuery->Clear();

#ifdef __GUILDVOTE
	//	 GUILD 투표 전부 가져오기  GUILD_VOTE_STR 'S1',	@iserverindex
	VOTE_QUERYINFO info("S1");
	DBQryVote( szSql, info );	
	if( pQuery->Exec( szSql ) )
	{
		VOTE_INSERTED_INFO info;

		BYTE cbStatus;
		BYTE cbCounts[4];

		while( SQL_NO_DATA != pQuery->Fetch() )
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
//	pQuery->Clear();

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
	while( SQL_NO_DATA != pQuery->Fetch() )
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
//	pQuery->Clear();
	WAR_QUERYINFO wqi2( "S2" );
	DBQryWar( szSql, wqi2 );
	if( FALSE == pQuery->Exec( szSql ) )
	{
		char s[128];
		sprintf( s, "sql error: %s", szSql );
		AfxMessageBox( s );
		return;
	}
	if( SQL_NO_DATA != pQuery->Fetch() )
		g_GuildWarMng.m_id	= pQuery->GetInt( "Max_m_idWar" );
//	pQuery->Clear();
#endif	// __GUILD0712
#endif	// __GUILDWAR
	SAFE_DELETE( pQuery );
}


void CDbManager::UpdateGuildLogo( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();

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
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );

//	pQuery->Clear();
}

void CDbManager::UpdateGuildContribution( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();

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
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
//	pQuery->Clear();

#ifndef __NOLOG
	if( info.dwLv1 != 0 )	
	{
		// 돈을 넣었을경우
//		pQueryLog->Clear();
		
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
//			pQueryLog->Clear();
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
		
//		pQueryLog->Clear();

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
//			pQueryLog->Clear();
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
		
//		pQueryLog->Clear();
	}
	else
	{
		// Pxp를 넣었을 경우
//		pQueryLog->Clear();
		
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
//			pQueryLog->Clear();
			m_pDbIOData->Free( lpDbOverlappedPlus );
			return;
		}
		
//		pQueryLog->Clear();
	}
#endif // __NOLOG

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildNotice( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	char szNotice[MAX_BYTE_NOTICE];
	ar >> idGuild;
	ar.ReadString( szNotice );

	GUILD_QUERYINFO info("U5");
	info.idGuild = idGuild;
	info.pszNotice = szNotice;

	DBQryGuild( lpDbOverlappedPlus->szQuery, info);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );

//	pQuery->Clear();
}

void CDbManager::UpdateGuildAuthority( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	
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
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
	
//	pQuery->Clear();
}

void CDbManager::UpdateGuildPenya( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	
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
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
	
//	pQuery->Clear();
}

void CDbManager::UpdateGuildRealPay( CQuery* pQuery, CQuery* pQueryLog, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	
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
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
	GUILDLOG_QUERYINFO qi( "L2" );
	qi.idGuild = idGuild;
	qi.nGuildGold = dwGold;
	qi.nItem	= dwPay;
	qi.pszState = "P";
	
	DBQryGuildLog( lpDbOverlappedPlus->szQuery, qi );
	if( FALSE == pQueryLog->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();
#endif // __NOLOG

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::UpdateGuildSetName( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idGuild;
	char szName[ MAX_G_NAME ];
	ar >> idGuild;
	ar.ReadString( szName );
	
	GUILD_QUERYINFO info("U8");
	info.idGuild = idGuild;
	info.pszGuild = szName;
	
	DBQryGuild( lpDbOverlappedPlus->szQuery, info );
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
//		pQuery->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
	
//	pQuery->Clear();
	
}

void CDbManager::OpenQueryGuildBank( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr	ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );


//	pQuery->Clear();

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
	for ( ;SQL_NO_DATA != pQuery->Fetch(); ++nCount )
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
//	pQuery->Clear();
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
	
//	pQuery->Clear();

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
//	TRACE (lpDbOverlappedPlus->szQuery);
	if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
	{
	//	char s[256];
	//	sprintf( s, "sql error: %s", lpDbOverlappedPlus->szQuery );
		AfxMessageBox( lpDbOverlappedPlus->szQuery );
		return;
	}
//	pQuery->Clear();

#ifndef __NOLOG
//	pQueryLog->Clear();
	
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
//		pQueryLog->Clear();
		m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}
	
//	pQueryLog->Clear();
#endif // __NOLOG


	m_pDbIOData->Free( lpDbOverlappedPlus );
}

// TODO:try-catch
void CDbManager::AddGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	int i;
	u_long idGuild;
	char szTitle[MAX_BYTE_VOTETITLE];
	char szQuestion[MAX_BYTE_VOTEQUESTION];
	char szSelections[4][MAX_BYTE_VOTESELECT];

	ar >> idGuild;
	ar.ReadString( szTitle );
	ar.ReadString( szQuestion );
	for( i=0; i<4; ++i )
		ar.ReadString( szSelections[i] );

//	VOTE_QUERYINFO info("A1");
//	info.idGuild = idGuild;
//	info.pszTitle = szTitle;
//	info.pszQuestion = szQuestion;
//	info.pszSelections[0] = szSelections[0];
//	info.pszSelections[1] = szSelections[1];
//	info.pszSelections[2] = szSelections[2];
//	info.pszSelections[3] = szSelections[3];
//	DBQryVote( lpDbOverlappedPlus->szQuery, info );  

    sprintf( lpDbOverlappedPlus->szQuery, 
		     "{call GUILD_VOTE_STR('A1', '%02d', '%06d', %d, ?, ?, ?, ?, ?, ?, %d)}",
			 g_appInfo.dwSys, idGuild, 0, 0);

	BOOL bOK[6];
	SQLINTEGER cbLen = SQL_NTS;
	bOK[0] = pQuery->BindParameter( 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTETITLE, 0, szTitle, 0, &cbLen );
	bOK[1] = pQuery->BindParameter( 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTEQUESTION, 0, szQuestion, 0, &cbLen );
	bOK[2] = pQuery->BindParameter( 3, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTESELECT, 0, szSelections[0], 0, &cbLen );
	bOK[3] = pQuery->BindParameter( 4, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTESELECT, 0, szSelections[1], 0, &cbLen );
	bOK[4] = pQuery->BindParameter( 5, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTESELECT, 0, szSelections[2], 0, &cbLen );
	bOK[5] = pQuery->BindParameter( 6, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, MAX_BYTE_VOTESELECT, 0, szSelections[3], 0, &cbLen );
	
	u_long idVote = 0;
	if( bOK[0] && bOK[1] && bOK[2] && bOK[3] && bOK[4] && bOK[5] )
	{
		if( pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
		{
			if( SQL_NO_DATA != pQuery->Fetch() )
			{
				idVote = (u_long)pQuery->GetInt( "m_idVote" );
			}
		}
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
//	pQuery->Clear();
}

// 투표제거 
void CDbManager::RemoveGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idVote;
	ar >> idVote;

	VOTE_QUERYINFO info("D1");
	info.idVote = idVote;

	DBQryVote( lpDbOverlappedPlus->szQuery, info );  
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

// 투표 종료 
void CDbManager::CloseGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	u_long idVote;
	ar >> idVote;

	VOTE_QUERYINFO info("U2");
	info.idVote = idVote;

	DBQryVote( lpDbOverlappedPlus->szQuery, info );  
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
	
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

//투표하기 
void CDbManager::CastGuildVote( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
//	pQuery->Clear();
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
	
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#ifdef __GUILDWAR
void CDbManager::AcptWar( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "ACPT_GUILD_WAR\n" );
	
	u_long idWar, idDecl, idAcpt;

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idDecl >> idAcpt;
	
//	pQuery->Clear();
//	GUILD_WAR_STR 'A1',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild
	WAR_QUERYINFO wqi( "A1" );
	wqi.idGuild	= idDecl;
	wqi.idWar	= idWar;
	wqi.iState	= WF_WARTIME;
	wqi.f_idGuild	= idAcpt;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
//	pQuery->Clear();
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
	
//	pQuery->Clear();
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
//	pQuery->Clear();

#ifndef __NOLOG

//	pQueryLog->Clear();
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
//	pQueryLog->Clear();
	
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
//	pQueryLog->Clear();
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

//	pQuery->Clear();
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
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif // __SL0722

void CDbManager::Surrender( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	TRACE( "SURRENDER\n" );

	u_long idWar, idPlayer, idGuild;

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idPlayer >> idGuild;

//	pQuery->Clear();
// GUILD_WAR_STR 'U1',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild,@im_idPlayer

	WAR_QUERYINFO wqi( "U1" );
	wqi.idGuild	= idGuild;
	wqi.idWar	= idWar;
	wqi.idPlayer	= idPlayer;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::WarDead( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	u_long idWar, idGuild;

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idGuild;
//	pQuery->Clear();
//	GUILD_WAR_STR 'U2',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	WAR_QUERYINFO wqi( "U2" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idGuild;
	
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::WarMasterAbsent( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	u_long idWar, idGuild;

	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	ar >> idWar >> idGuild;
//	pQuery->Clear();
//	GUILD_WAR_STR 'U4',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	WAR_QUERYINFO wqi( "U4" );
	wqi.idWar	= idWar;
	wqi.idGuild	= idGuild;
	DBQryWar( lpDbOverlappedPlus->szQuery, wqi );
	pQuery->Exec( lpDbOverlappedPlus->szQuery );
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __GUILDWAR

#endif	// __NEWGUILD


#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CDbManager::UpdateGuildRanking( CQuery* pQuery, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{//*
	CAr	ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	// 길드 랭크 정보를 받아온다.
	CGuildRank* pGuildRank = CGuildRank::Instance();
	pGuildRank->GetRanking( pQuery, lpDbOverlappedPlus->szQuery );

	
	// 길드 랭크 정보가 Refresh 되었을때..
	// Core서버에게 정보를 보내준다.
	g_DPDBSrvr.SendUpdateGuildRankFinish();

	m_pDbIOData->Free( lpDbOverlappedPlus );
	//*/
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


//#if 0
//BOOL CDbManager::UnEquipAllItems( void )
#ifdef __CONV_SERIAL_NUMBER
BOOL CDbManager::SN( void )
{
	CQuery* pQueryChar	= new CQuery;
	CQuery* pQuery	= new CQuery;

	int nCount	= 0;
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		return FALSE;
	}
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return FALSE;
	}

	char* szSQL	= new char[40960];
	sprintf( szSQL, "SELECT * from INVENTORY_TBL" );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return FALSE;
	}

	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		CMover* pMover	= new CMover;
		int serverindex	= pQueryChar->GetInt( "serverindex" );
		int m_idPlayer	= pQueryChar->GetInt( "m_idPlayer" );

		// m_Inventory
		int CountStr	= 0;
		DWORD IndexItem	= 0;
		char Inven[32768]	= { 0, };

		pQueryChar->GetStr("m_Inventory", Inven);
		int len		= strlen( Inven );
		if( len < 1 || Inven[len-1] != '$' )
		{
			TRACE( "%d\n", pMover->m_idPlayer );
			delete pMover;
			continue;
		}

		while('$' != Inven[CountStr])
		{
			IndexItem = (DWORD)GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_dwItemType = 0;
			pMover->m_Inventory.m_apItem[IndexItem].m_dwObjId = IndexItem;
			pMover->m_Inventory.m_apItem[IndexItem].m_dwItemId = (DWORD)GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_bEquip = GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nTrade = GetIntFromStr(Inven, &CountStr);
			GetStrFromStr(Inven, pMover->m_Inventory.m_apItem[IndexItem].m_szItemText, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nItemNum = GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nRepairNumber		= (BYTE)GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nHitPoint = GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nMaxHitPoint = GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_nMaterial = GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_bStolenGoods = (BYTE)GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].m_dwSerialNumber = (DWORD)GetIntFromStr(Inven, &CountStr);
			pMover->m_Inventory.m_apItem[IndexItem].SetOption( GetIntFromStr( Inven, &CountStr ) );
		}

		// m_apIndex
		CountStr	= 0;
		int itemCount	= 0;
		char m_apIndex[512]		= { 0, };
		pQueryChar->GetStr( "m_apIndex", m_apIndex );
		while( '$' != m_apIndex[CountStr] )
		{
			pMover->m_Inventory.m_apIndex[itemCount]	= (DWORD)GetIntFromStr( m_apIndex, &CountStr );
			itemCount++;
		}

		// m_dwObjIndex
		CountStr	= 0;
		int IndexObjIndex	= 0;
		char ObjIndex[512]	= {0,};
		pQueryChar->GetStr( "m_dwObjIndex", ObjIndex );
		while( '$' != ObjIndex[CountStr] )
		{
			pMover->m_Inventory.m_apItem[IndexObjIndex].m_dwObjIndex	= (DWORD)GetIntFromStr( ObjIndex, &CountStr );
			IndexObjIndex++;
		}

		// m_adwEquipment
		CountStr	= 0;
		int IndexEquipment	= 0;
		char Equipment[500]		= {0,};
		pQueryChar->GetStr( "m_adwEquipment", Equipment );
		while( '$' != Equipment[CountStr] )
		{
			if( IndexEquipment < MAX_HUMAN_PARTS )
				pMover->m_adwEquipment[IndexEquipment]	= (DWORD)GetIntFromStr( Equipment, &CountStr );
			IndexEquipment++;
		}

		/*
		// 2. 이제부터 장착 한 아이템을 다 내려 놓고,
		for( DWORD dwParts	= 0; dwParts < MAX_HUMAN_PARTS; dwParts++ )
		{
			if( pMover->m_Inventory.GetEquip( dwParts ) )
			{
				if( pMover->m_Inventory.UnEquip( dwParts ) == FALSE )
				{
					AfxMessageBox( "2" );
					continue;
				}
				else
				{
					pMover->m_adwEquipment[dwParts]	= NULL_ID;
				}
			}
		}
		*/
		// 2. 이제부터 의미있는 시리얼 넘버를 부여하고,
		int i = 0;
for( i = 0; i < pMover->m_Inventory.m_dwItemMax; i++ )
		{
			CItemElem* pItemElem	= pMover->m_Inventory.GetAtId( i );
			if( pItemElem )
			{
				if( pItemElem->m_dwSerialNumber == 0 )
					pItemElem->m_dwSerialNumber		= xRand();
			}
		}

		// 3. 저장한다.
		char NullStr[2] = "$";
		*Inven	= '\0';
		*m_apIndex	= '\0';
		*ObjIndex	= '\0';
		*Equipment	= '\0';
		for( int ch = 0; ch < pMover->m_Inventory.m_dwItemMax; ch++ )
		{	
			char OneItem[512]	= { 0, };
			if( pMover->m_Inventory.m_apItem[ch].IsEmpty() == FALSE )
			{
				sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
					pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
					pMover->m_Inventory.m_apItem[ch].m_bEquip, 0/*pMover->m_Inventory.m_apItem[ch].m_nTrade*/, pMover->m_Inventory.m_apItem[ch].m_szItemText,
					pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
					pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
					pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
					pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption() );
				strncat(Inven, OneItem, sizeof(OneItem));
			}
			char Onem_apIndex[10] = {0,};
			sprintf(Onem_apIndex, "%d/", pMover->m_Inventory.m_apIndex[ch]);
			strncat(m_apIndex, Onem_apIndex, sizeof(Onem_apIndex));

			char sPerObjIndex[16]	= { 0, };
			sprintf( sPerObjIndex, "%d/", pMover->m_Inventory.m_apItem[ch].m_dwObjIndex );
			strcat( ObjIndex, sPerObjIndex );
		}
		strncat( Inven, NullStr, sizeof(NullStr));
		strncat(m_apIndex, NullStr, sizeof(NullStr));
		strcat( ObjIndex, NullStr );

		for( i = 0 ; i < MAX_HUMAN_PARTS ; i++)
		{
			char OneEquipment[20] = {0,};
			sprintf(OneEquipment, "%d/", pMover->m_adwEquipment[i]);
			strncat(Equipment, OneEquipment, sizeof(OneEquipment));
		}
		strncat(Equipment, NullStr, sizeof(NullStr));

		sprintf( szSQL, "UPDATE INVENTORY_TBL SET m_Inventory = '%s', m_apIndex = '%s', m_dwObjIndex = '%s', m_adwEquipment = '%s' WHERE serverindex = '%02d' AND m_idPlayer = '%06d'",
			Inven, m_apIndex, ObjIndex, Equipment, serverindex, m_idPlayer );
		if( FALSE == pQuery->Exec( szSQL ) )
		{
			AfxMessageBox( "3" );
		}

//		pQuery->Clear();

		if( ( ++nCount % 100 ) == 0 )
		{
			TRACE( "%d completed\n", nCount );
//			g_MyTrace.Add( CMyTrace::Key( "prog" ), TRUE, "%d completed", nCount );
		}

		delete pMover;
	}


//	pQueryChar->Clear();

//	pQueryChar->Clear();
//	pQueryChar->DisConnect();

	SAFE_DELETE_ARRAY( szSQL );
	SAFE_DELETE( pQueryChar );

	AfxMessageBox( "Serial Number Converted" );
	return TRUE;
}
#endif	// __CONV_SERIAL_NUMBER
//#endif	// 0
#ifdef __CONV_SKILL
void CDbManager::ConvSkill( void )
{
	int nStarted	= 0;

	CQuery* pQueryChar	= new CQuery;
	CQuery* pQuery	= new CQuery;

	int nCount	= 0;
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		return;
	}
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return;
	}

	char* szSQL	= new char[40960];
	sprintf( szSQL, "SELECT m_idPlayer, serverindex, m_nJob, m_aJobSkill from CHARACTER_TBL" );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return;
	}

	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		if( (++nStarted % 100) == 0 )
		{
			TRACE( "%d converted\n", nStarted );
		}

		int nJob	= pQueryChar->GetInt( "m_nJob" );
		if( nJob == JOB_VAGRANT )
			continue;

		CMover* pMover	= new CMover;

		// 0. 스킬 초기화
		int i = 0;
for( i = 0; i < MAX_JOB_SKILL + MAX_EXPERT_SKILL; i++ )
		{
			pMover->m_aJobSkill[i].dwSkill	= NULL_ID;
			pMover->m_aJobSkill[i].dwExp	= 0;
			pMover->m_aJobSkill[i].dwLevel	= 1;
			pMover->m_aJobSkill[i].bStop = TRUE;
		}

		pMover->m_idPlayer	= pQueryChar->GetInt( "m_idPlayer" );
		u_long si	= pQueryChar->GetInt( "serverindex" );
		pMover->m_nJob	= nJob;

		// 1. 직업 스킬 로드
		int CountStr	= 0;
		int IndexJobSkill	= 0;
		char JobSkill[512]	= { 0, };
		pQueryChar->GetStr( "m_aJobSkill", JobSkill );
		
		int len		= strlen( JobSkill );
		if( len < 1 || JobSkill[len-1] != '$' )
		{
			TRACE( "%d\n", pMover->m_idPlayer );
			delete pMover;
			continue;
		}

		DWORD dwExp, dwLevel, dwSkill;
		BOOL bStop;
		SKILL	m_aJobSkill[MAX_JOB_SKILL + MAX_EXPERT_SKILL];
		memset( m_aJobSkill, 0, sizeof(SKILL) * ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ) );
		while( '$' != JobSkill[CountStr] )
		{
			dwExp	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			dwLevel	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			dwSkill	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			bStop	= (BOOL)GetIntFromStr( JobSkill, &CountStr );
			ItemProp* pItemProp	= prj.GetSkillProp( dwSkill );
			if( pItemProp )
			{
#ifndef __11_MONTH_JOB_PRO
				if( pItemProp->dwReqDisLV < 41 )
#endif // __11_MONTH_JOB_PRO
				{
					m_aJobSkill[IndexJobSkill].dwExp	= dwExp;
					m_aJobSkill[IndexJobSkill].dwLevel	= dwLevel;
					m_aJobSkill[IndexJobSkill].dwSkill	= dwSkill;
					m_aJobSkill[IndexJobSkill].bStop	= bStop;
					IndexJobSkill++;
				}
#ifndef __11_MONTH_JOB_PRO
				else
				{
					int a	= 0;
				}
#endif // __11_MONTH_JOB_PRO
			}
		}

		memcpy( &pMover->m_aJobSkill[0], &m_aJobSkill[0], sizeof( SKILL ) * 3 ); // 방랑자 스킬 복사

		ItemProp** apSkillProp	= prj.m_aJobSkill[pMover->m_nJob];
		int nJobNum	= prj.m_aJobSkillNum[pMover->m_nJob];
		int k	= 3;
		for( i = 0; i < nJobNum; i++ )
		{
			BOOL bIs = FALSE;
			ItemProp* pSkillProp	= apSkillProp[i];
			int j = 0;
	for( j = 3 ; j < IndexJobSkill && bIs == FALSE; ++j )
			{
				if( pSkillProp->dwID == m_aJobSkill[j].dwSkill )
				{
					// 이미 있는 스킬
					bIs = TRUE;
					memcpy( &pMover->m_aJobSkill[k], &m_aJobSkill[j], sizeof(SKILL) );
					break;
				}
			}

			if( bIs == FALSE )
			{
				pMover->m_aJobSkill[k].dwSkill	= pSkillProp->dwID;
				pMover->m_aJobSkill[k].dwLevel	= 1;
				pMover->m_aJobSkill[k].dwExp	= 0;
				pMover->m_aJobSkill[k].bStop	= TRUE;
			}

			k++;
		}

		// 3. 저장한다.
		*JobSkill	= '\0';
		for( i = 0; i < ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ); i++ )
		{
			char OneJobSkill[64]	= {0,};
			sprintf( OneJobSkill, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
			strcat( JobSkill, OneJobSkill );
		}
		strcat( JobSkill, "$" );

		sprintf( szSQL, 
			"UPDATE CHARACTER_TBL SET m_aJobSkill = '%s' where m_idPlayer = '%06d' AND serverindex = '%02d'",
			JobSkill, pMover->m_idPlayer, si );
		if( FALSE == pQuery->Exec( szSQL ) )
		{
			char lpString[260]	= { 0, };
			sprintf( lpString, "Update Faild, m_idPlayer = %d", pMover->m_idPlayer );
			AfxMessageBox( lpString );
		}
		delete pMover;
	}
	SAFE_DELETE_ARRAY( szSQL );
	SAFE_DELETE( pQueryChar );
}
#endif	// __CONV_SKILL

#ifdef __CONV_SKILL_STOP
void CDbManager::ConvSkillStop( void )
{
	int nStarted	= 0;

	CQuery* pQueryChar	= new CQuery;
	CQuery* pQuery	= new CQuery;

	int nCount	= 0;
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		return;
	}
	if( FALSE == pQuery->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return;
	}

	char* szSQL	= new char[40960];
	sprintf( szSQL, "SELECT m_idPlayer, serverindex, m_aJobSkill from CHARACTER_TBL );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuery );
		return;
	}

	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		if( (++nStarted % 100) == 0 )
		{
			TRACE( "%d converted\n", nStarted );
		}

		CMover* pMover	= new CMover;

		pMover->m_idPlayer	= pQueryChar->GetInt( "m_idPlayer" );
		u_long si	= pQueryChar->GetInt( "serverindex" );

		// 1. 직업 스킬 로드
		int CountStr	= 0;
		int IndexJobSkill	= 0;
		char JobSkill[512]	= { 0, };
		pQueryChar->GetStr( "m_aJobSkill", JobSkill );
		
		int len		= strlen( JobSkill );
		if( len < 1 || JobSkill[len-1] != '$' )
		{
			TRACE( "%d\n", pMover->m_idPlayer );
			delete pMover;
			continue;
		}

		DWORD dwExp, dwLevel, dwSkill;
		while( '$' != JobSkill[CountStr] )
		{
			pMover->m_aJobSkill[IndexJobSkill].dwExp	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			pMover->m_aJobSkill[IndexJobSkill].dwLevel	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			pMover->m_aJobSkill[IndexJobSkill].dwSkill	= (DWORD)GetIntFromStr( JobSkill, &CountStr );
			if( JobSkill[CountStr + 1 ] == '/' )
			{
				int aaa = (DWORD)GetIntFromStr( JobSkill, &CountStr );
			}
			IndexJobSkill++;
			pMover->m_aJobSkill[IndexJobSkill].bStop = TRUE;
		}

		// 2. 라이센스 스킬 로드
/*
		CountStr	= 0;
		int IndexLicenseSkill	= 0;
		char LicenseSkill[500]	= {0,};
		pQueryChar->GetStr( "m_aLicenseSkill", LicenseSkill );
		len		= strlen( LicenseSkill );
		if( len < 1 || LicenseSkill[len-1] != '$' )
		{
			TRACE( "%d\n", pMover->m_idPlayer );
			delete pMover;
			continue;
		}
		
		while( '$' != LicenseSkill[CountStr] )
		{
			pMover->m_aLicenseSkill[IndexLicenseSkill].dwExp	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
			pMover->m_aLicenseSkill[IndexLicenseSkill].dwLevel	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
			pMover->m_aLicenseSkill[IndexLicenseSkill].dwSkill	= (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
			if( LicenseSkill[CountStr + 1 ] == '/' )
			{
				int aaa = (DWORD)GetIntFromStr( LicenseSkill, &CountStr );
			}
			pMover->m_aLicenseSkill[IndexLicenseSkill].bStop	= TRUE;
			IndexLicenseSkill++;
		}
*/
		// 3. 저장한다.
		*JobSkill	= '\0';
		int i = 0;
for( i = 0; i < ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ); i++ )
		{
			char OneJobSkill[64]	= {0,};
			sprintf( OneJobSkill, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
			strcat( JobSkill, OneJobSkill );
		}
		strcat( JobSkill, "$" );
/*
		*LicenseSkill	= '\0';
		for( i = 0; i < ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ); i++ )
		{
			char OneLicenseSkill[64]	= {0,};
			sprintf( OneLicenseSkill, "%d,%d,%d,%d/", pMover->m_aLicenseSkill[i].dwExp, pMover->m_aLicenseSkill[i].dwLevel, pMover->m_aLicenseSkill[i].dwSkill, pMover->m_aLicenseSkill[i].bStop );
			strcat( LicenseSkill, OneLicenseSkill );
		}
		strcat( LicenseSkill, "$" );
*/		

		sprintf( szSQL, 
			"UPDATE CHARACTER_TBL SET m_aJobSkill = '%s' where m_idPlayer = '%06d' AND serverindex = '%02d'",
			JobSkill, pMover->m_idPlayer, si );
		if( FALSE == pQuery->Exec( szSQL ) )
		{
			char lpString[260]	= { 0, };
			sprintf( lpString, "업데이트 실패, m_idPlayer = %d", pMover->m_idPlayer );
			AfxMessageBox( lpString );
		}

//		pQuery->Clear();
		
		delete pMover;
	}

//	pQueryChar->Clear();

	SAFE_DELETE_ARRAY( szSQL );
	SAFE_DELETE( pQueryChar );
}
#endif // __CONV_SKILL_STOP

#ifdef __RECOVER0816
BOOL CDbManager::RecoverCharacter( void )
{
	CQuery* pQueryChar	= new CQuery;
	CQuery* pQuerySave	= new CQuery;

	int nCount	= 0;
	int nStarted	= 0;
	int	nMax	= 0;
	
	AfxMessageBox( "call RecoverCharacter()", MB_OK );
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		AfxMessageBox( "1" );
		return FALSE;
	}

	if( FALSE == pQuerySave->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( "1" );
		return FALSE;
	}

	char* szSQL	= new char[40960];

	HWND hDlg	= CreateDialog( hInst, MAKEINTRESOURCE( IDD_VERIFYPLAYER ),
		hMainWnd, VerifyPlayerDlgProc );
	ShowWindow( hDlg, SW_SHOW );
	HWND hwndPB;

	char lpString[300];
	hwndPB	= GetDlgItem( hDlg, IDC_PROGRESS1 );
	SetDlgItemText( hDlg, IDC_STATIC1, "0 / 0" );
	SetDlgItemText( hDlg, IDC_STATIC, "Init" );
	SendMessage( hwndPB, PBM_SETRANGE, 0, MAKELPARAM( 0, 100 ) ); 

//	pQueryChar->Clear();

	sprintf( szSQL, "SELECT COUNT = COUNT(m_idPlayer) from CHARACTER_TBL" );
	TRACE( "%s\n", szSQL );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		delete[] szSQL;
		return FALSE;
	}

	if( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		nMax	= pQueryChar->GetInt( "count" );
		TRACE( "MAX = %d\n", nMax );
	}
	
	sprintf( lpString, "%d / %d", 0, nMax );
	SetDlgItemText( hDlg, IDC_STATIC1, lpString );
	SetDlgItemText( hDlg, IDC_STATIC, "0 %%" );
	SendMessage( hwndPB, PBM_SETPOS, (WPARAM)0, 0 );

//	pQueryChar->Clear();

	sprintf( szSQL, "SELECT m_idPlayer, m_nLevel FROM CHARACTER_TBL" );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		delete[] szSQL;
		return FALSE;
	}
	
	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		++nStarted;
		TRACE( "%f\n", float( float( (float)nStarted / (float)nMax ) * 100.0f ) );

		sprintf( lpString, "%d / %d", nStarted, nMax );
		SetDlgItemText( hDlg, IDC_STATIC1, lpString );
		sprintf( lpString, "%d %", int( float( (float)nStarted / (float)nMax ) * 100.0f ) );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_SETPOS, (WPARAM)(int( float( (float)nStarted / (float)nMax ) * 100.0f ) ), 0 );

		u_long idPlayer	= (u_long)pQueryChar->GetInt( "m_idPlayer" );
		LONG nLevel	= (LONG)pQueryChar->GetInt( "m_nLevel" );
		long nRemainGP	= 0;

		int i = 0;
for( i = 1; i < nLevel; i++ )
			nRemainGP	+= prj.m_aExpCharacter[i + 1].dwLPPoint;

		int nHitPoint	= ( nLevel * 20 ) + ( 15 * 10 ) + ( 15 * 4 ); 
		int nManaPoint	= ( nLevel * 2 ) + ( 15 * 8 ) + 22;
		int nFatiguePoint	= ( nLevel * 2 ) + ( 15 * 7 ) + ( 15 *2 ) + ( 15 * 4 );
										
//		m_nRemainGP, m_nStr, m_nSta, m_nDex, m_nInt, m_nHitPoint, m_nManaPoint, m_nFatiguePoint,

//		pQuerySave->Clear();
		
		sprintf( szSQL, "UPDATE CHARACTER_TBL SET m_nRemainGP = %d, m_nRemainLP = 0, m_nHitPoint = %d, m_nManaPoint = %d, m_nFatiguePoint = %d, m_nStr = 15, m_nSta = 15, m_nDex = 15, m_nInt = 15 WHERE m_idPlayer = '%06d'"
			, nRemainGP, nHitPoint, nManaPoint, nFatiguePoint, idPlayer );

		TRACE( "%s\n", szSQL );

		if( FALSE == pQuerySave->Exec( szSQL ) )
		{
			SAFE_DELETE( pQueryChar );
			SAFE_DELETE( pQuerySave );
			AfxMessageBox( "2", MB_OK );
			delete[] szSQL;
			return FALSE;
		}
	}
//	pQueryChar->Clear();
//	pQuerySave->Clear();
	SAFE_DELETE( pQueryChar );
	SAFE_DELETE( pQuerySave );
	return TRUE;
}
#endif	// __RECOVER0816

#ifdef __S0707_ITEM_CONV
// 아이템 프로퍼티가 바뀌었을시 사용
BOOL CDbManager::ConvItem( void )
{
	CQuery* pQueryChar	= new CQuery;
	CQuery* pQuerySave	= new CQuery;

	int nCount	= 0;
	int nStarted	= 0;
	DWORD dwMaxConv	= 0;
	
	AfxMessageBox( "Start", MB_OK );
	
	if( FALSE == pQueryChar->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQueryChar );
		AfxMessageBox( "Connect Not Item", MB_OK );
		return FALSE;
	}

	if( FALSE == pQuerySave->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
	{
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( "Connect Not Item", MB_OK );
		return FALSE;
	}

	char* szSQL	= new char[40960];

	HWND hDlg	= CreateDialog( hInst, MAKEINTRESOURCE( IDD_VERIFYPLAYER ),
		hMainWnd, VerifyPlayerDlgProc );
	ShowWindow( hDlg, SW_SHOW );
	HWND hwndPB;

	char lpString[300];
	hwndPB	= GetDlgItem( hDlg, IDC_PROGRESS1 );
	SetDlgItemText( hDlg, IDC_STATIC1, "0 / 0" );
	SetDlgItemText( hDlg, IDC_STATIC, "Init" );
	SendMessage( hwndPB, PBM_SETRANGE, 0, MAKELPARAM( 0, 100 ) ); 

//////////////////////////////////////// Inventory Start ////////////////////////////////////////
//	pQueryChar->Clear();

	sprintf( szSQL, "select count = count(m_idPlayer) from INVENTORY_TBL where serverindex = '%02d'", g_appInfo.dwSys );

	TRACE( szSQL );
	TRACE( "\n" );
	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}

	if( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		dwMaxConv = (DWORD)pQueryChar->GetInt( "count" );
		TRACE( "Inven MAX = %d Data Convert\n", dwMaxConv );
	}
	else
	{
		TRACE( "Inven No Data Convert\n" );
		AfxMessageBox( "Inven No Data Convert", MB_OK );
	}

	SetDlgItemText( hDlg, IDC_STATIC2, "Inventory" );
	sprintf( lpString, "%d / %d", 0, dwMaxConv );
	SetDlgItemText( hDlg, IDC_STATIC1, lpString );
	SetDlgItemText( hDlg, IDC_STATIC, "0 %%" );
	SendMessage( hwndPB, PBM_SETPOS, (WPARAM)0, 0 );

	sprintf( szSQL, "select m_idPlayer, m_Inventory from INVENTORY_TBL where serverindex = '%02d'", g_appInfo.dwSys );

	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}
	
	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		++nStarted;
		TRACE( "Inven converted %f\n", float( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );

		sprintf( lpString, "%d / %d", nStarted, dwMaxConv );
		SetDlgItemText( hDlg, IDC_STATIC1, lpString );
		sprintf( lpString, "%d %", int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_SETPOS, (WPARAM)(int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f )), 0 );

		CMover* pMover	= new CMover;

		pMover->m_idPlayer	= pQueryChar->GetInt( "m_idPlayer" );

//		if( pMover->m_idPlayer == 668 )
//			continue;

		int nOffset	= 0;
		int nId	= 0;
		char sInventory[6000]	= { 0, };
		pQueryChar->GetStr( "m_Inventory", sInventory );

		BOOL f	= FALSE;

		while( '$' != sInventory[nOffset] )
		{
			CItemElem itemElem;
			nId	= GetOneItem( &itemElem, sInventory, &nOffset );
			if( nId == -1 )
			{
				Error( "1 : %d", pMover->m_idPlayer );
				f	= TRUE;
			}
			else
			{
				if( nId >= MAX_INVENTORY + MAX_HUMAN_PARTS)
				{
					Error( "2 : %d", pMover->m_idPlayer );
					f	= TRUE;
				}
				if( itemElem.m_nItemNum > 0 )
				{
					pMover->m_Inventory.m_apItem[nId]	= itemElem;
				}
				else
				{
					Error( "3 : %d", pMover->m_idPlayer );
					f	= TRUE;
				}
			}
		}
		
		if( f )
		{
			char InvenSave[32768]	= { 0, };
			for( int ch = 0; ch < pMover->m_Inventory.m_dwItemMax; ch++ )	// 0-504
			{	
				char OneItem[512]	= { 0, };
				if( pMover->m_Inventory.m_apItem[ch].IsEmpty() == FALSE )
				{
					ItemProp *pProp = prj.GetItemProp( pMover->m_Inventory.m_apItem[ch].m_dwItemId );
					if( pProp )
					{
						if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
								pMover->m_Inventory.m_apItem[ch].m_bEquip, 0, pMover->m_Inventory.m_apItem[ch].m_szItemText,
								pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
								pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
								pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
								pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption(), 
								pMover->m_Inventory.m_apItem[ch].m_bItemResist, pMover->m_Inventory.m_apItem[ch].m_nResistAbilityOption,
								pMover->m_Inventory.m_apItem[ch].m_idGuild );
						}
						else
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								pMover->m_Inventory.m_apItem[ch].m_dwObjId, pMover->m_Inventory.m_apItem[ch].m_dwItemId,
								pMover->m_Inventory.m_apItem[ch].m_bEquip, 0, pMover->m_Inventory.m_apItem[ch].m_szItemText,
								pMover->m_Inventory.m_apItem[ch].m_nItemNum, pMover->m_Inventory.m_apItem[ch].m_nRepairNumber,
								pMover->m_Inventory.m_apItem[ch].m_nHitPoint, pMover->m_Inventory.m_apItem[ch].m_nMaxHitPoint,
								pMover->m_Inventory.m_apItem[ch].m_nMaterial, pMover->m_Inventory.m_apItem[ch].m_bStolenGoods,
								pMover->m_Inventory.m_apItem[ch].m_dwSerialNumber, pMover->m_Inventory.m_apItem[ch].GetOption()
								,pMover->m_Inventory.m_apItem[ch].m_bItemResist, pMover->m_Inventory.m_apItem[ch].m_nResistAbilityOption
								);
						}
						strncat(InvenSave, OneItem, sizeof(OneItem));
					}
					else
					{
						Error( "ConvItem::InventorySave: << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Inventory.m_apItem[ch].m_dwItemId );
						SAFE_DELETE( pQueryChar );
						SAFE_DELETE( pQuerySave );
						AfxMessageBox( "프로퍼티", MB_OK );
						return FALSE;
					}
				}
			}
			strcat( InvenSave, "$" );
			sprintf( szSQL, "UPDATE INVENTORY_TBL SET m_Inventory = '%s' where m_idPlayer = '%06d' and serverindex = '%02d'", InvenSave, pMover->m_idPlayer, g_appInfo.dwSys );

			if( FALSE == pQuerySave->Exec( szSQL ) )
			{
				SAFE_DELETE( pQueryChar );
				SAFE_DELETE( pQuerySave );
				AfxMessageBox( "UPDATE", MB_OK );
				return FALSE;
			}
		}
		delete pMover;
	}

	// bank

	sprintf( szSQL, "select count = count(m_idPlayer) from BANK_TBL where serverindex = '%02d'", g_appInfo.dwSys );
	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}

	if( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		nStarted = 0;
		dwMaxConv = (DWORD)pQueryChar->GetInt( "count" );
		TRACE( "Bank MAX = %d Data Convert\n", dwMaxConv );
	}
	else
	{
		TRACE( "Bank No Data Convert\n" );
		AfxMessageBox( "Bank No Data Convert", MB_OK );
	}

	SetDlgItemText( hDlg, IDC_STATIC2, "Bank" );
	sprintf( lpString, "%d / %d", 0, dwMaxConv );
	SetDlgItemText( hDlg, IDC_STATIC1, lpString );
	SetDlgItemText( hDlg, IDC_STATIC, "0 %%" );
	SendMessage( hwndPB, PBM_SETPOS, (WPARAM)0, 0 );
	
	sprintf( szSQL, "select m_idPlayer, m_Bank from BANK_TBL where serverindex = '%02d'", g_appInfo.dwSys );
	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}
	
	while( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		++nStarted;
		TRACE( "Bank converted %f\n", float( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );

		sprintf( lpString, "%d / %d", nStarted, dwMaxConv );
		SetDlgItemText( hDlg, IDC_STATIC1, lpString );
		sprintf( lpString, "%d %", int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_SETPOS, (WPARAM)(int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f )), 0 );

		CMover* pMover	= new CMover;

		pMover->m_idPlayer	= pQueryChar->GetInt( "m_idPlayer" );
		
		int nOffset	= 0;
		int nId	= 0;
		char Bank[7500]	= { 0, };
		pQueryChar->GetStr( "m_Bank", Bank );

		BOOL f	= FALSE;

		while('$' != Bank[nOffset])
		{
			CItemElem itemElem;
			nId	= GetOneItem( &itemElem, Bank, &nOffset );
			if( nId == -1 )
			{
				Error( "4 : %d", pMover->m_idPlayer );
				f	= TRUE;
			}
			else
			{
				if( nId >= MAX_BANK )
				{
					Error( "5 : %d", pMover->m_idPlayer );
					f	= TRUE;
				}
				if( itemElem.m_nItemNum > 0 )
				{
					pMover->m_Bank.m_apItem[nId]	= itemElem;
				}
				else
				{
					Error( "6 : %d", pMover->m_idPlayer );
					f	= TRUE;
				}
			}
		}
		if( f )
		{
			char BankSave[6000]	= { 0, };
			for( int ch = 0; ch < pMover->m_Bank.m_dwItemMax; ch++ )	// 0-504
			{	
				char OneItem[512]	= { 0, };
				if( pMover->m_Bank.m_apItem[ch].IsEmpty() == FALSE )
				{
					ItemProp *pProp = prj.GetItemProp( pMover->m_Bank.m_apItem[ch].m_dwItemId );
					if( pProp )
					{
						if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
								pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
								pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
								pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
								pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
								pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption(),
								pMover->m_Bank.m_apItem[ch].m_bItemResist, pMover->m_Bank.m_apItem[ch].m_nResistAbilityOption,
								pMover->m_Bank.m_apItem[ch].m_idGuild );
						}
						else
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								pMover->m_Bank.m_apItem[ch].m_dwObjId, pMover->m_Bank.m_apItem[ch].m_dwItemId,
								pMover->m_Bank.m_apItem[ch].m_bEquip, 0, pMover->m_Bank.m_apItem[ch].m_szItemText,
								pMover->m_Bank.m_apItem[ch].m_nItemNum, pMover->m_Bank.m_apItem[ch].m_nRepairNumber,
								pMover->m_Bank.m_apItem[ch].m_nHitPoint, pMover->m_Bank.m_apItem[ch].m_nMaxHitPoint,
								pMover->m_Bank.m_apItem[ch].m_nMaterial, pMover->m_Bank.m_apItem[ch].m_bStolenGoods,
								pMover->m_Bank.m_apItem[ch].m_dwSerialNumber, pMover->m_Bank.m_apItem[ch].GetOption()
								, pMover->m_Bank.m_apItem[ch].m_bItemResist, pMover->m_Bank.m_apItem[ch].m_nResistAbilityOption
								);
						}
						strncat(BankSave, OneItem, sizeof(OneItem));
					}
					else
					{
						Error( "ConvItem::BankSave: << 프로퍼티 없음. %s -> %d", pMover->m_szName, pMover->m_Bank.m_apItem[ch].m_dwItemId );
						SAFE_DELETE( pQueryChar );
						SAFE_DELETE( pQuerySave );
						AfxMessageBox( "프로퍼티", MB_OK );
						return FALSE;
					}
				}
			}
			strcat(BankSave, "$" );
			
			sprintf( szSQL, "UPDATE BANK_TBL SET m_Bank = '%s' where m_idPlayer = '%06d' and serverindex = '%02d'", BankSave, pMover->m_idPlayer, g_appInfo.dwSys );
		
			if( FALSE == pQuerySave->Exec( szSQL ) )
			{
				SAFE_DELETE( pQueryChar );
				SAFE_DELETE( pQuerySave );
				AfxMessageBox( "UPDATE", MB_OK );
				return FALSE;
			}
		}
		delete pMover;
	}

	// guild bank

	sprintf( szSQL, "select count = count(m_idGuild) from GUILD_BANK_TBL where serverindex = '%02d'", g_appInfo.dwSys );

	TRACE( szSQL );
	TRACE( "\n" );
	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}

	if( SQL_NO_DATA != pQueryChar->Fetch() )
	{
		nStarted = 0;
		dwMaxConv = (DWORD)pQueryChar->GetInt( "count" );
		TRACE( "GuildBank MAX = %d Data Convert\n", dwMaxConv );
	}
	else
	{
		TRACE( "GuildBank No Data Convert\n" );
		AfxMessageBox( "GuildBank No Data Convert", MB_OK );
	}

	SetDlgItemText( hDlg, IDC_STATIC2, "GuildBank" );
	sprintf( lpString, "%d / %d", 0, dwMaxConv );
	SetDlgItemText( hDlg, IDC_STATIC1, lpString );
	SetDlgItemText( hDlg, IDC_STATIC, "0 %%" );
	SendMessage( hwndPB, PBM_SETPOS, (WPARAM)0, 0 );

	sprintf( szSQL, "select m_idGuild, m_GuildBank from GUILD_BANK_TBL where serverindex = '%02d'", g_appInfo.dwSys );

	TRACE( szSQL );
	TRACE( "\n" );
	if( FALSE == pQueryChar->Exec( szSQL ) )
	{
		SAFE_DELETE( pQueryChar );
		SAFE_DELETE( pQuerySave );
		AfxMessageBox( szSQL, MB_OK );
		return FALSE;
	}

	for ( ;SQL_NO_DATA != pQueryChar->Fetch(); ++nCount )
	{
		++nStarted;
		TRACE( "GuildBank converted %f\n", float( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );

		sprintf( lpString, "%d / %d", nStarted, dwMaxConv );
		SetDlgItemText( hDlg, IDC_STATIC1, lpString );
		sprintf( lpString, "%d %", int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f ) );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_SETPOS, (WPARAM)(int( float( (float)nStarted / (float)dwMaxConv ) * 100.0f )), 0 );
		

		CItemContainer<CItemElem>	GuildBank;	// 길드 창고
		int							nGuildId	= 0;
		
		GuildBank.SetItemContainer( ITYPE_ITEM, MAX_GUILDBANK );
		
		nGuildId		= pQueryChar->GetInt( "m_idGuild" );
		
		int nOffset	= 0;
		int	nId	= 0;
		char Bank[7500]	= { 0, };
		pQueryChar->GetStr( "m_GuildBank", Bank );
		
		BOOL f	= FALSE;

		while( '$' != Bank[nOffset] )
		{
			CItemElem itemElem;
			nId	= GetOneItem( &itemElem, Bank, &nOffset );
			if( nId == -1 )
			{
				Error( "7 : %d", nGuildId );
				f	= TRUE;
			}
			else
			{
				if( nId >= MAX_GUILDBANK )
				{
					Error( "8 : %d", nGuildId );
					f	= TRUE;
				}
				else
				{
					if( itemElem.m_nItemNum > 0 )
					{
						GuildBank.m_apItem[nId] = itemElem;
					}
					else
					{
						Error( "9 : %d", nGuildId );
						f	= TRUE;
					}
				}
			}
		}

		if( f )
		{
			char BankSave[6000]	= { 0, };
			for( int ch = 0; ch < GuildBank.m_dwItemMax; ch++ )	// 0-504
			{	
				char OneItem[512]	= { 0, };
				if( GuildBank.m_apItem[ch].IsEmpty() == FALSE )
				{
					ItemProp *pProp = prj.GetItemProp( GuildBank.m_apItem[ch].m_dwItemId );
					if( pProp )
					{
						if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								GuildBank.m_apItem[ch].m_dwObjId, GuildBank.m_apItem[ch].m_dwItemId,
								GuildBank.m_apItem[ch].m_bEquip, 0, GuildBank.m_apItem[ch].m_szItemText,
								GuildBank.m_apItem[ch].m_nItemNum, GuildBank.m_apItem[ch].m_nRepairNumber,
								GuildBank.m_apItem[ch].m_nHitPoint, GuildBank.m_apItem[ch].m_nMaxHitPoint,
								GuildBank.m_apItem[ch].m_nMaterial, GuildBank.m_apItem[ch].m_bStolenGoods,
								GuildBank.m_apItem[ch].m_dwSerialNumber, GuildBank.m_apItem[ch].GetOption(),
								GuildBank.m_apItem[ch].m_bItemResist, GuildBank.m_apItem[ch].m_nResistAbilityOption,
								GuildBank.m_apItem[ch].m_idGuild );
						}
						else
						{
							sprintf(OneItem, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d/",
								GuildBank.m_apItem[ch].m_dwObjId, GuildBank.m_apItem[ch].m_dwItemId,
								GuildBank.m_apItem[ch].m_bEquip, 0, GuildBank.m_apItem[ch].m_szItemText,
								GuildBank.m_apItem[ch].m_nItemNum, GuildBank.m_apItem[ch].m_nRepairNumber,
								GuildBank.m_apItem[ch].m_nHitPoint, GuildBank.m_apItem[ch].m_nMaxHitPoint,
								GuildBank.m_apItem[ch].m_nMaterial, GuildBank.m_apItem[ch].m_bStolenGoods,
								GuildBank.m_apItem[ch].m_dwSerialNumber, GuildBank.m_apItem[ch].GetOption()
								, GuildBank.m_apItem[ch].m_bItemResist, GuildBank.m_apItem[ch].m_nResistAbilityOption
								);
						}
						strncat(BankSave, OneItem, sizeof(OneItem));
					}
					else
					{
						Error( "GuileSave GuildBank: << 프로퍼티 없음. GuildBank -> %d", GuildBank.m_apItem[ch].m_dwItemId );
						SAFE_DELETE( pQueryChar );
						SAFE_DELETE( pQuerySave );
						AfxMessageBox( "GuildBank 프로퍼티", MB_OK );
						return FALSE;
					}
					
				}
			}
			strcat(BankSave, "$" );
			
			sprintf( szSQL, "UPDATE GUILD_BANK_TBL SET m_GuildBank = '%s' where m_idGuild = '%06d' and serverindex = '%02d'", BankSave, nGuildId, g_appInfo.dwSys );

			if( FALSE == pQuerySave->Exec( szSQL ) )
			{
				SAFE_DELETE( pQueryChar );
				SAFE_DELETE( pQuerySave );
				AfxMessageBox( "GuildBank UPDATE", MB_OK );
				return FALSE;
			}
		}
	}

	SAFE_DELETE( pQueryChar );
	SAFE_DELETE( pQuerySave );

	return TRUE;
}
#endif	// __S0707_ITEM_CONV

#ifdef __VERIFY_PLAYER
BOOL CDbManager::VerifyPlayer( void )
{
	char* szSql		= new char[MAX_QUERY_SIZE];
	CQuery* pQuery1		= new CQuery;
	CQuery* pQuery2		= new CQuery;

	HWND hDlg	= CreateDialog( hInst, MAKEINTRESOURCE( IDD_VERIFYPLAYER ),
		hMainWnd, VerifyPlayerDlgProc );
	ShowWindow( hDlg, SW_SHOW );
	HWND hwndPB;

	int nVerified	= 0, nFixed		= 0;
	char lpString[32]	= { 0, };

	if( FALSE == pQuery1->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 )
		||FALSE == pQuery2->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
		goto lbl_exit;
	//________________________________________________________________________________

	SetDlgItemText( hDlg, IDC_STATIC2, "" );
	
	sprintf( szSql, "SELECT* FROM INVENTORY_TBL" );
	if( FALSE == pQuery1->Exec( szSql ) )
		goto lbl_exit;

	hwndPB	= GetDlgItem( hDlg, IDC_PROGRESS1 );
	sprintf( lpString, "%d/%d", nFixed, pQuery1->AffectCount );
	SetDlgItemText( hDlg, IDC_STATIC1, lpString );
	SendMessage( hwndPB, PBM_SETRANGE, 0, MAKELPARAM( 0, pQuery1->AffectCount ) ); 
	SendMessage( hwndPB, PBM_SETSTEP, (WPARAM) 1, 0 ); 
	
	while( SQL_NO_DATA != pQuery1->Fetch() )
	{
		++nVerified;
		sprintf( lpString, "%d/%d", nVerified, pQuery1->AffectCount );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_STEPIT, 0, 0 ); 
		//________________________________________________________________________________
		CMover* pMover	= new CMover;
		pMover->m_idPlayer	= (u_long)pQuery1->GetInt( "m_idPlayer" );
		//________________________________________________________________________________
		int nOffset		= 0;
		DWORD dwId	= 0;
		char sItem[8192]	= { 0, };
		pQuery1->GetStr( "m_Inventory", sItem );
		int len	= strlen( sItem );
		if( len <= 0 || sItem[len-1] != '$' )
		{
			WriteLog( "VP/01/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sItem[nOffset] )
		{
			dwId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwItemType	= 0;
			pMover->m_Inventory.m_apItem[dwId].m_dwObjId	= dwId;
			pMover->m_Inventory.m_apItem[dwId].m_dwItemId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bEquip		= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nTrade		= GetIntFromStr( sItem, &nOffset );
			GetStrFromStr( sItem, pMover->m_Inventory.m_apItem[dwId].m_szItemText, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nItemNum	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaterial	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber		= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].SetOption( GetIntFromStr( sItem, &nOffset ) );
		}

		int nIndex	= 0;
		nOffset	= 0;
		char sIndex[512]	= { 0, };
		pQuery1->GetStr( "m_apIndex", sIndex );
		len		= strlen( sIndex );
		if( len <= 0 || sIndex[len-1] != '$' )
		{
			WriteLog( "VP/02/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sIndex[nOffset] )
		{
			pMover->m_Inventory.m_apIndex[nIndex]	= (DWORD)GetIntFromStr( sIndex, &nOffset );
			nIndex++;
		}

		nOffset		= 0;
		dwId	= 0;
		char sObjIndex[512]		= { 0, };
		pQuery1->GetStr( "m_dwObjIndex", sObjIndex );
		len		= strlen( sObjIndex );
		if( len <= 0 || sObjIndex[len-1] != '$' )
		{
			WriteLog( "VP/03/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sObjIndex[nOffset] )
		{
			pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex	= (DWORD)GetIntFromStr( sObjIndex, &nOffset );
			dwId++;
		}

		nOffset		= 0;
		nIndex	= 0;
		char sEquipment[512]	= { 0, };
		pQuery1->GetStr( "m_adwEquipment", sEquipment );
		len		= strlen( sEquipment );
		if( len <= 0 || sEquipment[len-1] != '$' )
		{
			WriteLog( "VP/04/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sEquipment[nOffset] )
		{
//			if( nIndex < MAX_HUMAN_PARTS )
			pMover->m_adwEquipment[nIndex]	= (DWORD)GetIntFromStr( sEquipment, &nOffset );
			nIndex++;
		}
		if( IsAbnormalPlayerData( pMover ) )
		{
			NormalizePlayerData( pMover );
			if( IsAbnormalPlayerData( pMover ) )
			{
				WriteLog( "VP/VP_ERROR/%d", pMover->m_idPlayer );
				SAFE_DELETE( pMover );
				continue;
			}
			//________________________________________________________________________________
			*sItem	= '\0';
			*sIndex		= '\0';
			*sObjIndex	= '\0';
			for( int dwId = 0; dwId < pMover->m_Inventory.m_dwItemMax; dwId++ )
			{
				char s[512]	= { 0, };
				if( pMover->m_Inventory.m_apItem[dwId].IsEmpty() == FALSE )
				{
					sprintf( s, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
						pMover->m_Inventory.m_apItem[dwId].m_dwObjId, pMover->m_Inventory.m_apItem[dwId].m_dwItemId,
						pMover->m_Inventory.m_apItem[dwId].m_bEquip, 0/*pMover->m_Inventory.m_apItem[dwId].m_nTrade*/, pMover->m_Inventory.m_apItem[dwId].m_szItemText,
						pMover->m_Inventory.m_apItem[dwId].m_nItemNum, pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber,
						pMover->m_Inventory.m_apItem[dwId].m_nHitPoint, pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint,
						pMover->m_Inventory.m_apItem[dwId].m_nMaterial, pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods,
						pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber, pMover->m_Inventory.m_apItem[dwId].GetOption() );
					strcat( sItem, s );
				}
				*s	= '\0';
				sprintf( s,  "%d/", pMover->m_Inventory.m_apIndex[dwId] );
				strcat( sIndex, s );
				*s	= '\0';
				sprintf( s, "%d/", pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex );
				strcat( sObjIndex, s );
			}
			strcat( sItem, "$" );
			strcat( sIndex, "$" );
			strcat( sObjIndex, "$" );

			*sEquipment		= '\0';
			for( nIndex = 0; nIndex < MAX_HUMAN_PARTS; nIndex++ )
			{
				char s[32]	= { 0, };
				sprintf( s, "%d/", pMover->m_adwEquipment[nIndex] );
				strcat( sEquipment, s );
			}
			strcat( sEquipment, "$" );
			//________________________________________________________________________________
			sprintf( szSql, "UPDATE INVENTORY_TBL SET m_Inventory = '%s', m_apIndex = '%s', m_dwObjIndex = '%s', m_adwEquipment = '%s' WHERE m_idPlayer = '%06d'",
				sItem, sIndex, sObjIndex, sEquipment, pMover->m_idPlayer );

#ifdef __TEST_VERIFY
			WriteLog( "%s", szSql );
#else	// __TEST_VERIFY
//			pQuery2->Clear();

			if( FALSE == pQuery2->Exec( szSql ) )
			{
				WriteLog( "VP/SQL_ERROR/%d", pMover->m_idPlayer );
				SAFE_DELETE( pMover );
				continue;
			}

//			pQuery2->Clear();
#endif	// __TEST_VERIFY
			
			WriteLog( "VP/FIXED/%d", pMover->m_idPlayer );
			++nFixed;
			sprintf( lpString, "%d/%d", nFixed, pQuery1->AffectCount );
			SetDlgItemText( hDlg, IDC_STATIC1, lpString );
			//________________________________________________________________________________
		}
		MSG msg;
		if( PeekMessage( &msg, NULL, 0, 0, PM_NOREMOVE ) )
		{
			if( !GetMessage( &msg, NULL, 0, 0 ) )
			{
			}
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		SAFE_DELETE( pMover );
	}

//	pQuery1->Clear();

lbl_exit:
	SAFE_DELETE( pQuery1 );
	SAFE_DELETE( pQuery2 );
	SAFE_DELETE( szSql );

	EndDialog( hDlg, 0 );
	return TRUE;
}
#endif	// __VERIFY_PLAYER

#if defined( __VERIFY_PLAYER ) || defined( __PROVIDE ) || defined( __S0707_ITEM_CONV ) || defined(__RECOVER0816)
BOOL CALLBACK VerifyPlayerDlgProc( HWND hDlg, UINT iMessage, WPARAM wParam, LPARAM lParam )
{
	switch( iMessage )
	{
		case WM_LBUTTONDOWN:
			SendMessage( hDlg, WM_NCLBUTTONDOWN, HTCAPTION, lParam ); 
			break;
		case WM_LBUTTONDBLCLK:
			EndDialog( hDlg, 0 );
			break;
	}
	return FALSE;
}
#endif	// __VERIFY_PLAYER OR __PROVIDE

#ifdef __PROVIDE

typedef	struct	_EventItem
{
	DWORD	pdwId[10];
	short	cb;
}
EventItem, *PEventItem;

//BOOL	CDbManager::Provide( DWORD *adwItemId, DWORD *adwNum, short cb )
BOOL	CDbManager::Provide( void )
{
	DWORD dwTime	= timeGetTime();
	// 1. script
	EventItem	pppEventItem[MAX_JOB][3][100];
	memset( pppEventItem, 0, sizeof(EventItem) * MAX_JOB * 3 * 100 );

	CScript script;
	if( script.Load( "defineItem.h" ) )
		script.PreScan( FALSE );
	CScript s;
	if( s.Load( "provide.txt" ) == FALSE )
		return FALSE;
	s.GetToken();	// subject or FINISHED
	while( s.tok != FINISHED )
	{
		if( s.Token == _T( "JOB_VAGRANT" ) )
		{
			s.GetToken();	// {
			int	n	= s.GetNumber();	// gender
			DWORD dwId;
			int l, r;
			while( *s.token != '}' )
			{
				dwId	= s.GetNumber();
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					pppEventItem[JOB_VAGRANT][n][i].pdwId[pppEventItem[JOB_VAGRANT][n][i].cb++]	= dwId;
				n	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_MERCENARY" ) )
		{
			s.GetToken();	// {
			int n	= s.GetNumber();
			DWORD dwId;
			int l, r;
			while( *s.token != '}' )
			{
				dwId	= s.GetNumber();
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					pppEventItem[JOB_MERCENARY][n][i].pdwId[pppEventItem[JOB_MERCENARY][n][i].cb++]	= dwId;
				n	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_ASSIST" ) )
		{
			s.GetToken();	// {
			int n	= s.GetNumber();
			DWORD dwId;
			int l, r;
			while( *s.token != '}' )
			{
				dwId	= s.GetNumber();
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					pppEventItem[JOB_ASSIST][n][i].pdwId[pppEventItem[JOB_ASSIST][n][i].cb++]		= dwId;
				n	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_MAGICIAN" ) )
		{
			s.GetToken();	// {
			int	n	= s.GetNumber();
			DWORD dwId;
			int l, r;
			while( *s.token != '}' )
			{
				dwId	= s.GetNumber();
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					pppEventItem[JOB_MAGICIAN][n][i].pdwId[pppEventItem[JOB_MAGICIAN][n][i].cb++]	= dwId;
				n	= s.GetNumber();
			}
		}
		s.GetToken();	// type name or }
	}
/*
	// 1. script
	DWORD ppdwId[MAX_JOB][MAX_PATH];
	memset( ppdwId, 0, sizeof(DWORD)*MAX_JOB*MAX_PATH );

	CScript script;
	if( script.Load( "defineItem.h" ) )
		script.PreScan( FALSE );

	CScript s;
	if( s.Load( "provide.txt" ) == FALSE )
		return FALSE;
	s.GetToken();	// subject or FINISHED
	while( s.tok != FINISHED )
	{
		if( s.Token == _T( "JOB_VAGRANT" ) )
		{
			s.GetToken();	// {
			DWORD dwId	= s.GetNumber();
			int l, r;
			while( *s.token != '}' )
			{
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					ppdwId[JOB_VAGRANT][i]	= dwId;
				dwId	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_MERCENARY" ) )
		{
			s.GetToken();	// {
			DWORD dwId	= s.GetNumber();
			int l, r;
			while( *s.token != '}' )
			{
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					ppdwId[JOB_MERCENARY][i]	= dwId;
				dwId	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_ASSIST" ) )
		{
			s.GetToken();	// {
			DWORD dwId	= s.GetNumber();
			int l, r;
			while( *s.token != '}' )
			{
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					ppdwId[JOB_ASSIST][i]	= dwId;
				dwId	= s.GetNumber();
			}
		}
		else if( s.Token == _T( "JOB_MAGICIAN" ) )
		{
			s.GetToken();	// {
			DWORD dwId	= s.GetNumber();
			int l, r;
			while( *s.token != '}' )
			{
				l	= s.GetNumber();
				r	= s.GetNumber();
				int i = 0;
for( i = l; i <= r; i++ )
					ppdwId[JOB_MAGICIAN][i]	= dwId;
				dwId	= s.GetNumber();
			}
		}
		s.GetToken();	// type name or }
	}
*/
	char* szSql		= new char[MAX_QUERY_SIZE];
	CQuery* pQuery1		= new CQuery;
	CQuery* pQuery2		= new CQuery;
	char lpString[32]	= { 0, };

	HWND hDlg	= CreateDialog( hInst, MAKEINTRESOURCE( IDD_VERIFYPLAYER ),
		hMainWnd, VerifyPlayerDlgProc );
	ShowWindow( hDlg, SW_SHOW );
	HWND hwndPB;

	int nProvided	= 0;
	
	if( FALSE == pQuery1->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 )
		||FALSE == pQuery2->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
		goto lbl_exit;

	SetDlgItemText( hDlg, IDC_STATIC2, "" );
	
	// load
//	sprintf( szSql, "SELECT m_idPlayer, m_nJob, m_nLevel, m_Inventory, m_apIndex, m_dwObjIndex FROM INVENTORY_TBL" );

	sprintf( szSql, "SELECT A.serverindex, A.m_idPlayer, A.m_szName, A.m_nJob, A.m_aJobSkill, A.m_nLevel, A.m_dwSex, B.m_Inventory, B.m_apIndex, B.m_dwObjIndex, B.m_adwEquipment, C.m_Bank, C.m_apIndex_Bank, C.m_dwObjIndex_Bank FROM CHARACTER_TBL A,INVENTORY_TBL B, BANK_TBL C WHERE A.m_idPlayer= B.m_idPlayer AND B.m_idPlayer= C.m_idPlayer" );

	if( FALSE == pQuery1->Exec( szSql ) )
		goto lbl_exit;

	hwndPB	= GetDlgItem( hDlg, IDC_PROGRESS1 );
	SendMessage( hwndPB, PBM_SETRANGE, 0, MAKELPARAM( 0, pQuery1->AffectCount ) ); 
	SendMessage( hwndPB, PBM_SETSTEP, (WPARAM) 1, 0 ); 
	
	while( SQL_NO_DATA != pQuery1->Fetch() )
	{
		++nProvided;
		sprintf( lpString, "%d/%d", nProvided, pQuery1->AffectCount );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_STEPIT, 0, 0 ); 
		
		int	si	= pQuery1->GetInt( "serverindex" );
		CMover* pMover	= new CMover;
		pMover->m_idPlayer	= (u_long)pQuery1->GetInt( "m_idPlayer" );
		pMover->m_nJob	= (LONG)pQuery1->GetInt( "m_nJob" );
		pMover->m_nLevel	= (LONG)pQuery1->GetInt( "m_nLevel" );
		pMover->SetSex( (BYTE)pQuery1->GetInt( "m_dwSex" ) );

		char szName[MAX_PLAYER]	= { 0, };
		pQuery1->GetStr( "m_szName", szName ); 
		if( lstrlen( szName ) >= 32 )
		{
			char s[MAX_PATH]	= { 0, };
			sprintf( s, "^%s", szName );
			AfxMessageBox( s );
		}

		//
		memset( pMover->m_aJobLv, 0, sizeof(pMover->m_aJobLv) );	//
		if( pMover->m_nJob == JOB_VAGRANT )
		{
			pMover->m_aJobLv[pMover->m_nJob]	= pMover->m_nLevel;
		}
		else
		{
			pMover->m_aJobLv[JOB_VAGRANT]	= MAX_JOB_LEVEL;
			if( pMover->m_nLevel > MAX_EXPJOBLEVEL )
				pMover->m_aJobLv[pMover->m_nJob]	= prj.m_aExpJobLevel[MAX_EXPJOBLEVEL];
			else
				pMover->m_aJobLv[pMover->m_nJob]	= prj.m_aExpJobLevel[pMover->m_nLevel];
		}
	
		// load item
		int nOffset		= 0;
		DWORD dwId	= 0;
		char sItem[8192]	= { 0, };
		pQuery1->GetStr( "m_Inventory", sItem );
		int len	= strlen( sItem );
		if( len <= 0 || sItem[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sItem[nOffset] )
		{
			dwId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwItemType	= 0;
			pMover->m_Inventory.m_apItem[dwId].m_dwObjId	= dwId;
			pMover->m_Inventory.m_apItem[dwId].m_dwItemId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bEquip		= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nTrade		= GetIntFromStr( sItem, &nOffset );
			GetStrFromStr( sItem, pMover->m_Inventory.m_apItem[dwId].m_szItemText, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nItemNum	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaterial	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber		= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].SetOption( GetIntFromStr( sItem, &nOffset ) );
		}

		int nIndex	= 0;
		nOffset	= 0;
		char sIndex[512]	= { 0, };
		pQuery1->GetStr( "m_apIndex", sIndex );
		len		= strlen( sIndex );
		if( len <= 0 || sIndex[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sIndex[nOffset] )
		{
			pMover->m_Inventory.m_apIndex[nIndex]	= (DWORD)GetIntFromStr( sIndex, &nOffset );
			nIndex++;
		}

		nOffset		= 0;
		dwId	= 0;
		char sObjIndex[512]		= { 0, };
		pQuery1->GetStr( "m_dwObjIndex", sObjIndex );
		len		= strlen( sObjIndex );
		if( len <= 0 || sObjIndex[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sObjIndex[nOffset] )
		{
			pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex	= (DWORD)GetIntFromStr( sObjIndex, &nOffset );
			dwId++;
		}

		// m_adwEquipment
		nOffset		= 0;
		dwId	= 0;
		char sEquipment[512]	= { 0, };
		pQuery1->GetStr( "m_adwEquipment", sEquipment );
		len		= strlen( sEquipment );
		if( len <= 0 || sEquipment[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
	
		while( '$' != sEquipment[nOffset] )
		{
			DWORD dwtmp	= (DWORD)GetIntFromStr( sEquipment, &nOffset );
			if( dwId < MAX_HUMAN_PARTS )
				pMover->m_adwEquipment[dwId]	= dwtmp;
			dwId++;
		}

		// load bank
		nOffset		= 0;
		dwId	= 0;
		char sBank[8192]	= { 0, };
		pQuery1->GetStr( "m_Bank", sBank );
		len	= strlen( sBank );
		if( len <= 0 || sBank[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sBank[nOffset] )
		{
			dwId	= (DWORD)GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_dwItemType	= 0;
			pMover->m_Bank.m_apItem[dwId].m_dwObjId	= dwId;
			pMover->m_Bank.m_apItem[dwId].m_dwItemId	= (DWORD)GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_bEquip		= GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nTrade		= GetIntFromStr( sBank, &nOffset );
			GetStrFromStr( sBank, pMover->m_Bank.m_apItem[dwId].m_szItemText, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nItemNum	= GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nRepairNumber	= (BYTE)GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nHitPoint	= GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nMaxHitPoint	= GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_nMaterial	= GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_bStolenGoods	= (BYTE)GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].m_dwSerialNumber		= (DWORD)GetIntFromStr( sBank, &nOffset );
			pMover->m_Bank.m_apItem[dwId].SetOption( GetIntFromStr( sBank, &nOffset ) );
		}

		nIndex	= 0;
		nOffset	= 0;
		char sBankIndex[512]	= { 0, };
		pQuery1->GetStr( "m_apIndex_Bank", sBankIndex );
		len		= strlen( sBankIndex );
		if( len <= 0 || sBankIndex[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sBankIndex[nOffset] )
		{
			pMover->m_Bank.m_apIndex[nIndex]	= (DWORD)GetIntFromStr( sBankIndex, &nOffset );
			nIndex++;
		}

		nOffset		= 0;
		dwId	= 0;
		char sBankObjIndex[512]		= { 0, };
		pQuery1->GetStr( "m_dwObjIndex_Bank", sBankObjIndex );
		len		= strlen( sBankObjIndex );
		if( len <= 0 || sBankObjIndex[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sBankObjIndex[nOffset] )
		{
			pMover->m_Bank.m_apItem[dwId].m_dwObjIndex	= (DWORD)GetIntFromStr( sBankObjIndex, &nOffset );
			dwId++;
		}

		// load and add skill
		memset( pMover->m_aJobSkill, 0, sizeof(SKILL) * (MAX_JOB_SKILL + MAX_EXPERT_SKILL) );
		for( nIndex = 0; nIndex < MAX_JOB_SKILL + MAX_EXPERT_SKILL; nIndex++ )
		{
			pMover->m_aJobSkill[nIndex].dwSkill		= NULL_ID;
			pMover->m_aJobSkill[nIndex].dwLevel	= 1;
		}
		nOffset	= 0;
		nIndex	= 0;
		char	sJobSkill[512]	= { 0, };
		pQuery1->GetStr( "m_aJobSkill", sJobSkill );
		len		= strlen( sJobSkill );
		if( len <= 0 || sJobSkill[len-1] != '$' )
		{
			SAFE_DELETE( pMover );
			continue;
		}
		DWORD dwExp, dwLevel, dwSkill;
		BOOL bStop;
		while( '$' != sJobSkill[nOffset] )
		{
			dwExp	= (DWORD)GetIntFromStr( sJobSkill, &nOffset );
			dwLevel		= (DWORD)GetIntFromStr( sJobSkill, &nOffset );
			dwSkill		= (DWORD)GetIntFromStr( sJobSkill, &nOffset );
			bStop	= (BOOL)GetIntFromStr( sJobSkill, &nOffset );
			
			ItemProp* pItemProp		= prj.GetSkillProp( dwSkill );
			if( pItemProp )
			{
#ifndef __11_MONTH_JOB_PRO
				if( pItemProp->dwReqDisLV < 41 )
#endif // __11_MONTH_JOB_PRO
				{
					pMover->m_aJobSkill[nIndex].dwExp		= dwExp;
					pMover->m_aJobSkill[nIndex].dwLevel	= dwLevel;
					pMover->m_aJobSkill[nIndex].dwSkill	= dwSkill;
					pMover->m_aJobSkill[nIndex].bStop	= bStop;
					nIndex++;
				}
#ifndef __11_MONTH_JOB_PRO
				else
				{
					// skip
				}
#endif // __11_MONTH_JOB_PRO
			}
		}
		if( pMover->m_nJob != JOB_VAGRANT )
		{
			ItemProp** apSkillProp	= prj.m_aJobSkill[pMover->m_nJob];
			int nJobNum	= prj.m_aJobSkillNum[pMover->m_nJob];
			int k	= 3;
			int i = 0;
for( i = 0; i < nJobNum; i++ )
			{
				ItemProp* pSkillProp	= apSkillProp[i];
				if( pMover->m_aJobSkill[k].dwSkill == pSkillProp->dwID )
				{
					// skip
					k++;
					continue;
				}
				else
				{
					// Add skill
					int j = 0;
	for( j = MAX_JOB_SKILL + MAX_EXPERT_SKILL - 2; j >= k; j-- )
						memcpy( &pMover->m_aJobSkill[j+1], &pMover->m_aJobSkill[j], sizeof(SKILL) );
					pMover->m_aJobSkill[k].dwSkill	= pSkillProp->dwID;
					pMover->m_aJobSkill[k].dwLevel	= 1;
					pMover->m_aJobSkill[k].dwExp	= 0;
					pMover->m_aJobSkill[k].bStop	= 1;
					k++;
				}
			}
		}
/*
		// 2. provide
		int i = 0;
for( i = 0; i < cb; i++ )
		{
			if( FALSE == pMover->AddItem( ITYPE_ITEM, adwItemId[i], adwNum[i], 0 ) )
			{
				WriteError( "PE, %d", pMover->m_idPlayer );
				break;
			}
		}
*/
		// unequip
//		PARTS_RWEAPON
		if( pMover->m_Inventory.GetEquip( PARTS_RWEAPON ) )
		{
			if( pMover->m_Inventory.UnEquip( PARTS_RWEAPON ) == FALSE )
			{
				CItemElem* pItemElem	= pMover->m_Inventory.GetAt( 0 );
				if( pItemElem )
				{
					if( pMover->m_Bank.Add( pItemElem->m_dwItemId, pItemElem->m_nItemNum, pItemElem->m_nAbilityOption, pItemElem->m_dwSerialNumber ) )
					{
						pMover->m_Inventory.RemoveAt( 0 );
						if( pMover->m_Inventory.UnEquip( PARTS_RWEAPON ) == FALSE )
						{
							WriteError( "UE^ - RWEAPON, %d", pMover->m_idPlayer  );
						}
						else
						{
							pMover->m_adwEquipment[PARTS_RWEAPON]	= NULL_ID;
						}
					}
					else
					{
						WriteError( "UE - RWEAPON, %d", pMover->m_idPlayer  );
					}
				}
				else
					AfxMessageBox( "UE^ - RWEAPON" );
			}
			else
				pMover->m_adwEquipment[PARTS_RWEAPON]	= NULL_ID;
		}
		else
		{
			pMover->m_adwEquipment[PARTS_RWEAPON]	= NULL_ID;
		}
//
		for( DWORD dwParts	= 0; dwParts < MAX_HUMAN_PARTS; dwParts++ )
		{
			if( dwParts != PARTS_RIDE && dwParts != PARTS_RWEAPON )
			{
				if( pMover->m_Inventory.GetEquip( dwParts ) )
				{
					if( pMover->m_Inventory.UnEquip( dwParts ) == FALSE )
					{
						CItemElem* pItemElem	= pMover->m_Inventory.GetAt( 0 );
						if( pItemElem )
						{
							if( pMover->m_Bank.Add( pItemElem->m_dwItemId, pItemElem->m_nItemNum, pItemElem->m_nAbilityOption, pItemElem->m_dwSerialNumber ) )
							{
								pMover->m_Inventory.RemoveAt( 0 );
								if( pMover->m_Inventory.UnEquip( dwParts ) == FALSE )
								{
									WriteError( "UE^, %d", pMover->m_idPlayer  );
									break;
								}
								else
								{
									pMover->m_adwEquipment[dwParts]	= NULL_ID;
								}
							}
							else
							{
								WriteError( "UE, %d", pMover->m_idPlayer  );
								break;
							}
						}
						else
						{
							AfxMessageBox( "UE^" );
							break;
						}
					}
					else
					{
						pMover->m_adwEquipment[dwParts]	= NULL_ID;
					}
				}
				else
				{
					pMover->m_adwEquipment[dwParts]	= NULL_ID;
				}
			}
		}
/*
		// provide
		DWORD dwItemId	= ppdwId[pMover->m_nJob][pMover->m_nLevel];
		if( dwItemId > 0 )
		{
			if( FALSE == pMover->AddItem( ITYPE_ITEM, dwItemId, 1, 0, 0 ) )
				WriteError( "PE, %d", pMover->m_idPlayer );
		}
*/
		// provide
		PEventItem pEventItem	= &pppEventItem[pMover->m_nJob][pMover->GetSex()][pMover->m_nLevel];
		short cb	= pEventItem->cb;
		while( cb-- > 0 )
		{
			DWORD dwItemId	= pEventItem->pdwId[cb];
			if( dwItemId > 0 )
			{
				if( FALSE == pMover->AddItem( ITYPE_ITEM, dwItemId, 1, 0, 0 ) )
				{
					if( FALSE == pMover->m_Bank.Add( dwItemId, 1, 0, 0 ) )
					{
						WriteError( "PE, %d", pMover->m_idPlayer );
						break;
					}
				}
			}
		}
		pEventItem	= &pppEventItem[pMover->m_nJob][2][pMover->m_nLevel];
		cb	= pEventItem->cb;
		while( cb-- > 0 )
		{
			DWORD dwItemId	= pEventItem->pdwId[cb];
			if( dwItemId > 0 )
			{
				ItemProp* pItemProp	= prj.GetItemProp( dwItemId );
				if( pItemProp )
				{
					if( FALSE == pMover->AddItem( ITYPE_ITEM, dwItemId, 1, 0, 0 ) )
					{
						if( FALSE == pMover->m_Bank.Add( dwItemId, 1, 0, 0 ) )
						{
							WriteError( "PE, %d", pMover->m_idPlayer );
							break;
						}
					}
				}
			}
		}

		// 3. save
		*sItem	= '\0';
		*sIndex		= '\0';
		*sObjIndex	= '\0';
		*sEquipment		= '\0';

		*sBank	= '\0';
		*sBankIndex		= '\0';
		*sBankObjIndex	= '\0';

		for( dwId = 0; dwId < pMover->m_Inventory.m_dwItemMax; dwId++ )
		{
			char s[512]	= { 0, };
			if( pMover->m_Inventory.m_apItem[dwId].IsEmpty() == FALSE )
			{
				// initialize
				pMover->m_Inventory.m_apItem[dwId].m_bEquip		= 0;
				pMover->m_Inventory.m_apItem[dwId].m_nTrade		= 0;
				pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= 0;
				pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= 0;
				pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= 0;
				ItemProp* pItemProp		= prj.GetItemProp( pMover->m_Inventory.m_apItem[dwId].m_dwItemId );
				if( pItemProp )
					pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= pItemProp->dwEndurance;

				// 
				sprintf( s, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
					pMover->m_Inventory.m_apItem[dwId].m_dwObjId, pMover->m_Inventory.m_apItem[dwId].m_dwItemId,
					pMover->m_Inventory.m_apItem[dwId].m_bEquip, 0/*pMover->m_Inventory.m_apItem[dwId].m_nTrade*/, pMover->m_Inventory.m_apItem[dwId].m_szItemText,
					pMover->m_Inventory.m_apItem[dwId].m_nItemNum, pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber,
					pMover->m_Inventory.m_apItem[dwId].m_nHitPoint, pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint,
					pMover->m_Inventory.m_apItem[dwId].m_nMaterial, pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods,
					pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber, pMover->m_Inventory.m_apItem[dwId].GetOption() );
				strcat( sItem, s );
			}
			*s	= '\0';
			sprintf( s,  "%d/", pMover->m_Inventory.m_apIndex[dwId] );
			strcat( sIndex, s );
			*s	= '\0';
			sprintf( s, "%d/", pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex );
			strcat( sObjIndex, s );
		}
		strcat( sItem, "$" );
		strcat( sIndex, "$" );
		strcat( sObjIndex, "$" );

		for( dwParts = 0; dwParts < MAX_HUMAN_PARTS; dwParts++ )
		{
			char s[20]	= { 0, };
			sprintf( s, "%d/", pMover->m_adwEquipment[dwParts] );
			strcat( sEquipment, s );
		}
		strcat( sEquipment, "$" );

		// bank
		for( dwId = 0; dwId < pMover->m_Bank.m_dwItemMax; dwId++ )
		{
			char s[512]	= { 0, };
			if( pMover->m_Bank.m_apItem[dwId].IsEmpty() == FALSE )
			{
				// initialize
				pMover->m_Bank.m_apItem[dwId].m_bEquip		= 0;
				pMover->m_Bank.m_apItem[dwId].m_nTrade		= 0;
				pMover->m_Bank.m_apItem[dwId].m_nRepairNumber	= 0;
				pMover->m_Bank.m_apItem[dwId].m_nMaxHitPoint	= 0;
				pMover->m_Bank.m_apItem[dwId].m_bStolenGoods	= 0;
				ItemProp* pItemProp		= prj.GetItemProp( pMover->m_Bank.m_apItem[dwId].m_dwItemId );
				if( pItemProp )
					pMover->m_Bank.m_apItem[dwId].m_nHitPoint	= pItemProp->dwEndurance;

				// 
				sprintf( s, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
					pMover->m_Bank.m_apItem[dwId].m_dwObjId, pMover->m_Bank.m_apItem[dwId].m_dwItemId,
					pMover->m_Bank.m_apItem[dwId].m_bEquip, 0/*pMover->m_Bank.m_apItem[dwId].m_nTrade*/, pMover->m_Bank.m_apItem[dwId].m_szItemText,
					pMover->m_Bank.m_apItem[dwId].m_nItemNum, pMover->m_Bank.m_apItem[dwId].m_nRepairNumber,
					pMover->m_Bank.m_apItem[dwId].m_nHitPoint, pMover->m_Bank.m_apItem[dwId].m_nMaxHitPoint,
					pMover->m_Bank.m_apItem[dwId].m_nMaterial, pMover->m_Bank.m_apItem[dwId].m_bStolenGoods,
					pMover->m_Bank.m_apItem[dwId].m_dwSerialNumber, pMover->m_Bank.m_apItem[dwId].GetOption() );
				strcat( sBank, s );
			}
			*s	= '\0';
			sprintf( s,  "%d/", pMover->m_Bank.m_apIndex[dwId] );
			strcat( sBankIndex, s );
			*s	= '\0';
			sprintf( s, "%d/", pMover->m_Bank.m_apItem[dwId].m_dwObjIndex );
			strcat( sBankObjIndex, s );
		}
		strcat( sBank, "$" );
		strcat( sBankIndex, "$" );
		strcat( sBankObjIndex, "$" );

		*sJobSkill	= '\0';
		int i = 0;
for( i = 0; i < ( MAX_JOB_SKILL + MAX_EXPERT_SKILL ); i++ )
		{
			char s[64]	= { 0, };
			sprintf( s, "%d,%d,%d,%d/", pMover->m_aJobSkill[i].dwExp, pMover->m_aJobSkill[i].dwLevel, pMover->m_aJobSkill[i].dwSkill, pMover->m_aJobSkill[i].bStop );
			strcat( sJobSkill, s );
		}
		strcat( sJobSkill, "$" );

		char sJobLv[512]	= { 0, };
		for( i = 0; i < MAX_JOB; i++ )
		{
			char s[24]	= { 0, };
			sprintf( s, "%d/", pMover->m_aJobLv[i] );
			strcat( sJobLv, s );
		}
		strcat( sJobLv, "$" );

		sprintf( szSql, "UPDATE INVENTORY_TBL SET m_Inventory = '%s', m_apIndex = '%s', m_dwObjIndex = '%s', m_adwEquipment = '%s' WHERE m_idPlayer = '%06d' AND serverindex = '%02d'",
			sItem, sIndex, sObjIndex, sEquipment, pMover->m_idPlayer, si );

//		pQuery2->Clear();
		//
		if( FALSE == pQuery2->Exec( szSql ) )
		{
			WriteLog( "PROVIDE/SQL_ERROR/INVENTORY_TBL/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		//
		sprintf( szSql, "UPDATE BANK_TBL SET m_Bank = '%s', m_apIndex_Bank = '%s', m_dwObjIndex_Bank = '%s' WHERE m_idPlayer = '%06d' AND serverindex = '%02d'",
			sBank, sBankIndex, sBankObjIndex, pMover->m_idPlayer, si );

//		pQuery2->Clear();
		if( FALSE == pQuery2->Exec( szSql ) )
		{
			WriteLog( "PROVIDE/SQL_ERROR/BANK_TBL/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		//
		sprintf( szSql, "UPDATE CHARACTER_TBL SET m_aJobSkill = '%s', m_aJobLv = '%s' where m_idPlayer = '%06d' AND serverindex = '%02d'",
			sJobSkill, sJobLv, pMover->m_idPlayer, si );
//		pQuery2->Clear();
		if( FALSE == pQuery2->Exec( szSql ) )
		{
			WriteLog( "PROVIDE/SQL_ERROR/CHARACTER_TBL/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}

		// msg loop
		MSG msg;
		if( PeekMessage( &msg, NULL, 0, 0, PM_NOREMOVE ) )
		{
			if( !GetMessage( &msg, NULL, 0, 0 ) )
			{
			}
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

//		pQuery2->Clear();

		SAFE_DELETE( pMover );
	}	// while

//	pQuery1->Clear();

lbl_exit:
	SAFE_DELETE( pQuery1 );
	SAFE_DELETE( pQuery2 );
	SAFE_DELETE( szSql );

	EndDialog( hDlg, 0 );

	dwTime	= timeGetTime() - dwTime;
	char sTime[16]	= { 0, };
	sprintf( sTime, "%d ms", dwTime );
	AfxMessageBox( sTime );

	return TRUE;

}

#ifdef __PROVIDEEX
BOOL CDbManager::ProvideEx()
{
	return TRUE;
}
#endif	// __PROVIDEEX

BOOL CDbManager::Provide( CQuery* pQuery, char* szSql, u_long idPlayer, DWORD* adwItemId, DWORD* adwNum, short cb )
{
#if 0
	// 1. load
//	pQuery->Clear();
	sprintf( szSql, "SELECT m_idPlayer, m_Inventory, m_apIndex, m_dwObjIndex FROM INVENTORY_TBL WHERE m_idPlayer = '%06d'", idPlayer );
	if( FALSE == pQuery->Exec( szSql ) )
		return FALSE;

	CMover* pMover	= new CMover;
	pMover->m_idPlayer	= (u_long)pQuery->GetInt( "m_idPlayer" );
		
	int nOffset		= 0;
	DWORD dwId	= 0;
	char sItem[8192]	= { 0, };
	pQuery->GetStr( "m_Inventory", sItem );
	int len	= strlen( sItem );
	if( len <= 0 || sItem[len-1] != '$' )
	{
		SAFE_DELETE( pMover );
		return FALSE;
	}
	while( '$' != sItem[nOffset] )
	{
		dwId	= (DWORD)GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_dwItemType	= 0;
		pMover->m_Inventory.m_apItem[dwId].m_dwObjId	= dwId;
		pMover->m_Inventory.m_apItem[dwId].m_dwItemId	= (DWORD)GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_bEquip		= GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nTrade		= GetIntFromStr( sItem, &nOffset );
		GetStrFromStr( sItem, pMover->m_Inventory.m_apItem[dwId].m_szItemText, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nItemNum	= GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= (BYTE)GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_nMaterial	= GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= (BYTE)GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber		= (DWORD)GetIntFromStr( sItem, &nOffset );
		pMover->m_Inventory.m_apItem[dwId].SetOption( GetIntFromStr( sItem, &nOffset ) );
	}

	int nIndex	= 0;
	nOffset	= 0;
	char sIndex[512]	= { 0, };
	pQuery->GetStr( "m_apIndex", sIndex );
	len		= strlen( sIndex );
	if( len <= 0 || sIndex[len-1] != '$' )
	{
		SAFE_DELETE( pMover );
		return FALSE;
	}
	while( '$' != sIndex[nOffset] )
	{
		pMover->m_Inventory.m_apIndex[nIndex]	= (DWORD)GetIntFromStr( sIndex, &nOffset );
		nIndex++;
	}

	nOffset		= 0;
	dwId	= 0;
	char sObjIndex[512]		= { 0, };
	pQuery->GetStr( "m_dwObjIndex", sObjIndex );
	len		= strlen( sObjIndex );
	if( len <= 0 || sObjIndex[len-1] != '$' )
	{
		SAFE_DELETE( pMover );
		return FALSE;
	}
	while( '$' != sObjIndex[nOffset] )
	{
		pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex	= (DWORD)GetIntFromStr( sObjIndex, &nOffset );
		dwId++;
	}

	// 2. provide
	int i = 0;
for( i = 0; i < cb; i++ )
	{
		if( FALSE == pMover->AddItem( ITYPE_ITEM, adwItemId[i], adwNum[i], 0 ) )
		{
			WriteError( "PE, %d", pMover->m_idPlayer );
			break;
		}
	}

	// 3. save
	*sItem	= '\0';
	*sIndex		= '\0';
	*sObjIndex	= '\0';
	for( dwId = 0; dwId < pMover->m_Inventory.m_dwItemMax; dwId++ )
	{
		char s[512]	= { 0, };
		if( pMover->m_Inventory.m_apItem[dwId].IsEmpty() == FALSE )
		{
			sprintf( s, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
				pMover->m_Inventory.m_apItem[dwId].m_dwObjId, pMover->m_Inventory.m_apItem[dwId].m_dwItemId,
				pMover->m_Inventory.m_apItem[dwId].m_bEquip, 0/*pMover->m_Inventory.m_apItem[dwId].m_nTrade*/, pMover->m_Inventory.m_apItem[dwId].m_szItemText,
				pMover->m_Inventory.m_apItem[dwId].m_nItemNum, pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber,
				pMover->m_Inventory.m_apItem[dwId].m_nHitPoint, pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint,
				pMover->m_Inventory.m_apItem[dwId].m_nMaterial, pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods,
				pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber, pMover->m_Inventory.m_apItem[dwId].GetOption() );
			strcat( sItem, s );
		}
		*s	= '\0';
		sprintf( s,  "%d/", pMover->m_Inventory.m_apIndex[dwId] );
		strcat( sIndex, s );
		*s	= '\0';
		sprintf( s, "%d/", pMover->m_Inventory.m_apItem[dwId].m_dwObjIndex );
		strcat( sObjIndex, s );
	}
	strcat( sItem, "$" );
	strcat( sIndex, "$" );
	strcat( sObjIndex, "$" );

	sprintf( szSql, "UPDATE INVENTORY_TBL SET m_Inventory = '%s', m_apIndex = '%s', m_dwObjIndex = '%s' WHERE m_idPlayer = '%06d'",
		sItem, sIndex, sObjIndex, pMover->m_idPlayer );
//	pQuery->Clear();

	if( FALSE == pQuery->Exec( szSql ) )
	{
		WriteLog( "PROVIDE/SQL_ERROR/%d", pMover->m_idPlayer );
		SAFE_DELETE( pMover );
		return FALSE;
	}
			
	SAFE_DELETE( pMover );
#endif	// 0
	return TRUE;
}
#endif	// __PROVIDE

#ifdef __INITITEMHITPOINT
BOOL CDbManager::InitItemHitPoint( void )
{
	char* szSql		= new char[MAX_QUERY_SIZE];
	CQuery* pQuery1		= new CQuery;
	CQuery* pQuery2		= new CQuery;

	HWND hDlg	= CreateDialog( hInst, MAKEINTRESOURCE( IDD_VERIFYPLAYER ),
		hMainWnd, VerifyPlayerDlgProc );
	ShowWindow( hDlg, SW_SHOW );
	HWND hwndPB;

	int nInitialized	= 0;
	char lpString[32]	= { 0, };

	if( FALSE == pQuery1->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 )
		||FALSE == pQuery2->Connect( 3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01 ) )
		goto lbl_exit;
	//________________________________________________________________________________

	SetDlgItemText( hDlg, IDC_STATIC2, "" );
	
	sprintf( szSql, "SELECT m_idPlayer, m_Inventory FROM INVENTORY_TBL" );
	if( FALSE == pQuery1->Exec( szSql ) )
		goto lbl_exit;

	hwndPB	= GetDlgItem( hDlg, IDC_PROGRESS1 );
	SendMessage( hwndPB, PBM_SETRANGE, 0, MAKELPARAM( 0, pQuery1->AffectCount ) ); 
	SendMessage( hwndPB, PBM_SETSTEP, (WPARAM) 1, 0 ); 
	
	while( SQL_NO_DATA != pQuery1->Fetch() )
	{
		++nInitialized;
		sprintf( lpString, "%d/%d", nInitialized, pQuery1->AffectCount );
		SetDlgItemText( hDlg, IDC_STATIC, lpString );
		SendMessage( hwndPB, PBM_STEPIT, 0, 0 ); 
		//________________________________________________________________________________
		CMover* pMover	= new CMover;
		pMover->m_idPlayer	= (u_long)pQuery1->GetInt( "m_idPlayer" );
		//________________________________________________________________________________
		int nOffset		= 0;
		DWORD dwId	= 0;
		char sItem[8192]	= { 0, };
		pQuery1->GetStr( "m_Inventory", sItem );
		int len	= strlen( sItem );
		if( len <= 0 || sItem[len-1] != '$' )
		{
			WriteLog( "INITITEMHITPOINT/01/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
		while( '$' != sItem[nOffset] )
		{
			dwId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwItemType	= 0;
			pMover->m_Inventory.m_apItem[dwId].m_dwObjId	= dwId;
			pMover->m_Inventory.m_apItem[dwId].m_dwItemId	= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bEquip		= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nTrade		= GetIntFromStr( sItem, &nOffset );
			GetStrFromStr( sItem, pMover->m_Inventory.m_apItem[dwId].m_szItemText, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nItemNum	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_nMaterial	= GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= (BYTE)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber		= (DWORD)GetIntFromStr( sItem, &nOffset );
			pMover->m_Inventory.m_apItem[dwId].SetOption( GetIntFromStr( sItem, &nOffset ) );

			// initialize
			pMover->m_Inventory.m_apItem[dwId].m_bEquip		= 0;
			pMover->m_Inventory.m_apItem[dwId].m_nTrade		= 0;
			pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber	= 0;
			pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint	= 0;
			pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods	= 0;
			ItemProp* pItemProp		= prj.GetItemProp( pMover->m_Inventory.m_apItem[dwId].m_dwItemId );
			if( pItemProp )
				pMover->m_Inventory.m_apItem[dwId].m_nHitPoint	= pItemProp->dwEndurance;
		}

		*sItem	= '\0';
		for( int dwId = 0; dwId < pMover->m_Inventory.m_dwItemMax; dwId++ )
		{
			char s[512]	= { 0, };
			if( pMover->m_Inventory.m_apItem[dwId].IsEmpty() == FALSE )
			{
				sprintf( s, "%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d/",
					pMover->m_Inventory.m_apItem[dwId].m_dwObjId, pMover->m_Inventory.m_apItem[dwId].m_dwItemId,
					pMover->m_Inventory.m_apItem[dwId].m_bEquip, 0, pMover->m_Inventory.m_apItem[dwId].m_szItemText,
					pMover->m_Inventory.m_apItem[dwId].m_nItemNum, pMover->m_Inventory.m_apItem[dwId].m_nRepairNumber,
					pMover->m_Inventory.m_apItem[dwId].m_nHitPoint, pMover->m_Inventory.m_apItem[dwId].m_nMaxHitPoint,
					pMover->m_Inventory.m_apItem[dwId].m_nMaterial, pMover->m_Inventory.m_apItem[dwId].m_bStolenGoods,
					pMover->m_Inventory.m_apItem[dwId].m_dwSerialNumber, pMover->m_Inventory.m_apItem[dwId].GetOption() );
				strcat( sItem, s );
			}
		}
		strcat( sItem, "$" );
		//________________________________________________________________________________
		sprintf( szSql, "UPDATE INVENTORY_TBL SET m_Inventory = '%s' WHERE m_idPlayer = '%06d'",
			sItem, pMover->m_idPlayer );

		WriteLog( "%s", szSql );
#if 0
//		pQuery2->Clear();

		if( FALSE == pQuery2->Exec( szSql ) )
		{
			WriteLog( "INITITEMHITPOINT/SQL_ERROR/%d", pMover->m_idPlayer );
			SAFE_DELETE( pMover );
			continue;
		}
#endif	// 0
			
		//________________________________________________________________________________
		MSG msg;
		if( PeekMessage( &msg, NULL, 0, 0, PM_NOREMOVE ) )
		{
			if( !GetMessage( &msg, NULL, 0, 0 ) )
			{
			}
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		SAFE_DELETE( pMover );
	}

lbl_exit:
	SAFE_DELETE( pQuery1 );
	SAFE_DELETE( pQuery2 );
	SAFE_DELETE( szSql );

	EndDialog( hDlg, 0 );
	return TRUE;
}
#endif	// __INITITEMHITPOIN

#ifdef	__TAG0525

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
	while( SQL_NO_DATA != qry->Fetch() )
	{
		TAG_ENTRY *pEntry = &tags[count];

		pEntry->idFrom = qry->GetInt( "f_idPlayer" );	// 보낸사람 
		pEntry->dwDate = qry->GetInt( "CreateTime" );	// 보낸시각 
		qry->GetStr( "m_Message", pEntry->szString );	// 메세지 

		if( ++count >= MAX_TAGS )
			break;
	}
	
//	qry->Clear();
	return count;
}


void CDbManager::InsertTag( CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr arRead( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

	u_long idFrom;
	u_long idTo;
	char szString[256];

	arRead >> idFrom >> idTo;
	arRead.ReadString( szString );

	TRACE( "CDbManager::InsertTag %d %d %s\n", idFrom, idTo, szString );

	//TAG_STR 'A1','000001','01','000002','안녕하세요?'
	sprintf( lpDbOverlappedPlus->szQuery,
		"{call TAG_STR('A1', '%06d', '%02d', '%06d', ?)}", idTo, g_appInfo.dwSys, idFrom);

	SQLINTEGER cbLen = SQL_NTS;
	if( qry->BindParameter( 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 256, 0, szString, 0, &cbLen ) == FALSE )
		return;

	if( FALSE == qry->Exec( lpDbOverlappedPlus->szQuery ) )
	{
		WriteLog( "%s, %d\t%s", __FILE__, __LINE__, lpDbOverlappedPlus->szQuery );
		TRACE("CDbManager::InsertTag -> qry->Exec %s\n", lpDbOverlappedPlus->szQuery);
		g_DbManager.m_pDbIOData->Free( lpDbOverlappedPlus );
		return;
	}

	if( SQL_NO_DATA != qry->Fetch() )
	{
		int nError = qry->GetInt( "fError" );
		if (nError == 1)	
			g_dpCoreSrvr.SendTagResult(idFrom, 0);	// 쪽지가 20개를 초과했어요
		else
			g_dpCoreSrvr.SendTagResult(idFrom, 1);	// 성공 
	}

//	qry->Clear();

	m_pDbIOData->Free( lpDbOverlappedPlus );
}

#endif	// __TAG0525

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
//			pQuery->Clear();
			sprintf( lpDbOverlappedPlus->szQuery,
				"EVENT_200407_1_SCHOOL_STR %d, '%s', %d",
				( i + 1 ), school[i].lpName, school[i].nSurvivor );
			if( FALSE == pQuery->Exec( lpDbOverlappedPlus->szQuery ) )
				WriteLog( "%s", lpDbOverlappedPlus->szQuery );
		}
	}
//	pQuery->Clear();
	m_pDbIOData->Free( lpDbOverlappedPlus );
}
#endif	// __SCHOOL0701

// szSrc - 16진수로 변환된 문자열, szDst - ascii문자열, n - szSrc에서 현재작업 index 
void GetStrFromDBFormat( char* szDst, const char* szSrc, int& n )
{
	char szDigit[3] = { 0, };
	const char* pCur = szSrc + n;
	int nWritten = 0;

	while( *pCur && *pCur != '/' && *pCur != '$' )
	{
		// The saved shortcut text is a sequence of two-digit hex bytes.
		if( !pCur[1] || !isxdigit( (unsigned char)pCur[0] ) ||
			!isxdigit( (unsigned char)pCur[1] ) )
			break;
		szDigit[0] = pCur[0];
		szDigit[1] = pCur[1];
		unsigned int nByte = 0;
		if( sscanf( szDigit, "%2X", &nByte ) != 1 )
			break;
		if( nWritten < MAX_SHORTCUT_STRING - 1 )
			szDst[nWritten++] = (char)nByte;
		pCur += 2;
	}
	szDst[nWritten] = '\0';
	// Skip malformed or overlong text to the next shortcut delimiter.
	while( *pCur && *pCur != '/' && *pCur != '$' )
		++pCur;
	n = (int)( pCur - szSrc ) + ( *pCur == '/' ? 1 : 0 );
}

// szDst에 comma를 붙이고 16진수로 변환된 문자열을 붙인다.
void SetStrDBFormat( char* szDst, const char* szSrc )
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
#ifdef __ADDNEWGUILD
	sprintf( szSql, "GUILD_STR '%s',"
		"@im_idPlayer='%06d',@iserverindex='%02d',@im_idGuild='%06d',@im_szGuild='%s',@iLv_1=%d,@iLv_2=%d,@iLv_3=%d,@iLv_4=%d,"
		"@im_nLevel=%d,@im_nGuildGold=%d,@im_nGuildPxp=%d,@im_nWin=%d,@im_nLose=%d,@im_nSurrender=%d,"
		"@im_dwLogo=%d,@im_szNotice='%s',@im_nClass=%d", 
		info.pszType,
		info.idPlayer, g_appInfo.dwSys, info.idGuild, info.pszGuild,info.dwLv1, info.dwLv2, info.dwLv3, info.dwLv4,
		info.nLevel, info.nGuildGold, info.nGuildPxp, info.nWin, info.nLose, info.nSurrender,
		info.dwLogo, info.pszNotice, info.nClass
		);
#else // __ADDNEWGUILD
	sprintf( szSql, "GUILD_STR '%s', '%06d', '%02d', '%06d', '%s', '%d', '%d', '%d', '%d', '%d', '%d', '%d', '%d', '%d', '%d', '%d', '%s'", 
		info.pszType, info.idPlayer, g_appInfo.dwSys, info.idGuild, info.pszGuild,
		info.dwLv1, info.dwLv2, info.dwLv3, info.dwLv4,
		info.nLevel, info.nGuildGold, info.nGuildPxp, info.nWin, info.nLose, info.nSurrender, info.dwLogo,
		info.pszNotice
	);
#endif // __ADDNEWGUILD
	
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


#ifdef __S0709
int CDbManager::GetOneItem( CItemElem* pItemElem, char* pstrItem, int *pLocation )
{
	int IndexItem		= 0;
	IndexItem	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_dwItemId	= (DWORD)GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_bEquip	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nTrade	= GetIntPaFromStr( pstrItem, pLocation );
	GetStrPaFromStr( pstrItem, pItemElem->m_szItemText, pLocation );
	pItemElem->m_nItemNum	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nRepairNumber	= (BYTE)GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nHitPoint	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nMaxHitPoint	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nMaterial	= GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_bStolenGoods	= (BYTE)GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_dwSerialNumber	= (DWORD)GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->SetOption( GetIntPaFromStr( pstrItem, pLocation ) );
	pItemElem->m_bItemResist	= (BYTE)GetIntPaFromStr( pstrItem, pLocation );
	pItemElem->m_nResistAbilityOption	= GetIntPaFromStr( pstrItem, pLocation );
	ItemProp *pProp = prj.GetItemProp( pItemElem->m_dwItemId );
	if( pProp )
	{
		if( pProp->dwItemKind3 == IK3_CLOAK )	// 망토일경우 
			pItemElem->m_idGuild = (u_long)GetIntPaFromStr( pstrItem, pLocation );
	}
	else
	{
		IndexItem = -1;
	}
	
#ifdef __S1201_NEW_SM_CODE
	pItemElem->m_nResistSMItemId = GetIntPaFromStr( pstrItem, pLocation );
#endif // __S1201_NEW_SM_CODE

	pItemElem->m_dwItemType	= 0;
	pItemElem->m_dwObjId		= IndexItem;

	++*pLocation;
	return IndexItem;
}

void CDbManager::GetOneSkill( LPSKILL pSkill, char* pstrSkill, int *pLocation )
{
	pSkill->dwExp	= (DWORD)GetIntPaFromStr( pstrSkill, pLocation );
	pSkill->dwLevel	= (DWORD)GetIntPaFromStr( pstrSkill, pLocation );
	pSkill->dwSkill	= (DWORD)GetIntPaFromStr( pstrSkill, pLocation );
	pSkill->bStop	= (BOOL)GetIntPaFromStr( pstrSkill, pLocation );

	++*pLocation;
}

void CDbManager::GetOneQuest( LPQUEST pQuest, char* pstrQuest, int *pLocation )
{
	pQuest->m_wId	= (WORD)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_nState	= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_wTime	= (WORD)GetIntPaFromStr( pstrQuest, pLocation );
	if( pQuest->m_wId == 0xff )
		pQuest->m_wId = 0xffff;
	++*pLocation;
}

int CDbManager::GetOneCard( CCardElem* pCardElem, char* pstrCard, int *pLocation )
{
	int IndexCard	= GetIntFromStr( pstrCard, pLocation );
	pCardElem->m_dwItemType		= 1;
	pCardElem->m_dwObjId	= IndexCard;
	pCardElem->m_dwItemId	= (DWORD)GetIntFromStr( pstrCard, pLocation );
	pCardElem->m_bEquip		= GetIntFromStr( pstrCard, pLocation );
	pCardElem->m_nTrade		= GetIntFromStr( pstrCard, pLocation );
	GetStrFromStr( pstrCard, pCardElem->m_szItemText, pLocation );
	++*pLocation;
	return IndexCard;
}

int CDbManager::GetOneCube( CCubeElem* pCubeElem, char* pstrItem, int *pLocation )
{
	int IndexCube	= GetIntFromStr( pstrItem, pLocation );
	pCubeElem->m_dwItemType		= 2;
	pCubeElem->m_dwObjId	= IndexCube;
	pCubeElem->m_dwItemId	= (DWORD)GetIntFromStr( pstrItem, pLocation );
	pCubeElem->m_bEquip		= GetIntFromStr( pstrItem, pLocation );
	pCubeElem->m_nTrade		= GetIntFromStr( pstrItem, pLocation );
	GetStrFromStr( pstrItem, pCubeElem->m_szItemText, pLocation );
	++*pLocation;
	return IndexCube;
}
#endif // __S0709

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
///	int nId, nState;
	GUILDQUEST pQuest[MAX_GUILD_QUEST];
	BYTE nQuestSize;

	BEFORESENDDUAL( ar, PACKETTYPE_QUERYGUILDQUEST, DPID_UNKNOWN, DPID_UNKNOWN );
	
	u_long uOffset	= ar.GetOffset();
	ar << static_cast<int>( 0 );	// nCount

	while( SQL_NO_DATA != pQuery->Fetch() )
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
		pQuest[nQuestSize].nId	= pQuery->GetInt( "nId" );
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
	TRACE( "PACKETTYPE_GUILDQUEST\n" );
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
#endif	// __GUILDQUEST0826

#ifdef __SERVERBATTLE0828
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
	#endif	// __GUILDQUEST0826
#endif	// __NEWGUILD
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

#ifdef __MEM_RELEASE1209
int CDbManager::MemRelease( void )
{
	int nRelease	= 0;
	CMover* pMover;
	DWORD dwTickCount	= GetTickCount();
	CMclAutoLock	Lock( m_AddRemoveLock );
	for( map<string, CMover*>::iterator i = m_2Mover.begin(); i != m_2Mover.end(); ++i )
	{
		pMover	= i->second;
		if( pMover->IsReleasable( dwTickCount ) )
		{
			delete pMover;
			m_2Mover.erase( i-- );
			nRelease++;
		}
	}
	WriteError( "MEM//RELEASE//%d", nRelease );
	return nRelease;
}
#endif	// __MEM_RELEASE1209