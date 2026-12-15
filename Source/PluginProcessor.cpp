#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace vsp;

//==============================================================================
// Factory presets: only the values that differ from the defaults are listed.
namespace
{
struct Preset
{
    const char* name;
    std::vector<std::pair<juce::String, float>> values;
};

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets {
        { "Init / Default", {} },

        { "Pop Lead Vocal", {
            { "hpf_freq", 90 }, { "hpf_slope", 1 },
            { "eq1_gain", -1.0f }, { "eq1_freq", 120 },
            { "eq2_freq", 320 }, { "eq2_gain", -2.5f }, { "eq2_q", 1.2f },
            { "eq4_freq", 3500 }, { "eq4_gain", 2.0f }, { "eq4_q", 1.0f },
            { "eq5_freq", 8000 }, { "eq5_gain", 1.5f },
            { "eq6_freq", 16000 }, { "eq6_gain", 3.0f },
            { "fet_on", 1 }, { "fet_thr", -20 }, { "fet_ratio", 0 }, { "fet_att", 0.3f }, { "fet_rel", 120 }, { "fet_out", 3 }, { "fet_color", 25 },
            { "opto_on", 1 }, { "opto_pr", 35 }, { "opto_gain", 3 },
            { "dyn_on", 1 }, { "dyn_freq", 3200 }, { "dyn_thr", -32 }, { "dyn_range", 5 },
            { "sat_on", 1 }, { "sat_type", 0 }, { "sat_drive", 4 }, { "sat_mix", 40 },
            { "lim_on", 1 }, { "lim_drive", 2 }, { "lim_ceil", -0.5f } } },

        { "Rap / Hip-Hop Lead", {
            { "hpf_freq", 100 },
            { "eq2_freq", 250 }, { "eq2_gain", -3.0f },
            { "eq4_freq", 4500 }, { "eq4_gain", 3.0f },
            { "eq6_gain", 2.5f },
            { "fet_on", 1 }, { "fet_thr", -22 }, { "fet_ratio", 1 }, { "fet_att", 0.2f }, { "fet_rel", 80 }, { "fet_out", 4 }, { "fet_color", 40 },
            { "vca_on", 1 }, { "vca_thr", -18 }, { "vca_ratio", 3 }, { "vca_att", 15 }, { "vca_rel", 120 }, { "vca_auto", 1 }, { "vca_makeup", 2 },
            { "opto_on", 1 }, { "opto_pr", 25 }, { "opto_gain", 2 },
            { "dyn_on", 1 }, { "dyn_freq", 3800 }, { "dyn_thr", -30 }, { "dyn_range", 6 },
            { "sat_on", 1 }, { "sat_type", 1 }, { "sat_drive", 6 }, { "sat_mix", 50 },
            { "lim_on", 1 }, { "lim_drive", 3 } } },

        { "Rock / Aggressive", {
            { "hpf_freq", 110 },
            { "eq2_freq", 400 }, { "eq2_gain", -3.0f },
            { "eq3_freq", 1800 }, { "eq3_gain", 2.5f },
            { "eq6_gain", 1.5f },
            { "fet_on", 1 }, { "fet_thr", -24 }, { "fet_ratio", 4 }, { "fet_att", 0.1f }, { "fet_rel", 100 }, { "fet_out", 5 }, { "fet_color", 70 }, { "fet_mix", 70 },
            { "opto_on", 1 }, { "opto_pr", 40 }, { "opto_mode", 1 }, { "opto_gain", 3 },
            { "dyn_on", 1 }, { "dyn_freq", 3800 }, { "dyn_thr", -28 }, { "dyn_range", 8 },
            { "sat_on", 1 }, { "sat_type", 2 }, { "sat_drive", 10 }, { "sat_mix", 60 },
            { "lim_on", 1 }, { "lim_drive", 3 } } },

        { "Ballad / Smooth", {
            { "hpf_freq", 75 },
            { "eq1_freq", 150 }, { "eq1_gain", 1.0f },
            { "eq4_freq", 3000 }, { "eq4_gain", -1.0f },
            { "eq6_gain", 2.0f },
            { "fet_on", 1 }, { "fet_thr", -14 }, { "fet_att", 1.5f }, { "fet_rel", 300 }, { "fet_color", 10 }, { "fet_out", 1 },
            { "opto_on", 1 }, { "opto_pr", 45 }, { "opto_gain", 4 }, { "opto_emph", 40 },
            { "sat_on", 1 }, { "sat_type", 1 }, { "sat_drive", 3 }, { "sat_mix", 30 } } },

        { "Podcast / Voiceover", {
            { "hpf_freq", 80 },
            { "gate_on", 1 }, { "gate_mode", 1 }, { "gate_thr", -48 }, { "gate_range", 12 },
            { "eq2_freq", 250 }, { "eq2_gain", -2.0f },
            { "eq4_freq", 3000 }, { "eq4_gain", 2.0f },
            { "fet_on", 0 },
            { "vca_on", 1 }, { "vca_thr", -24 }, { "vca_ratio", 3 }, { "vca_rms", 1 }, { "vca_auto", 1 }, { "vca_makeup", 4 },
            { "opto_on", 1 }, { "opto_pr", 30 }, { "opto_gain", 2 },
            { "lim_on", 1 }, { "lim_drive", 4 }, { "lim_ceil", -1.0f } } },

        { "Backing Vocals", {
            { "hpf_freq", 150 }, { "hpf_slope", 1 },
            { "lpf_on", 1 }, { "lpf_freq", 14000 },
            { "eq1_gain", -3.0f },
            { "eq2_freq", 300 }, { "eq2_gain", -4.0f },
            { "eq6_gain", 1.0f },
            { "fet_on", 0 },
            { "vca_on", 1 }, { "vca_thr", -24 }, { "vca_ratio", 4 }, { "vca_att", 5 }, { "vca_rel", 100 }, { "vca_makeup", 3 },
            { "opto_on", 1 }, { "opto_pr", 40 }, { "opto_gain", 3 },
            { "out_width", 130 } } },

        { "Parallel NY Crush", {
            { "fet_on", 1 }, { "fet_thr", -30 }, { "fet_ratio", 4 }, { "fet_att", 0.05f }, { "fet_rel", 60 }, { "fet_out", 8 }, { "fet_color", 50 }, { "fet_mix", 35 },
            { "opto_on", 0 },
            { "eq4_gain", 1.5f }, { "eq6_gain", 2.0f } } },

        { "Telephone / Lo-Fi", {
            { "hpf_freq", 400 }, { "hpf_slope", 3 },
            { "lpf_on", 1 }, { "lpf_freq", 3500 }, { "lpf_slope", 1 },
            { "eq3_freq", 1500 }, { "eq3_gain", 6.0f }, { "eq3_q", 1.5f },
            { "fet_on", 1 }, { "fet_thr", -26 }, { "fet_ratio", 2 }, { "fet_out", 6 }, { "fet_color", 60 },
            { "sat_on", 1 }, { "sat_type", 2 }, { "sat_drive", 14 }, { "sat_mix", 100 } } },
    };
    return presets;
}
} // namespace

