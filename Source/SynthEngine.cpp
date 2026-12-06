#include "SynthEngine.h"
#include <cmath>

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr double pi = juce::MathConstants<double>::pi;

    inline float polyBlep (double t, double dt)
    {
        if (t < dt)
        {
            t /= dt;
            return (float) (t + t - t * t - 1.0);
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return (float) (t * t + t + t + 1.0);
        }
        return 0.0f;
    }

    inline double wrap01 (double x) { return x - std::floor (x); }

    inline float pitchToHz (float midiPitch)
    {
        return 440.0f * std::exp2 ((midiPitch - 69.0f) / 12.0f);
    }

    inline float softClip (float x)
    {
        const float a = std::abs (x);
        if (a <= 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0.0f ? -y : y;
    }
}

// ===========================================================================
// Voice
// ===========================================================================
void Voice::prepare (double sampleRate)
{
    sr = sampleRate;
    ampEnv.setSampleRate (sr);
    filtEnv.setSampleRate (sr);
    kill();
}

void Voice::kill()
{
    active = false;
    releasing = false;
    ampEnv.reset();
    filtEnv.reset();
    for (auto& st : s) st = 0.0f;
    f1a = f1b = f2a = f2b = 0.0f;
    dcX = dcY = 0.0f;
}

void Voice::noteOn (int newNote, float vel, bool retrigger, bool doGlide, const EngineParams& p)
{
    const bool wasActive = active;
    note = newNote;
    targetPitch = (float) newNote;
    if (! doGlide || ! wasActive)
        currentPitch = targetPitch;

    velocity = vel;

    ampEnv.setParameters ({ p.aA, p.aD, p.aS, p.aR });
    filtEnv.setParameters ({ p.fA, p.fD, p.fS, p.fR });

    if (retrigger || ! wasActive || releasing)
    {
        if (! wasActive)
        {
            phase1 = 0.0;
            phase2 = rng.nextDouble();
            phaseSub = 0.0;
            phaseMod = 0.0;
            snapControllers = true; // start exactly at the current wheel positions
            for (auto& st : s) st = 0.0f;
            f1a = f1b = f2a = f2b = 0.0f;
            dcX = dcY = 0.0f;
        }
        ampEnv.noteOn();
        filtEnv.noteOn();
        timeSinceOn = 0.0f;
        vibPhase = 0.0f;
    }

    active = true;
    releasing = false;
}

void Voice::noteOff()
{
    if (! active) return;
    releasing = true;
    ampEnv.noteOff();
    filtEnv.noteOff();
}

float Voice::oscillator (double t, double dt, float wave, float pw) const
{
    // wave: 0 = sine, 1/3 = triangle, 2/3 = saw, 1 = square/pulse
    const float w = juce::jlimit (0.0f, 1.0f, wave) * 3.0f;
    const int seg = juce::jmin (2, (int) w);
    const float frac = w - (float) seg;

    auto shape = [&] (int idx) -> float
    {
        switch (idx)
        {
            case 0: return std::sin (twoPi * (float) t);
            case 1: return 1.0f - 4.0f * std::abs ((float) t - 0.5f);
            case 2: return (float) (2.0 * t - 1.0) - polyBlep (t, dt);
            default:
            {
                float sq = t < pw ? 1.0f : -1.0f;
                sq += polyBlep (t, dt);
                sq -= polyBlep (wrap01 (t + 1.0 - pw), dt);
                return sq * 0.8f;
            }
        }
    };

    if (frac < 1.0e-4f) return shape (seg);
    return shape (seg) * (1.0f - frac) + shape (seg + 1) * frac;
}

