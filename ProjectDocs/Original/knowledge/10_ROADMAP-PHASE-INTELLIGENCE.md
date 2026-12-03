# Proposed engineering roadmap
This is a recommendation, not permission to modify game source.
1. Freeze Win32 protocol, resource and persistence contracts; establish version control and verified build/test baseline when authorized.
2. Characterize gameplay and economic invariants; repair confirmed bounds/lifetime/arithmetic defects in isolated changes.
3. Separate global project resources, configuration, lookup and gameplay responsibilities. Preserve existing fixes.
4. Introduce portable fixed-width types, math and timing adapters with serialization compatibility.
5. Resolve x86 dependencies and pointer width issues before x64 build.
6. Separate simulation, transport, persistence, presentation and platform APIs.
7. Consider browser/mobile adapters only after parity tests. Preserve original models, animation, UI behavior and V5 game rules.
For future changes, read AGENTS.md, contract and defect registers, relevant source and build membership; verify and document each change.
