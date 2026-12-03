#include "stdafx.h"
#include "messenger.h"

#ifdef __CORESERVER
#include "dpcoresrvr.h"
extern	CDPCoreSrvr g_dpCoreSrvr;
#include "player.h"
extern	CPlayerMng	g_ONLINEerMng;
#endif // __CORESERVER

CMessenger::CMessenger()
{
	m_dwMyState = FRS_ONLINE;
}

CMessenger::~CMessenger()
{
	Clear();
}
LPFRIEND CMessenger::GetAt( int nIndex )
{
	int count = 0;
	for( C2FriendPtr::iterator i = m_aFriend.begin() ; i != m_aFriend.end() ; i++, count++ )
	{
		LPFRIEND lpFriend = (LPFRIEND)i->second;
		if( count == nIndex )
			return lpFriend;
	}
	return NULL;
}

BOOL CMessenger::AddFriend( u_long uidPlayer, LONG nJob, BYTE nSex )
{
	if( FALSE == IsFriend( uidPlayer ) )
	{
		LPFRIEND pFrined	= new FRIEND;
		pFrined->dwUserId = uidPlayer;
		pFrined->nSex = nSex;
		pFrined->nJob = nJob;
#ifdef __WORLDSERVER
		pFrined->bSave = TRUE;
#endif // __WORLDSERVER
		m_aFriend.insert( C2FriendPtr::value_type( uidPlayer, pFrined ) );
		return TRUE;
	}
	return FALSE;
}

BOOL CMessenger::AddFriend( u_long uidPlayer, LONG nJob, BYTE nSex, DWORD dwSate )
{
	if( FALSE == IsFriend( uidPlayer ) )
	{
		LPFRIEND pFrined	= new FRIEND;
		pFrined->dwUserId = uidPlayer;
		pFrined->nSex = nSex;
		pFrined->nJob = nJob;
		pFrined->dwState = dwSate;
#ifdef __WORLDSERVER
		pFrined->bSave = TRUE;
#endif // __WORLDSERVER
		m_aFriend.insert( C2FriendPtr::value_type( uidPlayer, pFrined ) );
		return TRUE;
	}
	return FALSE;
}

BOOL CMessenger::AddFriend( u_long uidPlayer, LONG nJob, BYTE nSex, LPSTR lpName )
{
	if( FALSE == IsFriend( uidPlayer ) )
	{
		LPFRIEND pFrined	= new FRIEND;
		pFrined->dwUserId = uidPlayer;
		pFrined->nSex = nSex;
		pFrined->nJob = nJob;
#ifdef __WORLDSERVER
		pFrined->bSave = TRUE;
#endif // __WORLDSERVER
		strcpy( pFrined->szName, lpName );
		m_aFriend.insert( C2FriendPtr::value_type( uidPlayer, pFrined ) );
		return TRUE;
	}
	return FALSE;
}

int  CMessenger::GetSize( void )
{
	return m_aFriend.size();
}

BOOL CMessenger::AddDefferntFriend( u_long uidPlayer )
{
	if( FALSE == IsDefferntFriend( uidPlayer ) )
	{
		LPFRIEND pFrined	= new FRIEND;
		pFrined->dwUserId = uidPlayer;
		m_adifferntFriend.insert( C2FriendPtr::value_type( uidPlayer, pFrined ) );
		return TRUE;
	}
	return FALSE;
}

void CMessenger::Clear( void )
{
	for( C2FriendPtr::iterator i	= m_aFriend.begin(); i != m_aFriend.end(); ++i )
		delete( i->second );
	
	m_aFriend.clear();

	for( C2FriendPtr::iterator j	= m_adifferntFriend.begin(); j != m_adifferntFriend.end(); ++j )
		delete( j->second );
	
	m_adifferntFriend.clear();
}

BOOL CMessenger::RemoveFriend( u_long uidPlayer )
{
	LPFRIEND pFriend;
	pFriend = GetFriend( uidPlayer );
	if( pFriend )
	{
		delete pFriend;
		m_aFriend.erase( uidPlayer );
		return TRUE;
	}	
	return FALSE;
}

BOOL CMessenger::RemoveDifferntFriend( u_long uidPlayer )
{
	LPFRIEND pFriend;
	pFriend = GetDefferntFriend( uidPlayer );
	if( pFriend )
	{
		delete pFriend;
		m_adifferntFriend.erase( uidPlayer );
		return TRUE;
	}
	return FALSE;
}

LPFRIEND CMessenger::GetFriend( u_long uidPlayer )
{
	C2FriendPtr::iterator i		= m_aFriend.find( uidPlayer );
	if( i != m_aFriend.end() )
		return i->second;
	return NULL;
}

LPFRIEND CMessenger::GetDefferntFriend( u_long uidPlayer )
{
	C2FriendPtr::iterator i		= m_adifferntFriend.find( uidPlayer );
	if( i != m_adifferntFriend.end() )
		return i->second;
	return NULL;
}

