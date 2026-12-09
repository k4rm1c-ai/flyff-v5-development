# Original Studio QA register - 2026-12-08

Independent from Alpha gameplay QA. Retain verified evidence; reopen only affected cases after a change. "Verified" refers to the specific evidence, not blanket native gameplay acceptance. "Pending" means an in-scope operation or owner review is not yet observed. "Delegated" is outside Studio implementation scope.

## Workspace and source
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-001 | Desktop launcher and local workspace readiness | Verified | Studio readiness and browser navigation |
| STQA-002 | Project navigation, catalog search, filters and command palette | Verified | Existing Studio regression and browser evidence |
| STQA-003 | Protected files, path boundaries and same-origin actions | Verified | Fixture and HTTP rejection checks |
| STQA-004 | Source search, exact snippets and review-only source edits | Verified | Source fixtures and browser checks |
| STQA-005 | Open canonical solution in Visual Studio | Verified | Actual installed IDE launched; solution unchanged |
| STQA-006 | Open exact source file in installed editor | Verified | Fingerprint-pinned fixture and intercepted browser action |

## Programs and release
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-007 | Ten Run binaries, installed identity and activation fingerprints | Verified | Real binary installation and hash checks |
| STQA-008 | Current-source audit and canonical build-only workflow | Verified | Rebuilt candidate; source fingerprint matched |
| STQA-009 | Coordinated release plan and shadow install/rollback | Verified | Exact 17-file rehearsal and rollback |
| STQA-010 | Confirmed beta binary install using native installer | Verified | Real Studio installation; 10/10 binaries and 13/13 activation |
| STQA-011 | Restore retained binary backup through Studio | Pending | Shadow rollback and fixture passed; real rollback not needed |
| STQA-012 | Normal server startup, registration, listener ownership and relay | Verified | Actual three-channel launch; output pipe fix verified |
| STQA-013 | Graceful server stop, client guard and empty journals | Verified | Actual stop with clean journals; no force-kill |
| STQA-014 | Failed, stale, overlapping or interrupted operation protection | Verified | Guard and rollback fixtures; stale confirmation rejected |

## Database
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-015 | Local SQL schema browser, object fields and health | Verified | Actual metadata reads and allowlist checks |
| STQA-016 | Authored migration inventory and exact SQL review | Verified | Read-only review and browser checks |
| STQA-017 | Confirmed character database backup | Verified | Actual COPY_ONLY/CHECKSUM backup created |
| STQA-018 | SQL backup header, checksum and retained-copy identity | Verified | Actual VERIFYONLY; byte-identical SQL-readable copy |
| STQA-019 | Open installed SSMS | Verified | Actual SSMS process launched |
| STQA-020 | Arbitrary SQL, advanced editing and production restore | Delegated | Use SSMS and approved native migration/restore procedures; no arbitrary Studio execution |

## Native resources
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-021 | UI applet browsing, geometry, labels, preview and draft | Verified | 206 applets, 1559 controls; native-resource-level tests |
| STQA-022 | Missing artwork and native custom-rendering limitations | Pending | Compatibility proposal staged; exact original artwork and native parity not established |
| STQA-023 | Item, monster and skill numeric records | Verified | CoreJson candidate validation and fixture checks |
| STQA-024 | NPC shops, quests, drops, events and gameplay settings | Verified | Native codec, exact byte and browser checks |
| STQA-025 | World/spawn, single-tile and connected terrain editing | Verified | Paired-resource and shared-border fixture checks |
| STQA-026 | World scene, object placement and model material preview | Verified | Native-format and bounded scene fixtures |
| STQA-027 | Animation, skeleton attachments, effects and character preview | Verified | Fixture and browser verification; not native engine parity |
| STQA-028 | Collection, pet catalog, weather and moon settings | Verified | Native/source draft fixture checks |
| STQA-029 | Localization and asset browsing, replacement review | Verified | Linked-text and asset tests |
| STQA-030 | Draft replay, stale hash rejection, resource apply/undo | Verified | Exact temporary fixture transactions, no blanket live resource promotion |

