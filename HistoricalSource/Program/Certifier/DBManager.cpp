#include "stdafx.h"
#include "dbmanager.h"
#include "dpcertifier.h"
#include "dpaccountclient.h"

extern	\
CDPCertifier	g_dpCertifier;
extern	\
CDPAccountClient	g_dpAccountClient;
/*________________________________________________________________________________*/

CDbManager::CDbManager()
{
	m_hDbCompletionPort		= CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0 );
	ASSERT( m_hDbCompletionPort );
	int i = 0;
for( i = 0; i < DEFAULT_DB_WORKER_THREAD_NUM; i++ )
	{
		HANDLE hThread	= chBEGINTHREADEX( NULL, 0, DbWorkerThread, (LPVOID)this, 0, NULL );
		ASSERT( hThread );
		m_hDbWorkerThreadTerminate[i]	= hThread;
	}
	m_pDbIOData		= new CMemPool<DB_OVERLAPPED_PLUS>(512);
}

CDbManager::~CDbManager()
{
	int i = 0;
for( i = 0; i < DEFAULT_DB_WORKER_THREAD_NUM; i++ )
		PostQueuedCompletionStatus( m_hDbCompletionPort, 0, NULL, NULL );

	WaitForMultipleObjects( DEFAULT_DB_WORKER_THREAD_NUM, m_hDbWorkerThreadTerminate, TRUE, INFINITE );

	CLOSE_HANDLE( m_hDbCompletionPort );

	for( i = 0; i < DEFAULT_DB_WORKER_THREAD_NUM; i++ ) {
		CLOSE_HANDLE( m_hDbWorkerThreadTerminate[i] );
	}

	SAFE_DELETE( m_pDbIOData );
}

void CDbManager::DBQryAccount( char* qryAccount, char* szAccount, char* szPass )
{
	wsprintf( qryAccount, 
		"LOGIN_STR '%s', '%s'", szAccount, szPass );
}

// AccountFlag를 얻는다.
// f18 - 디비에서 얻는 데이타 
//       태국: 2 - 미성년자, 4 - 미등록 성인, 8 - 등록된 성인 
//       그외: 0 - 미성년자, 1 - 성인 

BYTE CDbManager::GetAccountFlag( int f18, LPCTSTR szAccount )
{
	BYTE cb18 = (BYTE)f18;
	BYTE cbAccountFlag = 0x00;

#if defined(__THAI24HOUR)
	if( cb18 & 0x04 )
		cbAccountFlag |= ACCOUNT_FLAG_UNREGISTER18;		// 미등록 성인
	else if( cb18 & 0x08 )
		cbAccountFlag |= ACCOUNT_FLAG_18;
#else		
	if( cb18 & 0x01 )
		cbAccountFlag |= ACCOUNT_FLAG_18;
#endif	// __THAI24HOUR

	if( IsEveSchoolAccount( szAccount ) )
		cbAccountFlag |= ACCOUNT_FLAG_SCHOOLEVENT;

//	char szBuffer[256];
//	sprintf( szBuffer, "%s - f18:%02x cbAccountFlag:%02x\n", szAccount, cb18, cbAccountFlag );
//	OutputDebugString( szBuffer );

	return cbAccountFlag;
}

void CDbManager::OnCertifyQueryOK( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	BYTE cbAccountFlag = GetAccountFlag( qry.GetInt( "f18" ), lpDbOverlappedPlus->AccountInfo.szAccount );
#if defined(__THAI24HOUR)
	if( (cbAccountFlag & ACCOUNT_FLAG_18) == 0x00 )
	{
		CTime cur = CTime::GetCurrentTime();
		if( cur.GetHour() >= 22 || cur.GetHour() < 6 ) 
		{
			g_dpCertifier.SendError( ERROR_TOO_LATE_PLAY, lpDbOverlappedPlus->dpId );
			return;
		}
	}
#endif	// __THAI24HOUR

	int fCheck = 0;
#ifdef __BILLING0712
	fCheck	= qry.GetInt( "fCheck" );
#endif//__BILLING0712

	char lpAddr[16]	= { 0, };
	g_dpCertifier.GetPlayerAddr( lpDbOverlappedPlus->dpId, lpAddr );				

/*
#ifdef __HANGAME0307
	if( 3 == qry.GetInt( "domain_code" ) )
		cbAccountFlag	|= (BYTE)ACCOUNT_FLAG_HANGAME;
#endif	// __HANGAME0307
*/

	g_dpAccountClient.SendAddAccount( lpAddr, lpDbOverlappedPlus->AccountInfo.szAccount, cbAccountFlag, lpDbOverlappedPlus->dpId, fCheck );
}

