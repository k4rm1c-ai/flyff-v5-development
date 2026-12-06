#include "stdafx.h"
#include "AntiCheat.h"
#include "AntiCheatEngine.h"
#include "AntiCheatHeartbeat.h"
#include <bcrypt.h>
#include <set>
#include <string>
#pragma comment( lib, "bcrypt.lib" )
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
    FlyffAntiCheat::Heartbeat g_heartbeat;
    LONG g_heartbeatOn = 0;                     // Heartbeat=1 in AntiCheat.ini; server AND client must be updated first
    CRITICAL_SECTION g_hbLock;
    std::set<unsigned long> g_hbStarted;        // players with a heartbeat session
    std::set<unsigned long> g_hbLogged;         // players whose client hashes were logged this session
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

    // Comma-separated lowercase hex hashes; empty = accept any.
    std::vector<std::string> IniList( const char* key )
    {
        char buf[2048] = "";
        GetPrivateProfileStringA( "AntiCheat", key, "", buf, sizeof(buf), kIniFile );
        std::vector<std::string> out;
        std::string cur;
        for( const char* p = buf; ; ++p )
        {
            if( *p == ',' || *p == ' ' || *p == 0 ) { if( cur.size() == 64 ) out.push_back( cur ); cur.clear(); if( !*p ) break; }
            else cur += (char)tolower( (unsigned char)*p );
        }
        return out;
    }

    void Rng( uint8_t* p, size_t n )
    {
        BCryptGenRandom( NULL, p, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG );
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
        c.weight[CHECK_HEARTBEAT]  = (int)IniUInt( "ScoreHeartbeat", c.weight[CHECK_HEARTBEAT] );
        c.weight[CHECK_INTEGRITY]  = (int)IniUInt( "ScoreIntegrity", c.weight[CHECK_INTEGRITY] );
        g_engine.SetConfig( c );
        InterlockedExchange( &g_mode, c.mode );

        FlyffAntiCheat::Heartbeat::Config h = g_heartbeat.GetConfig();
        h.intervalMs    = IniUInt( "HeartbeatIntervalSec", h.intervalMs / 1000 ) * 1000;
        h.timeoutMs     = IniUInt( "HeartbeatTimeoutSec", h.timeoutMs / 1000 ) * 1000;
        h.maxClockRatio = IniFloat( "MaxClockRatio", (float)h.maxClockRatio );
        h.maxForeignModules = IniUInt( "MaxForeignModules", h.maxForeignModules );
        h.allowedExeHashes  = IniList( "AllowedExeHashes" );
        h.allowedDataHashes = IniList( "AllowedDataHashes" );
        if( h.intervalMs < 5000 ) h.intervalMs = 5000;
        if( h.timeoutMs < 5000 ) h.timeoutMs = 5000;
        g_heartbeat.SetConfig( h );
        const LONG on = IniUInt( "Heartbeat", 0 ) == 1 ? 1 : 0;
        if( InterlockedExchange( &g_heartbeatOn, on ) && !on )
        {
            // Switched off by hot reload: forget every session, so switching back on
            // starts clean instead of reporting the challenges nobody was polled for.
            EnterCriticalSection( &g_hbLock );
            for( std::set<unsigned long>::const_iterator it = g_hbStarted.begin(); it != g_hbStarted.end(); ++it )
                g_heartbeat.EndSession( *it );
            g_hbStarted.clear();
            LeaveCriticalSection( &g_hbLock );
        }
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
            InitializeCriticalSection( &g_hbLock );
            g_heartbeat.SetRng( Rng );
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

    // ---- Phase 2: heartbeat ----
    // Server -> client: SNAPSHOTTYPE_ANTICHEAT, sub-type 1 = session key, 2 = challenge.
    void SendKey( CUser* pUser, const uint8_t key[FlyffAntiCheat::kKeyBytes] )
    {
        if( pUser->IsDelete() ) return;
        pUser->m_Snapshot.Lock( theLineFile );
        pUser->m_Snapshot.cb++;
        pUser->m_Snapshot.ar << NULL_ID << SNAPSHOTTYPE_ANTICHEAT << (BYTE)1 << (WORD)FlyffAntiCheat::kProtocolVersion;
        pUser->m_Snapshot.ar.Write( key, FlyffAntiCheat::kKeyBytes );
        pUser->m_Snapshot.Unlock( theLineFile );
    }

    void SendChallenge( CUser* pUser, const FlyffAntiCheat::Challenge& c )
    {
        if( pUser->IsDelete() ) return;
        pUser->m_Snapshot.Lock( theLineFile );
        pUser->m_Snapshot.cb++;
        pUser->m_Snapshot.ar << NULL_ID << SNAPSHOTTYPE_ANTICHEAT << (BYTE)2 << (DWORD)c.seq;
        pUser->m_Snapshot.ar.Write( c.nonce, FlyffAntiCheat::kNonceBytes );
        pUser->m_Snapshot.Unlock( theLineFile );
    }

    const char* KindName( FlyffAntiCheat::Finding::Kind k )
    {
        using FlyffAntiCheat::Finding;
        switch( k )
        {
        case Finding::MissingResponse:    return "no answer";
        case Finding::BadMac:             return "bad signature";
        case Finding::UnexpectedResponse: return "unexpected answer";
        case Finding::UnknownExe:         return "unknown client exe";
        case Finding::DataMismatch:       return "modified data files";
        case Finding::ClockDrift:         return "client clock runs fast";
        case Finding::Debugger:           return "debugger attached";
        case Finding::ForeignModules:     return "foreign modules";
        default:                          return "?";
        }
    }

    void ReportFindings( CUser* pUser, const std::vector<FlyffAntiCheat::Finding>& findings )
    {
        using FlyffAntiCheat::Finding;
        for( size_t i = 0; i < findings.size(); ++i )
        {
            const Finding& f = findings[i];
            const bool protocol = f.kind == Finding::MissingResponse || f.kind == Finding::BadMac || f.kind == Finding::UnexpectedResponse;
            t_ctx.name = pUser->GetName();
            t_ctx.packetType = 0;
            const std::string detail = std::string( KindName( f.kind ) ) + ( f.detail.empty() ? "" : ": " + f.detail );
            Apply( pUser, g_engine.Report( pUser->m_idPlayer, GetTickCount(),
                protocol ? FlyffAntiCheat::CHECK_HEARTBEAT : FlyffAntiCheat::CHECK_INTEGRITY, detail ) );
        }
    }

    // One info line per session with the client's hashes (to build the allow-lists).
    void LogClientHashes( CUser* pUser, const FlyffAntiCheat::Report& r )
    {
        FILE* f = fopen( kLogFile, "a" );
        if( !f ) return;
        SYSTEMTIME t; GetLocalTime( &t );
        fprintf( f, "{\"time\":\"%04d-%02d-%02dT%02d:%02d:%02d\",\"channel\":", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond );
        JsonString( f, g_channel );
        fprintf( f, ",\"playerId\":%lu,\"name\":", pUser->m_idPlayer );
        JsonString( f, pUser->GetName() );
        fprintf( f, ",\"check\":\"ClientInfo\",\"score\":0,\"action\":\"info\",\"packet\":0,\"detail\":\"exe=%s data=%s\"}\n",
            FlyffAntiCheat::Hex( r.exeHash, FlyffAntiCheat::kHashBytes ).c_str(), FlyffAntiCheat::Hex( r.dataHash, FlyffAntiCheat::kHashBytes ).c_str() );
        fclose( f );
    }

    // Called on every packet from a joined, non-GM player (AntiCheat_CheckPacket).
    void PollHeartbeat( CUser* pUser )
    {
        if( !g_heartbeatOn || g_mode == FlyffAntiCheat::MODE_OFF ) return;
        const unsigned long id = pUser->m_idPlayer;
        const DWORD now = GetTickCount();
        bool start = false;
        EnterCriticalSection( &g_hbLock );
        if( g_hbStarted.insert( id ).second ) start = true;
        LeaveCriticalSection( &g_hbLock );
        if( start )
        {
            uint8_t key[FlyffAntiCheat::kKeyBytes];
            g_heartbeat.StartSession( id, now, key );
            SendKey( pUser, key );
            SecureZeroMemory( key, sizeof(key) );
            return;
        }
        FlyffAntiCheat::Challenge c;
        std::vector<FlyffAntiCheat::Finding> findings;
        if( g_heartbeat.Poll( id, now, &c, &findings ) ) SendChallenge( pUser, c );
        ReportFindings( pUser, findings );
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
    if( Apply( pUser, v ) != FlyffAntiCheat::ALLOW ) return FALSE;
    PollHeartbeat( pUser );
    return TRUE;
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

void AntiCheat_OnReport( CUser* pUser, CAr& ar )
{
    if( Exempt( pUser ) ) return;
    EnsureReady();
    if( !g_heartbeatOn || g_mode == FlyffAntiCheat::MODE_OFF ) return;
    using namespace FlyffAntiCheat;
    FlyffAntiCheat::Report r;
    WORD version = 0, foreign = 0; DWORD seq = 0, tick = 0, perf = 0; BYTE dbg = 0, names = 0;
    uint8_t mac[kMacBytes] = {};
    ar >> version >> seq;
    ar.Read( r.exeHash, kHashBytes );
    ar.Read( r.dataHash, kHashBytes );
    ar >> tick >> perf >> dbg >> foreign >> names;
    for( BYTE i = 0; i < names && i < kMaxForeignNames && !ar.IsOverrun(); ++i )
    {
        BYTE len = 0; ar >> len;
        if( len > kMaxNameChars ) { ar.OnOverrun( NULL, 0 ); break; }
        char s[kMaxNameChars + 1] = "";
        ar.Read( s, len );
        r.foreignNames.push_back( std::string( s, len ) );
    }
    ar.Read( mac, kMacBytes );
    r.version = version; r.seq = seq; r.tickMs = tick; r.perfMs = perf; r.debugger = dbg; r.foreignModules = foreign;
    std::vector<Finding> findings;
    if( ar.IsOverrun() || names > kMaxForeignNames )
    {
        findings.push_back( Finding( Finding::BadMac, "malformed report" ) );
    }
    else
    {
        findings = g_heartbeat.OnResponse( pUser->m_idPlayer, GetTickCount(), r, mac );
        bool first = false;
        EnterCriticalSection( &g_hbLock );
        if( g_hbLogged.insert( pUser->m_idPlayer ).second ) first = true;
        LeaveCriticalSection( &g_hbLock );
        if( first ) LogClientHashes( pUser, r );
    }
    ReportFindings( pUser, findings );
}

void AntiCheat_OnLeave( CUser* pUser )
{
    if( !pUser || g_initState != 2 ) return;
    g_engine.Remove( pUser->m_idPlayer, GetTickCount() );
    g_heartbeat.EndSession( pUser->m_idPlayer );
    EnterCriticalSection( &g_hbLock );
    g_hbStarted.erase( pUser->m_idPlayer );
    g_hbLogged.erase( pUser->m_idPlayer );
    LeaveCriticalSection( &g_hbLock );
}
