// WndBase.cpp: implementation of the CWndBase class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "AppDefine.h"
#include "DPClient.h"
extern	CDPClient	g_DPlay;

#include "WndManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CWndTradeCtrl
////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_TRADE 25
CTextureMng CWndTradeCtrl::m_textureMng;

CWndTradeCtrl::CWndTradeCtrl() 
{
	m_nWndColor    = D3DCOLOR_TEMP( 255,  0x5 << 3,  0x5 << 3,  0x5 << 3 );
	m_nFontColor   = D3DCOLOR_TEMP( 255, 255, 255, 255 );
	m_nSelectColor = D3DCOLOR_TEMP( 255, 255, 255, 0   );
	m_nCurSelect = -1;
	m_pFocusItem = NULL;
	m_pItemContainer = NULL;
	m_bDrag = FALSE;
}
CWndTradeCtrl::~CWndTradeCtrl()
{
//	ResetContent();
}
void CWndTradeCtrl::Create( DWORD dwListCtrlStyle, RECT& rect, CWndBase* pParentWnd, UINT nID )
{
	m_dwListCtrlStyle = dwListCtrlStyle;
	CWndBase::Create( m_dwListCtrlStyle|WBS_CHILD, rect, pParentWnd, nID );
}
void CWndTradeCtrl::InitItem( CItemBase** pItemContainer )
{
	m_pItemContainer = pItemContainer;//pItemContainer;
	m_pFocusItem	= NULL;
	/*
#ifndef __ONLINE
	//
	// 소스 아이템을 입력
	//
	int i = 0;
for( i = 0; i < MAX_TRADE; i++ ) 
	{
		//LVITEM* pItems = (LVITEM*)m_aItems.GetAt( m_pItemContainer->m_apIndex[ i ] );
		CItemElem* pItemElem = &m_pItemContainer->m_apItem[ i ] ;
		LPMODELELEM lpModelElem = prj.m_modelMng.m_aaModelElem[ OT_ITEM ].GetAt( pItemElem->m_dwItemId ) ;
		TCHAR szFileName[ 32 ] = _T( "it" );
		_tcscat( szFileName, lpModelElem->m_szName );
		_tcscat( szFileName, _T( ".bmp" ) );
		pItemElem->m_pTexture = m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, szFileName), 0xff000000 );
	
	}
#endif
	*/
//	SetWndRect( GetClientRect() );
}
/*
void CWndTradeCtrl::InitItem( CItemElem* apItem, LPDWORD apItemIdx, LPDWORD pdwNumItem, DWORD dwMaxItem )
{
	
	m_apItem = apItem;
	m_pItemContainer->m_apIndex = apItemIdx;
	m_pdwNumItem = pdwNumItem;
	m_dwMaxItem = dwMaxItem;

	TCHAR	szTitle[3][10] = {_T("아이템"), _T("갯수"), _T("최소")};
	
	LV_COLUMN  pColumn;
	LV_ITEM	   lvitem;
	TCHAR      strNum[32];
	//
	// Report Column을 입력 
	//
	int i = 0;
for( i = 0;  i < 3; i++)
	{
		pColumn.mask = LVCF_FMT | LVCF_SUBITEM | LVCF_TEXT | LVCF_WIDTH;
		pColumn.fmt = LVCFMT_LEFT;
		pColumn.iSubItem = i;
		if( i == 0 )
			pColumn.cx = 120;  // SubItem is twice as large
		else
			pColumn.cx = 30;  // SubItem is twice as large
		pColumn.pszText = szTitle[ i ];	
		InsertColumn( i, &pColumn );  // assumes return value is OK.
	}
	//
	// 소스 아이템을 입력
	//
	for( i = 0; i < m_pItemContainer->m_dwIndexNum; i++ ) 
	{
		//LVITEM* pItems = (LVITEM*)m_aItems.GetAt( m_pItemContainer->m_apIndex[ i ] );
		CItemElem* pItemElem = &m_apItem[ i ] ;
		LPMODELELEM lpModelElem = prj.m_modelMng.m_pModelElem[ OT_ITEM ];
		TCHAR szFileName[ 32 ] = _T( "it" );
		_tcscat( szFileName, lpModelElem[ pItemElem->m_dwItemId ].m_lpszName );
		_tcscat( szFileName, _T( ".bmp" ) );
		pItemElem->m_pTexture = m_textureMng.AddTexture( g_Neuz.m_pd3dDevice, MakePath( DIR_ITEM, szFileName), 0xff000000 );
	
	}
	SetWndRect( GetClientRect() );
}
*/
void CWndTradeCtrl::LoadListBoxScript(LPCTSTR lpFileName) 
{
/*Scanner scanner;
 	if(scanner.Load(lpFileName) == FALSE)
		return;
	scanner.GetToken(); // keyword
	do {
		InterpriteScript(scanner,m_listItemArray);
		scanner.GetToken(); // keyword
	} while(scanner.tok != FINISHED);
	*/
}	
void CWndTradeCtrl::OnInitialUpdate()
{
	//CSize size = m_pSprPack->GetAt(13)->GetSize();
	//CRect rect = GetClientRect();
	//rect.left = rect.right - size.cx;
	//CRect rect = GetWindowRect();
	//rect.right += 5;
	//m_wndScrollBar.AddWndStyle( WBS_DOCKING );
	//m_wndScrollBar.Create( BSBS_VERT, rect, this, 1000 );//,m_pSprPack,-1);
}
void CWndTradeCtrl::OnDraw(C2DRender* p2DRender) 
{
	if( !m_pItemContainer )
		return;

	CRect rect = GetClientRect();

	CPoint pt( 3, 3 );
	//
	// 아이콘 출력
	// CCtrllist
	if( 1 ) //m_dwListCtrlStyle == WLVS_ICON )
	{
		CRect rect = GetClientRect();
		int nWidth = rect.Width() / 32;
		int nHeight = rect.Height() / 32;

/*
		int i = 0;
for( i = 1; i < 5; i++ )
		{
			p2DRender->RenderLine( CPoint( 0, i * 32 ), CPoint( rect.Width(), i * 32 ), 0x30ffffff );
		}
		for( i = 1; i < 5; i++ )
		{
			p2DRender->RenderLine( CPoint( i * 32, 0 ), CPoint( i * 32, rect.Height() ), 0x30ffffff );
		}
		*/
		int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
		{
			int x = i % 5;
			int y = i / 5;
			CItemBase* pItemBase = m_pItemContainer[ i ];
			if( pItemBase )
			{
				pItemBase->m_pTexture->Render( p2DRender, CPoint( x * 32, y * 32 ) );
				CRect rectHittest = CRect( x * 32, y * 32 + 3, x * 32 + 32, y * 32 + 32 + 3);
				CPoint point = GetMousePoint();
				if( rectHittest.PtInRect( point ) )
				{
					CPoint point2 = point;
					ClientToScreen( &point2 );
					ClientToScreen( &rectHittest );

					g_WndMng.PutToolTip_Item( pItemBase, point2, &rectHittest );
				}
				if( i == m_nCurSelect )
					p2DRender->RenderRect( CRect( x * 32, y * 32, x * 32 + 32 - 2, y * 32 + 32 - 2 ), 0xffffffff );

				if( pItemBase->m_dwItemType == ITYPE_ITEM )
				{
					CItemElem* pItemElem = (CItemElem*)pItemBase;
					if( pItemElem->GetProp()->dwPackMax > 1 )
					{
#ifdef __ITEMNUM1025
						short m_nItemNum	= pItemElem->m_nItemNum;
#else	// __ITEMNUM1025
						BYTE m_nItemNum = pItemElem->m_nItemNum;
#endif	// __ITEMNUM1025
						if( pItemBase->m_nTrade > 0 )
						{
							m_nItemNum = pItemBase->m_nTrade;																		
						}
						TCHAR szTemp[ 32 ];
						_stprintf( szTemp, "%d", m_nItemNum );
						CSize size = p2DRender->m_pFont->GetTextExtent( szTemp );
						p2DRender->TextOut( x * 32 + 32 - size.cx, y * 32 + 32 - size.cy, szTemp, 0xff1010ff );
					}
				}

			}
		}
	/*
		// 스크롤바 관련   
		int nPage = nHeight;
		int nRange = MAX_TRADEontainer->m_dwIndexNum / nWidth;// - nPage;
		m_wndScrollBar.SetScrollRange( 0, nRange );
		m_wndScrollBar.SetScrollPage( nPage );

		pt.y = 0;
		pt.y += m_wndScrollBar.GetScrollPos() * nWidth;
		int i = 0;
for( i = pt.y; i < MAX_TRADE; i++ ) 
		{
			int x = ( i - pt.y ) % nWidth;
			int y = ( i - pt.y ) / nWidth;
			CItemBase* pItemElem = &m_pItemContainer[ i ];
			
			
			if( pItemElem->m_bEquip )
				g_2DRender.RenderFillRect( CRect( x * 32, y * 32, x * 32 + 32 - 2, y * 32 + 32 - 2 ), D3DCOLOR_XRGB( 0x80, 0, 0 ) );
			pItemElem->m_pTexture->Render( p2DRender, CPoint( x * 32, y * 32 ) );
			if( i == m_nCurSelect )
				p2DRender->RenderRect( CRect( x * 32, y * 32, x * 32 + 32 - 2, y * 32 + 32 - 2 ), 0xffffffff );
				

		}
		*/
	}
}
void CWndTradeCtrl::OnLButtonUp( UINT nFlags, CPoint point )
{
	ReleaseCapture();
	m_bDrag = FALSE;

	if(	CWndBase::m_GlobalShortcut.m_dwShortcut != SHORTCUT_NONE )
	{
	}
	CPoint pt( 3, 3 );
	CRect rect;

	//
	// 아이콘 
	//
	if( 1 ) //m_dwListCtrlStyle == WLVS_ICON )
	{
		CRect rect = GetClientRect();
		int nWidth = rect.Width() / 32;
		int nHeight = rect.Height() / 32;
		pt.y = 0;
		//pt.y += m_wndScrollBar.GetScrollPos() * nWidth;
		int i = 0;
for( i = pt.y; i < MAX_TRADE; i++ ) 
		{
			int x = ( i - pt.y ) % nWidth;
			int y = ( i - pt.y ) / nWidth;
			CItemBase* pItemElem = m_pItemContainer[ i ];
			/*
			rect.SetRect( x * 32, y * 32, x * 32 + 32, y * 32 + 32 );
			if( rect.PtInRect( point ) )
			{
				if( m_pFocusItem == pItemElem )
				{
					// 부모가 차일드 윈도가 아니어야 OnCommand 메시지를 받는다.
					CWndBase* pWnd = m_pParentWnd;
					pWnd->OnChildNotify( WNM_SELCHANGE, m_nIdWnd, (LRESULT*)m_pFocusItem ); 
					return;
				}
			}
			*/
		}
	}
}
void CWndTradeCtrl::OnMouseMove(UINT nFlags, CPoint point)
{
	if( m_bDrag == FALSE )
		return;
//	TRACE( " hello \n" );
	m_bDrag = FALSE;
	CPoint pt( 3, 3 );
	CRect rect;
	//if( m_rect.PtInRect( point ) )
	//{
	/*
		CItemBase* pItemElem = &m_pItemContainer[ m_nCurSelect ];
		pShortcut->m_dwType  = SHORTCUT_ITEM;
		pShortcut->m_dwIndex = m_nCurSelect;//(DWORD)pItemElem;//->m_dwItemId;
		pShortcut->m_dwData = pItemElem->m_dwObjId;//(DWORD)pItemElem;
		pShortcut->m_pTexture = pItemElem->m_pTexture;
		_tcscpy( pShortcut->m_szString, prj.GetItemProp( pItemElem->m_dwItemId )->szName);
	//}
	*/
}
BOOL CWndTradeCtrl::OnDropIcon( LPSHORTCUT pShortcut, CPoint point )
{
	CWndTradeGold* pWndTradeGold	= (CWndTradeGold*)g_WndMng.GetWndBase( APP_TRADE_GOLD );
	if( pWndTradeGold != NULL )
		return TRUE;
	int nDstId = -1;
	CRect rect = GetClientRect();
	int nWidth = rect.Width() / 32;
	int nHeight = rect.Height() / 32;
	CPoint pt( 3, 3 );

	if( pShortcut->m_dwType == ITYPE_ITEM && pShortcut->m_dwData == 0 )
	{
		
		CWndBase* pParent = (CWndBase*)GetParentWnd();
		pParent->OnChildNotify( WIN_ITEMDROP, m_nIdWnd, (LRESULT*)pShortcut ); 
		return TRUE;
	}
	else
	{
		CItemBase* pItemBase 
			= g_pPlayer->GetItemId( pShortcut->m_dwType, pShortcut->m_dwId );
		if( pItemBase ) 
		{
			if( ( (CItemElem*)pItemBase )->m_nItemNum > 1 )
			{
				int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
				{
					int x = i % 5;
					int y = i / 5;
					rect.SetRect( x * 32, y * 32, x * 32 + 32, y * 32 + 32 );
					if( rect.PtInRect( point ) && m_pItemContainer[ i ] == NULL )
					{
						pShortcut->m_dwData = i + 100;
						CWndBase* pParent = (CWndBase*)GetParentWnd();
						pParent->OnChildNotify( WIN_ITEMDROP, m_nIdWnd, (LRESULT*)pShortcut ); 
					}
				}
				return TRUE;
			}
		}
	}

	int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
	{
		int x = i % 5;
		int y = i / 5;
		rect.SetRect( x * 32, y * 32, x * 32 + 32, y * 32 + 32 );
		if( rect.PtInRect( point ) && m_pItemContainer[ i ] == NULL )
		{
#ifdef __ONLINE
			g_DPlay.SendTradePut( i, pShortcut->m_dwType, pShortcut->m_dwId );
			return TRUE;
#else
			/*
			CItemBase* pItemBase 
				= g_pPlayer->GetItemId( pShortcut->m_dwType, pShortcut->m_dwId );
			m_pItemContainer[ i ] = pItemBase;
			if( pItemBase )
				pItemBase->m_bTrade = TRUE;
				*/
			return TRUE;
#endif
		}
	}
	return TRUE;
}

