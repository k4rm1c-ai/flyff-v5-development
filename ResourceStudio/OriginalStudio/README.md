# Original Studio - unified ResourceStudio upgrade

Launch **Open Original Studio.bat** in C:\Users\jenca\FlyffOriginalV5, or open http://127.0.0.1:8767/ when the application is running. The same existing ResourceStudio backend is retained. The classic interface remains accessible from the Client section.

## Five project centers
- Source: source symbols, C++ file explorer, tests and QA.
- Programs: integrated Server Control Center, build manager, server program files. Channel listener ownership for Bubble, Shade and Iblis; canonical process state; save journal counts; backup file history; explicit preview and confirmation for existing normal start and graceful stop. No forced stop.
- Database: existing read-only database health/schema center and SQL files. Migrations require separate review; this release does not permit arbitrary live SQL execution.
- Resources: native UI, items, monsters, skills and skill levels, NPCs, quests, drops, world/terrain, models/animations, SFX, textures, audio, collection, events, localization and settings.
- Client: runtime identity, client resources and classic ResourceStudio.

## Native editors
- UI: 206 resource applet records and 1,559 controls, drag/move/resize, snap, zoom, English titles, undo/redo. Paired Client/Source review drafts can be applied or undone only with explicit confirmation, offline game processes, empty save journals and exact-byte backups.
- Skills: 157 main skills, 2,176 level records. Verified numeric fields produce paired native drafts. CoreJson generation and matching binary pins remain a separate deployment.
- World: five worlds, 829 spawn rows; 778 simple respawn3 rows editable. Interactive coordinate map, position/rectangle/count/timing fields and paired native draft export. Native control-event tails remain read-only.
- Terrain: 1,000 LND v2/v3 tiles, 129x129 elevation vertices per tile. Heightmap inspection and interior vertex drafts preserve collision flags, seams, texture/water/object bytes. This is not yet full world sculpting or 3D editing.
- Animations: 1,756 ANI v10 files; inspect skeleton hierarchy, frames and motion events; edit native frame advance and animated translation keys without changing hit/sound events. 123 CHR skeletons inspectable, not writable.
- Effects: 536 SFX files across legacy/0.1/0.2/0.3. Parts, keyframe timeline, transforms, alpha and bounded particle emission parameters. Exact byte field edits preserve native texture references and format versions.
- O3D model editor: 2,788 of 2,838 files decode with the expanded v20-v22 parser. Native geometry orbit/zoom, WebGL2 textured/solid, wireframe, collision and LOD views. Diffuse RGBA, specular power, texture scroll and existing texture-reference changes generate checked drafts. 50 inconsistent or unsupported models fail closed. Bind geometry is not animated skin rendering; topology/rigging editing remains open.
- DYO world placement editor: all 179 native NPC/control records across five worlds. Position, angle and scale drafts preserve all object identities, dialogs and trigger bytes.
- Terrain brushes: raise, lower, flatten and smooth with radius/strength, individual vertex selection and undo/redo; tile seams and collision classes preserved. Each draft is limited to 2,048 interior vertices.
- Images/audio: previews, native image and PCM WAV replacement drafts with format checks. Unsupported binary layouts remain metadata-only.
- Draft Review: source hashes, unified text diff or binary comparison, isolated files and validation notes. Native UI, world spawn, terrain, DYO placement, animation, SFX and O3D material drafts have guarded direct promotion. Other formats require a separate deployment gate.

## Validation
Full audit parsed all 3,420 selected native files: 5 RGN, 1,000 LND, 1,756 ANI, 123 CHR and 536 SFX. This proves decoder compatibility for these assets, not native renderer/gameplay behavior.
51 direct Studio checks passed; 33 integrated HTTP checks passed; 19 isolated browser checks passed, no JS exceptions. 12 selected regression suites passed, one legacy profile test skipped. The old World Links tests initially failed because installed layout lacks Git-only archive fixtures; they now use an independent fresh hash manifest of actual installed world files, while preserving the historical Git fixture path. Both 900-tile Madrigal copies verified. No live UI/world/animation/SFX changes applied and no actual start/stop run from the new center.

The Original V5 gameplay repair checkpoint remains paused with all 398 tracked source/resource file hashes matching. UI rollback, starter inventory correction, name release and game deployment remain pending. All game servers and Neuz remain stopped. Studio changes are local and not yet synchronized to GitHub.


## Model, placement and terrain milestone
Latest verified build: 62 direct Studio checks across four regression suites, 17 new API checks, 33 integrated browser checks, no browser exceptions; actual mesh pixels rendered with WebGL2. Full detailed geometry audit: 2,788/2,838 models, including collision and embedded-motion variants. All five DYO files parsed with 179 placements and matching client/server bytes. The model regression initially assumed embedded bones in an external-rig model; the fixture now checks its actual separate 11-bone CHR. Source-backed material and placement test edits are isolated. No game resources changed. Studio changes remain local, not yet synchronized with GitHub.


## Native resource deployment milestone
Seven native draft formats support explicit offline Apply and latest-transaction Undo. Each additional native draft stores its minimal writer replay request. Validation rebuilds the exact proposed bytes in a temporary directory, checks all canonical counterparts and current hashes, and produces a readable actual before/after field comparison. Apply requires the reviewed fingerprint and confirmation; every resource and rollback backup is hash-verified. An injected second-file write failure in an isolated paired fixture restored both original files. Incomplete transactions block subsequent operations pending manual review. Studio server/build actions share the deployment lock; the outdated standalone preview listener was retired. External scripts and other tools must not launch servers or alter files during deployment. Older non-UI drafts without replay data need to be resaved. CoreJson-pinned skill/item/mover tables, source code, SQL, general asset replacements and executables remain separately deployed. No live-resource Apply was performed during validation.

Verified 79 direct checks across five suites, 15 HTTP/safety checks, and 38 browser checks with no JavaScript exceptions. Six additional native formats completed isolated Apply/Undo round trips. One disposable terrain review draft was removed after verification. All 398 paused gameplay file hashes remain unchanged. All game processes are offline, both pending save journals empty.
