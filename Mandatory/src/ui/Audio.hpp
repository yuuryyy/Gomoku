#pragma once

// ============================================================================
// Audio: the game's sound effects (bonus).
// The sounds are not loaded from files: they are synthesized at start-up from
// a few musical notes (sine waves with a short fade-out), so the project needs
// no asset. If the computer has no audio device, every call does nothing.
// ============================================================================

enum class Sfx
{
    Place,      // a stone is placed
    Capture,    // a pair is captured
    Win,        // the game is won (or a hotseat game ends)
    Lose,       // the AI won, or a draw
    Forbidden,  // click on a forbidden intersection
    Click,      // a button is pressed
    Count
};

namespace Audio
{
    void init();                // open the audio device and build the sounds
    void shutdown();            // free everything (safe to call twice)
    void play(Sfx sfx);         // does nothing when the sound is off
    void toggle();              // sound on <-> off (key M)
    bool isEnabled();
}
