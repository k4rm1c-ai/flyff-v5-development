# V3 narrow trade guard results

Applied only the two approved guard ideas to `repair/Source/Program/WorldServer/DPSrvr.cpp`. No V15 feature, SQL, resource or packet-format change was made. The frozen V2 package and original extracted files were not edited.

## Changes

- `OnTradePut` now rejects quantity below one immediately after archive decoding, before item/property lookup. It no longer turns that input into an offer of one. Valid positive quantities retain the existing cap at the owned item count.
- `OnTradePut`, `OnTradePull`, `OnTradePutGold`, `OnTradeClearGold`, `OnTradelastConfrim` and `OnTradeOk` recheck both participants' live status after reciprocal player/world/state validation and before the next mutation. This defends the interval after an invitation was accepted.
- `OnTradeCancel` was deliberately unchanged. Valid dead players can still cancel and release both sides' item reservations, offered gold, peer links and confirmation flags. Death rejection does not automatically cancel an existing trade; cleanup remains a separate operation.

All six edited function bodies are inventoried, with before/after hashes and current line anchors, in `work/v3-trade-change-manifest.json`. The cancellation body matches its pre-change copy. Original source encoding and CRLF were preserved.

## Client and cleanup trace

Independent source review found no valid zero-quantity shorthand: `Neuz/DPClient.h:152` defaults the quantity to one; `WndTradeCtrl.cpp:355` uses that default; `CWndTradeGold::OnChildNotify` in `_Interface/WndField.cpp:4672–4674` clamps values below one before sending, and lines4727–4733 cap to owned quantity before `SendTradePut`. The sender writes the supplied quantity unchanged (`Neuz/DPClient.cpp:7231–7233`). Rejection therefore preserves those normal positive UI flows.

`CMover::OnTradeRemoveUser` clears both sides' state (`_Common/MoverParam.cpp:3544–3575`); a direct disconnect-path caller was found in `WorldServer/DPSrvr.cpp:525`. No direct death caller was established in the reviewed paths. The change is described as defensive state revalidation, not as proof of a demonstrated exploit or automatic death cleanup.

## Native regression tests

Added `repair/Tests/run_trade_regressions.py`. It extracts the **complete current bodies of all seven handlers**, including the full final-confirm exchange routine, and compiles them with the actual `_Network` CAr header/implementation. User lookup, inventory storage, snapshots and database-log output use in-memory adapters; the test starts no game, SQL or client process.

Result: **68 checks passed across38 cases**, covering:

- Zero and negative quantities leave all trade/item/gold/notification state unchanged and perform no property lookups.
- Valid positive quantities and the existing owned-count clamp still reserve and notify correctly.
- A truncated real-CAr quantity payload changes nothing.
- Either participant dead at each of the six mutating transition handlers prevents changes, for both relevant partner-confirmation states.
- Existing offered gold remains reserved when a dead-player clear-gold request is rejected; full cancel remains available.
- Valid live item put/pull, gold put/clear, first/second OK and final confirmation retain their intended state transitions.
- The complete final-confirm handler transfers reserved quantities and offered gold, clears trade state and emits its database log to the fixture sink.
- Cancellation after either or both players die releases both item reservations, both gold offers, peer links and all confirmation flags, notifies both players and emits no exchange log.

Two temporary negative controls were compiled under Build only. Restoring the old quantity-normalization behavior fails the invalid-quantity test. Removing the new death guards fails the dead-transition test. Exact diagnostics are in `work/v3-trade-negative-controls.json`; these controls did not edit production source.

## Limits

This fixture executes the actual handler control flow and actual archive codec, but its inventory and I/O adapters do not replace live game, collision, SQL durability or client-snapshot acceptance tests. The existing item-exchange algorithm, gold arithmetic and persistence semantics were not broadened or redesigned. Full WorldServer build/release validation is reported separately by the build worker.
