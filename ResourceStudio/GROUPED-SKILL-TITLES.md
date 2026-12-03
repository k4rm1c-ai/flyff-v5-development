# Skill names in the grouped Resource Studio

Open **Grouped Resources → Skills and additions**. Each row identifies a skill
by its existing `SI_` ID and shows its English display name. The addition
example, when available, links that skill to a `propSkillAdd.csv` row. Search
by skill ID or name, change **English skill name**, then save a draft.

The draft contains both Client and Server `propSkill.txt` native files and the
compact grouped `skills.json`. It is saved under the Studio draft workspace;
the Original game files are not changed. The generator checks current source
hashes, preserves each file's encoding and every other field, and requires
the two copies to agree. Quotes, control characters, empty names, and names
over 80 characters are rejected.

The skill ID identifies the existing skill in source code. The English name
is visible text. Other language names, skill values, timing, and effects are
intentionally read-only until their runtime behavior is separately verified.
Use `python grouped_original_json.py verify --domain skills` to compare the
unchanged native output byte for byte with Original.
