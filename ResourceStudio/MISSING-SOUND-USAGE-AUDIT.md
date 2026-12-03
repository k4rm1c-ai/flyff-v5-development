# Static reachability of missing WAV mappings

Original Neuz loads `Client/sound.inc` during startup (`Neuz.cpp:549`). `CSoundManager::LoadScript` stores symbol-to-filename mappings without opening each WAV. `CSoundManager::Play(int)` later resolves a chosen mapping to `Sound/<filename>` (`_DirectX/dsutil.cpp:20-37`), so a missing WAV can fail only when that sound is requested. This source path does not provide a trace of which sounds were played in a live session.

The repeatable audit in `audit_missing_sound_usage.py` examined all 328 nonempty mappings whose WAV basename has no file under Original `Client/Sound`. It scanned current `Source/Program` C/C++ source for direct symbol mentions and top-level Client text resources for symbolic references, excluding `sound.inc` and definition headers themselves.

| Static evidence class | Missing mappings |
| --- | ---: |
| Direct `Source/Program` symbol mention | 0 |
| Client gameplay resource symbol mention | 4 |
| No direct mention in those two scanned scopes | 324 |

The four resource-linked cases are `SND_ITEM_GNEATFOOD` in `propItem.txt` and `SND_NPC_POPCRANKIDLE1`, `SND_NPC_SCOPICONIDLE1`, and `SND_NPC_SYLIACAIDLE1` in `propMover.txt`. The other 324 may be unused, invoked indirectly by numeric ID, referenced in binary resources, or used by a path outside this static scan. None should be deleted based on this result alone. There has been no runtime audio trace, no replacement, and no fabricated WAV. Detailed filenames and source-file matches are in `MISSING-SOUND-USAGE.json`.
