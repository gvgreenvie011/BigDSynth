#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

// ---------------------------------------------------------------------------
AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const char* name, NormalisableRange<float> range, float def,
                         const char* suffix = "")
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                           AudioParameterFloatAttributes().withLabel (suffix)));
    };

    auto timeRange = [] (float maxSeconds)
    {
        NormalisableRange<float> r (0.001f, maxSeconds, 0.0f);
        r.setSkewForCentre (0.4f);
        return r;
    };

    NormalisableRange<float> cutoffRange (20.0f, 18000.0f, 0.0f);
    cutoffRange.setSkewForCentre (800.0f);

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamID::mode, 1 }, "Mode",
                                                        StringArray { "BASS", "SYNTH" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::wave, 1 }, "Wave", NormalisableRange<float> (0.0f, 1.0f), 0.6667f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            static const char* names[] = { "Sine", "Triangle", "Saw", "Square" };
            const float x = jlimit (0.0f, 1.0f, v) * 3.0f;
            const int a = (int) std::round (x);
            if (std::abs (x - (float) a) < 0.08f) return String (names[a]);
            const int lo = (int) x;
            return String (names[lo]) + " > " + names[jmin (3, lo + 1)];
        })));
    addFloat (ParamID::pw,       "Pulse Width",    { 0.05f, 0.5f }, 0.5f);
    addFloat (ParamID::osc2Mix,  "Osc 2 Level",    { 0.0f, 1.0f }, 0.0f);
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::osc2Semi, 1 }, "Osc 2 Semitones", -24, 24, 0));
    addFloat (ParamID::detune,   "Detune",         { 0.0f, 50.0f }, 0.0f, "ct");
    addFloat (ParamID::sub,      "Sub",            { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::fm,       "FM Amount",      { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::fmRatio,  "FM Ratio",       { 0.5f, 8.0f, 0.5f }, 1.0f);
    addFloat (ParamID::noise,    "Noise",          { 0.0f, 0.5f }, 0.0f);

    addFloat (ParamID::cutoff,   "Cutoff",         cutoffRange, 2000.0f, "Hz");
    addFloat (ParamID::reso,     "Resonance",      { 0.0f, 1.0f }, 0.2f);
    addFloat (ParamID::envAmt,   "Filter Env",     { -1.0f, 1.0f }, 0.3f);
    addFloat (ParamID::keytrack, "Key Track",      { 0.0f, 1.0f }, 0.5f);
    addFloat (ParamID::talk,     "Talk",           { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::fAttack,  "Filter Attack",  timeRange (5.0f), 0.005f, "s");
    addFloat (ParamID::fDecay,   "Filter Decay",   timeRange (5.0f), 0.3f, "s");
    addFloat (ParamID::fSustain, "Filter Sustain", { 0.0f, 1.0f }, 0.3f);
    addFloat (ParamID::fRelease, "Filter Release", timeRange (5.0f), 0.3f, "s");

    addFloat (ParamID::attack,   "Attack",         timeRange (5.0f), 0.005f, "s");
    addFloat (ParamID::decay,    "Decay",          timeRange (5.0f), 0.3f, "s");
    addFloat (ParamID::sustain,  "Sustain",        { 0.0f, 1.0f }, 0.8f);
    addFloat (ParamID::release,  "Release",        timeRange (5.0f), 0.2f, "s");

    addFloat (ParamID::glide,    "Glide",          { 0.0f, 1.0f, 0.0f, 0.5f }, 0.0f, "s");
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamID::mono, 1 }, "Mono", true));
    addFloat (ParamID::vibDepth, "Vibrato",        { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::vibRate,  "Vibrato Rate",   { 0.1f, 10.0f, 0.0f, 0.5f }, 5.0f, "Hz");
    addFloat (ParamID::vibDelay, "Vibrato Delay",  { 0.0f, 2.0f }, 0.3f, "s");
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::octave, 1 }, "Octave", -2, 2, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ParamID::bendRange, 1 }, "Bend Range", 1, 12, 2,
                                                     AudioParameterIntAttributes().withLabel ("st")));

    addFloat (ParamID::drive,    "Drive",          { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::chorus,   "Chorus",         { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::delayMix, "Delay",          { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::delayTime,"Delay Time",     { 0.05f, 1.5f, 0.0f, 0.6f }, 0.375f, "s");
    addFloat (ParamID::delayFb,  "Delay Feedback", { 0.0f, 0.9f }, 0.35f);
    addFloat (ParamID::reverb,   "Reverb",         { 0.0f, 1.0f }, 0.0f);
    addFloat (ParamID::roomSize, "Room Size",      { 0.0f, 1.0f }, 0.6f);
    addFloat (ParamID::volume,   "Volume",         { -36.0f, 6.0f }, -6.0f, "dB");
    addFloat (ParamID::level,    "Preset Level",   { -12.0f, 12.0f }, 0.0f, "dB");

    return layout;
}

// ---------------------------------------------------------------------------
BigDSynthProcessor::BigDSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BigDSynth", createParameterLayout())
{
    auto r = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw = { r (ParamID::mode), r (ParamID::wave), r (ParamID::pw), r (ParamID::osc2Mix), r (ParamID::osc2Semi),
            r (ParamID::detune), r (ParamID::sub), r (ParamID::fm), r (ParamID::fmRatio), r (ParamID::noise),
            r (ParamID::cutoff), r (ParamID::reso), r (ParamID::envAmt), r (ParamID::keytrack), r (ParamID::talk),
            r (ParamID::fAttack), r (ParamID::fDecay), r (ParamID::fSustain), r (ParamID::fRelease),
            r (ParamID::attack), r (ParamID::decay), r (ParamID::sustain), r (ParamID::release),
            r (ParamID::glide), r (ParamID::mono), r (ParamID::vibDepth), r (ParamID::vibRate), r (ParamID::vibDelay),
            r (ParamID::octave), r (ParamID::drive), r (ParamID::chorus), r (ParamID::delayMix),
            r (ParamID::delayTime), r (ParamID::delayFb), r (ParamID::reverb), r (ParamID::roomSize),
            r (ParamID::volume), r (ParamID::level), r (ParamID::bendRange) };

    lastPresetPerMode[0] = getPresetIndicesForMode (0).front();
    lastPresetPerMode[1] = getPresetIndicesForMode (1).front();
    loadPreset (lastPresetPerMode[0]);
}

bool BigDSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void BigDSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    keyboardState.reset();
}

EngineParams BigDSynthProcessor::readParams() const
{
    EngineParams p;
    p.wave = raw.wave->load();         p.pw = raw.pw->load();
    p.osc2Mix = raw.osc2Mix->load();   p.osc2Semi = raw.osc2Semi->load();
    p.detune = raw.detune->load();     p.sub = raw.sub->load();
    p.fm = raw.fm->load();             p.fmRatio = raw.fmRatio->load();
    p.noise = raw.noise->load();
    p.cutoff = raw.cutoff->load();     p.reso = raw.reso->load();
    p.envAmt = raw.envAmt->load();     p.keytrack = raw.keytrack->load();
    p.talk = raw.talk->load();
    p.fA = raw.fA->load();  p.fD = raw.fD->load();  p.fS = raw.fS->load();  p.fR = raw.fR->load();
    p.aA = raw.aA->load();  p.aD = raw.aD->load();  p.aS = raw.aS->load();  p.aR = raw.aR->load();
    p.glide = raw.glide->load();       p.mono = raw.mono->load() > 0.5f;
    p.vibDepth = raw.vibDepth->load(); p.vibRate = raw.vibRate->load(); p.vibDelay = raw.vibDelay->load();
    p.octave = (int) std::round (raw.octave->load());
    p.bendRange = (int) std::round (raw.bendRange->load());
    p.drive = raw.drive->load();       p.chorus = raw.chorus->load();
    p.delayMix = raw.delayMix->load(); p.delayTime = raw.delayTime->load(); p.delayFb = raw.delayFb->load();
    p.reverb = raw.reverb->load();     p.roomSize = raw.roomSize->load();
    p.volumeDb = raw.volume->load() + raw.level->load();
    return p;
}

void BigDSynthProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    buffer.clear();
    engine.process (buffer, midi, readParams());
}

