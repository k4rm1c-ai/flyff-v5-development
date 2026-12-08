# Original beta candidate ? 2026-12-08

Installed from the normal Original build; all ten installed program hashes match the build and activation manifests. Owner gameplay acceptance remains 58/71. Automated results do not replace connected acceptance.

## Changes
- Duration removal confirmation; Element Change native V15-style UI and validated inventory mutation.
- Restore Water, Wind and Earth animation frames, and donor-exact male/female bike C-series motion mappings. The unavailable female third attack animation is not substituted.
- Armor set effect tiers +3 through +10; original +10 behavior retained.
- Native taskbar single-pass extension and D3D9 drag repaint. No DX12 drag-preview redesign.
- Character, guild, and party names: 3?16 ASCII letters, digits and single internal spaces, including a numeric prefix. Case-insensitive uniqueness in each category; active party names release on rename or disband, not leader transfer. Stored party preference is not a reservation.
- Four-digit bank PIN input cap on bank access, old/new/confirm fields.
- Guild Rejoin Scroll 26203 and Scroll of Guild Name Change 10463 enabled. Exact inventory reservation and conditional journaled SQL commit; no consumption on declined operation. Guild Master-only rename; first guild naming and rename use the same SQL realm lock. No guild houses or voice redesign.

## Restore and deployment
Use the normal Original runtime, not a separate game installation. The following four staged migrations were applied atomically to CHARACTER_01_DBF on local CIFRAPORTDEV, compatibility level 100, after a verified COPY_ONLY/CHECKSUM backup. Existing character, guild, membership and EXP-state row counts and selected checksums were unchanged. Apply in this order to a matching restored database before installing or starting the candidate:
1. GUILD_REJOIN_RESET_V1.sql
2. GUILD_REJOIN_DECIDE_V2.sql
3. GUILD_RENAME_DECIDE_V1.sql
4. GUILD_INITIAL_NAME_V1.sql

Use TargetDatabase=CHARACTER_01_DBF and verify exact target, compatibility level, procedure signatures, receipt tables, and empty pending journals while all game processes are stopped. The launcher and installer enforce this schema. The active beta database has already completed the migration; do not reapply unnecessarily or restore over existing characters. Backups and SQL state are not included in Git.

## Verification
10/10 program builds and installed hashes; 29/29 regression suites; 84/84 native resource checks; 56,168 naming/PIN boundary checks per architecture; 9,407 party/guild lifecycle checks per architecture; 171 native save reconciliation checks per architecture; isolated guild SQL fixtures at compatibility level 100. ResourceStudio native, typed and lossless item/mover views refreshed.

## Connected owner retest
Unconfirmed original checklist: 5 Resize, 6 Taskbar, 14 Flying/rides, 28 Element Change, 45 Party scrolls, 46 Party Range, 47 Party Summon, 48?53 Basic guild creation/membership/roster/ranks/leadership/contributions/storage. Retest new features too: Duration Yes/No, elemental effects, armor-set tier appearance, both guild scrolls (accepted/declined, exact count, logout/re-entry, restart and cross-channel name publication), name syntax and duplicates including party disband/reuse, four-digit PIN input. Do not mark a connected pass without evidence.
