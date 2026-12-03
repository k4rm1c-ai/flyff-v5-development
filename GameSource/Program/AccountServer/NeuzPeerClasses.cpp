// NeuzPeerClasses.cpp: implementation of the CNeuzPeerClasses class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "NeuzPeerClasses.h"
using namespace sai79;


VOID OnErrorMsg(HRESULT p_Result)
{
	switch ( p_Result )
	{
	case	DPNSUCCESS_PENDING:
			TRACE ("DPNSUCCESS_PENDING: An asynchronous operation has reached the point where it is successfully queued.\n");
			TRACE ("DPNERR_PENDING: Not an error, this return indicates that an asynchronous operation has reached the point where it is successfully queued. SUCCEEDED(DPNERR_PENDING) will return TRUE. This error value has been superseded by DPNERR_SUCCESS, which should be used by all new applications. DPNERR_PENDING is only included for backward compatibility. \n");
			break;
	case	DPN_OK:
			TRACE ("DPN_OK: The operation completed successfully. This value is equal to the S_OK standard Component Object Model (COM) return value.\n");
			break;
	case	DPNERR_ABORTED:
			TRACE ("DPNERR_ABORTED: The operation was canceled before it could be completed.\n");
			break;
	case	DPNERR_ADDRESSING:
			TRACE ("DPNERR_ADDRESSING: The address specified is invalid.\n");
			break;
	case	DPNERR_ALREADYCONNECTED:
			TRACE ("DPNERR_ALREADYCONNECTED: The object is already connected to the session.\n");
			break;
	case	DPNERR_ALREADYCLOSING:
			TRACE ("DPNERR_ALREADYCLOSING: An attempt to call the Close method on a session has been made more than once. \n");
			break;
	case	DPNERR_ALREADYDISCONNECTING:
			TRACE ("DPNERR_ALREADYDISCONNECTING: The client is already disconnecting from the session. \n");
			break;
	case	DPNERR_ALREADYINITIALIZED:
			TRACE ("DPNERR_ALREADYINITIALIZED: The object has already been initialized. \n");
			break;
	case	DPNERR_BUFFERTOOSMALL:
			TRACE ("DPNERR_BUFFERTOOSMALL: The supplied buffer is not large enough to contain the requested data. \n");
			break;
	case	DPNERR_CANNOTCANCEL:
			TRACE ("DPNERR_CANNOTCANCEL: The operation could not be canceled. \n");
			break;
	case	DPNERR_CANTCREATEGROUP:
			TRACE ("DPNERR_CANTCREATEGROUP: A new group cannot be created. \n");
			break;
	case	DPNERR_CANTCREATEPLAYER:
			TRACE ("DPNERR_CANTCREATEPLAYER: A new player cannot be created. \n");
			break;
	case	DPNERR_CANTLAUNCHAPPLICATION:
			TRACE ("DPNERR_CANTLAUNCHAPPLICATION: The lobby cannot launch the specified application. \n");
			break;
	case	DPNERR_CONNECTING:
			TRACE ("DPNERR_CONNECTING: The method is in the process of connecting to the network. \n");
			break;
	case	DPNERR_CONNECTIONLOST:
			TRACE ("DPNERR_CONNECTIONLOST: The service provider connection was reset while data was being sent. \n");
			break;
	case	DPNERR_DATATOOLARGE:
			TRACE ("DPNERR_DATATOOLARGE: The application data is too large for the service provider's Maximum Transmission Unit. \n");
			break;
	case	DPNERR_DOESNOTEXIST:
			TRACE ("DPNERR_DOESNOTEXIST: Requested element is not part of the address or the requested application globally unique identifier (GUID) is not registered. \n");
			break;
	case	DPNERR_DPNSVRNOTAVAILABLE:
			TRACE ("DPNERR_DPNSVRNOTAVAILABLE: Port 6073 is already in use. \n");
			break;
	case	DPNERR_ENUMQUERYTOOLARGE:
			TRACE ("DPNERR_ENUMQUERYTOOLARGE: The query data specified is too large. \n");
			break;
	case	DPNERR_ENUMRESPONSETOOLARGE:
			TRACE ("DPNERR_ENUMRESPONSETOOLARGE: The response to an enumeration query is too large. \n");
			break;
	case	DPNERR_EXCEPTION:
			TRACE ("DPNERR_EXCEPTION: An exception occurred when processing the request. \n");
			break;
	case	DPNERR_GENERIC:
			TRACE ("DPNERR_GENERIC: An undefined error condition occurred. \n");
			break;
	case	DPNERR_GROUPNOTEMPTY:
			TRACE ("DPNERR_GROUPNOTEMPTY: The specified group is not empty. \n");
			break;
	case	DPNERR_HOSTREJECTEDCONNECTION:
			TRACE ("DPNERR_HOSTREJECTEDCONNECTION: The DPN_MSGID_INDICATE_CONNECT system message returned something other than S_OK in response to a connect request. \n");
			break;
	case	DPNERR_HOSTTERMINATEDSESSION:
			TRACE ("DPNERR_HOSTTERMINATEDSESSION: The host in a peer session (with host migration enabled) terminated the session. \n");
			break;
	case	DPNERR_INCOMPLETEADDRESS:
			TRACE ("DPNERR_INCOMPLETEADDRESS: The address specified is not complete. \n");
			break;
	case	DPNERR_INVALIDADDRESSFORMAT:
			TRACE ("DPNERR_INVALIDADDRESSFORMAT: The address format is invalid. \n");
			break;
	case	DPNERR_INVALIDAPPLICATION:
			TRACE ("DPNERR_INVALIDAPPLICATION: The GUID supplied for the application is invalid. \n");
			break;
	case	DPNERR_INVALIDCOMMAND:
			TRACE ("DPNERR_INVALIDCOMMAND: The command specified is invalid. \n");
			break;
	case	DPNERR_INVALIDDEVICEADDRESS:
			TRACE ("DPNERR_INVALIDDEVICEADDRESS: The address for the local computer or adapter is invalid. \n");
			break;
	case	DPNERR_INVALIDFLAGS:
			TRACE ("DPNERR_INVALIDFLAGS: The flags passed to this method are invalid. \n");
			break;
	case	DPNERR_INVALIDGROUP:
			TRACE ("DPNERR_INVALIDGROUP: The group identifier (ID) is not recognized as a valid group ID for this game session. \n");
			break;
	case	DPNERR_INVALIDHANDLE:
			TRACE ("DPNERR_INVALIDHANDLE: The handle specified is invalid. \n");
			break;
	case	DPNERR_INVALIDHOSTADDRESS:
			TRACE ("DPNERR_INVALIDHOSTADDRESS: The specified remote address is invalid. \n");
			break;
	case	DPNERR_INVALIDINSTANCE:
			TRACE ("DPNERR_INVALIDINSTANCE: The GUID for the application instance is invalid. \n");
			break;
	case	DPNERR_INVALIDINTERFACE:
			TRACE ("DPNERR_INVALIDINTERFACE: The interface parameter is invalid. This value will be returned in a connect request if the connecting player was not a client in a client/server game or a peer in a peer-to-peer game. \n");
			break;
	case	DPNERR_INVALIDOBJECT:
			TRACE ("DPNERR_INVALIDOBJECT: The DirectPlay object pointer is invalid. \n");
			break;
	case	DPNERR_INVALIDPARAM:
			TRACE ("DPNERR_INVALIDPARAM: One or more of the parameters passed to the method are invalid. \n");
			break;
	case	DPNERR_INVALIDPASSWORD:
			TRACE ("DPNERR_INVALIDPASSWORD: An invalid password was supplied when attempting to join a session that requires a password. \n");
			break;
	case	DPNERR_INVALIDPLAYER:
			TRACE ("DPNERR_INVALIDPLAYER: The player ID is not recognized as a valid player ID for this game session. \n");
			break;
	case	DPNERR_INVALIDPOINTER:
			TRACE ("DPNERR_INVALIDPOINTER: The pointer specified as a parameter is invalid. \n");
			break;
	case	DPNERR_INVALIDPRIORITY:
			TRACE ("DPNERR_INVALIDPRIORITY: The specified priority is not within the range of allowed priorities, which is inclusively from 0 through 65535. \n");
			break;
	case	DPNERR_INVALIDSTRING:
			TRACE ("DPNERR_INVALIDSTRING: String specified as a parameter is invalid. \n");
			break;
	case	DPNERR_INVALIDURL:
			TRACE ("DPNERR_INVALIDURL: Specified string is not a valid DirectPlay URL. \n");
			break;
	case	DPNERR_INVALIDVERSION:
			TRACE ("DPNERR_INVALIDVERSION: There was an attempt to connect to an invalid version of DirectPlay. \n");
			break;
	case	DPNERR_NOCAPS:
			TRACE ("DPNERR_NOCAPS: The communication link that DirectPlay is attempting to use is not capable of this function. \n");
			break;
	case	DPNERR_NOCONNECTION:
			TRACE ("DPNERR_NOCONNECTION: No communication link was established. \n");
			break;
	case	DPNERR_NOHOSTPLAYER:
			TRACE ("DPNERR_NOHOSTPLAYER: There is currently no player acting as the host of the session. \n");
			break;
	case	DPNERR_NOINTERFACE:
			TRACE ("DPNERR_NOINTERFACE: The interface is not supported. \n");
			break;
	case	DPNERR_NORESPONSE:
			TRACE ("DPNERR_NORESPONSE: There was no response from the specified target. \n");
			break;
	case	DPNERR_NOTALLOWED:
			TRACE ("DPNERR_NOTALLOWED: This function is not allowed on this object. \n");
			break;
	case	DPNERR_NOTHOST:
			TRACE ("DPNERR_NOTHOST: An attempt by the client to connect to a nonhost computer. Additionally, this error value can be returned by a nonhost that tries to set the application description. \n");
			break;
	case	DPNERR_NOTREADY:
			TRACE ("DPNERR_NOTREADY: The object is not ready for use. \n");
			break;
	case	DPNERR_OUTOFMEMORY:
			TRACE ("DPNERR_OUTOFMEMORY: There is insufficient memory to perform the requested operation. \n");
			break;
//	case	DPNERR_PENDING:
//			TRACE ("DPNERR_PENDING: Not an error, this return indicates that an asynchronous operation has reached the point where it is successfully queued. SUCCEEDED(DPNERR_PENDING) will return TRUE. This error value has been superseded by DPNERR_SUCCESS, which should be used by all new applications. DPNERR_PENDING is only included for backward compatibility. \n");
			break;
	case	DPNERR_PLAYERALREADYINGROUP:
			TRACE ("DPNERR_PLAYERALREADYINGROUP: The player ID is already included in the group. \n");
			break;
	case	DPNERR_PLAYERNOTINGROUP:
			TRACE ("DPNERR_PLAYERNOTINGROUP: The player ID is not included in the group. \n");
			break;
	case	DPNERR_PLAYERLOST:
			TRACE ("DPNERR_PLAYERLOST: A player has lost the connection to the session. \n");
			break;
	case	DPNERR_PLAYERNOTREACHABLE:
			TRACE ("DPNERR_PLAYERNOTREACHABLE: A player has tried to join a peer-peer session where at least one other existing player in the session cannot connect to the joining player. \n");
			break;
	case	DPNERR_SESSIONFULL:
			TRACE ("DPNERR_SESSIONFULL: The request to connect to the host or server failed because the maximum number of players allotted for the session has been reached. \n");
			break;
	case	DPNERR_TIMEDOUT:
			TRACE ("DPNERR_TIMEDOUT: The operation could not complete because it has timed out. \n");
			break;
	case	DPNERR_UNINITIALIZED:
			TRACE ("DPNERR_UNINITIALIZED: The requested object has not been initialized. \n");
			break;
	case	DPNERR_UNSUPPORTED:
			TRACE ("DPNERR_UNSUPPORTED: The function or feature is not available in this implementation or on this service provider. \n");
			break;
	case	DPNERR_USERCANCEL:
			TRACE ("DPNERR_USERCANCEL: The user canceled the operation. \n");
			break;
/*	case	DV_OK:
			TRACE ("DV_OK: The request completed successfully. \n");
			break;
	case	DV_FULLDUPLEX:
			TRACE ("DV_FULLDUPLEX: The sound card is capable of full-duplex operation. \n");
			break;
	case	DV_HALFDUPLEX:
			TRACE ("DV_HALFDUPLEX: The sound card can only be run in half-duplex mode. \n");
			break;
	case	DV_PENDING:
			TRACE ("DV_PENDING: An asynchronous operation has reached the point where it is successfully queued. \n");
			break;
	case	DVERR_BUFFERTOOSMALL:
			TRACE ("DVERR_BUFFERTOOSMALL: The supplied buffer is not large enough to contain the requested data. \n");
			break;
	case	DVERR_EXCEPTION:
			TRACE ("DVERR_EXCEPTION: An exception occurred when processing the request. \n");
			break;
	case	DVERR_GENERIC:
			TRACE ("DVERR_GENERIC: An undefined error condition occurred. \n");
			break;
	case	DVERR_INVALIDFLAGS:
			TRACE ("DVERR_INVALIDFLAGS: The flags passed to this method are invalid. \n");
			break;
	case	DVERR_INVALIDOBJECT:
			TRACE ("DVERR_INVALIDOBJECT: The DirectPlay object pointer is invalid. \n");
			break;
	case	DVERR_INVALIDPARAM:
			TRACE ("DVERR_INVALIDPARAM: One or more of the parameters passed to the method are invalid. \n");
			break;
	case	DVERR_INVALIDPLAYER:
			TRACE ("DVERR_INVALIDPLAYER: The player ID is not recognized as a valid player ID for this game session. \n");
			break;
	case	DVERR_INVALIDGROUP:
			TRACE ("DVERR_INVALIDGROUP: The group ID is not recognized as a valid group ID for this game session. \n");
			break;
	case	DVERR_INVALIDHANDLE:
			TRACE ("DVERR_INVALIDHANDLE: The handle specified is invalid. \n");
			break;
	case	DVERR_OUTOFMEMORY:
			TRACE ("DVERR_OUTOFMEMORY: There is insufficient memory to perform the requested operation. \n");
			break;
	case	DVERR_PENDING:
			TRACE ("DVERR_PENDING: Not an error, this return indicates that an asynchronous operation has reached the point where it is successfully queued. This error value has been deprecated. It has been replaced by DV_PENDING. \n");
			break;
	case	DVERR_NOTSUPPORTED:
			TRACE ("DVERR_NOTSUPPORTED: The operation is not supported. \n");
			break;
	case	DVERR_NOINTERFACE:
			TRACE ("DVERR_NOINTERFACE: The specified interface is not supported. Could indicate using the wrong version of DirectPlay. \n");
			break;
	case	DVERR_SESSIONLOST:
			TRACE ("DVERR_SESSIONLOST: The transport has lost the connection to the session. \n");
			break;
	case	DVERR_NOVOICESESSION:
			TRACE ("DVERR_NOVOICESESSION: The session specified is not a voice session. \n");
			break;
	case	DVERR_CONNECTIONLOST:
			TRACE ("DVERR_CONNECTIONLOST: The connection to the voice session has been lost. \n");
			break;
	case	DVERR_NOTINITIALIZED:
			TRACE ("DVERR_NOTINITIALIZED: The IDirectPlayVoiceClient::Initialize IDirectPlayVoiceClient8::Initialize or IDirectPlayVoiceServer::Initialize IDirectPlayVoiceServer8::Initialize method must be called before calling this method. \n");
			break;
	case	DVERR_CONNECTED:
			TRACE ("DVERR_CONNECTED: The DirectPlay Voice object is connected. \n");
			break;
	case	DVERR_NOTCONNECTED:
			TRACE ("DVERR_NOTCONNECTED: The DirectPlay Voice object is not connected. \n");
			break;
	case	DVERR_CONNECTABORTING:
			TRACE ("DVERR_CONNECTABORTING: The connection is being disconnected. \n");
			break;
	case	DVERR_NOTALLOWED:
			TRACE ("DVERR_NOTALLOWED: The object does not have the permission to perform this operation. \n");
			break;
	case	DVERR_INVALIDTARGET:
			TRACE ("DVERR_INVALIDTARGET: The specified target is not a valid player ID or group ID for this voice session. \n");
			break;
	case	DVERR_TRANSPORTNOTHOST:
			TRACE ("DVERR_TRANSPORTNOTHOST: The object is not the host of the voice session. \n");
			break;
	case	DVERR_COMPRESSIONNOTSUPPORTED:
			TRACE ("DVERR_COMPRESSIONNOTSUPPORTED: The specified compression type is not supported on the local computer. \n");
			break;
	case	DVERR_ALREADYPENDING:
			TRACE ("DVERR_ALREADYPENDING: An asynchronous call of this type is already pending. \n");
			break;
	case	DVERR_ALREADYINITIALIZED:
			TRACE ("DVERR_ALREADYINITIALIZED: The object has already been initialized. \n");
			break;
	case	DVERR_SOUNDINITFAILURE:
			TRACE ("DVERR_SOUNDINITFAILURE: A failure was encountered initializing the sound card. \n");
			break;
	case	DVERR_TIMEOUT:
			TRACE ("DVERR_TIMEOUT: The operation could not be performed in the specified time. \n");
			break;
	case	DVERR_CONNECTABORTED:
			TRACE ("DVERR_CONNECTABORTED: The connect operation was canceled before it could be completed. \n");
			break;
	case	DVERR_NO3DSOUND:
			TRACE ("DVERR_NO3DSOUND: The local computer does not support 3-D sound. \n");
			break;
	case	DVERR_ALREADYBUFFERED:
			TRACE ("DVERR_ALREADYBUFFERED: There is already a user buffer for the specified ID. \n");
			break;
	case	DVERR_NOTBUFFERED:
			TRACE ("DVERR_NOTBUFFERED: There is no user buffer for the specified ID. \n");
			break;
	case	DVERR_HOSTING:
			TRACE ("DVERR_HOSTING: The object is the host of the session. \n");
			break;
	case	DVERR_NOTHOSTING:
			TRACE ("DVERR_NOTHOSTING: The object is not the host of the session. \n");
			break;
	case	DVERR_INVALIDDEVICE:
			TRACE ("DVERR_INVALIDDEVICE: The specified device is invalid. \n");
			break;
	case	DVERR_RECORDSYSTEMERROR:
			TRACE ("DVERR_RECORDSYSTEMERROR: An error in the recording system occurred. \n");
			break;
	case	DVERR_PLAYBACKSYSTEMERROR:
			TRACE ("DVERR_PLAYBACKSYSTEMERROR: An error in the playback system occurred. \n");
			break;
	case	DVERR_SENDERROR:
			TRACE ("DVERR_SENDERROR: An error occurred while sending data. \n");
			break;
	case	DVERR_USERCANCEL:
			TRACE ("DVERR_USERCANCEL: The user canceled the operation. \n");
			break;
	case	DVERR_UNKNOWN:
			TRACE ("DVERR_UNKNOWN: An unknown error occurred. \n");
			break;
	case	DVERR_RUNSETUP:
			TRACE ("DVERR_RUNSETUP: The specified audio configuration has not been tested. Call the IDirectPlayVoiceTest::CheckAudioSetup method. \n");
			break;
	case	DVERR_INCOMPATIBLEVERSION:
			TRACE ("DVERR_INCOMPATIBLEVERSION: The client connected to a voice session that is incompatible with the host. \n");
			break;
	case	DVERR_INITIALIZED:
			TRACE ("DVERR_INITIALIZED: The Initialize method failed because the object has already been initialized. \n");
			break;
	case	DVERR_INVALIDPOINTER:
			TRACE ("DVERR_INVALIDPOINTER: The pointer specified is invalid. \n");
			break;
	case	DVERR_NOTRANSPORT:
			TRACE ("DVERR_NOTRANSPORT: The specified object is not a valid transport. \n");
			break;
	case	DVERR_NOCALLBACK:
			TRACE ("DVERR_NOCALLBACK: This operation cannot be performed because no callback function was specified. \n");
			break;
	case	DVERR_TRANSPORTNOTINIT:
			TRACE ("DVERR_TRANSPORTNOTINIT: The specified transport is not yet initialized. \n");
			break;
	case	DVERR_TRANSPORTNOSESSION:
			TRACE ("DVERR_TRANSPORTNOSESSION: The specified transport is valid but is not connected/hosting. \n");
			break;
	case	DVERR_TRANSPORTNOPLAYER:
			TRACE ("DVERR_TRANSPORTNOPLAYER: The specified transport is connected/hosting but no local player exists. \n");
			break;
	case	DP8SIM_OK:
			TRACE ("DP8SIM_OK: The DP8Sim control object was successfully initialized. \n");
			break;
	case	DP8SIMERR_ALREADYINITIALIZED:
			TRACE ("DP8SIMERR_ALREADYINITIALIZED: The DP8Sim control object has already been initialized. \n");
			break;
	case	DP8SIMERR_INVALIDFLAGS:
			TRACE ("DP8SIMERR_INVALIDFLAGS: The flags passed to this method are invalid. \n");
			break;
	case	DP8SIMERR_INVALIDOBJECT:
			TRACE ("DP8SIMERR_INVALIDOBJECT: The DP8Sim control object specified is invalid. \n");
			break;
	case	DP8SIMERR_MISMATCHEDVERSION:
			TRACE ("DP8SIMERR_MISMATCHEDVERSION: A different version of DP8Sim is already in use on this system. \n");
			break;
	case	DP8SIMERR_NOTINITIALIZED:
			TRACE ("DP8SIMERR_NOTINITIALIZED: The DP8Sim control object has not been initialized. \n");
			break;
	case	DP8SIMERR_INVALIDPARAM:
			TRACE ("DP8SIMERR_INVALIDPARAM: One or more of the parameters passed to the method are invalid. \n");
			break;
	case	DP8SIMERR_INVALIDPOINTER:
			TRACE ("DP8SIMERR_INVALIDPOINTER: A pointer specified as a parameter is invalid. \n");
			break;//*/
	}
}
// CPeer
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CPeer::CPeer(CNeuzPeerClasses* p_NeuzPeerClasses/* =NULL */)
{
	m_pDP								= NULL;
	
	m_bHost								= FALSE;
	m_bActive							= FALSE;
	m_hrConnectComplete					= S_OK;
	
	m_pdpPlayerInfo						= NULL;
	m_PeerRoot							= NULL;
	
	InitializeCriticalSection( &m_csModifyPlayer );
}

