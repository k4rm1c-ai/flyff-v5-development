// ResourceTool.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "ResourceTool.h"

#include "MainFrm.h"
#include "ResourceToolDoc.h"
#include "ResourceToolView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CResourceToolApp

BEGIN_MESSAGE_MAP(CResourceToolApp, CWinApp)
	//{{AFX_MSG_MAP(CResourceToolApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG_MAP
	// Standard file based document commands
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	// Standard print setup command
	ON_COMMAND(ID_FILE_PRINT_SETUP, CWinApp::OnFilePrintSetup)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CResourceToolApp construction

CResourceToolApp::CResourceToolApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CResourceToolApp object

CResourceToolApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CResourceToolApp initialization

BOOL CResourceToolApp::InitInstance()
{
	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

	// Change the registry key under which our settings are stored.
	// TODO: You should modify this string to be something appropriate
	// such as the name of your company or organization.
	SetRegistryKey(_T("Local AppWizard-Generated Applications"));

	LoadStdProfileSettings();  // Load standard INI file options (including MRU)

	// Register the application's document templates.  Document templates
	//  serve as the connection between documents, frame windows and views.

	CSingleDocTemplate* pDocTemplate;
	pDocTemplate = new CSingleDocTemplate(
		IDR_MAINFRAME,
		RUNTIME_CLASS(CResourceToolDoc),
		RUNTIME_CLASS(CMainFrame),       // main SDI frame window
		RUNTIME_CLASS(CResourceToolView));
	AddDocTemplate(pDocTemplate);

	// Parse command line for standard shell commands, DDE, file open
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	// 전역 변수 초기화
	g_bOutsideMerge = FALSE;
	g_bEncryption = FALSE;
	g_fv.clear();
	g_strMergeFileName.Empty();
	g_strVersion.Empty();

	// 스크립트 파일이 인자로 넘어올 때
	if( TRUE != cmdInfo.m_strFileName.IsEmpty() )
	{
		g_bOutsideMerge = TRUE;
		m_strArgumentFileName = cmdInfo.m_strFileName;

		char szMsg[MAX_PATH];
		wsprintf( szMsg, "%s 이 스크립트 파일을 머지한다", m_strArgumentFileName );
		AfxMessageBox( szMsg );
	}

	// Dispatch commands specified on the command line
	if (!ProcessShellCommand(cmdInfo))
		return FALSE;

	// The one and only window has been initialized, so show and update it.
	m_pMainWnd->ShowWindow(SW_SHOW);
	m_pMainWnd->UpdateWindow();

	return TRUE;
}


/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

// App command to run the dialog
void CResourceToolApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

/////////////////////////////////////////////////////////////////////////////
// CResourceToolApp message handlers
int CResourceToolApp::InterpriteScript( CScanner& s ) 
{
	s.GetToken(); // {
	while( *s.token != '}' )
	{
		//strFileName += "%05d"
		
		FILE_INFO InsertFile;
		if( s.Token == "count" )
		{
			s.GetToken();
			CScanner scanner;
			TCHAR lpszCount[ 256 ];
			TCHAR lpszTemp[ 256 ];
			strcpy( lpszTemp, s.Token );
			CString strFileName;
			CString strMaster;
			strcpy( lpszCount, lpszTemp );
			LPTSTR lpCurrent;
			lpCurrent = strstr( lpszCount, "#" );
			int nCount = 0;
			int anBegin[ 6 ];
			int anEnd[ 6 ];
			while( lpCurrent ) 
			{
				scanner.SetProg( lpCurrent );
				scanner.GetToken(); // #
				scanner.GetToken(); // (
				int nNum = scanner.GetNumber();
				scanner.GetToken(); // ,
				anBegin[ nCount ] = scanner.GetNumber();
				scanner.GetToken(); // ,
				anEnd[ nCount ] = scanner.GetNumber();
				scanner.GetToken(); // )
				*lpCurrent = 0;
				strFileName.Format( "%s%s%dd", lpszCount, "%0", nNum );
				strcpy( lpszCount, scanner.m_pProg );
				strMaster += strFileName; 
				lpCurrent = strstr( lpszCount, "#" );
				nCount++;
			}
			strMaster += lpszCount;
			CFile file;
			if( nCount == 1 )
			{
				int i = 0;
for( i = anBegin[ 0 ]; i < anEnd[ 0 ]; i++ )
				{
					strFileName.Format( strMaster, i );
					if( file.Open( strFileName, CFile::modeRead ) == TRUE )
					{
						InsertFile.FilePath = strFileName;
						InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
						file.Close();
						g_fv.push_back( InsertFile );
					}
				}
			}
			if( nCount == 2 )
			{
				int i = 0;
for( i = anBegin[ 1 ]; i < anEnd[ 1 ]; i++ )
				{
					int j = 0;
	for( j = anBegin[ 0 ]; j < anEnd[ 0 ]; j++ )
					{
						strFileName.Format( strMaster, j, i );
						if( file.Open( strFileName, CFile::modeRead ) == TRUE )
						{
							InsertFile.FilePath = strFileName;
							InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
							file.Close();
							g_fv.push_back( InsertFile );
						}
					}
				}
			}
		}				
		if( s.Token == "file" )
		{
			s.GetToken();
			
			CFile file;
			if( file.Open( s.Token, CFile::modeRead ) == TRUE )
			{
				InsertFile.FilePath = s.Token;
				InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
				file.Close();
				g_fv.push_back( InsertFile );
			}
			else
			{
				CString string;
				string.Format( "%s를 찾을 수 없습니다.", s.Token );
				AfxMessageBox( string );
			}
		}
		if( s.Token == "wildcard" )
		{
			s.GetToken();
			struct _finddata_t c_file;
			long hFile;
			int i;
			CFile file;
			TCHAR path[ 128 ], drive[ 64 ], dir[ 64 ], name[ 64 ], ext[ 64 ];
			_splitpath( s.token, drive, dir, name, ext );
			
			/* Find first .c file in current directory */
			if( (hFile = _findfirst( s.token, &c_file )) != -1L )
			{
				strcpy( name, dir );
				strcat( name, c_file.name );
				if( file.Open( name, CFile::modeRead ) == TRUE )
				{
					InsertFile.FilePath = name;
					InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
					file.Close();
					g_fv.push_back( InsertFile );
				}
				/* Find the rest of the .c files */
				while( _findnext( hFile, &c_file ) == 0 )
				{
					strcpy( name, dir );
					strcat( name, c_file.name );
					if( file.Open( name, CFile::modeRead ) == TRUE )
					{
						InsertFile.FilePath = name;
						InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
						file.Close();
						g_fv.push_back( InsertFile );
					}
				}
				_findclose( hFile );
			}	
		}
		s.GetToken(); // }
	}
	return 1;
}

