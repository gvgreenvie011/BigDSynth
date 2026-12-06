#include "Presets.h"

// All presets are dry: Drive, Delay and Reverb start at zero.
// (Chorus is part of the character of a few pads/keys.)
const std::vector<Preset>& getFactoryPresets()
{
    static const std::vector<Preset> presets = {
        // ------------------------------------------------------------- BASS
        { "Crenshaw", "SUB", 0, {
            { "level", 4.0f },
            { "wave", 0.22f }, { "sub", 0.55f }, { "cutoff", 650.0f }, { "reso", 0.12f },
            { "envamt", 0.2f }, { "fdecay", 0.35f }, { "fsustain", 0.25f },
            { "attack", 0.003f }, { "decay", 0.6f }, { "sustain", 0.9f }, { "release", 0.12f },
            { "glide", 0.12f }, { "keytrack", 0.3f } } },

        { "Sunset Strip", "SAW", 0, {
            { "wave", 0.6667f }, { "sub", 0.3f }, { "cutoff", 330.0f }, { "reso", 0.35f },
            { "envamt", 0.55f }, { "fdecay", 0.25f }, { "fsustain", 0.15f },
            { "sustain", 0.85f }, { "release", 0.12f }, { "glide", 0.06f } } },

        { "Venice Beach", "SQUARE", 0, {
            { "wave", 1.0f }, { "pw", 0.5f }, { "sub", 0.2f }, { "cutoff", 700.0f }, { "reso", 0.25f },
            { "envamt", 0.35f }, { "fdecay", 0.2f }, { "fsustain", 0.25f },
            { "sustain", 0.85f }, { "release", 0.1f }, { "glide", 0.05f } } },

        { "Long Beach", "FUNK", 0, {
            { "level", 4.0f },
            { "wave", 0.85f }, { "pw", 0.45f }, { "cutoff", 240.0f }, { "reso", 0.55f },
            { "envamt", 0.8f }, { "fattack", 0.001f }, { "fdecay", 0.14f }, { "fsustain", 0.05f },
            { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 0.1f }, { "glide", 0.04f } } },

        { "Whittier Blvd", "DRIVE", 0, {
            { "wave", 0.6667f }, { "osc2mix", 0.5f }, { "osc2semi", -12.0f }, { "detune", 8.0f },
            { "sub", 0.4f }, { "cutoff", 900.0f }, { "reso", 0.3f }, { "envamt", 0.3f },
            { "fdecay", 0.3f }, { "fsustain", 0.35f }, { "sustain", 0.9f }, { "release", 0.12f },
            { "glide", 0.05f } } },

        { "Pacific Coast Hwy", "SMOOTH", 0, {
            { "level", 3.0f },
            { "wave", 0.3333f }, { "sub", 0.3f }, { "cutoff", 1200.0f }, { "reso", 0.05f },
            { "envamt", 0.1f }, { "attack", 0.02f }, { "sustain", 1.0f }, { "release", 0.25f },
            { "glide", 0.18f } } },

        { "Palm Springs", "PLUCK", 0, {
            { "wave", 0.6667f }, { "sub", 0.25f }, { "cutoff", 300.0f }, { "reso", 0.3f },
            { "envamt", 0.9f }, { "fdecay", 0.09f }, { "fsustain", 0.0f },
            { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.15f }, { "glide", 0.0f } } },

        { "Death Valley", "SLIDE", 0, {
            { "level", 3.0f },
            { "wave", 0.0f }, { "sub", 0.3f }, { "cutoff", 450.0f }, { "reso", 0.1f },
            { "envamt", 0.15f }, { "sustain", 1.0f }, { "release", 0.2f }, { "glide", 0.45f } } },

        { "Mulholland Drive", "OCTAVE", 0, {
            { "wave", 0.6667f }, { "osc2mix", 0.7f }, { "osc2semi", 12.0f }, { "detune", 4.0f },
            { "sub", 0.5f }, { "cutoff", 800.0f }, { "reso", 0.2f }, { "envamt", 0.4f },
            { "fdecay", 0.3f }, { "fsustain", 0.3f }, { "sustain", 0.85f }, { "release", 0.12f },
            { "glide", 0.08f } } },

        { "Alcatraz", "DARK", 0, {
            { "level", 2.0f },
            { "wave", 1.0f }, { "pw", 0.35f }, { "sub", 0.3f }, { "cutoff", 180.0f }, { "reso", 0.4f },
            { "envamt", 0.25f }, { "fdecay", 0.6f }, { "fsustain", 0.3f },
            { "sustain", 0.9f }, { "release", 0.15f }, { "glide", 0.06f } } },

        { "Inglewood", "GROWL", 0, {
            { "wave", 0.6667f }, { "osc2mix", 0.5f }, { "detune", 15.0f }, { "cutoff", 300.0f },
            { "reso", 0.8f }, { "envamt", 0.6f }, { "fdecay", 0.35f }, { "fsustain", 0.3f },
            { "sustain", 0.9f }, { "release", 0.12f }, { "glide", 0.05f } } },

        { "Joshua Tree", "808", 0, {
            { "level", 2.0f },
            { "wave", 0.0f }, { "fm", 0.3f }, { "fmratio", 1.0f }, { "cutoff", 3000.0f }, { "reso", 0.0f },
            { "envamt", 0.0f }, { "fattack", 0.001f }, { "fdecay", 0.04f }, { "fsustain", 0.0f },
            { "attack", 0.001f }, { "decay", 2.5f }, { "sustain", 0.0f }, { "release", 0.6f },
            { "glide", 0.1f }, { "keytrack", 0.0f } } },

        // ------------------------------------------------------------ SYNTH
        { "Hollywood Hills", "LEAD", 1, {
            { "level", 7.0f },
            { "wave", 0.2f }, { "cutoff", 4000.0f }, { "reso", 0.1f }, { "envamt", 0.1f },
            { "attack", 0.02f }, { "sustain", 1.0f }, { "release", 0.3f },
            { "glide", 0.1f }, { "vibdepth", 0.15f }, { "vibrate", 5.5f }, { "vibdelay", 0.25f },
            { "octave", 1.0f } } },

        { "Malibu", "LEAD", 1, {
            { "level", 4.0f },
            { "wave", 0.3f }, { "osc2mix", 0.2f }, { "detune", 6.0f }, { "cutoff", 3000.0f },
            { "reso", 0.1f }, { "envamt", 0.1f }, { "attack", 0.05f }, { "sustain", 1.0f },
            { "release", 0.35f }, { "glide", 0.16f }, { "vibdepth", 0.22f }, { "vibrate", 4.2f },
            { "vibdelay", 0.4f }, { "octave", 1.0f } } },

        { "Griffith Park", "TALK", 1, {
            { "wave", 0.6667f }, { "osc2mix", 0.4f }, { "detune", 7.0f }, { "cutoff", 5000.0f },
            { "reso", 0.1f }, { "envamt", 0.15f }, { "talk", 0.9f },
            { "fattack", 0.12f }, { "fdecay", 0.5f }, { "fsustain", 0.4f }, { "frelease", 0.3f },
            { "attack", 0.01f }, { "sustain", 1.0f }, { "release", 0.2f },
            { "glide", 0.07f }, { "vibdepth", 0.08f }, { "vibrate", 5.0f } } },

        { "Rodeo Drive", "HOOK", 1, {
            { "level", 2.0f },
            { "wave", 1.0f }, { "pw", 0.4f }, { "cutoff", 2200.0f }, { "reso", 0.25f },
            { "envamt", 0.35f }, { "fdecay", 0.3f }, { "fsustain", 0.4f },
            { "sustain", 0.9f }, { "release", 0.2f }, { "glide", 0.03f },
            { "vibdepth", 0.05f }, { "vibdelay", 0.5f } } },

        { "Golden Gate", "BRASS", 1, {
            { "wave", 0.6667f }, { "osc2mix", 0.5f }, { "detune", 10.0f }, { "cutoff", 700.0f },
            { "reso", 0.15f }, { "envamt", 0.45f }, { "keytrack", 0.6f },
            { "fattack", 0.06f }, { "fdecay", 0.4f }, { "fsustain", 0.5f },
            { "attack", 0.03f }, { "sustain", 0.85f }, { "release", 0.2f }, { "mono", 0.0f } } },

        { "Big Sur", "STRINGS", 1, {
            { "wave", 0.6667f }, { "osc2mix", 0.6f }, { "detune", 14.0f }, { "cutoff", 3500.0f },
            { "reso", 0.05f }, { "envamt", 0.0f }, { "attack", 0.45f }, { "decay", 1.0f },
            { "sustain", 0.9f }, { "release", 1.2f }, { "mono", 0.0f }, { "chorus", 0.5f } } },

        { "Lake Tahoe", "PAD", 1, {
            { "level", -1.0f },
            { "wave", 0.6667f }, { "osc2mix", 0.5f }, { "detune", 9.0f }, { "cutoff", 900.0f },
            { "reso", 0.2f }, { "envamt", 0.25f }, { "fattack", 1.2f }, { "fdecay", 2.0f },
            { "fsustain", 0.4f }, { "frelease", 1.5f }, { "attack", 0.9f }, { "sustain", 1.0f },
            { "release", 2.0f }, { "mono", 0.0f }, { "chorus", 0.3f } } },

        { "Sierra Nevada", "PAD", 1, {
            { "wave", 0.3333f }, { "osc2mix", 0.5f }, { "detune", 12.0f }, { "noise", 0.05f },
            { "cutoff", 2200.0f }, { "reso", 0.1f }, { "envamt", 0.0f }, { "attack", 0.7f },
            { "sustain", 1.0f }, { "release", 1.5f }, { "mono", 0.0f }, { "chorus", 0.7f } } },

        { "Laguna Beach", "KEYS", 1, {
            { "level", -3.0f },
            { "wave", 0.0f }, { "fm", 0.25f }, { "fmratio", 1.0f }, { "cutoff", 6000.0f },
            { "reso", 0.0f }, { "envamt", 0.0f }, { "fattack", 0.001f }, { "fdecay", 0.8f },
            { "fsustain", 0.1f }, { "attack", 0.002f }, { "decay", 2.5f }, { "sustain", 0.2f },
            { "release", 0.5f }, { "mono", 0.0f }, { "chorus", 0.2f } } },

        { "Lombard Street", "BELL", 1, {
            { "level", -6.0f },
            { "wave", 0.0f }, { "fm", 0.55f }, { "fmratio", 3.5f }, { "cutoff", 12000.0f },
            { "reso", 0.0f }, { "envamt", 0.0f }, { "fattack", 0.001f }, { "fdecay", 1.2f },
            { "fsustain", 0.0f }, { "attack", 0.001f }, { "decay", 3.0f }, { "sustain", 0.0f },
            { "release", 1.2f }, { "mono", 0.0f } } },

        { "Melrose", "STAB", 1, {
            { "wave", 0.6667f }, { "osc2mix", 0.5f }, { "detune", 8.0f }, { "cutoff", 500.0f },
            { "reso", 0.3f }, { "envamt", 0.6f }, { "fdecay", 0.12f }, { "fsustain", 0.0f },
            { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.12f }, { "mono", 0.0f } } },

        { "Bay Bridge", "FX", 1, {
            { "level", 2.0f },
            { "wave", 0.6667f }, { "osc2mix", 0.3f }, { "osc2semi", 7.0f }, { "cutoff", 800.0f },
            { "reso", 0.6f }, { "envamt", 0.8f }, { "fattack", 1.5f }, { "fdecay", 1.0f },
            { "fsustain", 0.7f }, { "attack", 0.05f }, { "sustain", 1.0f }, { "release", 0.6f },
            { "glide", 0.6f }, { "vibdepth", 1.0f }, { "vibrate", 0.4f }, { "vibdelay", 0.0f } } },
    };
    return presets;
}

std::vector<int> getPresetIndicesForMode (int mode)
{
    std::vector<int> result;
    const auto& all = getFactoryPresets();
    for (int i = 0; i < (int) all.size(); ++i)
        if (all[(size_t) i].mode == mode)
            result.push_back (i);
    return result;
}