CPeer::~CPeer()
{
	SAFE_DELETE_ARRAY( m_pdpPlayerInfo );
	
	DeleteCriticalSection( &m_csModifyPlayer );
}



HRESULT CPeer::OnCreate(PDPNMSG_CREATE_PLAYER p_Message)
{
	HRESULT					hReturn					= S_OK;
	PDPNMSG_CREATE_PLAYER	pCreatePlayerMsg		= p_Message;
	DWORD					dwSize					= 0;
//*	
	EnterCriticalSection( &m_csModifyPlayer );

	// Get the peer info and extract its name
    hReturn = m_pDP->GetPeerInfo( pCreatePlayerMsg->dpnidPlayer, m_pdpPlayerInfo, &dwSize, 0 );
    if ( FAILED(hReturn) && hReturn != DPNERR_BUFFERTOOSMALL ) 
	{
		OnErrorMsg(hReturn);
		hReturn = S_FALSE;
	}
	else
	{
		// Allocate memory for the player info
		m_pdpPlayerInfo = (DPN_PLAYER_INFO*)new BYTE[dwSize];
		
		ZeroMemory( m_pdpPlayerInfo, dwSize );
		m_pdpPlayerInfo->dwSize = sizeof(DPN_PLAYER_INFO);
		
		hReturn = m_pDP->GetPeerInfo( pCreatePlayerMsg->dpnidPlayer, m_pdpPlayerInfo, &dwSize, 0 );
		if ( FAILED(hReturn) )
		{
			OnErrorMsg(hReturn);
			
			hReturn = S_FALSE;
		}
		else
		{
			CHAR cName[32];
			// Convert player name to ANSI
			DXUtil_ConvertWideStringToGenericCb( cName, m_pdpPlayerInfo->pwszName, 32 );
			m_Name.Format( "%s", cName );
			
			Enable();
			m_dpnidPlayer	= pCreatePlayerMsg->dpnidPlayer;
			if ( m_pdpPlayerInfo->dwPlayerFlags & DPNPLAYER_LOCAL )
			{
				m_PeerRoot->m_LocalPeer = this;
			}
			else if ( m_pdpPlayerInfo->dwPlayerFlags & DPNPLAYER_HOST )
			{
				m_PeerRoot->m_HostPeer	= this;
			}
			
			// Update the number of active players in a thread safe way
			InterlockedIncrement( &m_PeerRoot->m_lNumberOfActivePlayers );
		}
	}

	LeaveCriticalSection( &m_csModifyPlayer );
//*/	
	return hReturn;
}

