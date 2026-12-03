# Linked text and ID resource editor foundation

`linked_text_codec.py` provides a read-only semantic view of `textClient.inc` and `defineText.h` from either side of the copied QA runtime. It is a standalone foundation for a Studio form, not a deployed resource change.

## What each field means

| Field | Meaning | Example |
| --- | --- | --- |
| `id` | Stable text identifier shared by the text table and `defineText.h` | `TID_APP_NAVIGATOR` |
| `defines.value` | Numeric C/C++ identifier used by source code | `1` |
| `languages.ENG.value` | English text shown to players | `Navigator` |
| `languages.KOR/JAP/CHI/THA/TWN.value` | Other language variants | `네비게이터` |
| `start`, `end` | Byte offsets for one value in the original UTF-16LE file | Internal editor metadata |
| `sha256` | Source version check before rendering a draft | Internal editor metadata |

The text resource is UTF-16LE with a byte order mark. The ID header is byte-preserved. Editing a language value in memory changes only its UTF-16LE value span, retaining the original BOM, line endings, spacing, comments, and all other languages. The codec rejects stale sources, duplicate edits, and multiline values. It does not write either runtime file.

## Current source check

The copied Client and Server each contain 1,237 text entries and 1,245 active `TID_` definitions. No duplicate text IDs were found. Eight definitions currently have no text entry: `TID_GAME_NOLEADER`, `TID_GAME_UNABLESHIELD`, `TID_HOTKEYHELP_K`, `TID_QUEST_EXP2`, `TID_QUEST_EXP3`, `TID_TIP_RESKILLPOINT_FREEPOINT`, `TID_TIP_TASKBAR`, and `TID_TOOLTIP_ALLSTAT`. These are reported as existing linkage gaps; the codec does not invent text or renumber IDs.

## Example for Studio integration

```python
import linked_text_codec as text

view = text.inspect("Client")
original = text.source_path("Client", text.TEXT_NAME).read_bytes()
draft = text.render_text_draft(original, view["text"]["sha256"], [{
    "id": "TID_APP_NAVIGATOR",
    "language": "ENG",
    "old_value": "Navigator",
    "new_value": "Navigator Test",
}])
```

The caller should present a source diff and run the usual resource validation before any separate promotion. Run `python -m unittest test_linked_text_codec.py -v` for the byte-roundtrip, edit-isolation, and stale-draft checks.
