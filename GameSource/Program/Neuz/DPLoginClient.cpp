#include "StdAfx.h"
#include <memory>
#include <vector>
#include <float.h>
#include "defineText.h"
#include "AppDefine.h"
#include "DPCertified.h"
#include "dpclient.h"
#include "DPLoginClient.h"
#ifdef __CSAUTH2
#include "NPGameLib3.h"
//#include "ggsrv.h"
extern	CNPGameLib	npgl;
#endif	// __CSAUTH2

extern	CDPClient	g_DPlay;
 
CDPLoginClient::CDPLoginClient()
{
	m_timer.Set( SEC( 10 ) );
	m_fConn	= FALSE;
	m_nSlot		= -1;

	m_bShowDisconnectMsg = TRUE;

	BEGIN_MSG;
	ON_MSG( PACKETTYPE_ERROR, &CDPLoginClient::OnError );
	ON_MSG( PACKETTYPE_PLAYER_LIST, &CDPLoginClient::OnPlayerList );
//	ON_MSG( PACKETTYPE_DISCONN_CERTIFIER, &CDPLoginClient::OnDisconnectCertifier );
	ON_MSG( PACKETTYPE_CACHE_ADDR, &CDPLoginClient::OnCacheAddr );
#ifdef __J1121
	ON_MSG( PACKETTYPE_QUERYTICKCOUNT, &CDPLoginClient::OnQueryTickCount );
#endif	// __J1121
	ON_MSG( PACKETTYPE_PRE_JOIN, &CDPLoginClient::OnPreJoin );
	ON_MSG( PACKETTYPE_ONE_HOUR_NOTIFY, &CDPLoginClient::OnOneHourNotify );
	
#ifdef __S1011_PING
	ON_MSG( PACKETTYPE_PING, &CDPLoginClient::OnPing );
#endif // __S1011_PING
#ifdef __CSAUTH2
	ON_MSG( PACKETTYPE_AUTHQUERY, &CDPLoginClient::OnAuthQuery );
#endif	// __CSAUTH2
	
}

CDPLoginClient::~CDPLoginClient()
{

}

void CDPLoginClient::SysMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	switch( lpMsg->dwType )
	{
		case DPSYS_CREATEPLAYERORGROUP:
			{
				m_fConn		= TRUE;
				break;
			}
		case DPSYS_DESTROYPLAYERORGROUP:
			{
				m_fConn		= FALSE;
				g_DPlay.DeleteDPObject();

				if( m_bShowDisconnectMsg )
					g_WndMng.OpenMessageBoxUpper( prj.GetText(TID_DIAG_0023), MB_OK, TRUE );	//서버로부터 접속이 해제되었습니다.		  
				m_bShowDisconnectMsg = TRUE;
				break;
			}
		case DPSYS_SESSIONLOST:
			{
				break;
			}
	}
}

void CDPLoginClient::UserMessageHandler( LPDPMSG_GENERIC lpMsg, DWORD dwMsgSize, DPID idFrom )
{
	CAr ar( (LPBYTE)lpMsg, dwMsgSize );
	GETTYPE( ar );
	void ( theClass::*pfn )( theParameters )	=	GetHandler( dw );
	
	if( pfn ) {
		( this->*( pfn ) )( ar );
	}
	else {
		/*
		switch( dw ) {
			default:
				TRACE( "Handler not found(%08x)\n", dw );
				break;
		}
		*/
	}
}
/*
void CDPLoginClient::SendLogin( LPCSTR lpszAccount, LPCSTR lpszPassword )
{
	strcpy( g_Neuz.m_szAccount, lpszAccount );
	strcpy( g_Neuz.m_szPassword, lpszPassword );
	_strlwr( g_Neuz.m_szAccount );
	
	BEFORESENDSOLE( ar, PACKETTYPE_LOGIN, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
	ar.WriteString( lpszPassword );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::SendRegistration( LPCSTR lpszAccount, LPCSTR lpszPassword )
{
	BEFORESENDSOLE( ar, PACKETTYPE_REGISTER_ACCOUNT, DPID_UNKNOWN );
	ar.WriteString( lpszAccount );
	ar.WriteString( lpszPassword );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::SendSelectServer( BYTE nItem )
{
	BEFORESENDSOLE( ar, PACKETTYPE_SEL_SERVER, DPID_UNKNOWN );
	ar.WriteString( g_Neuz.m_szAccount );
	ar.WriteString( g_Neuz.m_szPassword );
	ar << nItem;
	SEND( ar, this, DPID_SERVERPLAYER );
}
*/

