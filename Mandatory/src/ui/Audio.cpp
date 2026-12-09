#include "ui/Audio.hpp"
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    constexpr int   RATE = 44100;               // samples per second
    constexpr float PI2  = 6.2831853f;

    // One note of a sound: frequency (Hz), start time and length (s), volume.
    struct Note
    {
        float freq;
        float start;
        float length;
        float volume;
    };

    Sound g_sounds[int(Sfx::Count)];
    bool  g_loaded  = false;
    bool  g_enabled = true;

    // Builds a sound by adding its notes into one buffer of 16-bit samples.
    // Each note is a sine wave plus a softer octave (a bell-like tone), with a
    // 4 ms fade-in (no click) and an exponential fade-out. `buzz` (0..1) mixes
    // in a square wave, which sounds harsher (used for "forbidden").
    Sound synthesize(const std::vector<Note>& notes, float buzz = 0.0f)
    {
        float total = 0.0f;
        for (const Note& n : notes)
            total = std::max(total, n.start + n.length);
        std::vector<float> mix(size_t(total * RATE) + 1, 0.0f);

        for (const Note& n : notes)
        {
            const size_t first = size_t(n.start * RATE);
            const size_t count = size_t(n.length * RATE);
            for (size_t i = 0; i < count && first + i < mix.size(); i++)
            {
                const float t = float(i) / RATE;
                const float envelope = std::min(1.0f, t / 0.004f) * std::exp(-5.0f * t / n.length);
                const float sine = std::sin(PI2 * n.freq * t) + 0.3f * std::sin(2 * PI2 * n.freq * t);
                const float square = sine >= 0.0f ? 1.0f : -1.0f;
                mix[first + i] += n.volume * envelope * ((1.0f - buzz) * sine + buzz * square);
            }
        }

        std::vector<short> pcm(mix.size());
        for (size_t i = 0; i < mix.size(); i++)
            pcm[i] = short(std::clamp(mix[i], -1.0f, 1.0f) * 32000.0f);

        Wave wave;
        wave.frameCount = unsigned(pcm.size());
        wave.sampleRate = RATE;
        wave.sampleSize = 16;
        wave.channels   = 1;
        wave.data       = pcm.data();
        return LoadSoundFromWave(wave);   // raylib copies the samples
    }
}

void Audio::init()
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())
        return;   // no sound card: the game simply stays silent

    // Musical notes (Hz): C5 523, E5 659, G5 784, C6 1047, A4 440, F4 349.
    g_sounds[int(Sfx::Place)]     = synthesize({{880, 0, 0.05f, 0.35f}, {330, 0, 0.09f, 0.45f}});
    g_sounds[int(Sfx::Capture)]   = synthesize({{784, 0, 0.12f, 0.4f}, {1175, 0.07f, 0.18f, 0.4f}});
    g_sounds[int(Sfx::Win)]       = synthesize({{523, 0.00f, 0.25f, 0.4f}, {659, 0.11f, 0.25f, 0.4f},
                                                {784, 0.22f, 0.25f, 0.4f}, {1047, 0.33f, 0.5f, 0.45f}});
    g_sounds[int(Sfx::Lose)]      = synthesize({{523, 0.00f, 0.3f, 0.4f}, {440, 0.18f, 0.3f, 0.4f},
                                                {349, 0.36f, 0.6f, 0.45f}});
    g_sounds[int(Sfx::Forbidden)] = synthesize({{170, 0, 0.16f, 0.3f}}, 0.6f);
    g_sounds[int(Sfx::Click)]     = synthesize({{1400, 0, 0.03f, 0.25f}});
    g_loaded = true;
}

void Audio::shutdown()
{
    if (g_loaded)
        for (Sound& s : g_sounds)
            UnloadSound(s);
    g_loaded = false;
    if (IsAudioDeviceReady())
        CloseAudioDevice();
}

void Audio::play(Sfx sfx)
{
    if (g_loaded && g_enabled)
        PlaySound(g_sounds[int(sfx)]);
}

void Audio::toggle()
{
    g_enabled = !g_enabled;
}

bool Audio::isEnabled()
{
    return g_enabled;
}
