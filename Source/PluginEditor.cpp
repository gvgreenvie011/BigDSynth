#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

namespace
{
    constexpr int bassZoneLo = 24, bassZoneHi = 54;   // C1 .. F#3
    constexpr int synthZoneLo = 55, synthZoneHi = 96; // G3 .. C7

    GVLookAndFeel* gv (Component& c) { return dynamic_cast<GVLookAndFeel*> (&c.getLookAndFeel()); }

    // Middle dot separator, built from UTF-8 so it renders correctly on every compiler.
    String dot() { return String (CharPointer_UTF8 ("  \xc2\xb7  ")); }
}

// ===========================================================================
// Look and feel
// ===========================================================================
GVLookAndFeel::GVLookAndFeel()
{
    montserrat   = Typeface::createSystemTypefaceFor (BinaryData::MontserratExtraBold_ttf, BinaryData::MontserratExtraBold_ttfSize);
    interRegular = Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    interSemi    = Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);

    setColour (ResizableWindow::backgroundColourId, GV::bg);
    setColour (PopupMenu::backgroundColourId, GV::bg);
    setColour (PopupMenu::textColourId, GV::text);
    setColour (PopupMenu::highlightedBackgroundColourId, GV::green);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (PopupMenu::headerTextColourId, GV::muted);
    setColour (BubbleComponent::backgroundColourId, GV::text);
    setColour (BubbleComponent::outlineColourId, GV::text);
    setColour (TooltipWindow::textColourId, Colours::white);
    setColour (TextButton::textColourOffId, GV::text);
    setColour (TextButton::textColourOnId, Colours::white);
}

Font GVLookAndFeel::heading (float h) const { return Font (FontOptions (montserrat).withHeight (h)); }
Font GVLookAndFeel::label (float h) const   { return Font (FontOptions (interSemi).withHeight (h)); }
Font GVLookAndFeel::body (float h) const    { return Font (FontOptions (interRegular).withHeight (h)); }

Typeface::Ptr GVLookAndFeel::getTypefaceForFont (const Font& f)
{
    if (f.getTypefaceName() == Font::getDefaultSansSerifFontName())
        return f.isBold() ? interSemi : interRegular;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

void GVLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                      float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float arcRadius = radius - 3.0f;
    const float lineW = 4.0f;

    // Track
    Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (GV::track);
    g.strokePath (track, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    // Value arc (bipolar params start at centre)
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.001f)
    {
        Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (s.isEnabled() ? GV::green : GV::track);
        g.strokePath (value, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Knob body
    const float bodyR = arcRadius - 7.0f;
    g.setColour (Colours::black.withAlpha (0.06f));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR + 2.0f, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (Colours::white);
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (GV::border);
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // Pointer
    Path pointer;
    const float pLen = bodyR * 0.62f;
    pointer.addRoundedRectangle (-1.5f, -bodyR + 3.0f, 3.0f, pLen, 1.5f);
    g.setColour (GV::darkGreen);
    g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre));
}

void GVLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const float corner = r.getHeight() * 0.5f;
    if (b.getToggleState())
    {
        g.setColour (down ? GV::darkGreen : GV::green);
        g.fillRoundedRectangle (r, corner);
    }
    else
    {
        g.setColour (over ? GV::panel : GV::bg);
        g.fillRoundedRectangle (r, corner);
        g.setColour (GV::border);
        g.drawRoundedRectangle (r, corner, 1.0f);
    }
}

Font GVLookAndFeel::getTextButtonFont (TextButton&, int h) { return label (jmin (13.0f, (float) h * 0.42f)).withExtraKerningFactor (0.08f); }
Font GVLookAndFeel::getSliderPopupFont (Slider&) { return label (13.0f); }
Font GVLookAndFeel::getPopupMenuFont() { return body (14.0f); }

void GVLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setColour (GV::text);
    g.fillRoundedRectangle (body, 6.0f);
}

