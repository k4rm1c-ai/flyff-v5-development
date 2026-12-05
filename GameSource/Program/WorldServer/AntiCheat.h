#ifndef FLYFF_WORLDSERVER_ANTICHEAT_H
#define FLYFF_WORLDSERVER_ANTICHEAT_H

// WorldServer anti-cheat hooks. Detection rules live in AntiCheatEngine.h.
//
// Settings: AntiCheat.ini in the WorldServer working folder (Server\Resource).
// It is re-read automatically within 10 seconds of being saved, so the
// AntiCheat console can change the mode or thresholds without a restart.
// Events: AntiCheat.jsonl in the same folder, one JSON object per line.
//
// Game masters (AUTH_GAMEMASTER and above) are never checked.

// Include after stdafx.h (needs BOOL, DWORD and D3DXVECTOR3).
class CUser;
class CMover;

// Before a packet handler runs. FALSE = drop the packet.
BOOL AntiCheat_CheckPacket( CUser* pUser, DWORD dwPacketType );

// A client-reported position. FALSE = rejected; the player has already been
// snapped back to the server position and the caller must return.
BOOL AntiCheat_CheckMove( CUser* pUser, const D3DXVECTOR3& vClient );

// An attack request. FALSE = rejected (out of range); ignore the attack.
BOOL AntiCheat_CheckAttack( CUser* pUser, CMover* pTarget, BOOL bRanged );

// The server placed the player at vPos (CUserMng::AddSetPos: summon, teleport,
// Blink, revival, position corrections). It becomes the movement baseline, and
// positions the client sent before it heard about the move are not scored.
void AntiCheat_OnServerMove( CUser* pUser, const D3DXVECTOR3& vPos );

// Phase 2 (off unless Heartbeat=1 in AntiCheat.ini): a client's integrity report
// (PACKETTYPE_ANTICHEAT_REPORT). The handler in DPSrvr.cpp only forwards here.
class CAr;
void AntiCheat_OnReport( CUser* pUser, CAr& ar );

// Player left the world.
void AntiCheat_OnLeave( CUser* pUser );

#endif
