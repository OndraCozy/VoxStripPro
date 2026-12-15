#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"

namespace vsp::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (APVTS& state, const juce::String& paramId, const juce::String& title, juce::Colour accent, bool bipolar = false)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 15);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setMouseDragSensitivity (220);
        slider.setVelocityBasedMode (false);
        addAndMakeVisible (slider);

        label.setText (title, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (font (11.0f, true));
        label.setColour (juce::Label::textColourId, col::dim);
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);

        attachment = std::make_unique<APVTS::SliderAttachment> (state, paramId, slider);
        if (auto* p = state.getParameter (paramId))
        {
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
            slider.setTooltip (p->getName (64) + "  (double-click = reset)");
        }
    }

    // Short value text for narrow knobs (e.g. "3.5k", "+2.0")
    void setCompact (juce::RangedAudioParameter* p)
    {
        if (p == nullptr) return;
        const auto unit = p->getLabel();
        slider.textFromValueFunction = [p, unit] (double v) -> juce::String
        {
            if (unit == "Hz") return v >= 1000.0 ? juce::String (v / 1000.0, v >= 10000.0 ? 1 : 2) + "k" : juce::String (juce::roundToInt (v));
            if (unit == "dB") return (v > 0.04 ? "+" : "") + juce::String (v, 1);
            return p->getText (p->convertTo0to1 ((float) v), 8);
        };
        slider.updateText();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, r.getWidth(), 15);
        slider.setBounds (r);
    }

    juce::Slider slider;
    juce::Label label;

private:
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

//==============================================================================
class Toggle : public juce::ToggleButton
{
public:
    Toggle (APVTS& state, const juce::String& paramId, const juce::String& buttonText, juce::Colour accent)
        : juce::ToggleButton (buttonText)
    {
        setColour (juce::ToggleButton::tickColourId, accent);
        attachment = std::make_unique<APVTS::ButtonAttachment> (state, paramId, *this);
        if (auto* p = state.getParameter (paramId)) setTooltip (p->getName (64));
    }

private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

//==============================================================================
class Choice : public juce::ComboBox
{
public:
    Choice (APVTS& state, const juce::String& paramId)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
            addItemList (c->choices, 1);
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (state, paramId, *this);
    }

private:
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

//==============================================================================
class Panel : public juce::Component
{
public:
    Panel (const juce::String& t, juce::Colour a) : title (t), accent (a) { setInterceptsMouseClicks (false, true); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        juce::ColourGradient grad (col::panel.brighter (0.04f), 0, 0, col::panel.darker (0.15f), 0, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (col::edge);
        g.drawRoundedRectangle (r, 8.0f, 1.0f);

        auto head = r.removeFromTop ((float) headerHeight);
        g.setColour (accent);
        g.fillRoundedRectangle (head.removeFromLeft (4.0f).reduced (0, 7.0f).translated (8.0f, 0), 2.0f);
        g.setColour (col::text);
        g.setFont (font (13.0f, true));
        g.drawText (title, head.withTrimmedLeft (18.0f), juce::Justification::centredLeft, false);
        if (subtitle.isNotEmpty())
        {
            g.setColour (col::dim);
            g.setFont (font (10.5f));
            g.drawText (subtitle, head.withTrimmedLeft (18.0f + juce::GlyphArrangement::getStringWidth (font (13.0f, true), title) + 8.0f),
                        juce::Justification::centredLeft, false);
        }
    }

    // content area in the PARENT's coordinate space (siblings are laid out there)
    juce::Rectangle<int> content() const { return getBounds().withTrimmedTop (headerHeight).reduced (8, 4); }

    juce::String title, subtitle;
    juce::Colour accent;
    int headerHeight = 30;
};

//==============================================================================
// Vertical peak + RMS meter with peak hold, scale -60 .. +6 dB
class LevelMeter : public juce::Component
{
public:
    std::function<float()> getPeak, getRms;

