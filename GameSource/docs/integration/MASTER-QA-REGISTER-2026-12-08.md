# Complete current beta QA register - 2026-12-08

This register supplements, not renumbers, the reconstructed historical 71-item checklist (69 owner-confirmed; 5 and 6 unconfirmed). The original 90-item list and exact original 71 numbering are not recoverable from the retained records. Historical labels are evidence references, not new acceptance. All rows below are independent test cases and remain unchecked until observed on the repaired installed candidate.

Scope sources: FULL-PASS-MASTER-2026-12-04.md; LIVE-QA-STATUS-2026-12-04.md; NEXT-ORIGINAL-QA-2026-12-04.md; CONNECTED-QA-FOLLOWUP-2026-12-08.md; owner retest and subsequent issue reports.

## Core and persistence

| ID | Test | Evidence/status |
|---|---|---|
| QA-001 | Login screen, server list, authentication and character selection | Historical pass; smoke retest |
| QA-002 | Two clients enter same and separate channels; proper owner attachment | Historical pass; smoke retest |
| QA-003 | Character creation: numeric prefix, spaces, 3-16 boundary | Connected retest |
| QA-004 | Character creation: case-insensitive duplicate, invalid names, cancel | Connected retest |
| QA-005 | Character deletion authorization and confirmation | Review in existing beta QA |
| QA-006 | Character rename: donor V15 layout, approved notice and input | Reopened |
| QA-007 | Character rename: valid/duplicate, exact scroll and save cache | Reopened |
| QA-008 | Character rename: logout during request, restart and transaction safety | Open; crash-atomic consumption not yet proven |
| QA-009 | Save position, EXP, gold, inventory, bank and shortcuts | Reopened after stuck save |
| QA-010 | Normal logout/re-entry; clean shutdown, empty journals | Reopened after stuck save |
| QA-011 | Disconnected save retry and durable receipt identity | Connected retest |
| QA-012 | Restart recovery and no ghost/duplicate character | Connected retest |

## UI and communications

| ID | Test | Evidence/status |
|---|---|---|
| QA-013 | Live resize, maximize and restore; D3D9 repaint | Original item 5 open |
| QA-014 | Taskbar width, end caps, shortcut hit areas and drag | Original item 6 open |
| QA-015 | Taskbar action slot, skill shortcuts and persistence | Historical pass; affected skill retest |
| QA-016 | Options tabs and bottom-row clipping | Review layout |
| QA-017 | Status portrait, HP/MP/FP bars and numeric values | Historical pass; layout review |
| QA-018 | Inventory, bank and trade visual alignment | Historical pass; layout review |
| QA-019 | PlayerShop labels, name field, price and item grid | Reopened |
| QA-020 | Native dialog labels, message text and default buttons | Reopened |
| QA-021 | All resource applet rectangles, text overflow, padding and margins | Open visual review |
| QA-022 | Theme colors, font family, textures and styling unchanged | Open visual review |
| QA-023 | Messenger online/offline and automatic activity statuses | Historical pass; smoke retest |
| QA-024 | Chat, Messenger search, whisper and typing indicators | Historical pass; spaced-name retest |
| QA-025 | Inspect Equipment and peer display | Historical pass; smoke retest |
| QA-026 | Navigator player/killer/party/guild/NPC/monster/boss/catcher filters | Connected retest |
| QA-027 | Active-window music and pause/resume | Historical pass |
| QA-028 | Voice relay and basic existing UI | Deferred redesign; preserve existing |
| QA-029 | DX9/DX12 startup and separately recorded visual/performance parity | Separate controlled QA; no fabricated pass |

## Character movement, items and equipment