## Client
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-031 | Installed Neuz identity, safe configuration and diagnostic receipts | Verified | Actual manifest-bound startup receipt |
| STQA-032 | Display settings and preservation of other config bytes | Verified | Isolated patch/backup fixture; real settings not changed |
| STQA-033 | Guarded client launch with verified three-channel readiness | Verified | Actual Neuz launch through Studio |
| STQA-034 | Additional client launch from Studio for two-character QA | Pending | Two native clients launched successfully; Studio action still single-client only |
| STQA-035 | Advanced client debugging and native renderer acceptance | Delegated | Visual Studio and separate Alpha/DX12 gameplay QA |

## Tests, usability and maintenance
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-036 | Quick and full regression groups with bounded execution | Verified | Full 20 suites / 236 checks; quick runner fixture |
| STQA-037 | Retained QA report and separation from gameplay acceptance | Verified | Full run receipt, independent register, no gameplay pass inflation |
| STQA-038 | Final browser interaction and action confirmation safeguards | Verified | 26 focused browser checks; real launch/stop/install exercised separately |
| STQA-039 | Operator end-to-end usability and readability review | Pending | Owner visual/manual sign-off; no automatic acceptance |
| STQA-040 | Source synchronization and rollback evidence integrity | Verified | Git remote parity and retained checkpoints |

## ATools-inspired independent editor expansion
| ID | Test | Status | Evidence |
|---|---|---|---|
| STQA-041 | All recognized native UI fields and localized strings | Verified | 206/206 records readable; lossless field edits; two legacy inventory records restrict structural editing |
| STQA-042 | Multi-select, alignment, distribution, clipboard and structural undo/redo | Verified | Actual focused browser checks; no active file changes |
| STQA-043 | Native control creation/removal and exact paired draft replay | Verified | Isolated apply/undo; dependency checks; new ID header proposals require source review |
| STQA-044 | UI usage, hotkeys, native locations and dynamic C++ source links | Verified | Actual Duration hotkey and source references; runtime-only examples indexed |
| STQA-045 | Full-text paired UI drafts and native text editor shortcut | Verified | Paired text draft fixture; ordinary text inspection and hash-pinned open action |
| STQA-046 | Static scenery clone/remove and native paired replay | Verified | Exact native record reversal and isolated apply/undo; special AI/reserved records protected |
| STQA-047 | SFX part and keyframe clone/remove and native paired replay | Verified | Four native SFX formats; exact reversal, conflict rejection and isolated apply/undo |
| STQA-048 | New window, applet registration, control z-order and multi-object drag | Pending | Whole-window create/duplicate/remove, proposed ID headers, stacking and group drag/nudge verified (13 backend and 49 browser checks); actual C++ registration/build and native acceptance pending |
| STQA-049 | Terrain texture/color/water painting and new-world creation | Pending | Native height/surface editing, full-world PNG export, and unregistered new-world creation/paired files/exact seams/ZIP review verified; actual world registration, native minimap assets, entry/revival, connected rendering and acceptance remain pending |
| STQA-050 | Model import/export, collision, LOD and native mesh authoring workflow | Pending | OBJ/MTL export, static affine geometry/collision/LOD edits, topology-matched affine import, fresh static O3D v22 creation, artist-supplied and conservative automatic LOD generation, collision and paired review ZIP verified; multi-material, broader existing-model topology/rigged authoring, global visual/surface acceptance, native registration/rendering/collision and owner acceptance remain pending |
| STQA-051 | Complete SFX part creation, merge and rendered playback | Pending | Independent creation of all four part types and whole unregistered SFX files, compatible merges, verified ZIP/review, pinned dependencies, isolated recovery and textured preview verified; actual native registration, native D3D and repeat behavior, and owner acceptance remain pending |
| STQA-052 | World placement catalog, multi-object selection and cross-tile moves | Pending | Registered static placement, group selection and transforms with undo/redo, and pinned four-file cross-tile scenery transfer review/rehearsal verified; direct multi-tile live deployment and native acceptance remain pending |
| STQA-053 | Dynamic C++ UI visual editing and true native text alignment | Pending | Source-aware links and full-text drafts, not a visual runtime C++ designer |
| STQA-054 | Owner acceptance of expanded UI/world/SFX workflows | Pending | Automated evidence is not an owner acceptance pass |

Do not rerun unrelated accepted cases. Preserve earlier evidence and reopen only changed or reported regressions. ATools is a feature reference only; implementation uses Original's own formats and code.
