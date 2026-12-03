# Isolated draft review

`python draft_review.py Drafts/client.propItem.txt.<hash>.draft` prints the source and draft SHA-256 values and a bounded unified diff. Add `--json` for a machine-readable report. The reviewer recognizes current-runtime hash-named `.draft` files, including `Drafts/SemanticSix/Client|Server/` drafts. It verifies the draft filename hash, uniquely resolves the source within the registry, then checks that the current source still matches its catalog hash. Binary files show sizes and hashes instead of a text diff. It never exports or installs anything.

Existing Baby-pet `.json` drafts and drafts with no unique source identity are refused. A future Studio draft envelope should store side, relative path, original source hash, edit schema version, and change list so every draft can be reviewed without relying on a filename convention. Review success means provenance and bytes are consistent; it does not mean gameplay validation or release readiness.

`python -m unittest -v test_draft_review.py` covers text diff, changed-source rejection, and a bad draft hash.

## JSON contract for AI tools

`--json` emits one object, with `schema_version: 1`. Successful reviews have `status: "reviewed"`, a stable `resource_key` such as `client:propItem.txt`, `relative_path`, `side`, absolute `source` and `draft` paths, full SHA-256 hashes, sizes, `kind`, `changed`, `diff_summary` (`added_lines`, `removed_lines`, `changed_bytes`), and `validation_errors: []`. Text files also have a bounded `diff`, `diff_total_lines`, and `diff_truncated`; binary files set `diff` to null and line counts to null. `ready_to_install` is always false. Refused reviews exit with code 2 and emit `status: "refused"`, `resource_key: null`, and a nonempty `validation_errors` array. This shape lets an AI agent locate and explain a proposed change without assuming it is safe to install.
