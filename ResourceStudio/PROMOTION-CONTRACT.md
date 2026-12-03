# Canonical promotion and Git upload contract

The private repository is the long-term source of record. Its local `studio/foundation` branch currently contains only the Studio/tool foundation. The original game source, updated resource files, assets and SQL migrations will be added from one reviewed combined candidate, never by copying the latest-looking folder by name.

The 2026-12-03 source audit found that B229 holds the user-passed equipment view while B230 Baby adds pet content but regresses that UI if copied wholesale. The copied client and World binaries also come from different candidate lineages. The 2026-12-03 database audit found destructive `DROP DATABASE` statements in the original setup script and duplicate compatibility scripts. These findings require a selective merge and one combined acceptance run before promotion.

The resource audit found 918 original-client paths absent from the copied QA client and 261 copied-client paths absent from the original. Their full binary trees were not hash-certified. A release manifest must resolve actual loader references and preserve a reviewed asset union before either tree is deleted or uploaded as canonical.

## Inputs to pin

- Code: exact combined `Source/` tree, seven-server and Neuz build profile, compiler dependencies, and source hashes.
- Resources: paired Client/Server text files, binary asset manifest, donor origin and ID mapping, native loader compatibility, and missing-reference report.
- Database: base schema, ordered v5 migrations, installed copied-DB contract comparison, redacted example configuration, and rollback/backup instructions.
- Evidence: build outputs, parser roundtrips, copied-runtime startup, multiplayer, save/rejoin, failure recovery, and user gameplay QA. Evidence files may be stored separately from Git when large, but their hashes and results belong in the release manifest.

## Promotion gates

1. Resolve overlap between isolated feature candidates. Record every selected source/resource/SQL change and the candidate it came from.
2. Scan tracked inputs for local credentials, private keys, absolute user paths, temporary account data and generated outputs. Keep only explicit templates.
3. Build from a clean checkout plus declared dependencies. Validate resource byte roundtrips, paired client/server references, and SQL migration applicability on a disposable copy.
4. Run one full copied-runtime test, including two clients, saved character state, pet/UI features, World/Database failure recovery, and rollback.
5. Stage and review the exact Git tree and large-asset storage manifest. Push only the approved final set, then verify a fresh clone/fetch and artifact hashes.
6. Retire old candidate/build folders only after the promoted checkout, runtime and backups are verified. Keep the active player database and rollback assets until the new runtime is accepted.

An isolated parser pass, a successful source build, a server startup, and a live gameplay pass are different evidence types. None alone closes the release gate.
