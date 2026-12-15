#include "PluginEditor.h"

using namespace vsp::ui;

//==============================================================================
MainView::MainView (VoxStripProcessor& p) : proc (p), state (p.apvts)
{
    setLookAndFeel (&lnf);

    // ---------------- header
    addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Presets");
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
        lastProgram = idx;
    };
    for (auto* b : { &prevBtn, &nextBtn })
    {
        addAndMakeVisible (b);
        b->setColour (juce::TextButton::buttonColourId, col::bg2);
        b->setColour (juce::TextButton::textColourOffId, col::text);
    }
    prevBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); refreshPresetBox(); };
    nextBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); refreshPresetBox(); };
    refreshPresetBox();

    compOrder = choice ("comp_order");
    eqPos = choice ("eq_pos");
    compOrder->setTooltip ("Order of the three compressors");
    eqPos->setTooltip ("EQ before or after the compressors");

    // ---------------- panels
    pInput   = panel ("INPUT", "trim / filters", col::input);
    pOutput  = panel ("OUTPUT", "", col::out);
    pEqBands = panel ("EQUALIZER", "6 bands + HPF/LPF  |  drag nodes in the display", col::eqBand (3));
    pGate    = panel ("GATE", "", col::gate);
    pFet     = panel ("FET", "fast", col::fet);
    pVca     = panel ("VCA", "clean", col::vca);
    pOpto    = panel ("OPTO", "slow", col::opto);
    pDyn     = panel ("DYN EQ", "", col::dyn);
    pSat     = panel ("SATURATION", "", col::sat);
    pLim     = panel ("LIMITER", "", col::lim);

    // ---------------- input
    inGain  = knob ("in_gain", "INPUT", col::input, true);
    phase   = toggle ("in_phase", "PHASE", col::input);
    hpfOn   = toggle ("hpf_on", "HPF", col::input);
    hpfFreq = knob ("hpf_freq", "FREQ", col::input);
    hpfSlope = choice ("hpf_slope");
    lpfOn   = toggle ("lpf_on", "LPF", col::input);
    lpfFreq = knob ("lpf_freq", "FREQ", col::input);
    lpfSlope = choice ("lpf_slope");
    addAndMakeVisible (inMeterL); addAndMakeVisible (inMeterR);
    inMeterL.getPeak = [this] { return inPk[0]; };
    inMeterR.getPeak = [this] { return inPk[1]; };

    // ---------------- EQ
    eqDisplay = std::make_unique<EQDisplay> (proc);
    addAndMakeVisible (*eqDisplay);
    for (int b = 0; b < 6; ++b)
    {
        const auto c = col::eqBand (b);
        eqOn[b] = toggle (vsp::params::eqId (b, "on"), vsp::params::eqBands[b].name, c);
        eqF[b] = knob (vsp::params::eqId (b, "freq"), "FREQ", c);
        eqG[b] = knob (vsp::params::eqId (b, "gain"), "GAIN", c, true);
        eqQ[b] = knob (vsp::params::eqId (b, "q"), b == 0 || b >= 4 ? "SLOPE" : "Q", c);
        eqF[b]->setCompact (state.getParameter (vsp::params::eqId (b, "freq")));
        eqG[b]->setCompact (state.getParameter (vsp::params::eqId (b, "gain")));
    }

    // ---------------- Gate
    gateOn = toggle ("gate_on", "ON", col::gate);
    gateK = { knob ("gate_thr", "THRESH", col::gate), knob ("gate_range", "RANGE", col::gate), knob ("gate_hyst", "HYST", col::gate),
              knob ("gate_att", "ATTACK", col::gate), knob ("gate_hold", "HOLD", col::gate), knob ("gate_rel", "RELEASE", col::gate),
              knob ("gate_schpf", "SC HPF", col::gate) };
    gateMode = choice ("gate_mode");

    // ---------------- FET
    fetOn = toggle ("fet_on", "ON", col::fet);
    fetK = { knob ("fet_thr", "THRESH", col::fet), knob ("fet_ratio", "RATIO", col::fet), knob ("fet_color", "COLOR", col::fet),
             knob ("fet_att", "ATTACK", col::fet), knob ("fet_rel", "RELEASE", col::fet), knob ("fet_out", "OUTPUT", col::fet, true),
             knob ("fet_mix", "MIX", col::fet) };

    // ---------------- VCA
    vcaOn = toggle ("vca_on", "ON", col::vca);
    vcaK = { knob ("vca_thr", "THRESH", col::vca), knob ("vca_ratio", "RATIO", col::vca), knob ("vca_knee", "KNEE", col::vca),
             knob ("vca_att", "ATTACK", col::vca), knob ("vca_rel", "RELEASE", col::vca), knob ("vca_makeup", "MAKEUP", col::vca, true),
             knob ("vca_schpf", "SC HPF", col::vca), knob ("vca_mix", "MIX", col::vca) };
    vcaAuto = toggle ("vca_auto", "AUTO REL", col::vca);
    vcaRms  = toggle ("vca_rms", "RMS", col::vca);

    // ---------------- Opto
    optoOn = toggle ("opto_on", "ON", col::opto);
    optoK = { knob ("opto_pr", "PEAK RED.", col::opto), knob ("opto_gain", "GAIN", col::opto, true),
              knob ("opto_emph", "HF EMPH", col::opto), knob ("opto_mix", "MIX", col::opto) };
    optoMode = choice ("opto_mode");

    // ---------------- Dyn EQ
    dynOn = toggle ("dyn_on", "ON", col::dyn);
    dynK = { knob ("dyn_freq", "FREQ", col::dyn), knob ("dyn_q", "Q", col::dyn), knob ("dyn_thr", "THRESH", col::dyn),
             knob ("dyn_range", "RANGE", col::dyn), knob ("dyn_att", "ATTACK", col::dyn), knob ("dyn_rel", "RELEASE", col::dyn) };
    dynListen = toggle ("dyn_listen", "LISTEN", col::dyn);

    // ---------------- Saturation
    satOn = toggle ("sat_on", "ON", col::sat);
    satK = { knob ("sat_drive", "DRIVE", col::sat), knob ("sat_tone", "TONE", col::sat, true), knob ("sat_mix", "MIX", col::sat) };
    satType = choice ("sat_type");

    // ---------------- Limiter
    limOn = toggle ("lim_on", "ON", col::lim);
    limK = { knob ("lim_drive", "DRIVE", col::lim), knob ("lim_ceil", "CEILING", col::lim), knob ("lim_rel", "RELEASE", col::lim) };

    // ---------------- Output
    outGain  = knob ("out_gain", "OUTPUT", col::out, true);
    outWidth = knob ("out_width", "WIDTH", col::out);
    addAndMakeVisible (outMeterL); addAndMakeVisible (outMeterR);
    outMeterL.getPeak = [this] { return outPk[0]; };
    outMeterR.getPeak = [this] { return outPk[1]; };
    outMeterL.getRms = [this] { return proc.meters.outRmsL.load(); };
    outMeterR.getRms = [this] { return proc.meters.outRmsR.load(); };
    outPeakLabel.setJustificationType (juce::Justification::centred);
    outPeakLabel.setFont (font (11.0f, true));
    addAndMakeVisible (outPeakLabel);
    grCaption.setText ("GAIN REDUCTION", juce::dontSendNotification);
    grCaption.setFont (font (11.0f, true));
    grCaption.setColour (juce::Label::textColourId, col::dim);
    addAndMakeVisible (grCaption);

    auto mkGr = [this] (const char* name, juce::Colour c, int idx, const char* onId)
    {
        auto m = std::make_unique<GRMeter> (name, c);
        m->getGR = [this, idx] { return grCache[idx]; };
        auto* onP = state.getRawParameterValue (onId);
        m->isActive = [onP] { return onP->load() > 0.5f; };
        addAndMakeVisible (*m);
        return m;
    };
    grGate = mkGr ("GATE", col::gate, 0, "gate_on");
    grFet  = mkGr ("FET",  col::fet,  1, "fet_on");
    grVca  = mkGr ("VCA",  col::vca,  2, "vca_on");
    grOpto = mkGr ("OPTO", col::opto, 3, "opto_on");
    grDyn  = mkGr ("DYN",  col::dyn,  4, "dyn_on");
    grLim  = mkGr ("LIM",  col::lim,  5, "lim_on");

    setSize (W, H);
    sendLookAndFeelChange();   // push colours to all children created above
}

