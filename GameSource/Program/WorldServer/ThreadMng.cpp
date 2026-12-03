#include "stdafx.h"
#include "BlueMoonEvent.h"
#include "ThreadMng.h"
#include "WorldMng.h"
#include "DPSrvr.h"
#include "User.h"
#include "MyTrace.h"
#include "GlobalTime.h"
#include "party.h"
extern	CPartyMng	g_PartyMng;
//#include "sntp.h"
#include "dpdatabaseclient.h"
#ifdef __J0315
extern	CDPDatabaseClient	g_dpDBClient;
#endif	// __J0315
#ifdef __GUILDQUEST0826
#include "guildquest.h"
#endif	// __GUILDQUEST0826

#ifdef __DEADLOCK__
#include "dpcoreclient.h"
#endif	// __DEADLOCK__

extern	CWorldMng	g_WorldMng;
extern	CDPSrvr		g_DPSrvr;
extern	CUserMng	g_UserMng;
extern	CMyTrace	g_MyTrace;


extern	char	s_sHeartbeat[32];

#ifdef __INFOCRITSECT_DEBUG__
CMclCritSec	CThreadDesc::sm_oCritSec;
map<DWORD, string>	CThreadDesc::sm_oMap;

CThreadDesc::CThreadDesc( const char* sDesc )
{
	sm_oCritSec.Enter();
	sm_oMap.insert( map<DWORD, string>::value_type( GetCurrentThreadId(), sDesc ) );
	sm_oCritSec.Leave();
}
#endif	// __INFOCRITSECT_DEBUG__

CThreadMng::CThreadMng()
{
	ZeroMemory( m_ahProcessingThread, sizeof(m_ahProcessingThread) );
	m_hNotifyThread		= m_hRespawnThread	= (HANDLE)NULL;
	ZeroMemory( m_ahStopProcessing, sizeof(m_ahStopProcessing) );
	m_hStopNotify	= m_hStopRespawn	= (HANDLE)NULL;
}

CThreadMng::~CThreadMng()
{
//	Cleanup();
}

void CThreadMng::Cleanup( void )
{
	DWORD nCount	= g_WorldMng.m_lCount;
	int i = 0;
	for(i = 0; i < (int)nCount; i++ )
	{
		if( m_ahProcessingThread[i] )
			WSASetEvent( m_ahStopProcessing[i] );
	}

	WaitForMultipleObjects( nCount, m_ahProcessingThread, TRUE, INFINITE );

	for( i = 0; i < (int)nCount; i++ )
	{
		CloseHandle( m_ahProcessingThread[i] );
		CloseHandle( m_ahStopProcessing[i] );
		m_ahProcessingThread[i]		= (HANDLE)NULL;
	}

	if( m_hNotifyThread )
	{
		WSASetEvent( m_hStopNotify );
		WaitForSingleObject( m_hNotifyThread, INFINITE );
		CloseHandle( m_hNotifyThread );
		CloseHandle( m_hStopNotify );
		m_hNotifyThread		= (HANDLE)NULL;
	}

	if( m_hRespawnThread )
	{
		WSASetEvent( m_hStopRespawn );
		WaitForSingleObject( m_hRespawnThread, INFINITE );
		CloseHandle( m_hRespawnThread );
		CloseHandle( m_hStopRespawn );
		m_hRespawnThread	= (HANDLE)NULL;
	}
}

#ifdef __INSTANCE_DUNGEON
void CThreadMng::AddProcessingThread( CWorld* pWorld )
{
	int i	= (int)g_WorldMng.m_lCount - 1;
	ASSERT( pWorld );
	pWorld->m_nThread	= i;
	m_ahStopProcessing[i]	= WSACreateEvent();
	ASSERT( m_ahStopProcessing[i] );
	m_ahProcessingThread[i]	= chBEGINTHREADEX( NULL, 0, ProcessingThread, pWorld, 0, NULL );
	ASSERT( m_ahProcessingThread[i] );
}
#endif	// __INSTANCE_DUNGEON

