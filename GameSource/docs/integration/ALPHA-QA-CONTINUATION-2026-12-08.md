# Alpha QA continuation and DirectX 12 supplement - 2026-12-08

The original 90-item checklist has not been recovered verbatim. Do not assign unverified original numbers. Historical 71-case evidence: 69/71 owner-confirmed; original items 5 (resize) and 6 (taskbar) unconfirmed. Original item 14 (rides), item 28 (Element Change functional only), and items 45-53 (party scrolls/range/summon and basic guild) owner-confirmed. Reopen only a documented regression. Voice redesign and expanded guild systems remain deferred. Preserve classic collision and existing theme.

## Active Alpha queue
| Reference | Test | Current status |
|---|---|---|
| QA-001, QA-003, QA-009, QA-010 | v5test2 character list, The Frost and sibling character; spaced/numeric name creation, actual save/logout/re-entry | Reopened by starter119 regression; targeted retest |
| Original 5 / QA-013 | Window resize, maximize/restore, repaint and no white strip | Open |
| Original 6 / QA-014 | Taskbar widths, hit targets, drag and action slot | Open |
| QA-057 | Element Change native layout and legibility | Visual reopened; carry functional acceptance unless affected |
| QA-062-065 | Duration list, Yes/No and exact effect removal | Reopened |
| QA-006-008, QA-087-088, QA-099-101 | Name changes, party/guild names, duplication, exact consumption and persistence | Reopened/connected acceptance |
| QA-040-041 | Four-digit bank PIN and rejection | Connected acceptance |
| QA-043-045, QA-069-075 | Activition, individual buffs/action slot, timers, exact bonuses | Reopened/connected acceptance |
| QA-019-022, QA-037, QA-052 | Vendor/dialog/layout review and elemental/set visuals | Open visual acceptance |
| QA-098 | Guild Rejoin Scroll exact use and cooldown | Connected acceptance |
| QA-011-012 | Save recovery and restart on affected account | Targeted persistence review |
| Other rows in 116-case register | Only not previously accepted or documented regressions | Preserve historical passes; no blanket retest |

## DirectX 12 (supplementary IDs, not claimed original 72-90)
| ID | Test | Status / evidence |
|---|---|---|
| DXQA-01 | Milestone 2 D3D9/D3D12 login screenshot parity | Prior verified: 786396/786432 pixels identical; 36 differences; no new retest needed unless affected |
| DXQA-02 | Milestone 3a D3D9-to-D3D12 world composite fixture | Prior verified: Win32/x64 bridge, zero synthetic pixel differences |
| DXQA-03 | Milestone 3b round 2 native/offscreen and comparison-tool gates | Prior verified: 152 named passes, 4 offscreen runs, 8 comparison unit tests |
| DXQA-04 | Matched connected world entry and route under both renderers | Pending observed connected parity |
| DXQA-05 | HP/MP/FP, taskbar/action slots, portraits and text | Pending renderer-specific parity; focus on reopened/affected UI |
| DXQA-06 | Inventory/character selection 3D models, world compositing | Pending; native 3D panels have limitations |
| DXQA-07 | Resize, minimize/restore, Win+L return and screenshot hotkey | Pending |
| DXQA-08 | Matched performance capture with -perflog and compare_perflog.py | Pending quantitative comparison; old videos are not measured FPS proof |
| DXQA-09 | GPU debug-layer validation, D3D9 parity outside WARP and unsupported texture edge cases | Pending where device/tool support exists; record skips honestly |

Use identical character/location, resolution, weather/scene, vsync and route; Auto HDR off. Archive separate Render2D logs and screenshots after normal exits. DX9 remains default; DX12 bridge uses D3D9 world rendering composited into D3D12, not full native DX12 3D. Preserve earlier milestone passes. Only a fresh observed result can close a pending case.
