# Original sound mapping editor

The Studio's `audio` grouped JSON contains `defineSound.h` on both Client and Server, plus the Client-only `Client/sound.inc` mapping file. It exposes 1,167 sound symbols, their numeric IDs where defined, the referenced WAV filename, and whether that file currently exists under Original `Client/Sound`.

A nontechnical editor can search `SND_INF_CLICK`, inspect its `InfClick.wav` mapping, and save a draft that points to another **existing** WAV such as `InfOpen.wav`. The Studio writes the changed `sound.inc` and grouped JSON to its Drafts area, preserving all other source bytes and leaving the game folder untouched. Sound symbols and numeric IDs are read only because they are compiled identifiers. A missing replacement file, path separator, identity change, or malformed filename is rejected.

This inventory also exposes existing gaps: 660 nonempty mappings have a WAV file in Original Client/Sound; 328 nonempty mappings refer to an absent filename; 179 mappings are empty (mostly unused or placeholder BGM/sound entries). These are source facts, not proof every missing sound is reached during gameplay. No substitute audio is generated or copied.

Run `python ResourceStudio/grouped_original_json.py export --domain audio`, then `verify --domain audio`. All three native copies totaling 196,288 bytes regenerate byte for byte. Four tests cover exact generation, an existing-WAV edit, missing-file and identity rejection, and the HTTP draft route. Changed mappings still need a native loader and in-game audio check before promotion.
