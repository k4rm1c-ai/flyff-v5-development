// BetaPatchClient.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "BetaPatchClient.h"
#include "BetaPatchClientDlg.h"
#include "PatchManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CBetaPatchClientDlg *g_pDlg;
extern CPatchManager		g_PatchManager;
/////////////////////////////////////////////////////////////////////////////
// CBetaPatchClientApp

BEGIN_MESSAGE_MAP(CBetaPatchClientApp, CWinApp)
	//{{AFX_MSG_MAP(CBetaPatchClientApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CBetaPatchClientApp construction

CBetaPatchClientApp::CBetaPatchClientApp()
{
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CBetaPatchClientApp object

CBetaPatchClientApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CBetaPatchClientApp initialization



BOOL CBetaPatchClientApp::CheckSingleInstance()
{
	//	Neuz 뮤텍스 검사
	HANDLE hNeuzMutex = OpenMutex( MUTEX_ALL_ACCESS, TRUE, "neuz" );
	if( hNeuzMutex != NULL )
	{
		AfxMessageBox( IDS_RUNNING_NEUZ );
		return FALSE;		
	}
	
	//	패치 클라이언트 뮤텍스
	HANDLE hMutex	= CreateMutex( NULL, TRUE, "masquerade" );
	DWORD dwError	= GetLastError();
	if( hMutex )
		ReleaseMutex( hMutex );
	if( dwError == ERROR_ALREADY_EXISTS )
	{
		AfxMessageBox( IDS_RUNNING_PATCH );
		return FALSE;
	}

	return TRUE;
}

BOOL CBetaPatchClientApp::InitPath()
{
	CRegKey rKey;
	TCHAR szPath[MAX_PATH] = {0, };
	if ( rKey.Open( HKEY_LOCAL_MACHINE, REGKEY_NAME ) == ERROR_SUCCESS ) 
	{
		DWORD dwLength = 256;
		rKey.QueryValue( szPath, "App Path", &dwLength );
		rKey.Close();
	}

	if( strlen( szPath ) > 0 )
	{
		if( ::SetCurrentDirectory( szPath ) )
		{
			g_PatchManager.SetCurrentLocalDirectory();
			return TRUE;
		}
	}

	AfxMessageBox( IDS_REINSTALL );
	return FALSE;
}


// DirectX 검사 VerSion이 9 미만이면 실행이 안됨
BOOL CBetaPatchClientApp::CheckDirectXVersion()
{
	DWORD dwVersion, dwRevision;
	if (DirectXSetupGetVersion(&dwVersion, &dwRevision)) 
	{
		int HighVersion = HIWORD(dwVersion);
		int LowVersion  = LOWORD(dwVersion);
		if( LowVersion >= 9 ) 
			return TRUE;
	}

	return FALSE;
}


BOOL CBetaPatchClientApp::InitInstance()
{
	AfxEnableControlContainer();
#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

#ifndef _DEBUG
	InitEH();
#endif	// _DEBUG

	if( CheckSingleInstance() == FALSE )
		return FALSE;
	
	::DeleteFile( PATCH_LOGFILE );
	::DeleteFile( "NewFlyff.exe" );
	
	if( InitPath() == FALSE )				// 레지스트리에서 실행 Path를 얻어 지정한다.
		return FALSE;

	if( CheckDirectXVersion() == FALSE )	
	{
		AfxMessageBox( IDS_DIRECTX_INSTALL );	// DirectX 9가 설치되어 있지 않습니다.
		return FALSE;
	}

	CBetaPatchClientDlg dlg;

	m_pMainWnd = &dlg;
	g_pDlg = &dlg;

	dlg.DoModal();
	return FALSE;
}
