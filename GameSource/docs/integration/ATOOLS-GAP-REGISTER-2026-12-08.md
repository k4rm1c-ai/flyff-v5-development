# Original Studio independent editor roadmap

Reference examined: local ATools 1.0 GUI, World, Model and SFX editor feature menus and workflows. No ATools code, assets or binary dependencies were imported. The implementation uses Original V5's native resources and existing Studio architecture. Feature parity is an acceptance target, not a blanket completion claim.

| Area | Reference capability | Original Studio current evidence | Remaining acceptance |
|---|---|---|---|
| GUI | Multi-selection, copy/cut/paste, controls, alignment, property editing | Added multi-select, alignment/distribution, equal sizing, add/delete/duplicate, native property and localized labels, undo/redo, source usage and paired review. 206/206 applets readable, 204 structurally regular. | Whole applet creation/removal, registration and z-order; handle two commented inventory definitions; runtime-generated C++ visual editing; text alignment where native support exists; owner review. |
| World | New worlds, object creation/selection/transform/copy/delete, terrain painting, view filters, minimap | Existing world/height/connected-tile/spawn/NPC/object/mesh and scene views. Added safe static scenery clone/delete, preview markers and paired replay, preserving terrain/water/effects. | New world/tile authoring, native texture/color/water paint, selection across tiles, asset-based placement, ground snap, minimap export; connected native review. |
| Model | Model import, animation playback, materials, collision, LOD, effect attachments | Existing O3D inspection and preview, native material and motion key edits, skeletal attachments, character/equipment composition. | Full geometry creation/import/export, collision and LOD editing; use external mesh authoring where appropriate, retain native validation; actual engine parity. |
| SFX | Add/delete parts, merge, play/stop, model view | Existing native part/particle/key editing; added exact part/key clone/delete across legacy and SFX0.1/0.2/0.3, paired replay and undo. | Full part creation and same-version merge, all emitter fields and accurate rendered playback. |
| Beyond ATools | Standalone specialist editors | Original Studio integrated source, programs, database, backups, resource review, version checks, QA and recovery. | Operator sign-off on the combined editing workflow. |

## Engineering boundary
Allow unprotected project text review and native editor launch; keep credentials and binaries protected, do not silently apply source/SQL changes. Newly authored native control identifiers include proposed paired header definitions and require source/build review. Referenced control removal is reviewable but not directly deployed without dependency correction. Safe static UI changes and validated native binary resources use existing offline apply/undo. Existing game theme and native gameplay are unchanged by this Studio work.

## Evidence
- 10 focused structural UI tests, all passed.
- 36 native UI browser checks, all passed; no JS exceptions.
- Eight affected regression suites: 104 checks passed (including six structural world/SFX tests). World/SFX tests used exact native format bytes and isolated paired apply/undo. No live game asset deployed.
- Latest full QA runner now includes 22 suites; prior full result is retained, not relabeled as a new full run.
- Studio expansion QA IDs STQA-041 through STQA-054. Preserve original 1-71/Alpha acceptance; do not repeat unrelated gameplay cases.

Do not declare Original Studio complete until the remaining in-scope editing workflows are implemented, verified, and owner-accepted.