//==============================================================================
VoxStripProcessor::VoxStripProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VoxStripPro", params::createLayout())
{
    cacheParams();
}

void VoxStripProcessor::cacheParams()
{
    inGain = p ("in_gain"); inPhase = p ("in_phase");
    hpfOn = p ("hpf_on"); hpfFreq = p ("hpf_freq"); hpfSlope = p ("hpf_slope");
    lpfOn = p ("lpf_on"); lpfFreq = p ("lpf_freq"); lpfSlope = p ("lpf_slope");

    gateOn = p ("gate_on"); gateMode = p ("gate_mode"); gateThr = p ("gate_thr"); gateRange = p ("gate_range");
    gateAtt = p ("gate_att"); gateHold = p ("gate_hold"); gateRel = p ("gate_rel"); gateHyst = p ("gate_hyst"); gateSc = p ("gate_schpf");

    eqPos = p ("eq_pos"); compOrder = p ("comp_order");
    for (int b = 0; b < 6; ++b)
    {
        eqOn[b] = p (params::eqId (b, "on"));  eqFreq[b] = p (params::eqId (b, "freq"));
        eqGain[b] = p (params::eqId (b, "gain")); eqQ[b] = p (params::eqId (b, "q"));
    }

    fetOn = p ("fet_on"); fetThr = p ("fet_thr"); fetRatio = p ("fet_ratio"); fetAtt = p ("fet_att");
    fetRel = p ("fet_rel"); fetOut = p ("fet_out"); fetMix = p ("fet_mix"); fetColor = p ("fet_color");

    vcaOn = p ("vca_on"); vcaThr = p ("vca_thr"); vcaRatio = p ("vca_ratio"); vcaAtt = p ("vca_att"); vcaRel = p ("vca_rel");
    vcaAuto = p ("vca_auto"); vcaKnee = p ("vca_knee"); vcaRms = p ("vca_rms"); vcaMakeup = p ("vca_makeup");
    vcaMix = p ("vca_mix"); vcaSc = p ("vca_schpf");

    optoOn = p ("opto_on"); optoPr = p ("opto_pr"); optoGain = p ("opto_gain"); optoMode = p ("opto_mode");
    optoEmph = p ("opto_emph"); optoMix = p ("opto_mix");

    dynOn = p ("dyn_on"); dynFreq = p ("dyn_freq"); dynQ = p ("dyn_q"); dynThr = p ("dyn_thr");
    dynRange = p ("dyn_range"); dynAtt = p ("dyn_att"); dynRel = p ("dyn_rel"); dynListen = p ("dyn_listen");

    satOn = p ("sat_on"); satType = p ("sat_type"); satDrive = p ("sat_drive"); satTone = p ("sat_tone"); satMix = p ("sat_mix");
    limOn = p ("lim_on"); limDrive = p ("lim_drive"); limCeil = p ("lim_ceil"); limRel = p ("lim_rel");
    outGain = p ("out_gain"); outWidth = p ("out_width");
}