HRESULT CPeer::OnDestroy(PDPNMSG_DESTROY_PLAYER p_Message)
{
	HRESULT	hReturn = S_OK;

//*	
	switch ( p_Message->dwReason )
	{
	case	DPNDESTROYPLAYERREASON_NORMAL:
			OnNormalDestroy();
			break;
		
	case	DPNDESTROYPLAYERREASON_CONNECTIONLOST:
			ConnectLostDestroy();
			break;
		
	case	DPNDESTROYPLAYERREASON_SESSIONTERMINATED:
			OnSessionTerminated();
			break;
		
	case	DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER:
			OnHostOutDestroy();
			break;
	}
	
	// Update the number of active players in a thread safe way
	InterlockedDecrement( &m_PeerRoot->m_lNumberOfActivePlayers );
	
	EnterCriticalSection( &m_csModifyPlayer );
	Disable();
	LeaveCriticalSection( &m_csModifyPlayer );
	

	//*/
	return hReturn;
}


HRESULT CPeer::OnHostMigrate(PDPNMSG_HOST_MIGRATE p_Messge)
{
	EnterCriticalSection( &m_csModifyPlayer );

	if ( p_Messge->dpnidNewHost == m_dpnidPlayer)
	{
		SetHost();
	}

	LeaveCriticalSection( &m_csModifyPlayer );
	
	return S_OK;
}