// ===========================================================================
// Knob
// ===========================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& labelText)
    : text (labelText.toUpperCase())
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::textBoxTextColourId, Colours::white);
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);

    if (auto* p = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    auto r = getLocalBounds();
    const int size = jmin (r.getWidth() - 4, r.getHeight() - 24, 62);
    const int top = (r.getHeight() - (size + 24)) / 2;
    slider.setBounds ((r.getWidth() - size) / 2, top, size, size);
    labelArea = Rectangle<int> (0, top + size + 6, r.getWidth(), 16);
}

void Knob::paint (Graphics& g)
{
    if (auto* l = gv (*this))
        g.setFont (l->label (10.5f).withExtraKerningFactor (0.1f));
    g.setColour (GV::muted);
    g.drawText (text, labelArea, Justification::centred, false);
}

// ===========================================================================
// Keyboard with play-zone highlight
// ===========================================================================
void ZoneKeyboard::drawWhiteNote (int note, Graphics& g, Rectangle<float> area, bool isDown, bool isOver,
                                  Colour, Colour)
{
    const bool inZone = note >= zoneLo && note <= zoneHi;
    Colour c = inZone ? GV::zone : Colours::white;
    if (isOver) c = c.darker (0.04f);
    if (isDown) c = GV::green;

    g.setColour (c);
    g.fillRect (area.reduced (0.5f, 0.0f));
    g.setColour (GV::border);
    g.drawRect (area, 0.6f);

    if (note % 12 == 0)
    {
        g.setColour (isDown ? Colours::white : GV::muted);
        g.setFont (FontOptions (9.0f));
        g.drawText ("C" + String (note / 12 - 1), area.withTrimmedTop (area.getHeight() - 16.0f),
                    Justification::centred, false);
    }
}

void ZoneKeyboard::drawBlackNote (int, Graphics& g, Rectangle<float> area, bool isDown, bool isOver, Colour)
{
    Colour c = isDown ? GV::darkGreen : (isOver ? Colour (0xff2a2a2a) : GV::text);
    g.setColour (c);
    g.fillRoundedRectangle (area.withTrimmedTop (-3.0f), 2.5f);
}

// ===========================================================================
// Preset display
// ===========================================================================
void PresetDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (GV::panel);
    g.fillRoundedRectangle (r, 8.0f);

    auto* l = gv (*this);
    auto inner = getLocalBounds().reduced (14, 0);

    // Tag pill
    if (tag.isNotEmpty() && l != nullptr)
    {
        auto f = l->label (10.0f).withExtraKerningFactor (0.08f);
        const int tw = (int) GlyphArrangement::getStringWidth (f, tag) + 16;
        auto pill = inner.removeFromRight (tw).withSizeKeepingCentre (tw, 20).toFloat();
        g.setColour (GV::green);
        g.fillRoundedRectangle (pill, 10.0f);
        g.setColour (Colours::white);
        g.setFont (f);
        g.drawText (tag, pill, Justification::centred, false);
        inner.removeFromRight (8);
    }

    if (l != nullptr) g.setFont (l->label (15.0f));
    g.setColour (GV::text);
    g.drawText (name, inner, Justification::centredLeft, true);
}

