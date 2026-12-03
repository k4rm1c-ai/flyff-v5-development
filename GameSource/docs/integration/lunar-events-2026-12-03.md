# Blue Moon and Super Moon — Original source

The Original WorldServer schedules three non-overlapping real-time lunar events per local calendar day. It hashes the date to place one **Super Moon** and two **Blue Moon** windows into separate eight-hour blocks. Each duration is independently 60–120 minutes. The same date produces the same windows after a restart. A continuously running server therefore starts three automatic events per day; downtime during a window can shorten or skip its observed runtime.

Blue Moon sets monster EXP, item drop, and penya rates to **200% of the current baseline**. Super Moon sets those three rates to **300% of baseline**. Monster HP is unchanged. On event end, the baseline rates are restored. A GM rate edit during an event becomes the new baseline for the next event tick. The WorldServer broadcasts the event kind and remaining time to clients; joining players receive current state. Client visuals use the existing night sky, moon texture, and moon item icon; no video asset was copied.

GM commands, both requiring `AUTH_GAMEMASTER`:

- `/bluemoon start` or `/bluemoon stop`
- `/supermoon start` or `/supermoon stop`

A manual start picks a 60–120 minute duration. A manual stop suppresses the currently active automatic window of the same kind, so it does not immediately restart. The WorldServer serializes manual requests through its timer thread. Only one lunar event is active at a time.

Static validation on 2026-12-03: 365 generated daily schedules each contained two Blue and one Super window, all durations were 60–120 minutes, and no windows overlapped. WorldServer and Neuz Release builds both exited 0 after the latest scheduler change. The paired Original `resdata.inc` files have identical SHA-256. Native CoreJson validation is recorded separately in `ride-fashion-corejson-20261203/native-test-result.json`.

**Still required:** live Original visual check of the moon, sky, status timer, start/end messages and GM commands; measured 2×/3× EXP, item and penya results; save/rejoin and clean shutdown. These static checks do not establish gameplay acceptance.
