// Anti-cheat phase 2, client side: connects FlyffAntiCheat::ClientIntegrity
// (AntiCheatClient.cpp, no game headers) to the game connection.
//
//   server -> client  SNAPSHOTTYPE_ANTICHEAT  sub 1: WORD version, 32-byte session key
//                                             sub 2: DWORD seq, 16-byte nonce
//   client -> server  PACKETTYPE_ANTICHEAT_REPORT  (fields in AntiCheatProtocol.h order) + 32-byte MAC
//
// The only shared-file hook is one `case SNAPSHOTTYPE_ANTICHEAT:` line in
// CDPClient::OnSnapshot. Hashing starts on a background thread when the server
// first sends a session key, so clients on servers with Heartbeat=0 never read
// their data files for this.
#include "stdafx.h"
#include "DPClient.h"
#include "MsgHdr.h"
#include "AntiCheatClient.h"
#include "AntiCheatClientGlue.h"

extern CDPClient g_DPlay;

namespace {

FlyffAntiCheat::ClientIntegrity& Integrity()
{
    static FlyffAntiCheat::ClientIntegrity integrity;
    return integrity;
}

bool g_started = false;

void SendReport( const FlyffAntiCheat::Report& r, const uint8_t mac[FlyffAntiCheat::kMacBytes] )
{
    using namespace FlyffAntiCheat;
    BEFORESENDSOLE( ar, PACKETTYPE_ANTICHEAT_REPORT, DPID_UNKNOWN );
    ar << (WORD)r.version << (DWORD)r.seq;
    ar.Write( r.exeHash, kHashBytes );
    ar.Write( r.dataHash, kHashBytes );
    ar << (DWORD)r.tickMs << (DWORD)r.perfMs << (BYTE)r.debugger << (WORD)r.foreignModules;
    const size_t n = r.foreignNames.size() < kMaxForeignNames ? r.foreignNames.size() : kMaxForeignNames;
    ar << (BYTE)n;
    for( size_t i = 0; i < n; ++i )
    {
        const std::string& s = r.foreignNames[i];
        const BYTE len = (BYTE)( s.size() < kMaxNameChars ? s.size() : kMaxNameChars );
        ar << len;
        ar.Write( s.data(), len );
    }
    ar.Write( mac, kMacBytes );
    SEND( ar, &g_DPlay, DPID_SERVERPLAYER );
}

} // namespace

void AntiCheatClient_OnSnapshot( CAr& ar )
{
    using namespace FlyffAntiCheat;
    BYTE sub = 0;
    ar >> sub;
    if( sub == 1 )
    {
        WORD version = 0;
        uint8_t key[kKeyBytes];
        ar >> version;
        ar.Read( key, kKeyBytes );
        if( !ar.IsOverrun() )
        {
            if( !g_started ) { Integrity().Start(); g_started = true; }
            Integrity().OnSessionKey( key );
        }
        SecureZeroMemory( key, sizeof(key) );
    }
    else if( sub == 2 )
    {
        Challenge c;
        DWORD seq = 0;
        ar >> seq;
        ar.Read( c.nonce, kNonceBytes );
        if( ar.IsOverrun() ) return;
        c.seq = seq;
        Report r;
        uint8_t mac[kMacBytes];
        if( Integrity().Answer( c, &r, mac ) ) SendReport( r, mac );
    }
    else
    {
        ar.OnOverrun( NULL, 0 );                    // unknown sub-type: stop parsing this snapshot
    }
}
