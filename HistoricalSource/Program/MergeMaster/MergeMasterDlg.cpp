// MergeMasterDlg.cpp : implementation file
//

#include "stdafx.h"
#include "MergeMaster.h"
#include "MergeMasterDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CMergeMasterApp theApp;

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
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterDlg dialog

CMergeMasterDlg::CMergeMasterDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CMergeMasterDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CMergeMasterDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMergeMasterDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CMergeMasterDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CMergeMasterDlg, CDialog)
	//{{AFX_MSG_MAP(CMergeMasterDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_MERGE, OnMerge)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterDlg message handlers

BOOL CMergeMasterDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	
	CStatic* pStatic = (CStatic*)GetDlgItem( IDC_STATIC2 );
	pStatic->SetWindowText( g_strArgumentFileName );

	//char szMsg[MAX_PATH];
	//wsprintf( szMsg, "Merge %s script", g_strArgumentFileName );
	//AfxMessageBox( szMsg );
	//DoMerge();
	
	// TODO: Add extra initialization here
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}
BOOL FindFileFromResource( LPCTSTR lpszFileName, CMapStringToPtr &mapStringToPtr )
{
	int nFileHeaderSize = 0;
	int nFileNumber = 0;
	int nFileNameLength = 0;
	char szFileName[_MAX_FNAME] = "";
	int nFileSize = 0;
	int nFilePosition = 0;
	bool m_bEncryption;
	bool byEncryptionKey;
	CFile m_File;
	if( m_File.Open( lpszFileName, CFile::modeRead ) == FALSE )
		return FALSE;
	m_File.Read( &byEncryptionKey, sizeof( byEncryptionKey ) );
	m_File.Read( &m_bEncryption, sizeof( m_bEncryption ) );
	m_File.Read( &nFileHeaderSize, sizeof( nFileHeaderSize ) );
	
	char *pHeader = new char[ nFileHeaderSize ];
	// 해더는 암호 기본 
	//if( m_bEncryption ) // 암호화 되었다면
	{
		char *pCryptHeader = new char[ nFileHeaderSize ];
		m_File.Read( pCryptHeader, nFileHeaderSize );
		
		int i = 0;
for( i = 0; i < nFileHeaderSize; i++ )
		{
			pHeader[i] = CResFile::Decryption( g_byEncryptionKey, pCryptHeader[ i ] );
		}
		
		delete [] pCryptHeader;
	}
	//else // 암호화 안되었다면
	//{
	//	m_File.Read( pHeader, nFileHeaderSize );
	//}
	int nHeaderPosition = 0;
	char strVersion[8] ="";
	memcpy( strVersion, &pHeader[ nHeaderPosition ], 7 ); nHeaderPosition += 7;
	//FILEOUT( "c:\\debug.txt", "1 %s %s %d \n", lpszFileName, strVersion, nHeaderPosition );
	
	memcpy( &nFileNumber, &pHeader[ nHeaderPosition ], sizeof( short ) ); nHeaderPosition += sizeof( short );
//	FILEOUT( "c:\\debug.txt", "1 -1 %s %s %d \n", lpszFileName, strVersion, nFileNumber );
	
	time_t time_;
	int i = 0;
for( i = 0; i < nFileNumber; i++ )
	{
	//	FILEOUT( "c:\\debug.txt", "2 %s %s %d \n", lpszFileName, szFileName, nFileNumber );
		
		memcpy( &nFileNameLength, &pHeader[ nHeaderPosition ], sizeof( short ) ); nHeaderPosition += sizeof( short );
		memcpy( szFileName, &pHeader[ nHeaderPosition ], nFileNameLength ); nHeaderPosition += nFileNameLength;
		memcpy( &nFileSize, &pHeader[ nHeaderPosition ], sizeof( int ) ); nHeaderPosition += sizeof( int );
		memcpy( &time_, &pHeader[ nHeaderPosition ], sizeof( time_t ) ); nHeaderPosition += sizeof( time_t );
		memcpy( &nFilePosition, &pHeader[ nHeaderPosition ], sizeof( int ) ); nHeaderPosition += sizeof( int );
		FILE_INFO* pFileInfo = new FILE_INFO;
		pFileInfo->FilePath = szFileName;
		pFileInfo->m_mtime = time_;
		strlwr( szFileName );
		mapStringToPtr.SetAt( szFileName, pFileInfo );
		ZeroMemory( szFileName, sizeof( szFileName ) );
	}
	delete [] pHeader;
	
	m_File.Close();
	return TRUE;
}
// 암호키(1) + 암호화(1) + 헤더크기(4) +
// nMergeFileHeaderSize : 버젼(7) + ( num * ( 파일 개수(2) + 파일 이름길이(2) + 파일 이름(파일 이름길이) + 파일크기(4) + 파일위치(4) + 시간(time_t) ) )
// 파일포인터(파일크기) + ...
int MergeFile( CString szFileName, bool bEncryption )
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char ext[_MAX_EXT];
	char filename[_MAX_PATH];

	// 헤더 크기 구함 시작
	int nMergeFileNumber = g_fv.size();
	int nMergeFileHeaderSize = 0;
	// version + nMergeFileNumber + ( nMergeFileNumber * ( 
	nMergeFileHeaderSize += 7;
	nMergeFileHeaderSize += sizeof( short ) + ( nMergeFileNumber * ( sizeof( short ) + sizeof( int ) + sizeof( int ) + sizeof( time_t ) ) );

	// 날짜 비교
	BOOL m_bModified = FALSE;
	FILE_INFO* pFileInfo;
	CTime timeCur, timeRes;
	time_t time_;

	CMapStringToPtr mapStringToPtr ;
	FindFileFromResource( szFileName, mapStringToPtr );

	// 파일 갯수가 다르면 변경!
	if( mapStringToPtr.GetCount() != g_fv.size() )
		m_bModified = TRUE;

	FileContainerIterator fvi = g_fv.begin();
	for( ; fvi != g_fv.end(); ++fvi )
	{
		_splitpath( ( *fvi ).FilePath, drive, dir, fname, ext );
		wsprintf( filename, "%s%s", fname, ext );
		// ( *fvi ).FilePath를 lower로 만들면 안된다. 저장할 때는 오리지날 스트링 그대로 저장하기 위해서임.
		// 왜 오리지날 스트링을 그대로 저장하나? 그냥. 오리지날로 저장하고 싶어서.
		strlwr( filename );
		timeCur = ( *fvi ).m_mtime;
		// 기존 리소스에서 새 머지 파일을 찾을 수 없다. 파일이 새로 추가된 경우다. 변경 되었음.
		// mapStringToPtr의 filename은 lower로 되어 있다.
		if( mapStringToPtr.Lookup( filename, (void*&) pFileInfo ) == FALSE )
			m_bModified = TRUE;
		else
		{
			// 찾았으면 제거하자. 나머지 카운트가 필요하다.
			mapStringToPtr.RemoveKey( filename );
			// 같은 파일을 찾았다. 그런데 두 파일이 시간의 최종 갱신 시간이 다른가? 다르면 변경!
			timeRes = pFileInfo->m_mtime;
			// 최종 갱신 시간이 다르고 소스 세이프 파일이 아니어야 수정된 것이다.
			if( timeCur != timeRes && strcmp( filename, "vssver.scc" ) )
				m_bModified = TRUE;
			delete pFileInfo;
		}
		nMergeFileHeaderSize += strlen( filename );
	}
	// 갯수가 남아있나? 그렇다면 새 머지 파일중 파일이 삭제되어 갯수가 남아있는거다. 변경!
	if( mapStringToPtr.GetCount() )
	{
		POSITION pos = mapStringToPtr.GetStartPosition();
		while( pos )
		{
			CString string;
			mapStringToPtr.GetNextAssoc( pos, string,(void*&) pFileInfo );
			delete pFileInfo;
		}
		m_bModified = TRUE;
	}
	// 수정된게 있나?
	if( m_bModified == FALSE )
		return 1;
	// 헤더 크기 구함 끝

	// 머지 파일 오픈
	CFile MergeFile;
	
	if( MergeFile.Open( szFileName, CFile::modeCreate | CFile::modeWrite ) == FALSE )
	{
		CString string;
		string.Format( "Merge Error! %s file read Only or anything...", szFileName );
		//AfxMessageBox( string );
		return -1;
	}
	// 파일 넣기 시작
	MergeFile.Seek( ( sizeof( g_byEncryptionKey ) + sizeof( bool ) + sizeof( int ) ) + nMergeFileHeaderSize, CFile::begin );
	fvi = g_fv.begin();
	for( ; fvi != g_fv.end(); ++fvi )
	{
		CFile file( ( *fvi ).FilePath, CFile::modeRead );
		BYTE *pBuffer = new BYTE[ ( *fvi ).FileSize ];
		file.Read( pBuffer, ( *fvi ).FileSize );
		// 암호화라면 실제 데이타 암호화 하기 
		if( bEncryption )
		{
			int i = 0;
for( i = 0; i < ( *fvi ).FileSize; i++ )
			{
				pBuffer[ i ] = CResFile::Encryption( g_byEncryptionKey, pBuffer[ i ] );
			}
		}
		file.Close();

		MergeFile.Write( pBuffer, ( *fvi ).FileSize );

		delete [] pBuffer;
	}
	// 파일 넣기 끝

	// 헤더 구하기 시작
	char *pHeader = new char[ nMergeFileHeaderSize ];
	int nHederWirtePosition = 0;

	// 머지 파일 버젼 - 7bytes "V0.01"
	memcpy( &pHeader[ nHederWirtePosition ], RESOURCE_VERSION, 7 ); nHederWirtePosition += 7;
	// 머지할 파일 개수 넣기
	memcpy( &pHeader[ nHederWirtePosition ], &nMergeFileNumber, sizeof( short ) ); nHederWirtePosition += sizeof( short );
	// 머지할 파일 위치 구하기
	int nFilePostion = ( sizeof( g_byEncryptionKey ) + sizeof( bool ) + sizeof( int ) ) + nMergeFileHeaderSize;

	fvi = g_fv.begin();
	for( ; fvi != g_fv.end(); ++fvi )
	{
		_splitpath( ( *fvi ).FilePath, drive, dir, fname, ext );
		wsprintf( filename, "%s%s", fname, ext );
		int nFileNameLength = strlen( filename );
		// 머지할 파일 이름 길이 넣기
		memcpy( &pHeader[ nHederWirtePosition ], &nFileNameLength, sizeof( nFileNameLength ) ); nHederWirtePosition += sizeof( short );
		// 머지할 파일 이름 넣기
		memcpy( &pHeader[ nHederWirtePosition ], filename, nFileNameLength ); nHederWirtePosition += nFileNameLength;
		// 머지할 파일 크기 넣기
		memcpy( &pHeader[ nHederWirtePosition ], &( *fvi ).FileSize, sizeof( int ) ); nHederWirtePosition += sizeof( int );
		// 머지할 파일의 최근 갱신 날짜 넣기
		time_ = ( *fvi ).m_mtime.GetTime();
		memcpy( &pHeader[ nHederWirtePosition ], &time_, sizeof( time_t ) ); nHederWirtePosition += sizeof( time_t );
		// 머지할 파일 위치 넣기
		memcpy( &pHeader[ nHederWirtePosition ], &nFilePostion, sizeof( int ) ); nHederWirtePosition += sizeof( int );
		
		// 다음 머지할 파일 위치 구하기 : 기존 위치 + 전 파일 크기
		nFilePostion += ( *fvi ).FileSize;
	}
	// 해더는 암호 기본 
	// 암호화라면
	//if( bEncryption )
	{
		// xor
		char *pTemp = new char[ nMergeFileHeaderSize ];
		int i = 0;
for( i = 0; i < nMergeFileHeaderSize; i++ )
			pTemp[i] = CResFile::Encryption( g_byEncryptionKey, pHeader[i] );

		// 헤더 넣기 시작
		MergeFile.Seek( 0, CFile::begin );
		// 암호키 넣기 
		MergeFile.Write( &g_byEncryptionKey, sizeof( g_byEncryptionKey ) );
		// 암호화인가?
		MergeFile.Write( &bEncryption, sizeof( bool ) );
		// 헤더 크기 넣기
		MergeFile.Write( &nMergeFileHeaderSize, sizeof( int ) );
		// 헤더 넣기
		MergeFile.Write( pTemp, nMergeFileHeaderSize );

		delete [] pTemp;
	}
	/*
	else // 암호화가 아니라면
	{
		// 헤더 넣기 시작
		MergeFile.Seek( 0, CFile::begin );
		// 암호키 넣기 
		MergeFile.Write( &g_byEncryptionKey, sizeof( g_byEncryptionKey ) );
		// 암호화인가?
		MergeFile.Write( &bEncryption, sizeof( bool ) );
		// 헤더 크기 넣기
		MergeFile.Write( &nMergeFileHeaderSize, sizeof( int ) );
		// 헤더 넣기
		MergeFile.Write( pHeader, nMergeFileHeaderSize );
	}
	*/
	delete [] pHeader;	
	MergeFile.Close();
