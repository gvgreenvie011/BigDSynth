// Offline render test for BigDSynth.
// Renders every factory preset with a short phrase, checks for NaN / clipping / silence,
// and writes one WAV per preset plus two demo reels (BASS and SYNTH).
//
// Usage: BigDRenderTest <output-folder>

#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginProcessor.h"

using namespace juce;

namespace
{
    struct Note { double start, length; int note; float vel; };

    std::vector<Note> phraseFor (const Preset& p)
    {
        // Overlapping notes in mono presets demonstrate legato glide.
        if (p.mode == 0)
            return { { 0.00, 0.40, 36, 0.9f }, { 0.50, 0.20, 36, 0.7f }, { 0.75, 0.45, 43, 0.9f },
                     { 1.15, 0.40, 41, 0.8f }, { 1.50, 0.30, 39, 0.8f }, { 2.00, 0.90, 31, 1.0f },
                     { 2.80, 0.60, 34, 0.9f } };

        if (p.tag == "PAD" || p.tag == "STRINGS")
            return { { 0.0, 1.6, 57, 0.8f }, { 0.0, 1.6, 60, 0.8f }, { 0.0, 1.6, 64, 0.8f },
                     { 1.7, 1.6, 55, 0.8f }, { 1.7, 1.6, 59, 0.8f }, { 1.7, 1.6, 62, 0.8f } };

        if (p.tag == "KEYS" || p.tag == "STAB" || p.tag == "BELL")
            return { { 0.0, 0.5, 60, 0.9f }, { 0.0, 0.5, 64, 0.9f }, { 0.0, 0.5, 67, 0.9f },
                     { 0.75, 0.3, 62, 0.8f }, { 0.75, 0.3, 65, 0.8f }, { 0.75, 0.3, 69, 0.8f },
                     { 1.5, 1.2, 57, 0.9f }, { 1.5, 1.2, 60, 0.9f }, { 1.5, 1.2, 64, 0.9f } };

        if (p.tag == "FX")
            return { { 0.0, 1.5, 60, 0.9f }, { 1.2, 1.5, 72, 0.9f } };

        // Leads: G-funk style phrase with overlaps (glide)
        return { { 0.00, 0.60, 67, 0.9f }, { 0.55, 0.30, 70, 0.8f }, { 0.80, 0.80, 72, 0.9f },
                 { 1.55, 0.30, 70, 0.8f }, { 1.80, 0.40, 67, 0.8f }, { 2.15, 1.10, 65, 0.9f } };
    }

    struct Stats { float peak = 0, rms = 0; bool nan = false; };

