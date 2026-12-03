# Original runtime resource checkpoint — 2026-12-03

This checkpoint records the files installed under `C:\Users\jenca\FlyffOriginalV5` after the first two direct promotion bundles. The adjacent `installed-runtime-resources.json` lists every promoted path and its installed SHA-256 hash. It is a file-integrity record, not a gameplay acceptance result.

## Installed and checked

- **B229 UI:** the accepted Event chat and Inspect Equipment art is present. The Original Neuz was rebuilt from the latest source after merging the existing Messenger status control into the B229 `resdata.inc` and `ResData.h`. Installed Neuz SHA-256: `95961A07FCB336B2A78AD5072357A861573735A966A9E416646FDC6379C894C6`.
- **B233 content:** all 249 selected paths (239 paired resource files plus the five-file CoreJson bundle on both client and server) match the recorded donor hashes. The accepted client UI definitions were excluded from the B233 copy and remain source/client byte-identical.
- **Paired definitions:** client and server `defineItem.h`, `defineObj.h`, `mdlDyna.inc`, `propItem.txt`, `propMover.txt`, and `propPackItem.inc` match byte for byte. All 65 promoted top-level native resource files also match `Source\resource` where that source file exists.
- **CoreJson:** the native pin verifier passes the installed client and server bundle: 13 headers/projects, manifest, schema/macro hashes, four table hashes, row counts, and frozen contracts.
- **Donor content checks:** the B233 verifier passes its 32 fashion-box, 12 Baby-pet, 3,115 typed-item, paired-resource, and preserved-UI checks. Its outcome is static validation of the donor content; the matching installed paths still need gameplay checks.

The original target files were backed up under `repair\RefactoringWorkspace001\OriginalPromotionBackup20261203`, with separate manifests for B229 UI, Messenger status merge, rebuilt Neuz, and B233 paired resources.

## Not yet activated

- Installed WorldServer SHA-256: `BF17B975C3E9D08526B0F8DB973D337B262F8BFB8FED72CD8CD6B42BA58F39F2`.
- Installed DatabaseServer SHA-256: `352CCAB60A9798D80FDF7335B466AC7E5CFE97DB7F5E2739B593D170F3085399`.
- The new source still sets `SavePair179File::ACTIVATION_READY=FALSE`. The installed server binaries are the older Original pair. The live Original character database has not received the tested candidate migration. Do not describe the new gameplay content or ordinary FVS2 saves as live-tested in Original.

## Evidence limit

This verification proves the copied payload paths and listed source/resource pairs are byte-consistent. It does not prove that every asset referenced by gameplay exists, that the old installed server binaries interpret the new resources correctly, or that the client enters the world and saves without crashing. Those require the coherent server/database promotion and full live regression.
