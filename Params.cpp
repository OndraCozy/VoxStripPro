#include "Params.h"

namespace vsp::params
{
using namespace juce;
using APF = AudioParameterFloat;
using APB = AudioParameterBool;
using APC = AudioParameterChoice;
using Layout = AudioProcessorValueTreeState::ParameterLayout;

static String fmtHz (float v, int)
{
    if (v >= 10000.0f) return String (v / 1000.0f, 1) + " kHz";
    if (v >= 1000.0f)  return String (v / 1000.0f, 2) + " kHz";
    return String (roundToInt (v)) + " Hz";
}
static float parseHz (const String& t)
{
    auto v = t.retainCharacters ("0123456789.-").getFloatValue();
    return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
}
static String fmtDb (float v, int)  { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; }
static String fmtMs (float v, int)
{
    if (v < 1.0f)   return String (roundToInt (v * 1000.0f)) + " us";
    if (v < 10.0f)  return String (v, 2) + " ms";
    if (v < 100.0f) return String (v, 1) + " ms";
    if (v >= 1000.0f) return String (v / 1000.0f, 2) + " s";
    return String (roundToInt (v)) + " ms";
}
static float parseMs (const String& t)
{
    auto v = t.retainCharacters ("0123456789.-").getFloatValue();
    if (t.containsIgnoreCase ("us")) return v * 0.001f;
    if (t.trim().endsWithIgnoreCase (" s") || (t.endsWithIgnoreCase ("s") && ! t.containsIgnoreCase ("ms"))) return v * 1000.0f;
    return v;
}
static String fmtPct (float v, int) { return String (roundToInt (v)) + " %"; }
static String fmtQ (float v, int)   { return String (v, 2); }
static String fmtRatio (float v, int) { return String (v, v < 10.0f ? 1 : 0) + " : 1"; }
static float parseNum (const String& t) { return t.retainCharacters ("0123456789.-").getFloatValue(); }

static NormalisableRange<float> freqRange (float lo, float hi)
{
    return NormalisableRange<float> (lo, hi,
        [] (float start, float end, float n) { return start * std::pow (end / start, n); },
        [] (float start, float end, float v) { return std::log (v / start) / std::log (end / start); },
        [] (float start, float end, float v) { return jlimit (start, end, v); });
}

static NormalisableRange<float> skewRange (float lo, float hi, float centre)
{
    NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

static void addHz (Layout& l, const String& id, const String& name, float lo, float hi, float def)
{
    l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, freqRange (lo, hi), def,
        AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (fmtHz).withValueFromStringFunction (parseHz)));
}
static void addDb (Layout& l, const String& id, const String& name, float lo, float hi, float def)
{
    l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.01f), def,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (fmtDb).withValueFromStringFunction (parseNum)));
}
static void addMs (Layout& l, const String& id, const String& name, float lo, float hi, float centre, float def)
{
    l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, skewRange (lo, hi, centre), def,
        AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction (fmtMs).withValueFromStringFunction (parseMs)));
}
static void addPct (Layout& l, const String& id, const String& name, float lo, float hi, float def)
{
    l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (fmtPct).withValueFromStringFunction (parseNum)));
}
static void addBool (Layout& l, const String& id, const String& name, bool def)
{
    l.add (std::make_unique<APB> (ParameterID { id, 1 }, name, def));
}
static void addChoice (Layout& l, const String& id, const String& name, const StringArray& c, int def)
{
    l.add (std::make_unique<APC> (ParameterID { id, 1 }, name, c, def));
}