    void update()
    {
        const float p = getPeak ? getPeak() : -100.0f;
        peak = p > peak ? p : juce::jmax (p, peak - 1.2f);
        if (p > hold) { hold = p; holdTimer = 45; }
        else if (--holdTimer < 0) hold = juce::jmax (-100.0f, hold - 0.8f);
        if (getRms) { const float r = getRms(); rms = r > rms ? r : juce::jmax (r, rms - 0.8f); }
        if (p > -0.05f) clipTimer = 60; else if (clipTimer > 0) --clipTimer;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto clip = r.removeFromTop (5.0f);
        g.setColour (clipTimer > 0 ? juce::Colour (0xffff4040) : col::bg2);
        g.fillRoundedRectangle (clip, 1.5f);
        r.removeFromTop (2.0f);

        g.setColour (col::bg);
        g.fillRoundedRectangle (r, 2.0f);

        auto yFor = [&r] (float db) { return r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f); };

        juce::ColourGradient grad (juce::Colour (0xff2ecc71), 0, r.getBottom(), juce::Colour (0xffff3b3b), 0, r.getY(), false);
        grad.addColour ((-18.0 + 60.0) / 66.0, juce::Colour (0xff9be15d));
        grad.addColour ((-6.0 + 60.0) / 66.0, juce::Colour (0xffffd23f));
        g.setGradientFill (grad);
        const float yp = yFor (peak);
        g.setOpacity (0.45f);
        g.fillRect (juce::Rectangle<float> (r.getX() + 1, yp, r.getWidth() - 2, r.getBottom() - yp));
        g.setOpacity (1.0f);
        if (getRms)
        {
            const float yr = yFor (rms);
            g.fillRect (juce::Rectangle<float> (r.getX() + 1, yr, r.getWidth() - 2, r.getBottom() - yr));
        }
        else
            g.fillRect (juce::Rectangle<float> (r.getX() + 1, yp, r.getWidth() - 2, r.getBottom() - yp));

        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillRect (r.getX() + 1, yFor (hold) - 1.0f, r.getWidth() - 2, 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        for (float db : { 0.0f, -6.0f, -12.0f, -18.0f, -24.0f, -36.0f, -48.0f })
            g.fillRect (r.getX(), yFor (db), r.getWidth(), 1.0f);
    }

    float currentPeak() const { return hold; }

private:
    float peak = -100.0f, hold = -100.0f, rms = -100.0f;
    int holdTimer = 0, clipTimer = 0;
};

//==============================================================================
// Horizontal gain-reduction meter (0 .. 24 dB)
class GRMeter : public juce::Component
{
public:
    GRMeter (const juce::String& n, juce::Colour c) : name (n), colour (c) {}
    std::function<float()> getGR;
    std::function<bool()> isActive;

    void update()
    {
        const float v = getGR ? getGR() : 0.0f;
        value = v > value ? v : juce::jmax (v, value - 0.6f);
        if (v > maxHold) { maxHold = v; holdTimer = 60; }
        else if (--holdTimer < 0) maxHold = juce::jmax (0.0f, maxHold - 0.3f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool active = isActive ? isActive() : true;
        auto r = getLocalBounds().toFloat();
        auto nameR = r.removeFromLeft (40.0f);
        auto valR = r.removeFromRight (44.0f);
        g.setFont (font (11.0f, true));
        g.setColour (active ? colour : col::dim.withAlpha (0.5f));
        g.drawText (name, nameR, juce::Justification::centredLeft, false);

        auto bar = r.reduced (2.0f, r.getHeight() * 0.22f);
        g.setColour (col::bg);
        g.fillRoundedRectangle (bar, 2.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, value / 24.0f);
        if (active && frac > 0.0f)
        {
            g.setColour (colour.withAlpha (0.85f));
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * frac), 2.0f);
        }
        if (active && maxHold > 0.05f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.fillRect (bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, maxHold / 24.0f) - 1.0f, bar.getY(), 2.0f, bar.getHeight());
        }
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        for (float db : { 3.0f, 6.0f, 12.0f, 18.0f })
            g.fillRect (bar.getX() + bar.getWidth() * db / 24.0f, bar.getY(), 1.0f, bar.getHeight());

        g.setColour (active ? col::text : col::dim.withAlpha (0.5f));
        g.setFont (font (11.0f));
        g.drawText (active ? "-" + juce::String (value, 1) : juce::String ("off"), valR, juce::Justification::centredRight, false);
    }

private:
    juce::String name;
    juce::Colour colour;
    float value = 0.0f, maxHold = 0.0f;
    int holdTimer = 0;
};
} // namespace vsp::ui
