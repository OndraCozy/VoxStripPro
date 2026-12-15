#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Widgets.h"
#include "../PluginProcessor.h"

namespace vsp::ui
{
//==============================================================================
// Interactive EQ curve + real-time analyser (pre = input, post = output)
class EQDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit EQDisplay (VoxStripProcessor& p) : proc (p), state (p.apvts)
    {
        ring[0].assign (kFftSize, 0.0f);
        ring[1].assign (kFftSize, 0.0f);
        spec[0].assign (kFftSize / 2, -120.0f);
        spec[1].assign (kFftSize / 2, -120.0f);
        fftData.assign (kFftSize * 2, 0.0f);
        tmp.assign (32768, 0.0f);
        setTooltip ("Drag points: freq/gain  |  Wheel: Q  |  Double-click: reset gain  |  Alt-click: band on/off");
    }

    void setDynGR (float db) { dynGrIn = db; }

    // called by the editor timer (~30 Hz)
    void update()
    {
        pullFifo (proc.preFifo, 0);
        pullFifo (proc.postFifo, 1);
        computeSpectrum (0);
        computeSpectrum (1);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (col::bg);
        g.fillRoundedRectangle (r, 8.0f);
        plot = r.reduced (34.0f, 14.0f).withTrimmedBottom (6.0f);

        drawGrid (g);
        drawSpectrum (g, 0, juce::Colour (0xff6a7a90).withAlpha (0.35f), false);
        drawSpectrum (g, 1, col::input.withAlpha (0.22f), true);
        drawCurve (g);
        drawNodes (g);

        g.setColour (col::edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

        g.setFont (font (10.5f, true));
        g.setColour (juce::Colour (0xff6a7a90));
        g.drawText ("IN", juce::Rectangle<float> (plot.getRight() - 70, plot.getY() + 2, 30, 14), juce::Justification::centredRight);
        g.setColour (col::input);
        g.drawText ("OUT", juce::Rectangle<float> (plot.getRight() - 36, plot.getY() + 2, 34, 14), juce::Justification::centredRight);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = hitNode (e.position);
        if (h != hover) { hover = h; repaint(); }
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragNode = hitNode (e.position);
        if (dragNode < 0) return;
        if (e.mods.isAltDown())
        {
            auto* on = onParam (dragNode);
            setParam (on, on->getValue() > 0.5f ? 0.0f : 1.0f, true);
            dragNode = -1;
            return;
        }
        if (auto* on = onParam (dragNode)) if (on->getValue() < 0.5f) setParam (on, 1.0f, true);
        freqParam (dragNode)->beginChangeGesture();
        if (auto* gp = gainParam (dragNode)) gp->beginChangeGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragNode < 0) return;
        auto* fp = freqParam (dragNode);
        fp->setValueNotifyingHost (fp->convertTo0to1 (xToFreq (e.position.x)));
        if (auto* gp = gainParam (dragNode))
            gp->setValueNotifyingHost (gp->convertTo0to1 (juce::jlimit (-18.0f, 18.0f, yToDb (e.position.y))));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragNode < 0) return;
        freqParam (dragNode)->endChangeGesture();
        if (auto* gp = gainParam (dragNode)) gp->endChangeGesture();
        dragNode = -1;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int n = hitNode (e.position);
        if (auto* gp = n >= 0 ? gainParam (n) : nullptr) setParam (gp, gp->getDefaultValue(), false);
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int n = hitNode (e.position);
        if (n < 0 || n >= 6) return;
        auto* qp = state.getParameter (params::eqId (n, "q"));
        const float q = qp->convertFrom0to1 (qp->getValue()) * (w.deltaY > 0 ? 1.12f : 1.0f / 1.12f);
        setParam (qp, qp->convertTo0to1 (q), false);
    }