// ===========================================================================
// Editor
// ===========================================================================
BigDSynthEditor::BigDSynthEditor (BigDSynthProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      wave (p.apvts, ParamID::wave, "Wave"), sub (p.apvts, ParamID::sub, "Sub"),
      detune (p.apvts, ParamID::detune, "Detune"), glide (p.apvts, ParamID::glide, "Glide"),
      cutoff (p.apvts, ParamID::cutoff, "Cutoff"), reso (p.apvts, ParamID::reso, "Reso"),
      envAmt (p.apvts, ParamID::envAmt, "Env Amt"), talk (p.apvts, ParamID::talk, "Talk"),
      attack (p.apvts, ParamID::attack, "Attack"), decay (p.apvts, ParamID::decay, "Decay"),
      sustain (p.apvts, ParamID::sustain, "Sustain"), release (p.apvts, ParamID::release, "Release"),
      vibrato (p.apvts, ParamID::vibDepth, "Vibrato"), vibRate (p.apvts, ParamID::vibRate, "Vib Rate"),
      octave (p.apvts, ParamID::octave, "Octave"), bend (p.apvts, ParamID::bendRange, "Bend"), volume (p.apvts, ParamID::volume, "Volume"),
      drive (p.apvts, ParamID::drive, "Drive"), chorus (p.apvts, ParamID::chorus, "Chorus"),
      delay (p.apvts, ParamID::delayMix, "Delay"), delayTime (p.apvts, ParamID::delayTime, "Time"),
      reverb (p.apvts, ParamID::reverb, "Reverb"), roomSize (p.apvts, ParamID::roomSize, "Size"),
      keyboard (p.keyboardState)
{
    setLookAndFeel (&lnf);
    logo = ImageCache::getFromMemory (BinaryData::logo_black_png, BinaryData::logo_black_pngSize);

    for (auto* k : { &wave, &sub, &detune, &glide, &cutoff, &reso, &envAmt, &talk,
                     &attack, &decay, &sustain, &release, &vibrato, &vibRate, &octave, &bend, &volume,
                     &drive, &chorus, &delay, &delayTime, &reverb, &roomSize })
    {
        addAndMakeVisible (*k);
        k->slider.setPopupDisplayEnabled (true, true, this);
    }

    addAndMakeVisible (bassButton);
    addAndMakeVisible (synthButton);
    bassButton.onClick  = [this] { proc.setMode (0); };
    synthButton.onClick = [this] { proc.setMode (1); };

    addAndMakeVisible (monoButton);
    monoButton.setClickingTogglesState (true);
    monoAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::mono, monoButton);

    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };

    addAndMakeVisible (presetDisplay);
    presetDisplay.setMouseCursor (MouseCursor::PointingHandCursor);
    presetDisplay.onClick = [this] { showPresetMenu(); };

    keyboard.setAvailableRange (24, 96);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack);
    keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, GV::border);
    keyboard.setColour (MidiKeyboardComponent::upDownButtonBackgroundColourId, GV::panel);
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    setSize (920, 580);
    timerCallback();
    startTimerHz (15);
}

BigDSynthEditor::~BigDSynthEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BigDSynthEditor::timerCallback()
{
    const int mode = proc.getMode();
    if (mode != shownMode)
    {
        shownMode = mode;
        bassButton.setToggleState (mode == 0, dontSendNotification);
        synthButton.setToggleState (mode == 1, dontSendNotification);
        if (mode == 0) keyboard.setZone (bassZoneLo, bassZoneHi);
        else           keyboard.setZone (synthZoneLo, synthZoneHi);
        repaint (keyboardArea.withTrimmedTop (-24));
    }

    const auto& all = getFactoryPresets();
    const auto& pr = all[(size_t) jlimit (0, (int) all.size() - 1, proc.getCurrentPresetIndex())];
    presetDisplay.setPreset (pr.name, pr.tag);
}

void BigDSynthEditor::showPresetMenu()
{
    PopupMenu menu;
    const auto& all = getFactoryPresets();
    const int current = proc.getCurrentPresetIndex();

    for (int mode = 0; mode < 2; ++mode)
    {
        menu.addSectionHeader (mode == 0 ? "BASS" : "SYNTH");
        for (int idx : getPresetIndicesForMode (mode))
            menu.addItem (idx + 1, all[(size_t) idx].name + dot() + all[(size_t) idx].tag, true, idx == current);
    }

    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetDisplay).withMinimumWidth (presetDisplay.getWidth()),
                        [this] (int result)
                        {
                            if (result > 0)
                                proc.loadPreset (result - 1);
                        });
}

void BigDSynthEditor::layoutKnobs (Rectangle<int> area, std::vector<Knob*> knobs)
{
    area = area.withTrimmedTop (30).reduced (10, 4);
    const int w = area.getWidth() / (int) knobs.size();
    for (auto* k : knobs)
        k->setBounds (area.removeFromLeft (w));
}