// CNeuzPeerClasses
//-----------------------------------------------------------------------------
// Global Variables
//-----------------------------------------------------------------------------
GUID					g_Guid		= { 0x2ae835d, 0x9179, 0x485f, { 0x83, 0x43, 0x90, 0x1d, 0x32, 0x7c, 0xe7, 0x94 } };
CNeuzPeerClasses*		g_PeerRoot	= NULL;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CNeuzPeerClasses::CNeuzPeerClasses(HWND p_hWnd) : m_hWnd(p_hWnd)
{
	InitializeDirectPlay();
	
	g_PeerRoot				= this;
	m_LocalPeer				= NULL;
	m_HostPeer				= NULL;
	m_bHost					= FALSE;
	m_Port					= PEER_PORT;


	InitializeCriticalSection( &m_csModifyPeer );
}

CNeuzPeerClasses::~CNeuzPeerClasses()
{
	for ( int i=0; i<MAX_PLAYERS; i++ )
	{
		SAFE_DELETE( m_Peer[i] );
	}
	
	Release();

	DeleteCriticalSection( &m_csModifyPeer );
}

VOID CNeuzPeerClasses::Release()
{
	m_AttachedPeer.RemoveAll();
	m_HashPeer.RemoveAll();
	m_HashName.RemoveAll();
	
	if( m_pDP ) 
	{
		// Close our connection
        m_pDP->Close(0);
		// Release the DirectPlay object
        SAFE_RELEASE( m_pDP );
    }
	
	SAFE_RELEASE( m_pDeviceAddress );
    SAFE_RELEASE( m_pHostAddress );
	
	// Uninitialize the COM library
	CoUninitialize();
}

