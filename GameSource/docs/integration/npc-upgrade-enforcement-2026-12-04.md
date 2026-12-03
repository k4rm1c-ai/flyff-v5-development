# NPC-only upgrade source gate

The Original client already had `MMI_UPGRADE` and `MMI_PIERCING` window cases, but `character.inc` offered only piercing on four weapon merchants. The server accepted `PACKETTYPE_UPGRADEBASE`, `PACKETTYPE_PIERCING_SIZE`, and `PACKETTYPE_PIERCING` without checking an NPC interaction. The supplied V15 and V21 clients also contain upgrade menu cases; their resource scans did not provide a directly reusable normal-upgrade menu. V21's `OnUpgradeBase` is an empty stub. This change uses the existing v5 upgrade windows and server handlers.

Paired Source, Client, and Server `character.inc` now offer `MMI_UPGRADE` and the already implemented `MMI_CHANGEELEM` alongside `MMI_PIERCING` on MaFl_Boboku, MaSa_Bulrox, MaDa_Remine, and MaDa_Kablloc. The three files have SHA-256 `C135348B8B561B514F31B4D7D30020D3538257219289B37F33CF42772EBEFC49`. Selecting a menu sends `PACKETTYPE_UPGRADE_NPC_OPEN_V1` before the window opens. WorldServer clears any prior session, then accepts the new session only when the object is a live NPC in the character's current world, its server-side menu includes the requested action, and the character is within 20 world units, matching the existing client menu range.

Each of the four upgrade or elemental mutation handlers rechecks the NPC identity, mode, world, distance, and ten-minute sliding expiry before looking up or consuming items. A session is initialized empty for each new `CUser`, so logout or character change cannot carry it forward. The server enforces a nearby eligible NPC and a recent menu-open request. A client packet cannot prove that a user actually viewed a window; the server does not trust that visual state. No live database, installed runtime, or copied running binary was changed in this source tranche.

## Source and static gates

- `WorldServer.ExpBoxQA` Release Win32 built after the NPC gate was added. This also compiled the concurrent EXP Box changes; it was not installed.
- `validate-upgrade-npc-route.py` passed. It checks byte-identical paired NPC menus, all four merchant menus, the four guarded server handlers, three client menu sends, and the shared packet ID.
- The combined Neuz build is owned by the client modernization work; a passing client build is required before deployment.

## Connected acceptance tests

1. At each of the four merchants, open the normal upgrade, piercing, and elemental conversion windows. Confirm all open; use a valid normal upgrade, elemental upgrade, piercing, and elemental conversion operation, checking success or failure feedback, material/gold consumption, and saved result after logout/re-entry.
2. Send each upgrade request without a preceding NPC menu interaction. The server must reject it before items or gold change. Repeat from the inventory quick-use path.
3. Open one mode and attempt the other mode's operation. It must be rejected. Open from an unrelated NPC, a nonexistent NPC, and an NPC in another world; all must be rejected.
4. Open a valid window, move more than 20 units away, then attempt the operation. It must be rejected. Return and reopen the NPC menu; it should work. Repeat after a world transfer or ten minutes of inactivity.
5. Test SProtect/GProtect on forced failed rolls and unprotected rolls, including exact protection consumption and any decrease/break rules. Save, log out, and re-enter to verify the result persists. Check failure/replay with the disposable database before Original runtime promotion.