void CDbManager::Certify( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );

#ifdef __BOT1021
	char pszVer[32]	= { 0, };
	ar.ReadString( pszVer );	// x
#endif	// __BOT1021

	// .masq//: SEC-03. Bounded re-read of the client packet (already checked on the network thread).
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount, sizeof(lpDbOverlappedPlus->AccountInfo.szAccount) );
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword, sizeof(lpDbOverlappedPlus->AccountInfo.szPassword) );
	_tcslwr( lpDbOverlappedPlus->AccountInfo.szAccount );

	qry.Clear();
	DBQryAccount( lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword );

	if( TRUE == qry.Exec( lpDbOverlappedPlus->szQuery ) )
	{
		if( qry.Fetch() )
		{
			int nError	= qry.GetInt( "fError" );
			if( nError == 0 )
			{
				OnCertifyQueryOK( qry, lpDbOverlappedPlus );
			}
			else if( nError == 1 )  // 암호틀림
			{
				g_dpCertifier.SendError( ERROR_FLYFF_PASSWORD, lpDbOverlappedPlus->dpId );
			}
			else if( nError == 3 )  // 계정블럭이거나 유료화 초과
			{
				g_dpCertifier.SendError( ERROR_BLOCKGOLD_ACCOUNT, lpDbOverlappedPlus->dpId );				
			}
			else if( nError == 4 )  // 실명인증후 게임접속이 가능합니다 www.flyff.com으로 접속해주십시오
			{
				g_dpCertifier.SendError( ERROR_FLYFF_AUTH, lpDbOverlappedPlus->dpId );				
			}
			else if( nError == 5 )  // 프리프는 12세 이상 이용가 이므로 게임접속을 할수 없습니다.
			{
				g_dpCertifier.SendError( ERROR_FLYFF_PERMIT, lpDbOverlappedPlus->dpId );
			}
			else if( nError == 6 )	// 14세 미만 가입자 분들은 부모님 동의서를 보내주셔야 게임 접속이 가능합니다. www.flyff.com 으로 접속하셔서 확인해 주세요.
			{
				g_dpCertifier.SendError( ERROR_FLYFF_NEED_AGREEMENT, lpDbOverlappedPlus->dpId );
			}
			else if( nError == 7 )	// Web탈퇴자 회원
			{
				g_dpCertifier.SendError( ERROR_FLYFF_NO_MEMBERSHIP, lpDbOverlappedPlus->dpId );
			}
			else if( nError == 9 )	// 실시간 데이터 작업 유저
			{
			#ifdef __S0114_RELOADPRO
				g_dpCertifier.SendError( ERROR_FLYFF_DB_JOB_ING, lpDbOverlappedPlus->dpId );
			#endif // __S0114_RELOADPRO
			}
			else  // 계정없음
			{
				g_dpCertifier.SendError( ERROR_FLYFF_ACCOUNT, lpDbOverlappedPlus->dpId );				
			}
		}
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

void CDbManager::CloseExistingConnection( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus )
{
	CAr ar( lpDbOverlappedPlus->lpBuf, lpDbOverlappedPlus->uBufSize );
	// .masq//: SEC-03. Bounded re-read of the client packet (already checked on the network thread).
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szAccount, sizeof(lpDbOverlappedPlus->AccountInfo.szAccount) );
	ar.ReadString( lpDbOverlappedPlus->AccountInfo.szPassword, sizeof(lpDbOverlappedPlus->AccountInfo.szPassword) );
	_tcslwr( lpDbOverlappedPlus->AccountInfo.szAccount );

	qry.Clear();
	DBQryAccount( lpDbOverlappedPlus->szQuery, lpDbOverlappedPlus->AccountInfo.szAccount, lpDbOverlappedPlus->AccountInfo.szPassword );

	if( TRUE == qry.Exec( lpDbOverlappedPlus->szQuery ) )
	{
		if( qry.Fetch() )
		{
			if( 0 == qry.GetInt( "fError" ) )
				g_dpAccountClient.SendCloseExistingConnection( lpDbOverlappedPlus->AccountInfo.szAccount );
		}
	}
	m_pDbIOData->Free( lpDbOverlappedPlus );
}