private:
    static constexpr int kFftOrder = 12;
    static constexpr int kFftSize = 1 << kFftOrder;
    static constexpr float kMinF = 20.0f, kMaxF = 20000.0f, kDbRange = 18.0f;

    // ---- node helpers: 0..5 = EQ bands, 6 = HPF, 7 = LPF, 8 = DynEQ
    juce::RangedAudioParameter* freqParam (int n)
    {
        if (n < 6) return state.getParameter (params::eqId (n, "freq"));
        if (n == 6) return state.getParameter ("hpf_freq");
        if (n == 7) return state.getParameter ("lpf_freq");
        return state.getParameter ("dyn_freq");
    }
    juce::RangedAudioParameter* gainParam (int n) { return n < 6 ? state.getParameter (params::eqId (n, "gain")) : nullptr; }
    juce::RangedAudioParameter* onParam (int n)
    {
        if (n < 6) return state.getParameter (params::eqId (n, "on"));
        if (n == 6) return state.getParameter ("hpf_on");
        if (n == 7) return state.getParameter ("lpf_on");
        return state.getParameter ("dyn_on");
    }
    float raw (const juce::String& id) const { return state.getRawParameterValue (id)->load(); }

    static void setParam (juce::RangedAudioParameter* p, float norm, bool)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }

    float freqToX (float f) const { return plot.getX() + plot.getWidth() * std::log (f / kMinF) / std::log (kMaxF / kMinF); }
    float xToFreq (float x) const { return kMinF * std::pow (kMaxF / kMinF, juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth())); }
    float dbToY (float db) const { return plot.getCentreY() - plot.getHeight() * 0.5f * db / kDbRange; }
    float yToDb (float y) const { return (plot.getCentreY() - y) / (plot.getHeight() * 0.5f) * kDbRange; }
    float specDbToY (float db) const { return plot.getBottom() - plot.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f); }

    juce::Point<float> nodePos (int n) const
    {
        if (n < 6) return { freqToX (raw (params::eqId (n, "freq"))), dbToY (raw (params::eqId (n, "gain"))) };
        if (n == 6) return { freqToX (raw ("hpf_freq")), dbToY (0.0f) };
        if (n == 7) return { freqToX (juce::jmin (kMaxF, raw ("lpf_freq"))), dbToY (0.0f) };
        return { freqToX (raw ("dyn_freq")), dbToY (-raw ("dyn_range")) };
    }

    int hitNode (juce::Point<float> pos) const
    {
        int best = -1; float bestD = 14.0f;
        for (int n = 0; n < 9; ++n)
        {
            const float d = nodePos (n).getDistanceFrom (pos);
            if (d < bestD) { bestD = d; best = n; }
        }
        return best;
    }

    // ---- analyser
    void pullFifo (AnalyzerFifo& f, int idx)
    {
        const int got = f.pull (tmp.data(), (int) tmp.size());
        auto& rg = ring[(size_t) idx];
        for (int i = 0; i < got; ++i)
        {
            rg[(size_t) ringPos[idx]] = tmp[(size_t) i];
            ringPos[idx] = (ringPos[idx] + 1) % kFftSize;
        }
    }

    void computeSpectrum (int idx)
    {
        auto& rg = ring[(size_t) idx];
        for (int i = 0; i < kFftSize; ++i) fftData[(size_t) i] = rg[(size_t) ((ringPos[idx] + i) % kFftSize)];
        std::fill (fftData.begin() + kFftSize, fftData.end(), 0.0f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) kFftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data(), true);

        const double sr = juce::jmax (8000.0, proc.getCurrentSampleRate());
        auto& sp = spec[(size_t) idx];
        for (int b = 1; b < kFftSize / 2; ++b)
        {
            const float mag = fftData[(size_t) b] * 4.0f / (float) kFftSize;
            const float freq = (float) (b * sr / kFftSize);
            float db = juce::Decibels::gainToDecibels (mag, -120.0f) + 4.5f * std::log2 (juce::jmax (20.0f, freq) / 1000.0f);
            sp[(size_t) b] = db > sp[(size_t) b] ? sp[(size_t) b] * 0.4f + db * 0.6f : sp[(size_t) b] * 0.82f + db * 0.18f;
        }
    }

    void drawSpectrum (juce::Graphics& g, int idx, juce::Colour c, bool filled)
    {
        const double sr = juce::jmax (8000.0, proc.getCurrentSampleRate());
        const auto& sp = spec[(size_t) idx];
        juce::Path path;
        bool started = false;
        const int steps = (int) plot.getWidth() / 2;
        for (int i = 0; i <= steps; ++i)
        {
            const float x = plot.getX() + plot.getWidth() * (float) i / (float) steps;
            const float f = xToFreq (x);
            const float binF = (float) (f * kFftSize / sr);
            const int b0 = juce::jlimit (1, kFftSize / 2 - 2, (int) binF);
            // take the max of bins covered by this pixel for a solid look at HF
            const float fNext = xToFreq (x + plot.getWidth() / (float) steps);
            const int b1 = juce::jlimit (b0, kFftSize / 2 - 1, (int) (fNext * kFftSize / sr));
            float db = -120.0f;
            if (b1 > b0) for (int b = b0; b <= b1; ++b) db = juce::jmax (db, sp[(size_t) b]);
            else
            {
                const float t = binF - (float) b0;
                db = sp[(size_t) b0] + (sp[(size_t) b0 + 1] - sp[(size_t) b0]) * t;
            }
            const float y = specDbToY (db);
            if (! started) { path.startNewSubPath (x, y); started = true; }
            else path.lineTo (x, y);
        }
        if (filled)
        {
            juce::Path fillP (path);
            fillP.lineTo (plot.getRight(), plot.getBottom());
            fillP.lineTo (plot.getX(), plot.getBottom());
            fillP.closeSubPath();
            juce::ColourGradient grad (c.withAlpha (0.35f), 0, plot.getY(), c.withAlpha (0.02f), 0, plot.getBottom(), false);
            g.setGradientFill (grad);
            g.fillPath (fillP);
            g.setColour (c.withAlpha (0.55f));
        }
        else g.setColour (c);
        g.strokePath (path, juce::PathStrokeType (1.0f));
    }

    void drawGrid (juce::Graphics& g)
    {
        g.setFont (font (10.0f));
        for (float f : { 20.f, 30.f, 40.f, 50.f, 60.f, 70.f, 80.f, 90.f, 100.f, 200.f, 300.f, 400.f, 500.f, 600.f, 700.f, 800.f, 900.f,
                         1000.f, 2000.f, 3000.f, 4000.f, 5000.f, 6000.f, 7000.f, 8000.f, 9000.f, 10000.f, 20000.f })
        {
            const int fi = juce::roundToInt (f);
            const bool major = (fi == 100 || fi == 1000 || fi == 10000);
            const float x = freqToX (f);
            g.setColour (juce::Colours::white.withAlpha (major ? 0.10f : 0.04f));
            g.fillRect (x, plot.getY(), 1.0f, plot.getHeight());
        }
        for (auto [f, t] : { std::pair<float, const char*> { 50.f, "50" }, { 100.f, "100" }, { 200.f, "200" }, { 500.f, "500" },
                             { 1000.f, "1k" }, { 2000.f, "2k" }, { 5000.f, "5k" }, { 10000.f, "10k" }, { 20000.f, "20k" } })
        {
            g.setColour (col::dim);
            g.drawText (t, juce::Rectangle<float> (freqToX (f) - 20, plot.getBottom() + 1, 40, 14), juce::Justification::centred);
        }
        for (float db : { -18.f, -12.f, -6.f, 0.f, 6.f, 12.f, 18.f })
        {
            const float y = dbToY (db);
            g.setColour (juce::Colours::white.withAlpha (juce::roundToInt (db) == 0 ? 0.14f : 0.05f));
            g.fillRect (plot.getX(), y, plot.getWidth(), 1.0f);
            g.setColour (col::dim);
            g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), juce::Rectangle<float> (plot.getX() - 32, y - 7, 28, 14),
                        juce::Justification::centredRight);
        }
    }

    double bandMag (int b, double f, double sr) const
    {
        if (raw (params::eqId (b, "on")) < 0.5f) return 1.0;
        const float gain = raw (params::eqId (b, "gain"));
        if (std::abs (gain) < 0.01f) return 1.0;
        return ToneEQ::makeCoeffs (b, sr, raw (params::eqId (b, "freq")), raw (params::eqId (b, "q")), gain).magnitude (f, sr);
    }

    void drawCurve (juce::Graphics& g)
    {
        const double sr = juce::jmax (44100.0, proc.getCurrentSampleRate());
        const int steps = (int) plot.getWidth();
        const bool hpOn = raw ("hpf_on") > 0.5f, lpOn = raw ("lpf_on") > 0.5f, dynOn = raw ("dyn_on") > 0.5f;

        juce::Path total, dynP;
        std::vector<juce::Path> bandPaths (6);
        for (int i = 0; i <= steps; ++i)
        {
            const float x = plot.getX() + (float) i;
            const double f = xToFreq (x);
            double m = 1.0;
            for (int b = 0; b < 6; ++b)
            {
                const double bm = bandMag (b, f, sr);
                m *= bm;
                const float by = dbToY ((float) juce::Decibels::gainToDecibels (bm, -60.0));
                if (i == 0) bandPaths[(size_t) b].startNewSubPath (x, by); else bandPaths[(size_t) b].lineTo (x, by);
            }
            if (hpOn) m *= InputFilters::hpMagnitude (f, sr, raw ("hpf_freq"), (int) raw ("hpf_slope"));
            if (lpOn) m *= InputFilters::lpMagnitude (f, sr, raw ("lpf_freq"), (int) raw ("lpf_slope"));
            const float y = juce::jlimit (plot.getY() - 4.0f, plot.getBottom() + 4.0f, dbToY ((float) juce::Decibels::gainToDecibels (m, -60.0)));
            if (i == 0) total.startNewSubPath (x, y); else total.lineTo (x, y);

            if (dynOn)
            {
                const double dm = BiquadCoeffs::peak (sr, raw ("dyn_freq"), raw ("dyn_q"), -dynShown).magnitude (f, sr);
                const float dy = dbToY ((float) juce::Decibels::gainToDecibels (dm, -60.0));
                if (i == 0) dynP.startNewSubPath (x, dy); else dynP.lineTo (x, dy);
            }
        }

        // individual band contributions
        for (int b = 0; b < 6; ++b)
        {
            if (raw (params::eqId (b, "on")) < 0.5f || std::abs (raw (params::eqId (b, "gain"))) < 0.01f) continue;
            juce::Path fillP (bandPaths[(size_t) b]);
            fillP.lineTo (plot.getRight(), dbToY (0)); fillP.lineTo (plot.getX(), dbToY (0)); fillP.closeSubPath();
            g.setColour (col::eqBand (b).withAlpha (b == hover || b == dragNode ? 0.22f : 0.08f));
            g.fillPath (fillP);
        }

        if (dynOn)
        {
            g.setColour (col::dyn.withAlpha (0.8f));
            g.strokePath (dynP, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved), juce::AffineTransform());
        }

        g.setColour (juce::Colours::white.withAlpha (0.15f));
        g.strokePath (total, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white);
        g.strokePath (total, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawNodes (juce::Graphics& g)
    {
        // smooth dynamic GR display
        const float gr = dynGrIn;
        dynShown = gr > dynShown ? gr : dynShown * 0.85f + gr * 0.15f;

        static const char* labels[] = { "1", "2", "3", "4", "5", "6", "HP", "LP", "D" };
        for (int n = 0; n < 9; ++n)
        {
            const bool on = onParam (n)->getValue() > 0.5f;
            const auto c = n < 6 ? col::eqBand (n) : (n == 8 ? col::dyn : col::input);
            const auto pos = nodePos (n);
            const float r = (n == hover || n == dragNode) ? 9.0f : 7.5f;
            g.setColour (c.withAlpha (on ? 0.25f : 0.08f));
            g.fillEllipse (pos.x - r - 3, pos.y - r - 3, (r + 3) * 2, (r + 3) * 2);
            g.setColour (on ? c : c.withAlpha (0.35f));
            g.fillEllipse (pos.x - r, pos.y - r, r * 2, r * 2);
            g.setColour (juce::Colours::black.withAlpha (0.85f));
            g.setFont (font (n >= 6 ? 8.5f : 10.0f, true));
            g.drawText (labels[n], juce::Rectangle<float> (pos.x - r, pos.y - r, r * 2, r * 2), juce::Justification::centred);

            if (n == hover || n == dragNode)
            {
                juce::String info = n < 6 ? juce::String (params::eqBands[n].name) : (n == 6 ? "HPF" : n == 7 ? "LPF" : "DYN EQ");
                auto* fp = freqParam (n);
                info << "  " << fp->getCurrentValueAsText();
                if (auto* gp = gainParam (n)) info << "  " << gp->getCurrentValueAsText()
                                                    << "  Q " << state.getParameter (params::eqId (n, "q"))->getCurrentValueAsText();
                const float w = juce::GlyphArrangement::getStringWidth (font (11.0f, true), info) + 14.0f;
                auto box = juce::Rectangle<float> (pos.x - w * 0.5f, pos.y - r - 26.0f, w, 18.0f);
                if (box.getY() < plot.getY()) box.setY (pos.y + r + 8.0f);
                box = box.constrainedWithin (getLocalBounds().toFloat().reduced (2));
                g.setColour (col::panel.withAlpha (0.95f));
                g.fillRoundedRectangle (box, 4.0f);
                g.setColour (c);
                g.drawRoundedRectangle (box, 4.0f, 1.0f);
                g.setColour (col::text);
                g.setFont (font (11.0f, true));
                g.drawText (info, box, juce::Justification::centred);
            }
        }
    }

    VoxStripProcessor& proc;
    APVTS& state;
    juce::Rectangle<float> plot;
    int hover = -1, dragNode = -1;
    float dynShown = 0.0f, dynGrIn = 0.0f;

    juce::dsp::FFT fft { kFftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) kFftSize, juce::dsp::WindowingFunction<float>::hann, false };
    std::vector<float> ring[2], spec[2], fftData, tmp;
    int ringPos[2] { 0, 0 };
};
} // namespace vsp::ui
