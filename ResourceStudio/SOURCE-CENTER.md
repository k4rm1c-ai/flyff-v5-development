# Source Control Center (initial read-only index)

The Studio route `/source-center` shows the authored Phase 00–End map from `PROJECT-PHASES.md` and a searchable catalog of 113 local evidence documents. Twenty-one selected entry points are explicitly listed in the catalog code; the other 92 are metadata indexed from the 30 `CodebaseKnowledge/docs` chapters and top-level workspace handoffs/reports. **Metadata indexed does not mean body reviewed or verified.** Historical reports are labeled historical and are not treated as proof of current binaries or database state. This document catalog is distinct from `WORKSPACE-INVENTORY-2026-12-03.md`, which inventories hundreds of thousands of workspace files without asserting their contents.

Machine routes:

- `GET /api/source-center` returns `flyff-source-center-v1`, the phase map, document metadata, SHA-256, provenance and dates when the source recorded one. `?q=` filters catalog metadata.
- `GET /api/source-document?id=<catalog-id>` returns a hash-checked preview for an allowlisted document up to 100 KB. Unknown IDs and changed files are rejected. The UI renders document text as text, not executable HTML.

The phase statuses come verbatim from the dated 2026-12-02 working map. The current pending checklist is a separate 2026-12-03 document. The page does not infer release readiness, run source analysis, edit source, query SQL or control game processes.

Next: link each phase to its actual acceptance reports and code symbols, show current build membership and resource ownership, attach verified test receipts, and mark superseded batch claims. Those links need explicit source/profile fingerprints so an AI can distinguish original source, staged candidate, copied QA runtime and active runtime.
