# PK all-item death-drop transfer status

The PkDropPolicy156/PkGroundDB167 donor is a **pending, inactive candidate**.
Its SQL files and 12 source contracts are retained under `PendingMigrations` and
`Source/Program/_PendingPk` for integration review. No Original project includes
those contracts, no migration has been applied, and normal item/drop behavior is
unchanged.

The donor itself leaves `PKDeathDropLedger156Ready()` false and
`StagePkDeathDrop169()` false. Its B170/B175 audits identify release blockers:
the death snapshot precedes the final defender HP write; a committed drop has no
event-ID indexed ground publication/recovery; and the shared player/pet pickup
path could grant inventory before a durable SQL claim. Enabling all-item drops
now would risk duplication or loss. The newer Original FVS2, socket side rows,
88-slot inventory and EXP Box journal also need one save-owner contract; donor
DB worker code must not be copied over them wholesale.

The pending World wire, DB wire and recovery decoders now accept payload V2
with up to eight sockets while retaining V1's four-socket limit. The new
`PkGroundRegistry178.h` guards duplicate publication, exact-object claims,
same-claim retry after an unknown timeout, and retirement only after both SQL
commit and journal retirement. `Tests/PkGroundRegistry178.cpp` compiled and
ran under MSVC Win32. This is a tested component, not a connected claim path.

`PK_FVS2_BRIDGE_V1_CANDIDATE.sql` replaces the donor's separate PK revision
authority with the Original `EXP_BOX_STATE_V1` revision, and stages drop/claim
identity under the caller's transaction. `PkFvs2Contract178.h` validates the
intended SQL sequence: PK stage, absolute `CHARACTER_STR U1`, V2 socket side
rows, then EXP revision advance or the exact death event.
`Tests/PkFvs2Contract178.cpp` compiled and ran under MSVC Win32.
The candidate SQL targets only the disposable clone. The active Original DatabaseServer now accepts typed
FVS2 PK drop/claim journals. A PK death journal can now include the exact
EXP death tag, session, before/after values, amount and death location. Recovery
reconstructs that tag from journal bytes. The worker executes PK stage + U1 +
V2 socket rows + `EXP_BOX_APPLY_V2` in one transaction for a combined death,
or revision advance for a non-death PK operation, and sends a routed result
only after journal retirement. `Tests/PkFvs2Journal178.cpp` and
`Tests/PkCombinedDeathReplay179.cpp` passed Win32 roundtrip, malformed-death,
job-mapping and checksum checks. The normal Original
DatabaseServer Release Win32 build with Socket V2 and Inventory88 passed
(SHA256 `6069C491BD4F436B3C171912EF69673766FA4948BF3604D5C176F15F6D6B798C`).
The World death producer now selects an exact inventory slot and sends a
post-final-HP projected owner snapshot to the DB packet handler. The DB handler
validates the projection, builds the fenced save, and retries a duplicate packet
against committed SQL identity. World retains the same raw packet for retry
until a committed, journal-retired result arrives. Normal Original WorldServer
and DatabaseServer Release Win32 builds passed with these edits. World now
reconciles the exact item after a retired drop receipt, creates an event-tagged
ground object and advances the owner revision. The locked player/pet pickup
path sends an owner-only claim with a projected recipient snapshot, stable
claim ID and retained retry packet. DatabaseServer validates the one-slot
projection, item hash and active owner row before publishing one PK_CLAIM FVS2
journal. A committed and retired claim result grants the exact item and removes
the tagged object. On owner rejoin, SQL recovery paginates in bounded
eight-row batches and reconstructs still-active tagged objects, with
duplicate-event suppression. No installed runtime
or live SQL was changed; the activation gate remains closed.

World's AddObj queues the object; its ID is assigned on a later tick. The
registry now has an idempotent delayed-ID bind, tested by
`Tests/PkDelayedPublication180.cpp` under MSVC Win32. This is a state-machine
fixture only, not evidence of a connected gameplay test. The fixture also
checks owner-only claim admission and stable-packet retry after a lost receipt.

