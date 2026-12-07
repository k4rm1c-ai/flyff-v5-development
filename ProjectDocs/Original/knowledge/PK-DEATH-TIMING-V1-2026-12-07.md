# PK death-time item dispatch

## Connected observation
Build 8f6e061f recorded two item reservations at 15:53:30 and the first durable drop commit at 15:53:42, after revival EXP loss resolved. The next death at 15:55:01 likewise did not dispatch items until 15:55:13. Penya appeared immediately. Four later claims committed and Iblis shut down gracefully. Build 104e134b subsequently separated ground location from character save location; its connected position retest remains pending.

## Native ordering correction
- Complete the original V5 combat death, including final HP assignment, and request an ordinary character save on the next scheduler tick if PK item reservations exist.
- Permit that exact death-generation inventory/EXP baseline through the unsent reservation gate. The baseline marker is armed to a specific save revision and consumed only by its matching terminal result.
- Dispatch reserved items serially after the exact successful baseline commit while the owner is still dead. The death record remains awaiting revival EXP loss; item removal and ground publication still require committed SQL and journal retirement.
- If revival or dead-character logout resolves EXP while an item removal is in flight, preserve unsent reservations and finish the normal tagged EXP save before dispatching further drops. Original revival EXP formulas and EXP box lifecycle are unchanged.
- Allow reservations during an outstanding ordinary save, but not during an unresolved item/EXP claim or final logout. A pre-existing save is not the new death baseline.
- Prevent consumption of an exact reserved resurrection-scroll item while its removal is pending.
- No SQL schema, quest definitions, map resources or client packet changes.

## Validation
Eight selected suites passed; resource gate 84/84. PkDeathDispatchV1 compiled the actual baseline and reservation helpers on x86 and x64: 416 assertions per architecture, including exact receipt identity, dead/quick-revival/logout states, and two sequential reserved drops. This is isolated regression evidence, not live timing or persistence acceptance. A drop that fails durable admission still follows the previous retry/reconciliation path; failure must not manufacture a receipt or remove a live item. First-click pickup auto-retry, NPC town/map navigation, and connected position testing remain open.

## Connected acceptance
On Iblis, kill the -50000 karma character and leave them dead: both reserved item drops should commit and appear at the death location without revival. Then test fast Lodestar, resurrection, disconnect while dead, first-click pickup and inventory after relogging; verify original EXP loss, exactly-once PK ledger rows, empty journals and graceful shutdown. Check current character world/position separately from ground coordinates.
