# FlyFF V5 Codebase Knowledge
Knowledge-only companion to ../Source. Start with AGENTS.md. Source paths are relative to ../Source. No game source changes are authorized.
## Navigation
- docs/01_ARCHITECTURE.md — application and module map
- docs/02_BUILD.md — production baseline, dependencies, portability
- docs/03_NETWORK.md — protocol and request flows
- docs/04_PERSISTENCE.md — storage, journal and SQL contracts
- docs/05_GAMEPLAY.md — mechanics and entry points
- docs/06_SIMULATION_CLIENT.md — world, UI, rendering, input and AI
- docs/07_RESOURCES_SCRIPT.md — resources and script compatibility
- docs/08_OWNERSHIP_CONCURRENCY.md — ownership, locks, globals
- docs/09_VERIFICATION.md — defects, test gates and limits
- docs/10_ROADMAP.md — proposed future sequence
- indexes/ — generated file, project, symbol, include, packet and call candidate indexes; curated contracts and defects
- verification/ — fingerprint manifests and analysis results
- tools/Build-Indexes.ps1 — repeatable read-only source indexing
## Evidence boundary
Baseline: 1,444 files, 54,208,864 bytes; 1,013 non-DirectX-SDK Program source/header files in prior textual scan. Historical and conditional code is included. SQL definitions and live characterization are absent. Local source defects do not prove runtime reachability.
