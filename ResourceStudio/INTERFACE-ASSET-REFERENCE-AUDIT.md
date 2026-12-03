# Original interface asset reference audit

The grouped Studio snapshot lists **296 unresolved filename matches** across the two `resdata.inc` copies: 145 in Client and 151 in Server/Resource. This is a filename-index result, not 296 missing art files.

| Location and class | Count | File-system/source finding |
| --- | ---: | --- |
| Client ambiguous basename | 137 | Every referenced file exists under `Client/Theme/Default`. The filename index also sees a copy under `Theme/_OldDefault`, so it cannot choose one by basename alone. Original `_Common/path.h` defines `DIR_THEME` as `Theme\\Default\\`; `_Interface/WndBase.cpp` and `WndControl.cpp` load UI art through `MakePath(DIR_THEME, ...)`. These are resolved for the active theme, though their two copies may differ. |
| Client genuinely missing basename | 8 | `WndCharacter.bmp`, `WndQuickList.bmp`, `subBook.tga`, `subLetter.tga`, `subScroll.tga`, `wndButtCancel.BMP`, `wndButtClose.BMP`, and `wndButtOk.BMP` have no matching file anywhere in Original Client, including `Theme/Default`. Their UI declarations remain in current `Client/resdata.inc`; whether each window is reachable needs per-window runtime review. |
| Client unique basename | 6 | The catalog already resolves these; each also exists under the active `Theme/Default` directory. |
| Server/Resource filename index | 151 | `Server/Resource` has no `Theme` directory, so all its UI-art references are unresolved in that folder. The server `resdata.inc` references are not identical to Client's current set. This audit found no `resdata.inc` or `DIR_THEME` use in Original WorldServer or DatabaseServer source; it does not justify copying UI art into the server folder. |

The Client's 145 unresolved entries therefore divide into **137 active-theme paths that exist** and **8 actual missing art filenames**. Server-side entries reflect a resource-copy layout without theme art. No substitute sprites were generated or installed. The Studio should retain the eight missing Client entries as issues and use the active theme directory for preview resolution; reachability and appearance of the affected windows remain live UI checks.
