# Original world title editor

The Studio's existing `worlds` JSON domain now permits a narrow edit to the English display title in `World.inc`. Its ten world registrations remain linked to `defineWorld.h`; world symbol, numeric ID, folder, and non-English names are locked. A browser text field creates paired Client and Server review drafts outside the Original game folder.

For example, `WI_WORLD_MADRIGAL` currently has an empty English title. A draft can set it to `Madrigal`. The generator replaces only the characters inside the existing `LANG_ENG` quotes. It rejects a changed world folder or ID, a one-sided edit, quotes/backslashes/newlines, an overlong title, and values that cannot be encoded in the native file. It does not add or move a world or edit terrain.

Run `python ResourceStudio/grouped_original_json.py verify --domain worlds`. All four native files in this group (7,434 bytes) regenerate byte for byte against Original. Four tests cover exact output, a paired title edit, identity locks, and the HTTP draft endpoint. Changed titles still need a native loader and in-game language check before promotion.