void CThreadMng::Run( void )
{
#ifdef __J0710
//{{AFX
	SYSTEMTIME st;
	CSNTPClient	sntp;
	if( !sntp.GetServerTime( &st ) )
	{
		AfxMessageBox( "no ntp server" );
		return;
	}
	g_TickCount.Start( st );
//}}AFX
#endif	// __J0710

	m_hStopNotify	= WSACreateEvent();
	m_hStopRespawn	= WSACreateEvent();

	CWorld* pWorld	= g_WorldMng.GetFirstActive();
	int nCount	= (int)g_WorldMng.m_lCount;
	int i = 0;
for( i = 0; i < nCount; i++ )
	{
		ASSERT( pWorld );
		pWorld->m_nThread	= i;
		m_ahStopProcessing[i]	= WSACreateEvent();
		ASSERT( m_ahStopProcessing[i] );
		m_ahProcessingThread[i]	= chBEGINTHREADEX( NULL, 0, ProcessingThread, pWorld, 0, NULL );
		ASSERT( m_ahProcessingThread[i] );
		pWorld	= pWorld->nextptr;
	}

	m_hNotifyThread	= chBEGINTHREADEX( NULL, 0, NotifyThread, &g_UserMng, 0, NULL );
	ASSERT( m_hNotifyThread );
#ifdef __LATENCYTWN1125
		SetThreadPriority( m_hNotifyThread, THREAD_PRIORITY_ABOVE_NORMAL );
#endif	// __LATENCYTWN1125

	m_hRespawnThread	= chBEGINTHREADEX( NULL, 0, RespawnThread, &g_WorldMng, 0, NULL );
	ASSERT( m_hRespawnThread );
}

float	r1	= 0, r2	= 0, r3	= 0, r4	= 0, r5	= 0, r6	= 0, r7	= 0, r8	= 0, r9	= 0, r10	= 0, r11	= 0;

#if defined(_DEBUG) || defined(__TESTSERVER)
	BOOL	g_bProfiling = TRUE;
#else
	BOOL	g_bProfiling = FALSE;
#endif

void CThreadMng::ToggleProfiling()
{
	g_bProfiling = !g_bProfiling; 
}

void CThreadMng::pttrace( CWorld* pWorld )
{
	static int anBase[MAX_WORLD_SIZE], anFrame[MAX_WORLD_SIZE];
	
	int nThread		= pWorld->m_nThread;
	anFrame[nThread]++;
	CTime time	= CTime::GetCurrentTime();
	if( time.GetSecond() != anBase[nThread] )
	{
		char sz[240]	= { 0, };
		g_MyTrace.GetText( CMyTrace::Key( pWorld->m_lpszWorld ), sz );
		int i	= StringFind( sz, '-' );
		if( i < 0 )		strcat( sz, " -" );
		else	sz[i+1]	= '\0';

		g_MyTrace.Add( CMyTrace::Key( pWorld->m_lpszWorld ), FALSE,
			"%s            %3d(f/s), %04d(u)", sz, anFrame[nThread], pWorld->m_cbUser );
		anBase[nThread]		= time.GetSecond();
		anFrame[nThread]	= 0;
		if( g_bProfiling )
		{
			float sum;
			sum		= r1 + r2 + r3 + r4 + r5 + r6 + r7 + r8 + r9 + r10 + r11;
			if( sum == 0.0f )	return;

			g_MyTrace.Add( CMyTrace::Key( "Pfmnc" ), FALSE, 
						   "%5.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f, %2.1f",
						    sum,
							( r1 * 100.0f / sum ),
							( r2 * 100.0f / sum ),
							( r3 * 100.0f / sum ),
							( r4 * 100.0f / sum ),
							( r5 * 100.0f / sum ),
							( r6 * 100.0f / sum ),
							( r7 * 100.0f / sum ),
							( r8 * 100.0f / sum ),
							( r9 * 100.0f / sum ),
							( r10 * 100.0f / sum ),
							( r11 * 100.0f / sum )
						);

			r1	= r2	=r3		=r4		=r5		=r6		=r7		=r8		=r9		=r10	=r11	=0;
		}
	}
}

