#include "stdafx.h"
#include "user.h"
#include "msghdr.h"

CUser::CUser( DPID dpid )
{
	m_dpid	= dpid;
	m_dwTick	= GetTickCount();
	*m_pszAccount	= '\0';
#ifdef __KEEP_ALIVE1116
	m_bValid	= TRUE;
#endif	// __KEEP_ALIVE1116
}

CUserMng::CUserMng()
{
	
}

CUserMng::~CUserMng()
{
	CMclAutoLock	Lock( m_AddRemoveLock );

	for( map<DPID, CUser*>::iterator i	= begin(); i != end(); ++i )
		delete i->second;
	clear();
	m_map.clear();
}

BOOL CUserMng::AddUser( DPID dpid )
{
	CUser* pUser	= new CUser( dpid );

	CMclAutoLock	Lock( m_AddRemoveLock );

	bool bResult	= insert( map<DPID, CUser*>::value_type( dpid, pUser ) ).second;
	if( bResult == false )
	{
		WriteError( "ADD//0" );
		SAFE_DELETE( pUser );
		return FALSE;
	}
	return TRUE;
}

BOOL CUserMng::RemoveUser( DPID dpid )
{
	CMclAutoLock	Lock( m_AddRemoveLock );
	map<DPID, CUser*>::iterator i	= find( dpid );
	if( i != end() )
	{
		CUser* pRemoved		= i->second;
		if( *pRemoved->m_pszAccount != '\0' )
			m_map.erase( pRemoved->m_pszAccount );
		SAFE_DELETE( pRemoved );
		erase( dpid );
		return TRUE;
	}
	WriteError( "REMOVE//0" );
	return FALSE;
}

CUser* CUserMng::GetUser( DPID dpid )
{
	map<DPID, CUser*>::iterator i	= find( dpid );
	if( i != end() )
		return i->second;
	return NULL;
}

void CUserMng::ClearDum( CDPMng* pdp )
{
#ifdef __KEEP_ALIVE1116
	BEFORESEND( ar, PACKETTYPE_KEEP_ALIVE );
#endif	// __KEEP_ALIVE1116
	CUser* pUsertmp;
	DWORD dwTick	= GetTickCount() - SEC( 10 );

	CMclAutoLock	Lock( m_AddRemoveLock );

	for( map<DPID, CUser*>::iterator i = begin(); i != end(); ++i )
	{
		pUsertmp	= i->second;
		if( pUsertmp->m_dwTick < dwTick )
		{
			pdp->DestroyPlayer( pUsertmp->m_dpid );
//			WriteError( "DUM//0" );
		}
#ifdef __KEEP_ALIVE1116
		else if( pUsertmp->m_bValid == FALSE )
		{
			pUsertmp->m_bValid	= TRUE;
			pdp->DestroyPlayer( pUsertmp->m_dpid );
//			WriteError( "DUM//1" );
		}
		else
		{
			pUsertmp->m_bValid	= FALSE;
			SEND( ar, pdp, pUsertmp->m_dpid );
		}
#endif	// __KEEP_ALIVE1116
	}
}

CUserMng* CUserMng::GetInstance( void )
{
	static	CUserMng	sUserMng;
	return	&sUserMng;
}