u_int __stdcall DbWorkerThread( LPVOID lpvDbManager )
{
	CQuery qry;
	// .masq//: these threads start from g_DbManager's constructor, i.e. before
	// Script( "Certifier.ini" ) has filled in the DSN/user/password. Connect on the
	// first job instead (jobs only arrive once the server is listening), and retry
	// on the next job if it failed.
	BOOL bConnected	= FALSE;
	BOOL bWarned	= FALSE;

	CDbManager* pDbManager	= (CDbManager*)lpvDbManager;
	BOOL fOk;

	HANDLE hCompletionPort	= pDbManager->m_hDbCompletionPort;
	DWORD dwBytesTransferred	= 0;
	LPDWORD lpCompletionKey		= NULL;
	LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus		= NULL;
	HANDLE hStopDbManager	= NULL;

	while( 1 )
	{
		fOk		= GetQueuedCompletionStatus( hCompletionPort,
																	&dwBytesTransferred,
																	(LPDWORD)&lpCompletionKey,
																	(LPOVERLAPPED*)&lpDbOverlappedPlus,
																	INFINITE );
		if( fOk == FALSE ) {	// fatal error
			ASSERT( 0 );
		}
		if( dwBytesTransferred == 0 )	// terminate
			return( 0 );

		if( bConnected == FALSE )
		{
			bConnected	= qry.Connect( 3, DSN_NAME_LOGIN, DB_ADMIN_ID_LOGIN, DB_ADMIN_PASS_LOGIN );
			if( bConnected == FALSE && bWarned == FALSE )
			{
				bWarned	= TRUE;
				AfxMessageBox( "Error : Not Connect Login DB" );
			}
		}
		
		switch( lpDbOverlappedPlus->nQueryMode )
		{
			case CERTIFY:
				pDbManager->Certify( qry, lpDbOverlappedPlus );
				break;
			case CLOSE_EXISTING_CONNECTION:
				pDbManager->CloseExistingConnection( qry, lpDbOverlappedPlus );
				break;
		}
	}
	return( 0 );
}

void CDbManager::GetStrTime( CTime *pTime, char *strbuf )
{
	char sYear[5]	= { 0, };
	char sMonth[3]	= { 0, };
	char sDay[3]	= { 0, };
	char sHour[3]	= { 0, };
	char sMin[3]	= { 0, };

	strncpy( sYear, strbuf, 4 );
	strncpy( sMonth, strbuf + 4, 2 );
	strncpy( sDay, strbuf + 6, 2 );
	strncpy( sHour, strbuf + 8, 2 );
	strncpy( sMin, strbuf + 10, 2 );

	*pTime	= CTime( atoi( sYear ), atoi( sMonth ), atoi( sDay ), atoi( sHour ), atoi( sMin ), 0 );
}

#ifdef __SCHOOL0701
BOOL CDbManager::LoadEveSchoolAccount( void )
{
	CScanner s;
	if( s.Load( "EveSchoolAccount.txt" ) )
	{
		s.GetToken();
		while( s.tok != FINISHED )
		{
			m_eveSchoolAccount.insert( (const char*)s.Token );
			s.GetToken();
		}
		return TRUE;
	}
	return FALSE;
}
#endif	// __SCHOOL0701

BOOL CDbManager::IsEveSchoolAccount( const char* pszAccount )
{
#ifdef __SCHOOL0701
	set<string>::iterator i	= m_eveSchoolAccount.find( pszAccount );
	return( i != m_eveSchoolAccount.end() );
#else
	return FALSE;
#endif
}


CDbManager	g_DbManager;