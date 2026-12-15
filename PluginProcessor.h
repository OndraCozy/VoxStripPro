#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "DSP/Equalizers.h"
#include "DSP/Dynamics.h"
#include "DSP/SatLimiter.h"
#include "DSP/AnalyzerFifo.h"

class VoxStripProcessor : public juce::AudioProcessor
{
public:
    VoxStripProcessor();
    ~VoxStripProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    struct Meters
    {
        std::atomic<float> inL { -100.f }, inR { -100.f }, outL { -100.f }, outR { -100.f };
        std::atomic<float> outRmsL { -100.f }, outRmsR { -100.f };
        std::atomic<float> grGate { 0.f }, grFet { 0.f }, grVca { 0.f }, grOpto { 0.f }, grDyn { 0.f }, grLim { 0.f };
    } meters;

    vsp::AnalyzerFifo preFifo, postFifo;
    double getCurrentSampleRate() const { return currentSR.load(); }

private:
    struct P
    {
        std::atomic<float>* v = nullptr;
        float get() const { return v->load(); }
        bool on() const { return v->load() > 0.5f; }
        int idx() const { return (int) v->load(); }
    };
    P p (const char* id) { return P { apvts.getRawParameterValue (id) }; }
    P p (const juce::String& id) { return P { apvts.getRawParameterValue (id) }; }

    void cacheParams();
    void updateModules();
    void runComp (int which, float* L, float* R, int n);

    // params
    P inGain, inPhase, hpfOn, hpfFreq, hpfSlope, lpfOn, lpfFreq, lpfSlope;
    P gateOn, gateMode, gateThr, gateRange, gateAtt, gateHold, gateRel, gateHyst, gateSc;
    P eqPos, compOrder;
    P eqOn[6], eqFreq[6], eqGain[6], eqQ[6];
    P fetOn, fetThr, fetRatio, fetAtt, fetRel, fetOut, fetMix, fetColor;
    P vcaOn, vcaThr, vcaRatio, vcaAtt, vcaRel, vcaAuto, vcaKnee, vcaRms, vcaMakeup, vcaMix, vcaSc;
    P optoOn, optoPr, optoGain, optoMode, optoEmph, optoMix;
    P dynOn, dynFreq, dynQ, dynThr, dynRange, dynAtt, dynRel, dynListen;
    P satOn, satType, satDrive, satTone, satMix;
    P limOn, limDrive, limCeil, limRel;
    P outGain, outWidth;

    // DSP
    vsp::InputFilters filters;
    vsp::Gate gate;
    vsp::ToneEQ eq;
    vsp::FetComp fet;
    vsp::VcaComp vca;
    vsp::OptoComp opto;
    vsp::DynamicBand dyn;
    vsp::Saturator sat;
    vsp::Limiter limiter;

    juce::AudioBuffer<float> work;
    std::vector<float> monoTmp;
    float inGainCur = 1.0f, outGainCur = 1.0f, widthCur = 1.0f;
    float rmsL = 0, rmsR = 0, rmsC = 0.99f;
    std::atomic<double> currentSR { 48000.0 };
    int currentProgram = 0;

    static constexpr int kChunk = 64;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxStripProcessor)
};