VOID CNeuzPeerClasses::OnCreate()
{
	for ( int i=0; i<MAX_PLAYERS; i++ )
	{
		m_Peer[i]					= AllocPeer();
		m_Peer[i]->m_SerialNumber	= i;
		m_Peer[i]->m_PeerRoot		= this;
		m_Peer[i]->m_pDP			= m_pDP;
	}
}

VOID CNeuzPeerClasses::OnConnect(PDPNMSG_CONNECT_COMPLETE p_Message)
{
	if ( FAILED(p_Message->hResultCode) )
	{
		OnErrorMsg(p_Message->hResultCode);

#ifdef __BILLING0712	
		::PostMessage( m_hWnd, WM_CONNENT_BILLING, 0, 0 );
#endif
	}
}

CPeer* CNeuzPeerClasses::AllocPeer()
{
	return NULL;//new CPeer( this, m_pDP );
}

HRESULT CNeuzPeerClasses::MessageHandler( PVOID pvUserContext, DWORD dwMessageId, PVOID pMsgBuffer )
{
	HRESULT	hReturn = S_OK;

	switch( dwMessageId ) 
	{
		case	DPN_MSGID_CREATE_PLAYER:
				TRACE ("DPN_MSGID_CREATE_PLAYER\n");
				g_PeerRoot->OnCreatePlayer( (PDPNMSG_CREATE_PLAYER)pMsgBuffer );
				break;

		case	DPN_MSGID_DESTROY_PLAYER:
				TRACE ("DPN_MSGID_DESTROY_PLAYER\n");
				g_PeerRoot->OnDestroyPlayer( (PDPNMSG_DESTROY_PLAYER)pMsgBuffer );
				break;
		
		case	DPN_MSGID_HOST_MIGRATE:
				TRACE ("DPN_MSGID_HOST_MIGRATE\n");
				g_PeerRoot->OnHostMigrate( (PDPNMSG_HOST_MIGRATE)pMsgBuffer );
				break;
		
		case	DPN_MSGID_TERMINATE_SESSION:
				TRACE ("DPN_MSGID_TERMINATE_SESSION\n");
				g_PeerRoot->OnTerminateSession( (PDPNMSG_TERMINATE_SESSION)pMsgBuffer );
				break;
		
		case	DPN_MSGID_RECEIVE:
				TRACE ("DPN_MSGID_RECEIVE\n");
				g_PeerRoot->OnReceive( (PDPNMSG_RECEIVE)pMsgBuffer );
				break;
		
		case	DPN_MSGID_CONNECT_COMPLETE:
				TRACE ("DPN_MSGID_CONNECT_COMPLETE\n");
				g_PeerRoot->OnConnect( (PDPNMSG_CONNECT_COMPLETE)pMsgBuffer );
				break;

		case	DPN_MSGID_ADD_PLAYER_TO_GROUP:
				TRACE ("DPN_MSGID_ADD_PLAYER_TO_GROUP\n");
				g_PeerRoot->OnAddPlayerGroup( (PDPNMSG_ADD_PLAYER_TO_GROUP)pMsgBuffer );
				break;

		case	DPN_MSGID_ASYNC_OP_COMPLETE:
				TRACE ("DPN_MSGID_ASYNC_OP_COMPLETE\n");
				g_PeerRoot->OnAsyncOpComplete( (PDPNMSG_ASYNC_OP_COMPLETE)pMsgBuffer );
				break;

		case	DPN_MSGID_CLIENT_INFO:
				TRACE ("DPN_MSGID_CLIENT_INFO\n");
				g_PeerRoot->OnClientInfo( (PDPNMSG_CLIENT_INFO)pMsgBuffer );
				break;

		case	DPN_MSGID_CREATE_GROUP:
				TRACE ("DPN_MSGID_CREATE_GROUP\n");
				g_PeerRoot->OnCreateGroup( (PDPNMSG_CREATE_GROUP)pMsgBuffer );
				break;

		case	DPN_MSGID_DESTROY_GROUP:
				TRACE ("DPN_MSGID_DESTROY_GROUP\n");
				g_PeerRoot->OnDestroyGroup( (PDPNMSG_DESTROY_GROUP)pMsgBuffer );
				break;

		case	DPN_MSGID_ENUM_HOSTS_QUERY:
				TRACE ("DPN_MSGID_ENUM_HOSTS_QUERY\n");
				g_PeerRoot->OnHostQuery( (PDPNMSG_ENUM_HOSTS_QUERY)pMsgBuffer );
				break;

		case	DPN_MSGID_ENUM_HOSTS_RESPONSE:
				TRACE ("DPN_MSGID_ENUM_HOSTS_RESPONSE\n");
				g_PeerRoot->OnEnumHostsResponse( (PDPNMSG_ENUM_HOSTS_RESPONSE)pMsgBuffer );
				break;

		case	DPN_MSGID_GROUP_INFO:
				TRACE ("DPN_MSGID_GROUP_INFO\n");
				g_PeerRoot->OnGroupInfo( (PDPNMSG_GROUP_INFO)pMsgBuffer );
				break;

		case	DPN_MSGID_INDICATE_CONNECT:
				TRACE ("DPN_MSGID_INDICATE_CONNECT\n");
				g_PeerRoot->OnIndicateConnect( (PDPNMSG_INDICATE_CONNECT)pMsgBuffer );
				break;

		case	DPN_MSGID_INDICATED_CONNECT_ABORTED:
				TRACE ("DPN_MSGID_INDICATED_CONNECT_ABORTED\n");
				g_PeerRoot->OnIndicateConnectAborted( (PDPNMSG_INDICATED_CONNECT_ABORTED)pMsgBuffer );
				break;

		case	DPN_MSGID_PEER_INFO:
				TRACE ("DPN_MSGID_PEER_INFO\n");
				g_PeerRoot->OnPeerInfo( (PDPNMSG_PEER_INFO)pMsgBuffer );
				break;

		case	DPN_MSGID_REMOVE_PLAYER_FROM_GROUP:
				TRACE ("DPN_MSGID_REMOVE_PLAYER_FROM_GROUP\n");
				g_PeerRoot->OnRemovePlayerFromGroup( (PDPNMSG_REMOVE_PLAYER_FROM_GROUP)pMsgBuffer );
				break;

		case	DPN_MSGID_RETURN_BUFFER:
				TRACE ("DPN_MSGID_RETURN_BUFFER\n");
				g_PeerRoot->OnReturnBuffer( (PDPNMSG_RETURN_BUFFER)pMsgBuffer );
				break;

		case	DPN_MSGID_SEND_COMPLETE:
				TRACE ("DPN_MSGID_SEND_COMPLETE\n");
				g_PeerRoot->OnSendComplete( (PDPNMSG_SEND_COMPLETE)pMsgBuffer );
				break;

		case	DPN_MSGID_SERVER_INFO:
				TRACE ("DPN_MSGID_SERVER_INFO\n");
				g_PeerRoot->OnServerInfo( (PDPNMSG_SERVER_INFO)pMsgBuffer );
				break;

		case	DPN_MSGID_APPLICATION_DESC:
				TRACE ("DPN_MSGID_APPLICATION_DESC\n");
				break;
	}

	return hReturn;
}