void BigDSynthEditor::resized()
{
    auto r = getLocalBounds().reduced (24, 0);

    // Header
    auto header = r.removeFromTop (84).withTrimmedTop (20).withTrimmedBottom (16);
    auto right = header.removeFromRight (520);
    auto presetArea = right.removeFromRight (320);
    nextButton.setBounds (presetArea.removeFromRight (28).withSizeKeepingCentre (18, 18));
    prevButton.setBounds (presetArea.removeFromLeft (28).withSizeKeepingCentre (18, 18));
    presetDisplay.setBounds (presetArea.reduced (4, 0));
    right.removeFromRight (20);
    auto modeArea = right.removeFromRight (176).withSizeKeepingCentre (176, 36);
    bassButton.setBounds (modeArea.removeFromLeft (86));
    modeArea.removeFromLeft (4);
    synthButton.setBounds (modeArea);

    // Row 1
    r.removeFromTop (12);
    auto row1 = r.removeFromTop (160);
    const int gap = 16;
    const int third = (row1.getWidth() - 2 * gap) / 3;
    oscPanel = row1.removeFromLeft (third);   row1.removeFromLeft (gap);
    filterPanel = row1.removeFromLeft (third); row1.removeFromLeft (gap);
    envPanel = row1;

    // Row 2
    r.removeFromTop (gap);
    auto row2 = r.removeFromTop (156);
    charPanel = row2.removeFromLeft (third + 40); row2.removeFromLeft (gap);
    fxPanel = row2;

    layoutKnobs (oscPanel, { &wave, &sub, &detune, &glide });
    layoutKnobs (filterPanel, { &cutoff, &reso, &envAmt, &talk });
    layoutKnobs (envPanel, { &attack, &decay, &sustain, &release });
    layoutKnobs (charPanel, { &vibrato, &vibRate, &octave, &bend, &volume });
    layoutKnobs (fxPanel, { &drive, &chorus, &delay, &delayTime, &reverb, &roomSize });

    monoButton.setBounds (charPanel.getRight() - 70, charPanel.getY() + 9, 58, 22);

    // Keyboard
    r.removeFromTop (30);
    keyboardArea = r.removeFromTop (104);
    keyboard.setBounds (keyboardArea);
    keyboard.setKeyWidth ((float) keyboardArea.getWidth() / 43.0f); // 43 white keys in C1..C7
}

void BigDSynthEditor::paint (Graphics& g)
{
    g.fillAll (GV::bg);

    // Logo + title
    if (logo.isValid())
    {
        const float h = 38.0f;
        const float w = h * (float) logo.getWidth() / (float) logo.getHeight();
        g.drawImage (logo, Rectangle<float> (24.0f, 24.0f, w, h), RectanglePlacement::centred);
    }

    g.setColour (GV::text);
    g.setFont (lnf.heading (28.0f));
    g.drawText ("BigDSynth", 100, 20, 220, 32, Justification::centredLeft, false);
    g.setColour (GV::muted);
    g.setFont (lnf.body (12.0f));
    g.drawText ("by Green View" + dot() + "West Coast", 101, 50, 220, 16, Justification::centredLeft, false);

    // Divider
    g.setColour (GV::border);
    g.drawHorizontalLine (84, 24.0f, (float) getWidth() - 24.0f);

    // Panels
    auto drawPanel = [&] (Rectangle<int> area, const String& title)
    {
        g.setColour (GV::panel);
        g.fillRoundedRectangle (area.toFloat(), 12.0f);
        g.setColour (GV::muted);
        g.setFont (lnf.label (11.0f).withExtraKerningFactor (0.14f));
        g.drawText (title, area.getX() + 16, area.getY() + 12, 220, 16, Justification::centredLeft, false);
    };

    drawPanel (oscPanel, "OSCILLATOR");
    drawPanel (filterPanel, "FILTER");
    drawPanel (envPanel, "ENVELOPE");
    drawPanel (charPanel, "CHARACTER");
    drawPanel (fxPanel, "AMBIENCE" + dot() + "FX");

    // Play-zone caption
    const bool bass = shownMode != 1;
    auto cap = keyboardArea.withHeight (20).translated (0, -24);
    g.setFont (lnf.label (11.0f).withExtraKerningFactor (0.1f));
    g.setColour (GV::muted);
    g.drawText ("KEYBOARD", cap, Justification::centredLeft, false);
    g.setColour (GV::darkGreen);
    g.drawText (bass ? "BASS ZONE" + dot() + "C1 - F#3" : "SYNTH ZONE" + dot() + "G3 - C7", cap, Justification::centredRight, false);
}
