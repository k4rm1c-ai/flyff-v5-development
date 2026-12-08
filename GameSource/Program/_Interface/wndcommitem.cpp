#include "stdafx.h"
#include "defineText.h"
#include "AppDefine.h"
#include "WndCommItem.h"
#include "ScrollPortV1.h"
#include "DurationCancelV1.h"
#include "DPClient.h"
extern	CDPClient	g_DPlay;
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifdef __SM_CODE_0729

/****************************************************
  WndId : APP_COMM_ITEM - 상용 ITEM 지속일자
  CtrlId : WIDC_TABCTRL1 - 
****************************************************/

CWndCommItem::CWndCommItem() 
{ 
} 
CWndCommItem::~CWndCommItem() 
{ 
} 
void CWndCommItem::OnDraw( C2DRender* p2DRender ) 
{ 
} 
void CWndCommItem::OnInitialUpdate() 
{ 
#ifdef __TAIWAN__
	Destroy();
#endif // __TAIWAN__

	CWndNeuz::OnInitialUpdate();
    SetTitle("Duration"); 
	// 여기에 코딩하세요

	CWndTabCtrl* pWndTabCtrl = (CWndTabCtrl*)GetDlgItem( WIDC_TABCTRL1 );
	CRect rect = GetClientRect();
	rect.left = 5;
	rect.top = 0;
	m_wndCommItemCtrl.Create( WBS_CHILD | WBS_NODRAWFRAME, rect, pWndTabCtrl, APP_COMM_ITEM );


	WTCITEM tabTabItem;
	
	tabTabItem.mask = WTCIF_TEXT | WTCIF_PARAM;
	tabTabItem.pszText = prj.GetText( TID_TOOLTIP_ITEMTIME );
	tabTabItem.pWndBase = &m_wndCommItemCtrl;
	pWndTabCtrl->InsertItem( 0, &tabTabItem );

	// 윈도를 중앙으로 옮기는 부분.
	CRect rectRoot = m_pWndRoot->GetLayoutRect();
	CRect rectWindow = GetWindowRect();
	CPoint point( rectRoot.right - rectWindow.Width(), 110 );
	Move( point );
	MoveParentCenter();
} 
// 처음 이 함수를 부르면 윈도가 열린다.
BOOL CWndCommItem::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
#ifndef __SDEBUG
#if defined(__INTERNALSERVER) || defined(__TESTSERVER)
	if( g_Neuz.m_bDeveloper == FALSE )
	{
		g_WndMng.PutString( prj.GetText(TID_GAME_NOTCHARGEDSERVER), NULL, prj.GetTextColor(TID_GAME_NOTCHARGEDSERVER) );
		Destroy();
		return FALSE;
	}