| ID | Test | Evidence/status |
|---|---|---|
| QA-030 | Classic collision, walk/run, attack and target selection | Preserve original |
| QA-031 | Flying board, broom and V15/V21 bike rider position | Original item 14 accepted |
| QA-032 | Ride dismount, inventory return and save/re-entry | Historical pass; smoke retest |
| QA-033 | Four fashion slots and V5 legacy fashion compatibility | Historical pass; smoke retest |
| QA-034 | V15/V21 masks and peer visual alignment | Historical pass; smoke retest |
| QA-035 | Jewelry effects without unwanted meshes | Historical pass; smoke retest |
| QA-036 | Fashion persistence and inspected equipment | Historical pass; smoke retest |
| QA-037 | Equipment stats, armor set effect +3 through +10 | Connected visual retest |
| QA-038 | 88-slot inventory, physical/logical mapping and last slot | Historical pass; smoke retest |
| QA-039 | Bank storage and three character slots | Historical pass; smoke retest |
| QA-040 | Bank PIN create/open/change, leading zero, fifth digit blocked | Connected retest |
| QA-041 | Bank PIN invalid/short/mismatch rejection | Connected retest |
| QA-042 | Trade ownership, inventory changes and reconnect | Historical pass; smoke retest |
| QA-043 | Item creation /ci by ID and name; full-bag rejection | Reopened |
| QA-044 | Activition 10218 icon, exact count, stack and no duplicate grant | Reopened |
| QA-045 | Activition use, action slot effect, ten-minute timer and relog | Reopened |
| QA-046 | Monster creation /cn and preview model | Historical pass |
| QA-047 | Looting pets summon/dismiss, item pickup and landscape | Historical pass; smoke retest |

## Upgrading and scrolls

| ID | Test | Evidence/status |
|---|---|---|
| QA-048 | Normal NPC upgrade on valid gear and unique items | Historical pass |
| QA-049 | SProtect and SProtect2 behavior and exact consumption | Historical pass |
| QA-050 | Normal upgrade displayed and effective chance | Historical pass |
| QA-051 | Element upgrade NPC material and Penya rules | Historical pass |
| QA-052 | Water, Wind and Earth visual effects and models | Connected visual retest |
| QA-053 | Gear piercing: suit/weapon detection, GProtect/GProtect2 | Historical pass |
| QA-054 | Socket caps, direct insertion and card stat effect | Historical pass |
| QA-055 | Card removal, confirmation, destruction and persistence | Historical pass; smoke retest |
| QA-056 | Double-click/right-click removal from all upgrade slots | Historical pass; smoke retest |
| QA-057 | Element Change V15 native controls, layout and readable instructions | Reopened visual |
| QA-058 | Element Change eligibility, item drag/clear and no-op rejection | Original item 28 functional pass; UI retest |
| QA-059 | Element Change all five elements, preserve level and other stats | Original item 28 functional pass; smoke retest |
| QA-060 | Amplification ES(S) maximum three stacks, 1.5 base | Connected retest |
| QA-061 | Amplification EM maximum one, 2x, no mixed ES/EM | Connected retest |
| QA-062 | Duration list scroll, timed entries and row hit targets | Reopened |
| QA-063 | Duration double/right click, native Yes/No, No leaves timer | Reopened |
| QA-064 | Duration Yes removes exact effect and associated bonuses | Reopened |
| QA-065 | Duration stale row/timer, protected penalty and cooldown rejection | Connected retest |
| QA-066 | Job Change, skill redistribution and persistence | Historical pass; smoke retest |
| QA-067 | Scroll of Forgive and Karma persistence | Historical QA; verify evidence before pass |
| QA-068 | Other supported commercial timed scrolls and pots | Connected retest |

## Skills and combat

| ID | Test | Evidence/status |
|---|---|---|
| QA-069 | Individual Patience, Mental Sign, Heap Up, Cannon Ball, Cat Reflex | Reopened |
| QA-070 | Individual self/friendly buffs: actual stats, timer and icon | Reopened |
| QA-071 | Action Slot sequences: all intended buffs applied once | Reopened |
| QA-072 | Refresh active buff without duplicate bonus | Connected retest |
| QA-073 | Skill cost/cooldown, death, interruption and range checks | Connected retest |
| QA-074 | Chance-based hostile debuffs remain unchanged | Connected retest |
| QA-075 | Buff icon wrapping and visibility at multiple widths | Connected retest |
| QA-076 | Stat calculations against V15 port and equipment changes | Connected retest |
| QA-077 | Add Stat and class/job stat persistence | Historical pass |
| QA-078 | Normal attack, skill damage and death/revival | Historical pass; affected combat retest |
| QA-079 | EXP Box owner-only object, map marker and collection | Historical pass |
| QA-080 | EXP Box expiry, claim and channel isolation | Historical pass; persistence smoke retest |
| QA-081 | PK negative Karma, item/Penya drops and ownership | Historical pass |
| QA-082 | PK pickup, pet/manual recovery and persistence | Historical pass; save smoke retest |
| QA-083 | Bubble/Shade normal vs Iblis PK channel restrictions | Historical pass |
| QA-084 | Flaris, Saint Morning and Darkon guardians | Historical pass |
| QA-085 | Iblis bounty Place/View/Track, payout, messages and persistence | Historical pass |

