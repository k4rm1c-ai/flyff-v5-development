# V3 trade guard independent review

Read-only review limited to the two approved V5 trade changes: rejection of nonpositive offered item quantities and repeated participant death checks at trade transitions. No source was edited by this reviewer. This does not audit or claim to repair the complete trade transaction model.

## Client quantity compatibility

No intended zero-as-one shorthand was found in the supplied client send paths:

- `Neuz/DPClient.h:152` defaults SendTradePut's quantity to 1 under the active item-count format; the alternate declaration at 154 also defaults to 1.
- `_Interface/WndTradeCtrl.cpp:355` uses that default for a single-item offer.
- The quantity dialog converts input at `_Interface/WndField.cpp:4672` and normalizes input below 1 to 1 at 4673–4674, before the trade send at 4733. It also caps the quantity to the owned item count at 4727–4729.
- `Neuz/DPClient.cpp:7231`–7233 serializes the supplied quantity directly. The wire shape has not changed.

The server's new rejection of an explicit nonpositive item quantity therefore does not remove a documented sender shorthand. A malformed or stale request that actually reaches the server with zero/negative quantity is now ignored instead of becoming an offer for one item.

## Guard placement and boundaries

The six updated handlers are OnTradePut, OnTradePull, OnTradePutGold, OnTradeClearGold, OnTradelastConfrim, and OnTradeOk. Each repeats `pUser->IsDie() || pTrader->IsDie()` after existing valid-object, common-world and reciprocal-trader conditions and before changing trade state, quantities, reservations, gold offers or sending transition snapshots. The final-confirmation handler checks the peer as well as the requester before entering its existing item/gold commit body. Trade initialization already checks both participants in CanBeginTrade.

OnTradePut rejects `nItemNum < 1` immediately after decoding, together with the existing archive-overrun preflight, before item/property lookup, writing the offered item's reservation count or inserting it into the offered-item array. Existing positive quantity and upper-bound behavior remains in its existing path.

These are handler-boundary checks. They do not establish an atomic lock across every gameplay/death event or rewrite the existing multi-step transfer implementation.

## Cancellation, death and reservations

OnTradeCancel remains unmodified relative to the archived v2 repair and has no death guard. This was independently compared against `outputs/FlyFF-V5-Repair-Overlay-v2.zip` using `work/check_trade_v2_cancel.py`; the existing `ar.IsOverrun()` payload preflight was already present in v2. A valid reciprocal same-world trade can still be cancelled when either participant has died. Its existing body resets both participants' offered item reservation counts and pointers, offered gold, peer pointers, OK state and final-confirmation state, then sends cancellation updates.

`_Common/MoverParam.cpp:3544`–3575 implements OnTradeRemoveUser with corresponding two-sided cleanup. The direct server caller found is `WorldServer/DPSrvr.cpp:520`–527 on user removal/disconnection. The client also sends cancellation in `_Interface/WndWorld.cpp:4271`–4285 when the player is no longer standing, and through ordinary trade/confirmation cancel controls (`WndField.cpp:5170`–5172, 5429–5432). This bounded trace did not establish a direct server death-event call to OnTradeRemoveUser.

A rejected dead-participant packet intentionally leaves an already-existing offer unchanged; it neither creates a new reservation nor performs an implicit cancellation. Reservation release remains available through the unblocked cancellation and existing removal cleanup paths. It would be inaccurate to describe the patch as automatically cancelling every trade at the instant of death, or to claim a live death/cancellation playthrough was completed.

## Validation status

Independently inspected and reran `repair/Tests/run_trade_regressions.py`: **68 checks passed across 38 cases**. The runner extracts the complete seven production handler bodies, including the full final-confirmation implementation, and compiles them with the production CAr implementation. Inventory, object lookup, snapshot notifications, and the database-log sink are in-memory adapters; controlled feature gates make the fixture compilable. This is not a full native server or real inventory/database transaction test.

Meaningful coverage includes:

- Quantities -32768, -1 and 0 leave trade/inventory/gold/notification state unchanged and perform no item-property lookup; positive 1/3/50 offers retain the existing owned-count cap and notify both sides. Truncated quantity payloads are rejected through real CAr.
- Each of the six guarded transitions is tested with the requester dead and the peer dead, and with the other participant's confirmation state in both positions. State comparison includes every fixture inventory slot, item reservations, trade pointers, gold/offered gold, confirmation flags, notifications, and the DB sink. The final-commit branch is therefore tested for no effects when the peer is already dead, rather than only testing the first confirmation.
- Cancellation after requester death, peer death and both deaths releases both participants' reserved items, slots, gold, peer links and both confirmation flags, notifies both, and emits no transfer/log operation. Rejected dead-participant gold-clear requests leave the existing offer unchanged until full cancellation.
- Normal live offer/pull, gold offer/clear, OK prompts, and the full two-party final confirmation still pass. The live final-confirmation fixture transfers the expected item counts and gold and clears trade state.

Two independent mutation probes were staged **only in generated fixture copies under Build/TradeMutation**, via `work/check_trade_mutations.py`. Removing the quantity check while retaining archive preflight compiled successfully but failed case 1 (`nonpositive quantity changes nothing`). Removing the six alive checks compiled successfully but failed case 8 (`either death blocks offer/gold/confirmation transition without changes`). Both test exits were 2 as expected; the real Source and Tests file hashes were unchanged. These controls establish that the regression suite detects removal of the new behavior, rather than merely passing compatible fixture setup.

No additional concrete blocker was found in the two approved guards or their cancellation behavior. Ready for source/content freeze. Full project build results remain the build worker's responsibility. No live client/server, SQL connection, gameplay session, or real death/trade playthrough was run during this review.