#endif //defined(__INTERNALSERVER) || defined(__TESTSERVER)	
#endif // __SDEBUG
	
	// Daisy에서 설정한 리소스로 윈도를 연다.
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_COMM_ITEM, 0, CPoint( 0, 0 ), pWndParent );
} 
/*
  직접 윈도를 열때 사용 
BOOL CWndCommItem::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{ 
	CRect rectWindow = m_pWndRoot->GetWindowRect(); 
	CRect rect( 50 ,50, 300, 300 ); 
	SetTitle( _T( "title" ) ); 
	return CWndNeuz::Create( WBS_THICKFRAME | WBS_MOVE | WBS_SOUND | WBS_CAPTION, rect, pWndParent, dwWndId ); 
} 
*/
BOOL CWndCommItem::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 
void CWndCommItem::OnSize( UINT nType, int cx, int cy ) \
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 
void CWndCommItem::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 
} 
void CWndCommItem::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 
} 
BOOL CWndCommItem::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{ 
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 






///////////////////////////////////////////////////////////////////////////////////////////////////////////
// CWndPartyCtrl
////////////////////////////////////////////////////////////////////////////////////////////////////////////

CWndCommItemCtrl::CWndCommItemCtrl() 
{
	m_pVBGauge = NULL;
	pWndWorld = NULL;
	memset( m_dwDraw, 0, sizeof( int ) * SM_MAX );
	m_nMaxDraw = 0;
    m_nFontHeight = 41;
}
CWndCommItemCtrl::~CWndCommItemCtrl()
{
	DeleteDeviceObjects();
}

void CWndCommItemCtrl::Create( DWORD dwListCtrlStyle, RECT& rect, CWndBase* pParentWnd, UINT nID )
{
	m_dwListCtrlStyle = dwListCtrlStyle;
	CWndBase::Create( WBS_CHILD, rect, pParentWnd, nID );
}

void CWndCommItemCtrl::LoadListBoxScript(LPCTSTR lpFileName) 
{
}	
void CWndCommItemCtrl::InterpriteScript(CScanner& scanner,CPtrArray& ptrArray) 
{
}
HRESULT CWndCommItemCtrl::RestoreDeviceObjects()
{
	CWndBase::RestoreDeviceObjects();
	if( m_pVBGauge == NULL )
		return m_pApp->m_pd3dDevice->CreateVertexBuffer( sizeof( TEXTUREVERTEX2 ) * 3 * 6, D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, D3DFVF_TEXTUREVERTEX2, D3DPOOL_DEFAULT, &m_pVBGauge, NULL );
	return S_OK;
}
HRESULT CWndCommItemCtrl::InvalidateDeviceObjects()
{
	CWndBase::InvalidateDeviceObjects();
    SAFE_RELEASE( m_pVBGauge );
	return S_OK;
}
HRESULT CWndCommItemCtrl::DeleteDeviceObjects()
{
	CWndBase::DeleteDeviceObjects();
	SAFE_RELEASE( m_pVBGauge );
	return S_OK;
}
void CWndCommItemCtrl::OnInitialUpdate()
{
	CRect rect = GetWindowRect();
	m_wndScrollBar.AddWndStyle( WBS_DOCKING );
	m_wndScrollBar.Create( WBS_VERT, rect, this, 1000 );//,m_pSprPack,-1);
	m_nFontHeight = 41;

	pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );

	RestoreDeviceObjects();
	m_texGauEmptyNormal.LoadTexture( m_pApp->m_pd3dDevice, MakePath( DIR_THEME, "GauEmptySmall.bmp" ), 0xffff00ff, TRUE );
	m_texGauFillNormal.LoadTexture( m_pApp->m_pd3dDevice, MakePath( DIR_THEME, "GauFillSmall.bmp" ), 0xffff00ff, TRUE );
}
void CWndCommItemCtrl::OnMouseWndSurface( CPoint point )
{
	CPoint pt( 3, 3 );
	
	if( NULL == pWndWorld )
	{
		pWndWorld = (CWndWorld*)g_WndMng.GetWndBase( APP_WORLD );
		return;
	}
	
	int nCountinueCount = 0;
	int i = 0;
for( i = 0; i < m_nMaxDraw; i++ ) 
	{
		int x = 0, nWidth = m_rectClient.Width();// - 1;

//		int nRang = m_wndScrollBar.GetScrollPos() + i + nCountinueCount;

		CRect rectHittest = CRect( x + 3, pt.y, x + 3 + nWidth, pt.y + m_nFontHeight );// pt.x, pt.y+ 12, pt.x + m_rectWindow.Width() - m_wndScrollBar.GetClientRect().Width(), pt.y + m_nFontHeight+ 12 );

		if( rectHittest.PtInRect( point ) )
		{
			ClientToScreen( &point );
			ClientToScreen( &rectHittest );

//			if( nRang < SM_MAX )
			{

				ItemProp* pItem = prj.GetItemProp( g_AddSMMode.dwSMItemID[m_dwDraw[i]] );
				if( pItem )
				{
					CEditString str;
					CString strTemp;
					CString strEnter = '\n';
					str.AddString( pItem->szName, 0xff0000ff );
					str += strEnter;
					if( pItem->dwCircleTime == 1 )
					{
#ifdef __S050524_SM_ITEM
						strTemp.Format( prj.GetText( TID_GAME_COND_USE ) );	// 지속시간 : 
						str += strTemp;
#endif // __S050524_SM_ITEM
					}
					else
					{
						CTimeSpan ct( pItem->dwCircleTime );
						strTemp.Format( prj.GetText( TID_TOOLTIP_ITEMTIME ) );	// 지속시간 : 
						str += strTemp;
						strTemp.Format( " : " );
						str += strTemp;
						strTemp.Format( prj.GetText( TID_TOOLTIP_DATE ), ct.GetDays(), ct.GetHours(), ct.GetMinutes(), ct.GetSeconds() );	// 지속시간 : 
						str += strTemp;
					}

/*					if( 0 < ct.GetDays() )
					{
						strTemp.Format( "%d일 ", ct.GetDays() );
						str += strTemp;
					}
					if( 0 < ct.GetHours() )
					{
						strTemp.Format( "%d시 ", ct.GetHours() );
						str += strTemp;
					} 
					if( 0 < ct.GetMinutes() )
					{
						strTemp.Format( "%d분 ", ct.GetMinutes() );
						str += strTemp;
					}
					if( 0 < ct.GetSeconds() )
					{
						strTemp.Format( "%d초 ", ct.GetSeconds() );
						str += strTemp;
					}
*/					str += strEnter;
					strTemp.Format( prj.GetText( TID_TOOLTIP_USE ), pItem->szCommand );	// 용도 :
					str += strTemp;
					g_toolTip.PutToolTip( g_AddSMMode.dwSMItemID[m_dwDraw[i]], str, rectHittest, point, 0 );
				}
			}
		}
		pt.y += m_nFontHeight;
	}
}