    Stats renderPreset (BigDSynthProcessor& proc, int index, double sr, int block, double seconds,
                        AudioBuffer<float>& out, const std::function<void()>& tweak = {})
    {
        proc.loadPreset (index);
        if (tweak) tweak();
        proc.prepareToPlay (sr, block);

        const auto phrase = phraseFor (getFactoryPresets()[(size_t) index]);
        const int total = (int) (seconds * sr);
        out.setSize (2, total);
        out.clear();

        AudioBuffer<float> buf (2, block);
        Stats st;
        double sumSq = 0.0;

        for (int pos = 0; pos < total; pos += block)
        {
            const int n = jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            MidiBuffer midi;
            for (const auto& nt : phrase)
            {
                const int on = (int) (nt.start * sr), off = (int) ((nt.start + nt.length) * sr);
                if (on >= pos && on < pos + n)  midi.addEvent (MidiMessage::noteOn (1, nt.note, nt.vel), on - pos);
                if (off >= pos && off < pos + n) midi.addEvent (MidiMessage::noteOff (1, nt.note), off - pos);
            }
            proc.processBlock (buf, midi);

            for (int ch = 0; ch < 2; ++ch)
            {
                const float* d = buf.getReadPointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    if (! std::isfinite (d[i])) st.nan = true;
                    st.peak = jmax (st.peak, std::abs (d[i]));
                    sumSq += (double) d[i] * d[i];
                }
                out.copyFrom (ch, pos, buf, ch, 0, n);
            }
        }
        st.rms = (float) std::sqrt (sumSq / (2.0 * total));
        return st;
    }

    void writeWav (const File& f, const AudioBuffer<float>& b, double sr)
    {
        f.deleteFile();
        WavAudioFormat wav;
        std::unique_ptr<OutputStream> os (f.createOutputStream());
        if (auto* w = wav.createWriterFor (os.get(), sr, 2, 24, {}, 0))
        {
            os.release();
            std::unique_ptr<AudioFormatWriter> writer (w);
            writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
    }
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir = argc > 1 ? File (argv[1]) : File::getCurrentWorkingDirectory().getChildFile ("renders");
    outDir.createDirectory();

    BigDSynthProcessor proc;
    const auto& presets = getFactoryPresets();
    const double sr = 48000.0;
    bool ok = true;

    AudioBuffer<float> reel[2];
    for (auto& r : reel) r.setSize (2, 0);

    std::printf ("%-20s %-8s %8s %8s  %s\n", "preset", "tag", "peak dB", "rms dB", "status");
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        AudioBuffer<float> out;
        const auto st = renderPreset (proc, i, sr, 512, 4.5, out);
        const float peakDb = Decibels::gainToDecibels (st.peak, -120.0f);
        const float rmsDb = Decibels::gainToDecibels (st.rms, -120.0f);
        String status = "ok";
        if (st.nan) { status = "NaN!"; ok = false; }
        else if (peakDb < -40.0f) { status = "too quiet"; ok = false; }
        else if (st.peak > 0.99f) { status = "hitting clip"; }

        std::printf ("%-20s %-8s %8.1f %8.1f  %s\n", presets[(size_t) i].name.toRawUTF8(),
                     presets[(size_t) i].tag.toRawUTF8(), peakDb, rmsDb, status.toRawUTF8());

        writeWav (outDir.getChildFile (String (i + 1).paddedLeft ('0', 2) + "_" + presets[(size_t) i].name.replaceCharacter (' ', '_') + ".wav"), out, sr);

        auto& r = reel[presets[(size_t) i].mode];
        const int old = r.getNumSamples();
        r.setSize (2, old + out.getNumSamples(), true, true);
        for (int ch = 0; ch < 2; ++ch) r.copyFrom (ch, old, out, ch, 0, out.getNumSamples());
    }

    writeWav (outDir.getChildFile ("BigDSynth_demo_BASS.wav"), reel[0], sr);
    writeWav (outDir.getChildFile ("BigDSynth_demo_SYNTH.wav"), reel[1], sr);

    // Stress: all FX maxed, odd block size, 44.1 kHz
    {
        AudioBuffer<float> out;
        auto st = renderPreset (proc, 1, 44100.0, 333, 6.0, out, [&]
        {
            for (auto id : { ParamID::drive, ParamID::chorus, ParamID::delayMix, ParamID::reverb, ParamID::roomSize, ParamID::reso })
                proc.apvts.getParameter (id)->setValueNotifyingHost (1.0f);
            proc.apvts.getParameter (ParamID::delayFb)->setValueNotifyingHost (1.0f);
        });
        std::printf ("%-20s %-8s %8.1f %8.1f  %s\n", "stress (all FX max)", "-", Decibels::gainToDecibels (st.peak, -120.0f),
                     Decibels::gainToDecibels (st.rms, -120.0f), st.nan ? "NaN!" : "ok");
        if (st.nan) ok = false;
        writeWav (outDir.getChildFile ("stress_fx.wav"), out, 44100.0);
    }

    // State round trip
    {
        proc.loadPreset (14);
        MemoryBlock mb;
        proc.getStateInformation (mb);
        proc.loadPreset (0);
        proc.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool restored = proc.getCurrentPresetIndex() == 14 && proc.getMode() == 1;
        std::printf ("state round trip: %s\n", restored ? "ok" : "FAILED");
        ok = ok && restored;
    }

    // GUI snapshot (BASS and SYNTH mode)
    for (int mode = 0; mode < 2; ++mode)
    {
        proc.setMode (mode);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (ed->getWidth(), ed->getHeight());
        ed->resized();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        PNGImageFormat png;
        auto f = outDir.getChildFile (mode == 0 ? "ui_bass.png" : "ui_synth.png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
    }

    std::printf (ok ? "ALL OK\n" : "PROBLEMS FOUND\n");
    return ok ? 0 : 1;
}
