#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>

struct Preset
{
    juce::String name;
    juce::String tag;      // SUB, FUNK, LEAD, PAD, KEYS, FX ...
    int mode = 0;          // 0 = BASS, 1 = SYNTH
    std::map<juce::String, float> values; // param id -> real value (unlisted = default)
};

const std::vector<Preset>& getFactoryPresets();

// Indices (into getFactoryPresets()) of presets belonging to a mode.
std::vector<int> getPresetIndicesForMode (int mode);
