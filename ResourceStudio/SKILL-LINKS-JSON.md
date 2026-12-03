# Linked skill JSON

`skill_links_json.py` joins `GameSource/resource/defineSkill.h`, `propSkill.txt`, and `propSkillAdd.csv` using the original symbolic skill ID. It produces two small JSON files in `ResourceStudio/Json/`: a byte-exact line envelope for `defineSkill.h`, and a searchable index of numeric skill IDs, source lines, English name tokens, skill-add rows, and levels. The existing `propSkill.txt.json` and `propSkillAdd.csv.json` remain the complete resource representations.

The converter checks the SHA-256 and full rows of the two checked-in table JSON files against the current source, verifies exact-byte import/export for all three resources, and rejects duplicate `SI_` numeric IDs, missing skill definitions, missing table rows, and unresolved skill-add references. It does not write game source or runtime files.

Current B238 candidate result: **157** `SI_` definitions link one-to-one to **157** skill rows, and **2,176** skill-add rows resolve to those skills. Two skills have repeated level numbers in their add rows; the index reports them without treating them as errors because the variants' gameplay meaning is not verified. Other columns remain in the source-preserving table JSON and are not given invented meanings here. The `ST_` symbols have separate party/element uses and are outside this skill identity check.

Run `python -m unittest -v test_skill_links_json` from `ResourceStudio/`, then `python skill_links_json.py` to refresh the JSON. Changing `defineSkill.h` also requires a source rebuild and native loader/gameplay checks; this JSON index alone does not activate any skill changes.
