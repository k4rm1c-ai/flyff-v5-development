# Linked sound JSON

There is no `propSound.inc` in this v5 source. Neuz loads `Client/sound.inc` at `GameSource/Program/Neuz/Neuz.cpp:549`, while numeric sound and voice IDs are defined in `GameSource/resource/defineSound.h`. `sound_links_json.py` builds a read-only index across those files and the copied QA audio asset manifest. It also creates byte-exact JSON line envelopes for the header and sound script. The native files remain untouched.

The current copied QA pair has **1,349** `SND_`/`VOC_` defines and **1,206** script rows. Every script symbol has a define; **144** defines lack a script row. Of the script rows, **701** filenames match one client audio content hash, **326** have no matching cataloged audio filename, **179** deliberately have an empty filename, and none match multiple different content hashes. One numeric define ID, **2042**, is shared by `SND_NPC_KERNIDLE1` and `SND_NPC_WORMVEDUQUEATK1`; this may be a legacy alias or collision and needs loader/gameplay review. Matching uses case-insensitive filename and reports every candidate path; it does not prove playback or resolve script-relative search rules. No identifier or audio file was changed.

`Json/defineSound.h.json` and `Json/sound.inc.json` preserve all source lines, spacing, encoding, BOM and line endings. `Json/SOUND-LINKS.json` contains the numeric IDs, script filenames, asset hashes/paths and missing/ambiguous flags. Reconstructing an unchanged envelope yields the exact original bytes. The header is compile-time input, so edits require a native build and a client sound check; the JSON view alone does not activate changes.

From `ResourceStudio/`, set `FLYFF_REPAIR_ROOT` to the local repair project and run:

```powershell
python -m unittest -v test_sound_links_json
python sound_links_json.py --script "<repair>/RefactoringWorkspace001/FullDbClone175/RuntimeBase/Client/Client/sound.inc"
```

The checked-in output is tied to the B238 source and copied QA resource hashes. If either changes, regenerate and review the report before using it to edit sounds.