bool VoxStripProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void VoxStripProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSR = sampleRate;
    const int maxBlock = std::max (samplesPerBlock, kChunk);
    work.setSize (2, maxBlock, false, true, true);
    monoTmp.assign ((size_t) maxBlock, 0.0f);

    filters.prepare (sampleRate);
    gate.prepare (sampleRate);
    eq.prepare (sampleRate);
    fet.prepare (sampleRate);
    vca.prepare (sampleRate);
    opto.prepare (sampleRate);
    dyn.prepare (sampleRate);
    sat.prepare (sampleRate, kChunk);
    limiter.prepare (sampleRate, kChunk);

    inGainCur = db2g (inGain.get());
    outGainCur = db2g (outGain.get());
    widthCur = outWidth.get() * 0.01f;
    rmsL = rmsR = 0.0f;
    rmsC = (float) std::exp (-1.0 / (0.3 * sampleRate));

    setLatencySamples (limiter.getLatency() + juce::roundToInt (sat.getLatency()));
}

void VoxStripProcessor::updateModules()
{
    filters.set (hpfOn.on(), hpfFreq.get(), hpfSlope.idx(), lpfOn.on(), lpfFreq.get(), lpfSlope.idx());

    gate.set (gateMode.idx() == 1, gateThr.get(), gateRange.get(), gateAtt.get(), gateHold.get(),
              gateRel.get(), gateHyst.get(), gateSc.get());

    for (int b = 0; b < 6; ++b)
        eq.setBand (b, eqOn[b].on(), eqFreq[b].get(), eqGain[b].get(), eqQ[b].get());

    fet.set (fetThr.get(), fetRatio.idx(), fetAtt.get(), fetRel.get(), fetOut.get(), fetMix.get(), fetColor.get());
    vca.set (vcaThr.get(), vcaRatio.get(), vcaAtt.get(), vcaRel.get(), vcaAuto.on(), vcaKnee.get(), vcaRms.on(),
             vcaMakeup.get(), vcaMix.get(), vcaSc.get());
    opto.set (optoPr.get(), optoGain.get(), optoMode.idx() == 1, optoEmph.get(), optoMix.get());
    dyn.set (dynFreq.get(), dynQ.get(), dynThr.get(), dynRange.get(), dynAtt.get(), dynRel.get(), dynListen.on());
    sat.set (satOn.on(), satType.idx(), satDrive.get(), satTone.get(), satMix.get());
    limiter.set (limOn.on(), limDrive.get(), limCeil.get(), limRel.get());
}

void VoxStripProcessor::runComp (int which, float* L, float* R, int n)
{
    switch (which)
    {
        case 0: if (fetOn.on())  fet.process (L, R, n);  break;
        case 1: if (vcaOn.on())  vca.process (L, R, n);  break;
        case 2: if (optoOn.on()) opto.process (L, R, n); break;
        default: break;
    }
}

static void gainRamp (float* L, float* R, int n, float g0, float g1)
{
    if (std::abs (g1 - g0) < 1.0e-6f)
    {
        if (std::abs (g0 - 1.0f) < 1.0e-6f) return;
        for (int i = 0; i < n; ++i) { L[i] *= g0; R[i] *= g0; }
        return;
    }
    const float step = (g1 - g0) / (float) n;
    float g = g0;
    for (int i = 0; i < n; ++i) { g += step; L[i] *= g; R[i] *= g; }
}

void VoxStripProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = std::min (getTotalNumInputChannels(), buffer.getNumChannels());
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    if (n == 0 || numCh == 0) return;

    if (work.getNumSamples() < n)   // host sent a bigger block than announced
    {
        work.setSize (2, n, false, true, true);
        monoTmp.assign ((size_t) n, 0.0f);
    }

    work.copyFrom (0, 0, buffer, 0, 0, n);
    work.copyFrom (1, 0, buffer, numCh > 1 ? 1 : 0, 0, n);

    static const int orders[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
    const int* order = orders[std::clamp (compOrder.idx(), 0, 5)];
    const bool eqPre = eqPos.idx() == 0;

    float inPkL = 0, inPkR = 0, outPkL = 0, outPkR = 0;
    float grGateMax = 0, grFetMax = 0, grVcaMax = 0, grOptoMax = 0, grDynMax = 0, grLimMax = 0;

    for (int start = 0; start < n; start += kChunk)
    {
        const int len = std::min (kChunk, n - start);
        float* L = work.getWritePointer (0) + start;
        float* R = work.getWritePointer (1) + start;

        updateModules();

        // ---- input trim + phase
        float gIn = db2g (inGain.get());
        if (inPhase.on()) gIn = -gIn;
        gainRamp (L, R, len, inGainCur, gIn);
        inGainCur = gIn;

        for (int i = 0; i < len; ++i)
        {
            inPkL = std::max (inPkL, std::abs (L[i]));
            inPkR = std::max (inPkR, std::abs (R[i]));
            monoTmp[(size_t) i] = 0.5f * (L[i] + R[i]);
        }
        preFifo.push (monoTmp.data(), len);

        // ---- chain
        filters.process (L, R, len);
        if (gateOn.on()) { gate.process (L, R, len); grGateMax = std::max (grGateMax, gate.getGR()); }
        if (eqPre) eq.process (L, R, len);
        for (int c = 0; c < 3; ++c) runComp (order[c], L, R, len);
        if (! eqPre) eq.process (L, R, len);
        if (dynOn.on()) { dyn.process (L, R, len); grDynMax = std::max (grDynMax, dyn.getGR()); }
        sat.process (L, R, len);
        limiter.process (L, R, len);

        if (fetOn.on())  grFetMax  = std::max (grFetMax, fet.getGR());
        if (vcaOn.on())  grVcaMax  = std::max (grVcaMax, vca.getGR());
        if (optoOn.on()) grOptoMax = std::max (grOptoMax, opto.getGR());
        if (limOn.on())  grLimMax  = std::max (grLimMax, limiter.getGR());

        // ---- output: width + gain
        const float wT = outWidth.get() * 0.01f;
        const float w0 = widthCur;
        for (int i = 0; i < len; ++i)
        {
            const float w = w0 + (wT - w0) * (float) (i + 1) / (float) len;
            const float m = 0.5f * (L[i] + R[i]);
            const float s = 0.5f * (L[i] - R[i]) * w;
            L[i] = m + s; R[i] = m - s;
        }
        widthCur = wT;

        const float gOut = db2g (outGain.get());
        gainRamp (L, R, len, outGainCur, gOut);
        outGainCur = gOut;

        for (int i = 0; i < len; ++i)
        {
            const float al = std::abs (L[i]), ar = std::abs (R[i]);
            outPkL = std::max (outPkL, al); outPkR = std::max (outPkR, ar);
            rmsL = L[i] * L[i] + (rmsL - L[i] * L[i]) * rmsC;
            rmsR = R[i] * R[i] + (rmsR - R[i] * R[i]) * rmsC;
            monoTmp[(size_t) i] = 0.5f * (L[i] + R[i]);
        }
        postFifo.push (monoTmp.data(), len);
    }

    // ---- write back
    if (numCh == 1)
        buffer.copyFrom (0, 0, work, 0, 0, n);
    else
    {
        buffer.copyFrom (0, 0, work, 0, 0, n);
        buffer.copyFrom (1, 0, work, 1, 0, n);
    }

    // ---- meters (UI applies ballistics)
    auto upd = [] (std::atomic<float>& a, float v) { a.store (std::max (a.load(), v)); };
    upd (meters.inL, g2db (inPkL));   upd (meters.inR, g2db (inPkR));
    upd (meters.outL, g2db (outPkL)); upd (meters.outR, g2db (outPkR));
    meters.outRmsL.store (g2db (std::sqrt (rmsL)));
    meters.outRmsR.store (g2db (std::sqrt (rmsR)));
    upd (meters.grGate, grGateMax); upd (meters.grFet, grFetMax); upd (meters.grVca, grVcaMax);
    upd (meters.grOpto, grOptoMax); upd (meters.grDyn, grDynMax); upd (meters.grLim, grLimMax);
}

//==============================================================================
int VoxStripProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String VoxStripProcessor::getProgramName (int index)
{
    const auto& ps = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? juce::String (ps[(size_t) index].name) : juce::String();
}

void VoxStripProcessor::setCurrentProgram (int index)
{
    const auto& ps = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) ps.size())) return;
    currentProgram = index;

    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : ps[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

void VoxStripProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VoxStripProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* VoxStripProcessor::createEditor() { return new VoxStripEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxStripProcessor(); }
