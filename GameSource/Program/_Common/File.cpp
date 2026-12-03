#include "stdafx.h"

#include <string.h>
#include <stdio.h>
#include <vector>
#include "file.h"
#include "xutil.h"
//#include <shlwapi.h>

TCHAR NOW_DIR[ 256 ];

void Exit(void);

void SetNowDir( TCHAR* s )
{
	_tcscpy( NOW_DIR, s );
}

BOOL CFileIO::Close(void)
{
	if( fp ) 
	{ 
		fclose( fp ); 
		fp = 0; 
		return TRUE; 
	}
	return FALSE;
}

BOOL CFileIO::Open( LPCTSTR fileName, TCHAR* mode, int f )
{
	TCHAR name[ 256 ];
	if(!fileName||!mode||_tcslen(fileName)>=sizeof(name)/sizeof(name[0])) return FALSE;
	Close();
	_tcscpy( name, fileName );
	if( ( fp = _tfopen( name, mode ) ) )
		return TRUE;
	return FALSE;
}

/*
LPVOID CFileIO::Read(void)
{
	long size = GetLength();
	LPVOID ptr = new BYTE[ size ];
	if( !ptr ) 
		return NULL;
	if( !fread( ptr, size, 1, fp ) ) 
	{ 
		delete ptr; 
		return NULL;
	}
	return ptr;
}
*/

LPVOID CFileIO::Read(void)
{
	if(!fp) return NULL;
	const long size=GetLength();
	if(size<=0||fseek(fp,0,SEEK_SET)!=0) return NULL;
	BYTE* ptr=new BYTE[size];
	if(fread(ptr,1,size,fp)!=(size_t)size) { delete[] ptr; return NULL; }
	return ptr;
}
int CFileIO::PutWideString( LPCTSTR lpszString )
{
	wchar_t wszBuff[ 1024 ];
	int nLen = strlen( lpszString );
	_mbstowcsz( wszBuff, lpszString, nLen + 1 );
	return Write( wszBuff, wcslen( wszBuff ) * 2 );
}
/////////////////////////////////////////////////////////////////////////////

#if defined( __CLIENT ) || defined( __MERGEMASTER ) ||  defined( __PATCHCLIENT )
CResFile::CResFile( LPCTSTR lpszFileName, TCHAR *mode, int f ) 
{ 
	m_bResouceInFile = FALSE;
	m_nFileSize = 0;
	m_nFileBeginPosition = 0;
	m_nFileCurrentPosition = 0;
	m_nFileEndPosition = 0;
	m_bEncryption = FALSE;  
	ZeroMemory( m_szFileName, sizeof( m_szFileName ) );
	Open( lpszFileName, mode, f ); 
}
CResFile::CResFile() 
{ 
	m_bResouceInFile = FALSE;
	m_nFileSize = 0;
	m_nFileBeginPosition = 0;
	m_nFileCurrentPosition = 0;
	m_nFileEndPosition = 0;
	m_bEncryption = FALSE;  
	ZeroMemory( m_szFileName, sizeof( m_szFileName ) );
}
 
BOOL CResFile::Close( void )
{
	if( !m_bResouceInFile )
		return CFileIO::Close();
	else
	{
		if( INVALID_HANDLE_VALUE != ( HANDLE )m_File.m_hFile )
			m_File.Close();
		m_bResouceInFile=FALSE;
		return TRUE;
	}
}
/*
void CResFile::ScanSubResource( LPCTSTR lpszRootPath )
{
	struct _finddata_t c_file;
	long hFile;
	int i;
	TCHAR path[ 128 ], drive[ 64 ], dir[ 64 ], name[ 64 ], ext[ 64 ];
	_splitpath( s.token, drive, dir, name, ext );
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
*/
CMapStringToPtr CResFile::m_mapResource;



