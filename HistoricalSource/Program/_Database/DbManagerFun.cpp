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

#ifdef __NEWGUILD
#include "party.h"
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

extern const int MAX_TASKBAR; 
extern const int MAX_APPLETTASKBAR; 
extern const int MAX_ITEMTASKBAR;   
extern const char NullStr[2];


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

void CDbManager::GetStrTime( CTime *time, const char *strbuf )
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


// szSrc - 16진수로 변환된 문자열, szDst - ascii문자열, n - szSrc에서 현재작업 index 
void CDbManager::GetStrFromDBFormat( char* szDst, const char* szSrc, int& n )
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

#ifdef __S0105_ACCOUNT_CACHE
void CDbManager::GetBank( BOOL bCache, ACCOUNT_CACHE* AccountCache, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, int nSlot, u_long uidPlayer )
#else // __S0105_ACCOUNT_CACHE
void CDbManager::GetBank( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, int nSlot )
#endif // __S0105_ACCOUNT_CACHE
{
#ifdef __S0105_ACCOUNT_CACHE
	if( !bCache )
	{
#endif // __S0105_ACCOUNT_CACHE
	int CountStr	= 0;
	int itemCount	= 0;
	int	IndexItem	= 0;
	int IndexObjIndex	= 0;
#if defined(__SSVRBANK) || defined(__S0105_ACCOUNT_CACHE)
//	char Bank[3][7500]		= { 0, };
//	char m_apIndexBank[3][512]		= { 0, };
//	char ObjIndexBank[3][512]	= { 0, };
#endif // defined(__SSVRBANK) || defined(__S0105_ACCOUNT_CACHE)

#ifdef __S0105_ACCOUNT_CACHE
//		AccountCache->m_Bank
//		AccountCache->m_dwGoldBank
//		AccountCache->m_idPlayerBank
			
		AccountCache->m_idPlayerBank[nSlot] = uidPlayer;
		u_long	uidPlayerBuf[2];
		uidPlayerBuf[0] = (u_long)qry->GetInt( "m_idPlayer_1" );
		uidPlayerBuf[1] = (u_long)qry->GetInt( "m_idPlayer_2" );
		if( 0 < uidPlayerBuf[0] )
		{
			BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_1" );
			if( nSlotBuf < 3 )
			{
				AccountCache->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[0];
				qry->GetStr( "m_Bank_1", Bank[nSlotBuf] );
				qry->GetStr( "m_apIndex_Bank_1", m_apIndexBank[nSlotBuf] );
				qry->GetStr( "m_dwObjIndex_Bank_1", ObjIndexBank[nSlotBuf] );
				AccountCache->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_1" );
				VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
			}
			else
			{
				Error( "Join::Slot Not. PlayerSlot1 Id = %d", uidPlayer );
			}
		}
		
		if( 0 < uidPlayerBuf[1] )
		{
			BYTE nSlotBuf = (BYTE)qry->GetInt( "playerslot_2" );
			if( nSlotBuf < 3 )
			{
				AccountCache->m_idPlayerBank[nSlotBuf] = uidPlayerBuf[1];
				qry->GetStr( "m_Bank_2", Bank[nSlotBuf] );
				qry->GetStr( "m_apIndex_Bank_2", m_apIndexBank[nSlotBuf] );
				qry->GetStr( "m_dwObjIndex_Bank_2", ObjIndexBank[nSlotBuf] );
				AccountCache->m_dwGoldBank[nSlotBuf]	= qry->GetInt( "m_dwGoldBank_2" );
				VERIFYSTRING( Bank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				VERIFYSTRING( m_apIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
				VERIFYSTRING( ObjIndexBank[nSlotBuf], lpDbOverlappedPlus->AccountInfo.szPlayer );
			}
			else
			{
				Error( "Join::Slot Not. PlayerSlot2 Id = %d", uidPlayer );
			}
		}
		
		qry->GetStr( "m_Bank", Bank[nSlot] );
		qry->GetStr( "m_apIndex_Bank", m_apIndexBank[nSlot] );
		qry->GetStr("m_dwObjIndex_Bank", ObjIndexBank[nSlot] );
		AccountCache->m_dwGoldBank[nSlot]	= qry->GetInt( "m_dwGoldBank" );
		VERIFYSTRING( Bank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
		VERIFYSTRING( m_apIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
		VERIFYSTRING( ObjIndexBank[nSlot], lpDbOverlappedPlus->AccountInfo.szPlayer );
		
		int i = 0;
for( i = 0 ; i < 3 ; ++i )
		{
			if( AccountCache->m_idPlayerBank[i] != 0 )
			{
				CountStr	= 0;
				IndexItem	= 0;			
				while( '$' != Bank[i][CountStr] )
				{
					CItemElem BufItemElem;
					IndexItem = GetOneItem( &BufItemElem, Bank[i], &CountStr );
					if( IndexItem == -1 )
					{
						Error( "Join::Bank : << Not Prop. %d, %d", uidPlayer, BufItemElem.m_dwItemId );
						Error( "Bank = %s", Bank[i] );
					}
					else
					{
						if( IndexItem >= MAX_BANK )
						{
							Error( "Join::Bank : << IndexItem %d, [%d] = %d", uidPlayer, i, IndexItem );
							Error( "Bank = %s", Bank[i] );
							return;
						}
						AccountCache->m_Bank[i].m_apItem[IndexItem] = BufItemElem;
					}
				}
				
				CountStr	= 0;
				itemCount	= 0;
				while( '$' != m_apIndexBank[i][CountStr] )
				{
					AccountCache->m_Bank[i].m_apIndex[itemCount]		= (DWORD)GetIntFromStr( m_apIndexBank[i], &CountStr );
					itemCount++;
				}
				
				CountStr	= 0;
				IndexObjIndex	= 0;
				while( '$' != ObjIndexBank[i][CountStr] )
				{
					AccountCache->m_Bank[i].m_apItem[IndexObjIndex].m_dwObjIndex		= (DWORD)GetIntFromStr( ObjIndexBank[i], &CountStr );
					IndexObjIndex++;
				}
			}
		}
	}
#else // __S0105_ACCOUNT_CACHE	
/*#ifdef __SSVRBANK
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
					Error( "Join::Bank : << Not Prop. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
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
#else // __SSVRBANK*/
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
			Error( "Join::Bank : << Not Prop. %s, %d", pMover->m_szName, BufItemElem.m_dwItemId );
		}
		else
		{
			pMover->m_Bank[nSlot].m_apItem[IndexItem] = BufItemElem;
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
			Error( "Join::Bank : << Not Prop. %s -> %d", pMover->m_szName, pMover->m_Bank.m_apItem[IndexItem].m_dwItemId );
#endif // __XCLOAK614
#endif // __S0709
	}

	char m_apIndex[512]		= { 0, };
	CountStr	= 0;
	itemCount	= 0;
	qry->GetStr( "m_apIndex_Bank", m_apIndex );
	VERIFYSTRING( m_apIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
	while( '$' != m_apIndex[CountStr] )
	{
		pMover->m_Bank[nSlot].m_apIndex[itemCount]		= (DWORD)GetIntFromStr( m_apIndex, &CountStr );
		itemCount++;
	}

	char ObjIndex[512]	= {0,};
	CountStr	= 0;
	IndexObjIndex	= 0;
	qry->GetStr("m_dwObjIndex_Bank", ObjIndex);
	VERIFYSTRING( ObjIndex, lpDbOverlappedPlus->AccountInfo.szPlayer );
	while( '$' != ObjIndex[CountStr] )
	{
		pMover->m_Bank[nSlot].m_apItem[IndexObjIndex].m_dwObjIndex		= (DWORD)GetIntFromStr( ObjIndex, &CountStr );
		IndexObjIndex++;
	}
	pMover->m_dwGoldBank[nSlot]	= qry->GetInt( "m_dwGoldBank" );
//#endif // __SSVRBANK
#endif // __S0105_ACCOUNT_CACHE
}

void CDbManager::GetInventory( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
	int IndexItem	= 0;
	char Inven[12000]	= { 0, };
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
}

void CDbManager::GetEquipment( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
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
}

void CDbManager::GetTaskBar( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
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
}

void CDbManager::GetCardCube( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
#ifndef __OPTIMIZEMOVERITEM1203
	int CountStr	= 0;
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
#endif // __S0709
	}
	
	CountStr	= 0;
	int itemCount	= 0;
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
		pMover->m_Cube.m_apItem[IndexCube].m_dwItemId	= (DWORD)GetIntFromStr( Cube, &CountStr );
		pMover->m_Cube.m_apItem[IndexCube].m_bEquip		= GetIntFromStr( Cube, &CountStr );
		pMover->m_Cube.m_apItem[IndexCube].m_nTrade		= GetIntFromStr( Cube, &CountStr );
		GetStrFromStr( Cube, pMover->m_Cube.m_apItem[IndexCube].m_szItemText, &CountStr );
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
}


void CDbManager::GetBaseCharacter( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus, DWORD dwAuthorization )
{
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
//	pMover->m_dwGold	= (DWORD)qry->GetInt( "m_dwGold" );
	pMover->SetGold( qry->GetInt("m_dwGold") );

	pMover->m_nJob	= (LONG)qry->GetInt( "m_nJob" );
	pMover->m_idparty = (u_long)qry->GetInt( "m_idparty" );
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
	
	int CountStr	= 0;
	char ActMover[50]	= {0,};
	qry->GetStr( "m_pActMover", ActMover );
	pMover->m_pActMover->m_dwState	= (DWORD)GetIntFromStr( ActMover, &CountStr );
	pMover->m_pActMover->m_dwStateFlag	= (DWORD)GetIntFromStr( ActMover, &CountStr );
	
	CountStr	= 0;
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
	pMover->m_dwAuthorization	= (DWORD)dwAuthorization;
	pMover->m_dwMode	= (DWORD)qry->GetInt( "m_dwMode" );
	pMover->m_bPlayer	= 1;
	pMover->m_nDeathExp	= qry->GetExpInteger( "m_nDeathExp" );
	pMover->m_nDeathLevel = qry->GetInt( "m_nDeathLevel" );
}

void CDbManager::GetSkill( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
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
}

void CDbManager::GetJobLv( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
	int IndexJobLv	= 0;
	char JobLv[500]		= {0,};
	qry->GetStr( "m_aJobLv", JobLv );
	VERIFYSTRING( JobLv, pMover->m_szName );
	while( '$' != JobLv[CountStr] )
	{
		pMover->m_aJobLv[IndexJobLv]	= (DWORD)GetIntFromStr( JobLv, &CountStr );
		IndexJobLv++;
	}
}

void CDbManager::GetQuest( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	int CountStr	= 0;
	int IndexQuest	= 0;
	char QuestCnt[3072]		= {0,};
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
		//if( pMover->m_aQuest[IndexQuest].m_wId == 0xff )
		//	pMover->m_aQuest[IndexQuest].m_wId = 0xffff;
#endif // __S0709
		IndexQuest++;
	}
	pMover->m_nQuestSize = IndexQuest;

#ifdef __V050322_CACHEQUEST
	int nQuestSize = IndexQuest;
	CountStr	= 0;
	IndexQuest	= 0;
	char CompleteQuest[1024]		= {0,};
	qry->GetStr( "m_aCompleteQuest", CompleteQuest );
	VERIFYSTRING( CompleteQuest, pMover->m_szName );
	while( '$' != CompleteQuest[CountStr] )
	{
		pMover->m_aCompleteQuest[IndexQuest] = (WORD)GetIntFromStr( CompleteQuest, &CountStr ); 
		IndexQuest++;
	}
	pMover->m_nCompleteQuestSize = IndexQuest;
	// 기존 것중에 완료된것을 완료 배열에 넣는다.
	int i = 0;
for( i = 0; i < nQuestSize; i++ )
	{
		if( pMover->m_aQuest[ i ].m_nState == QS_END )
		{
			int j = 0;
			for( j = 0; j < pMover->m_nCompleteQuestSize; j++ )
			{
				if( pMover->m_aCompleteQuest[ j ] == pMover->m_aQuest[ i ].m_wId )
					break;
			}
			if( j == pMover->m_nCompleteQuestSize )
			{
				pMover->m_aCompleteQuest[ pMover->m_nCompleteQuestSize ] = pMover->m_aQuest[ i ].m_wId;
				pMover->m_nCompleteQuestSize++;
			}
			for( j = i; j < nQuestSize - 1; j++ )
			{
				pMover->m_aQuest[ j ] = pMover->m_aQuest[ j + 1 ];
			}
			nQuestSize--;
			i--;
		}
		else
		{
			int j = 0;
			do
			{
				for( j = i + 1; j < nQuestSize; j++ )
				{
					if( pMover->m_aQuest[ j ].m_wId == pMover->m_aQuest[ i ].m_wId )
						break;
				}
				if( j != nQuestSize )
				{
					for( int k = j; k < nQuestSize - 1; k++ )
					{
						pMover->m_aQuest[ k ] = pMover->m_aQuest[ k + 1 ];
					}
					nQuestSize--;
				}
			} while( j != nQuestSize );
		}
	}
	pMover->m_nQuestSize = nQuestSize;
#endif // __V050322_CACHEQUEST
}

void CDbManager::GetSMMode( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
#ifdef	__SM_CODE_0729SAVE
	int CountStr	= 0;
	int IndexSM	= 0;
	char SMCnt[3072]		= {0,};
	qry->GetStr( "m_dwSMTime", SMCnt );
	if( 0 != strcmp( SMCnt, "NULL" ) ) 
	{
		VERIFYSTRING( SMCnt, pMover->m_szName );
		while( '$' != SMCnt[CountStr] )
		{
			pMover->m_dwSMTime[IndexSM] = (DWORD)GetIntFromStr( SMCnt, &CountStr );
			switch( IndexSM )
			{
			case SM_MAX_HP50:
				{
					pMover->m_nPlusMaxHitPoint = (LONG)GetIntFromStr( SMCnt, &CountStr );
				}
				break;
#ifdef __S1201_NEW_SM_CODE
			case SM_RESIST_ATTACK_LEFT:
				{
					pMover->m_nAttackResistLeft = (BYTE)GetIntFromStr( SMCnt, &CountStr );
				}
				break;
			case SM_RESIST_ATTACK_RIGHT:
				{
					pMover->m_nAttackResistRight = (BYTE)GetIntFromStr( SMCnt, &CountStr );
				}
				break;
			case SM_RESIST_DEFENSE:
				{
					pMover->m_nDefenseResist = (BYTE)GetIntFromStr( SMCnt, &CountStr );
				}
				break;
#endif // __S1201_NEW_SM_CODE
			}
			++IndexSM;
		}			
	}
#endif // __SM_CODE_0729SAVE
}

void CDbManager::GetSKillInfluence( CMover* pMover, CQuery *qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
#ifdef __SSKILLINFLUENCE
	int CountStr	= 0;
	int iSkillIndex = 0;
	char szSKillInfluence[3072]		= {0,};
	qry->GetStr( "SkillInfluence", szSKillInfluence );
	VERIFYSTRING( szSKillInfluence, pMover->m_szName );
	while( '$' != szSKillInfluence[CountStr] )
	{
#ifdef __XITEMBUFF
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].wType = (WORD)GetIntFromStr( szSKillInfluence, &CountStr );
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].wID = (WORD)GetIntFromStr( szSKillInfluence, &CountStr );
#else
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].dwSkill = (DWORD)GetIntFromStr( szSKillInfluence, &CountStr );
#endif
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].dwLevel = (DWORD)GetIntFromStr( szSKillInfluence, &CountStr );
#ifdef __XINFL1005
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].tmCount = GetIntFromStr( szSKillInfluence, &CountStr );
#else
		pMover->m_SkillState.m_aSkillInfluence[iSkillIndex].nCount = GetIntFromStr( szSKillInfluence, &CountStr );
