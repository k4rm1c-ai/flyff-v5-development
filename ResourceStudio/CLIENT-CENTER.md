# Client Control Center checkpoint

The first Client Control Center page is read-only and pinned to `FullDbClone175/RuntimeBase/Client`, the copied QA runtime already indexed by Resource Studio. It reports Neuz.exe path/size/hash, exact matching process IDs when process inventory is available, selected UI resource hashes, safe display settings, recent log file metadata, and the CoreJson manifest. It does not read log contents or expose the account value in `neuz.ini`.

`client_center.py` never launches or stops a process. A matching Neuz process proves only executable identity, not login, world entry, or resource loading. The page is a first control-center surface, not a client launcher or build promoter.

Verification on 2026-12-03: Python compiled; a snapshot of the copied client found Neuz.exe, four UI files, six log metadata entries, and no copied Neuz process at that moment. A check confirmed the QA account name and password-setting key were absent from the JSON snapshot. Page JavaScript syntax passed. Browser verification awaits the route integration and a fresh Studio preview process.
