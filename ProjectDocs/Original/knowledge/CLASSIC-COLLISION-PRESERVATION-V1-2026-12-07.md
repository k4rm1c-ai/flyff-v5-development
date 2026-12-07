# Original V5 collision preservation policy

Owner instruction: retain the original V5 collision system, including nostalgic glitches. This supersedes the collision portion of PET-QUEST-POSITION-PARITY-V2-2026-12-07.md.

- Restore the complete ActionMoverCollision.cpp preimage from before 3a0e6846. It matches the 66cf66dc integrated V5 source byte for byte. The original map-axis clipping, boundary response, blocked movement behavior, ground/flight collision and native slope/obstacle quirks are deliberately retained.
- Do not port V15/V21 SlideVectorXZ2, newer mesh collision, roll-angle state, later movement prediction or world-layer architecture. Preserve the current Object3D.cpp (earlier mesh-loading compatibility retained) and WorldIntersect.cpp. Regression fixture verifies these three protected source hashes.
- Keep non-collision finite/world checks, durable save integrity and invalid/stale target handling. Complete the remaining position/angle reply guards on both client and server, and reject nonfinite pitch; native valid-angle math and interpolation remain unchanged.
- Preserve the larger Quest Diary (648 x 460), blinking quest/EXP Box markers, prepared pet PK item pickup and all previous quest definitions.
- Do not claim all old visual/movement glitches are reproduced until connected gameplay is tested. Native world boundary validation and safety checks can still reject invalid or unloaded coordinates; do not weaken data safety to emulate memory corruption or cross-world state errors.

Protected source SHA-256:
- Source/Program/_AIInterface/ActionMoverCollision.cpp: 077c29b108bc94f78501ee0035b3edd99597fed3975da42bdcb04fea3de07f09
- Source/Program/_Common/Object3D.cpp: 119d04bcbbc6827a66c8ff1af2d4b4c6f91d30754b597892146f53ba6a4bf04d
- Source/Program/_Common/WorldIntersect.cpp: 9fb38d633bade506616cc894bda1c4b3de6f474a5807d2760f7b71b7629390d3
