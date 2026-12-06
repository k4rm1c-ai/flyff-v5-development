#pragma once

// One Blue Moon and one Super Moon windows per day, each 60–120 minutes.
// The daily schedule is derived from the date so a restart does not reroll it.
namespace BlueMoonEvent {
    enum Kind { None = 0, Blue = 1, Super = 2 };
    void Tick();
    void StartManual(Kind kind);
    void StopManual(Kind kind);
    Kind ActiveKind();
    Kind GameplayKind();
    unsigned RemainingSeconds();
}
