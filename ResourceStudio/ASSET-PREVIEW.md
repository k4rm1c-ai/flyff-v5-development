# Read-only asset preview module

`asset_preview.py` accepts a path that the Studio has already resolved through its resource registry and that entry's SHA-256. It rejects a changed file or a file larger than 16 MiB. Images are decoded at a 32-million-pixel maximum and returned as a PNG thumbnail no larger than 384 × 384 pixels. Supported image types are DDS, TGA, BMP, PNG, JPEG and GIF. WAV files return channel count, sample rate and duration. MP3 and OGG receive only file metadata until a bounded parser is available.

The module does not write source assets. The user interface route is pending integration while the gameplay-format editor is modifying the same app files. A route should look up the file in `catalog/files.jsonl`, pass its catalog hash into `preview()`, and return the resulting data URL only for images. It should never accept an arbitrary client-supplied filesystem path or hash.

Validation against the copied runtime passed for `Icon/icon_ability.dds`, `Char/char_Achaben.TGA`, and `Sound/AbBigFan_Fast.wav`; a mismatched hash was rejected. This is an asset viewer, not a pixel/model/effect editor or a native loader check.
