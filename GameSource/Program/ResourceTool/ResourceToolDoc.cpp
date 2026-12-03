// ResourceToolDoc.cpp : implementation of the CResourceToolDoc class
//

#include "stdafx.h"
#include "ResourceTool.h"

#include "ResourceToolDoc.h"
#include "SaveResource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CResourceToolDoc

IMPLEMENT_DYNCREATE(CResourceToolDoc, CDocument)

BEGIN_MESSAGE_MAP(CResourceToolDoc, CDocument)
	//{{AFX_MSG_MAP(CResourceToolDoc)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CResourceToolDoc construction/destruction

CResourceToolDoc::CResourceToolDoc()
{
	// TODO: add one-time construction code here

}

CResourceToolDoc::~CResourceToolDoc()
{
}

BOOL CResourceToolDoc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;

	// TODO: add reinitialization code here
	// (SDI documents will reuse this document)

	return TRUE;
}



/////////////////////////////////////////////////////////////////////////////
// CResourceToolDoc serialization

void CResourceToolDoc::Serialize(CArchive& ar)
{
	if (ar.IsStoring())
	{
		// TODO: add storing code here
	}
	else
	{
		// TODO: add loading code here
	}
}

/////////////////////////////////////////////////////////////////////////////
// CResourceToolDoc diagnostics

#ifdef _DEBUG
void CResourceToolDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CResourceToolDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CResourceToolDoc commands

void CResourceToolDoc::OnFileOpen() 
{
	// TODO: Add your command handler code here
	CFileDialog fDlg( TRUE, NULL, NULL , OFN_EXPLORER | OFN_ALLOWMULTISELECT, "All Files(*.*)|*.*||", NULL );

	char lpstrFile[65535]= "";
	fDlg.m_ofn.lpstrFile = lpstrFile;
	fDlg.m_ofn.nMaxFile = 65535;
	
	int ret = fDlg.DoModal();
	
	if( ret == IDCANCEL )
	{
        return;
	}
	
	if ( ret == IDOK )
	{
		g_fv.clear();

		FILE_INFO InsertFile;
		CFile file;
		CString sFilePath;

		POSITION pos = fDlg.GetStartPosition();
		
		while (pos != NULL)
		{
			InsertFile.FilePath = fDlg.GetNextPathName( pos );
			
			file.Open( InsertFile.FilePath, CFile::modeRead );
			InsertFile.FileSize = ::GetFileSize( ( HANDLE )file.m_hFile, NULL );
			file.Close();
			
			g_fv.push_back( InsertFile );
		}
		
		
		CSaveResource SaveDlg;
		int ret = SaveDlg.DoModal();
		
		if( ret == IDCANCEL )
			return;
		if( ret == IDOK )
		{
			MergeFile( g_strMergeFileName, g_bEncryption );
		}
	}
}