struct CheckedResourceEntry
{
	char name[_MAX_FNAME];
	DWORD size,offset;
};
static bool ParseResourceHeader(const char* data,size_t length,ULONGLONG total,ULONGLONG payload,std::vector<CheckedResourceEntry>& entries)
{
	if(!data||length<9||payload>total) return false;
	WORD count=0; memcpy(&count,data+7,sizeof(count));
	size_t pos=9;
	std::vector<CheckedResourceEntry> pending;
	const size_t tail=sizeof(int)+sizeof(time_t)+sizeof(int);
	if(count>(length-pos)/(sizeof(WORD)+1+tail)) return false;
	for(WORD i=0;i<count;++i)
	{
		WORD nameLen=0;
		if(length-pos<sizeof(nameLen)) return false;
		memcpy(&nameLen,data+pos,sizeof(nameLen)); pos+=sizeof(nameLen);
		if(!nameLen||nameLen>=_MAX_FNAME||length-pos<nameLen||length-pos-nameLen<tail) return false;
		if(memchr(data+pos,0,nameLen)) return false;
		CheckedResourceEntry e={};
		memcpy(e.name,data+pos,nameLen); pos+=nameLen;
		int size=0,offset=0;
		memcpy(&size,data+pos,sizeof(size)); pos+=sizeof(size)+sizeof(time_t);
		memcpy(&offset,data+pos,sizeof(offset)); pos+=sizeof(offset);
		if(size<0||offset<0||(ULONGLONG)offset<payload||(ULONGLONG)offset+size>total||(ULONGLONG)offset+size>INT_MAX) return false;
		e.size=(DWORD)size; e.offset=(DWORD)offset;
		pending.push_back(e);
	}
	entries.swap(pending); return true;
}
static bool ReadResourceHeader(CFile& file,BYTE& key,bool& encrypted,std::vector<CheckedResourceEntry>& entries)
{
	BYTE flag=0; int length=0;
	const ULONGLONG total=file.GetLength();
	const size_t prefix=sizeof(key)+sizeof(flag)+sizeof(length);
	if(total<prefix||file.Read(&key,sizeof(key))!=sizeof(key)||file.Read(&flag,sizeof(flag))!=sizeof(flag)||
		file.Read(&length,sizeof(length))!=sizeof(length)||flag>1||length<9||length>64*1024*1024||
		(ULONGLONG)length>total-prefix) return false;
	std::vector<char> data(length);
	if(file.Read(&data[0],length)!=(UINT)length) return false;
	for(int i=0;i<length;++i) data[i]=(char)CResFile::Decryption(key,(BYTE)data[i]);
	if(!ParseResourceHeader(&data[0],data.size(),total,prefix+data.size(),entries)) return false;
	encrypted=flag!=0; return true;
}
void CResFile::AddResource( TCHAR* lpszResName )
{
	if(!lpszResName||strlen(lpszResName)>=sizeof(((RESOURCE*)0)->szResourceFile)) return;
	TCHAR drive[_MAX_DRIVE],dir[_MAX_DIR],name[_MAX_FNAME],ext[_MAX_EXT];
	if(_splitpath_s(lpszResName,drive,sizeof(drive),dir,sizeof(dir),name,sizeof(name),ext,sizeof(ext))!=0) return;
	CFile file;
	if(!file.Open(lpszResName,CFile::modeRead)) return;
	BYTE key=0; bool encrypted=false; std::vector<CheckedResourceEntry> entries;
	if(!ReadResourceHeader(file,key,encrypted,entries)) return;
	for(size_t i=0;i<entries.size();++i) if(strlen(dir)+strlen(entries[i].name)>=_MAX_PATH) return;
	for(size_t i=0;i<entries.size();++i)
	{
		const CheckedResourceEntry& e=entries[i];
		char full[_MAX_PATH]; strcpy_s(full,dir); strcat_s(full,e.name); strlwr(full);
		RESOURCE* item=new RESOURCE; ZeroMemory(item,sizeof(*item));
		item->dwOffset=e.offset; item->dwFileSize=e.size; item->byEncryptionKey=key; item->bEncryption=encrypted;
		strcpy_s(item->szResourceFile,lpszResName); strlwr(item->szResourceFile);
		void* old=NULL; m_mapResource.Lookup(full,old); m_mapResource.SetAt(full,item); delete (RESOURCE*)old;
	}
}

bool CompareExt( LPCTSTR szName, LPCTSTR szExt )
{
	int nExt = strlen( szExt );
	int n = strlen( szName );
	if( n < nExt )
		return false;
	return ( memcmp( szName + n - nExt, szExt, nExt ) == 0 );
}

