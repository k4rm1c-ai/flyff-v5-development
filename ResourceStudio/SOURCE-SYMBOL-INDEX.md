# Source Control Center symbol search

The Source Control Center now searches the current Original `Source/Program` C++ declarations and `Database/PendingMigrations` SQL procedure definitions. A selected result shows bounded references to the same identifier with owner folder, file, line, and a short code preview. This connects the Phase 00 architecture reports to the files that currently own an implementation.

The index is read-only and intentionally narrow: only `.cpp`, `.h`, and pending migration `.sql` files; at most 6,000 files; at most 2 MB per file; at most 80 results per request; identifier-only reference queries. Build outputs, backups, third-party directories, active database contents, and arbitrary filesystem paths are excluded. It is a navigation aid, not a full C++ parser or proof that a symbol is included in the active build configuration.

`python test_source_symbol_index.py` checks C++ methods, packet definitions, SQL procedures, references, invalid query rejection, and oversized-file exclusion. The Source Control Center page uses `/api/source-symbols` and `/api/source-references` on the loopback-only Studio server. No game executable or runtime file is changed by this feature.
`source_symbol_index.py` also recognizes the Git promotion layout (`GameSource/Program` and `GameDatabase/Original/PendingMigrations`) so the same search works after a fresh checkout.
