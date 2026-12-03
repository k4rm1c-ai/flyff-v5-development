#include "StdAfx.h"
#include "Access.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

void CAccount::Serialize( CAr & ar )
{
	if( ar.IsStoring() )
	{
		ar.WriteString( m_lpszAccount );
		ar.WriteString( m_lpszPassword );
#ifndef __USE_ODBC
		int i = 0;
for( i = 0; i < 5; i++ )
			ar.WriteString( m_lpFileName[i] );
#endif
	}
	else
	{
		ar.ReadString( m_lpszAccount );
		ar.ReadString( m_lpszPassword );
#ifndef __USE_ODBC
		int i = 0;
for( i = 0; i < 5; i++ )
			ar.ReadString( m_lpFileName[i] );
		sprintf( m_lpFileName[5], "%s\\%s.profile", DIR_ACCOUNT, m_lpszAccount );
#endif
	}
}

CAccess::CAccess()
{
	m_2Account.SetSize( 1024, 4096, 1024 );
	m_2Player.SetSize( 2048, 8192, 2048 );
}

CAccess::~CAccess()
{
	Free();
}

void CAccess::Free( void )
{
	CMclAutoLock Lock( m_AddRemoveLock );

	CAccountBucket* pAccountBucket	= m_2Account.GetFirstActive();
	while( pAccountBucket )
	{
		delete pAccountBucket->m_value;
		pAccountBucket	= pAccountBucket->pNext;
	}
	m_2Account.RemoveAll();
	
	CPlayerBucket* pPlayerBucket		= m_2Player.GetFirstActive();
	while( pPlayerBucket )
	{
		delete pPlayerBucket->m_value;
		pPlayerBucket		= pPlayerBucket->pNext;
	}
	m_2Player.RemoveAll();
}

CAccount* CAccess::GetAccount( LPCSTR lpszAccount )
{
#ifdef __USE_ODBC
	static BYTE lpBuf[8192];
	CAccount* pAccount;
	if( m_2Account.Lookup( lpszAccount, pAccount ) )
		return pAccount;
	
	char lpszPassword[17];
	ZeroMemory( lpszPassword, sizeof( lpszPassword ) );

	if( TRUE == g_DbManager.GetAccount( lpszAccount, lpszPassword ) )		
	{
		pAccount = new CAccount;
		strcpy( pAccount->m_lpszAccount, lpszAccount );
		strcpy( pAccount->m_lpszPassword, lpszPassword );
		m_2Account.SetAt( lpszAccount, pAccount );
		return pAccount;
	}
#else
	static BYTE lpBuf[8192];
	CAccount* pAccount;
	
	if( m_2Account.Lookup( lpszAccount, pAccount ) )
		return pAccount;

	static char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.profile", DIR_ACCOUNT, lpszAccount );

	CFile file;
	if( file.Open( lpFileName, CFile::modeRead ) )
	{
		UINT uSize;

		file.Read( &uSize, sizeof(uSize) );		// Read from file
		file.Read( lpBuf, uSize );

		CAr ar( lpBuf, uSize );		// Serialize
		pAccount	= new CAccount;
		pAccount->Serialize( ar );
		m_2Account.SetAt( lpszAccount, pAccount );
		return pAccount;
	}
#endif
	return NULL;
}

CAccount* CAccess::CreateAccount( LPCSTR lpszAccount, LPCSTR lpszPassword )
{
#ifdef __USE_IOCP_ODBC
	CAccount *pAccount = new CAccount( lpszAccount, lpszPassword );
	m_AddRemoveLock.Enter();
	m_2Account.SetAt( lpszAccount, pAccount );
	m_AddRemoveLock.Leave();
	return pAccount;
#endif	// __USE_IOCP_ODBC
/*
#ifdef __USE_ODBC
	if( g_DbManager.CreateAccount( lpszAccount, lpszPassword ) == 1 )			// 계정 추가 성공
	{
		CAccount* pAccount	= new CAccount( lpszAccount, lpszPassword );
		SaveAccount( pAccount );

		m_AddRemoveLock.Enter();
		m_2Account.SetAt( lpszAccount, pAccount );
		m_AddRemoveLock.Leave();

		return pAccount;
	}
#else	// __USE_ODBC
	static char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.profile", DIR_ACCOUNT, lpszAccount );

	if( !IsFileExists( lpFileName ) )
	{
		CAccount* pAccount	= new CAccount( lpszAccount, lpszPassword );
		SaveAccount( pAccount );

		m_AddRemoveLock.Enter();
		m_2Account.SetAt( lpszAccount, pAccount );
		m_AddRemoveLock.Leave();

		return pAccount;
	}
#endif	// __USE_ODBC
*/
	return NULL;
}

