# Inventory 88 isolated QA plan

This is a prepared plan, not a record of connected gameplay. The production
Original executables and `v5orig_character01` DSN must remain on 42 slots
until the isolated save/rejoin test passes.

## Exact build set

The following Release Win32 binaries were built with
`__INVENTORY_88_SLOTS` and kept in `Build/Inventory88QA/bin`. SHA-256:

| Binary | SHA-256 |
| --- | --- |
| DatabaseServer.exe | `CC427FA83569A37C7856A29393052FC77C54E0DA3F00BA49CBAFA4FA46CF6F31` |
| CoreServer.exe | `5B3AF92C600180B8DAC54B141E29CD1C1D1AEDBE8D9356E12D321290DCF300EE` |
| WorldServer.exe | `7CCC7034566649B4AB3427DA77660E6F692BD6D155EA96EFA0628F9AE833A576` |
| Neuz.exe | `FCED3C3FAD9E10EAC4A4045454A17467AD4C0D41E0EA45496D50C04B8B11FBAE` |

These hashes identify the QA files only. The installed Original
`Server/Resource/DatabaseServer.exe` remained at SHA-256
`82A0F9EE9E0FC82ED3713BB5132ED2955F8B7214E49C5412311076891BCF48CB`.

## Safe sequence

1. Wait for the Exp Box SQL guard fix and its restored-clone test. Do not
   launch this QA set while that issue is open.
2. Stop only the disposable test runtime after confirming users are logged
   out. Keep the normal Original installation intact. Stage all four QA
   binaries into a complete isolated client/server copy with their matching
   existing resources. Build the remaining server executables with the same
   macro if they link inventory-bearing shared object code.
3. Verify the test DatabaseServer config does **not** retain
   `DSN_NAME_CHARACTER "v5orig_character01"`. Bind a dedicated ODBC DSN to
   `INV88_QA_20261203` and verify the resolved database identity before
   starting. Use separate diagnostic account/log DSNs as appropriate.
4. Confirm `INVENTORY_TBL.inventory_format_version=2` for every character in
   the restored test database and `CHARACTER_STR` has the guarded 32,767-byte
   inventory limit. Confirm the 42-slot snapshot table remains intact.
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
