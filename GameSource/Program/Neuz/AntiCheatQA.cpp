// Anti-cheat QA tools: deliberately illegal client traffic, so every WorldServer
// anti-cheat check can be triggered on purpose in a controlled test.
//
// Built ONLY by Neuz.AntiCheatQA.vcxproj (defines __ANTICHEAT_QA, outputs
// Build\AntiCheatQA\Client\Neuz_ACQA.exe). The normal Neuz.vcxproj does not list
// this file, and no shared client file is changed: the tools install themselves
// from a static initializer below.
//
// Two locks, both required, checked on every key press:
//   1. AntiCheatQA.ini next to the exe with  [AntiCheatQA] Enabled=1
//   2. the client's server address is loopback (127.x.x.x / localhost)
//
// Keys (Ctrl+Alt+...), each logged to AntiCheatQA.log and shown in chat:
//   F5  Teleport      one position 200 units away            -> Teleport
//   F6  Speed hack    positions at 25 units/s for 3 seconds   -> SpeedHack
//   F7  Packet flood  400 angle packets at once               -> PacketFlood
//   F8  Attack speed  40 melee requests on the target at once -> AttackSpeed
//   F9  Attack range  one melee request on the target, sent from wherever
//                     the player stands (select a monster 20+ units away) -> AttackRange
#include "stdafx.h"

#ifdef __ANTICHEAT_QA

#include "DPClient.h"
#include <cstdio>
#include <cmath>

extern CDPClient g_DPlay;

namespace {

const char* const kIni = ".\\AntiCheatQA.ini";
const char* const kLog = ".\\AntiCheatQA.log";

HHOOK g_hook = NULL;
UINT_PTR g_timer = 0;
D3DXVECTOR3 g_speedBase;
float g_speedOffset = 0.0f;
DWORD g_speedStart = 0;

void Log( const char* fmt, ... )
{
    char msg[256];
    va_list ap; va_start( ap, fmt ); _vsnprintf_s( msg, sizeof(msg), _TRUNCATE, fmt, ap ); va_end( ap );
    FILE* f = NULL;
    if( fopen_s( &f, kLog, "a" ) == 0 && f )
    {
        SYSTEMTIME t; GetLocalTime( &t );
        CMover* p = CMover::GetActiveMover();
        fprintf( f, "%04d-%02d-%02d %02d:%02d:%02d player=%s %s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
                 p ? p->GetName() : "-", msg );
        fclose( f );
    }
    char chat[300];
    _snprintf_s( chat, sizeof(chat), _TRUNCATE, "[AntiCheat QA] %s", msg );
    g_WndMng.PutString( chat, NULL, 0xffffff00 );
}

bool Loopback()
{
    const char* a = g_Neuz.m_lpCertifierAddr;
    return a && ( strncmp( a, "127.", 4 ) == 0 || _stricmp( a, "localhost" ) == 0 );
}

bool Allowed()
{
    if( GetPrivateProfileIntA( "AntiCheatQA", "Enabled", 0, kIni ) != 1 ) return false;
    if( !Loopback() ) { Log( "refused: server address %s is not loopback", g_Neuz.m_lpCertifierAddr ); return false; }
    CMover* p = CMover::GetActiveMover();
    if( !p || !p->GetWorld() ) return false;
    return true;
}

// Reports `pos` to the server as the player's position, then puts the client
// back where it was (the client view does not move; the server sees the claim).
void SendPositionAt( const D3DXVECTOR3& pos )
{
    CMover* p = CMover::GetActiveMover();
    if( !p ) return;
    const D3DXVECTOR3 old = p->GetPos();
    p->SetPos( pos );
    g_DPlay.SendPlayerMoved();
    p->SetPos( old );
}

CMover* FocusMonster()
{
    CMover* p = CMover::GetActiveMover();
    CObj* o = p && p->GetWorld() ? p->GetWorld()->GetObjFocus() : NULL;
    return ( o && o->GetType() == OT_MOVER && o != p ) ? (CMover*)o : NULL;
}

void CALLBACK SpeedTick( HWND, UINT, UINT_PTR, DWORD )
{
    if( GetTickCount() - g_speedStart >= 3000 || !CMover::GetActiveMover() )
    {
        KillTimer( NULL, g_timer ); g_timer = 0;
        Log( "speed hack finished: %.0f units in 3 s", g_speedOffset );
        return;
    }
    g_speedOffset += 25.0f * 0.1f;
    D3DXVECTOR3 pos = g_speedBase; pos.x += g_speedOffset;
    SendPositionAt( pos );
}

void Run( WPARAM key )
{
    if( !Allowed() ) return;
    CMover* p = CMover::GetActiveMover();
    const D3DXVECTOR3 at = p->GetPos();
    switch( key )
    {
    case VK_F5:
    {
        D3DXVECTOR3 claim = at; claim.x += 200.0f;
        SendPositionAt( claim );
        Log( "teleport: claimed (%.0f,%.0f,%.0f), 200 units from (%.0f,%.0f,%.0f)", claim.x, claim.y, claim.z, at.x, at.y, at.z );
        break;
    }
    case VK_F6:
        if( g_timer ) return;
        g_speedBase = at; g_speedOffset = 0.0f; g_speedStart = GetTickCount();
        g_timer = SetTimer( NULL, 0, 100, SpeedTick );
        Log( "speed hack: 25 units/s for 3 s from (%.0f,%.0f,%.0f)", at.x, at.y, at.z );
        break;
    case VK_F7:
        for( int i = 0; i < 400; ++i ) g_DPlay.SendPlayerAngle();
        Log( "packet flood: 400 angle packets" );
        break;
    case VK_F8:
    case VK_F9:
    {
        CMover* m = FocusMonster();
        if( !m ) { Log( "select a monster first" ); return; }
        const D3DXVECTOR3 d = m->GetPos() - at;
        const float dist = sqrtf( d.x * d.x + d.y * d.y + d.z * d.z );
        const int n = key == VK_F8 ? 40 : 1;
        for( int i = 0; i < n; ++i ) g_DPlay.SendMeleeAttack( OBJMSG_ATK1, m->GetId(), 0, 0 );
        Log( key == VK_F8 ? "attack speed: %d melee requests on %s at %.1f units" : "attack range: %d melee request on %s at %.1f units",
             n, m->GetName(), dist );
        break;
    }
    }
}

LRESULT CALLBACK KeyHook( int code, WPARAM key, LPARAM info )
{
    const bool down = !( info & 0x80000000 ) && !( info & 0x40000000 );   // first press, not repeat or release
    if( code == HC_ACTION && down && key >= VK_F5 && key <= VK_F9 &&
        ( GetKeyState( VK_CONTROL ) & 0x8000 ) && ( GetKeyState( VK_MENU ) & 0x8000 ) )
    {
        Run( key );
        return 1;                                   // swallowed: the game never sees the key
    }
    return CallNextHookEx( g_hook, code, key, info );
}

struct Installer
{
    Installer() { g_hook = SetWindowsHookExA( WH_KEYBOARD, KeyHook, NULL, GetCurrentThreadId() ); }
    ~Installer() { if( g_hook ) UnhookWindowsHookEx( g_hook ); }
} g_installer;

} // namespace

#endif // __ANTICHEAT_QA