BOOL CAccess::SaveAccount( CAccount* pAccount )
{
#ifdef __USE_ODBC
	int ret = 0;
	ret = g_DbManager.SaveAccount( pAccount->m_lpszAccount, pAccount->m_lpszPassword );	// 비밀번호 변경
	if( ret == 1)
		return TRUE;
#else
	CFile file;
	if( file.Open( pAccount->m_lpFileName[5], CFile::modeCreate | CFile::modeWrite ) )
	{
		CAr ar;
		int nSize;

		pAccount->Serialize( ar );
		LPBYTE lpBuf	= ar.GetBuffer( &nSize );
		file.Write( &nSize, sizeof(nSize) );
		file.Write( lpBuf, nSize );

		return TRUE;
	}
#endif
	// File could not be opened
	return FALSE;
}

LONG CAccess::RemoveAccount( LPCSTR lpszAccount, LPCSTR lpszPassword )
{
#ifdef __USE_ODBC
	CAccount* pAccount	= GetAccount( lpszAccount );
	if( pAccount )
	{
		if( !strcmp( lpszPassword, pAccount->m_lpszPassword ) )
		{
			g_DbManager.RemoveAccount( lpszAccount );							// 계정과 해당 캐릭터 다 삭제
			return NO_ERROR;
		}
		return ERROR_INVALID_PASSWORD;
	}
#else
	CAccount* pAccount	= GetAccount( lpszAccount );
	if( pAccount )
	{
		 if( !strcmp( lpszPassword, pAccount->m_lpszPassword ) )
		 {
			int i = 0;
for( i = 0; i < 5; i++ )
				RemovePlayer( pAccount, i );

			DeleteFile( pAccount->m_lpFileName[5] );
			m_AddRemoveLock.Enter();
			SAFE_DELETE( pAccount );
			m_2Account.RemoveKey( lpszAccount );
			m_AddRemoveLock.Leave();

			return NO_ERROR;
		}
		return ERROR_INVALID_PASSWORD;
	}
#endif
	return ERROR_INVALID_SERVICE_ACCOUNT;
}

LPBYTE CAccess::GetPlayer( int* pnBufSize, LPCSTR lpszPlayer )
{
	ASSERT( lpszPlayer );

	*pnBufSize	= 0;

	if( *lpszPlayer	== '\0' )
		return NULL;
	
	CPlayer* pPlayer;
	if( m_2Player.Lookup( lpszPlayer, pPlayer ) )
	{
		*pnBufSize	= pPlayer->m_uBufSize;
		return pPlayer->m_lpBuf;
	}

#ifdef __USE_ODBC
	pPlayer		= new CPlayer;
	if( g_DbManager.GetPlayer( lpszPlayer, pPlayer->m_uBufSize, pPlayer->m_lpBuf ) == 1 )	// 캐릭터 로드
	{
		*pnBufSize = pPlayer->m_uBufSize;
		m_2Player.SetAt( lpszPlayer, pPlayer );
		return pPlayer->m_lpBuf;
	}
	else
		delete pPlayer;
#else
	char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.player", DIR_PLAYER, lpszPlayer );

	CFile file;
	if( file.Open( lpFileName, CFile::modeRead ) )
	{
		pPlayer		= new CPlayer;
		file.Read( &( pPlayer->m_uBufSize ), sizeof(pPlayer->m_uBufSize) );
		*pnBufSize	= pPlayer->m_uBufSize;
		file.Read( pPlayer->m_lpBuf, pPlayer->m_uBufSize );
		m_2Player.SetAt( lpszPlayer, pPlayer );
		return pPlayer->m_lpBuf;
	}
#endif
	return NULL;
}

