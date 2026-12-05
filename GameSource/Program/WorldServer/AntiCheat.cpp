#include "stdafx.h"
#include "AntiCheat.h"
#include "AntiCheatEngine.h"
#include "user.h"
#include "dpsrvr.h"

extern CUserMng g_UserMng;
extern CDPSrvr  g_DPSrvr;

namespace
{
    const char* const kIniFile = ".\\AntiCheat.ini";
    const char* const kLogFile = ".\\AntiCheat.jsonl";
    const float kFramesPerSec = 60.0f;          // FRAME_PER_SEC in _Common/timer.h
    const DWORD kReloadCheckMs = 10000;

    FlyffAntiCheat::Engine g_engine;
    CRITICAL_SECTION g_cfgLock;
    volatile LONG g_initState = 0;              // 0 = not started, 1 = starting, 2 = ready
    DWORD g_lastReloadCheck = 0;
    FILETIME g_iniWriteTime = { 0, 0 };
    LONG g_mode = FlyffAntiCheat::MODE_LOG;
    char g_channel[32] = "";                    // FV5_ORIGINAL_CHANNEL (Iblis / Bubble / Shade); all channels share one log

    // Per-thread context for the reporter (the engine only knows player ids).
    struct ReportContext { const char* name; DWORD packetType; };
    thread_local ReportContext t_ctx = { "", 0 };
    thread_local bool t_snapBack = false;       // our own snap-back: re-baseline without a grace period

    float IniFloat( const char* key, float def )
    {
        char def_s[32], buf[64];
        _snprintf( def_s, sizeof(def_s), "%g", def );
        GetPrivateProfileStringA( "AntiCheat", key, def_s, buf, sizeof(buf), kIniFile );
        float v = (float)atof( buf );
        return ( v == v && v >= 0.0f ) ? v : def;
    }

    unsigned IniUInt( const char* key, unsigned def )
    {
        return (unsigned)GetPrivateProfileIntA( "AntiCheat", key, (int)def, kIniFile );
    }

    void LoadConfig()
    {
        using namespace FlyffAntiCheat;
        Config c;                                   // defaults
        c.mode = (int)IniUInt( "Mode", MODE_LOG );
        if( c.mode < MODE_OFF || c.mode > MODE_KICK ) c.mode = MODE_LOG;
        c.speedTolerance          = IniFloat( "SpeedTolerance", c.speedTolerance );
        c.minSpeedPerSec          = IniFloat( "MinSpeedPerSec", c.minSpeedPerSec );
        c.flySpeedCapPerSec       = IniFloat( "FlySpeedCapPerSec", c.flySpeedCapPerSec );
        c.burstSeconds            = IniFloat( "BurstSeconds", c.burstSeconds );
        c.burstDistance           = IniFloat( "BurstDistance", c.burstDistance );
        c.teleportDistance        = IniFloat( "TeleportDistance", c.teleportDistance );
        c.verticalSlack           = IniFloat( "VerticalSlack", c.verticalSlack );
        c.serverMoveGraceMs       = IniUInt( "ServerMoveGraceMs", c.serverMoveGraceMs );
        c.rememberScoreMs         = IniUInt( "RememberScoreSec", c.rememberScoreMs / 1000 ) * 1000;
        if( c.serverMoveGraceMs > 10000 ) c.serverMoveGraceMs = 10000;
        c.windowMs                = IniUInt( "WindowMs", c.windowMs );
        c.maxPacketsPerWindow     = IniUInt( "MaxPacketsPerWindow", c.maxPacketsPerWindow );
        c.maxMovePacketsPerWindow = IniUInt( "MaxMovePacketsPerWindow", c.maxMovePacketsPerWindow );
        c.maxAttacksPerWindow     = IniUInt( "MaxAttacksPerWindow", c.maxAttacksPerWindow );
        c.meleeRange              = IniFloat( "MeleeRange", c.meleeRange );
        c.rangedRange             = IniFloat( "RangedRange", c.rangedRange );
        c.weight[CHECK_SPEED]        = (int)IniUInt( "ScoreSpeed", c.weight[CHECK_SPEED] );
        c.weight[CHECK_TELEPORT]     = (int)IniUInt( "ScoreTeleport", c.weight[CHECK_TELEPORT] );
        c.weight[CHECK_PACKET_FLOOD] = (int)IniUInt( "ScorePacketFlood", c.weight[CHECK_PACKET_FLOOD] );
        c.weight[CHECK_ATTACK_RATE]  = (int)IniUInt( "ScoreAttackSpeed", c.weight[CHECK_ATTACK_RATE] );
        c.weight[CHECK_ATTACK_RANGE] = (int)IniUInt( "ScoreAttackRange", c.weight[CHECK_ATTACK_RANGE] );
        c.kickScore               = (int)IniUInt( "KickScore", c.kickScore );
        c.decayPerSec             = IniFloat( "DecayPerSec", c.decayPerSec );
        if( c.windowMs < 100 ) c.windowMs = 100;
        if( c.kickScore < 1 ) c.kickScore = 1;
        g_engine.SetConfig( c );
        InterlockedExchange( &g_mode, c.mode );
    }