// World sends remaining seconds for both wall-clock and online timers.
static CString CompactEffectTime(DWORD value)
{
    CString result,part;
    if(value>=86400){part.Format("%ud ",value/86400);result+=part;value%=86400;}
    if(value>=3600){part.Format("%uh ",value/3600);result+=part;value%=3600;}
    part.Format("%um %02us",value/60,value%60);result+=part;
    return result;
}
#ifdef __ONLINE
// Native modal confirmation. Store value identities, never a pointer to the
// duration window or an item, and only dispatch the already supported cancel
// command after an explicit affirmative click.
class CWndDurationCancelConfirmV1 : public CWndMessageBox
{
    DWORD m_owner,m_object,m_time,m_opened;
    int m_slot;
    CString m_message;
    DWORD m_item;
public:
    CWndDurationCancelConfirmV1(int slot,DWORD item,LPCTSTR name):
        m_owner(g_pPlayer->m_idPlayer),m_object(g_pPlayer->GetId()),
        m_time(g_pPlayer->m_dwSMTime[slot]),m_opened(GetTickCount()),m_slot(slot),m_item(item)
    {
        m_message.Format("Remove %s? The remaining duration will be lost.",name);
    }
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD=0)
    {
        if(!CWndMessageBox::Initialize(m_message,parent,MB_YESNO))return FALSE;
        SetTitle("Remove duration");
        CWndBase* yes=GetDlgItem(IDYES);CWndBase* no=GetDlgItem(IDNO);
        if(yes){yes->SetTitle("Yes");yes->SetDefault(FALSE);}
        if(no){no->SetTitle("No");no->SetDefault(TRUE);no->SetFocus();}
        return TRUE;
    }
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result)
    {
        if(id==IDYES||id==IDNO){
            if(message!=WNM_CLICKED)return TRUE;
            const DWORD elapsed=GetTickCount()-m_opened;
            const bool valid=id==IDYES&&m_time&&elapsed<=30000&&IsValidObj(g_pPlayer)&&
                g_pPlayer->m_idPlayer==m_owner&&g_pPlayer->GetId()==m_object&&
                g_DPlay.m_fConn&&g_pPlayer->m_dwSMTime[m_slot]&&
                g_pPlayer->m_dwSMTime[m_slot]<=m_time&&
                m_time-g_pPlayer->m_dwSMTime[m_slot]<=elapsed/1000+3;
            if(valid&&DurationCancelV1::Cancellable(m_slot)&&g_AddSMMode.dwSMItemID[m_slot]==m_item){
                CString command;command.Format("/cancelduration %d %u %u",m_slot,m_item,g_pPlayer->m_dwSMTime[m_slot]);
                g_DPlay.SendChat(command);
            }
            else if(id==IDYES)g_WndMng.PutString("Duration changed. Please select the effect again.");
            m_time=0;Destroy();return TRUE;
        }
        return CWndMessageBox::OnChildNotify(message,id,result);
    }
};
#endif
void CWndCommItemCtrl::CancelAmpRow(CPoint point)
{
#ifdef __ONLINE
    if(!g_pPlayer || m_nFontHeight<=0 || point.y<3 ||
       point.x<0 || point.x>=GetClientRect().Width()-15)return;
    const int row=(point.y-3)/m_nFontHeight;
    const int rows=max(1,(GetClientRect().Height()-6)/m_nFontHeight);
    if(row<0||row>=rows||row>=SM_MAX||row>=m_nMaxDraw)return;
    int slot=-1,ordinal=0;const int wanted=max(0,m_wndScrollBar.GetScrollPos())+row;
    for(int i=0;i<SM_MAX;++i){
        if(!g_pPlayer->m_dwSMTime[i]||!prj.GetItemProp(g_AddSMMode.dwSMItemID[i]))continue;
        if(ordinal++==wanted){slot=i;break;}
    }
    if(slot<0||slot>=SM_MAX||!g_pPlayer->m_dwSMTime[slot])return;
    if(slot!=m_dwDraw[row]){g_WndMng.PutString("Duration changed. Please select the effect again.");return;}
    if(!DurationCancelV1::Cancellable(slot)){
        g_WndMng.PutString("This effect cannot be removed manually.");return;
    }
    const DWORD item=g_AddSMMode.dwSMItemID[slot];
    ItemProp* prop=prj.GetItemProp(item);
    if(!prop||prop->dwCircleTime<=1)return;
    if(CWndBase* modal=g_WndMng.GetWndBase(APP_MESSAGEBOX)){if(modal->IsVisible()&&!modal->IsDestroy()){modal->SetFocus();return;}}
    g_WndMng.OpenCustomBox(NULL,new CWndDurationCancelConfirmV1(slot,item,prop->szName));
#endif
}
void CWndCommItemCtrl::OnLButtonDblClk(UINT nFlags,CPoint point)
{
    CancelAmpRow(point);
}
void CWndCommItemCtrl::OnRButtonUp(UINT nFlags,CPoint point)
{
    CancelAmpRow(point);
}
void CWndCommItemCtrl::OnDraw( C2DRender* p2DRender )
{
    m_nMaxDraw=0;
    pWndWorld=(CWndWorld*)g_WndMng.GetWndBase(APP_WORLD);
    if(!pWndWorld || !g_pPlayer)return;
    const int first=max(0,m_wndScrollBar.GetScrollPos());
    const int rows=max(1,(GetClientRect().Height()-6)/m_nFontHeight);
    int ordinal=0;
    for(int i=0;i<SM_MAX && m_nMaxDraw<rows;++i)
    {
        if(!g_pPlayer->m_dwSMTime[i])continue;
        ItemProp* pItem=prj.GetItemProp(g_AddSMMode.dwSMItemID[i]);
        if(!pItem)continue;
        if(ordinal++<first)continue;
        const int y=3+m_nMaxDraw*m_nFontHeight;
        CTexture* texture=pWndWorld->m_dwSMItemTexture[i];
#ifdef __S1201_NEW_SM_CODE
        int resist=-1;
        if(i==SM_RESIST_ATTACK_LEFT)resist=g_pPlayer->m_nAttackResistLeft-1;
        else if(i==SM_RESIST_ATTACK_RIGHT)resist=g_pPlayer->m_nAttackResistRight-1;
        else if(i==SM_RESIST_DEFENSE)resist=g_pPlayer->m_nDefenseResist+4;
        if(resist>=0 && resist<SAI79::END_PROP)texture=pWndWorld->m_dwSMResistItemTexture[resist];
#endif
        if(texture)p2DRender->RenderTexture(CPoint(2,y),texture,192);
        m_dwDraw[m_nMaxDraw++]=i;
        p2DRender->TextOut(40,y+3,pItem->szName,0xff0000ff);
        CString remaining;
        if(pItem->dwCircleTime==1)remaining="Until used";
        else remaining=CompactEffectTime(g_pPlayer->m_dwSMTime[i]);
        p2DRender->TextOut(40,y+21,remaining,0xff000000);
    }
}

