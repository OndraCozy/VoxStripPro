#pragma once
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/Widgets.h"
#include "UI/EQDisplay.h"

//==============================================================================
// Fixed-size design canvas (1280 x 860), scaled by the editor
class MainView : public juce::Component
{
public:
    static constexpr int W = 1280, H = 860;
    explicit MainView (VoxStripProcessor&);
    ~MainView() override;
    vsp::ui::LookAndFeel& getLnf() { return lnf; }
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    using Knob = vsp::ui::Knob;
    using Toggle = vsp::ui::Toggle;
    using Choice = vsp::ui::Choice;
    using Panel = vsp::ui::Panel;

    Knob* knob (const juce::String& id, const juce::String& title, juce::Colour c, bool bipolar = false);
    Toggle* toggle (const juce::String& id, const juce::String& text, juce::Colour c);
    Choice* choice (const juce::String& id);
    Panel* panel (const juce::String& title, const juce::String& sub, juce::Colour c);

    void layoutModule (Panel& p, Toggle* power, std::vector<Knob*> knobs, int cols, std::vector<juce::Component*> bottom);
    void refreshPresetBox();

    vsp::ui::LookAndFeel lnf;   // must outlive (be declared before) all child components
    VoxStripProcessor& proc;
    juce::AudioProcessorValueTreeState& state;

    juce::OwnedArray<juce::Component> owned;

    // header
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    Choice* compOrder = nullptr;
    Choice* eqPos = nullptr;

    // panels
    Panel *pInput{}, *pOutput{}, *pEqBands{}, *pGate{}, *pFet{}, *pVca{}, *pOpto{}, *pDyn{}, *pSat{}, *pLim{};

    // input
    Knob *inGain{}, *hpfFreq{}, *lpfFreq{};
    Toggle *phase{}, *hpfOn{}, *lpfOn{};
    Choice *hpfSlope{}, *lpfSlope{};
    vsp::ui::LevelMeter inMeterL, inMeterR;

    // eq
    std::unique_ptr<vsp::ui::EQDisplay> eqDisplay;
    Toggle* eqOn[6] {};
    Knob* eqF[6] {}; Knob* eqG[6] {}; Knob* eqQ[6] {};

    // modules
    Toggle *gateOn{}, *fetOn{}, *vcaOn{}, *optoOn{}, *dynOn{}, *satOn{}, *limOn{};
    std::vector<Knob*> gateK, fetK, vcaK, optoK, dynK, satK, limK;
    Choice *gateMode{}, *optoMode{}, *satType{};
    Toggle *vcaAuto{}, *vcaRms{}, *dynListen{};

    // output
    Knob *outGain{}, *outWidth{};
    vsp::ui::LevelMeter outMeterL, outMeterR;
    std::unique_ptr<vsp::ui::GRMeter> grGate, grFet, grVca, grOpto, grDyn, grLim;
    juce::Label outPeakLabel, grCaption;

    float grCache[6] {};
    float inPk[2] { -100, -100 }, outPk[2] { -100, -100 };
    int lastProgram = -1;
};

//==============================================================================
class VoxStripEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoxStripEditor (VoxStripProcessor&);
    ~VoxStripEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    void timerCallback() override { view.tick(); }

    MainView view;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxStripEditor)
};
