# EXP Box paired update and QA

Status: source built in `FlyffOriginalV5`; the SQL procedure and matched server
binaries have not been installed in the live runtime.

The standalone procedure was rehearsed on 2026-12-04 against a disposable
restore of the verified Original character backup. Its target and instance
guards rejected a deliberately wrong database name (`sqlcmd` exit 1). The
correct target installed a 16-parameter procedure. A rejected invalid call
returned outcome 3. A same-level death and claim returned outcome 1 for both,
advanced revisions 0 to 1 to 2, and changed the test event from unclaimed to
claimed. A death crossing down one level returned outcome 1 and published an
EXP Box amount of 60 from a 200 EXP loss. Test data was transactionally rolled
back; the disposable database was dropped. No live SQL was changed.

The earlier EXP Box failure had two causes. The standalone FVS2 save journal
rejected EXP death and claim tags, and death at a level boundary made raw EXP
increase when the character lost a level. The updated death record carries
both levels, the previous-level EXP boundary, and the actual EXP loss. The
recoverable box amount remains 30% of that loss. A save made immediately
before the death record now stages the character's predeath level and EXP
together. The SQL procedure verifies the after-level and amount before
publishing the box.

The FVS2 journal accepts EXP death and claim records, recovers old version-one
records, and rejects tampering. The paired WorldServer and DatabaseServer
Release builds and focused journal tests pass. These checks do not replace a
live death, save, restart, and claim test.

## Known claim limit

Collecting a box can itself cross the next level threshold if the player gains
enough EXP after revival. The current producer refuses that claim, keeps the
box visible, and explains the limit in chat. The player can gain the next level
through normal combat and then collect the box. At maximum level, this guard
continues to refuse the claim. A complete fix must make level-up side effects
(`AddExperience`, including points, health, job state and event rewards) durable
in the same idempotent save transaction, or persist a visible remainder for a
split claim. Do not silently award only part of the box.

## Install and live test gate

1. Finish current client saves and close Neuz before swapping the matched
   WorldServer and DatabaseServer binaries or changing SQL.
2. Back up the character database and verify the backup. Apply the updated
   `EXP_BOX_APPLY_V2.sql` to the intended database, then verify its signature.
3. Start the Original servers and client. With a QA character, gain EXP,
   die to a monster, revive, and confirm both an owned EXP Box and its marker.
   Claim immediately, then log out, re-enter, and verify the restored EXP and
   retired box. Repeat with a death that loses one level.
4. Check one replay or retry after the save receipt and verify one applied
   event, no duplicate credit, and no pending journal file.

Do not classify EXP Box as fully accepted until these live checks and the
cross-threshold claim design are resolved.
