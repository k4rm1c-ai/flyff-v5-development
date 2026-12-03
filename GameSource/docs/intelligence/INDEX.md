# Codebase intelligence entry point
Source: ../Source. This sibling repository contains authorized investigation outputs only. Identity: early FlyFF-era native Windows MMORPG; exact release provenance not certified. Read AGENTS.md for scope constraints, STATUS.md and HANDOFF.md for state.

## Navigate
- docs/01_ARCHITECTURE.md through docs/10_ROADMAP.md: architecture, build, networking, persistence, gameplay, client, resources, ownership, verification and proposed future work (not authorization).
- intelligence/project_identity.md and analysis_methods.md: lineage and methods.
- inventory/: files, directories, duplicates, components, features, rules, formulas and specialized site indexes.
- indexes/: project settings, definitions, include/call candidates, packets, resource definitions, compiler macro/include results, contracts and defects.
- relationships/: entity graph, typed edges, unresolved edges, execution/data flow summaries and resource references.
- evidence/evidence.jsonl: source paths, line anchors, hashes and classifications.
- state/: task ledger, coverage, gates, tool inventory and blockers.
- verification/: manifests, frontend results, graph validation and final checks.

## Local retrieval
From CodebaseKnowledge run these examples:
    node tools/Search-Intelligence.js feature combat
    node tools/Search-Intelligence.js symbol AddExperience
    node tools/Search-Intelligence.js packet OnNewYear
    node tools/Search-Intelligence.js contract COMP-001
    node tools/Search-Intelligence.js defect LIFE-002
    node tools/Search-Intelligence.js flow persistence
    node tools/Search-Intelligence.js directive __PVP

The older Query-Knowledge.js remains available for targeted symbol and caller searches. Lexical matches are candidates; reopen the source before modification. File hashes anchor evidence to the inspected revision. Regeneration and validation are separate operations. Do not replace the initial manifest to conceal source changes.

## Economy and admin extension
See docs/11_ECONOMY_ADMIN.md for transaction and command routing flows; search ECON or AUTH in defect records.

## Progression and bank routing extension
See docs/12_PROGRESSION_FORMULAS.md, indexes/targeted-progression-macros.json, RULE-008 through RULE-014 and FLOW-011.

## Modifiers and recovery extension
See docs/13_MODIFIERS_JOB_RECOVERY.md, indexes/targeted-modifier-macros.json, RULE-015 through RULE-020 and FLOW-012 through FLOW-014.

## Vital and skill state extension
See docs/14_VITAL_SKILL_STATE.md, RULE-021 through RULE-024 and FLOW-015 through FLOW-017.

## Effect application and persistence extension
See docs/15_EFFECT_APPLICATION_PERSISTENCE.md, indexes/targeted-effect-macros.json, RULE-025 through RULE-028 and FLOW-018.

## Database parsing and combat extension
See docs/16_DATABASE_PARSERS_COMBAT.md, indexes/targeted-combat-macros.json, RULE-029 through RULE-040 and FLOW-019/020.

## Weapon, resurrection and database ownership extension
See docs/17_WEAPON_DAMAGE_RESURRECTION.md, RULE-041 through RULE-050 and FLOW-021 through FLOW-023.

## Session and character lifecycle extension
See docs/18_SESSION_CHARACTER_LIFECYCLE.md, RULE-051 through RULE-053, FLOW-024 through FLOW-026 and targeted-session-macros.json.

## Quest and guild lifecycle extension
See docs/19_QUEST_GUILD_LIFECYCLE.md, RULE-054 through RULE-058, FLOW-027 through FLOW-029 and targeted-quest-guild-macros.json.

## Party progression and guild authority extension
See docs/20_PARTY_GUILD_AUTHORITY.md, RULE-059 through RULE-065, FLOW-030 through FLOW-032 and targeted-party-guild-macros.json.

## Database resource and UI expansion
See docs/21_DATABASE_RESOURCE_UI.md, indexes/database-resource-expansion.json, inventory/ui_applet_sites.jsonl, inventory/ui_event_sites.jsonl and FLOW-033/034.

## Parser, layout and device lifecycle extension
See docs/22_PARSER_DEVICE_LAYOUT.md, FLOW-035 through FLOW-037 and SCAN/UI/GFX findings.

## Full compiler-observed include expansion
See indexes/compiler-includes-expanded.jsonl, indexes/compiler-includes-expanded-summary.json, relationships/compiler_include_pairs.jsonl; query compilerinclude <filename>.

## Audio and input extension
See docs/23_AUDIO_INPUT.md, RULE-066 through RULE-071, FLOW-038 through FLOW-040 and targeted-audio-input-macros.json.

## Taskbar and skill dispatch extension
See docs/24_TASKBAR_SKILL_DISPATCH.md, RULE-072 through RULE-078, FLOW-041 through FLOW-043 and targeted-taskbar-skill-macros.json.

## Equipment and skill completion extension
See docs/25_EQUIPMENT_SKILL_COMPLETION.md, RULE-079 through RULE-084, FLOW-044 through FLOW-046.

## Regional and consumable extension
See docs/26_REGIONAL_CONSUMABLE_SET.md, RULE-085 through RULE-091, FLOW-047 through FLOW-049.

## Social, dialogue and cooldown extension
See docs/27_SOCIAL_DIALOG_COOLDOWN.md, RULE-092 through RULE-096, FLOW-050 through FLOW-052.

## Shop, vendor and mail extension
See docs/28_SHOP_VENDOR_MAIL.md, RULE-097 through RULE-101, FLOW-053/054.

## Engineering phase: working-copy stabilization
See STABILIZATION.md and state/engineering-lifecycle.json. Source remains baseline; ../StabilizationSource contains user-authorized fixes. Three batches, 14 groups, 10 changed files, 30/30 affected compilation contexts, 57 working isolated cases. Not release-ready; original intelligence gates separate.


- Current Batch041 intelligence reconciliation: docs/29_CURRENT_INTELLIGENCE_AND_REFACTORING_BOUNDARY.md; verification/batch041-intelligence/gap-reconciliation-041.json
