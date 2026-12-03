# Inventory 88 isolated QA plan

This is a prepared plan, not a record of connected gameplay. The production
Original executables and `v5orig_character01` DSN must remain on 42 slots
until the isolated save/rejoin test passes.

## Exact build set

The following Release Win32 binaries were built with
`__INVENTORY_88_SLOTS` and kept in `Build/Inventory88QA/bin`. They were
rebuilt from current Original source after the Exp Box guard correction, then
copied into `Build/Inventory88QA/Runtime`. SHA-256 of the copied runtime files:

| Binary | SHA-256 |
| --- | --- |
| DatabaseServer.exe | `FD19C0A8AEADC27279B186003A1B8AC955AAB24A8CF22DEBD381406514C33DA4` |
| CoreServer.exe | `A4771A3CA6653169DBFAF3D6ABFAEDC414053D912FDA8781B5A4AFD2A6BFCD41` |
| WorldServer.exe | `BC7DE33F8B6D55FCF05C2AA3531E50DFB991308AC76FBB72231AEDD5E7B5DE3C` |
| Neuz.exe | `5EEB028482C004DFCFA1DBA98570416D13A36940D104B42A1D760B724606158B` |

These hashes identify the QA files only. The installed Original
`Server/Resource/DatabaseServer.exe` remained at SHA-256
`82A0F9EE9E0FC82ED3713BB5132ED2955F8B7214E49C5412311076891BCF48CB`.

## Safe sequence

1. The Exp Box SQL guard fix and its restored-clone test have passed. Run the
   separate Exp Box copied session first, then shut it down cleanly. Do not
   overlap the two local seven-server sessions.
2. Stop only the disposable test runtime after confirming users are logged
   out. Keep the normal Original installation intact. Stage all four QA
   binaries into a complete isolated client/server copy with their matching
   existing resources. Build the remaining server executables with the same
   macro if they link inventory-bearing shared object code.
3. The copied DatabaseServer config uses `FV5INV88_QA_CHAR` pointing to
   `INV88_QA_20261203` on `CIFRAPORTDEV`. Its AccountServer and Certifier use
   cloned `FV5ISO175_LOGIN`; its log path uses cloned `FV5ISO175_LOG`.
   The existing restricted test identity has inherited Modify access to this
   copied runtime. A 32-bit process under that identity connected through all
   three DSNs and resolved only the clone databases, even when invalid SQL
   credentials were supplied (the DSNs use trusted authentication). On
   `CIFRAPORTDEV`, a SQL impersonation probe found access to the 88 clone and
   no access to live character, account, or log databases. Recheck these
   routes before launch. The copied configuration has no `v5orig_` DSN
   references.
4. The latest read-only preflight found four version-2 inventory rows, the
   guarded 32,767-byte `CHARACTER_STR` inventory limit, four EXP rows, the
   four-argument `EXP_BOX_SAVE_GUARD_V1`, and both inventory migration backup
   tables. Repeat these checks immediately before launch.
5. Start the isolated seven-server stack, then its matching Neuz. Record
   startup/listening checks and SQL errors. Join an existing character,
   inspect inventory and equipment, then test bag slots 41, 42, and 87 and
   equipment indices 88 and 113 by suitable in-game operations. Check
   scrolling, drag/drop, equip/unequip, shop, bank, and trade.
6. Fill the bag near capacity, save by normal logout, rejoin, and compare
   every item ID, serial, stack count, card, and equipment slot. Check the
   FVS2 journal, SQL commit, journal retirement, and the 65,535-byte maximum
   statement length. Repeat for a second character and a newly created one.
7. Shut down the isolated runtime normally. Compare the migrated rows with
   the pre-migration snapshot; record all differences and errors. Only a
   passed run can support a separate reviewed live migration and coordinated
   binary cutover.

No installed binary or live database migration is authorized by this plan.