void CResFile::ScanResource( LPCTSTR lpszRootPath )
{
	if(!lpszRootPath||strlen(lpszRootPath)+3>=128) return;
	char search[128]; strcpy_s(search,lpszRootPath); strcat_s(search,"*.*");
	struct _finddata_t item; intptr_t handle=_findfirst(search,&item);
	if(handle==-1) return;
	do
	{
		strlwr(item.name);
		if(strlen(lpszRootPath)+strlen(item.name)+1>=128) continue;
		char full[128]; strcpy_s(full,lpszRootPath); strcat_s(full,item.name);
		if(item.attrib&_A_SUBDIR)
		{
			if(!strcmp(item.name,".")||!strcmp(item.name,"..")) continue;
			DWORD attr=GetFileAttributes(full);
			if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)) continue;
			strcat_s(full,"\\"); ScanResource(full);
		}
		else if(CompareExt(item.name,".res")) AddResource(full);
	}while(_findnext(handle,&item)==0);
	_findclose(handle);
}


void CResFile::FreeResource()
{
	CString strNameName;
	RESOURCE* lpRes;
	POSITION pos;
	pos = m_mapResource.GetStartPosition();
	while( pos )
	{
		m_mapResource.GetNextAssoc( pos, strNameName, (void*&) lpRes );
		delete lpRes;
	}
	m_mapResource.RemoveAll();
}
BOOL CResFile::Open( LPCTSTR lpszFileName, TCHAR *mode, int f /* = 1  */)
{
	if(!lpszFileName||!mode||strlen(lpszFileName)>=_MAX_PATH) return FALSE;
	Close();
	m_bResouceInFile=FALSE;
#ifdef __VFILEOPEN_20050215
	if( CFileIO::Open( lpszFileName, mode, f ) == TRUE )
		return TRUE;
#endif
	char szSerchPath[MAX_PATH];
	GetCurrentDirectory( sizeof( szSerchPath ), szSerchPath );
	TCHAR drive[_MAX_DRIVE], dir[_MAX_DIR], name[ _MAX_FNAME ], ext[_MAX_EXT];
	_splitpath( lpszFileName, drive, dir, name, ext );
	
	TCHAR szFileName[ _MAX_PATH ];
	RESOURCE* lpRes;
	strcpy( szFileName, lpszFileName );
	strlwr( szFileName );
	m_bResouceInFile = FALSE;
	if( m_mapResource.Lookup( szFileName, (void*&) lpRes ) )
	{
		CFileException fileExc;
		if( m_File.Open( lpRes->szResourceFile, CFile::modeRead | CFile::shareDenyNone, &fileExc ) )
		{
			const ULONGLONG end=(ULONGLONG)lpRes->dwOffset+lpRes->dwFileSize;
			if(end>INT_MAX||end>m_File.GetLength()) { m_File.Close(); return FALSE; }
			m_nFileSize = lpRes->dwFileSize;
			m_nFileBeginPosition = lpRes->dwOffset;
			m_nFileCurrentPosition = lpRes->dwOffset;
			m_nFileEndPosition = lpRes->dwOffset + m_nFileSize;
			m_byEncryptionKey = lpRes->byEncryptionKey;
			m_bEncryption = lpRes->bEncryption;
			m_File.Seek( m_nFileCurrentPosition, CFile::begin );
			m_bResouceInFile = TRUE;
			//m_File.Close();
			return TRUE;
		}
#ifndef __MERGEMASTER
		switch( fileExc.m_cause )
		{
			case CFileException::none: ::Error( "FileError - No error occurred" ); break;
			case CFileException::generic: ::Error( "FileError - generic" ); break;	
			case CFileException::fileNotFound: ::Error( "FileError - fileNotFound" ); break;	
			case CFileException::badPath: ::Error( "FileError - badPath" ); break;	
			case CFileException::tooManyOpenFiles: ::Error( "FileError - tooManyOpenFiles" ); break;	
			case CFileException::accessDenied: ::Error( "FileError - accessDenied" ); break;	
			case CFileException::invalidFile: ::Error( "FileError - invalidFile" ); break;	
			case CFileException::removeCurrentDir: ::Error( "FileError - removeCurrentDir" ); break;	
			case CFileException::directoryFull: ::Error( "FileError - directoryFull" ); break;	
			case CFileException::badSeek: ::Error( "FileError - badSeek" ); break;	
			case CFileException::hardIO: ::Error( "FileError - hardIO" ); break;	
			case CFileException::sharingViolation: ::Error( "FileError - sharingViolation" ); break;	
			case CFileException::lockViolation: ::Error( "FileError - lockViolation" ); break;	
			case CFileException::diskFull: ::Error( "FileError - The disk is full." ); break;	
			case CFileException::endOfFile: ::Error( "FileError - The end of file was reached" ); break;	
		}
		::Error( "CResFile Open Error FileName = %s, Resource = %s\n", szFileName, lpRes->szResourceFile );
#endif
		/*
		if( g_Option.m_nToggleScreen )
		{
			FILEOUT( "ScanFile.txt", "CResFile Open Error FileName = %s, Resource = %s\n", szFileName, lpRes->szResourceFile );
			CString strNameName;
			RESOURCE* lpRes2;
			POSITION pos = m_mapResource.GetStartPosition();
			while( pos )
			{
				m_mapResource.GetNextAssoc( pos, strNameName, (void*&) lpRes2 );
				if( !strcmp( lpRes2->szResourceFile, lpRes->szResourceFile) )
					FILEOUT( "ScanFile.txt", "File = %s", strNameName );
			}
		}
		*/
		return FALSE;
	}
#ifdef __VFILEOPEN_20050215
	return FALSE;
#else
	return CFileIO::Open( lpszFileName, mode, f );
#endif
	//return FindFile( szSerchPath, lpszFileName, mode, f );
}