void CWndCommItemCtrl::SetScrollBar()
{
	int nPage = 0, nRange = 0;
	nPage = GetClientRect().Height() / m_nFontHeight;
	if(g_pPlayer)for(int i=0;i<SM_MAX;++i)if(g_pPlayer->m_dwSMTime[i]&&prj.GetItemProp(g_AddSMMode.dwSMItemID[i]))++nRange;
	m_wndScrollBar.SetScrollRange( 0, nRange );
	m_wndScrollBar.SetScrollPage( nPage );
}

void CWndCommItemCtrl::OnSize( UINT nType, int cx, int cy )
{
	CRect rect = GetWindowRect();
	rect.left = rect.right - 15;
	m_wndScrollBar.SetWndRect( rect );

	int nPage = 0, nRange = 0;
	nPage = GetClientRect().Height() / m_nFontHeight;
	int nCount = 0;
	for( int k = 0 ; k < SM_MAX ; ++k )
	{
		if(g_pPlayer&&g_pPlayer->m_dwSMTime[k]&&prj.GetItemProp(g_AddSMMode.dwSMItemID[k]))
		{
			++nCount;
		}
	}
	nRange = nCount;//m_pItemContainer->m_dwIndexNum;// - nPage;
	m_wndScrollBar.SetScrollRange( 0, nRange );
	m_wndScrollBar.SetScrollPage( nPage );
	
	CWndBase::OnSize( nType, cx, cy);
}
void CWndCommItemCtrl::SetWndRect( CRect rectWnd, BOOL bOnSize )
{
	m_rectWindow = rectWnd;
	m_rectClient = m_rectWindow;
	m_rectClient.DeflateRect( 3, 3 );

	if( bOnSize )
		OnSize( 0, m_rectClient.Width(), m_rectClient.Height() );
}
void CWndCommItemCtrl::PaintFrame( C2DRender* p2DRender )
{
	int nPage = 0, nRange = 0;
	if( 1 )
	{
		nPage = GetClientRect().Height() / ( m_nFontHeight );
		int nCount = 0;
		for( int k = 0 ; k < SM_MAX ; ++k )
		{
			if(g_pPlayer&&g_pPlayer->m_dwSMTime[k]&&prj.GetItemProp(g_AddSMMode.dwSMItemID[k]))
			{
				++nCount;
			}
		}
		nRange = nCount;
	}
	m_wndScrollBar.SetScrollRange( 0, nRange );
	m_wndScrollBar.SetScrollPage( nPage );
}
BOOL CWndCommItemCtrl::OnEraseBkgnd( C2DRender* p2DRender )
{
	return TRUE;
}
BOOL CWndCommItemCtrl::SetItem( const LVITEM* pItem )
{
	return TRUE;
}
int CWndCommItemCtrl::InsertItem( const LVITEM* pItem )
{
	return TRUE;
}

