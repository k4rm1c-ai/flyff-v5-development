// UserTaskBar.cpp: implementation of the CUserTaskBar class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "UserTaskBar.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CUserTaskBar::CUserTaskBar()
{
	InitTaskBar();
}

CUserTaskBar::~CUserTaskBar()
{

}

void CUserTaskBar::InitTaskBar()
{
	memset( m_aSlotApplet, 0, sizeof( m_aSlotApplet ) );
	memset( m_aSlotItem  , 0, sizeof( m_aSlotItem ) );
	memset( m_aSlotQueue , 0, sizeof( m_aSlotQueue ) );
	m_nActionPoint = 0;
}

void CUserTaskBar::InitTaskBarShorcutKind( DWORD dwShortcutKind )
{
	int i = 0;
	for( i = 0; i < MAX_SLOT_APPLET; i++ )
	{
		if( m_aSlotApplet[i].m_dwShortcut == dwShortcutKind )		// 값이 들어있는지 검사
			memset( &m_aSlotApplet[i], 0, sizeof( SHORTCUT ) );
	}

	for( i = 0; i < MAX_SLOT_ITEM_COUNT; i++ )
	{
		int j = 0;
	for( j = 0; j < MAX_SLOT_ITEM; j++ )
		{
			if( m_aSlotItem[i][j].m_dwShortcut == dwShortcutKind )		// 값이 들어있는지 검사
			{
				memset( &m_aSlotItem[i][j], 0, sizeof( SHORTCUT ) );
			}
		}
	}
	for( i = 0; i < MAX_SLOT_QUEUE; i++ )
	{
		if( m_aSlotQueue[i].m_dwShortcut == dwShortcutKind )		// 값이 들어있는지 검사
		{
			memset( &m_aSlotQueue[i], 0, sizeof( SHORTCUT ) );
		}
	}
}

void CUserTaskBar::Serialize( CAr &ar )
{
	if( ar.IsStoring() )
	{
		int nCount	= 0;
		u_long uOffset	= ar.GetOffset();
		ar << nCount;
		int i = 0;
		for( i = 0; i < MAX_SLOT_APPLET; i++ )
		{
			if( m_aSlotApplet[i].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
			{
				ar << i;
				ar << m_aSlotApplet[i].m_dwShortcut <<	m_aSlotApplet[i].m_dwId << m_aSlotApplet[i].m_dwType;
				ar << m_aSlotApplet[i].m_dwIndex <<	m_aSlotApplet[i].m_dwUserId << m_aSlotApplet[i].m_dwData;
				if( m_aSlotApplet[i].m_dwShortcut == SHORTCUT_CHAT)
					ar.WriteString( m_aSlotApplet[i].m_szString );
				nCount++;
			}
		}
		int nBufSize;
		LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;

		nCount	= 0;
		uOffset	= ar.GetOffset();
		ar << nCount;
		for( i = 0; i < MAX_SLOT_ITEM_COUNT; i++ )
		{
			int j = 0;
	for( j = 0; j < MAX_SLOT_ITEM; j++ )
			{
				if( m_aSlotItem[i][j].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
				{
					ar << i << j;
					ar << m_aSlotItem[i][j].m_dwShortcut <<	m_aSlotItem[i][j].m_dwId << m_aSlotItem[i][j].m_dwType;
					ar << m_aSlotItem[i][j].m_dwIndex << m_aSlotItem[i][j].m_dwUserId << m_aSlotItem[i][j].m_dwData;
					if( m_aSlotItem[i][j].m_dwShortcut == SHORTCUT_CHAT)
						ar.WriteString( m_aSlotItem[i][j].m_szString );
					nCount++;
					
				}

				// m_aSlotItem[i][j]이 유효한 숏컷이라면
//				ar << i << j << m_aSlotItem[i][j]의 필요한 정보 저장
//				if( m_aSlotItem[i][j].m_dwType == SHORTCUT_CHAT )
//					ar.WriteString(
			}
		}
		lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;

		nCount	= 0;
		uOffset	= ar.GetOffset();
		ar << nCount;
		for( i = 0; i < MAX_SLOT_QUEUE; i++ )
		{
			if( m_aSlotQueue[i].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
			{
				ar << i;
				ar << m_aSlotQueue[i].m_dwShortcut << m_aSlotQueue[i].m_dwId << m_aSlotQueue[i].m_dwType;
				ar << m_aSlotQueue[i].m_dwIndex << m_aSlotQueue[i].m_dwUserId << m_aSlotQueue[i].m_dwData;
				nCount++;
			}
			
							// m_aSlotQueue[i]이 유효한 숏컷이라면
//				ar << i << m_aSlotQueue[i]의 필요한 정보 저장
		}
		ar << m_nActionPoint;
		lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;
	}
	else
	{
		// Preserve the previous taskbar until every serialized field is valid.
		CUserTaskBar pending;
		bool appletSeen[MAX_SLOT_APPLET] = { false };
		bool itemSeen[MAX_SLOT_ITEM_COUNT][MAX_SLOT_ITEM] = { false };
		bool queueSeen[MAX_SLOT_QUEUE] = { false };
		int nCount = 0, nIndex = 0, nIndex2 = 0;
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_APPLET )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_APPLET || appletSeen[nIndex] )
			{ ar.OnOverrun(NULL, 0); return; }
			appletSeen[nIndex] = true;
			SHORTCUT& slot = pending.m_aSlotApplet[nIndex];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( slot.m_dwShortcut == SHORTCUT_CHAT )
				ar.ReadString( slot.m_szString, sizeof(slot.m_szString) );
			if( ar.IsOverrun() ) return;
		}
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_ITEM_COUNT * MAX_SLOT_ITEM )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex >> nIndex2;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_ITEM_COUNT || nIndex2 < 0 || nIndex2 >= MAX_SLOT_ITEM || itemSeen[nIndex][nIndex2] )
			{ ar.OnOverrun(NULL, 0); return; }
			itemSeen[nIndex][nIndex2] = true;
			SHORTCUT& slot = pending.m_aSlotItem[nIndex][nIndex2];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( slot.m_dwShortcut == SHORTCUT_CHAT )
				ar.ReadString( slot.m_szString, sizeof(slot.m_szString) );
			if( ar.IsOverrun() ) return;
		}
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_QUEUE )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_QUEUE || queueSeen[nIndex] )
			{ ar.OnOverrun(NULL, 0); return; }
			queueSeen[nIndex] = true;
			SHORTCUT& slot = pending.m_aSlotQueue[nIndex];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( ar.IsOverrun() ) return;
		}
		ar >> pending.m_nActionPoint;
		if( !ar.IsOverrun() ) *this = pending;
	}
}

void CUserTaskBar::SetShortcut( int nIndex, DWORD dwShortcut, DWORD dwType, DWORD dwIndex, DWORD dwId, DWORD dwData, int nWhere )
{
	LPSHORTCUT pShortcut;
	if( nWhere == 0 )
		pShortcut = &m_aSlotApplet[ nIndex ];
	else if( nWhere == 1 )
		pShortcut = &m_aSlotItem[0][ nIndex ];
	else
	{
		Error( "CUserTaskBar::SetShortcut nWhere:%d", nWhere ); 
		return;
	}

//	LPSHORTCUT pShortcut	= &m_aSlotApplet[ nIndex ];
	pShortcut->m_dwShortcut		= dwShortcut   ;
	pShortcut->m_dwType     = dwType;
	pShortcut->m_dwIndex    = dwIndex;
	pShortcut->m_dwId       = dwId;
	pShortcut->m_dwUserId   = 0 ;
	pShortcut->m_dwData     = nWhere;
}