// 암호화(1) + 헤더크기(4) +
// 버젼(7) + 파일 개수(2) + 파일 이름길이(2) + 파일 이름(파일 이름길이) + 파일크기(4) + 파일위치(4) + ...
// 파일포인터(파일크기) + ...
void MergeFile( CString szFileName, bool bEncryption )
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char ext[_MAX_EXT];
	char filename[_MAX_PATH];

	// 헤더 크기 구함 시작
	int nMergeFileNumber = g_fv.size();
	int nMergeFileHeaderSize = 0;
	nMergeFileHeaderSize += 7;
	nMergeFileHeaderSize += sizeof( short ) + ( nMergeFileNumber * ( sizeof( short ) + sizeof( int ) + sizeof( int ) ) );

	FileContainerIterator fvi = g_fv.begin();
	for( ; fvi != g_fv.end(); ++fvi )
	{
		_splitpath( ( *fvi ).FilePath, drive, dir, fname, ext );
		wsprintf( filename, "%s%s", fname, ext );
		
		nMergeFileHeaderSize += strlen( filename );
	}
	// 헤더 크기 구함 끝

	// 머지 파일 오픈
	CFile MergeFile( szFileName, CFile::modeCreate | CFile::modeWrite );
	
	// 파일 넣기 시작
	MergeFile.Seek( nMergeFileHeaderSize + sizeof( bool ) + sizeof( int ), CFile::begin );
	fvi = g_fv.begin();
	for( ; fvi != g_fv.end(); ++fvi )
	{
		CFile file( ( *fvi ).FilePath, CFile::modeRead );
		BYTE *pBuffer = new BYTE[ ( *fvi ).FileSize ];
		file.Read( pBuffer, ( *fvi ).FileSize );
		// 암호화라면 실제 데이타 암호화 하기 
		if( g_bEncryption )
		{
			int i = 0;
for( i = 0; i < ( *fvi ).FileSize; i++ )
			{
				pBuffer[ i ] = ( (BYTE) pBuffer[ i ] << 4 ) | ( pBuffer[ i ] >> 4 );
				pBuffer[ i ] = ~pBuffer[ i ];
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
	int nFilePostion = nMergeFileHeaderSize + sizeof( bool ) + sizeof( int );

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
		// 머지할 파일 위치 넣기
		memcpy( &pHeader[ nHederWirtePosition ], &nFilePostion, sizeof( int ) ); nHederWirtePosition += sizeof( int );
		
		// 다음 머지할 파일 위치 구하기 : 기존 위치 + 전 파일 크기
		nFilePostion += ( *fvi ).FileSize;

	}

	// 암호화라면
	if( g_bEncryption )
	{
		// xor
		char *pTemp = new char[ nMergeFileHeaderSize ];
		int i = 0;
for( i = 0; i < nMergeFileHeaderSize; i++ )
			pTemp[i] = ~pHeader[i];

		// 헤더 넣기 시작
		MergeFile.Seek( 0, CFile::begin );
		// 암호화인가?
		MergeFile.Write( &bEncryption, sizeof( bool ) );
		// 헤더 크기 넣기
		MergeFile.Write( &nMergeFileHeaderSize, sizeof( int ) );
		// 헤더 넣기
		MergeFile.Write( pTemp, nMergeFileHeaderSize );

		delete [] pTemp;
	}
	else // 암호화가 아니라면
	{
		// 헤더 넣기 시작
		MergeFile.Seek( 0, CFile::begin );
		// 암호화인가?
		MergeFile.Write( &bEncryption, sizeof( bool ) );
		// 헤더 크기 넣기
		MergeFile.Write( &nMergeFileHeaderSize, sizeof( int ) );
		// 헤더 넣기
		MergeFile.Write( pHeader, nMergeFileHeaderSize );
	}

	delete [] pHeader;	

	MergeFile.Close();

//	AfxMessageBox( "성공" );
}

// 디머지 작동 안함
void CResourceToolDoc::DeMergeFile( char *szFileName )
{
	bool bEncryption = FALSE;
	int nFileNumber = 0;
	int nFileNameLength = 0;
	char FileName[MAX_PATH] = "";
	int nFileSIze = 0;
	int nFilePostion = 0;

	CFile MergeFile( szFileName, CFile::modeRead );

	int nHeaderPosition = 0;

	MergeFile.Read( &bEncryption, sizeof( bool ) ); nHeaderPosition += sizeof( bool );
	MergeFile.Read( &nFileNumber, sizeof( short ) ); nHeaderPosition += sizeof( short );

	int i = 0;
for( i = 0; i < nFileNumber; i++ )
	{
		MergeFile.Seek( nHeaderPosition, CFile::begin );
		MergeFile.Read( &nFileNameLength, sizeof( short ) ); nHeaderPosition += sizeof( short );
		MergeFile.Read( FileName, nFileNameLength ); nHeaderPosition += nFileNameLength;
		MergeFile.Read( &nFileSIze, sizeof( int ) ); nHeaderPosition += sizeof( int );
		MergeFile.Read( &nFilePostion, sizeof( int ) ); nHeaderPosition += sizeof( int );

		char *pBuffer = new char[ nFileSIze ];
		MergeFile.Seek( nFilePostion, CFile::begin );
		MergeFile.Read( pBuffer, nFileSIze );
		
		CFile file( FileName, CFile::modeCreate | CFile::modeWrite );
		file.Write( pBuffer, nFileSIze );
		file.Close();
	}

	MergeFile.Close();
}