## Party and basic guild

| ID | Test | Evidence/status |
|---|---|---|
| QA-086 | Party formation, invite, leave, leadership and disband | Historical pass |
| QA-087 | Party names: numeric prefix and internal spaces; length boundaries | Connected retest |
| QA-088 | Party name case-insensitive duplicate rejection and release on rename/disband | Connected retest |
| QA-089 | Party scrolls, activation and effect | Original item 45 accepted |
| QA-090 | Party Range | Original item 46 accepted |
| QA-091 | Party Summon | Original item 47 accepted |
| QA-092 | Guild creation and first name | Original item 48 accepted |
| QA-093 | Guild membership and leave | Original item 49 accepted |
| QA-094 | Guild roster and member display | Original item 50 accepted |
| QA-095 | Guild ranks, permissions and leadership transfer | Original item 51 accepted |
| QA-096 | Guild contributions and persistence | Original item 52 accepted |
| QA-097 | Guild storage and persistence | Original item 53 accepted |
| QA-098 | Guild Rejoin Scroll: reset 48h wait, exact consumption and rejection | Connected retest |
| QA-099 | Guild Name Change: spaces, new name, duplicate/no-op and notice | Reopened |
| QA-100 | Guild Name Change: master authority, exact scroll and second client | Connected retest |
| QA-101 | Guild rename/rejoin: decline, disconnect, restart and durable receipts | Connected retest |
| QA-102 | Guild houses and expanded guild systems | Deferred by owner |

## World, collection and events

| ID | Test | Evidence/status |
|---|---|---|
| QA-103 | Blue Moon 2x EXP/drop/Penya, spawn and monster stat changes | Historical pass; restart/rate smoke retest |
| QA-104 | Super Moon 3x EXP/drop/Penya, spawn and monster stat changes | Historical pass; restart/rate smoke retest |
| QA-105 | Blue/Super Moon timers, transition and normal respawn restoration | Connected retest |
| QA-106 | Blood Moon appearance and existing behavior | Connected retest |
| QA-107 | Seven weather states, GM start/stop, daily selection and music | Connected retest |
| QA-108 | Madrigal time display, weather transitions and snow edges | Connected retest |
| QA-109 | Catcher monsters, Mars Dungeon, Dekanes Mines roster | Connected retest |
| QA-110 | Baby pet collection 72 eligible families, 7 restored babies | Connected retest |
| QA-111 | Collection unlock, summon, bonus and persistence | Connected retest |
| QA-112 | Reserved Clockworks/Alpha and excluded Kebaras boundaries | Connected retest |
| QA-113 | Quest diary, objective link, NPC navigation and natural credit | Connected retest |
| QA-114 | GM commands /ci, /cn, /level, /rb, /rball, /sys and target lookup | Historical pass; spaced-name/creation retest |
| QA-115 | Security/anti-cheat watch mode and speed detection without false positives | Separate controlled QA |
| QA-116 | Client/server resource manifest, database schema, journal and binary parity | Automated release gate; connected smoke retest |

## Acceptance rules

- Record build fingerprint, date, channel and actual observed result.
- Do not infer a gameplay pass from a compiled program, static scan or native unit fixture.
- Reopen all affected earlier passes if a regression is observed.
- Preserve classic collision and original theme. Voice redesign and expanded guild systems remain deferred.
- Do not force-stop a process with unacknowledged dirty state without explicit recovery/discard authorization.

Total independently enumerated tests: 116. The historical 69/71 count remains unchanged.
