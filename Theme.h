#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vsp::ui
{
namespace col
{
    const juce::Colour bg        { 0xff0f1115 };
    const juce::Colour bg2       { 0xff15181e };
    const juce::Colour panel     { 0xff1b1f26 };
    const juce::Colour panelHi   { 0xff232833 };
    const juce::Colour edge      { 0xff2c323d };
    const juce::Colour text      { 0xffdfe4ec };
    const juce::Colour dim       { 0xff7c8594 };
    const juce::Colour knobBody  { 0xff2a2f39 };

    const juce::Colour input  { 0xff5ec8ff };
    const juce::Colour gate   { 0xff8be07a };
    const juce::Colour fet    { 0xffff7a45 };
    const juce::Colour vca    { 0xffffc845 };
    const juce::Colour opto   { 0xffc58bff };
    const juce::Colour dyn    { 0xff4fe0c8 };
    const juce::Colour sat    { 0xffff5e8a };
    const juce::Colour lim    { 0xffe6ebf2 };
    const juce::Colour out    { 0xff5ec8ff };

    inline juce::Colour eqBand (int b)
    {
        static const juce::Colour c[] = { juce::Colour (0xffff6b6b), juce::Colour (0xffffa94d), juce::Colour (0xffffd43b),
                                          juce::Colour (0xff69db7c), juce::Colour (0xff4dabf7), juce::Colour (0xffcc5de8) };
        return c[b % 6];
    }
}

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

//==============================================================================
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, col::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, col::input.withAlpha (0.4f));
        setColour (juce::Label::textColourId, col::text);
        setColour (juce::TextEditor::backgroundColourId, col::bg);
        setColour (juce::TextEditor::textColourId, col::text);
        setColour (juce::TextEditor::highlightColourId, col::input.withAlpha (0.4f));
        setColour (juce::CaretComponent::caretColourId, col::text);
        setColour (juce::ComboBox::backgroundColourId, col::bg2);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::ComboBox::outlineColourId, col::edge);
        setColour (juce::ComboBox::arrowColourId, col::dim);
        setColour (juce::PopupMenu::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::panelHi);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TooltipWindow::backgroundColourId, col::panel);
        setColour (juce::TooltipWindow::textColourId, col::text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
        const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float trackW = juce::jmax (2.5f, radius * 0.13f);
        const float arcR = radius - trackW * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const bool enabled = s.isEnabled();

        // track
        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (col::bg);
        g.strokePath (track, juce::PathStrokeType (trackW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // value arc (bipolar params start from the centre)
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
        juce::Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        const auto ac = enabled ? accent : accent.withSaturation (0.0f).withAlpha (0.4f);
        g.setColour (ac.withAlpha (0.25f));
        g.strokePath (val, juce::PathStrokeType (trackW * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ac);
        g.strokePath (val, juce::PathStrokeType (trackW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // body
        const float bodyR = arcR - trackW * 1.4f;
        juce::ColourGradient grad (col::knobBody.brighter (0.35f), c.x, c.y - bodyR,
                                   col::knobBody.darker (0.5f), c.x, c.y + bodyR, false);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2, 1.0f);

        // pointer
        juce::Path ptr;
        const float pw = juce::jmax (2.0f, bodyR * 0.14f);
        ptr.addRoundedRectangle (-pw * 0.5f, -bodyR + 2.0f, pw, bodyR * 0.55f, pw * 0.5f);
        g.setColour (enabled ? juce::Colours::white : col::dim);
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const auto accent = b.findColour (juce::ToggleButton::tickColourId);
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        g.setColour (on ? accent.withAlpha (0.18f) : col::bg2);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (on ? accent.withAlpha (0.9f) : (over ? col::dim : col::edge));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);

        auto led = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.32f);
        if (on)
        {
            g.setColour (accent.withAlpha (0.35f));
            g.fillEllipse (led.expanded (2.5f));
        }
        g.setColour (on ? accent : col::edge.brighter (0.2f));
        g.fillEllipse (led);

        g.setColour (on ? col::text : col::dim);
        g.setFont (font (juce::jmin (12.0f, r.getHeight() * 0.62f), true));
        g.drawText (b.getButtonText(), r.withTrimmedRight (4.0f), juce::Justification::centred, false);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    juce::Font getComboBoxFont (juce::ComboBox& b) override { return font (juce::jmin (13.0f, (float) b.getHeight() * 0.55f), true); }
    juce::Font getPopupMenuFont() override { return font (14.0f); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setJustificationType (juce::Justification::centredLeft);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (font (11.5f));
        l->setJustificationType (juce::Justification::centred);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::outlineWhenEditingColourId, col::edge);
        return l;
    }
};
} // namespace vsp::ui
