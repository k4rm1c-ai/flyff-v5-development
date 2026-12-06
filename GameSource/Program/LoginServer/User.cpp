#include "stdafx.h"
#include "user.h"
#include "dpdatabaseclient.h"
#include "dpcoreclient.h"
#include "dploginsrvr.h"

extern	CDPLoginSrvr	g_dpLoginSrvr;
extern	CDPDatabaseClient	g_dpDBClient;
extern	CDPCoreClient	g_dpCoreClient;

MemPooler<CUser>*	CUser::m_pPool	= new MemPooler<CUser>( 1024 );

CUser::CUser(  const char* pKey, DPID dpid, DWORD dwAuthKey )
{
	strcpy( m_pKey, pKey );
#ifdef __J0519
	m_idPlayer	= 0;
#else	// __J0519
	*m_lpszPlayer	= '\0';
#endif	// __J0519
	m_dpid	= dpid;
	m_nIndexOfCache	= 0;
	m_tPingRecvd	= m_dwTime	= timeGetTime();
	m_dwAuthKey	= dwAuthKey;
	m_bIllegal	= FALSE;
    m_bPlayerListReady=FALSE;
    m_ownedRoster=CharacterHandoffV1::Empty();
    m_preJoinPlayer=0;m_preJoinName[0]=0;m_preJoinAccepted=FALSE;
#ifdef __CSAUTH2
	m_nWrite	= m_nRead	= 0;
#endif	// __CSAUTH2
}

CUser::~CUser()
{

}

CUserMng::CUserMng()
{
	m_dpid2User.SetSize( 1024, 4096, 1024 );
#ifndef __REMOVE_MYMAP21209
	m_ac2User.SetSize( 1024, 4096, 1024 );
#endif	// __REMOVE_MYMAP21209
	m_uCount	= 0;
}

CUserMng::~CUserMng()
{
	Free();
}

void CUserMng::Free( void )
{
	CMclAutoLock Lock( m_AddRemoveLock );

	CUserBucket* pBucket	= m_dpid2User.GetFirstActive();
	while( pBucket )
	{
		delete (CUser*)pBucket->m_value;
		pBucket		= pBucket->pNext;
	}
	m_dpid2User.ClearActiveList();
#ifdef __REMOVE_MYMAP21209
	m_ac2User.clear();
#else	// __REMOVE_MYMAP21209
	m_ac2User.RemoveAll();
#endif	// __REMOVE_MYMAP21209
}

BOOL CUserMng::AddUser( const char* pKey, DPID dpid, DWORD dwAuthKey )
{
	CUser* pUser;
	CMclAutoLock Lock( m_AddRemoveLock );

	if( !( pUser = GetUser( pKey ) ) ) {
		pUser	= new CUser( pKey, dpid, dwAuthKey );
		m_dpid2User.SetAt( dpid, pUser );
#ifdef __REMOVE_MYMAP21209
		m_ac2User.insert( map<string, CUser*>::value_type( pKey, pUser ) );
#else	// __REMOVE_MYMAP21209
		m_ac2User.SetAt( pKey, pUser );
#endif	// __REMOVE_MYMAP21209
		m_uCount++;

		pUser->m_nIndexOfCache	= g_dpLoginSrvr.CacheIn();
		g_dpLoginSrvr.SendCacheAddr( pUser->m_nIndexOfCache, dpid );
		return TRUE;
	}
	return FALSE;
}

CUser* CUserMng::GetUser( const char* pKey )
{
#ifdef __REMOVE_MYMAP21209
	map<string, CUser*>::iterator i	= m_ac2User.find( pKey );
	if( i != m_ac2User.end() )
		return i->second;
#else	// __REMOVE_MYMAP21209
	CUser* pUser;
	if( m_ac2User.Lookup( pKey, pUser ) )
		return pUser;
#endif	// __REMOVE_MYMAP21209
	return NULL;
}

CUser* CUserMng::GetUser( DPID dpid )
{
	CUser* pUser;
	if( m_dpid2User.Lookup( dpid, pUser ) )
		return pUser;
	return NULL;
}