void CThreadMng::nttrace( void )
{
	static int nBase, nFrame;
	int nUser;

	nFrame++;
	CTime time	= CTime::GetCurrentTime();
	if( time.GetSecond() != nBase )
	{
		nUser = g_UserMng.GetCount();
		g_MyTrace.Add( CMyTrace::Key( "notify" ), FALSE, "%03d(f/s), %04d(u)", nFrame, nUser );
//		TRACE( "%03d(f/s), %04d(u)\n", nFrame, nUser );
#ifdef __DEADLOCK__
		g_MyTrace.Add( CMyTrace::Key( "dp" ), FALSE, "%08x, %08x, %08x", CDPSrvr::m_dwCurrHdr, CDPDatabaseClient::m_dwCurrHdr, CDPCoreClient::m_dwCurrHdr );
#endif	// __DEADLOCK__
		nBase	= time.GetSecond();
		nFrame	= 0;
	}
}

void CThreadMng::rttrace( int uRespawned )
{
	if( uRespawned > 0 )
		g_MyTrace.Add( CMyTrace::Key( "respawn" ), FALSE, "%04d%%%02d", uRespawned, CTime::GetCurrentTime().GetSecond() );
}

CThreadMng	g_ThreadMng;

u_int	__stdcall	ProcessingThread( LPVOID lpvThreadParameter )
{
#ifdef __INFOCRITSECT_DEBUG__
	CThreadDesc td( "ProcessingThread" );
#endif	// __INFOCRITSECT_DEBUG__

	CWorld* pWorld	= (CWorld*)lpvThreadParameter;

	CSystemInfo si;

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
	sThread ti = { 0 };
	ti.hClose	= CreateEvent( NULL, FALSE, FALSE, NULL );
	ti.hHeartbeat	= CreateEvent( NULL, FALSE, FALSE, NULL );
	if( NULL == ti.hClose || NULL == ti.hHeartbeat )
	{
		WriteError( "ProcessingThread watchdog events unavailable" );
		CLOSE_HANDLE( ti.hClose );
		CLOSE_HANDLE( ti.hHeartbeat );
	}
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

	HANDLE hHeartbeat;
	if( !( hHeartbeat = CreateEvent( NULL, FALSE, FALSE, s_sHeartbeat ) ) )
		hHeartbeat	= OpenEvent( EVENT_MODIFY_STATE, FALSE, s_sHeartbeat );
	if( NULL == hHeartbeat )
		WriteError( "ProcessingThread shared heartbeat event unavailable" );
	CTimer timerHeartbeat;
	timerHeartbeat.Set( SEC( 2 ) );

#ifdef __SINGLE_PROCESS_THREAD
	pWorld->CreateWorker( 1 );
#else
//	pWorld->CreateWorker( si.dwNumberOfProcessors );
	pWorld->CreateWorker( s_lWorker );
#endif	// __SINGLE_PROCESS_THREAD
	
#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
	// Arm only after worker creation, without a suspended thread to resume at shutdown.
	if( ti.hClose && ti.hHeartbeat )
	{
		ti.hThread	= chBEGINTHREADEX( NULL, 0, DeadlockThread, &ti, 0, NULL );
		if( NULL == ti.hThread )
			WriteError( "ProcessingThread watchdog thread unavailable" );
	}
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

	HANDLE hStop	= g_ThreadMng.m_ahStopProcessing[pWorld->m_nThread];

#ifndef __X15
	FLOAT fMilliseconds		= 15.06f;
#else	// __X15
	FLOAT fMilliseconds		= 62.06f;	//66.66f;
#endif	// __X15

	DWORD dwMilliseconds	= (DWORD)fMilliseconds;
	DWORD dw;
	CStopwatch sw;
#ifdef __EH
	int i;
#endif	// __EH

	while( WaitForSingleObject( hStop, dwMilliseconds ) == WAIT_TIMEOUT )
	{
#ifdef __EH
		try
		{
			i	= 0;
#endif	// __EH

//		sw1.PlayEx();
		
		sw.Play();

#ifdef __EH
		i	= 1;
#endif	// __EH

		pWorld->Process();

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
		if( ti.hThread )
			SetEvent( ti.hHeartbeat );
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

		if( timerHeartbeat.IsOver() )
		{
			if( hHeartbeat )
				SetEvent( hHeartbeat );
			timerHeartbeat.Reset();
		}

#ifdef __EH
		i	= 2;
#endif	// __EH

//#ifndef __XUZHU
		g_ThreadMng.pttrace( pWorld );
//#endif
#ifdef __EH
		i	= 3;
#endif	// __EH

#ifndef __X15
		fMilliseconds	+= 15.06f - dwMilliseconds - sw.Stop();
#else	// __X15
		fMilliseconds	+= 62.06f - dwMilliseconds - sw.Stop();//66.66f - dwMilliseconds - sw.Stop();
#endif	// __X15

		if( fMilliseconds < 1.0f )	fMilliseconds	= 1.0f;
		dwMilliseconds	= (DWORD)fMilliseconds;//(DWORD)0;//
//		Sleep( 0 );

//		w	+=	sw1.StopEx();

#ifdef __EH
	}
	catch( ... )
	{
		WriteError( "%s %d, i = %d", __FILE__, __LINE__, i );
	}
#endif	// __EH
	}

	pWorld->CloseWorker();

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
	if( ti.hThread )
		CLOSE_THREAD( ti.hThread, ti.hClose );
	CLOSE_HANDLE( ti.hClose );
	CLOSE_HANDLE( ti.hHeartbeat );
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

	CLOSE_HANDLE( hHeartbeat );

	return ( 0 );
}

