# Gameplay behavior register
Paths below are under Program. Conditional source branches are not live-rate verification.
| Domain | Evidence | Behavior |
|---|---|---|
| Combat | WorldServer/AttackArbiter.cpp:125,211,251,631; _Common/MoverAttack.cpp:1678 | Validate, calculate physical/magic/skill damage, modifiers, HP and death |
| Progression | _Common/MoverParam.cpp:1270,1147 | PXP pool, EXP thresholds, level and skill EXP |
| Solo EXP | _Common/Mover.cpp:5404 | Player above monster +1/2:70%, +3/4:40%, +5+:10% in inspected branch |
| Party EXP | _Common/Mover.cpp:5296,5511,5548,5658 | Nearby members, 64-unit radius, level gap below 20; level or contribution weighting |
| Drops | _Common/Mover.cpp:6871,7290,7430 | Contribution owner, outer eligibility penalty and independent generator; Clockworks exception |
| Penya | _Common/Mover.cpp:431 | Signed balance arithmetic concern |
| Death | _Common/Mover.cpp:4452,6773 | EXP penalty and recovery by level, conditional modifiers |
| PK/PvP | _Common/MoverAttack.cpp:2020 | Region, guild, party, job, karma, state restrictions |
| Trade | WorldServer/DPSrvr.cpp:737-1304 | Mutual confirmation, capacity/funds checks, sequential transfers |
| Inventory | _Common/Item.h:191,535,831,1008 | Indexing, stacking, temporary deserialization |
| Quest | _Common/ScriptLib.cpp:810,1035,1366 | Conditions, rewards and deductions |
| Enhancement | WorldServer/DPSrvr.cpp:7984 | Legacy probability table conditional |
| Banking | WorldServer/DPSrvr.cpp:4779 onward | Separate guild/personal paths |
Global rates default 1x in CProject: monster EXP, drops, gold, skill EXP. Effective live values unknown. MAX_LEVEL 150 and EXP table capacity 200 do not prove reachable level. Intended 110 cap requires characterization before modification.
Preserve V5 rules; no later-version mechanics by accident.
