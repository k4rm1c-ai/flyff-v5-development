# Original Studio independent editor roadmap

Reference examined: local ATools 1.0 GUI, World, Model and SFX editor feature menus and workflows. No ATools code, assets or binary dependencies were imported. The implementation uses Original V5's native resources and existing Studio architecture. Feature parity is an acceptance target, not a blanket completion claim.

| Area | Reference capability | Original Studio current evidence | Remaining acceptance |
|---|---|---|---|
| GUI | Multi-selection, copy/cut/paste, controls, alignment, property editing | Added multi-select, alignment/distribution, equal sizing, add/delete/duplicate, native property and localized labels, undo/redo, source usage and paired review. 206/206 applets readable, 204 structurally regular. | Whole-window creation/duplicate/removal and stacking/group movement now verified in review drafts. Remaining: actual C++ registration/build of new windows, two commented inventory definitions, runtime-generated C++ visual editing, native text alignment and owner review. |
| World | New worlds, object creation/selection/transform/copy/delete, terrain painting, view filters, minimap | Existing world/height/connected-tile/spawn/NPC/object/mesh and scene views. Added safe static scenery clone/delete, preview markers and paired replay, preserving terrain/water/effects. | Texture layer creation, native blend/tint and water/cloud painting, single-tile composite image export, registered static mesh placement and terrain-height sampling implemented. Remaining: new world/tile authoring, multi-object and cross-tile editing, full-world minimap generation and connected native review. |
| Model | Model import, animation playback, materials, collision, LOD, effect attachments | Existing O3D inspection and preview, native material and motion key edits, skeletal attachments, character/equipment composition. | Full geometry creation/import/export, collision and LOD editing; use external mesh authoring where appropriate, retain native validation; actual engine parity. |
| SFX | Add/delete parts, merge, play/stop, model view | Existing native part/particle/key editing; added exact part/key clone/delete across legacy and SFX0.1/0.2/0.3, paired replay and undo. | Fresh parts from existing references, native numeric part fields and all version-specific particle scalar parameters now verified with draft preview. Remaining: independent asset selection/retargeting, same-version merge, rendered playback and owner acceptance. |
| Beyond ATools | Standalone specialist editors | Original Studio integrated source, programs, database, backups, resource review, version checks, QA and recovery. | Operator sign-off on the combined editing workflow. |

## Engineering boundary
Allow unprotected project text review and native editor launch; keep credentials and binaries protected, do not silently apply source/SQL changes. Newly authored native control identifiers include proposed paired header definitions and require source/build review. Referenced control removal is reviewable but not directly deployed without dependency correction. Safe static UI changes and validated native binary resources use existing offline apply/undo. Existing game theme and native gameplay are unchanged by this Studio work.

## Evidence
- 10 focused structural UI tests, all passed.
- 36 native UI browser checks, all passed; no JS exceptions.
- Eight affected regression suites: 104 checks passed (including six structural world/SFX tests). World/SFX tests used exact native format bytes and isolated paired apply/undo. No live game asset deployed.
- Latest full QA runner now includes 22 suites; prior full result is retained, not relabeled as a new full run.
- Studio expansion QA IDs STQA-041 through STQA-054. Preserve original 1-71/Alpha acceptance; do not repeat unrelated gameplay cases.

## Next independent authoring checkpoint
- Whole-window create, duplicate and removal, proposed paired header IDs, control z-order, atomic pointer group movement and arrow-key movement are implemented. Whole-window structural drafts require C++ registration/caller review and are not directly deployable. Existing regular UI control reorder preserves exact record data and validates dependencies. Two irregular inventory records retain the earlier structural restriction.
- SFX part numeric fields and all version-specific particle scalar fields (legacy/0.1: 20, 0.2: 42, 0.3: 43) are editable. Fresh part authoring retains existing asset/emitter headers and creates independent identity/fade keyframes. Queued draft preview is native record inspection, not native-engine rendering. No unsupported textures or new external dependencies are fabricated. All 534 native SFX files parsed.
- Verification: 13/13 UI backend tests, 49/49 native UI browser checks, 69/69 additional affected checks in five suites, 8/8 SFX browser checks. No JS exceptions. Existing full runner remains 22 suites; no new full-suite run claimed. No native assets, binaries, SQL records or gameplay acceptance statuses changed. Game remains offline.
- STQA-048 and STQA-051 retain pending status for the remaining registration, asset selection/merge, playback and native acceptance. Separate Alpha QA unchanged.

## Native world surface and scenery authoring checkpoint
- Original native v2/v3 landscape surface format: layer texture IDs, BOOL patch masks and BGRA lightmap pixels; water/cloud patch height/type bytes. New texture layers use registered available assets and SHA-256-pinned catalog/texture dependencies. Blend brushes require a lower visible layer; tint uses enabled layers; boundary pixels and automatic boundary-patch activation are protected. All unrelated terrain height/collision, land attribute, scenery and effect bytes remain exact.
- Dedicated surface editor with 116 available registered textures, add-layer, opacity brush, RGB tint brush, water/cloud grid, queued changes, undo/redo, approximate validated native composite and tile preview image export. Tile export control implemented, but browser download itself not separately exercised.
- 648 available registered static mesh IDs: catalog search, explicit X/Y/Z/angle/scale, native bilinear terrain sampling, fresh 64-byte static scenery records, exact asset dependency checks, queued marker preview and removal. New scenery uses native static axis/motion/AI/reserved defaults; actual collision/mesh rendering requires connected QA.
- Verification: 8/8 surface backend tests, 10/10 surface browser checks, 10/10 affected native structure tests (including new static placements), 9/9 scenery browser checks and 56/56 additional affected regression checks across five suites. Apply/undo and interrupted recovery were exercised on isolated copies only. Existing full runner now registers 23 suites; no new full-suite run claimed.
- STQA-049 and STQA-052 remain pending for their compound outstanding requirements. Prior Alpha acceptance is unchanged; no live game resource was deployed and game remains offline.

Do not declare Original Studio complete until the remaining in-scope editing workflows are implemented, verified, and owner-accepted.