// ---------------------------------------------------------------------------
int BigDSynthProcessor::getMode() const
{
    return (int) std::round (raw.mode->load());
}

void BigDSynthProcessor::loadPreset (int globalIndex)
{
    const auto& all = getFactoryPresets();
    if (! isPositiveAndBelow (globalIndex, (int) all.size()))
        return;

    const auto& preset = all[(size_t) globalIndex];

    for (auto* param : getParameters())
    {
        auto* ranged = dynamic_cast<RangedAudioParameter*> (param);
        if (ranged == nullptr) continue;

        const auto id = ranged->getParameterID();
        if (id == ParamID::mode || id == ParamID::volume || id == ParamID::bendRange) // user settings, kept across presets
            continue;

        float normalised = ranged->getDefaultValue();
        if (auto it = preset.values.find (id); it != preset.values.end())
            normalised = ranged->convertTo0to1 (it->second);

        ranged->setValueNotifyingHost (normalised);
    }

    if (auto* modeParam = apvts.getParameter (ParamID::mode))
        modeParam->setValueNotifyingHost (modeParam->convertTo0to1 ((float) preset.mode));

    lastPresetPerMode[preset.mode] = globalIndex;
    currentPreset.store (globalIndex);
}

void BigDSynthProcessor::setMode (int newMode)
{
    newMode = jlimit (0, 1, newMode);
    loadPreset (lastPresetPerMode[newMode]);
}

void BigDSynthProcessor::stepPreset (int delta)
{
    const int mode = getFactoryPresets()[(size_t) currentPreset.load()].mode;
    auto indices = getPresetIndicesForMode (mode);
    auto it = std::find (indices.begin(), indices.end(), currentPreset.load());
    int pos = it == indices.end() ? 0 : (int) std::distance (indices.begin(), it);
    pos = (pos + delta + (int) indices.size()) % (int) indices.size();
    loadPreset (indices[(size_t) pos]);
}

int BigDSynthProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }
int BigDSynthProcessor::getCurrentProgram() { return currentPreset.load(); }
void BigDSynthProcessor::setCurrentProgram (int index) { loadPreset (index); }

const String BigDSynthProcessor::getProgramName (int index)
{
    const auto& all = getFactoryPresets();
    return isPositiveAndBelow (index, (int) all.size()) ? all[(size_t) index].name : String();
}

// ---------------------------------------------------------------------------
void BigDSynthProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    state.setProperty ("lastBass", lastPresetPerMode[0], nullptr);
    state.setProperty ("lastSynth", lastPresetPerMode[1], nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BigDSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            const int n = (int) getFactoryPresets().size();
            currentPreset.store (jlimit (0, n - 1, (int) tree.getProperty ("preset", 0)));
            lastPresetPerMode[0] = jlimit (0, n - 1, (int) tree.getProperty ("lastBass", lastPresetPerMode[0]));
            lastPresetPerMode[1] = jlimit (0, n - 1, (int) tree.getProperty ("lastSynth", lastPresetPerMode[1]));
            apvts.replaceState (tree);
        }
    }
}

AudioProcessorEditor* BigDSynthProcessor::createEditor()
{
    return new BigDSynthEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BigDSynthProcessor();
}
