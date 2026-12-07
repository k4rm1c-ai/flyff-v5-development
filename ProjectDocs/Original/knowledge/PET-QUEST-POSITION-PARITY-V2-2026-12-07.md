# Pet CS pickup, Quest Diary, Navigator and expanded position parity (2026-12-07)

Base candidate: 73a3c5ca761519f27de22e744212ec925c6e3d40.

## Connected baseline and changes

The previous connected retest verified two committed PK equipment drops before revival, two manually claimed items, final save retirement and graceful shutdown of all three worlds. Pet attempts against the previous claimant revision received a terminal inventory-projection rejection. This update routes manual and pet PK claims through the same prepared inventory baseline; the actor ID is part of the local intent. The deferred path revalidates active pet ownership, filters, range, leash, map, expiry and owner session. The registry retains the pet credit flag until successful durable application. No DB wire, SQL transaction or authorization relaxation was introduced.

Quest Diary: native APP_QUEST geometry 432 x 368 -> 648 x 460, adjusted child rectangles. Client, server and source resource copies updated; all other applet text remains unchanged. The existing quest rules and requirements are unchanged. Quest and EXP Box destination markers blink 500 ms on / 250 ms off; ordinary NPC and map dots remain steady.

## Reference comparison and traceability

The expanded 16-worker scan indexed 125 V5, 135 V15 and 157 V21 source files, and compared 20 selected movement/position source groups. Local machine-readable evidence:
- Build/Checks/consolidated-qa-01-71-repair-20261206/position-reference-audit-v2-index.json
- Build/Checks/consolidated-qa-01-71-repair-20261206/position-reference-audit-v2-functions.json

| Subsystem | Disposition |
|---|---|
| Login and saved position | Existing compatible bounds and world validation retained from WORLD-POSITION-PARITY-V15-V21-2026-12-07.md. |
| World transfer, revival and PK saves | Existing target admission, revival mode separation and independent saved/ground world positions retained. Added descriptor checks before accepting invalid replacement locations. |
| Ground and flying collision | Fixed Z clipping against world height; preserve original V5 margin and collision behavior; restore the original axis on rejected terrain; reject invalid inputs. |
| Destination and action state | Reject missing/deleted/cross-world target; clear stale destination. Validate destination position/range, forced correction position and finite motion inputs before state mutation. |
| Party/proximity | Require same world; use finite nonnegative ranges and double-precision distance in IsValidArea. Guard object model and world references. |
| Client/server position messages | Validate archive reads, world, coordinates, movement deltas and flight angles; keep V5 wire layout and existing anti-cheat. Release project lock on existing destination mismatch branch. |
| World streaming and terrain | Validate descriptor and read bounds, protect terrain/height/water pointers, use checked landscape access. |
| Respawn placement | Validate generated and fallback positions before converting/querying terrain. Preserve native respawn pools and event rules. |
| Ships and pathing | Reviewed relevant files; retain native movement engine and existing ship rules. Connected ship and path traversal still needed. |
| V11+ object rotation (V15 __FIX_ROTATE) | Uses roll-angle state absent from V5 object layout; not a drop-in repair. Preserve V5 geometry and serialization. |
| V11+ mesh collision (V15 __FIX_COLLISION / V21 SlideVectorXZ2) | New long-segment branch accepts signed ray distances, changes the intersection rule and scales movement. Do not copy without a V5 mesh/unit and obstacle regression. |
| Flying event loot (__BUGFIX_0326) | Later event loot direct-to-inventory behavior; not general position validation and would alter V5 drop semantics. Preserve native event behavior. |
| Variable MPU, layered/instance worlds, newer respawn pools and movement prediction | Version-specific architecture; do not transplant newer layouts, packet formats or game rules into original V5. |

This is a comprehensive targeted scan, not proof that every possible difference is a bug or that every position issue is eliminated. Retest actual maps, flight, corners, collisions, respawn, teleport, revival, party proximity and save/relog. The new pet path, diary layout and marker behavior also require connected verification.

## Validation

Native source/resource edits applied to the canonical Original root; preimages and exact SHA-256 changes recorded in the local pet-quest-position-v2 report. Regression suites exercise actual native helpers with isolated actors, not a live client/world. The build uses up to 16 compiler workers where supported and serializes the outer dependency-sensitive project sequence. Resource rollback preimages are separate from the ten executable backup.