#ifdef __S1201_NEW_SM_CODE

/****************************************************
  WndId : APP_COMMERCIAL_ELEM - 상용 속성 아이템 사용
  CtrlId : WIDC_STATIC1 - 속성 능력
  CtrlId : WIDC_STATIC3 - 아이템
  CtrlId : WIDC_STATIC4 - 속성 아이템
  CtrlId : WIDC_EDIT1 - 
  CtrlId : WIDC_EDIT2 - 
  CtrlId : WIDC_CUSTOM1 - Custom
  CtrlId : WIDC_CUSTOM2 - Custom
  CtrlId : WIDC_ELEM_OK - Button
  CtrlId : WIDC_ELEM_CANCEL - Button
****************************************************/

CWndCommercialElem::CWndCommercialElem() 
{ 
	SetPutRegInfo( FALSE );
	m_pItemElem[0] = NULL;
	m_pItemElem[1] = NULL;
	memset( &m_Rect, 0, sizeof(CRect)*2 );
} 
CWndCommercialElem::~CWndCommercialElem() 
{ 
	InitSetting();
} 
void CWndCommercialElem::OnDraw( C2DRender* p2DRender ) 
{ 
	int i = 0;
for( i=0; i<2; i++ )
	{
		if( m_pItemElem[i] && m_pItemElem[i]->m_pTexture )
		{
			m_pItemElem[i]->m_pTexture->Render( p2DRender, m_Rect[i].TopLeft(), 255 );

			if( m_pItemElem[i]->m_nItemNum > 1 )
			{
				TCHAR szTemp[32];
				_stprintf( szTemp, "%d", m_pItemElem[i]->m_nTrade );
				CSize size	= p2DRender->m_pFont->GetTextExtent( szTemp );
				p2DRender->TextOut( m_Rect[i].right-11,  m_Rect[i].bottom-11 , szTemp, 0xff1010ff );
			}
			CRect hitrect = m_Rect[i];
			CPoint point = GetMousePoint();
			if( m_Rect[i].PtInRect( point ) )
			{
				CPoint point2 = point;
				ClientToScreen( &point2 );
				ClientToScreen( &hitrect );
				
				g_WndMng.PutToolTip_Item( (CItemBase*)m_pItemElem[i], point2, &hitrect );
			}
		}
	}
} 
void CWndCommercialElem::OnInitialUpdate() 
{ 
	CWndNeuz::OnInitialUpdate(); 
	// 여기에 코딩하세요
	InitSetting();
	LPWNDCTRL pCustom = NULL;
	pCustom = GetWndCtrl( WIDC_CUSTOM1 );
	m_Rect[0] = pCustom->rect;
	pCustom = GetWndCtrl( WIDC_CUSTOM2 );
	m_Rect[1] = pCustom->rect;	

	// 윈도를 중앙으로 옮기는 부분.
	CWndInventory* pWndInventory = (CWndInventory*)g_WndMng.CreateApplet( APP_INVENTORY );
	
	CRect rcInventory	= pWndInventory->GetWindowRect( TRUE );
	CRect rcVendor = GetWindowRect( TRUE );
	CPoint ptInventory	= rcInventory.TopLeft();
	CPoint point;
	if( ptInventory.x > m_pWndRoot->GetWndRect().Width() / 2 )
		point	= ptInventory - CPoint( rcVendor.Width(), 0 );
	else
		point	= ptInventory + CPoint( rcInventory.Width(), 0 );
	
	Move( point );
} 
// 처음 이 함수를 부르면 윈도가 열린다.
BOOL CWndCommercialElem::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
	// Daisy에서 설정한 리소스로 윈도를 연다.
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_COMMERCIAL_ELEM, 0, CPoint( 0, 0 ), pWndParent );
} 
/*
  직접 윈도를 열때 사용 
BOOL CWndCommercialElem::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{ 
	CRect rectWindow = m_pWndRoot->GetWindowRect(); 
	CRect rect( 50 ,50, 300, 300 ); 
	SetTitle( _T( "title" ) ); 
	return CWndNeuz::Create( WBS_THICKFRAME | WBS_MOVE | WBS_SOUND | WBS_CAPTION, rect, pWndParent, dwWndId ); 
} 
*/
BOOL CWndCommercialElem::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 
void CWndCommercialElem::OnSize( UINT nType, int cx, int cy ) \
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 
void CWndCommercialElem::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 
} 
void CWndCommercialElem::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 
} 