LPBYTE CAccess::GetPlayer( int* pnBufSize, CAccount* pAccount, BYTE nSlot )
{
	ASSERT( pAccount );

#ifdef __USE_ODBC
	char inputcharactername[32];
	ZeroMemory(inputcharactername, sizeof( inputcharactername ) );
	g_DbManager.GetPlayer( pAccount->m_lpszAccount, nSlot, inputcharactername );	// 캐릭터 이름 구함
	return GetPlayer( pnBufSize, inputcharactername );
#else
	return GetPlayer( pnBufSize, pAccount->m_lpFileName[nSlot] );
#endif
	return NULL;
}

LPBYTE CAccess::GetPlayer( int* pnBufSize, LPCSTR lpszAccount, LPCSTR lpszPassword, BYTE nSlot, BOOL bAuthentication )
{
	CAccount* pAccount;

	*pnBufSize	= 0;
	if( m_2Account.Lookup( lpszAccount, pAccount ) )
	{
		if( bAuthentication && strcmp( lpszPassword, pAccount->m_lpszPassword ) )	// Invalid password
			return NULL;

#ifdef __USE_ODBC
		return GetPlayer( pnBufSize, pAccount, nSlot );
#else
		return GetPlayer( pnBufSize, pAccount->m_lpFileName[nSlot] );
#endif
	}
	return NULL;
}

LONG CAccess::CreatePlayer( LPBYTE lpBuf, int nBufSize, CAccount* pAccount, BYTE nSlot, LPCSTR lpszPlayer )
{
#ifdef __USE_ODBC
	ASSERT( pAccount );
	CMclAutoLock Lock( m_AddRemoveLock );

	// 캐릭터 추가
	int ret = g_DbManager.CreatePlayer( lpszPlayer, pAccount->m_lpszAccount, nSlot, nBufSize, lpBuf );
	if(ret == 1)
	{
		return NO_ERROR;
	}
	else if(ret == 0)
	{
		return ERROR_USER_EXISTS;
	}
#else
	int nSize;

	ASSERT( pAccount );
	CMclAutoLock Lock( m_AddRemoveLock );

	if( GetPlayer( &nSize, lpszPlayer ) )
		return ERROR_USER_EXISTS;

	if( pAccount && *( pAccount->m_lpFileName[nSlot] ) == '\0' )
	{
		strcpy( pAccount->m_lpFileName[nSlot], lpszPlayer );
		SaveAccount( pAccount );
		SavePlayer( lpBuf, nBufSize, pAccount->m_lpFileName[nSlot] );
		return NO_ERROR;
	}
#endif
	return ERROR_INVALID_SERVICE_ACCOUNT;
}

BOOL CAccess::SavePlayer( LPBYTE lpBuf, int nBufSize, LPCSTR lpszPlayer )
{
	CPlayer* pPlayer;
	if( !m_2Player.Lookup( lpszPlayer, pPlayer ) ) {
		pPlayer		= new CPlayer;
		m_2Player.SetAt( lpszPlayer, pPlayer );
	}
	pPlayer->m_uBufSize		= nBufSize;
	memcpy( pPlayer->m_lpBuf, lpBuf, nBufSize );

#ifdef __USE_ODBC
	int ret = 0;
	ret = g_DbManager.SavePlayer( lpszPlayer, nBufSize, lpBuf );				// 캐릭터 저장
	if( ret == 1 )
		return TRUE;
#else
	char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.player", DIR_PLAYER, lpszPlayer );

	CFile file;
	if( file.Open( lpFileName, CFile::modeCreate | CFile::modeWrite ) )
	{
		file.Write( &pPlayer->m_uBufSize, sizeof(pPlayer->m_uBufSize) );
		file.Write( pPlayer->m_lpBuf, pPlayer->m_uBufSize );
//		file.Close();
		return TRUE;
	}
#endif
	return FALSE;
}

