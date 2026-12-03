#ifndef __ACCESS_H__
#define __ACCESS_H__

#pragma once
#include "Ar.h"
#include "MyMap.h"

#define DIR_ACCOUNT 	"C:\\Files\\Account"
#define	DIR_PLAYER	"C:\\Files\\Player"

class CAccount
{
public:
	char	m_lpszAccount[33];
	char	m_lpszPassword[16];
#ifndef __USE_ODBC
	char	m_lpFileName[6][MAX_PATH];	// 6th is mine
#endif

public:
//	Constructors
	CAccount()
		{
			memset( m_lpszAccount, 0, 33 );
			memset( m_lpszPassword, 0, 16 );
#ifndef __USE_ODBC
			memset( m_lpFileName, 0, sizeof(char)*MAX_PATH*6 );
#endif
		}

	CAccount( LPCSTR lpszAccount, LPCSTR lpszPassword )
		{
			strcpy( m_lpszAccount, lpszAccount );
			strcpy( m_lpszPassword, lpszPassword );
#ifndef __USE_ODBC
			memset( m_lpFileName, 0, sizeof(char)*MAX_PATH*5 );
			sprintf( m_lpFileName[5], "%s\\%s.profile", DIR_ACCOUNT, lpszAccount );
#endif
		}

	virtual	~CAccount()	{}
//	Operations
	virtual	void	Serialize( CAr & ar );
};

class CPlayer
{
#ifdef __USE_ODBC
public:
	BYTE	m_lpBuf[8000];
	UINT	m_uBufSize;
#else
public:
	BYTE	m_lpBuf[8192];
	UINT	m_uBufSize;
#endif
public:
	CPlayer()
		{
//			m_lpBuf		= NULL;
			m_uBufSize	= 0;
		}

	virtual	~CPlayer()
		{
//			SAFE_DELETE( m_lpBuf );
		}
};

typedef CMyMap2<CAccount*>	C2Account;
typedef CMyBucket2<CAccount*>	CAccountBucket;
typedef	CMyMap2<CPlayer*>	C2Player;
typedef	CMyBucket2<CPlayer*>		CPlayerBucket;
typedef CMyMap2<CMover*>	C2Mover;
typedef CMyBucket2<CMover*> CMoverBucket;

#ifdef __S0829
typedef CMyMap2<CString>	C2NotName;
typedef CMyBucket2<CString> CNotNameBucket;
#endif // __S0829


#include <map>
#include <string>
using namespace std;
typedef map<u_long, string>	ULONG2STRING;

class CAccess
{
private:
	C2Account	m_2Account;
	C2Player	m_2Player;

	u_long	m_idPlayer;
public:
	CMclCritSec		m_AddRemoveLock;
	ULONG2STRING	m_ulong2str;
public:
//	Constructions
	CAccess();
	~CAccess();
//	Destructors
	void	Free( void );
//	Operations
	CAccount*	CreateAccount( LPCSTR lpszAccount, LPCSTR lpszPassword );
	CAccount*	GetAccount( LPCSTR lpszAccount );
	BOOL	SaveAccount( CAccount* pAccount );
	LONG	RemoveAccount( LPCSTR lpszAccount, LPCSTR lpszPassword );

	LONG	CreatePlayer( LPBYTE lpBuf, int nBufSize, CAccount* pAccount, BYTE nSlot, LPCSTR lpszPlayer );
	BOOL	SavePlayer( LPBYTE lpBuf, int nBufSize, LPCSTR lpszPlayer );
	BOOL	SavePlayer( CAr & ar, LPCSTR lpszPlayer );
	BOOL	RemovePlayer( CAccount* pAccount, BYTE nSlot );
	LPBYTE	GetPlayer( int* pnBufSize, LPCSTR lpszAccount, LPCSTR lpszPassword, BYTE nSlot, BOOL bAuthentication );
	LPBYTE	GetPlayer( int* pnBufSize, CAccount* pAccount, BYTE nSlot );
	LPBYTE	GetPlayer( int* pnBufSize, LPCSTR lpszPlayer );
/*
	u_long	GetPlayerID( LPCSTR lpszPlayer );
	BOOL	OpenPlayerIDFile( void );
	BOOL	AppendPlayerID( const CHAR* lpszPlayer );
private:
	BOOL	IsFileExists( LPCSTR lpFileName )		{	return ( GetFileAttributes( lpFileName ) != 0xFFFFFFFF );	}
*/
};

#endif	// __ACCESS_H__