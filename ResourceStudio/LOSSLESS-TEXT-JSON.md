# Lossless JSON fallback for copied text resources

`lossless_text_json.py` gives uncharacterized text/config resources a compact JSON representation without copying the 1.5 GB asset tree. Each line is `[kind, text, lineEnding]`; the envelope records the encoding, BOM, relative resource path, and source SHA-256. It preserves mixed line endings, comments, whitespace, non-ASCII text, and an unterminated final line. Packing immediately reconstructs the original bytes and rejects a mismatch.

This is an **interim line editor format**, not a semantic explanation of resource fields. `kind` is only a visual hint (`blank`, `comment_or_directive`, or `content`). Specialized parsers remain authoritative for item, mover, skill, pack, model, UI, and the existing four/six gameplay formats. Generated `CoreJson/` bundles are excluded because they are compiled outputs with their own contract.

## Read a resource

From this directory:

```powershell
python lossless_text_json.py inspect --side client --path neuz.ini
```

The command prints JSON to stdout. It does not create a file or change the copied runtime. The source must still match the catalog SHA-256. `pack(raw)` and `unpack(envelope)` are available to Studio tooling; `unpack` returns bytes, and does not write them anywhere. A future draft editor must recheck `source_sha256` against the current source before saving a draft, then use the existing isolated Drafts review/promotion flow.

## Coverage check

```powershell
python -m unittest test_lossless_text_json -v
python lossless_text_json.py scan
```

The scan reads the cataloged copied Client and Server Resource trees, checks current file hashes, and verifies exact-byte round-trips. It caches identical Client/Server content by SHA-256. It emits one small counts report, with no per-file JSON mirror and no binary asset copies. The [coverage result](LOSSLESS-TEXT-COVERAGE-2026-12-03.json) reports 407 generic text files passing byte-exact round-trip, 24 files already handled by specialized editors, and 348 unique hashes scanned. The generic files total 9,047,239 source bytes. The current catalog has 431 applicable text/config entries after excluding generated CoreJson files. All 407 generic entries matched their catalog hashes at scan time.

The codec caps a single file at 8 MiB. A catalog drift, unsupported encoding, oversized file, or invalid envelope is an explicit failure. Binary images, models, maps, and audio never enter this conversion. This result proves reversible text representation only; it does not validate gameplay meaning or authorize runtime promotion.