#ifdef __J1121
void CDPLoginClient::QueryTickCount( void )
{
	BEFORESENDSOLE( ar, PACKETTYPE_QUERYTICKCOUNT, DPID_UNKNOWN );
	ar << (DWORD)timeGetTime();
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::OnQueryTickCount( CAr & ar )
{
	DWORD dwTime;
	__int64 nTickCount;
	ar >> dwTime >> nTickCount;

	dwTime	= timeGetTime() - dwTime;
	nTickCount	+= ( dwTime * 5000 );	// ( dwTime / 2 ) * 10000

	g_TickCount.Start( nTickCount );

	TRACE( "OnQueryTickCount, %d\n", dwTime );
}
#endif	// __J1121

void CDPLoginClient::SendGetPlayerList( DWORD dwID, LPCSTR lpszAccount, LPCSTR lpszpw )
{
	BEFORESENDSOLE( ar, PACKETTYPE_GETPLAYERLIST, DPID_UNKNOWN );
	ar.WriteString( MSG_VER );
	ar << g_Neuz.m_dwAuthKey;
	ar.WriteString( lpszAccount );
	ar.WriteString( lpszpw );
	ar << dwID;
	SEND( ar, this, DPID_SERVERPLAYER );
	

	TRACE( "MSG_VER : %s\n", MSG_VER );
}
void CDPLoginClient::SendCreatePlayer(BYTE nSlot, LPCSTR lpszPlayer/*, LPDWORD adwEquipment*/, BYTE nFace, BYTE nCostume, BYTE nSkinSet, BYTE nHairMesh, DWORD dwHairColor, BYTE nSex, BYTE nJob, BYTE nHeadMesh )
{
	BEFORESENDSOLE( ar, PACKETTYPE_CREATE_PLAYER, DPID_UNKNOWN );
	ar.WriteString( g_Neuz.m_szAccount );
	ar.WriteString( g_Neuz.m_szPassword );
	ar << nSlot;

	if( strlen( lpszPlayer ) > 16 )
		Error( "CDPLoginClient::SendCreatePlayer에서 이상 캐릭터 명 E: %s", lpszPlayer );
	ar.WriteString( lpszPlayer );
	if( strlen( lpszPlayer ) > 16 )
		Error( "CDPLoginClient::SendCreatePlayer에서 이상 캐릭터 명 F: %s", lpszPlayer );
	
	//	ar.Write( adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );

	ar << nFace << nCostume << nSkinSet << nHairMesh;
	ar << dwHairColor;
	ar << nSex << nJob << nHeadMesh;
	ar << g_Neuz.m_dwAuthKey;
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::SendDeletePlayer( BYTE nSlot, LPCTSTR szNo )
{
	BEFORESENDSOLE( ar, PACKETTYPE_DEL_PLAYER, DPID_UNKNOWN );

	ar.WriteString( g_Neuz.m_szAccount );
	ar.WriteString( g_Neuz.m_szPassword );
	
#ifdef __CRYPTPW
	char out[MAX_PASSWORD]	= { 0, };

#	if __CURRENT_LANG == LANG_JAP
	char in[MAX_PASSWORD+11] = { 0, };
	strcpy( in, "chanho_park" );

	strcat( in, szNo );
	CDPCertified::md5( out, in );
	ar.WriteString( out );

#	elif __CURRENT_LANG == LANG_CHI || __CURRENT_LANG == LANG_TWN	// __CURRENT_LANG
	ar.WriteString( szNo );
#	endif	// __CURRENT_LANG

#else	// __CRYPTPW
	ar.WriteString( szNo );
#endif	// __CRYPTPW

//	ar << nSlot;
	ar << g_Neuz.m_apPlayer[nSlot]->m_idPlayer;
	ar << g_Neuz.m_dwAuthKey;

	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::SendPreJoin( const TCHAR* lpszAccount, u_long idPlayer, const TCHAR* lpszPlayer, int nSlot )
{
	m_nSlot		= nSlot;
	BEFORESENDSOLE( ar, PACKETTYPE_PRE_JOIN, DPID_UNKNOWN );
//	ar << g_Neuz.m_dwAuthKey;
	ar.WriteString( lpszAccount );
	ar << idPlayer;
	ar.WriteString( lpszPlayer );
	SEND( ar, this, DPID_SERVERPLAYER );
}

void CDPLoginClient::OnPreJoin( CAr & ar )
{
	ConnectLog( "OnPreJoin" );
#ifdef __MSVR
	// ata2k - (1)시간 해제
#ifdef __LOGIN_DISCONNECT
	g_Neuz.m_dwTimeOutDis = 0xffffffff;
#endif
	
	g_DPlay.SendJoin( (BYTE)m_nSlot, g_Neuz.m_adwWorldID[m_nSlot], g_Neuz.m_apPlayer[m_nSlot], &g_Neuz.m_Messenger[m_nSlot], g_Neuz.m_uIdofMulti );	// Open world here.
	// ata2k - (2)시간 저장
#ifdef __LOGIN_DISCONNECT
	g_Neuz.m_dwTimeOutDis = GetTickCount() + SEC( 15 );
#endif
	

#endif	// __MSVR
}

void CDPLoginClient::OnOneHourNotify( CAr & ar )
{
	g_WndMng.OpenMessageBox( prj.GetText(TID_DIAG_EXPIRYTIME) );
}

#ifdef __S1011_PING
void CDPLoginClient::OnPing( CAr & ar )
{
	DWORD dwPingTime;
	ar >> dwPingTime;
	g_Neuz.m_dwPingTime = GetCurrentTime() - dwPingTime;
	g_Neuz.m_nPingCount = 0;
}
#endif // __S1011_PING

void CDPLoginClient::OnError( CAr & ar )
{
	LONG lError;

	ar >> lError;
	switch( lError )
	{
		case ERROR_INVALID_SERVICE_PLAYER:
		case ERROR_ILLEGAL_ACCESS:
			break;
		case ERROR_DUPLICATE_ACCOUNT:
			{
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0042) ) );
//				g_WndMng.OpenMessageBox( _T( "접속중인 계정입니다." ) );
				break;
			}
		case ERROR_USER_EXISTS:
			{
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0034) ) );
//				g_WndMng.OpenMessageBox( _T( "이미 사용중인 캐릭터 이름입니다" ) );
				CWndCreateChar* pWnd = (CWndCreateChar*)g_WndMng.GetWndBase( APP_CREATE_CHAR );
				if( pWnd )
				{
					pWnd->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
					pWnd->GetDlgItem( WIDC_CANCEL )->EnableWindow( TRUE );
				}
				break;
			}
		case ERROR_DUPLICATE_SLOT:
			{
				CWndBase* pWndBase	= g_WndMng.GetWndBase( APP_CREATE_CHAR );
				if( pWndBase )
					( (CWndCreateChar*)pWndBase )->Destroy();
				g_WndMng.ObjectExecutor( SHORTCUT_APPLET, APP_SELECT_CHAR );
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0018) ) );
//				g_WndMng.OpenMessageBox( _T( "사용중인 슬롯 입니다." ) );
				break;
			}
		case ERROR_ILLEGAL_VER:
			{
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0035) ) );
//				g_WndMng.OpenMessageBox( _T( "이전 버전의 클라이언트입니다" ) );
				break;
			}
		case ERROR_INVALID_NAME_CHARACTER:
			{
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0020) ) );
//				g_WndMng.OpenMessageBox( _T( "사용할수 없는 이름입니다" ) );
				CWndCreateChar* pWnd = (CWndCreateChar*)g_WndMng.GetWndBase( APP_CREATE_CHAR );
				if( pWnd )
					pWnd->GetDlgItem( WIDC_OK )->EnableWindow( TRUE );
				break;
			}
		case ERROR_NO_SUCH_GROUP:
			{
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DIAG_0039) ) );
//				g_WndMng.OpenMessageBox( _T( "잘못입력하였습니다. 다시 입력하여 주십시요" ) );
				CWndDeleteChar* pWnd = (CWndDeleteChar*)g_WndMng.GetWndBase( APP_DELETE_CHAR );
				if( pWnd )
				{
					CWndEdit* pWndEdit = (CWndEdit*)pWnd->GetDlgItem( WIDC_EDIT1 );
					pWndEdit->SetString( "" );
					CWndButton* pWndButton = (CWndButton*)pWnd->GetDlgItem( WIDC_OK );
					pWndButton->EnableWindow( TRUE );
					pWndButton	= (CWndButton*)pWnd->GetDlgItem( WIDC_CANCEL );
					pWndButton->EnableWindow( TRUE );	
				}
				break;
			}
