#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

// Snapshot of all sound parameters, read once per block.
struct EngineParams
{
    float wave = 0.66f, pw = 0.5f, osc2Mix = 0.0f, osc2Semi = 0.0f, detune = 0.0f;
    float sub = 0.0f, fm = 0.0f, fmRatio = 1.0f, noise = 0.0f;
    float cutoff = 2000.0f, reso = 0.2f, envAmt = 0.3f, keytrack = 0.5f, talk = 0.0f;
    float fA = 0.005f, fD = 0.3f, fS = 0.3f, fR = 0.3f;
    float aA = 0.005f, aD = 0.3f, aS = 0.8f, aR = 0.2f;
    float glide = 0.0f; bool mono = true;
    float vibDepth = 0.0f, vibRate = 5.0f, vibDelay = 0.3f;
    int octave = 0;
    int bendRange = 2;                 // semitones
    float drive = 0.0f, chorus = 0.0f, delayMix = 0.0f, delayTime = 0.375f, delayFb = 0.35f;
    float reverb = 0.0f, roomSize = 0.6f, volumeDb = -6.0f;
};

// ---------------------------------------------------------------------------
class Voice
{
public:
    void prepare (double sampleRate);
    void noteOn (int note, float velocity, bool retrigger, bool doGlide, const EngineParams& p);
    void noteOff();
    void kill();
    bool isActive() const { return active; }
    bool isReleasing() const { return releasing; }
    int getNote() const { return note; }
    uint64_t getAge() const { return age; }
    void setAge (uint64_t a) { age = a; }

    // Adds this voice's output (mono) to dest.
    // bendSemis: target pitch-bend in semitones; mod: mod wheel 0..1
    void render (float* dest, int numSamples, const EngineParams& p, float bendSemis, float mod);

private:
    float oscillator (double phase, double inc, float wave, float pw) const;
    float ladder (float x, float cutoffHz, float k);
    float formant (float x, float pos);

    double sr = 44100.0;
    bool active = false, releasing = false;
    int note = 60;
    float velocity = 1.0f;
    uint64_t age = 0;

    double phase1 = 0.0, phase2 = 0.0, phaseSub = 0.0, phaseMod = 0.0;
    float currentPitch = 60.0f, targetPitch = 60.0f; // in semitones (MIDI note)
    float vibPhase = 0.0f, timeSinceOn = 0.0f;
    float bendSmoothed = 0.0f, modSmoothed = 0.0f;
    bool snapControllers = true;
    juce::Random rng;

    juce::ADSR ampEnv, filtEnv;

    // ZDF ladder states
    float s[4] {};
    // formant SVF states (2 bands)
    float f1a = 0, f1b = 0, f2a = 0, f2b = 0;
    // DC blocker
    float dcX = 0, dcY = 0;
};

// ---------------------------------------------------------------------------
class SynthEngine
{
public:
    SynthEngine();
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const EngineParams& p);

private:
    void handleMidi (const juce::MidiMessage& m, const EngineParams& p);
    void noteOn (int note, float vel, const EngineParams& p);
    void noteOff (int note, const EngineParams& p);
    void allNotesOff();
    void renderVoices (float* dest, int numSamples, const EngineParams& p);
    void processFx (juce::AudioBuffer<float>& buffer, const EngineParams& p);

    static constexpr int maxVoices = 8;
    std::array<Voice, maxVoices> voices;
    std::vector<int> heldNotes;        // for mono last-note priority
    std::vector<float> heldVelocities;
    bool sustainPedal = false;
    std::vector<int> sustainedNotes;
    uint64_t ageCounter = 0;
    bool lastMono = true;
    float pitchBend = 0.0f;   // -1..1
    float modWheel = 0.0f;    // 0..1

    double sr = 44100.0;
    juce::AudioBuffer<float> monoBuffer;

    // FX
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    float delayLpL = 0, delayLpR = 0;
    juce::SmoothedValue<float> smoothDelaySamples, smoothVolume, smoothDrive;
};
