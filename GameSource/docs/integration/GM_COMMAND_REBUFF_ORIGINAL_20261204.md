# Original GM command transfer: rebuff and donor audit

## Implemented in Original source

- `/rb self` or `/rb <online character>` applies the nine V15 Assist and three Ringmaster support buffs through the existing authenticated CoreServer actor/target route.
- `/rball` applies the same set to online players. CoreServer routes only to active command sessions and responds with the number requested.
- `/removebuff` (`/rmb`) and `/removebuffall` (`/rmba`) preserve the prior explicit buff-removal behavior.
- Missing skill definitions and buffs already present on the target are skipped. All 12 selected skills have the requested level (20 or 10) in Original `propSkillAdd.csv`.
- The WorldServer sender requires GM authority and current actor session/revision. CoreServer verifies the actor route and routes to online targets; the recipient WorldServer rechecks target session/revision before applying.

## Donor command inventory

The V15 registry contains 212 named commands, V21 235, and Original v5 134. The missing names include donor systems not in v5 (housing, elections, arena events, pocket items, pet leveling, dungeon layers). They require separate source/data ownership before activation. Existing Original `/sulvl`, `/sujob`, `/sujoblvl`, `/sys`, `/aroundkill`, `/kill`, `/pushpower`, `/saveall`, and Moon commands were left intact.

## Build and connected QA

Normal Original Release|Win32 CoreServer and WorldServer builds passed into `Run`; installed binaries were not changed during active gameplay QA. After coordinated restart, test GM `/rb self`, `/rb <other online character>`, `/rball`, repeated rebuff without duplicate icons, offline target error, and ordinary-account denial. Also test explicit `/removebuff self` and `/removebuffall` separately.

## Additional Original source audit

- `/sulvl`, `/sujob`, and `/sujoblvl` already route through CoreServer's authenticated batch-summon queue. Argument parsing now rejects extra tokens, job IDs outside `0..MAX_JOB-1`, and levels outside `1..MAX_LEVEL`; CoreServer enforces the same bounds on the packet. Running targets are filtered by their recorded level/job and active session.
- Job-change scroll path exists in `WorldServer/DPSrvr.cpp` using `II_SYS_SYS_SCR_CHACLA`. It validates the scroll, character level/job eligibility, unequipped gear, and refundable skill pool before calling `InitLevel`, consuming one scroll, and requesting a save. The eligibility helper accepts second jobs at the second-job level threshold and valid destination job IDs.
- Death level-down is active in `_Common/Mover.cpp` above level 15. `_Common/MoverParam.cpp` prevents a drop below 15 and changes level/EXP without calling the stat or skill reset path; level 15 itself does not level down.
- Normal Original CoreServer, WorldServer, and Neuz Release|Win32 builds all passed into `Run` after these changes. Installed binaries remain untouched while gameplay QA is active.