BOOL CUserMng::RemoveUser( DPID dpid )
{
	CUser* pUser;
	CMclAutoLock Lock( m_AddRemoveLock );

	if( m_dpid2User.Lookup( dpid, pUser ) )
	{
		m_dpid2User.RemoveKey( dpid );
#ifdef __REMOVE_MYMAP21209
		m_ac2User.erase( pUser->m_pKey );
#else	// __REMOVE_MYMAP21209
		m_ac2User.RemoveKey( pUser->m_pKey );
#endif	// __REMOVE_MYMAP21209

		if( !pUser->m_bIllegal )
		{
			if( *pUser->m_pKey != '\0' )
			{
#ifdef __J0519
				g_dpDBClient.SendLeave( pUser->m_pKey, pUser->m_idPlayer, timeGetTime() - pUser->m_dwTime,pUser->m_dwAuthKey );
#else	// __J0519
				g_dpDBClient.SendLeave( pUser->m_pKey, pUser->m_lpszPlayer, timeGetTime() - pUser->m_dwTime/*playing time*/,pUser->m_dwAuthKey );
#endif	// __J0519
			}
			else
				WriteLog( "RemoveUser(): *pUser->m_pKey is '\0'" );

#ifdef __J0519
			if( pUser->m_idPlayer > 0 )
				g_dpCoreClient.SendLeave( pUser->m_idPlayer,pUser->m_dwAuthKey );
#else	// __J0519
			if( *pUser->m_lpszPlayer != '\0' )
				g_dpCoreClient.SendLeave( pUser->m_lpszPlayer,pUser->m_dwAuthKey );
#endif	// __J0519
		}
		else
		{
			WriteLog( "RemoveUser(): Illegal" );
		}
		g_dpLoginSrvr.CacheOut( pUser->m_nIndexOfCache );

		SAFE_DELETE( pUser );
		m_uCount--;
		return TRUE;
	}
	WriteLog( "RemoveUser(): dpid not found" );
	return FALSE;
}

void CUserMng::DestroyAbnormalPlayer( void )
{
#ifdef __DEV
	return;
#endif	// __DEV

//	time_t t	= timeGetTime();
	DWORD t		= timeGetTime();
//	CTime time( t );
	CTime time	= CTime::GetCurrentTime();
	CString strTime	= time.Format( "%Y/%m/%d %H:%M:%S" );

	CUser* pUser;
	CMclAutoLock	Lock( m_AddRemoveLock );

	CUserBucket* pBucket	= m_dpid2User.GetFirstActive();
	while( pBucket )
	{
		pUser	= pBucket->m_value;
		if( ( t - pUser->m_tPingRecvd ) > 90000 ) // 90
		{
			FILEOUT( "error.log", "%s - %s", (LPCTSTR)strTime, pUser->m_pKey );
			g_dpLoginSrvr.DestroyPlayer( pUser->m_dpid );
		}
		pBucket		= pBucket->pNext;
	}
}

#ifdef __CSAUTH2
void CUserMng::GetAuthQuery( CDPMng* pdp )
{
	CUser* pUser;
	CMclAutoLock	Lock( m_AddRemoveLock );

	CUserBucket* pBucket	= m_dpid2User.GetFirstActive();
	while( pBucket )
	{
		pUser	= pBucket->m_value;
		DWORD dwError	= pUser->m_csa.GetAuthQuery();
		if( dwError != ERROR_SUCCESS )
		{
			TRACE( "CSAUTH//0//%d, %d, %d//%d, %d, %d, %d", dwError, pUser->m_nWrite, pUser->m_nRead, pUser->m_csa.m_AuthQuery.dwIndex, pUser->m_csa.m_AuthQuery.dwValue1, pUser->m_csa.m_AuthQuery.dwValue2, pUser->m_csa.m_AuthQuery.dwValue3 );
			pdp->DestroyPlayer( pUser->m_dpid );
		}
		else
		{
			pUser->m_nWrite++;
			BEFORESEND( ar, PACKETTYPE_AUTHQUERY );
			ar.Write( (void*)&pUser->m_csa.m_AuthQuery, sizeof(GG_AUTH_DATA) );
			SEND( ar, pdp, pUser->m_dpid );
		}
		pBucket		= pBucket->pNext;
	}
}
#endif	// __CSAUTH2

CUserMng	g_UserMng;