void CWndCommercialElem::OnRButtonUp( UINT nFlags, CPoint point )
{
	if( PtInRect(&m_Rect[0], point) )
	{
		InitSetting();
	}
	else
	if( PtInRect(&m_Rect[1], point) )
	{
		m_pItemElem[1]->m_nTrade = 0;
		m_pItemElem[1] = NULL;
	}	
}

BOOL CWndCommercialElem::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{ 
	switch( nID )
	{
	case WIDC_ELEM_OK:
		{
			if( m_pItemElem[0] && m_pItemElem[1] )
			{
				g_DPlay.SendCommercialElem( m_pItemElem[0]->m_dwObjId, m_pItemElem[1]->m_dwObjId );
				InitSetting();
				Destroy();
			}
		}
		break;
	case WIDC_ELEM_CANCEL:
		{
			InitSetting();
			Destroy();
		}
		break;
	case WTBID_CLOSE:
		{
			InitSetting();
			Destroy();
		}
		break;
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 

void CWndCommercialElem::InitSetting( void )
{
	if( m_pItemElem[0] )
	{
		m_pItemElem[0]->m_nTrade = 0;
		m_pItemElem[0] = NULL;
	}
	if( m_pItemElem[1] )
	{
		m_pItemElem[1]->m_nTrade = 0;
		m_pItemElem[1] = NULL;
	}


}

BOOL CWndCommercialElem::OnDropIcon( LPSHORTCUT pShortcut, CPoint point )
{
	CWndBase* pWndFrame =  pShortcut->m_pFromWnd->GetFrameWnd();
	
	// 아이템이 인벤토리에서 왔는가?
	if( pShortcut->m_dwShortcut == SHORTCUT_ITEM && pWndFrame->GetWndId() == APP_INVENTORY )
	{
		BOOL bbid = FALSE;
		CItemElem* pItemElem;
		pItemElem  = (CItemElem*)g_pPlayer->GetItemId( pShortcut->m_dwType, pShortcut->m_dwId );
		if( pItemElem && IsRestrictionItem( pItemElem ) )
		{
			if( m_pItemElem[0] == NULL && PtInRect(&m_Rect[0], point) && IsUpgradeItem( pItemElem ) )
			{
				if( m_pItemElem[1] )
				{
					m_pItemElem[1]->m_nTrade = 0;
					m_pItemElem[1] = NULL;
				}
				pItemElem->m_nTrade = 1;
				m_pItemElem[0] = pItemElem;
			}
			else
			if( m_pItemElem[0] && m_pItemElem[1] == NULL && PtInRect(&m_Rect[1], point) && pItemElem->GetProp()->nLog < 2 && IsSMItem( pItemElem ) )
			{
				pItemElem->m_nTrade = 1;
				m_pItemElem[1] = pItemElem;
			}
			else
			{
				bbid = TRUE;
			}
		}
		else
		{
			bbid = TRUE;
		}

		if( bbid )
			SetForbid( TRUE );
	}
	else
		SetForbid( FALSE );

	return FALSE;
}

BOOL CWndCommercialElem::IsRestrictionItem( CItemElem* pItemElem, BOOL bMessage )
{
	// 장착되어 있는지? 유니크 아이템인지 검사
	if( g_pPlayer->m_Inventory.IsEquip( pItemElem->m_dwObjId ) )
	{
		g_WndMng.PutString( prj.GetText(TID_GAME_EQUIPPUT), NULL, prj.GetTextColor(TID_GAME_EQUIPPUT) );
		return FALSE;
	}
	
	return TRUE;
}

BOOL CWndCommercialElem::IsUpgradeItem( CItemElem* pItemElem, BOOL bMessage )
{
	// 방어구(슈트만), 무기류가 아니면 제련불가능
	if( !( ( pItemElem->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
		pItemElem->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT ) ||
		( ( pItemElem->GetProp()->dwItemKind2 == IK2_ARMOR || pItemElem->GetProp()->dwItemKind2 == IK2_ARMORETC ) 
		&& pItemElem->GetProp()->dwItemKind3 == IK3_SUIT )
		) )
	{
		CString str;
		str.Format( prj.GetText(TID_GAME_NOTEQUALELEM), pItemElem->GetProp()->szName );
		g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_NOTEQUALELEM) );
		return FALSE;
	}

	if( pItemElem->m_bItemResist <= SAI79::NO_PROP || SAI79::END_PROP <= pItemElem->m_bItemResist )
	{
//		CString str;
//		str.Format( "%s 속성값이 적용되어 있어야 합니다", pItemElem->GetProp()->szName );
		g_WndMng.PutString( prj.GetText(TID_GAME_NOTELEMENT), NULL, prj.GetTextColor(TID_GAME_NOTELEMENT) );		
		return FALSE;
	}

	if( pItemElem->m_nResistSMItemId != 0 ) // 이미적용한 아이템이면 불가능
	{
//		CString str;
//		str.Format( "%s 이미 적용되어 있는 아이템 이므로 적용시킬수 없습니다", pItemElem->GetProp()->szName );
		g_WndMng.PutString( prj.GetText(TID_GAME_ALREADYELEM), NULL, prj.GetTextColor(TID_GAME_ALREADYELEM) );
		return FALSE;
	}

	return TRUE;
}

