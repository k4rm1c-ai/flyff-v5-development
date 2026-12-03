// NeuzPeerClasses.h: interface for the CNeuzPeerClasses class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_NEUZPEERCLASSES_H__4DC348A7_8F33_4265_8DFD_1C43E2A63DE2__INCLUDED_)
#define AFX_NEUZPEERCLASSES_H__4DC348A7_8F33_4265_8DFD_1C43E2A63DE2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


//*****************************************************************************
//*                                                                           *
//*                                                                           *
//*      Hwang ChiHwan's network Classes based on DX version 9.0              *
//*             DirectX P2P wrapper Classes header file                       *
//*                                                                           *
//*                                                                           *
//*    neuzpeerclasses.h: Interface for the p2p class.                        *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  This Program is programmed by Hwang ChiHwan. (C)sai79	                  *
//*  Tab Size of this text is 4. It is edited with Visual C++ 6.0 Enviroment  *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*****************************************************************************








//*****************************************************************************
//*                                                                           *
//*                               Include                                     *
//*                                                                           *
//*  Include for Global use of Application                                    *
//*                                                                           *
//*****************************************************************************
#include <windows.h>
#include <basetsd.h>
#include <dxerr9.h>
#include <dplay8.h>
#include <dpaddr.h>
#include "mmsystem.h"
#include "DXUtil.h"
#include "comdef.h"
#include "Afxtempl.h"
#include <map>



namespace sai79
{

//*****************************************************************************
//*                                                                           *
//*                               Definitions                                 *
//*                                                                           *
//*  Definition for Global use of Application                                 *
//*                                                                           *
//*****************************************************************************
#define PEER_PORT															8999
#define MAX_PLAYERS															16




class CPeer;
class CNeuzPeerClasses;


//-----------------------------------------------------------------------------
// CPeer Class
//-----------------------------------------------------------------------------
class CPeer
{
public:
	HRESULT						m_hrConnectComplete;
	CRITICAL_SECTION			m_csModifyPlayer;
	
	BOOL						m_bHost;
	
	BOOL						m_bActive;
	DPNID						m_dpnidPlayer;
	DPN_PLAYER_INFO*			m_pdpPlayerInfo;
	
	CString						m_Name;
	
	IDirectPlay8Peer*			m_pDP;
	CNeuzPeerClasses*			m_PeerRoot;
	
	BYTE						m_SerialNumber;
	
public:
	CPeer(CNeuzPeerClasses* p_NeuzPeerClasses=NULL);
	~CPeer();
	
	virtual HRESULT				OnCreate(PDPNMSG_CREATE_PLAYER p_Message);
	virtual HRESULT				OnDestroy(PDPNMSG_DESTROY_PLAYER p_Message);
	virtual HRESULT				OnHostMigrate(PDPNMSG_HOST_MIGRATE p_Message);
	
	virtual VOID				OnNormalDestroy()								{	;}
	virtual VOID 				OnHostOutDestroy()								{	;}
	virtual VOID 				OnSessionTerminated()							{	;}
	virtual VOID 				ConnectLostDestroy()							{	;}
	virtual VOID				OnSendMsg(LPCTSTR p_Data)						{	;}
	
	inline	VOID				Enable()										{	m_bActive = 1; }
	inline	VOID				Disable()										{	m_bActive = 0; }
	inline	BOOL				IsHost()										{	return m_bHost; }
	inline	VOID				SetHost()										{	m_bHost = !m_bHost; }

//	friend	VOID				OnErrorMsg(HRESULT p_Result);
};

//-----------------------------------------------------------------------------
// CNeuzPeerClasses Class
//-----------------------------------------------------------------------------
class CNeuzPeerClasses  
{
public:
	HWND							m_hWnd;
	
	CPeer*							m_Peer[MAX_PLAYERS];
	CPeer*							m_LocalPeer;
	CPeer*							m_HostPeer;
	
	//	DirectPlay Object
	IDirectPlay8Peer*				m_pDP;
	IDirectPlay8Address*			m_pDeviceAddress;
	IDirectPlay8Address*			m_pHostAddress;
	DPNHANDLE						m_hConnectAsyncOp;
	
	LONG							m_lNumberOfActivePlayers;
	
	CPtrList						m_AttachedPeer;
	CMapStringToPtr					m_HashPeer;
	CMapStringToPtr					m_HashName;
	
	CString							m_HostAddress;
	UINT							m_Port;
	CString							m_Name;
	CString							m_Session;
	BOOL							m_bHost;
	CString							m_Adapter;