void CWndTradeCtrl::OnLButtonDown( UINT nFlags, CPoint point )
{
	CPoint pt( 3, 3 );
	CRect rect;
	//
	// 아이콘 출력
	//
	if( 1 ) //m_dwListCtrlStyle == WLVS_ICON )
	{
		CRect rect = GetClientRect();
		int nWidth = rect.Width() / 32;
		int nHeight = rect.Height() / 32;
		pt.y = 0;
		//pt.y += m_wndScrollBar.GetScrollPos() * nWidth;
		int i = 0;
for( i = pt.y; i < MAX_TRADE; i++ ) 
		{
			int x = ( i - pt.y ) % nWidth;
			int y = ( i - pt.y ) / nWidth;
			/*
			CItemElem* pItemElem = &m_pItemContainer->m_apItem[ m_pItemContainer->m_apIndex[ i ] ] ;
			rect.SetRect( x * 32, y * 32, x * 32 + 32, y * 32 + 32 );
			if( rect.PtInRect( point ) )
			{
				m_nCurSelect = i;
				m_pFocusItem = pItemElem;
				m_bDrag = TRUE;
				m_rect = rect;
				SetCapture();
				TRACE( "Down \n");
				break;
			}
			*/
		}
	}
}
void CWndTradeCtrl::OnRButtonUp( UINT nFlags, CPoint point )
{
	CRect rect = GetClientRect();
	int i = 0;
for( i = 0; i < MAX_TRADE; i++ )
	{
		int x = i % 5;
		int y = i / 5;
		rect.SetRect( x * 32, y * 32, x * 32 + 32, y * 32 + 32 );
		if( rect.PtInRect( point ) )
		{
			CItemBase* pItemBase = m_pItemContainer[ i ];
			if( pItemBase )
			{
#ifdef __ONLINE
//				g_DPlay.SendTradePull( i );
#else
				//pItemBase->m_bTrade = FALSE;
				//m_pItemContainer[ i ] = NULL;
#endif
			}
			return;
		}
	}
}
void CWndTradeCtrl::OnRButtonDown( UINT nFlags, CPoint point )
{
}
void CWndTradeCtrl::OnLButtonDblClk( UINT nFlags, CPoint point )
{
/*
	if( m_pFocusItem )
	{
//		CCtrl* pCtrl = (CCtrl*)g_World.GetObjFocus();
		CCtrl* pCtrl = (CCtrl*)g_WorldMng.Get()->GetObjFocus();
		DWORD dwObjId = NULL_ID;
		if( pCtrl && pCtrl->GetType() != OT_OBJ )
			dwObjId = pCtrl->GetId();
		g_pPlayer->SendActMsg( OBJMSG_USEITEM, m_pFocusItem->m_dwObjId, dwObjId );
	}
*/
}
void CWndTradeCtrl::OnRButtonDblClk( UINT nFlags, CPoint point)
{
}
void CWndTradeCtrl::OnSize( UINT nType, int cx, int cy )
{
//	m_string.Reset( g_2DRender.m_pFont, &GetClientRect() );

	CRect rect = GetWindowRect();
	rect.left = rect.right - 15;
	//m_wndScrollBar.SetWndRect( rect );

	CWndBase::OnSize( nType, cx, cy);
}
void CWndTradeCtrl::SetWndRect( CRect rectWnd, BOOL bOnSize )
{
	m_rectWindow = rectWnd;
	m_rectClient = m_rectWindow;
	m_rectClient.DeflateRect( 3, 3 );

	if( m_pItemContainer ) 
	{
	}
	if( bOnSize )
		OnSize( 0, m_rectClient.Width(), m_rectClient.Height() );
}
void CWndTradeCtrl::PaintFrame( C2DRender* p2DRender )
{
	CRect rect = GetWindowRect();
	//g_Theme.RenderWndTextFrame( p2DRender, &rect );
	DWORD dwColor1 = D3DCOLOR_ARGB( 100, 0, 0,  0 );//D3DCOLOR_TEMP( 255,   0,   0,  50 );//
	DWORD dwColor2 = D3DCOLOR_ARGB( 255, 240, 240,  240 );//D3DCOLOR_TEMP( 255,  80,  80, 120 );//
	DWORD dwColor3 = D3DCOLOR_ARGB( 100, 200, 200,  200 );//D3DCOLOR_TEMP( 255,  80,  80, 120 );//

	p2DRender->RenderFillRect ( rect, dwColor1 );
	p2DRender->RenderRoundRect( rect, dwColor2 );
	rect.DeflateRect( 1 , 1 );
	p2DRender->RenderRect( rect, dwColor2 );
	rect.DeflateRect( 1 , 1 );
	p2DRender->RenderRect( rect, dwColor3 );


	
}
BOOL CWndTradeCtrl::OnEraseBkgnd( C2DRender* p2DRender )
{
	return TRUE;
}
BOOL CWndTradeCtrl::SetItem( const LVITEM* pItem )
{
	if( pItem->iItem < m_aItems.GetSize() && m_aItems.GetAt( pItem->iItem ) == NULL ) 
		return FALSE; // 존재하지 않는다.
	LVITEM* pItems = (LVITEM*)m_aItems.GetAt( pItem->iItem );
	memcpy( &pItems[ pItem->iSubItem ], pItem, sizeof( LVITEM ) );
	pItems[ pItem->iSubItem ].pszText = new _TCHAR[ _tcslen( pItem->pszText ) + sizeof( _TCHAR ) ];
	_tcscpy( pItems[ pItem->iSubItem ].pszText, pItem->pszText );
	return TRUE;
}
int CWndTradeCtrl::InsertItem( const LVITEM* pItem )
{
	if( pItem->iItem < m_aItems.GetSize() && m_aItems.GetAt( pItem->iItem ) ) 
		return -1; // 이미 존재한다.
	LVITEM* pNewItems = new LVITEM[ 3 ]; // m_aColumns.GetSize()
	memcpy( &pNewItems[ pItem->iSubItem ], pItem, sizeof( LVITEM ) );
	pNewItems[ pItem->iSubItem ].pszText = new _TCHAR[ _tcslen( pItem->pszText ) + sizeof( _TCHAR ) ];
	_tcscpy( pNewItems[ pItem->iSubItem ].pszText, pItem->pszText );
	m_aItems.SetAtGrow( pItem->iItem, (void*)pNewItems );
	return pItem->iItem;
}
int CWndTradeCtrl::GetItemCount() const
{
	return m_aItems.GetSize();
}
int CWndTradeCtrl::InsertColumn( int nCol, const LVCOLUMN* pColumn )
{
	LVCOLUMN* pNewColumn = new LVCOLUMN;
	memcpy( pNewColumn, pColumn, sizeof( LVCOLUMN ) );
	pNewColumn->pszText = new _TCHAR[ _tcslen( pColumn->pszText ) ];
	_tcscpy( pNewColumn->pszText, pColumn->pszText );
	if( nCol < m_aColumns.GetSize() && m_aColumns.GetAt( nCol ) ) 
		return -1; // 이미 존재한다.
	m_aColumns.SetAtGrow( nCol, (void*)pNewColumn );
	// 컬럼 버튼 생성 
	/*
	CPtrArray m_aWndColumns;
	CRect rect;// = GetWindowRect();
	CWndButton* pWndButton = new CWndButton;
	pWndButton->AddWndStyle( WBS_DOCKING );
	rect = CRect( 0, 0, pColumn->cx, 20 );
	if( nCol )
	{
		LVCOLUMN* pNewColumn = (LVCOLUMN*)m_aColumns.GetAt( nCol - 1 );
		if( 
		i
	}
	pWndButton->Create( pColumn->pszText, 0, rect , this, nCol );
	m_aWndColumns.SetAtGrow( nCol, pWndButton );
	*/
	return nCol;
}

