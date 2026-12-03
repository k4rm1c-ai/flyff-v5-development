# Resource Studio as an AI authoring interface

The Studio serves the human editor and an AI agent from the same versioned resource catalog. An AI should be able to find a record, understand the field contract, stage a small change, inspect a diff and validation result, and hand the draft to a human for review without reading an entire positional resource file or guessing an identifier.

## Required machine-facing data

Each file and record response should expose stable `side`, relative `path`, `format`, record key, source byte hash, encoding, owning loader, and paired Client/Server status. Each characterized field needs a stable key, display label, type, accepted values or range, default, help text, source span, and validation state. Unknown meanings must be labeled `unverified` rather than inferred from column position.

References should be typed edges, for example item → icon, item → mover, mover → model/motion, NPC → shop item, and UI control → sprite. Each edge should include source location, target resolution, and missing/ambiguous status. Donor imports need original version/path/ID, target ID, asset hashes, aliases, and QA state.

## AI edit workflow

1. Query a bounded catalog index and fetch one record and its field schema.
2. Submit an edit with the exact source hash and stable field key. Reject a stale hash, invalid identifier, unresolved required reference, or unsupported semantic field.
3. Stage output only under Studio `Drafts`; preserve source bytes, comments, ordering, and line endings outside the edited spans.
4. Return a machine-readable review result: changed fields, source/draft hashes, paired-file effect, validation errors, and a human-readable diff.
5. Export to a separate candidate bundle only after cross-file validation. Native loader/build and gameplay checks remain distinct gates.

The current preview implements parts of steps 1–3 for eight characterized formats and six additional gameplay formats. `/api/files` now returns bounded `offset`, `limit`, and `next_offset` fields. `draft_review.py --json` provides a separate versioned, read-only review result for current-runtime drafts, including source/draft hashes, status, diff summary, and validation errors. It rejects drafts without unambiguous provenance. A complete typed graph, multi-edit review, signed-off export, and native-loader checks remain open. Raw text or binary draft fallback is an interim escape hatch and must not be represented to an AI as a verified semantic edit.

## Interface and safety principles

- Keep JSON schemas/version numbers explicit so agents and the UI can use the same contract.
- Make search deterministic and paginated; bound response size and include a continuation token or offset.
- Return structured error codes and field-level diagnostics, not only prose.
- Keep source profile and copied-runtime identity visible with every response; never silently switch to a live runtime or donor source.
- Never expose database credentials, account secrets, or unrestricted local paths through an AI endpoint.
- Record provenance and checks, including what was actually run. A parser roundtrip is not a game test.
