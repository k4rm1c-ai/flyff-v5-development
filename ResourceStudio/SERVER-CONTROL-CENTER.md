# Original Server Control Center

Open `/server-center` in the local Resource Studio. The page reads the seven
Original server processes, VoiceRelayServer, and Neuz using their exact installed
executable paths. Process presence is a readiness signal, not a gameplay test.

Start and stop have two explicit steps. Preview runs the canonical Original
script with `-PreflightOnly`, then displays the script path and expected effect.
Run uses a single-use token valid for 60 seconds, rechecks process state, and
calls only `scripts/start-original.ps1 -NoClient` or `scripts/stop-original.ps1`.
The latter delegates to `Stop-OriginalGracefully.ps1`: it refuses any open Neuz,
closes seven server windows in save-safe order, waits for exits, and never
force-kills a game server. Voice relay stops only after those servers close.

Server actions require a local same-origin POST and the Original profile. A
missing process inventory, a copied same-named process, a missing binary, an
already running stack on start, or an open client on stop fails closed. Results
are shown on the page; a failed or partial start is not automatically rolled
back. The operator must inspect it before another action.

Run `python -m unittest test_server_control.py -v` from ResourceStudio for the
guard and token tests. These tests inject a fake process/script runner and never
start or stop the game.
