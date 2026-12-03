#include "StdAfx.h"
#include "defineObj.h"
#include "dbmanager.h"
#include "dploginsrvr.h"
#include "dpcoresrvr.h"
#include "dpdatabasesrvr.h"
#include "..\_Network\Objects\Obj.h"
#include "misc.h"
#include "mytrace.h"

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
	
	//LOG_EVENT_STR @im_idPlayer = '000001',@iserverindex = '00'
	sprintf( lpDbOverlappedPlus->szQuery, "LOG_EVENT_STR @im_idPlayer = '%06d',@iserverindex = '%02d', @im_szName = '%s'", uidPlayer, g_appInfo.dwSys, szName );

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