MainView::~MainView()
{
    setLookAndFeel (nullptr);
}

MainView::Knob* MainView::knob (const juce::String& id, const juce::String& title, juce::Colour c, bool bipolar)
{
    auto* k = new Knob (state, id, title, c, bipolar);
    owned.add (k);
    addAndMakeVisible (k);
    return k;
}
MainView::Toggle* MainView::toggle (const juce::String& id, const juce::String& text, juce::Colour c)
{
    auto* t = new Toggle (state, id, text, c);
    owned.add (t);
    addAndMakeVisible (t);
    return t;
}
MainView::Choice* MainView::choice (const juce::String& id)
{
    auto* ch = new Choice (state, id);
    owned.add (ch);
    addAndMakeVisible (ch);
    return ch;
}
MainView::Panel* MainView::panel (const juce::String& title, const juce::String& sub, juce::Colour c)
{
    auto* p = new Panel (title, c);
    owned.add (p);
    p->subtitle = sub;
    addAndMakeVisible (p);
    p->toBack();
    return p;
}

void MainView::refreshPresetBox()
{
    lastProgram = proc.getCurrentProgram();
    presetBox.setSelectedItemIndex (lastProgram, juce::dontSendNotification);
}

//==============================================================================
void MainView::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    auto head = getLocalBounds().removeFromTop (56).toFloat();
    juce::ColourGradient grad (col::bg2.brighter (0.05f), 0, 0, col::bg, 0, head.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (head);
    g.setColour (col::edge);
    g.fillRect (0.0f, head.getBottom() - 1.0f, (float) W, 1.0f);

    g.setFont (font (24.0f, true));
    g.setColour (col::text);
    g.drawText ("VOX", 20, 10, 60, 36, juce::Justification::centredLeft);
    g.setColour (col::input);
    g.drawText ("STRIP", 72, 10, 90, 36, juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (font (12.0f, true));
    g.drawText ("PRO  |  VOCAL CHANNEL STRIP", 158, 10, 220, 36, juce::Justification::centredLeft);

    g.setFont (font (10.5f, true));
    g.drawText ("PRESET", 400, 4, 80, 14, juce::Justification::centredLeft);
    g.drawText ("COMP ORDER", 760, 4, 120, 14, juce::Justification::centredLeft);
    g.drawText ("EQ POSITION", 960, 4, 120, 14, juce::Justification::centredLeft);

    // signal flow hint on the bottom row
    g.setFont (font (10.0f));
    g.drawText ("Signal flow:  INPUT > HPF/LPF > GATE > [EQ pre] > COMPRESSORS (order) > [EQ post] > DYN EQ > SATURATION > LIMITER > OUTPUT",
                12, H - 14, W - 24, 12, juce::Justification::centredLeft);
}

void MainView::layoutModule (Panel& p, Toggle* power, std::vector<Knob*> knobs, int cols, std::vector<juce::Component*> bottom)
{
    if (power) power->setBounds (p.getRight() - 56, p.getY() + 6, 48, 20);
    auto r = p.getBounds().withTrimmedTop (p.headerHeight).reduced (6, 4);
    if (! bottom.empty())
    {
        auto row = r.removeFromBottom (24);
        r.removeFromBottom (4);
        const int w = row.getWidth() / (int) bottom.size();
        for (auto* c : bottom) c->setBounds (row.removeFromLeft (w).reduced (2, 0));
    }
    const int rows = ((int) knobs.size() + cols - 1) / cols;
    const int kh = juce::jmin (84, r.getHeight() / juce::jmax (1, rows));
    const int kw = r.getWidth() / cols;
    for (int i = 0; i < (int) knobs.size(); ++i)
    {
        const int cx = i % cols, cy = i / cols;
        knobs[(size_t) i]->setBounds (r.getX() + cx * kw, r.getY() + cy * kh, kw, kh);
    }
}

void MainView::resized()
{
    // ---------------- header
    presetBox.setBounds (430, 20, 250, 28);
    prevBtn.setBounds (400, 20, 28, 28);
    nextBtn.setBounds (682, 20, 28, 28);
    compOrder->setBounds (760, 20, 180, 28);
    eqPos->setBounds (960, 20, 150, 28);

    // ---------------- top area
    const int top = 64, topH = 456;
    pInput->setBounds (12, top, 230, topH);
    pOutput->setBounds (1038, top, 230, topH);
    eqDisplay->setBounds (254, top, 772, 290);
    pEqBands->setBounds (254, top + 298, 772, topH - 298);

    // input panel
    {
        auto r = pInput->content();
        auto meters = r.removeFromRight (26);
        inMeterL.setBounds (meters.getX(), meters.getY() + 4, 11, meters.getHeight() - 8);
        inMeterR.setBounds (meters.getX() + 14, meters.getY() + 4, 11, meters.getHeight() - 8);
        r.removeFromRight (6);

        inGain->setBounds (r.removeFromTop (110).withSizeKeepingCentre (110, 110));
        phase->setBounds (r.removeFromTop (26).withSizeKeepingCentre (110, 22));
        r.removeFromTop (14);

        auto hp = r.removeFromTop (130);
        auto hpTop = hp.removeFromTop (24);
        hpfOn->setBounds (hpTop.removeFromLeft (hpTop.getWidth() / 2).reduced (2, 0));
        hpfSlope->setBounds (hpTop.reduced (2, 0));
        hpfFreq->setBounds (hp.withSizeKeepingCentre (96, hp.getHeight() - 4));
        r.removeFromTop (8);

        auto lp = r.removeFromTop (130);
        auto lpTop = lp.removeFromTop (24);
        lpfOn->setBounds (lpTop.removeFromLeft (lpTop.getWidth() / 2).reduced (2, 0));
        lpfSlope->setBounds (lpTop.reduced (2, 0));
        lpfFreq->setBounds (lp.withSizeKeepingCentre (96, lp.getHeight() - 4));
    }

    // EQ bands
    {
        auto r = pEqBands->content();
        const int w = r.getWidth() / 6;
        for (int b = 0; b < 6; ++b)
        {
            auto col = r.removeFromLeft (w).reduced (3, 0);
            eqOn[b]->setBounds (col.removeFromTop (22).reduced (6, 0));
            col.removeFromTop (2);
            const int kw = col.getWidth() / 3;
            eqF[b]->setBounds (col.removeFromLeft (kw));
            eqG[b]->setBounds (col.removeFromLeft (kw));
            eqQ[b]->setBounds (col);
        }
    }

    // output panel
    {
        auto r = pOutput->content();
        auto upper = r.removeFromTop (230);
        auto m = upper.removeFromLeft (64);
        outPeakLabel.setBounds (m.removeFromBottom (16));
        outMeterL.setBounds (m.getX() + 8, m.getY() + 4, 20, m.getHeight() - 8);
        outMeterR.setBounds (m.getX() + 34, m.getY() + 4, 20, m.getHeight() - 8);
        upper.removeFromLeft (6);
        outGain->setBounds (upper.removeFromTop (upper.getHeight() / 2).reduced (4));
        outWidth->setBounds (upper.reduced (4));

        r.removeFromTop (6);
        grCaption.setBounds (r.removeFromTop (18));
        const int rh = juce::jmin (26, r.getHeight() / 6);
        for (auto* g : { grGate.get(), grFet.get(), grVca.get(), grOpto.get(), grDyn.get(), grLim.get() })
            g->setBounds (r.removeFromTop (rh));
    }

    // ---------------- bottom modules
    const int by = 530, bh = 314, gap = 8;
    int x = 12;
    auto place = [&] (Panel* p, int w) { p->setBounds (x, by, w, bh); x += w + gap; };
    place (pGate, 200); place (pFet, 200); place (pVca, 200); place (pOpto, 150);
    place (pDyn, 168); place (pSat, 160); place (pLim, 130);

    layoutModule (*pGate, gateOn, gateK, 3, { gateMode });
    layoutModule (*pFet, fetOn, fetK, 3, {});
    layoutModule (*pVca, vcaOn, vcaK, 3, { vcaAuto, vcaRms });
    layoutModule (*pOpto, optoOn, optoK, 2, { optoMode });
    layoutModule (*pDyn, dynOn, dynK, 2, { dynListen });
    layoutModule (*pSat, satOn, satK, 2, { satType });
    layoutModule (*pLim, limOn, limK, 1, {});
}

void MainView::tick()
{
    auto& mt = proc.meters;
    inPk[0] = mt.inL.exchange (-100.0f);  inPk[1] = mt.inR.exchange (-100.0f);
    outPk[0] = mt.outL.exchange (-100.0f); outPk[1] = mt.outR.exchange (-100.0f);
    grCache[0] = mt.grGate.exchange (0.0f);
    grCache[1] = mt.grFet.exchange (0.0f);
    grCache[2] = mt.grVca.exchange (0.0f);
    grCache[3] = mt.grOpto.exchange (0.0f);
    grCache[4] = mt.grDyn.exchange (0.0f);
    grCache[5] = mt.grLim.exchange (0.0f);

    inMeterL.update(); inMeterR.update();
    outMeterL.update(); outMeterR.update();
    for (auto* g : { grGate.get(), grFet.get(), grVca.get(), grOpto.get(), grDyn.get(), grLim.get() }) g->update();

    const float pk = juce::jmax (outMeterL.currentPeak(), outMeterR.currentPeak());
    outPeakLabel.setText (pk > -99.0f ? juce::String (pk, 1) + " dB" : "-inf", juce::dontSendNotification);
    outPeakLabel.setColour (juce::Label::textColourId, pk > -0.1f ? juce::Colour (0xffff5050) : col::text);

    eqDisplay->setDynGR (grCache[4]);
    eqDisplay->update();

    if (proc.getCurrentProgram() != lastProgram) refreshPresetBox();

    // dim disabled modules
    auto dim = [] (std::vector<Knob*>& ks, Toggle* t) { for (auto* k : ks) k->slider.setEnabled (t->getToggleState()); };
    dim (gateK, gateOn); dim (fetK, fetOn); dim (vcaK, vcaOn); dim (optoK, optoOn);
    dim (dynK, dynOn); dim (satK, satOn); dim (limK, limOn);
    hpfFreq->slider.setEnabled (hpfOn->getToggleState());
    lpfFreq->slider.setEnabled (lpfOn->getToggleState());
    for (int b = 0; b < 6; ++b)
        for (auto* k : { eqF[b], eqG[b], eqQ[b] }) k->slider.setEnabled (eqOn[b]->getToggleState());
}

//==============================================================================
VoxStripEditor::VoxStripEditor (VoxStripProcessor& p) : AudioProcessorEditor (p), view (p)
{
    setLookAndFeel (&view.getLnf());
    addAndMakeVisible (view);
    setResizable (true, true);
    setResizeLimits (MainView::W / 2, MainView::H / 2, MainView::W * 2, MainView::H * 2);
    getConstrainer()->setFixedAspectRatio ((double) MainView::W / (double) MainView::H);
    setSize ((int) (MainView::W * 0.85f), (int) (MainView::H * 0.85f));
    startTimerHz (30);
}

VoxStripEditor::~VoxStripEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxStripEditor::resized()
{
    const float scale = (float) getWidth() / (float) MainView::W;
    view.setBounds (0, 0, MainView::W, MainView::H);
    view.setTransform (juce::AffineTransform::scale (scale));
}