BOOL CWndCommercialElem::IsSMItem( CItemElem* pItemElem, BOOL bMessage )
{
	if( pItemElem->GetProp()->dwItemKind2 == IK2_SYSTEM )
	{
		BYTE nResist;
		switch( pItemElem->m_dwItemId )
		{
		case II_CHR_SYS_SCR_FIREASTONE:
			nResist = SAI79::FIRE;
			break;
		case II_CHR_SYS_SCR_WATEILSTONE:
			nResist = SAI79::WATER;
			break;
		case II_CHR_SYS_SCR_WINDYOSTONE:
			nResist = SAI79::WIND;
			break;
		case II_CHR_SYS_SCR_LIGHTINESTONE:
			nResist = SAI79::ELECTRICITY;
			break;
		case II_CHR_SYS_SCR_EARTHYSTONE:
			nResist = SAI79::EARTH;
			break;
		case II_CHR_SYS_SCR_DEFIREASTONE:
			nResist = SAI79::FIRE;
			break;
		case II_CHR_SYS_SCR_DEWATEILSTONE:
			nResist = SAI79::WATER;
			break;
		case II_CHR_SYS_SCR_DEWINDYOSTONE:
			nResist = SAI79::WIND;
			break;
		case II_CHR_SYS_SCR_DELIGHTINESTONE:
			nResist = SAI79::ELECTRICITY;
			break;
		case II_CHR_SYS_SCR_DEEARTHYSTONE:
			nResist = SAI79::EARTH;
			break;
		}
		
		// 속성 공격력 추가
		if( pItemElem->m_dwItemId == II_CHR_SYS_SCR_FIREASTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_WATEILSTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_WINDYOSTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_LIGHTINESTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_EARTHYSTONE ) 

		{
			if( m_pItemElem[0]->m_bItemResist == SAI79::NO_PROP )
			{
				g_WndMng.PutString( prj.GetText(TID_GAME_NOTELEMENT), NULL, prj.GetTextColor(TID_GAME_NOTELEMENT) );
				return FALSE;
			}
			
			if( m_pItemElem[0]->GetProp()->dwItemKind2 == IK2_ARMOR ||
				m_pItemElem[0]->GetProp()->dwItemKind2 == IK2_ARMORETC )
			{
				g_WndMng.PutString( prj.GetText(TID_GAME_NOTEQUALITEM), NULL, prj.GetTextColor(TID_GAME_NOTEQUALITEM) );
				return FALSE;
			}

			if( m_pItemElem[0]->m_bItemResist != nResist )
			{
				CString str;
				str.Format( prj.GetText(TID_GAME_NOTEQUALELEM), pItemElem->GetProp()->szName );
				g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_NOTEQUALELEM) );
				return FALSE;
			}
		}
		else // 속성 방어력 추가
		if(	pItemElem->m_dwItemId == II_CHR_SYS_SCR_DEFIREASTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_DEWATEILSTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_DEWINDYOSTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_DELIGHTINESTONE ||
			pItemElem->m_dwItemId == II_CHR_SYS_SCR_DEEARTHYSTONE )
		{
			if( m_pItemElem[0]->m_bItemResist == SAI79::NO_PROP )
			{
				g_WndMng.PutString( prj.GetText(TID_GAME_NOTELEMENT), NULL, prj.GetTextColor(TID_GAME_NOTELEMENT) );
				return FALSE;
			}
			
			if( m_pItemElem[0]->GetProp()->dwItemKind2 == IK2_WEAPON_MAGIC ||
				m_pItemElem[0]->GetProp()->dwItemKind2 == IK2_WEAPON_DIRECT )
			{
				g_WndMng.PutString( prj.GetText(TID_GAME_NOTEQUALITEM), NULL, prj.GetTextColor(TID_GAME_NOTEQUALITEM) );
				return FALSE;
			}

			if( m_pItemElem[0]->m_bItemResist != nResist )
			{
				CString str;
				str.Format( prj.GetText(TID_GAME_NOTEQUALELEM), pItemElem->GetProp()->szName );
				g_WndMng.PutString( str, NULL, prj.GetTextColor(TID_GAME_NOTEQUALELEM) );
				return FALSE;
			}
		}
		else // 속성 제거
		if( pItemElem->m_dwItemId == II_CHR_SYS_SCR_TINEINEDSTONE )
		{
			if( m_pItemElem[0]->m_nResistAbilityOption <= 0 )
				return FALSE;
		}
		else
			return FALSE;
	}
	else 
		return FALSE;

	return TRUE;
}

