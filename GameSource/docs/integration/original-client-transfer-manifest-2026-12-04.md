# Original client consolidation manifest — 2026-12-04

The normal `Source/Program/Neuz/Neuz.vcxproj` `Release|Win32` build passed and produced `Run/Client/Neuz.exe` (8,530,944 bytes, SHA-256 `886C060961CB08713059A0EA8326497C76F25806D3412EE5900BA3F96A3BBA33`). Build log: `Build/Neuz/final-original-release-build.log`. This normal project output is the binary to install to `Client/Neuz.exe` after the copied test stack is stopped and the installed client is closed. `Start Game.bat` starts the latter with the required `sunkist` argument. The installed binary is stale: 8,330,752 bytes, SHA-256 `E84678C456325667DBDF0953C8C645DBEB716F3DAEB878B371CBE173D50F5F74`.

## Client resource parity

The Original `Client` and latest copied QA `RuntimeBase/Client` have identical bytes for the accepted feature definitions and artwork checked: `resdata.inc`, `ResData.h`, `propMotion.txt`, `propItem.txt`, `propMover.txt`, `defineItem.h`, `character.inc`, `propPackItem.inc`, `textEmotion.txt`, `Theme/Default/ButtChatEvent.BMP`, `Theme/Default/ButtChatSystem.bmp`, `Theme/Default/WndInventoryEquipInteriorV5.tga`, `Theme/Default/WndExInventoryEquipTopV5.tga`, `Theme/Default/WndChatEdit00.tga`, and `Icon/mot_baseAutoAttack.dds`. Ten Theme/Icon `.inc` files differ only in translated comments; their resource data lines match. Do not overwrite Original's 2,950 extra files, mostly fashion/model/item assets, with the smaller copied tree.

The copied client has three assets referenced by Original client resource text that Original lacks. Transfer these exact files to the matching Original `Client` relative paths:

| Relative path | Copied file SHA-256 | Reference |
| --- | --- | --- |
| `Sound/NpcCardpuppetAtk2.wav` | `EFAC74381B761D0DFFE73495806C396D6410E51D0514C26F11E4D3DD3668A895` | `Client/sound.inc` |
| `SFX/Texture/obj_movpoint03.dds` | `1DF6A62DA85AD8217C74C35C30F0967EA41AF08D6CE8E88756E7001BF761C7FB` | `SFX/sfx_sklragbownature01.sfx` |
| `SFX/Texture/sfx_itemwind01-10.dds` | `46BA96E623DB5604B0BA48979448E2C23B9FC9AF7DE7C671216FD4561B5F2064` | `SFX/sfx_cheerreceiveeffect.sfx` |

The copied-only `Theme/Default/ButtChatSystemV2.bmp` is not referenced by `resdata.inc`; exclude it. Copied client backups, logs, `serveriplist.txt`, and `regInfo.dat` are also not release payload.

## Install and acceptance gate

1. Stop the copied test client and server stack; confirm no Neuz instance is using Original `Client`.
2. Preserve the current installed Original `Client/Neuz.exe` as rollback material, then install the normal `Run/Client/Neuz.exe` and three missing assets above. Verify hashes after copy. Leave the rest of Original `Client` intact.
3. Launch with `Start Game.bat`. Check transparent logo-only splash with fade, login UI, world entry and `FLYFF - <CharacterName>` taskbar title. Drag, maximize, and restore: world and taskbar must fill the resized game window with no black unused area.
4. Check the accepted client features on Original: chat and Event/System tabs, inspection frame, pet icon and pet controls, Messenger search/status/typing, Attack motion, and two-client private messages. Log out/re-enter and verify saved character state. Then check the new NPC-only upgrade route and elemental route separately.

Build success and copied QA acceptance do not establish Original runtime acceptance. Do not delete the copied release material until the installed Original passes these checks and a Git restore check is complete.