#endif
		++iSkillIndex;
	}			
#endif // __SSKILLINFLUENCE
}

void CDbManager::SaveBank( CMover* pMover, CItemContainer< CItemElem  >*  PlayerBank, char* szBank, char* szapIndex_Bank, char* szdwObjIndex_Bank )
{
	for( int ch = 0; ch < PlayerBank->m_dwItemMax; ch++ )	// 0-504
	{	
		char OneItem[512]	= { 0, };
		if( PlayerBank->m_apItem[ch].IsEmpty() == FALSE )
		{
#ifdef __XCLOAK614
			ItemProp *pProp = prj.GetItemProp( PlayerBank->m_apItem[ch].m_dwItemId );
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
						PlayerBank->m_apItem[ch].m_dwObjId, PlayerBank->m_apItem[ch].m_dwItemId,
						PlayerBank->m_apItem[ch].m_bEquip, 0, PlayerBank->m_apItem[ch].m_szItemText,
						PlayerBank->m_apItem[ch].m_nItemNum, PlayerBank->m_apItem[ch].m_nRepairNumber,
						PlayerBank->m_apItem[ch].m_nHitPoint, PlayerBank->m_apItem[ch].m_nMaxHitPoint,
						PlayerBank->m_apItem[ch].m_nMaterial, PlayerBank->m_apItem[ch].m_bStolenGoods,
						PlayerBank->m_apItem[ch].m_dwSerialNumber, PlayerBank->m_apItem[ch].GetOption(),
#ifdef __UPGRADEBASE
						PlayerBank->m_apItem[ch].m_bItemResist, PlayerBank->m_apItem[ch].m_nResistAbilityOption,
#endif // __UPGRADEBASE
						PlayerBank->m_apItem[ch].m_idGuild
#ifdef __S1201_NEW_SM_CODE
						, PlayerBank->m_apItem[ch].m_nResistSMItemId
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
						PlayerBank->m_apItem[ch].m_dwObjId, PlayerBank->m_apItem[ch].m_dwItemId,
						PlayerBank->m_apItem[ch].m_bEquip, 0, PlayerBank->m_apItem[ch].m_szItemText,
						PlayerBank->m_apItem[ch].m_nItemNum, PlayerBank->m_apItem[ch].m_nRepairNumber,
						PlayerBank->m_apItem[ch].m_nHitPoint, PlayerBank->m_apItem[ch].m_nMaxHitPoint,
						PlayerBank->m_apItem[ch].m_nMaterial, PlayerBank->m_apItem[ch].m_bStolenGoods,
						PlayerBank->m_apItem[ch].m_dwSerialNumber, PlayerBank->m_apItem[ch].GetOption()
#ifdef __UPGRADEBASE
						, PlayerBank->m_apItem[ch].m_bItemResist, PlayerBank->m_apItem[ch].m_nResistAbilityOption
#endif // __UPGRADEBASE
#ifdef __S1201_NEW_SM_CODE
						, PlayerBank->m_apItem[ch].m_nResistSMItemId
#endif // __S1201_NEW_SM_CODE
						);
				}
				strncat( szBank, OneItem, sizeof(OneItem));
			}
			else
				Error( "SavePlayer Bank: << Not Prop %s -> %d", pMover->m_szName, PlayerBank->m_apItem[ch].m_dwItemId );
			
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
		sprintf(Onem_apIndex, "%d/", PlayerBank->m_apIndex[ch]);
		strncat( szapIndex_Bank, Onem_apIndex, sizeof(Onem_apIndex));
		
		char sPerObjIndex[16]	= { 0, };
		sprintf( sPerObjIndex, "%d/", PlayerBank->m_apItem[ch].m_dwObjIndex );
		strcat( szdwObjIndex_Bank, sPerObjIndex );
	}
	strncat( szBank, NullStr, sizeof(NullStr) );
	strncat( szapIndex_Bank, NullStr, sizeof(NullStr) );
	strcat( szdwObjIndex_Bank, NullStr );
}