u_int __stdcall	NotifyThread( LPVOID lpvThreadParameter )
{
#ifdef __INFOCRITSECT_DEBUG__
	CThreadDesc td( "NotifyThread" );
#endif	// __INFOCRITSECT_DEBUG__

	HANDLE hStop	= g_ThreadMng.m_hStopNotify;
#ifdef __NOTIFY1005
	FLOAT fMilliseconds		= 100.0f;	// 10
#else	// __NOTIFY1005
	FLOAT fMilliseconds		= 200.0f;	// 5
#endif	// __NOTIFY1005
	DWORD dwMilliseconds	= (DWORD)fMilliseconds;
	DWORD dw;
	CStopwatch sw;
#ifdef __EH
	int i;
#endif	// __EH

	while( WaitForSingleObject( hStop, dwMilliseconds ) == WAIT_TIMEOUT )
	{
		ADDERRORTICK( 4, false );

#ifdef __ALL_PROCESS_SERIALIZE041005
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif

#ifdef __EH
		try
		{
			i	= 0;
#endif	// __EH

//		sw1.PlayEx();

		sw.Play();
		g_UserMng.Notify();

#ifdef __EH
		i	= 1;
#endif	// __EH
		g_ThreadMng.nttrace();
#ifdef __EH
		i	= 2;
#endif	// __EH
		fMilliseconds	+= 200.0f - dwMilliseconds - sw.Stop();
		if( fMilliseconds < 1.0f )	fMilliseconds	= 1.0f;
		dwMilliseconds	= (DWORD)fMilliseconds;

//		n	+= sw1.StopEx();

		extern DWORD g_tmCurrent;
		g_tmCurrent = timeGetTime();

//		Sleep( 0 );
#ifdef __EH
		}
		catch( ... )
		{
			WriteError( "%s %d, i = %d", __FILE__, __LINE__, i );
		}
#endif	// __EH

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif

		ADDERRORTICK( 4, true );
	}

	return 0;
}

