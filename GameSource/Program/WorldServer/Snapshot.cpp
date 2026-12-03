#include "stdafx.h"
#include "Snapshot.h"

CSnapshot::CSnapshot()
#ifdef __INFOCRITSECT_DEBUG__
: m_AccessLock( "CSnapshot::m_AccessLock" )
#endif	// __INFOCRITSECT_DEBUG__
{
	dpidCache	= dpidUser	= DPID_UNKNOWN;
	cb	= 0;
}

CSnapshot::CSnapshot( DPID idCache, DPID idUser, OBJID objid, DWORD dwHdr )
{
	SetSnapshot( idCache, idUser, objid, dwHdr );	
}

CSnapshot::~CSnapshot()
{
	ar.Flush();
}

void CSnapshot::SetSnapshot( DPID idCache, DPID idUser, OBJID objid, DWORD dwHdr )
{
	dpidCache	= idCache;
	dpidUser	= idUser;

	cb	= 0;
	ar.Flush();
	ar << dpidUser << dwHdr << objid << cb;
}