/****************************************************
  WndId : APP_REMOVE_ELEM - 속성 적용
  CtrlId : WIDC_STATIC_MESSAGE - 
  CtrlId : WIDC_BTN_ELEMOK - 
  CtrlId : WIDC_BTN_ELEMCANCEL - Button
****************************************************/

CWndRemoveElem::CWndRemoveElem() 
{ 
	m_nType		= 0;
	m_nParts	= 0;
	m_dwItemId	= 0;
	m_objid		= 0;
	m_pItemElem = NULL;
	m_bSetting	= FALSE;
} 
CWndRemoveElem::~CWndRemoveElem() 
{ 
} 

void CWndRemoveElem::OnSetItem( BYTE nType, DWORD dwItemId, OBJID objid, int nParts, CItemElem* pItemElem )
{
	m_nType = nType;
	m_nParts = nParts;
	m_dwItemId = dwItemId;
	m_objid = objid;
	m_pItemElem = pItemElem;
	m_bSetting = TRUE;
}
void CWndRemoveElem::OnDraw( C2DRender* p2DRender ) 
{ 
} 
void CWndRemoveElem::OnInitialUpdate() 
{ 
	CWndNeuz::OnInitialUpdate();
	m_bSetting = FALSE;
	// 여기에 코딩하세요
	CWndText* pWndText = (CWndText*)GetDlgItem( WIDC_TEXT_MESSAGE );
	if( pWndText )
	{
		CString string;
		string.Format( prj.GetText( TID_GAME_REMOVEELEM ) );
		pWndText->m_string = string;
	}

	// 윈도를 중앙으로 옮기는 부분.
	CRect rectRoot = m_pWndRoot->GetLayoutRect();
	CRect rectWindow = GetWindowRect();
	CPoint point( rectRoot.right - rectWindow.Width(), 110 );
	Move( point );
	MoveParentCenter();
} 
// 처음 이 함수를 부르면 윈도가 열린다.
BOOL CWndRemoveElem::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
	// Daisy에서 설정한 리소스로 윈도를 연다.
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_REMOVE_ELEM, 0, CPoint( 0, 0 ), pWndParent );
} 
/*
  직접 윈도를 열때 사용 
BOOL CWndRemoveElem::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{ 
	CRect rectWindow = m_pWndRoot->GetWindowRect(); 
	CRect rect( 50 ,50, 300, 300 ); 
	SetTitle( _T( "title" ) ); 
	return CWndNeuz::Create( WBS_THICKFRAME | WBS_MOVE | WBS_SOUND | WBS_CAPTION, rect, pWndParent, dwWndId ); 
} 
*/
BOOL CWndRemoveElem::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 
void CWndRemoveElem::OnSize( UINT nType, int cx, int cy ) \
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 
void CWndRemoveElem::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 
} 
void CWndRemoveElem::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 
} 
BOOL CWndRemoveElem::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{ 
	switch( nID )
	{
	case WIDC_BTN_ELEMOK:
		{
			if( m_bSetting )
			{
				if( m_nType == 1 )
				{
					g_DPlay.SendDoUseItem( m_dwItemId, m_objid, m_nParts, FALSE );
				}
				else
				if( m_nType == 2 )
				{
					g_DPlay.SendDoEquip( m_pItemElem, m_nParts, FALSE );
				}
				m_bSetting = FALSE;
			}
			Destroy();
		}
		break;
	case WIDC_BTN_ELEMCANCEL:
		{
			Destroy();
		}
		break;
	case WTBID_CLOSE:
		{
			Destroy();
		}
		break;
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 


#endif // __S1201_NEW_SM_CODE

#endif // __SM_CODE_0729