float Voice::ladder (float x, float fc, float k)
{
    // Zero-delay-feedback 4-pole ladder (24 dB/oct) with input saturation.
    const float g = (float) std::tan (pi * fc / sr);
    const float G = g / (1.0f + g);
    const float oneMinusG = 1.0f - G;

    const float b1 = oneMinusG * s[0], b2 = oneMinusG * s[1], b3 = oneMinusG * s[2], b4 = oneMinusG * s[3];
    const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
    const float S = G3 * b1 + G2 * b2 + G * b3 + b4;

    const float u = x * (1.0f + 0.6f * k);
    const float y4est = (G4 * u + S) / (1.0f + k * G4);
    float in = std::tanh (u - k * y4est);

    for (auto& st : s)
    {
        const float v = (in - st) * G;
        const float y = v + st;
        st = y + v;
        in = y;
    }
    return in;
}

float Voice::formant (float x, float pos)
{
    // "Talk" filter: vowel morph u -> o -> a driven by the filter envelope.
    pos = juce::jlimit (0.0f, 1.0f, pos);
    float F1, F2;
    if (pos < 0.5f)
    {
        const float t = pos * 2.0f;
        F1 = 320.0f + (500.0f - 320.0f) * t;
        F2 = 800.0f + (1000.0f - 800.0f) * t;
    }
    else
    {
        const float t = (pos - 0.5f) * 2.0f;
        F1 = 500.0f + (750.0f - 500.0f) * t;
        F2 = 1000.0f + (1250.0f - 1000.0f) * t;
    }

    auto bandpass = [this] (float in, float f, float q, float& ic1, float& ic2)
    {
        const float g = (float) std::tan (pi * f / sr);
        const float k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = in - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v1 * k; // unity peak gain
    };

    const float b1 = bandpass (x, F1, 7.0f, f1a, f1b);
    const float b2 = bandpass (x, F2, 9.0f, f2a, f2b);
    return (b1 + 0.7f * b2) * 1.6f;
}

void Voice::render (float* dest, int numSamples, const EngineParams& p, float bendSemis, float mod)
{
    if (! active) return;

    // ~5 ms smoothing so pitch wheel / mod wheel never step or click
    const float ctlCoeff = std::exp (-1.0f / (0.005f * (float) sr));
    if (snapControllers)
    {
        bendSmoothed = bendSemis;
        modSmoothed = mod;
        snapControllers = false;
    }

    const float invSr = (float) (1.0 / sr);
    const float glideCoeff = p.glide > 0.001f
                               ? std::exp (-1.0f / (juce::jmax (0.001f, p.glide / 3.0f) * (float) sr))
                               : 0.0f;
    const float maxCut = (float) juce::jmin (18000.0, sr * 0.45);
    const float k = juce::jlimit (0.0f, 1.0f, p.reso) * 3.9f;
    const float velGain = 0.4f + 0.6f * velocity;
    const float velEnv = 0.7f + 0.3f * velocity;
    const float osc2Ratio = std::exp2 ((p.osc2Semi + p.detune / 100.0f) / 12.0f);
    const float osc1Gain = 1.0f / (1.0f + 0.6f * p.osc2Mix);

    for (int i = 0; i < numSamples; ++i)
    {
        // Pitch: glide + delayed vibrato
        currentPitch = targetPitch + (currentPitch - targetPitch) * glideCoeff;

        bendSmoothed = bendSemis + (bendSmoothed - bendSemis) * ctlCoeff;
        modSmoothed = mod + (modSmoothed - mod) * ctlCoeff;

        float vib = 0.0f;
        if (p.vibDepth > 0.0f || modSmoothed > 0.0005f)
        {
            const float ramp = p.vibDelay > 0.001f ? juce::jmin (1.0f, timeSinceOn / p.vibDelay) : 1.0f;
            // preset vibrato (with delay) + mod wheel vibrato (immediate, up to ~0.7 semitone)
            const float depth = p.vibDepth * 2.0f * ramp + modSmoothed * 0.7f;
            const float rate = p.vibDepth > 0.0f ? p.vibRate : 5.5f;
            vib = std::sin (twoPi * vibPhase) * depth;
            vibPhase += rate * invSr;
            if (vibPhase >= 1.0f) vibPhase -= 1.0f;
        }

        const float pitch = currentPitch + 12.0f * (float) p.octave + vib + bendSmoothed;
        const float freq = pitchToHz (pitch);
        const double inc1 = juce::jmin (0.45, (double) freq / sr);
        const double inc2 = juce::jmin (0.45, inc1 * osc2Ratio);

        const float fenv = filtEnv.getNextSample();
        const float aenv = ampEnv.getNextSample();

        // Phase modulation (FM) for bells / electric keys
        double t1 = phase1;
        if (p.fm > 0.0f)
        {
            const float index = p.fm * 6.0f * (0.25f + 0.75f * fenv);
            t1 = wrap01 (phase1 + index * std::sin (twoPi * (float) phaseMod) / twoPi);
        }

        float mix = oscillator (t1, inc1, p.wave, p.pw) * osc1Gain;
        if (p.osc2Mix > 0.0f)
            mix += oscillator (phase2, inc2, p.wave, p.pw) * p.osc2Mix * osc1Gain;
        if (p.sub > 0.0f)
            mix += std::sin (twoPi * (float) phaseSub) * p.sub;
        if (p.noise > 0.0f)
            mix += (rng.nextFloat() * 2.0f - 1.0f) * p.noise;

        // Filter
        float fc = p.cutoff
                   * std::exp2 (p.envAmt * 7.0f * fenv * velEnv)
                   * std::exp2 (p.keytrack * (pitch - 60.0f) / 12.0f);
        fc = juce::jlimit (20.0f, maxCut, fc);

        float y = ladder (mix * 0.8f, fc, k);

        if (p.talk > 0.0f)
            y = y * (1.0f - p.talk) + formant (mix, fenv) * p.talk;

        // DC blocker
        const float dc = y - dcX + 0.995f * dcY;
        dcX = y;
        dcY = dc;

        dest[i] += dc * aenv * velGain * 0.35f;

        // Advance phases
        phase1 += inc1;   if (phase1 >= 1.0) phase1 -= 1.0;
        phase2 += inc2;   if (phase2 >= 1.0) phase2 -= 1.0;
        phaseSub += inc1 * 0.5; if (phaseSub >= 1.0) phaseSub -= 1.0;
        phaseMod += inc1 * p.fmRatio; phaseMod = wrap01 (phaseMod);
        timeSinceOn += invSr;

        if (! ampEnv.isActive())
        {
            kill();
            return;
        }
    }
}