BOOL CAccess::SavePlayer( CAr & ar, LPCSTR lpszPlayer )
{
	CPlayer* pPlayer;
	if( !m_2Player.Lookup( lpszPlayer, pPlayer ) ) {
		pPlayer		= new CPlayer;
		m_2Player.SetAt( lpszPlayer, pPlayer );
	}

	ar >> pPlayer->m_uBufSize;
	ar.Read( pPlayer->m_lpBuf, pPlayer->m_uBufSize );
#ifdef __USE_ODBC
	int ret = 0;
	ret = g_DbManager.SavePlayer( lpszPlayer, pPlayer->m_uBufSize, pPlayer->m_lpBuf );	// 캐릭터 저장
	if( ret == 1 )
		return TRUE;
#else
	char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.player", DIR_PLAYER, lpszPlayer );

	CFile file;
	if( file.Open( lpFileName, CFile::modeCreate | CFile::modeWrite ) )
	{
		file.Write( &pPlayer->m_uBufSize, sizeof(pPlayer->m_uBufSize) );
		file.Write( pPlayer->m_lpBuf, pPlayer->m_uBufSize );
//		file.Close();
		return TRUE;
	}
#endif
	return FALSE;
}

BOOL CAccess::RemovePlayer( CAccount* pAccount, BYTE nSlot )
{
#ifdef __USE_ODBC
	char inputcharactername[32];
	ZeroMemory( inputcharactername, sizeof( inputcharactername ) );
	int ret = 0;
	ret = g_DbManager.GetPlayer( pAccount->m_lpszAccount, nSlot, inputcharactername );	// 캐릭터 이름 가져오기
	if( ret == 1 && inputcharactername[0] != 0 )
	{
		if( g_DbManager.RemovePlayer( inputcharactername ) != 1 )						// 캐릭터 삭제
			return FALSE;
	}
#else
	ASSERT( pAccount );
	char* lpszPlayer	= pAccount->m_lpFileName[nSlot];

	if( *lpszPlayer	== '\0' )
		return FALSE;

	CPlayer* pPlayer;
	
	CMclAutoLock Lock( m_AddRemoveLock );

	if( m_2Player.Lookup( lpszPlayer, pPlayer ) )
	{
		SAFE_DELETE( pPlayer );
		m_2Player.RemoveKey( lpszPlayer );
	}
	char lpFileName[MAX_PATH];
	sprintf( lpFileName, "%s\\%s.player", DIR_PLAYER, lpszPlayer );
	DeleteFile( lpFileName );
//	memset( pAccount->m_lpFileName[nSlot], 0, MAX_PATH );
	*( pAccount->m_lpFileName[nSlot] )	= '\0';
	SaveAccount( pAccount );
#endif
	return TRUE;
}
/*
u_long CAccess::GetPlayerID( LPCSTR lpszPlayer )
{
	m_idPlayer++;
	AppendPlayerID( lpszPlayer );
	return m_idPlayer;
}

BOOL CAccess::OpenPlayerIDFile( void )
{
static	\
char lpBuf[32];

	CFile file;
	if( file.Open( _T( "PlayerID.bin" ), CFile::modeRead ) ) {
		m_idPlayer	= 0;	

		u_long i;
		BYTE len;
		
		DWORD dwLength	= file.GetLength();
		while( dwLength )
		{
			file.Read( (void*)&i, sizeof(u_long) );
			file.Read( (void*)&len, sizeof(BYTE) );
			file.Read( (void*)lpBuf, (u_int)len );
			m_ulong2str[i]	= lpBuf;
			dwLength	-= ( sizeof(u_long) + sizeof(BYTE) + len );
			m_idPlayer	= i;
		}
		return TRUE;
	}
	else {
		ASSERT( 0 );
//		m_idPlayer	= 0;
	}
	return FALSE;
}

BOOL CAccess::AppendPlayerID( const CHAR* lpszPlayer )
{
static	\
char lpBuf[1024];

	CFile file;
	if( file.Open( _T( "PlayerID.bin" ), CFile::modeWrite ) ) {
		file.SeekToEnd();
		file.Write( &m_idPlayer, sizeof(u_long) );
		BYTE len	= (BYTE)strlen( lpszPlayer );
		file.Write( &len, sizeof(BYTE) );
		file.Write( lpszPlayer, (u_int)len );
		
		return TRUE;
	}
	else {
		ASSERT( 0 );
	}
	return FALSE;
}
*/
CAccess		g_Access;