BOOL CResFile::FindFile(char *szSerchPath, LPCTSTR lpszFileName, TCHAR *mode, int f )
{
	HANDLE hSrch;
	WIN32_FIND_DATA wfd;
	BOOL bResult=TRUE;
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char dir1[_MAX_DIR];
	char dir2[_MAX_DIR];
	char fname[_MAX_FNAME];
	char ext[_MAX_EXT];
	char filepath[_MAX_PATH];
	TCHAR szFileName[_MAX_FNAME];	

	_splitpath( lpszFileName, drive, dir1, szFileName, ext );
	wsprintf( szFileName, "%s%s", szFileName, ext );

	_splitpath( szSerchPath, drive, dir2, fname, ext );
	if( dir1[ 0 ] == '\0' )
		wsprintf( szSerchPath, "*.res" );
	else
		wsprintf( szSerchPath, "%s\\*.res", dir1 );

	_splitpath( szSerchPath, drive, dir, fname, ext );

	if( ( hSrch = FindFirstFile( szSerchPath, &wfd ) ) != INVALID_HANDLE_VALUE )
	{
		while ( bResult ) 
		{
			_tcslwr( wfd.cFileName );
			_splitpath( wfd.cFileName, NULL, NULL, NULL, ext );
			if (wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) 
			{
				// 디렉토리 생략
				/*
				if (wfd.cFileName[0]!='.') 
				{
					wsprintf(newpath,"%s%s%s\\*.*",drive,dir,wfd.cFileName);
					FindFileRecursive(newpath, fileName );
				}
				*/
			} 
			else 
			{
				// .Res 파일을 찾았다면
				if( 0 == strcmpi( ext, ".res" ) )
				{
					wsprintf( filepath, "%s%s%s", drive, dir, wfd.cFileName);
					// .Res 파일 안에서 원하는 파일을 찾았다면
					if( TRUE == FindFileFromResource( filepath, szFileName ) )
					{
						FindClose(hSrch);
						return TRUE;
					}
				}
			}
			bResult = FindNextFile(hSrch,&wfd);
		}
		FindClose( hSrch );
	}
	// 찾는 파일이 외부에 있다면
	//if( 0 == strcmpi( szFileName, wfd.cFileName ) )
	//{
	m_bResouceInFile = FALSE;
	return CFileIO::Open( lpszFileName, mode, f );
}

BOOL CResFile::FindFileFromResource( char *filepath, LPCTSTR lpszFileName )
{
	if(!filepath||!lpszFileName) return FALSE;
	Close();
	if(!m_File.Open(filepath,CFile::modeRead)) return FALSE;
	BYTE key=0; bool encrypted=false; std::vector<CheckedResourceEntry> entries;
	if(!ReadResourceHeader(m_File,key,encrypted,entries)) { m_File.Close(); return FALSE; }
	for(size_t i=0;i<entries.size();++i)
	{
		const CheckedResourceEntry& e=entries[i];
		if(strcmpi(lpszFileName,e.name)!=0) continue;
		if(m_File.Seek(e.offset,CFile::begin)!=e.offset) break;
		strcpy_s(m_szFileName,e.name); m_nFileSize=e.size; m_nFileBeginPosition=m_nFileCurrentPosition=e.offset;
		m_nFileEndPosition=e.offset+e.size; m_byEncryptionKey=key; m_bEncryption=encrypted; m_bResouceInFile=TRUE; return TRUE;
	}
	m_File.Close(); return FALSE;
}