// ===========================================================================
// SynthEngine
// ===========================================================================
SynthEngine::SynthEngine()
{
    heldNotes.reserve (128);
    heldVelocities.reserve (128);
    sustainedNotes.reserve (128);
}

void SynthEngine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sr);
    monoBuffer.setSize (1, maxBlockSize);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, 2 };
    chorus.prepare (spec);
    chorus.setRate (0.6f);
    chorus.setDepth (0.25f);
    chorus.setCentreDelay (9.0f);
    chorus.setFeedback (0.0f);
    chorus.setMix (0.0f);
    reverb.prepare (spec);

    delayBuf.setSize (2, (int) (sr * 2.1) + 4);
    delayBuf.clear();
    delayWrite = 0;

    smoothDelaySamples.reset (sr, 0.15);
    smoothVolume.reset (sr, 0.05);
    smoothDrive.reset (sr, 0.05);
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices) v.kill();
    heldNotes.clear();
    heldVelocities.clear();
    sustainedNotes.clear();
    pitchBend = modWheel = 0.0f;
    chorus.reset();
    reverb.reset();
    delayBuf.clear();
    delayLpL = delayLpR = 0.0f;
}

void SynthEngine::allNotesOff()
{
    for (auto& v : voices) v.noteOff();
    heldNotes.clear();
    heldVelocities.clear();
    sustainedNotes.clear();
}