HRESULT WINAPI DirectPlayMessageHandler( PVOID pvUserContext, DWORD dwMessageId, PVOID pMsgBuffer )
{
	return CNeuzPeerClasses::MessageHandler(pvUserContext, dwMessageId, pMsgBuffer);
}

HRESULT CNeuzPeerClasses::InitializeDirectPlay()
{
	HRESULT	hReturn;
	
	// Initialize COM
	hReturn = CoInitialize( NULL );
	if( FAILED(hReturn) ) {
		MessageBox( m_hWnd, "Error Initializing COM", "DirectPlay Error", MB_ICONERROR );
		return hReturn;
	}
	
	
	// Create IDirectPlay8Peer Object
	if( FAILED( hReturn = CoCreateInstance( CLSID_DirectPlay8Peer, 
		NULL, 
		CLSCTX_INPROC_SERVER, 
		IID_IDirectPlay8Peer, 
		(LPVOID*) &m_pDP ) ) )
        MessageBox( m_hWnd, "Can't Create DPlayPeer", "DirectPlay Error", MB_ICONERROR );
	
	// Init IDirectPlay8Peer Message Handler
	if( FAILED( hReturn = m_pDP->Initialize( NULL, DirectPlayMessageHandler, 0 ) ) ) {
		MessageBox( m_hWnd, "Failed to Message Handler", "DirectPlay Error", MB_ICONERROR );
		return -1;
	}
	
	// Create a device address
	hReturn = CoCreateInstance( CLSID_DirectPlay8Address, NULL,CLSCTX_INPROC_SERVER, IID_IDirectPlay8Address, (LPVOID*) &m_pDeviceAddress );
	if( FAILED(hReturn) ) {
		MessageBox( m_hWnd, "Failed to Create Device", "CoCreateInstance()", MB_ICONERROR );
		return -1;
	}
	
	// Set our service provider to TCP/IP
	if( FAILED( hReturn = m_pDeviceAddress->SetSP( &CLSID_DP8SP_TCPIP ) ) ) {
		MessageBox( m_hWnd, "Failed to SetSP() for Device Address", "Invalid Param", MB_ICONERROR );
		return -1;
	}
	
	// Create a host address
	hReturn = CoCreateInstance( CLSID_DirectPlay8Address, NULL,CLSCTX_INPROC_SERVER, IID_IDirectPlay8Address, (LPVOID*) &m_pHostAddress );
	if( FAILED(hReturn) ) {
		MessageBox( m_hWnd, "Failed to Create Host Address()", "Invalid Param", MB_ICONERROR );
		return -1;
	}
	// Set the host address to TCP/IP
	if( FAILED( hReturn = m_pHostAddress->SetSP( &CLSID_DP8SP_TCPIP ) ) ) {
		MessageBox( m_hWnd, "Failed to SetSP() for Host Address", "Invalid Param", MB_ICONERROR );
		return -1;
	}
	
	return hReturn;
}

VOID CNeuzPeerClasses::AddPeer(CPeer *p_Peer)
{
	EnterCriticalSection( &m_csModifyPeer );

	CString	Key;
	Key.Format("%d", p_Peer->m_dpnidPlayer);
	//	itoa( p_Peer->m_dpnidPlayer, Key.GetBuffer(0), 20 );
	
	m_AttachedPeer.AddTail( p_Peer );
	m_HashPeer.SetAt( Key, p_Peer );
	m_HashName.SetAt( p_Peer->m_Name, p_Peer );
	
	// test code
	ASSERT ( p_Peer == FindPeer(p_Peer->m_dpnidPlayer) );
	ASSERT ( p_Peer == FindPeer(p_Peer->m_Name) );

	LeaveCriticalSection( &m_csModifyPeer );
}