int CResourceToolApp::Run() 
{
	// TODO: Add your specialized code here and/or call the base class

	CPtrArray ptrArray;
	CStringArray* pStringArray;

	if( TRUE == g_bOutsideMerge )
	{
		g_fv.clear();
		CScanner s;
		
		if( s.Load( m_strArgumentFileName ) )
		{
			s.GetToken();
			while( s.tok != FINISHED )
			{
				if( s.Token == "version" )
				{
					s.GetToken();
					g_strVersion = s.Token;
					
				}
				if( s.Token == "encode" )
				{
					s.GetToken();
					if( s.Token == "1" )
					{
						g_bEncryption = TRUE;	
					}
					else
					{
						g_bEncryption = FALSE;
					}
				}
				if( s.Token == "resource" )
				{
					s.GetToken();
					CString strResource = s.token;

					InterpriteScript( s );

					// 머지 
					MergeFile( strResource, g_bEncryption );
					g_fv.clear();
					//char szMsg[MAX_PATH];
					//wsprintf( szMsg, "머지 파일 %s 을 생성하였다", szOutFile );
					//AfxMessageBox( szMsg );
					
				}
				s.GetToken();
			}
		}
	}
/*	
	if( TRUE == g_bOutsideMerge )
	//if( TRUE != m_strArgumentFileName.IsEmpty() )
	{
		g_fv.clear();
		FILE_INFO InsertFile;
		CScanner s;
		
		if( s.Load( m_strArgumentFileName ) )
		{
			s.GetToken();
			while( s.tok != FINISHED )
			{
				if( s.Token == "version" )
				{
					s.GetToken();
					g_strVersion = s.Token;
					
				}
				if( s.Token == "encode" )
				{
					s.GetToken();
					if( s.Token == "1" )
					{
						g_bEncryption = TRUE;	
					}
					else
					{
						g_bEncryption = FALSE;
					}
				}
				if( s.Token == "file" )
				{
					s.GetToken();
					
					CFile file;
					if( file.Open( s.Token, CFile::modeRead ) == TRUE )
					{
						InsertFile.FilePath = s.Token;
						InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
						file.Close();
						g_fv.push_back( InsertFile );
					}
					else
					{
						CString string;
						string.Format( "%s를 찾을 수 없습니다.", s.Token );
						AfxMessageBox( string );
					}
				}
				if( s.Token == "outfile" )
				{
					s.GetToken();
					char szOutFile[MAX_PATH];
					wsprintf( szOutFile, "%s", s.Token );
					
					MergeFile( szOutFile, g_bEncryption );
					char szMsg[MAX_PATH];
					wsprintf( szMsg, "머지 파일 %s 을 생성하였다", szOutFile );
					AfxMessageBox( szMsg );
					return 0;
				}
				s.GetToken();
			}
		}
	}
*/					
	return CWinApp::Run();
}
