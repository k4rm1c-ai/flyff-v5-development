# Six gameplay resource editors

`semantic_six.py` provides structured JSON inspection and guarded draft edits for:

| Resource | Loader in B230 source | JSON records | Editing model |
|---|---|---|---|
| `propItemEtc.inc` | `LoadPiercingAvail` | `piercing_item`, `piercing_bonus` | item define and bonus tokens |
| `propMoverEx.inc` | `LoadPropMoverEx` | `mover_block`, `call` | mover define and recognized call arguments |
| `propDropEvent.inc` | `LoadDropEvent` | `call` | `DropItem` arguments |
| `propKarma.txt` | `LoadPropKarma` | `table_row` | loader column fields |
| `propMotion.txt` | `LoadMotionProp` | `table_row` | loader column fields |
| `propTroupeSkill.txt` | `LoadPropItem` | `table_row` | item and skill fields |

Five resources have a UTF-16LE BOM. `propMoverEx.inc` uses a single-byte encoding. Inspection keeps byte spans into the original file, preserves the source hash, and reports Client/Server pair parity. Draft edits replace only the chosen field span and preserve every other byte. They require the hash returned by inspection and can write only under `ResourceStudioCurrent231/Drafts`.

Example:

```python
import semantic_six as studio
document = studio.inspect("propMotion.txt", "Client")
record = document["records"][0]
draft = studio.draft_edit(
    "propMotion.txt",
    [{"line": record["line"], "field": 1, "value": record["fields"][1]["value"]}],
    document["sha256"],
)
```

The same-value draft must be byte-identical to the source. `draft_pair` stages the identical edit for both Client and Server only if the inputs are already identical and match the inspection hash. Editing is not equivalent to gameplay validation: table values and call arguments still require loader-specific range and define checks before deployment. `propMoverEx.inc` has nested AI script syntax; the initial editor exposes recognized calls and mover block keys while retaining the rest verbatim. The parser masks block and line comments before identifying calls. No runtime or SQL file is changed.