VOID CNeuzPeerClasses::DetachPeer(CPeer *p_Peer)
{
	EnterCriticalSection( &m_csModifyPeer );

	CString	Key;
	Key.Format("%d", p_Peer->m_dpnidPlayer);
	//	itoa( p_Peer->m_dpnidPlayer, Key.GetBuffer(0), 20 );
	
	m_AttachedPeer.RemoveAt( m_AttachedPeer.Find(p_Peer) );
	m_HashPeer.RemoveKey( Key );
	m_HashName.RemoveKey( p_Peer->m_Name );

	LeaveCriticalSection( &m_csModifyPeer );
}

CPeer* CNeuzPeerClasses::FindPeer(DWORD p_Key)
{
	EnterCriticalSection( &m_csModifyPeer );

	CString	Key;
	Key.Format("%d", p_Key);
	//	itoa( p_Key, Key.GetBuffer(0), 20 );
	
	CPeer*	LookupPeer = NULL;
	if ( m_HashPeer.Lookup( Key, (LPVOID&)LookupPeer ) )
	{
		LeaveCriticalSection( &m_csModifyPeer );

		return LookupPeer;
	}

	LeaveCriticalSection( &m_csModifyPeer );
	
	return NULL;
}

CPeer* CNeuzPeerClasses::FindPeer(LPCSTR p_Key)
{
	EnterCriticalSection( &m_csModifyPeer );

	CPeer*	LookupPeer = NULL;
	if ( m_HashName.Lookup( p_Key, (LPVOID&)LookupPeer ) )
	{
		LeaveCriticalSection( &m_csModifyPeer );

		return LookupPeer;
	}
	LeaveCriticalSection( &m_csModifyPeer );
	
	return NULL;
}

VOID CNeuzPeerClasses::OnCreatePlayer(PDPNMSG_CREATE_PLAYER p_Message)
{
	for ( int i=0; i<MAX_PLAYERS; i++ )
	{
		if ( !m_Peer[i]->m_bActive )
		{
			m_Peer[i]->OnCreate( p_Message );
			AddPeer( m_Peer[i] );
			
			//*
			//	호스트라면....
			if ( m_bHost )
			{
				if ( m_LocalPeer != m_Peer[i] )
				{
					Login2HostMessage( m_Peer[i] );
				}
			}
			
			break;
		}
	}
}

VOID CNeuzPeerClasses::OnDestroyPlayer(PDPNMSG_DESTROY_PLAYER p_Message)
{
	CPeer*	LookupPeer = FindPeer(p_Message->dpnidPlayer);
	if ( LookupPeer )
	{
		LookupPeer->OnDestroy( p_Message );
		DetachPeer( LookupPeer );
	}
}


VOID CNeuzPeerClasses::OnHostMigrate(PDPNMSG_HOST_MIGRATE p_Message)
{
	//	m_LocalPeer->OnHostMigrate( p_Message );
	CPeer*	LookupPeer = FindPeer(p_Message->dpnidNewHost);
	if ( LookupPeer )
	{
		LookupPeer->OnHostMigrate( p_Message );

		EnterCriticalSection( &m_csModifyPeer );
		m_HostPeer = LookupPeer;
		LeaveCriticalSection( &m_csModifyPeer );
	}
}

VOID CNeuzPeerClasses::OnReceive(PDPNMSG_RECEIVE p_Message)
{
	CPeer*	LookupPeer = FindPeer(p_Message->dpnidSender);
	if ( LookupPeer )
	{
		//	보낸 사람이 누군지 알려준다.
		LookupPeer->OnSendMsg( reinterpret_cast<LPCTSTR>(p_Message->pReceiveData) );
	}
	
	Progress( reinterpret_cast<LPCTSTR>(p_Message->pReceiveData) );
}

BOOL CNeuzPeerClasses::Progress(LPCTSTR p_Data)
{
	return TRUE;
}

HRESULT CNeuzPeerClasses::SendPacket(INT p_SerialNumber, LPCTSTR p_Data, LONG p_SizeOfData)
{
	DPNHANDLE			hAsync;
	DPN_BUFFER_DESC		bufferDesc;
	
	if ( p_Data && p_SizeOfData )
	{
		EnterCriticalSection( &m_csModifyPeer );

		bufferDesc.pBufferData		= (LPBYTE)p_Data;
		bufferDesc.dwBufferSize		= p_SizeOfData;

		HRESULT hResult = m_pDP->SendTo( m_Peer[p_SerialNumber]->m_dpnidPlayer, &bufferDesc, 1, 0, NULL, &hAsync, 0 );
		if (FAILED(hResult))
		{
			OnErrorMsg(hResult);
		}

		LeaveCriticalSection( &m_csModifyPeer );
		
		return S_OK;
	}
	
	return S_FALSE;

}

HRESULT CNeuzPeerClasses::SendPacket(CPeer* p_Peer, LPCTSTR p_Data, LONG p_SizeOfData)
{
	DPNHANDLE			hAsync;
	DPN_BUFFER_DESC		bufferDesc;
	
	if ( p_Data && p_SizeOfData )
	{
		EnterCriticalSection( &m_csModifyPeer );

		bufferDesc.pBufferData		= (LPBYTE)p_Data;
		bufferDesc.dwBufferSize		= p_SizeOfData;
		
		HRESULT hResult = m_pDP->SendTo( p_Peer->m_dpnidPlayer, &bufferDesc, 1, 0, NULL, &hAsync, 0 );
		if (FAILED(hResult))
		{
			OnErrorMsg(hResult);
		}
		

		LeaveCriticalSection( &m_csModifyPeer );
		
		return S_OK;
	}
	
	return S_FALSE;
}

HRESULT CNeuzPeerClasses::SendPacketAll(LPCTSTR p_Data, LONG p_SizeOfData)
{
	DPNHANDLE			hAsync;
	DPN_BUFFER_DESC		bufferDesc;
	
	if ( p_Data && p_SizeOfData )
	{
		EnterCriticalSection( &m_csModifyPeer );

		bufferDesc.pBufferData		= (LPBYTE)p_Data;
		bufferDesc.dwBufferSize		= p_SizeOfData;
		
		HRESULT hResult = m_pDP->SendTo( DPNID_ALL_PLAYERS_GROUP, &bufferDesc, 1, 0, NULL, &hAsync, 0 );
		if (FAILED(hResult))
		{
			OnErrorMsg(hResult);
		}

		LeaveCriticalSection( &m_csModifyPeer );

		return S_OK;
	}
	
	return S_FALSE;
}