    void JsonString( FILE* f, const char* s )
    {
        fputc( '"', f );
        for( ; s && *s; ++s )
        {
            const unsigned char ch = (unsigned char)*s;
            if( ch == '"' || ch == '\\' ) { fputc( '\\', f ); fputc( ch, f ); }
            else if( ch < 0x20 ) fprintf( f, "\\u%04x", ch );
            else fputc( ch, f );
        }
        fputc( '"', f );
    }

    // Called by the engine (under its lock, so writes are serialized).
    void Report( const FlyffAntiCheat::Violation& v, void* )
    {
        static const char* const verdicts[] = { "logged", "blocked", "kicked" };
        FILE* f = fopen( kLogFile, "a" );
        if( !f ) return;
        SYSTEMTIME t;
        GetLocalTime( &t );
        fprintf( f, "{\"time\":\"%04d-%02d-%02dT%02d:%02d:%02d\",\"channel\":",
            t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond );
        JsonString( f, g_channel );
        fprintf( f, ",\"playerId\":%lu,\"name\":", v.playerId );
        JsonString( f, t_ctx.name );
        fprintf( f, ",\"check\":\"%s\",\"score\":%d,\"action\":\"%s\",\"packet\":%lu,\"detail\":",
            FlyffAntiCheat::CheckName( v.check ), v.score, verdicts[(int)v.verdict], (unsigned long)t_ctx.packetType );
        JsonString( f, v.detail.c_str() );
        fputs( "}\n", f );
        fclose( f );
    }

    void EnsureReady()
    {
        if( g_initState == 2 )
        {
            // Hot-reload AntiCheat.ini when it changes.
            const DWORD now = GetTickCount();
            if( now - g_lastReloadCheck < kReloadCheckMs ) return;
            EnterCriticalSection( &g_cfgLock );
            if( now - g_lastReloadCheck >= kReloadCheckMs )
            {
                g_lastReloadCheck = now;
                WIN32_FILE_ATTRIBUTE_DATA a;
                if( GetFileAttributesExA( kIniFile, GetFileExInfoStandard, &a ) &&
                    CompareFileTime( &a.ftLastWriteTime, &g_iniWriteTime ) != 0 )
                {
                    g_iniWriteTime = a.ftLastWriteTime;
                    LoadConfig();
                }
            }
            LeaveCriticalSection( &g_cfgLock );
            return;
        }
        if( InterlockedCompareExchange( &g_initState, 1, 0 ) == 0 )
        {
            InitializeCriticalSection( &g_cfgLock );
            const DWORD nChannel = GetEnvironmentVariableA( "FV5_ORIGINAL_CHANNEL", g_channel, sizeof(g_channel) );
            if( nChannel == 0 || nChannel >= sizeof(g_channel) )
                lstrcpynA( g_channel, "default", sizeof(g_channel) );
            g_engine.SetReporter( Report, NULL );
            WIN32_FILE_ATTRIBUTE_DATA a;
            if( GetFileAttributesExA( kIniFile, GetFileExInfoStandard, &a ) ) g_iniWriteTime = a.ftLastWriteTime;
            LoadConfig();
            g_lastReloadCheck = GetTickCount();
            InterlockedExchange( &g_initState, 2 );
        }
        else
        {
            while( g_initState != 2 ) Sleep( 0 );
        }
    }

    bool Exempt( CUser* pUser )
    {
        return !IsValidObj( (CObj*)pUser ) || pUser->IsAuthHigher( AUTH_GAMEMASTER );
    }

    FlyffAntiCheat::Vec3 V( const D3DXVECTOR3& v ) { return FlyffAntiCheat::Vec3( v.x, v.y, v.z ); }

    unsigned long WorldKey( CUser* pUser )
    {
        CWorld* pWorld = pUser->GetWorld();
        return pWorld ? (unsigned long)pWorld->GetID() : 0;
    }

    void Kick( CUser* pUser )
    {
        g_DPSrvr.QueryDestroyPlayer( pUser->m_dpidCache, pUser->m_dpidUser, pUser->m_dwAuthKey );
    }

    void SnapBack( CUser* pUser )
    {
        pUser->ClearDest();
        pUser->ClearDestAngle();
        memset( &pUser->m_CorrAction, 0, sizeof(CORR_ACTION) );
        t_snapBack = true;
        g_UserMng.AddSetPos( pUser, pUser->GetPos() );
        t_snapBack = false;
    }