LPVOID CResFile::Read( void )
{
	if(!m_bResouceInFile) return CFileIO::Read();
	if(m_nFileSize>LONG_MAX||Seek(0,SEEK_SET)<0) return NULL;
	BYTE* ptr=new BYTE[m_nFileSize?m_nFileSize:1];
	if(m_nFileSize && Read(ptr,1,m_nFileSize)!=m_nFileSize) { delete[] ptr; return NULL; }
	return ptr;
}

size_t CResFile::Read( void *ptr, size_t size, size_t n /* = 1  */ )
{
	if(!m_bResouceInFile) return CFileIO::Read(ptr,size,n);
	if(!ptr||!size||!n||n>SIZE_MAX/size||m_nFileCurrentPosition<m_nFileBeginPosition||m_nFileCurrentPosition>m_nFileEndPosition) return 0;
	const size_t available=m_nFileEndPosition-m_nFileCurrentPosition;
	const size_t requested=size*n;
	const UINT count=(UINT)(requested<available?requested:available);
	if(!count) return 0;
	const UINT actual=m_File.Read(ptr,count);
	m_nFileCurrentPosition+=actual;
	if(IsEncryption()) for(UINT i=0;i<actual;++i) ((BYTE*)ptr)[i]=Decryption(m_byEncryptionKey,((BYTE*)ptr)[i]);
	return actual; // preserve legacy packaged-file byte-count convention
}

long CResFile::GetLength( void )
{
	if( !m_bResouceInFile )
		return CFileIO::GetLength();
	else
		return m_nFileSize;
}

int CResFile::Seek( long offset, int whence )
{
	if(!m_bResouceInFile) return CFileIO::Seek(offset,whence);
	long long target;
	if(whence==SEEK_SET) target=(long long)m_nFileBeginPosition+offset;
	else if(whence==SEEK_CUR) target=(long long)m_nFileCurrentPosition+offset;
	else if(whence==SEEK_END) target=(long long)m_nFileEndPosition+offset;
	else return -1;
	if(target<m_nFileBeginPosition||target>m_nFileEndPosition||target>INT_MAX) return -1;
	if(m_File.Seek(target,CFile::begin)!=(ULONGLONG)target) return -1;
	m_nFileCurrentPosition=(DWORD)target;
	return (int)m_nFileCurrentPosition;
}

long CResFile::Tell()
{
	if( !m_bResouceInFile )
		return CFileIO::Tell();
	else
		return m_nFileCurrentPosition - m_nFileBeginPosition;
}

char CResFile::GetC( void )
{
	if(!m_bResouceInFile) return CFileIO::GetC();
	char c=0; return Read(&c,1,1)==1?c:(char)EOF;
}

WORD CResFile::GetW( void )
{
	if(!m_bResouceInFile) return CFileIO::GetW();
	WORD w=0; return Read(&w,1,sizeof(w))==sizeof(w)?w:0;
}

#pragma warning( disable : 4700 ) // CResFile::GetDW 함수내의 초기화 warning을 무시합니다.

DWORD CResFile::GetDW( void )
{
	if(!m_bResouceInFile) return CFileIO::GetDW();
	DWORD dw=0; return Read(&dw,1,sizeof(dw))==sizeof(dw)?dw:0;
}
#pragma warning( default : 4700 ) // 다시 되돌립니다.


int	CResFile::Flush( void )
{
	if( !m_bResouceInFile )
		return CFileIO::Flush();
	else
	{
		m_File.Flush();
		return 0;
	}
}
#endif

CFileFinder::CFileFinder()
{
	m_pos = 0;
	m_lHandle = 0;
	m_bResFile = FALSE;
}
CFileFinder::~CFileFinder()
{
}

