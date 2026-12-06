#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Palette: "Clean White" (option 5)
namespace GV
{
    const juce::Colour bg        { 0xffffffff };
    const juce::Colour panel     { 0xfff1f4f2 };
    const juce::Colour border    { 0xffdde3df };
    const juce::Colour green     { 0xff1fa855 };
    const juce::Colour darkGreen { 0xff0e7a3a };
    const juce::Colour zone      { 0xffd9f2e2 };
    const juce::Colour text      { 0xff111111 };
    const juce::Colour muted     { 0xff56625b };
    const juce::Colour track     { 0xffe4ebe6 };
}

// ---------------------------------------------------------------------------
class GVLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GVLookAndFeel();

    juce::Font heading (float h) const;
    juce::Font label (float h) const;
    juce::Font body (float h) const;

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                     const juce::Rectangle<float>& body) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
    juce::Font getPopupMenuFont() override;

private:
    juce::Typeface::Ptr montserrat, interRegular, interSemi;
};

// ---------------------------------------------------------------------------
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;

private:
    juce::String text;
    juce::Rectangle<int> labelArea;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ---------------------------------------------------------------------------
class ZoneKeyboard : public juce::MidiKeyboardComponent
{
public:
    ZoneKeyboard (juce::MidiKeyboardState& s) : juce::MidiKeyboardComponent (s, horizontalKeyboard) {}
    void setZone (int lo, int hi) { zoneLo = lo; zoneHi = hi; repaint(); }

protected:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour noteFillColour) override;

private:
    int zoneLo = 24, zoneHi = 54;
};

// ---------------------------------------------------------------------------
class PresetDisplay : public juce::Component
{
public:
    std::function<void()> onClick;
    void setPreset (const juce::String& n, const juce::String& t) { if (n != name || t != tag) { name = n; tag = t; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }

private:
    juce::String name, tag;
};

// ---------------------------------------------------------------------------
class BigDSynthEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BigDSynthEditor (BigDSynthProcessor&);
    ~BigDSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPresetMenu();
    void layoutKnobs (juce::Rectangle<int> area, std::vector<Knob*> knobs);

    BigDSynthProcessor& proc;
    GVLookAndFeel lnf;
    juce::Image logo;

    juce::TextButton bassButton { "BASS" }, synthButton { "SYNTH" }, monoButton { "MONO" };
    juce::ArrowButton prevButton { "prev", 0.5f, GV::text }, nextButton { "next", 0.0f, GV::text };
    PresetDisplay presetDisplay;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAttachment;

    Knob wave, sub, detune, glide;
    Knob cutoff, reso, envAmt, talk;
    Knob attack, decay, sustain, release;
    Knob vibrato, vibRate, octave, bend, volume;
    Knob drive, chorus, delay, delayTime, reverb, roomSize;

    ZoneKeyboard keyboard;

    juce::Rectangle<int> oscPanel, filterPanel, envPanel, charPanel, fxPanel, keyboardArea;
    int shownMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BigDSynthEditor)
};