BOOL CMessenger::IsFriend( u_long uidPlayer )
{
	C2FriendPtr::iterator i = m_aFriend.find( uidPlayer );
	if( i != m_aFriend.end() )
		return TRUE;
	return FALSE;
}

BOOL CMessenger::IsDefferntFriend( u_long uidPlayer )
{
	C2FriendPtr::iterator i = m_adifferntFriend.find( uidPlayer );
	if( i != m_adifferntFriend.end() )
		return TRUE;
	return FALSE;
}

void CMessenger::Serialize( CAr & ar )
{
	if( ar.IsStoring() )
	{
		int nCount	= 0;
		u_long uOffset	= ar.GetOffset();
		ar << nCount;
		C2FriendPtr::iterator i;
		for(  i	= m_aFriend.begin(); i != m_aFriend.end(); ++i )
		{
			LPFRIEND pFriend = (LPFRIEND)i->second;
			ar << pFriend->bGroup;
			ar << pFriend->dwUserId;
			ar << pFriend->nSex;
			ar << pFriend->nJob;
			ar << pFriend->bSave;
			if( pFriend->dwState == FRS_BLOCK )
				ar << (BYTE)1;
			else
				ar << (BYTE)0;
			nCount++;
		}
		int nBufSize1;
		LPBYTE lpBuf1	= ar.GetBuffer( &nBufSize1 );
		*(UNALIGNED int*)( lpBuf1 + uOffset )	= nCount;


		nCount	= 0;
		uOffset	= ar.GetOffset();
		ar << nCount;
		for( i	= m_adifferntFriend.begin(); i != m_adifferntFriend.end(); ++i )
		{
			LPFRIEND pFriend = (LPFRIEND)i->second;
			ar << pFriend->bGroup;
			ar << pFriend->dwUserId;
			nCount++;
		}

		ar << MessengerDurableState( m_dwMyState );

		lpBuf1	= ar.GetBuffer( &nBufSize1 );
		*(UNALIGNED int*)( lpBuf1 + uOffset )	= nCount;
	}
    else
    {
        // Build independently. Existing contacts survive any malformed packet.
        CMessenger pending;
        int nCount = 0;
        ar >> nCount;
        const u_int friendWireSize = sizeof(BOOL) + sizeof(DWORD) + sizeof(BYTE)
            + sizeof(LONG) + sizeof(BOOL) + sizeof(BYTE);
        if( ar.IsOverrun() || nCount < 0 || nCount > MAX_FRIEND
            || (u_int)nCount > ar.GetRemaining() / friendWireSize )
        { ar.OnOverrun( NULL, 0 ); return; }
        for( int i = 0; i < nCount; ++i )
        {
            FRIEND value;
            BYTE bState = 0;
            ar >> value.bGroup >> value.dwUserId >> value.nSex >> value.nJob >> value.bSave >> bState;
            if( ar.IsOverrun() || bState > 1 || pending.m_aFriend.find(value.dwUserId) != pending.m_aFriend.end() )
            { ar.OnOverrun( NULL, 0 ); return; }
            value.dwState = bState ? FRS_BLOCK : FRS_OFFLINE;
            pending.m_aFriend.insert( C2FriendPtr::value_type(value.dwUserId, new FRIEND(value)) );
        }
        ar >> nCount;
        if( ar.IsOverrun() || nCount < 0 || nCount > MAX_FRIEND
            || (u_int)nCount > ar.GetRemaining() / (sizeof(BOOL) + sizeof(DWORD)) )
        { ar.OnOverrun( NULL, 0 ); return; }
        for( int i = 0; i < nCount; ++i )
        {
            FRIEND value;
            ar >> value.bGroup >> value.dwUserId;
            if( ar.IsOverrun() || pending.m_adifferntFriend.find(value.dwUserId) != pending.m_adifferntFriend.end() )
            { ar.OnOverrun( NULL, 0 ); return; }
            pending.m_adifferntFriend.insert( C2FriendPtr::value_type(value.dwUserId, new FRIEND(value)) );
        }
        ar >> pending.m_dwMyState;
        if( ar.IsOverrun() || pending.m_dwMyState >= MAX_FRIENDSTAT )
        { ar.OnOverrun( NULL, 0 ); return; }
        m_aFriend.swap(pending.m_aFriend);
        m_adifferntFriend.swap(pending.m_adifferntFriend);
        m_dwMyState = pending.m_dwMyState;
    }
}

void CMessenger::SetSave( void )
{
	for( C2FriendPtr::iterator i	= m_aFriend.begin(); i != m_aFriend.end(); ++i )
	{
		LPFRIEND pFriend = (LPFRIEND)i->second;
		pFriend->bSave = FALSE;
	}
}