HRESULT CNeuzPeerClasses::OnJoin()
{
	HRESULT					hReturn = S_OK;
	WCHAR					wszHostName[256];
	WCHAR					wszPeerName[256];
	DWORD					dwPort;
	DWORD					dwLength = 256;
	DPN_APPLICATION_DESC	dpnAppDesc;
	DPN_PLAYER_INFO			dpPlayerInfo;


	DXUtil_ConvertGenericStringToWideCb( wszPeerName, m_Name, 32 );

	ZeroMemory( &dpPlayerInfo, sizeof(DPN_PLAYER_INFO) );
	dpPlayerInfo.dwSize			= sizeof(DPN_PLAYER_INFO);
	dpPlayerInfo.dwInfoFlags	= DPNINFO_NAME;
	dpPlayerInfo.pwszName		= wszPeerName;

	// Make this a synchronous call
	if( FAILED( hReturn = m_pDP->SetPeerInfo( &dpPlayerInfo, NULL, NULL, DPNSETPEERINFO_SYNC ) ) ) 
	{
		MessageBox( m_hWnd, "Failed to SetPeerInfo()", "DirectPlay Error", MB_ICONERROR );

		OnErrorMsg(hReturn);
		return -1;
	}

	// Prepare the application description
	ZeroMemory( &dpnAppDesc, sizeof( DPN_APPLICATION_DESC ) );
	dpnAppDesc.dwSize			= sizeof( DPN_APPLICATION_DESC );
	dpnAppDesc.guidApplication	= g_Guid;

	// Convert the IP to a wide string
	DXUtil_ConvertGenericStringToWideCb( wszHostName, m_HostAddress, 32 );
	dwPort						= m_Port;


	// Add host name to address
	hReturn = m_pHostAddress->AddComponent(DPNA_KEY_HOSTNAME,wszHostName,(wcslen(wszHostName)+1)*sizeof(WCHAR),DPNA_DATATYPE_STRING);
	if( hReturn != S_OK ) 
	{
		MessageBox( m_hWnd, "Failed to AddComponent()", "hrJoinGame()", MB_ICONERROR );

		OnErrorMsg(hReturn);
		return -1;
	}
	// Add port number to address
	hReturn = m_pHostAddress->AddComponent(DPNA_KEY_PORT,&dwPort,sizeof(DWORD),DPNA_DATATYPE_DWORD);
	if( hReturn != S_OK ) 
	{
		MessageBox( m_hWnd, "Failed to AddComponent()", "hrJoinGame()", MB_ICONERROR );

		OnErrorMsg(hReturn);
		return -1;
	}

	// Connect to the session
	hReturn = m_pDP->Connect(	&dpnAppDesc,
								m_pHostAddress,    
								m_pDeviceAddress,
								NULL,
								NULL,
								NULL,	
								0,
								NULL,
								NULL, 
								&m_hConnectAsyncOp,
								NULL); // flags

	if( hReturn != E_PENDING && FAILED(hReturn) )
	{
		// Connection Successful. The application will receive a DPN_MSGID_CONNECT_COMPLETE message containing the success code and the IDirectPlay8Client::Connect method will return with DPN_OK.
		// Connection fails because the host rejects the connection. 
		// The application will receive a DPN_MSGID_CONNECT_COMPLETE message containing the DPNERR_HOSTREJECTEDCONNECTION failure code. 
		// The IDirectPlay8Client::Connect method will also return with the error code DPNERR_HOSTREJECTEDCONNECTION. 
		// The DPN_MSGID_CONNECT_COMPLETE message provides an opportunity for the client application to inspect any data the host returns with the rejection.
		// Connection fails for any other reason. 
		// The application will not receive a DPN_MSGID_CONNECT_COMPLETE message, and the IDirectPlay8Client::Connect method will return with the appropriate error code.

		OnErrorMsg(hReturn);

		return -1;
	}

	return hReturn;
}

HRESULT CNeuzPeerClasses::OnHost()
{
	HRESULT					hReturn;
	WCHAR					wszPeerName[256];
	WCHAR					wszSessionName[256];
	DPN_APPLICATION_DESC	dnAppDesc;
	DWORD					dwLength = 256;
	DPN_PLAYER_INFO			dpPlayerInfo;
	DWORD					dwPort = PEER_PORT;

	DXUtil_ConvertGenericStringToWideCb( wszPeerName, m_Name, 32 );

	TRACE (_bstr_t(wszPeerName));
	TRACE ("\n");

	ZeroMemory( &dpPlayerInfo, sizeof(DPN_PLAYER_INFO) );
	dpPlayerInfo.dwSize			= sizeof(DPN_PLAYER_INFO);
	dpPlayerInfo.dwInfoFlags	= DPNINFO_NAME;
	dpPlayerInfo.pwszName		= wszPeerName;

	// Make this a synchronous call
	if( FAILED( hReturn = m_pDP->SetPeerInfo( &dpPlayerInfo, NULL, NULL, DPNSETPEERINFO_SYNC ) ) ) 
	{
		MessageBox( m_hWnd, "Failed to SetPeerInfo()", "DirectPlay Error", MB_ICONERROR );

		OnErrorMsg(hReturn);
		return -1;
	}

	DXUtil_ConvertGenericStringToWideCb( wszSessionName, m_Session, 32 );

	ZeroMemory( &dnAppDesc, sizeof(DPN_APPLICATION_DESC) );
	dnAppDesc.dwSize			= sizeof(DPN_APPLICATION_DESC);
	dnAppDesc.guidApplication	= g_Guid;
	dnAppDesc.pwszSessionName	= wszSessionName;
	dnAppDesc.dwMaxPlayers		= MAX_PLAYERS;
	dnAppDesc.dwFlags			= DPNSESSION_MIGRATE_HOST;

	dwPort = PEER_PORT;

	// Add port number to address
	hReturn = m_pDeviceAddress->AddComponent(DPNA_KEY_PORT,&dwPort,sizeof(DWORD),DPNA_DATATYPE_DWORD);
	if( hReturn != S_OK ) 
	{
		MessageBox( m_hWnd, "Failed to AddComponent()", "hrHostGame()", MB_ICONERROR );

		OnErrorMsg(hReturn);
		return -1;
	}
	
	m_bHost = TRUE;

	// Host the game
	hReturn = m_pDP->Host(	&dnAppDesc, &m_pDeviceAddress, 1, NULL, NULL, NULL, NULL );
	if( FAILED( hReturn ) ) 
	{
		OnErrorMsg(hReturn);

		return -1;
	}
	
	return hReturn;
}

PVOID CNeuzPeerClasses::GetPlayerInfo()
{
	return NULL;
}

DWORD CNeuzPeerClasses::GetPlayerInfoSize()
{
	return 0;
}