    bool IsMovePacket( DWORD dw )
    {
        return dw == PACKETTYPE_PLAYERMOVED || dw == PACKETTYPE_PLAYERMOVED2 ||
               dw == PACKETTYPE_PLAYERBEHAVIOR || dw == PACKETTYPE_PLAYERBEHAVIOR2 ||
               dw == PACKETTYPE_PLAYERANGLE || dw == PACKETTYPE_PLAYERCORR || dw == PACKETTYPE_PLAYERCORR2;
    }

    bool IsAttackPacket( DWORD dw )
    {
        return dw == PACKETTYPE_MELEE_ATTACK || dw == PACKETTYPE_MELEE_ATTACK2 ||
               dw == PACKETTYPE_MAGIC_ATTACK || dw == PACKETTYPE_RANGE_ATTACK;
    }

    FlyffAntiCheat::Verdict Apply( CUser* pUser, FlyffAntiCheat::Verdict v )
    {
        if( v == FlyffAntiCheat::KICK ) Kick( pUser );
        return v;
    }
}

BOOL AntiCheat_CheckPacket( CUser* pUser, DWORD dwPacketType )
{
    if( dwPacketType == PACKETTYPE_LEAVE || dwPacketType == PACKETTYPE_JOIN ) return TRUE;
    if( Exempt( pUser ) ) return TRUE;
    EnsureReady();
    if( g_mode == FlyffAntiCheat::MODE_OFF ) return TRUE;
    t_ctx.name = pUser->GetName();
    t_ctx.packetType = dwPacketType;
    FlyffAntiCheat::Verdict v = g_engine.OnPacket( pUser->m_idPlayer, GetTickCount(),
        IsMovePacket( dwPacketType ), IsAttackPacket( dwPacketType ) );
    return Apply( pUser, v ) == FlyffAntiCheat::ALLOW;
}

BOOL AntiCheat_CheckMove( CUser* pUser, const D3DXVECTOR3& vClient )
{
    if( Exempt( pUser ) ) return TRUE;
    EnsureReady();
    if( g_mode == FlyffAntiCheat::MODE_OFF ) return TRUE;
    CWorld* pWorld = pUser->GetWorld();
    if( !pWorld || !FlyffAntiCheat::Finite( V( vClient ) ) || !pWorld->VecInWorld( vClient ) )
        return FALSE;                               // malformed: drop without scoring

    const BOOL bFly = pUser->m_pActMover->IsFly();
    const float fSpeed = pUser->GetSpeed( pUser->m_pActMover->m_fSpeed ) * kFramesPerSec;
    t_ctx.name = pUser->GetName();
    t_ctx.packetType = 0;
    FlyffAntiCheat::Verdict v = g_engine.OnMove( pUser->m_idPlayer, GetTickCount(),
        V( pUser->GetPos() ), V( vClient ), fSpeed, bFly != FALSE, WorldKey( pUser ) );
    if( v == FlyffAntiCheat::DROP )                 // stale position from before a server move
        return g_mode == FlyffAntiCheat::MODE_LOG;  // Watch: unchanged behaviour; block modes: discard quietly
    if( Apply( pUser, v ) == FlyffAntiCheat::ALLOW ) return TRUE;
    SnapBack( pUser );
    return FALSE;
}

BOOL AntiCheat_CheckAttack( CUser* pUser, CMover* pTarget, BOOL bRanged )
{
    if( Exempt( pUser ) || !IsValidObj( (CObj*)pTarget ) ) return TRUE;
    EnsureReady();
    if( g_mode == FlyffAntiCheat::MODE_OFF ) return TRUE;
    t_ctx.name = pUser->GetName();
    t_ctx.packetType = 0;
    FlyffAntiCheat::Verdict v = g_engine.OnAttack( pUser->m_idPlayer, GetTickCount(),
        V( pUser->GetPos() ), V( pTarget->GetPos() ), bRanged != FALSE, pTarget->GetRadiusXZ() );
    if( v == FlyffAntiCheat::DROP )                 // stale attack from before a server move
        return g_mode == FlyffAntiCheat::MODE_LOG;
    return Apply( pUser, v ) == FlyffAntiCheat::ALLOW;
}

void AntiCheat_OnServerMove( CUser* pUser, const D3DXVECTOR3& vPos )
{
    if( Exempt( pUser ) ) return;
    EnsureReady();
    if( g_mode == FlyffAntiCheat::MODE_OFF ) return;
    g_engine.ServerMoved( pUser->m_idPlayer, GetTickCount(), V( vPos ), WorldKey( pUser ), !t_snapBack );
}

void AntiCheat_OnLeave( CUser* pUser )
{
    if( !pUser || g_initState != 2 ) return;
    g_engine.Remove( pUser->m_idPlayer, GetTickCount() );
}
