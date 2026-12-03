# Verification and regression gates
Source defects and review candidates in indexes/defects.json. Severity is proposed prioritization, not a confirmed exploitability rating. Prior scans use regex and limited function-body matching; overloaded/inline/virtual/template calls and active branch selection incomplete.
## Future characterization checklist (not executed)
- Protocol: round-trip golden archives, truncated frames, fragmentation, inventory layout and snapshot modes.
- Gameplay: damage, EXP/PXP/skill growth, party sharing, drop and Penya rates, death, movement/flight, quests and enhancement.
- Economy: bounded arithmetic, item stack conservation, trade and bank atomicity, quest reward consistency.
- Persistence: rollback, recovery, commit-before-ack replay, character round-trip, disconnect/crash behavior.
- Engine: queue capacity, object ownership, lock order, graphics device reset, admin authorization.
- Resources: invalid/truncated asset and script rejection, original asset and script parity.
No SQL schema or procedure bodies in Source; tests and live runtime verification remain outside current authorization. RequestValidation.h refers to focused native tests; no test project located under Source. Compiler frontend diagnostics are not a successful build or runtime test.
