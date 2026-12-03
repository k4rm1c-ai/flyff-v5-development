# Four additional semantic resource formats

`semantic_four.py` reads `Constant.inc`, `expTable.inc`, `jobItem.inc`, and `etc.inc` from explicit byte inputs. It produces compact JSON records with named fields, source line, and byte spans, plus a separate immutable `.source` sidecar for exact export. The [machine-readable schema](semantic_four.schema.json) gives AI tools the API, record keys, allowed edits, loader references, and pending checks.

The copied Client and Server versions are byte-identical. `test_semantic_four.py` passed exact-byte roundtrip for all four (20, 619, 10, and 34 parsed records respectively), UTF-16LE `etc.inc` editing, rate editing, source hash rejection, and newline rejection. The test creates only disposable temporary import files. No runtime, source, or SQL file was edited.

This is a parser and draft codec, **not** a native-loader acceptance result. In `expTable.inc`, only loader-grounded fields have typed edit support; unknown section-specific columns remain visible as `token_N` and fail closed for edits. Symbol links from starting items/jobs to other resource files require bundle validation. The Studio UI still needs to expose these four formats with contextual field help and reviewable diffs.
