# Phase 06 — B067 connected local acceptance

## Already observed

- Both B067 Release/Win32 executables built.
- WorldServer and Neuz reported the pinned native JSON bundle at startup. Seven servers and Neuz passed 240/240 responsiveness observations during the startup check, with no startup error logs.
- The character entered the world, moved, fought a Small Aibatt, reached level 2, and opened inventory, quest, skill and character panels.
- Following a user-performed logout and fresh login, level 2, two unspent stat points and visible inventory contents remained.
- The user reported later manual gameplay checks were working; individual steps were not itemized.
- The 12 planned deployed B067 files still match their hashes. The saved rollback inputs passed an offline package audit; rollback was not executed.

## Completed full restart check — 2026-12-02

The user closed Neuz normally. The assistant then verified exact B067 ownership for the seven servers, captured the read-only character/inventory/bank fingerprint, and requested normal window closes in reverse order. All seven exited with code 0; none was forced; the fingerprint remained unchanged. Evidence: `Evidence/restart-shutdown.json`.

The same B067 binaries restarted in the recorded order. WorldServer was ready in 4.020 seconds and Neuz in 5.176 seconds. Both native JSON receipts matched the new process IDs, 30 samples yielded 240/240 responsive observations, and the selected fingerprint remained unchanged. Existing error logs were preserved; none changed during startup, and no `errorseq.txt`, `eh.log`, or `error.txt` appeared. The original `json-runtime-startup.json` was not overwritten. Evidence: `Evidence/restart-json-runtime-startup.json` and `Evidence/RestartPreflightLogs/`.

The user then signed in and reported that the same character's level, unspent stat points, and inventory/bank state were correct. This post-login state is user reported, not independently inspected by the assistant. A final read-only check found all eight restarted processes responsive and the 12 planned deployed B067 files matching their approved hashes. The client and servers remain running.

## Gate decision

Phase 06 is **accepted for local B067 QA**. This is a clean restart and same-character persistence result, not production release, multiplayer/load, or exercised rollback acceptance. Phase 07 release hardening is next. The user retains ownership of ordinary live gameplay tests; the assistant performed this restart under the user's explicit authorization in the current chat.
