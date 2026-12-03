# Native JSON release gate

Run `native_json_release_gate.py` before promoting a candidate that uses the native `CoreJson` loader. It reads source pins, the frozen contract, both resource trees, and the canonical bundle. It never changes those files.

```powershell
python native_json_release_gate.py `
  --source-root <candidate-Source> `
  --client-root <candidate-Client> `
  --server-resource-root <candidate-Server-Resource> `
  --corejson-root <canonical-CoreJson-bundle> `
  --json
```

The source root contains `Program/_Common/CoreJsonBridge.cpp`. Client and server resource roots each contain `Masquerade.prj`, the pinned headers, and a `CoreJson` folder. The canonical bundle root contains `manifest.json` and the four runtime JSON tables. Exit code 0 means every check passed; exit code 1 means at least one mismatch or unreadable file. Omit `--json` for a shorter human-readable failure list.

The gate compares the bridge's manifest, project, and 13 header pins; the source contract's schema, macro, table names, row counts, field counts, and source hashes; and each bundle file's SHA-256 and size across the canonical, client, and server copies. It validates the canonical JSON row counts. This is a static release check; it does not replace a server startup and gameplay test.
