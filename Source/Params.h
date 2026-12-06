#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// Parameter IDs for BigDSynth.
namespace ParamID
{
    // Header
    inline constexpr const char* mode      = "mode";      // 0 = BASS, 1 = SYNTH

    // Oscillators
    inline constexpr const char* wave      = "wave";      // 0 sine .. 1/3 tri .. 2/3 saw .. 1 square
    inline constexpr const char* pw        = "pw";
    inline constexpr const char* osc2Mix   = "osc2mix";
    inline constexpr const char* osc2Semi  = "osc2semi";
    inline constexpr const char* detune    = "detune";
    inline constexpr const char* sub       = "sub";
    inline constexpr const char* fm        = "fm";
    inline constexpr const char* fmRatio   = "fmratio";
    inline constexpr const char* noise     = "noise";

    // Filter
    inline constexpr const char* cutoff    = "cutoff";
    inline constexpr const char* reso      = "reso";
    inline constexpr const char* envAmt    = "envamt";
    inline constexpr const char* keytrack  = "keytrack";
    inline constexpr const char* talk      = "talk";
    inline constexpr const char* fAttack   = "fattack";
    inline constexpr const char* fDecay    = "fdecay";
    inline constexpr const char* fSustain  = "fsustain";
    inline constexpr const char* fRelease  = "frelease";

    // Amp
    inline constexpr const char* attack    = "attack";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* sustain   = "sustain";
    inline constexpr const char* release   = "release";

    // Performance
    inline constexpr const char* glide     = "glide";
    inline constexpr const char* mono      = "mono";
    inline constexpr const char* vibDepth  = "vibdepth";
    inline constexpr const char* vibRate   = "vibrate";
    inline constexpr const char* vibDelay  = "vibdelay";
    inline constexpr const char* octave    = "octave";
    inline constexpr const char* bendRange = "bendrange"; // pitch wheel range (semitones)

    // Ambience / FX (all start at zero: the raw sound is dry)
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* chorus    = "chorus";
    inline constexpr const char* delayMix  = "delaymix";
    inline constexpr const char* delayTime = "delaytime";
    inline constexpr const char* delayFb   = "delayfb";
    inline constexpr const char* reverb    = "reverb";
    inline constexpr const char* roomSize  = "roomsize";
    inline constexpr const char* volume    = "volume";
    inline constexpr const char* level     = "level";     // per-preset level trim (dB)
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