#ifdef __GUILD0712
		case ERROR_WARTIME:
			{
//				g_WndMng.OpenMessageBox( _T( prj.GetText() ) );
				CWndDeleteChar* pWnd = (CWndDeleteChar*)g_WndMng.GetWndBase( APP_DELETE_CHAR );
				if( pWnd )
				{
					CWndEdit* pWndEdit = (CWndEdit*)pWnd->GetDlgItem( WIDC_EDIT1 );
					pWndEdit->SetString( "" );
					CWndButton* pWndButton = (CWndButton*)pWnd->GetDlgItem( WIDC_OK );
					pWndButton->EnableWindow( TRUE );
					pWndButton	= (CWndButton*)pWnd->GetDlgItem( WIDC_CANCEL );
					pWndButton->EnableWindow( TRUE );	
				}
				break;
			}
#endif	// __GUILD0712
#ifdef __S0114_RELOADPRO
		case ERROR_FLYFF_DB_JOB_ING:	// 133L
			{
				m_bShowDisconnectMsg = FALSE;       // 서버로 부터 접속이 종료되었습니다를 표시하지 않음 
				g_WndMng.OpenMessageBox( _T( prj.GetText(TID_DB_INSPECTION) ) );
				break;
			}
#endif // __S0114_RELOADPRO
		case ERROR_BILLING_TIME_OVER:			// 플레이 도중 사용기간 만료
			m_bShowDisconnectMsg = FALSE;       // 서버로 부터 접속이 종료되었습니다를 표시하지 않음 
			g_WndMng.OpenMessageBoxUpper( prj.GetText(TID_DIAG_PLAYNOCHARGING), MB_OK, TRUE );  // TRUE - 메세지 표시후 로그인화면으로 
			break;
	}
}

