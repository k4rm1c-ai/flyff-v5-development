#ifndef FLYFF_ANTICHEAT_CLIENT_GLUE_H
#define FLYFF_ANTICHEAT_CLIENT_GLUE_H

// Anti-cheat phase 2: called from CDPClient::OnSnapshot for SNAPSHOTTYPE_ANTICHEAT.
class CAr;
void AntiCheatClient_OnSnapshot( CAr& ar );

#endif
