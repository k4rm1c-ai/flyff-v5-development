#include "stdafx.h"
#include "AppDefine.h"
#include "WndChangeFace.h"
#ifdef __CLIENT
#ifdef __ONLINE
#include "dpclient.h"
extern CDPClient	g_DPlay;
#endif
#endif
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifdef __S1020_CHANGEFACE

/****************************************************
  WndId : APP_CHANGEFACE - 얼굴변경
  CtrlId : WIDC_STATIC1 - 얼굴을 선택하세요. 총 2회 변경이 가능합니다.
  CtrlId : WIDC_OK - Button
  CtrlId : WIDC_CANCEL - Button
****************************************************/

CWndChangeFace::CWndChangeFace() 
{ 
	m_nSelectFace = 0;
} 
CWndChangeFace::~CWndChangeFace() 
{ 
} 
void CWndChangeFace::OnDraw( C2DRender* p2DRender ) 
{ 
	if( m_nSelectFace >=0 && m_nSelectFace < 5 )
	{
		CRect rect( 0, 0, 86, 170 );
		rect.OffsetRect( 10, 5 );

		rect.OffsetRect( m_nSelectFace * 86, 0 );

		//point.x -= 10;
		//point.y -= 25;
		//point.x /= 86;

		p2DRender->RenderRect( rect, 0xff0000ff );	

		rect.InflateRect( 1, 1 );
		p2DRender->RenderRect( rect, 0xff0000ff );
	}
} 
void CWndChangeFace::OnInitialUpdate() 
{ 
	CWndNeuz::OnInitialUpdate(); 
	// 여기에 코딩하세요
	

	// 윈도를 중앙으로 옮기는 부분.
	CRect rectRoot = m_pWndRoot->GetLayoutRect();
	CRect rectWindow = GetWindowRect();
	CPoint point( rectRoot.right - rectWindow.Width(), 110 );
	Move( point );
	MoveParentCenter();
} 
// 처음 이 함수를 부르면 윈도가 열린다.
BOOL CWndChangeFace::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
	// Daisy에서 설정한 리소스로 윈도를 연다.
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_CHANGEFACE, 0, CPoint( 0, 0 ), pWndParent );
} 
/*
  직접 윈도를 열때 사용 
BOOL CWndChangeFace::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{ 
	CRect rectWindow = m_pWndRoot->GetWindowRect(); 
	CRect rect( 50 ,50, 300, 300 ); 
	SetTitle( _T( "title" ) ); 
	return CWndNeuz::Create( WBS_THICKFRAME | WBS_MOVE | WBS_SOUND | WBS_CAPTION, rect, pWndParent, dwWndId ); 
} 
*/
BOOL CWndChangeFace::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 
void CWndChangeFace::OnSize( UINT nType, int cx, int cy ) \
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 
void CWndChangeFace::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 
	// 10,25 
	point.x -= 10;
	
	point.x /= 86;

	if( point.x >=0 && point.x < 5 && point.y >= 0 && point.y < 180 )
	{
		m_nSelectFace = point.x;
	}
} 
void CWndChangeFace::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 
} 
BOOL CWndChangeFace::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{ 
	if( nID == WIDC_OK )
	{
		CString strCommand;
		strCommand.Format( "/ChangeFace %d", m_nSelectFace );
#ifdef __ONLINE		
		g_DPlay.SendChat( strCommand );
#endif //__ONLINE		
		Destroy( TRUE );
	}
	else
	if( nID == WIDC_CANCEL || nID == WTBID_CLOSE )
	{
		nID = WTBID_CLOSE;
		Destroy( TRUE );
		return TRUE;
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 

#endif