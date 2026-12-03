# Follow-up gameplay/configuration results

Applied only to repair/; original extracted/ and original archive untouched. No game or SQL service started.

## Deployment/configuration

- Applied the previously staged working-directory-safe `Run/Client/StartNeuz.bat` (`start "" /D "%~dp0" "%~dp0Neuz.exe" sunkist`).
- Copied six verified NeuzD.dll overlay files into the five Program service folders and shared Resource folder. All six SHA-256 values were verified against the existing client NeuzD.dll before copying. Exact relative paths, sizes and hashes: work/followup-gameplay-files.json. Export compatibility was checked by the dependency worker, not inferred from filenames.
- Commented five unsupported World INI keys (DROPITEM_REMOVE, GUILDCOMBAT, RECOMMEND, GUILDCOMBAT1TO1, ARENA), explained compile/implementation dependency, and documented that supported feature switches are enabled by token presence rather than numeric value. Kept existing consistent local addresses and credentials; no target topology guessed.
- Corrected the configuration report: account INSERTs are stored-procedure statements, not proof of seeded player accounts. The old I1 read many BASE_VALUE fields but also hardcoded character/inventory values; it did not consistently consume every template field.

## New user-selected minimal starter profile

Created Tools/generate_starter_profile.py, Tools/minimal-starter-profile.json, Tests/run_starter_profile_tests.py and STARTER_PROFILE.md. Persistence owns Database SQL integration and per-character serial assignment.

The canonical new design supplies all64 BASE_VALUE fields for male/female level1 Vagrants, stats15, gold0, HP230/MP63/FP32, persex preview practice gear, Vagrant joblevel1, three basicVagrant skills, empty bank/taskbars/quests, ordinary authority and no adminmode/food. Source jobItem entries and numeric initialization/formulas are evidence for the design; it is explicitly not a recovered original database template. Live creation had not been demonstrated on supplied SQL and no authoritative complete BASE_VALUE export was found.

Production C++ fragments are extracted afresh and compiled for actual World+Database feature-header roles, including actual inventory and skill text writers/parsers and container Clear/DoEquip. Current activeconsts: inventory68=42bag+26equipment, bank42,43skillentries,16joblevels. Integration review corrected headerorder and the Vagrant job-level relation before final regeneration.

Template-only serial markers -1001..-1004 occupy the real serial field. Persistence rewrites them before inserting characters using a bounded shard/player/gear deterministic namespace; native tests cover distinct positive results across boundary sample shards/players/gears. Zero serials would not be repaired by ordinary login, so the new design does not rely on that assumption. No global uniqueness guarantee against unrelated legacy random serials is claimed.

## Tests and remaining limits

- Native starter fixture:1331checks per role, both roles identical, fresh generated JSON matches canonical. Tests validate actualsource item/skill roundtrips, indices, joblevel, vitals, bounds/serial placement and64field SQL schema coverage.
- Actual starter test runner is Tests/run_starter_profile_tests.py; temporary output only Build/StarterProfile. It does not mutate SQL/Run/canonical files.
- Six overlay DLL hashes match the existing client library. Launcher/config reviewed statically; no launcher/game execution.
- Full project/release validation and SQL parser tests are owned by build/persistence workers and reported separately.
- Live SQL installer execution, two-sex character creation, save/relog, starter item trade and client reconciliation remain acceptance tests. Fail-fast guards do not substitute for installing/validating the actual new profile data.