BOOL CFileFinder::WildCmp( LPCTSTR lpszWild, LPCTSTR lpszString ) 
{
	char* wild = (char*)lpszWild;
    char* string = (char*)lpszString;
	char* cp,* mp;

	while ((*string) && (*wild != '*')) 
	{
		if ((*wild != *string) && (*wild != '?')) 
		{
			return 0;
		}
		wild++;
		string++;
	}
	while (*string) 
	{
		if (*wild == '*') 
		{
			if (!*++wild) 
			{
				return 1;
			}
			mp = wild;
			cp = string+1;
		} 
		else 
		if ((*wild == *string) || (*wild == '?')) 
		{
			wild++;
			string++;
		} 
		else 
		{
			wild = mp;
			string = cp++;
		}
	}
	while (*wild == '*') 
	{
		wild++;
	}
	return !*wild;
}

BOOL CFileFinder::FindFirst( LPCTSTR lpFilespec, struct _finddata_t *fileinfo )
{
#if defined( __CLIENT ) || defined( __MERGEMASTER )  || defined( __PATCHCLIENT ) 
	CHAR filespec[ _MAX_PATH ];
	strcpy( filespec, lpFilespec );
	strlwr( filespec );

	CHAR szPath [ _MAX_PATH ];
	CHAR szFile[ _MAX_PATH ];

	TCHAR drive[_MAX_DRIVE], dir[_MAX_DIR], name[ _MAX_FNAME ], ext[_MAX_EXT];
	_splitpath( lpFilespec, drive, dir, name, ext );

	// 드라이브명이 들어 있으면 완전한 path다. 그러므로 그냥 카피 
	if( drive[ 0 ] )
	{
		_tcscpy( m_szFilespec, lpFilespec );
	}
	// 드리이브명이 없으면 현재 path의 연장이다. 
	else
	{
		::GetCurrentDirectory( _MAX_PATH, szPath );
		_tcscpy( m_szFilespec, szPath );
		_tcscat( m_szFilespec, "\\" );
		_tcscat( m_szFilespec, lpFilespec );
	}
	strlwr( m_szFilespec );

	CString strNameName;
	RESOURCE* lpRes;
	m_pos = CResFile::m_mapResource.GetStartPosition();
	while( m_pos )
	{
		CResFile::m_mapResource.GetNextAssoc( m_pos, strNameName, (void*&) lpRes );
		_tcscpy( szFile, szPath );
		_tcscat( szFile, "\\" );
		_tcscat( szFile, strNameName );
		strlwr( szFile );

		if( WildCmp( m_szFilespec, szFile ) )
		{
			_splitpath( strNameName, drive, dir, name, ext );
			strcpy( fileinfo->name, name );
			strcat( fileinfo->name, ext );
			fileinfo->size = lpRes->dwFileSize;
			fileinfo->attrib = _A_NORMAL;
			m_bResFile = TRUE;
			return TRUE;
		}
	}
#endif
	m_bResFile = 0;
	m_lHandle = _findfirst( lpFilespec, fileinfo );
	if( m_lHandle == -1 ) 
		return FALSE;
	return TRUE;
}
BOOL CFileFinder::FindNext( struct _finddata_t *fileinfo )
{
#if defined( __CLIENT ) || defined( __MERGEMASTER )  || defined( __PATCHCLIENT ) 
	if( m_bResFile == 1 )
	{
		TCHAR drive[_MAX_DRIVE], dir[_MAX_DIR], name[ _MAX_FNAME ], ext[_MAX_EXT];
		CHAR szPath [_MAX_PATH];
		CHAR szFile[_MAX_PATH];
		CString strNameName;
		RESOURCE* lpRes;
		::GetCurrentDirectory( _MAX_PATH, szPath );

		while( m_pos )
		{
			CResFile::m_mapResource.GetNextAssoc( m_pos, strNameName, (void*&) lpRes );
			_tcscpy( szFile, szPath );
			_tcscat( szFile, "\\" );
			_tcscat( szFile, strNameName );
			strlwr( szFile );

			if( WildCmp( m_szFilespec, szFile ) )
			{
				_splitpath( strNameName, drive, dir, name, ext );
				strcpy( fileinfo->name, name );
				strcat( fileinfo->name, ext );
				fileinfo->size = lpRes->dwFileSize;
				fileinfo->attrib = _A_NORMAL;
				return TRUE;
			}
		}
		return FALSE;
	}
#endif
	if( _findnext( m_lHandle, fileinfo ) == 0 )
		return TRUE;
	return FALSE;
}
void CFileFinder::FindClose()
{
	if( m_bResFile == 0 && m_lHandle != -1 )
		_findclose( m_lHandle );
}
