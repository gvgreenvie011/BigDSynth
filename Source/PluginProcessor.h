#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "Presets.h"
#include "SynthEngine.h"

class BigDSynthProcessor : public juce::AudioProcessor
{
public:
    BigDSynthProcessor();
    ~BigDSynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Presets / mode (call from the message thread)
    int getMode() const;
    void setMode (int newMode);              // switches BASS/SYNTH and recalls that mode's last preset
    void loadPreset (int globalIndex);
    void stepPreset (int delta);             // next / previous within current mode
    int getCurrentPresetIndex() const { return currentPreset.load(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

private:
    EngineParams readParams() const;

    SynthEngine engine;
    std::atomic<int> currentPreset { 0 };
    int lastPresetPerMode[2] { 0, 12 };

    struct Raw
    {
        std::atomic<float> *mode, *wave, *pw, *osc2Mix, *osc2Semi, *detune, *sub, *fm, *fmRatio, *noise,
                           *cutoff, *reso, *envAmt, *keytrack, *talk, *fA, *fD, *fS, *fR,
                           *aA, *aD, *aS, *aR, *glide, *mono, *vibDepth, *vibRate, *vibDelay, *octave,
                           *drive, *chorus, *delayMix, *delayTime, *delayFb, *reverb, *roomSize, *volume, *level, *bendRange;
    } raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BigDSynthProcessor)
};