void SynthEngine::noteOn (int note, float vel, const EngineParams& p)
{
    sustainedNotes.erase (std::remove (sustainedNotes.begin(), sustainedNotes.end(), note), sustainedNotes.end());

    if (p.mono)
    {
        for (size_t i = 0; i < heldNotes.size(); ++i)
            if (heldNotes[i] == note)
            {
                heldNotes.erase (heldNotes.begin() + (long) i);
                heldVelocities.erase (heldVelocities.begin() + (long) i);
                break;
            }
        heldNotes.push_back (note);
        heldVelocities.push_back (vel);

        auto& v = voices[0];
        const bool legato = v.isActive() && ! v.isReleasing() && heldNotes.size() > 1;
        v.noteOn (note, vel, ! legato, v.isActive(), p);
        return;
    }

    // Poly: reuse same note, else free voice, else oldest releasing, else oldest.
    Voice* target = nullptr;
    for (auto& v : voices)
        if (v.isActive() && v.getNote() == note) { target = &v; break; }

    if (target == nullptr)
        for (auto& v : voices)
            if (! v.isActive()) { target = &v; break; }

    if (target == nullptr)
    {
        uint64_t oldest = UINT64_MAX;
        for (auto& v : voices)
            if (v.isReleasing() && v.getAge() < oldest) { oldest = v.getAge(); target = &v; }
    }

    if (target == nullptr)
    {
        uint64_t oldest = UINT64_MAX;
        for (auto& v : voices)
            if (v.getAge() < oldest) { oldest = v.getAge(); target = &v; }
    }

    target->noteOn (note, vel, true, false, p);
    target->setAge (++ageCounter);
}

void SynthEngine::noteOff (int note, const EngineParams& p)
{
    if (sustainPedal)
    {
        if (std::find (sustainedNotes.begin(), sustainedNotes.end(), note) == sustainedNotes.end())
            sustainedNotes.push_back (note);
        return;
    }

    if (p.mono)
    {
        for (size_t i = 0; i < heldNotes.size(); ++i)
            if (heldNotes[i] == note)
            {
                heldNotes.erase (heldNotes.begin() + (long) i);
                heldVelocities.erase (heldVelocities.begin() + (long) i);
                break;
            }

        auto& v = voices[0];
        if (v.getNote() == note && v.isActive())
        {
            if (! heldNotes.empty())
                v.noteOn (heldNotes.back(), heldVelocities.back(), false, true, p); // glide back, legato
            else
                v.noteOff();
        }
        return;
    }

    for (auto& v : voices)
        if (v.isActive() && ! v.isReleasing() && v.getNote() == note)
            v.noteOff();
}

void SynthEngine::handleMidi (const juce::MidiMessage& m, const EngineParams& p)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber(), p);
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        auto notes = sustainedNotes;
        sustainedNotes.clear();
        for (int n : notes)
        {
            const bool stillHeld = std::find (heldNotes.begin(), heldNotes.end(), n) != heldNotes.end() && ! p.mono;
            if (! stillHeld) noteOff (n, p);
        }
    }
    else if (m.isPitchWheel())
    {
        const int v = m.getPitchWheelValue() - 8192;               // -8192 .. 8191
        pitchBend = juce::jlimit (-1.0f, 1.0f, (float) v / (v < 0 ? 8192.0f : 8191.0f));
    }
    else if (m.isControllerOfType (1))                              // mod wheel
        modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isResetAllControllers())
        pitchBend = modWheel = 0.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        allNotesOff();
}

void SynthEngine::renderVoices (float* dest, int numSamples, const EngineParams& p)
{
    for (auto& v : voices)
        v.render (dest, numSamples, p, pitchBend * (float) p.bendRange, modWheel);
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const EngineParams& p)
{
    const int numSamples = buffer.getNumSamples();
    if (monoBuffer.getNumSamples() < numSamples)
        monoBuffer.setSize (1, numSamples, false, false, true);
    monoBuffer.clear();

    if (p.mono != lastMono)
    {
        for (auto& v : voices) v.noteOff();
        heldNotes.clear();
        heldVelocities.clear();
        lastMono = p.mono;
    }

    float* mono = monoBuffer.getWritePointer (0);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int when = juce::jlimit (0, numSamples, meta.samplePosition);
        if (when > pos)
        {
            renderVoices (mono + pos, when - pos, p);
            pos = when;
        }
        handleMidi (meta.getMessage(), p);
    }
    if (pos < numSamples)
        renderVoices (mono + pos, numSamples - pos, p);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, monoBuffer, 0, 0, numSamples);

    processFx (buffer, p);
}

