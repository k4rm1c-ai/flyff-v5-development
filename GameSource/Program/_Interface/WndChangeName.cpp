#include "stdafx.h"
#include "GameNamePolicyV1.h"
#ifdef __J0519
#include "resData.h"
#include "WndChangeName.h"
#include "dpclient.h"
#include "definetext.h"
extern		CDPClient		g_DPlay;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/*
  WndId : APP_CHANGENAME
  CtrlId : WIDC_STATIC1
  CtrlId : WIDC_OK 
  CtrlId : WIDC_CANCEL 
  CtrlId : WIDC_EDIT_CHANGENAME 
*/

CWndChangeName::CWndChangeName() 
{ 
	
} 

CWndChangeName::~CWndChangeName() 
{ 

} 

void CWndChangeName::OnDraw( C2DRender* p2DRender ) 
{ 

} 

void CWndChangeName::OnInitialUpdate() 
{ 
	CWndNeuz::OnInitialUpdate(); 

    LoadInvalidName();
    SetTitle("Character Name Change");
    if(CWndBase* label=GetDlgItem(WIDC_STATIC1)){
        label->SetWndRect(CRect(26,18,192,32));label->SetTitle("Enter new name.");
    }
    if(CWndEdit* edit=(CWndEdit*)GetDlgItem(WIDC_EDIT_CHANGENAME)){
        edit->SetWndRect(CRect(24,42,188,62));edit->SetGameNameMode();edit->SetFocus();
    }
    m_dwData=0;

	CRect rectRoot = m_pWndRoot->GetLayoutRect();
	CRect rectWindow = GetWindowRect();
	CPoint point( rectRoot.right - rectWindow.Width(), 110 );
	Move( point );
	MoveParentCenter();
} 

BOOL CWndChangeName::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_CHANGENAME, 0, CPoint( 0, 0 ), pWndParent );
} 

BOOL CWndChangeName::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 

void CWndChangeName::OnSize( UINT nType, int cx, int cy ) 
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 

void CWndChangeName::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 

} 

void CWndChangeName::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 

} 

void CWndChangeName::SetData( WORD wId, WORD wReset )
{
	m_dwData	= MAKELONG( wId, wReset );
}

BOOL CWndChangeName::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{ 
	if( nID == WIDC_OK )
	{
		CWndEdit* pEdit		= (CWndEdit*)GetDlgItem( WIDC_EDIT_CHANGENAME );
		CString string	= pEdit->GetString();
        if(!GameNamePolicyV1::Valid(string)){
            pEdit->SetFocus();g_WndMng.OpenMessageBox("Enter a different name using 3 to 16 letters, numbers, and single spaces.");return TRUE;
        }
		if( TRUE == IsInvalidName( string ) )
		{
			g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0020) ) );
			return TRUE;
		}
		g_DPlay.SendQuerySetPlayerName( m_dwData, (LPSTR)(LPCSTR)string );
		Destroy();
	}
	else if( nID == WIDC_CANCEL )
	{
		Destroy();
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 

BOOL CWndChangeName::LoadInvalidName( void )
{
	CScanner s;
	TCHAR szName[64];
	
	CString strFilter;
	switch( g_Option.m_nLanguage )
	{
	case LANG_KOR:
		strFilter = "InvalidName_KOR.inc";
		break;
	case LANG_ENG:
		strFilter = "InvalidName_ENG.inc";
		break;
	case LANG_JAP:
		strFilter = "InvalidName_JAP.inc";
		break;
	case LANG_CHI:
		strFilter = "InvalidName_CHI.inc";
		break;
	case LANG_THA:
		strFilter = "InvalidName_THA.inc";
		break;
	case LANG_TWN:
		strFilter = "InvalidName_TWN.inc";
		break;
	default:
		Error( "InvalidName_XXX.inc File Error = %d", g_Option.m_nLanguage );
		break;
	}
	
	if( s.Load( strFilter ) ) 
	{
		s.GetToken();
		while( s.tok != FINISHED )
		{
			strcpy( szName, s.Token );
			strlwr( szName );
			m_sInvalidNames.insert( (LPCSTR)szName );
			s.GetToken();
		}
		return TRUE;
	}
	return FALSE;
}

BOOL CWndChangeName::IsInvalidName( LPCSTR lpszPlayer )
{
	TCHAR pszPlayer[ 64 ];
	strcpy( pszPlayer, lpszPlayer );
	strlwr( pszPlayer );
	string str	= pszPlayer;
	for( set<string>::iterator i = m_sInvalidNames.begin(); i != m_sInvalidNames.end(); ++i )
	{
		string strstr = *i;
		
		if( str.find( *i, 0 ) != -1 )
			return TRUE;
	}
	return FALSE;
}
#endif	// __J0519