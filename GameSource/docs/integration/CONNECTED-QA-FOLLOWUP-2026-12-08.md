# Connected QA follow-up ? 2026-12-08

Original reconstructed checklist: 69/71 owner-reported passes (97.2%). Unconfirmed original items: 5 Window resizing, 6 Taskbar. Owner explicitly accepted 14, 28 and 45?53. Element Change acceptance is functional only. The exact original historical numbering could not be recovered; do not represent this supplemental ledger as the original 71 or complete original 90-point checklist.

## Open connected repair and acceptance gates
| ID | Feature | Required retest |
| --- | --- | --- |
| R01 | Window resizing | Live drag, minimum/normal/maximize, D3D9 repaint, no white strip; verify DX12 separately. |
| R02 | Taskbar | 800/1024/1280 layouts, shortcut hit areas, slots, action queue, no overflow/overlap. |
| R03 | Element Change | V15 donor frame, readable text, slot and five icons, drag/clear/confirm; all five elements and persistence. |
| R04 | Duration | Double/right click opens Yes/No; No keeps effect; Yes removes exact ES/EM timer; refresh/expiry cannot remove another effect. |
| R05 | Guild Name Change | Type/paste 7th Heaven and 2 Fast 2 Furious; boundaries 3/16; reject 2/17, invalid whitespace, punctuation, duplicate/no-op. Master-only, exact scroll consumption, second client and restart. |
| R06 | Character Name Change | Native V15 title/label/alignment; numeric prefixes and spaces; uniqueness, persistence and lookup. |
| R07 | Party names | Same syntax, case-insensitive duplicate rejection, release after disband/rename, leadership transfer retains reservation. |
| R08 | Bank PIN | Create/open/change/confirm: four digits including leading zero, fifth blocked, invalid/short rejected. |
| R09 | Guild Rejoin | Leave guild; active cooldown; exact use resets 48-hour wait; reject guilded/expired; preserve item on rejection; relog/restart. |
| R10 | Class buffs | Patience, Mental Sign, Heap Up, Cannon Ball, Cat's Reflex; individual/rapid/action-slot casts, self/friendly targets, refresh, stats and icons, legitimate interruptions and chance-based hostile effects. |
| R11 | Activition 10218 | Create by ID/name, exact bag count, icon, stack, full-bag rejection, use 600 seconds, action slot and relog. No duplicate grants. |
| R12 | Vendor layout | Fully visible labels; aligned fields/buttons, original theme and item grid. |
| R13 | Element and set visuals | Water/wind/earth and +3 through +10 armor tiers; two clients. |
| R14 | Global UI layout review | Audit native applets; review flagged rectangles in context, clipping, padding, input/icon alignment, tabs/resizing and modal behavior. No theme redesign. |
| R15 | Connected persistence | Reconnect/restart and verify inventory, buffs, guild/party and prior accepted save behavior; no journal loss. |

Deferred by owner: voice redesign; guild houses and expanded guild systems. Preserve classic collision and existing theme.

Record owner-confirmed connected passes separately from compilation, fixtures, SQL and static resource checks. Reopen reported regressions without rewriting historical results. Use up to 16 independent workers, coordinate shared writes, and stop servers normally before runtime cutover.
