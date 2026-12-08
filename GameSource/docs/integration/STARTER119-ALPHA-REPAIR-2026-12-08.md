# Alpha starter119 inventory repair - 2026-12-08

A character with a valid spaced name was created from a 42+26 starter template despite the active inventory format version being 3 (88+31). The DatabaseServer's strict list reader requires 119 map entries and rejected the entire account roster. The name was not the cause of the observed inventory-projection error. Do not weaken loader validation.

## Repair
- Both clients closed normally; Studio stopped all Original servers with empty journals.
- Fresh Character DB COPY_ONLY/CHECKSUM backup, SQL VERIFYONLY and preserved-copy SHA-256 verified before repair.
- Lossless conversion using existing inventory88 mapping, followed by five empty equipment entries. Two starter templates and one explicitly selected character repaired in one transaction; four other inventories unchanged. Existing item payloads, serials, equipment references, character name, job, level and slot preserved.
- Both transaction rehearsal (rollback) and actual commit verified. All five stored inventories and both templates now use 119 forward / 119 reverse / 31 equipment entries. Malformed starter and inventory updates rejected in isolated rolled-back SQL transactions.
- Added two trusted SQL CHECK constraints and exact slot-count checks in both CHARACTER_STR I1 starter validation branches, preserving SQL module SET options. Retained Original v3 starter SQL updated; legacy reference copies remain historical. Native launcher checks the actual projection lengths, both templates and installed guard identities before starting v3 servers. No native binary or game resource changes needed for this repair.
- Reusable offline repair script and converter under scripts/inventory88; exact player/server/account scope or TemplatesOnly for a restored database with current character inventories. Require a separately verified full backup. Never run on an active server. The script refuses mixed or malformed shapes, missing backup evidence or a previously applied guard. Future restored databases must apply the verified guard before v3 startup.
- Local private backup and audit evidence: Build/Checks/starter119-rehearse-20261208-210751-1a1ae7d3 and starter119-apply-20261208-210754-e65f9bd6; no live character data or database backup in Git.
- Historical 398-file checkpoint retained; 397 original bytes match and one intentional launcher guard change is pinned to exact preimage and new SHA-256. No unrelated accepted gameplay results changed.

## Connected acceptance still required
Retest the affected account list, both existing characters, newly created valid spaced-name character and save/logout/re-entry. Do not delete or rename the affected character as a workaround. The secondary account-not-connected symptom and earlier Neuz crash have not independently been reproduced or resolved; check them after the database fix before modifying session-cleanup logic. Keep prior unrelated owner-confirmed passes. DX12 and Studio QA are separate registers.