#ifdef __S0709
int CDbManager::GetOneItem( CItemElem* pItemElem, char* pstrItem, int *pLocation )
{
	int IndexItem		= 0;//17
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
	
	pItemElem->m_idGuild = (u_long)GetIntPaFromStr(pstrItem, pLocation);
#ifdef __S1201_NEW_SM_CODE
	pItemElem->m_nResistSMItemId = GetIntPaFromStr(pstrItem, pLocation);
#endif // __S1201_NEW_SM_CODE

	ItemProp *pProp = prj.GetItemProp( pItemElem->m_dwItemId );
	if( !pProp )
	{
		IndexItem = -1;
	}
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
	pQuest->m_wId				= (WORD)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_nState			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_wTime				= (WORD)GetIntPaFromStr( pstrQuest, pLocation );
#ifdef __V050322_CACHEQUEST
	pQuest->m_nKillNPCNum[0]	= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_nKillNPCNum[1]	= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bPatrol			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve2			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve3			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve4			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve5			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve6			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve7			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
	pQuest->m_bReserve8			= (BYTE)GetIntPaFromStr( pstrQuest, pLocation );
#endif // __V050322_CACHEQUEST

//	if( pQuest->m_wId == 0xff )
//		pQuest->m_wId = 0xffff;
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

#ifdef __MEM_RELEASE1209
int CDbManager::MemRelease( void )
{
    int released = 0;
    const DWORD now = GetTickCount();
    CMclAutoLock cacheLock(m_AddRemoveLock);
    for (map<string, CMover*>::iterator item = m_2Mover.begin(); item != m_2Mover.end(); )
    {
        BOOL dirty;
        {
            CMclAutoLock pendingLock(m_csSavePlayerset);
            dirty = m_savePlayerset.find(item->first) != m_savePlayerset.end();
        }
        // A cache object with a not-yet-journaled dirty update still owns that state.
        if (!dirty && item->second->IsReleasable(now))
        {
            delete item->second;
            item = m_2Mover.erase(item);
            ++released;
        }
        else ++item;
    }
    WriteError("MEM//RELEASE//%d", released);
    return released;
}

#endif	// __MEM_RELEASE1209

BOOL CDbManager::GetRemoveItem( CQuery *pQry, int &nNo, char* pOneItem, int &nItem_Count, int &nAbilityOption, int &nItemResist, int &nResistAbilityOption, char &chState )
{
	nNo = pQry->GetInt( "m_nNo" );									// 유니크 넘버
	pQry->GetStr( "Item_Name", pOneItem );							// 이름
	
	nItem_Count	= pQry->GetInt( "Item_count" );						// 갯수
	nAbilityOption = pQry->GetInt( "m_nAbilityOption" );			// AbilityOption ( + ) Option
	chState = pQry->GetChar( "State" );
	nItemResist = pQry->GetInt( "m_bItemResist" );					// 속성값	
	nResistAbilityOption = pQry->GetInt( "m_nResistAbilityOption" );// 속성에 대한 Option값
	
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
	
	if( nItemResist == -100 )
		nItemResist = 0;
	
	if( nResistAbilityOption == -100 )
		nResistAbilityOption = 0;

	
	return TRUE;
}

#ifdef __S0105_ACCOUNT_CACHE
BOOL CDbManager::RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, int nItem_Count, int nNo, char chState, int nSlot, ACCOUNT_CACHE* AccountCache )
#else // __S0105_ACCOUNT_CACHE
BOOL CDbManager::RemovePenya( CQuery *pQry, char* szSql, CMover* pMover, int nItem_Count, int nNo, char chState, int nSlot )
#endif // __S0105_ACCOUNT_CACHE
{
	if( RemoveItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
		return FALSE;

	if( chState == 'I' )	// Inventory
	{
//		DWORD dwBackUpGold = pMover->m_dwGold;
//		pMover->m_dwGold	-= nItem_Count;
//		if( dwBackUpGold < pMover->m_dwGold )
//		 	pMover->m_dwGold	= dwBackUpGold;
		pMover->AddGold( -nItem_Count, FALSE );
	}
	else					// Bank
	{
#ifdef __S0105_ACCOUNT_CACHE
		DWORD dwBackUpBankGold = AccountCache->m_dwGoldBank[nSlot];
		AccountCache->m_dwGoldBank[nSlot] -= nItem_Count;
		
		if( dwBackUpBankGold < AccountCache->m_dwGoldBank[nSlot] )
			AccountCache->m_dwGoldBank[nSlot]	= 0;
#else // __S0105_ACCOUNT_CACHE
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
#endif // __S0105_ACCOUNT_CACHE
	}

	return TRUE;
}

#ifdef __S0105_ACCOUNT_CACHE
DWORD CDbManager::RemoveItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, char chState, int nSlot, ACCOUNT_CACHE* AccountCache )
#else // __S0105_ACCOUNT_CACHE
DWORD CDbManager::RemoveItem( CQuery *pQry, char* szSql, int nNo, CMover* pMover, char* szItemName, int nItemCount, int nAbilityOption, int nItemResist, int nResistAbilityOption, char chState, int nSlot )
#endif // __S0105_ACCOUNT_CACHE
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
		if( RemoveItemDeleteQuery( pQry, szSql, nNo ) == FALSE )
			return 0;

		if( chState == 'I' )
		{
			dwSerialNumber = RemoveItemInventory( pItemProp, pMover, nAbilityOption, nItemResist, nResistAbilityOption );
		}
		else
		{
#ifdef __S0105_ACCOUNT_CACHE
			dwSerialNumber = RemoveItemBank( pItemProp, pMover, nAbilityOption, nItemResist, nResistAbilityOption, nSlot, AccountCache );
#else // __S0105_ACCOUNT_CACHE
			dwSerialNumber = RemoveItemBank( pItemProp, pMover, nAbilityOption, nItemResist, nResistAbilityOption, nSlot );
#endif // __S0105_ACCOUNT_CACHE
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
	CItemElem *pItemElem = pMover->m_Inventory.GetItem( pItemProp, nAbilityOption, nItemResist, nResistAbilityOption );
	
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

#ifdef __S0105_ACCOUNT_CACHE
DWORD CDbManager::RemoveItemBank( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nSlot, ACCOUNT_CACHE* AccountCache )
#else // __S0105_ACCOUNT_CACHE
DWORD CDbManager::RemoveItemBank( ItemProp* pItemProp, CMover* pMover, int nAbilityOption, int nItemResist, int nResistAbilityOption, int nSlot )
#endif // __S0105_ACCOUNT_CACHE
{
	DWORD dwSerialNumber = 0;
#ifdef __SSVRBANK
#ifdef __S0105_ACCOUNT_CACHE
	CItemElem *pItemElem = AccountCache->m_Bank[nSlot].GetItem( pItemProp, nAbilityOption, nItemResist, nResistAbilityOption );
#else // __S0105_ACCOUNT_CACHE
	CItemElem *pItemElem = pMover->m_Bank[nSlot].GetItem( pItemProp, nAbilityOption, nItemResist, nResistAbilityOption );
#endif // __S0105_ACCOUNT_CACHE

	if( pItemElem != NULL ) // 인벤토리에 아이템이 있음을 검사.
	{
		dwSerialNumber = pItemElem->m_dwSerialNumber;
#ifdef __S0105_ACCOUNT_CACHE
		AccountCache->m_Bank[nSlot].RemoveAt( pItemElem->m_dwObjIndex );
#else // __S0105_ACCOUNT_CACHE
		pMover->m_Bank[nSlot].RemoveAt( pItemElem->m_dwObjIndex );
#endif // __S0105_ACCOUNT_CACHE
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
BOOL CDbManager::IsAbnormalPlayerData( CMover* pMover )
{
	DWORD dwId;
	int nMax	= pMover->m_Inventory.m_dwItemMax;
	int nNumberofIndex	= pMover->m_Inventory.m_dwIndexNum;
	int i = 0;
	for(  i = 0; i < nMax; i++ )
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