u_int __stdcall RespawnThread( LPVOID lpvThreadParameter )
{
#ifdef __INFOCRITSECT_DEBUG__
	CThreadDesc td( "RespawnThread" );
#endif	// __INFOCRITSECT_DEBUG__

	CWorldMng* pWorldMng	= (CWorldMng*)lpvThreadParameter;
	
	HANDLE hStop	= g_ThreadMng.m_hStopRespawn;

	FLOAT fMilliseconds		= 1000.0f;
	DWORD dwMilliseconds	= (DWORD)fMilliseconds;
	DWORD dw;
	CStopwatch sw;
#ifdef __J0315
	int	nRemnant	= 7200;		// 1 hour
#endif	// __J0315
#ifdef __EH
	int i;
#endif	// __EH
	while( WaitForSingleObject( hStop, dwMilliseconds ) == WAIT_TIMEOUT )
	{
		ADDERRORTICK( 5, false );

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1 
#endif

#ifdef __EH
		try
		{
			i	= 0;
#endif	// __EH

		g_GameTimer.Compute();
		BlueMoonEvent::Tick();

//		sw1.PlayEx();

		sw.Play();
#ifdef __EH
		i	= 1;
#endif	// __EH

		int uRespawned	= pWorldMng->Respawn();
#ifdef __EH
		i	= 2;
#endif	// __EH
		g_ThreadMng.rttrace( uRespawned );
#ifdef __EH
		i	= 3;
#endif	// __EH
		g_UserMng.SavePlayerSeparately();
#ifdef __GUILDQUEST0826
		CGuildQuestProcessor* pProcessor	= CGuildQuestProcessor::GetInstance();
		pProcessor->Process();
#endif	// __GUILDQUEST0826

#ifdef __S1005_PARTY_MAP
		g_PartyMng.PartyMapInfo();
#endif // __S1005_PARTY_MAP
		
		
#ifdef __J0315
		if( --nRemnant < 0 )
		{
			g_dpDBClient.SendRespawnFrequencyLog();
			g_dpDBClient.SendSkillFrequencyLog();
			nRemnant	= 7200;
		}
#endif	// __J0315
#ifdef __EH
		i	= 4;
#endif	// __EH
		fMilliseconds	+= 1000.0f - dwMilliseconds - sw.Stop();
		if( fMilliseconds < 1.0f )	fMilliseconds	= 1.0f;
		dwMilliseconds	= (DWORD)fMilliseconds;

//		r	+= sw1.StopEx();

//		Sleep( 0 );
#ifdef __EH
		}
		catch( ... )
		{
			WriteError( "%s %d, i = %d", __FILE__, __LINE__, i );
		}
#endif	// __EH

#ifdef __ALL_PROCESS_SERIALIZE041005
	prj.m_AddRemoveLock.Leave( theLineFile );	// lock1 
#endif
		ADDERRORTICK( 5, true );
	}

	return 0;
}

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
u_int	__stdcall	DeadlockThread( LPVOID pParam )
{
//#ifdef __INFOCRITSECT_DEBUG__
//	CThreadDesc td( "DeadlockThread" );
//#endif	// __INFOCRITSECT_DEBUG__

	sThread* pThread	= (sThread*)pParam;
//	return 0;
/* condition
		- Close
		- Heartbeat
		- Timeout
*/
	HANDLE	handles[2];
	handles[0]	= pThread->hClose;
	handles[1]	= pThread->hHeartbeat;
	int nCount = 0;

	DWORD dw;
	while( 1 )
	{
		dw	= WaitForMultipleObjects( 2, handles, FALSE, 2000 );
		switch( dw )
		{
			case WAIT_OBJECT_0:
				return 0;
			case ( WAIT_OBJECT_0 + 1 ):
				break;
			case WAIT_TIMEOUT:
				{
#					ifdef __INFOCRITSECT_DEBUG__
					CThreadDesc::PrintInfo();
					CInfoCritSect::PrintInfo();
#					endif	// __INFOCRITSECT_DEBUG__
#					ifdef __DEADLOCK__
					PrintErrorSeq();
#					endif	// __DEADLOCK__

					// µð¹ö±× 
#ifndef _DEBUG		
					if( ++nCount > 60 )
					{
						ExitProcess( -1 );
						return 0;
					}
#endif
//					CInfoCritSect::UnlockAll();
					break;
				}
			default:
				break;
		}
	}

	return 0;
}
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