void CDPLoginClient::OnPlayerList( CAr & ar )
{
    const int slotCount = sizeof(g_Neuz.m_apPlayer) / sizeof(g_Neuz.m_apPlayer[0]);
    DWORD authKey = 0;
    int countPlayer = 0;
    ar >> authKey >> countPlayer;
    if( ar.IsOverrun() || authKey != g_Neuz.m_dwAuthKey || countPlayer < 0 || countPlayer > slotCount )
    { ar.OnOverrun(NULL, 0); return; }
    std::vector<std::unique_ptr<CMover> > players(slotCount);
    std::vector<int> blocked(slotCount, 2);
    std::vector<DWORD> worlds(slotCount, 0);
    std::unique_ptr<CMessenger[]> messengers(new CMessenger[slotCount]);
    std::vector<BOOL> used(slotCount, FALSE), messengerUsed(slotCount, FALSE);
    CObj::SetMethod(METHOD_NONE);
    for( int i = 0; i < countPlayer; ++i )
    {
        int slot = -1;
        DWORD index = 0;
        ar >> slot;
        if( ar.IsOverrun() || slot < 0 || slot >= slotCount || used[slot] )
        { ar.OnOverrun(NULL, 0); return; }
        used[slot] = TRUE;
        ar >> blocked[slot] >> worlds[slot] >> index;
        if( ar.IsOverrun() ) return;
        if( !prj.GetMoverProp(index) ) { ar.OnOverrun(NULL, 0); return; }
        players[slot].reset((CMover*)NewObj(OT_MOVER, index));
        CMover* player = players[slot].get();
        if( !player ) { ar.OnOverrun(NULL, 0); return; }
        player->m_bPlayer = TRUE;
        player->InitProp();
        char name[MAX_PLAYER];
        if( !ar.ReadString(name) ) return;
        player->SetName(name);
        D3DXVECTOR3 position;
        ar >> position;
        if( ar.IsOverrun() || !_finite(position.x) || !_finite(position.y) || !_finite(position.z) )
        { ar.OnOverrun(NULL, 0); return; }
        player->SetPos(position);
        ar >> player->m_idPlayer >> player->m_idparty;
#ifdef __NEWGUILD
        ar >> player->m_idGuild;
#ifdef __GUILDWAR
        ar >> player->m_idWar;
#endif
#endif
        ar >> player->m_dwSkinSet >> player->m_dwHairMesh >> player->m_dwHairColor >> player->m_dwHeadMesh;
        BYTE sex = 0;
        ar >> sex >> player->m_nJob >> player->m_nLevel;
        if( ar.IsOverrun() || sex > 1 || player->m_nJob < 0 || player->m_nJob >= MAX_JOB )
        { ar.OnOverrun(NULL, 0); return; }
        player->SetSex(sex);
        ar >> player->m_aJobLv[player->m_nJob];
        ar >> player->m_nStr >> player->m_nSta >> player->m_nDex >> player->m_nInt;
        player->SetHairColor(player->m_dwHairColor);
#ifdef __NPP_050308
        ar >> player->m_nSlaughter;
#else
        BOOL messenger = FALSE;
        ar >> messenger;
#endif
        int equipmentCount = 0;
        ar >> equipmentCount;
        const int partCount = sizeof(player->m_adwEquipment) / sizeof(player->m_adwEquipment[0]);
        if( ar.IsOverrun() || equipmentCount < 0 || equipmentCount > partCount
            || (u_int)equipmentCount > ar.GetRemaining() / sizeof(DWORD) )
        { ar.OnOverrun(NULL, 0); return; }
        for( int j = 0; j < equipmentCount; ++j )
        {
            DWORD id = 0;
            ar >> id;
            ItemProp* prop = prj.GetItemProp(id);
            if( ar.IsOverrun() || !prop || prop->dwParts >= (DWORD)partCount )
            { ar.OnOverrun(NULL, 0); return; }
            int part = (int)prop->dwParts;
#ifdef __11_MONTH_JOB_PRO
            if( part == PARTS_RWEAPON && player->m_adwEquipment[part] != NULL_ID )
                player->m_adwEquipment[PARTS_LWEAPON] = player->m_adwEquipment[part];
#endif
            player->m_adwEquipment[part] = id;
        }
    }
    int messengerCount = 0;
    ar >> messengerCount;
    if( ar.IsOverrun() || messengerCount < 0 || messengerCount > slotCount )
    { ar.OnOverrun(NULL, 0); return; }
    for( int i = 0; i < messengerCount; ++i )
    {
        BYTE slot = 0;
        ar >> slot;
        if( ar.IsOverrun() || slot >= slotCount || messengerUsed[slot] )
        { ar.OnOverrun(NULL, 0); return; }
        messengerUsed[slot] = TRUE;
        messengers[slot].Serialize(ar);
        if( ar.IsOverrun() ) return;
    }
    // Commit only once the complete list and nested records are valid.
    for( int i = 0; i < slotCount; ++i )
    {
        SAFE_DELETE(g_Neuz.m_apPlayer[i]);
        g_Neuz.m_apPlayer[i] = players[i].release();
        g_Neuz.m_nCharacterBlock[i] = blocked[i];
        g_Neuz.m_adwWorldID[i] = worlds[i];
        g_Neuz.m_Messenger[i].m_aFriend.swap(messengers[i].m_aFriend);
        g_Neuz.m_Messenger[i].m_adifferntFriend.swap(messengers[i].m_adifferntFriend);
        g_Neuz.m_Messenger[i].m_dwMyState = messengers[i].m_dwMyState;
    }
    g_Neuz.m_dwTimeOutDis = 0xffffffff;
    CWndBase* window = g_WndMng.GetWndBase(APP_SELECT_SERVER);
    if( window ) ((CWndSelectServer*)window)->Connected();
    window = g_WndMng.GetWndBase(APP_CREATE_CHAR);
    if( window )
    {
        ((CWndCreateChar*)window)->Destroy();
        g_WndMng.ObjectExecutor(SHORTCUT_APPLET, APP_SELECT_CHAR);
    }
    window = g_WndMng.GetWndBase(APP_DELETE_CHAR);
    if( window ) ((CWndDeleteChar*)window)->Destroy();
    CWndSelectChar* select = (CWndSelectChar*)g_WndMng.GetWndBase(APP_SELECT_CHAR);
    if( select )
    {
        select->DeleteCharacter();
        select->UpdateCharacter();
        if( select->m_nSelectCharacter < 0 || select->m_nSelectCharacter >= slotCount )
            select->m_nSelectCharacter = 0;
        if( g_Neuz.m_nCharacterBlock[select->m_nSelectCharacter] == 0 )
            for( int i = 0; i < slotCount; ++i )
                if( g_Neuz.m_nCharacterBlock[i] == 1 ) { select->m_nSelectCharacter = i; break; }
        select->SelectCharacter(select->m_nSelectCharacter);
    }
}

#ifdef __CSAUTH2
void CDPLoginClient::OnAuthQuery( CAr & ar )
{
	static	GG_AUTH_DATA	s_AuthData;
	ar.Read( (void*)&s_AuthData, sizeof(GG_AUTH_DATA) );
	if( ar.IsOverrun() ) return;
//	npgl.Auth2( (LPDWORD)&s_AuthData );		// 게임가드로 전달
	npgl.Auth2( &s_AuthData );
}
#endif	// __CSAUTH2

/*
void CDPLoginClient::OnDisconnectCertifier( CAr & ar )
	{	Destroy( TRUE );	}
*/
void CDPLoginClient::OnCacheAddr( CAr & ar )
	{	ar.ReadString( g_Neuz.m_lpCacheAddr );	}

CDPLoginClient	g_dpLoginClient;