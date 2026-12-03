# Current v5 Resource Studio catalog

This is a **read-only snapshot** of the copied test runtime at
FullDbClone175/RuntimeBase, taken on 2026-12-03. No client or server resource
was changed. The script can refresh the catalog after another staged build.

## Inventory

- 24,665 files (18,577 client; 6,088 server), totaling 1,510,888,304 bytes.
- files.jsonl records relative path, bytes, SHA-256, format family, suggested
  editor, paired-file result, and exact-hash stage hint when known.
- format_registry.json defines the editor mapping. Native DDS/TGA preview,
  o3d/chr/ani models, world terrain, and sfx/bgm audio still need specialized
  parsers or viewers; the catalog does not claim they are already editable.
- 11,556 path pairs are byte-identical. Two paths differ on both sides:
  resdata.inc (client UI layout versus server resource copy) and
  CoreJsonStartup.log (operational log). See paired_differences.csv.
  A missing counterpart is often normal for client-only textures or server-only
  scripts, not automatically an error.
- 185 files exactly match pinned B222 staged resources; two mdlDyna.inc files
  exactly match B229 pet-motion resources. Other files have no pinned stage
  attribution in this catalog; their donor origin is not inferred.

## Reference scan

- references.jsonl contains 3,602 explicit filename references found in
  selected text resources, with matches by case-insensitive filename.
- The client has 73 unresolved explicit tokens: 22 visual files and 51 audio
  files. The visual list includes eight Astronaut fashion icons and several
  legacy window sprites; see missing_client_visuals.csv. Missing icons should
  be checked against donor archives before new fashion content is deployed.
- The server has 1,800 unresolved visual/audio tokens, mainly client-only
  textures referenced by paired propItem and resdata text. Those are recorded
  for completeness but should not be treated as server defects.
- Seven client tokens match more than one file path; see
  ambiguous_client_refs.csv.
- This scan resolves only explicit filename tokens with known extensions.
  mdlDyna also contains extensionless model names; those require a separate
  parser before declaring full dependency coverage.

## Refresh

Run build_catalog.py from this catalog directory. It reads the two copied
resource trees and writes only files within this catalog directory. The scan
hashes about 1.4 GB and may take several minutes.