Disposable clone `FV5ORIG_MIGRATION_QA` on `CIFRAPORTDEV` was backed up with
COPY_ONLY CHECKSUM and RESTORE VERIFYONLY before schema changes. Backup:
`C:\Program Files\Microsoft SQL Server\MSSQL16.CIFRAPORTDEV\MSSQL\Backup\FV5ORIG_MIGRATION_QA_before_pk_fvs2_20261204.bak`,
SHA256 `E16B63D9F2DE46F94872E364035867C9B05F0F553F3005A417B2E58D04A2CB2B`.
The clone received V2 socket schema and the guarded PK FVS2 candidate after
adding the required SQL Server filtered-index SET options. The rollback-only
`Tests/PK_FVS2_CLONE_REPLAY180.sql` passed: eight socket cards, drop revision,
duplicate drop, nonowner rejection, owner claim, claim revision, duplicate
claim, nine active drops over two recovery pages, and rollback. Postcheck:
4 character rows, 4 EXP state rows, 0 PK rows,
0 V2 socket rows. This is SQL procedure evidence, not a connected death/pickup
test.

Before activation, run a connected disposable-stack death, receipt, pickup and
restart test; verify ordinary, equipped, protected, quest, virtual, socketed
and full-inventory cases, plus duplicate/stale packets and an unknown receipt.
Each owner-recovery packet is capped at eight rows and uses the last event ID
as the cursor for the next page. No live PK schema has been applied. Keep the live database untouched
until the connected gate passes.

## Original activation checkpoint, 2026-12-04

The preceding paragraph describes the earlier pending state. The current
Original-only target has the guarded `PK_FVS2_BRIDGE_V1_ORIGINAL.sql` applied to
`CHARACTER_01_DBF` on `CIFRAPORTDEV`. A fresh COPY_ONLY CHECKSUM backup passed
RESTORE VERIFYONLY before migration and was copied to
`Database/Backups/CHARACTER_01_DBF_before_pk_fvs2_20261204_031301.bak`.
Both copies have SHA256
`144D14B2495B8175692527254412D4BC2089E708E64815E8C22A3266CD7F7331`.
Postcheck preserved four character rows and four EXP rows; PK rows remain zero.

Original source enables `PKDeathDropLedger156Ready()` for controlled Original
gameplay QA. Positive EXP earned since the last save is carried in
the same PK_DROP journal and SQL transaction as the item removal. A negative
unlabelled EXP delta is rejected. `Tests/PkJournalGain181.cpp` passed a Win32
journal encode/decode and rejection fixture. A failed post-commit client item
application forces database rejoin. WorldServer and DatabaseServer Release
Win32 compile checks passed. No installed binary was changed by this step.

The player-kill context is now independent of `m_bLastPK`: item staging checks
the actual attacker player ID against the murderer ID assigned by `SubPK`.
The item reservation retains the original death site and waits through the
existing earned-EXP save and tagged revival death save. Only after the death
save commits and retires does World rebase the reservation to the committed
revision and dispatch the item drop projection. The old post-final-HP dispatch
was removed. Ordinary save retries run before a waiting PK packet, avoiding a
lost-receipt deadlock. A stale death save or failed item projection forces SQL
rejoin without removing the live item. `Tests/PkRevivalOrder181.cpp` and
`Tests/PkJournalGain181.cpp` passed Win32 fixtures. The rollback-only
`Tests/PK_REVIVAL_ORDER_CLONE181.sql` passed on `FV5ORIG_MIGRATION_QA`: gain
0→100, death 100→90 with an EXP Box amount of 3, then an additional gain to
95 in the PK item drop at revision 2; final revision 3 and rollback verified.
The World and DatabaseServer normal Original Release Win32 clean rebuilds
passed. The gate was enabled in source after this audit. Installed binaries
remain under the root coordinator's controlled promotion; connected gameplay
acceptance remains open.

Connected acceptance remains open: player-caused chaotic death, committed
receipt, owner-visible ground item, owner claim, ordinary/equipped/socketed
items, restart recovery, stale/duplicate receipt and full inventory. Run this
against the Original runtime, with the existing backup and server save logs
available for rollback and diagnosis.

The final eligibility audit confirmed the active selection scans all occupied
inventory and equipment slots without filtering charged/protected, quest, or
virtual item kinds. An item remains exact in its serialized payload, SQL row,
and pickup even when it has no ground model. `II_WEA_HAN_HAND` (11) and the
Baby Basque cage (30051) lack `mdlDyna.inc` entries in all paired resource
trees, so their ground display now uses the existing v5 `GenMatSuitbox` item
model (ID 502). The model parity validator and `PkGroundVisual181.cpp` passed;
normal Original WorldServer Release Win32 compiled. Visual and pickup behavior
for those items still needs connected gameplay verification.
