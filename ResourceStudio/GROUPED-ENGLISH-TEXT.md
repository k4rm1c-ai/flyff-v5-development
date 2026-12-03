# English game text in the Resource Studio

Open **Grouped Resources → Text and translations**. Search a `TID_` identifier
or English phrase, then edit its **English game text** field. For example,
`TID_APP_NAVIGATOR` displays “Navigator.” The identifier connects the text
to source code; changing it would break that connection, so it is read only.

The Studio saves a review draft outside the game. It regenerates paired
Client and Server `textClient.inc` files, preserving UTF-16 encoding, line
layout, the other five languages, and every untouched entry. The paired
`defineText.h` files remain unchanged. A new value must be a single line,
at most 500 characters, without control characters. Existing source hashes
are checked before creating a draft.

The grouped `strings.json` contains all 1,238 entries per side in compact
records. `python grouped_original_json.py verify --domain strings` confirms
that an unedited export regenerates native files byte for byte. A changed
draft still needs in-game review for layout, formatting codes, and context.
