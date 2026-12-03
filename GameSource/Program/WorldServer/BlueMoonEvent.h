#pragma once

// Four non-overlapping ten-minute windows per event and day. The daily
// schedule is derived from the date so a restart does not reroll it.
namespace BlueMoonEvent {
    enum Kind { None = 0, Blue = 1, Super = 2 };
    void Tick();
    void StartManual(Kind kind);
    void StopManual(Kind kind);
    Kind ActiveKind();
    unsigned RemainingSeconds();
}