Layout createLayout()
{
    Layout l;

    // ---- Input -------------------------------------------------------------
    addDb   (l, "in_gain",  "Input Gain", -24.0f, 24.0f, 0.0f);
    addBool (l, "in_phase", "Phase Invert", false);
    addBool (l, "hpf_on",   "HPF On", true);
    addHz   (l, "hpf_freq", "HPF Freq", 20.0f, 600.0f, 80.0f);
    addChoice (l, "hpf_slope", "HPF Slope", { "12 dB", "24 dB", "36 dB", "48 dB" }, 1);
    addBool (l, "lpf_on",   "LPF On", false);
    addHz   (l, "lpf_freq", "LPF Freq", 2000.0f, 22000.0f, 18000.0f);
    addChoice (l, "lpf_slope", "LPF Slope", { "12 dB", "24 dB" }, 0);

    // ---- Gate / Expander -----------------------------------------------------
    addBool (l, "gate_on", "Gate On", false);
    addChoice (l, "gate_mode", "Gate Mode", { "Gate", "Expander" }, 1);
    addDb   (l, "gate_thr",   "Gate Threshold", -80.0f, 0.0f, -50.0f);
    addDb   (l, "gate_range", "Gate Range", 0.0f, 80.0f, 15.0f);
    addMs   (l, "gate_att",   "Gate Attack", 0.05f, 50.0f, 3.0f, 1.0f);
    addMs   (l, "gate_hold",  "Gate Hold", 0.0f, 500.0f, 80.0f, 40.0f);
    addMs   (l, "gate_rel",   "Gate Release", 5.0f, 2000.0f, 200.0f, 180.0f);
    addDb   (l, "gate_hyst",  "Gate Hysteresis", 0.0f, 12.0f, 4.0f);
    addHz   (l, "gate_schpf", "Gate SC HPF", 20.0f, 1000.0f, 100.0f);

    // ---- Routing ---------------------------------------------------------------
    addChoice (l, "eq_pos", "EQ Position", { "EQ Pre-Comp", "EQ Post-Comp" }, 1);
    addChoice (l, "comp_order", "Compressor Order", compOrderNames, 0);

    // ---- EQ ----------------------------------------------------------------------
    for (int b = 0; b < 6; ++b)
    {
        const auto& info = eqBands[b];
        const String nm = String (info.name);
        addBool (l, eqId (b, "on"), nm + " On", true);
        addHz   (l, eqId (b, "freq"), nm + " Freq", info.fMin, info.fMax, info.fDef);
        addDb   (l, eqId (b, "gain"), nm + " Gain", -18.0f, 18.0f, 0.0f);
        l.add (std::make_unique<APF> (ParameterID { eqId (b, "q"), 1 }, nm + " Q",
            freqRange (info.qMin, info.qMax), info.qDef,
            AudioParameterFloatAttributes().withStringFromValueFunction (fmtQ).withValueFromStringFunction (parseNum)));
    }

    // ---- FET compressor ------------------------------------------------------------
    addBool (l, "fet_on", "FET On", true);
    addDb   (l, "fet_thr", "FET Threshold", -40.0f, 0.0f, -18.0f);
    addChoice (l, "fet_ratio", "FET Ratio", { "4:1", "8:1", "12:1", "20:1", "ALL" }, 0);
    addMs   (l, "fet_att", "FET Attack", 0.02f, 5.0f, 0.5f, 0.35f);
    addMs   (l, "fet_rel", "FET Release", 30.0f, 1100.0f, 250.0f, 180.0f);
    addDb   (l, "fet_out", "FET Output", -12.0f, 24.0f, 0.0f);
    addPct  (l, "fet_mix", "FET Mix", 0.0f, 100.0f, 100.0f);
    addPct  (l, "fet_color", "FET Color", 0.0f, 100.0f, 30.0f);

    // ---- VCA compressor ------------------------------------------------------------
    addBool (l, "vca_on", "VCA On", false);
    addDb   (l, "vca_thr", "VCA Threshold", -50.0f, 0.0f, -20.0f);
    l.add (std::make_unique<APF> (ParameterID { "vca_ratio", 1 }, "VCA Ratio", skewRange (1.0f, 20.0f, 4.0f), 3.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (fmtRatio).withValueFromStringFunction (parseNum)));
    addMs   (l, "vca_att", "VCA Attack", 0.1f, 100.0f, 10.0f, 10.0f);
    addMs   (l, "vca_rel", "VCA Release", 10.0f, 2000.0f, 200.0f, 150.0f);
    addBool (l, "vca_auto", "VCA Auto Release", false);
    addDb   (l, "vca_knee", "VCA Knee", 0.0f, 18.0f, 6.0f);
    addBool (l, "vca_rms", "VCA RMS Detect", false);
    addDb   (l, "vca_makeup", "VCA Makeup", -12.0f, 24.0f, 0.0f);
    addPct  (l, "vca_mix", "VCA Mix", 0.0f, 100.0f, 100.0f);
    addHz   (l, "vca_schpf", "VCA SC HPF", 20.0f, 500.0f, 80.0f);

    // ---- Opto compressor -------------------------------------------------------------
    addBool (l, "opto_on", "Opto On", true);
    addPct  (l, "opto_pr", "Opto Peak Reduction", 0.0f, 100.0f, 30.0f);
    addDb   (l, "opto_gain", "Opto Gain", -12.0f, 30.0f, 0.0f);
    addChoice (l, "opto_mode", "Opto Mode", { "Compress", "Limit" }, 0);
    addPct  (l, "opto_emph", "Opto HF Emphasis", 0.0f, 100.0f, 30.0f);
    addPct  (l, "opto_mix", "Opto Mix", 0.0f, 100.0f, 100.0f);

    // ---- Dynamic EQ (de-harsh) ------------------------------------------------------
    addBool (l, "dyn_on", "DynEQ On", false);
    addHz   (l, "dyn_freq", "DynEQ Freq", 100.0f, 12000.0f, 3200.0f);
    l.add (std::make_unique<APF> (ParameterID { "dyn_q", 1 }, "DynEQ Q", freqRange (0.5f, 10.0f), 2.5f,
        AudioParameterFloatAttributes().withStringFromValueFunction (fmtQ).withValueFromStringFunction (parseNum)));
    addDb   (l, "dyn_thr", "DynEQ Threshold", -60.0f, 0.0f, -30.0f);
    addDb   (l, "dyn_range", "DynEQ Range", 0.0f, 18.0f, 6.0f);
    addMs   (l, "dyn_att", "DynEQ Attack", 0.5f, 50.0f, 5.0f, 3.0f);
    addMs   (l, "dyn_rel", "DynEQ Release", 10.0f, 500.0f, 80.0f, 80.0f);
    addBool (l, "dyn_listen", "DynEQ Listen", false);

    // ---- Saturation --------------------------------------------------------------------
    addBool (l, "sat_on", "Saturation On", false);
    addChoice (l, "sat_type", "Saturation Type", { "Tube", "Tape", "Console" }, 0);
    addDb   (l, "sat_drive", "Saturation Drive", 0.0f, 24.0f, 6.0f);
    addDb   (l, "sat_tone", "Saturation Tone", -6.0f, 6.0f, 0.0f);
    addPct  (l, "sat_mix", "Saturation Mix", 0.0f, 100.0f, 100.0f);

    // ---- Limiter -------------------------------------------------------------------------
    addBool (l, "lim_on", "Limiter On", true);
    addDb   (l, "lim_drive", "Limiter Drive", 0.0f, 18.0f, 0.0f);
    addDb   (l, "lim_ceil", "Limiter Ceiling", -12.0f, 0.0f, -0.5f);
    addMs   (l, "lim_rel", "Limiter Release", 5.0f, 500.0f, 60.0f, 60.0f);

    // ---- Output -----------------------------------------------------------------------------
    addDb   (l, "out_gain", "Output Gain", -24.0f, 24.0f, 0.0f);
    addPct  (l, "out_width", "Stereo Width", 0.0f, 200.0f, 100.0f);

    return l;
}
} // namespace vsp::params