///	AfxMessageBox( "성공" );
	return 0;
}

int InterpriteScript( CScanner& s ) 
{
	s.GetToken(); // {
	while( *s.token != '}' )
	{
		//strFileName += "%05d"
		CFile file;
		CFileStatus fileStatus;
			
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
			lpCurrent = strstr( lpszCount, "(" );
			int nCount = 0;
			int anBegin[ 6 ];
			int anEnd[ 6 ];
			while( lpCurrent ) 
			{
				scanner.SetProg( lpCurrent );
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
				lpCurrent = strstr( lpszCount, "(" );
				nCount++;
			}
			strMaster += lpszCount;
			if( nCount == 1 )
			{
				int i = 0;
for( i = anBegin[ 0 ]; i <= anEnd[ 0 ]; i++ )
				{
					strFileName.Format( strMaster, i );
					if( CFile::GetStatus( strFileName, fileStatus ) == TRUE )
					{
						InsertFile.m_mtime = fileStatus.m_mtime;
						InsertFile.FilePath = strFileName;
						InsertFile.FileSize = fileStatus.m_size;
						g_fv.push_back( InsertFile );
					}
				}
			}
			if( nCount == 2 )
			{
				int i = 0;
for( i = anBegin[ 1 ]; i <= anEnd[ 1 ]; i++ )
				{
					int j = 0;
	for( j = anBegin[ 0 ]; j <= anEnd[ 0 ]; j++ )
					{
						strFileName.Format( strMaster, j, i );
						if( CFile::GetStatus( strFileName, fileStatus) == TRUE )
						{
							InsertFile.m_mtime = fileStatus.m_mtime;
							InsertFile.FilePath = strFileName;
							InsertFile.FileSize = fileStatus.m_size;
							g_fv.push_back( InsertFile );
						}
					}
				}
			}
		}				
		if( s.Token == "file" )
		{
			s.GetToken();
			
			if( CFile::GetStatus( s.token, fileStatus) == TRUE )
			{
				InsertFile.m_mtime = fileStatus.m_mtime;
				InsertFile.FilePath = s.Token;
				InsertFile.FileSize = fileStatus.m_size;
				g_fv.push_back( InsertFile );
			}
			else
			{
				CString string;
				string.Format( "%s not found.", s.Token );
				AfxMessageBox( string );
			}
		}
		if( s.Token == "wildcard" )
		{
			s.GetToken();
			struct _finddata_t c_file;
			long hFile;
			int i;
			TCHAR path[ 128 ], drive[ 64 ], dir[ 64 ], name[ 64 ], ext[ 64 ];
			_splitpath( s.token, drive, dir, name, ext );
			/* Find first .c file in current directory */
			if( (hFile = _findfirst( s.token, &c_file )) != -1L )
			{
				strcpy( name, dir );
				strcat( name, c_file.name );
				if( !(c_file.attrib & _A_SUBDIR ) )//CFile::GetStatus( name, fileStatus) == TRUE )
				{
					InsertFile.m_mtime = c_file.time_write;//fileStatus.m_mtime;
					InsertFile.FilePath = name;
					InsertFile.FileSize = c_file.size;//fileStatus.m_size;
					g_fv.push_back( InsertFile );
				}
				/* Find the rest of the .c files */
				while( _findnext( hFile, &c_file ) == 0 )
				{
					strcpy( name, dir );
					strcat( name, c_file.name );
					if( !(c_file.attrib & _A_SUBDIR ) )//if( CFile::GetStatus( name, fileStatus) == TRUE )
					{
						InsertFile.m_mtime = c_file.time_write;//fileStatus.m_mtime;
						InsertFile.FilePath = name;
						InsertFile.FileSize = c_file.size;//fileStatus.m_size;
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


void CMergeMasterDlg::DoMerge() 
{
	// TODO: Add your specialized code here and/or call the base class

	CString string;

	CPtrArray ptrArray;
	CStringArray* pStringArray;

	if( TRUE == g_bOutsideMerge )
	{
		g_fv.clear();
		CScanner s;
		
		if( s.Load_FileIO( g_strArgumentFileName ) )
		{
			s.GetToken();
			while( s.tok != FINISHED )
			{
				if( s.Token == "version" )
				{
					s.GetToken();
					g_strVersion = s.Token;
					
				}
				/*
				if( s.Token == "encryption" )
				{
					g_bEncryption = s.GetNumber();
				}
				*/
				if( s.Token == "encryptionKey" )
				{
					g_byEncryptionKey = s.GetNumber();
				}
				if( s.Token == "resource" )
				{
					BOOL bEncryption = s.GetNumber(); // 암호 여부 
					s.GetToken(); // 리소스 파일명
					CString strResource = s.token;

					InterpriteScript( s );

					// 머지 
					int nResult = MergeFile( strResource, bEncryption );
					if( nResult == 0 )
						string.Format( "Merge ok    : %s", strResource );
					else
					if( nResult == 1 )
						string.Format( "Merge Skip  : %s", strResource );
					else
					if( nResult == -1 )
						string.Format( "Merge Error : %s", strResource );
					
					
					m_astrMerge.Add( string );
					
					g_fv.clear();
					//char szMsg[MAX_PATH];
					//wsprintf( szMsg, "머지 파일 %s 을 생성하였다", szOutFile );
					//AfxMessageBox( szMsg );
					
				}
				s.GetToken();
			}
		}
	}
	CListBox* pListBox = (CListBox*)GetDlgItem( IDC_LIST1 );
	int i = 0;
for( i = 0; i < m_astrMerge.GetSize(); i++ )
	{
		pListBox->AddString( m_astrMerge.GetAt( i ) );
	}
}
void CMergeMasterDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CMergeMasterDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CMergeMasterDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CMergeMasterDlg::OnTimer(UINT nIDEvent) 
{
	// TODO: Add your message handler code here and/or call default

	CDialog::OnTimer(nIDEvent);
}

void CMergeMasterDlg::OnMerge() 
{
	CListBox* pListBox = (CListBox*)GetDlgItem( IDC_LIST1 );
	pListBox->ResetContent();
	g_fv.clear();
	m_astrMerge.RemoveAll();

	char szMsg[MAX_PATH];
	wsprintf( szMsg, "Merge %s script", g_strArgumentFileName );
	AfxMessageBox( szMsg );
	DoMerge();
}