void SynthEngine::processFx (juce::AudioBuffer<float>& buffer, const EngineParams& p)
{
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh == 0) return;

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    // 1) Drive
    smoothDrive.setTargetValue (p.drive);
    for (int i = 0; i < numSamples; ++i)
    {
        const float d = smoothDrive.getNextValue();
        if (d <= 0.0001f) continue;
        const float g = 1.0f + d * 12.0f;
        const float norm = 0.35f / std::tanh (g * 0.35f);
        auto shape = [&] (float x) { return (1.0f - d) * x + d * norm * std::tanh (g * x); };
        L[i] = shape (L[i]);
        if (R != nullptr) R[i] = shape (R[i]);
    }

    // 2) Chorus
    if (numCh > 1)
    {
        chorus.setMix (juce::jlimit (0.0f, 1.0f, p.chorus) * 0.5f);
        chorus.setDepth (0.15f + 0.25f * p.chorus);
        juce::dsp::AudioBlock<float> block (buffer);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // 3) Ping-pong delay
    {
        const int bufLen = delayBuf.getNumSamples();
        float* dL = delayBuf.getWritePointer (0);
        float* dR = delayBuf.getWritePointer (1);
        smoothDelaySamples.setTargetValue (juce::jlimit (1.0f, (float) bufLen - 3.0f, p.delayTime * (float) sr));
        const float fb = juce::jlimit (0.0f, 0.9f, p.delayFb);
        const float mix = juce::jlimit (0.0f, 1.0f, p.delayMix);
        const float lpCoeff = std::exp (-twoPi * 4500.0f / (float) sr);

        auto readAt = [bufLen] (const float* d, float pos)
        {
            while (pos < 0.0f) pos += (float) bufLen;
            const int i0 = (int) pos;
            const float frac = pos - (float) i0;
            const int a = i0 % bufLen;
            const int b = (a + 1) % bufLen;
            return d[a] + (d[b] - d[a]) * frac;
        };

        for (int i = 0; i < numSamples; ++i)
        {
            const float dlySamps = smoothDelaySamples.getNextValue();
            const float readPos = (float) delayWrite - dlySamps;
            const float echoL = readAt (dL, readPos);
            const float echoR = readAt (dR, readPos);

            const float inL = L[i];
            const float inR = R != nullptr ? R[i] : inL;
            const float in = 0.5f * (inL + inR);

            delayLpL = echoR * fb + (delayLpL - echoR * fb) * lpCoeff;
            delayLpR = echoL * fb + (delayLpR - echoL * fb) * lpCoeff;

            dL[delayWrite] = in + delayLpL;   // input enters left, bounces right
            dR[delayWrite] = delayLpR;

            if (++delayWrite >= bufLen) delayWrite = 0;

            L[i] = inL + mix * echoL;
            if (R != nullptr) R[i] = inR + mix * echoR;
        }
    }

    // 4) Reverb
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.68f * juce::jlimit (0.0f, 1.0f, p.roomSize);
        rp.damping = 0.45f;
        rp.wetLevel = juce::jlimit (0.0f, 1.0f, p.reverb) * 0.4f;
        rp.dryLevel = 1.0f - juce::jlimit (0.0f, 1.0f, p.reverb) * 0.25f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        juce::dsp::AudioBlock<float> block (buffer);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // 5) Volume + safety soft clip
    smoothVolume.setTargetValue (juce::Decibels::decibelsToGain (p.volumeDb));
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothVolume.getNextValue();
        L[i] = softClip (L[i] * g);
        if (R != nullptr) R[i] = softClip (R[i] * g);
    }
}