	CRITICAL_SECTION				m_csModifyPeer;
	

public:
	CNeuzPeerClasses(HWND p_hWnd=NULL);
	virtual ~CNeuzPeerClasses();

	virtual CPeer*					AllocPeer();
			CPeer*					FindPeer(DWORD p_Key);
			CPeer*					FindPeer(LPCSTR p_Key);
			
			VOID 					Release();
			VOID					OnCreate();
			
			HRESULT					InitializeDirectPlay();
			
			VOID					DetachPeer(CPeer* p_Peer);
			VOID					AddPeer(CPeer* p_Peer);
	
	virtual HRESULT					OnJoin();
	virtual HRESULT					OnHost();
	
	virtual	VOID					OnCreatePlayer(PDPNMSG_CREATE_PLAYER p_Message);
	virtual VOID					OnDestroyPlayer(PDPNMSG_DESTROY_PLAYER p_Message);
	virtual VOID					OnHostMigrate(PDPNMSG_HOST_MIGRATE p_Messge);
	
	virtual VOID					Login2HostMessage(CPeer* p_Peer)										{	;}
	virtual VOID					OnTerminateSession(PDPNMSG_TERMINATE_SESSION p_Messge)					{	;}
	virtual	VOID					OnConnect(PDPNMSG_CONNECT_COMPLETE p_Message);//							{	;}
	virtual VOID					OnAddPlayerGroup(PDPNMSG_ADD_PLAYER_TO_GROUP p_Message)					{	;}
	virtual VOID					OnAsyncOpComplete(PDPNMSG_ASYNC_OP_COMPLETE p_Message)					{	;}
	virtual VOID					OnClientInfo(PDPNMSG_CLIENT_INFO p_Message)								{	;}
	virtual VOID					OnCreateGroup(PDPNMSG_CREATE_GROUP p_Message)							{	;}
	virtual VOID					OnDestroyGroup(PDPNMSG_DESTROY_GROUP p_Message)							{	;}
	virtual VOID					OnHostQuery(PDPNMSG_ENUM_HOSTS_QUERY p_Message)							{	;}
	virtual VOID					OnEnumHostsResponse(PDPNMSG_ENUM_HOSTS_RESPONSE p_Message)				{	;}
	virtual VOID					OnGroupInfo(PDPNMSG_GROUP_INFO p_Message)								{	;}
	virtual VOID					OnIndicateConnect(PDPNMSG_INDICATE_CONNECT p_Message)					{	;}
	virtual VOID					OnIndicateConnectAborted(PDPNMSG_INDICATED_CONNECT_ABORTED p_Message)	{	;}
	virtual VOID					OnPeerInfo(PDPNMSG_PEER_INFO p_Message)									{	;}
	virtual VOID					OnRemovePlayerFromGroup(PDPNMSG_REMOVE_PLAYER_FROM_GROUP p_Message)		{	;}
	virtual VOID					OnReturnBuffer(PDPNMSG_RETURN_BUFFER p_Message)							{	;}
	virtual VOID					OnSendComplete(PDPNMSG_SEND_COMPLETE p_Message)							{	;}
	virtual VOID					OnServerInfo(PDPNMSG_SERVER_INFO p_Message)								{	;}
	
	
	virtual VOID					OnReceive(PDPNMSG_RECEIVE p_Message);
//	virtual BOOL					Progress(LPCSHPACKETHEAD p_Head, LPSTR p_Data);
	virtual BOOL					Progress(LPCTSTR p_Data);
	
	static	HRESULT					MessageHandler(PVOID pvUserContext, DWORD dwMessageId, PVOID pMsgBuffer);
			
			HRESULT					SendPacketAll(LPCTSTR p_Data, LONG p_SizeOfData);
			HRESULT					SendPacket(INT p_SerialNumber, LPCTSTR p_Data, LONG p_SizeOfData);
			HRESULT					SendPacket(CPeer* p_Peer, LPCTSTR p_Data, LONG p_SizeOfData);
	
	virtual DWORD					GetPlayerInfoSize();
	virtual PVOID					GetPlayerInfo();


	friend	CPeer;

	static	CNeuzPeerClasses*		GetInstance()					{	static CNeuzPeerClasses sPeer; return &sPeer; }
			VOID					SetHWnd(HWND p_HWnd)			{	m_hWnd = p_HWnd; }

//	friend	VOID					OnErrorMsg(HRESULT p_Result);
};

}// namespace sai79

#endif // !defined(AFX_NEUZPEERCLASSES_H__4DC348A7_8F33_4265_8DFD_1C43E2A63DE2__INCLUDED_)





















