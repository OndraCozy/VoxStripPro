#pragma once
#include "Biquad.h"
#include <cmath>
#include <algorithm>

namespace vsp
{
inline float db2g (float db) noexcept { return std::exp (db * 0.11512925464970229f); }
inline float g2db (float g)  noexcept { return g > 1.0e-6f ? 20.0f * std::log10 (g) : -120.0f; }
inline float msCoeff (float ms, double fs) noexcept
{
    return ms <= 0.0f ? 0.0f : (float) std::exp (-1.0 / ((double) ms * 0.001 * fs));
}

// Gain reduction (dB, <= 0) of a soft-knee downward compressor
inline float softKneeGR (float x, float thr, float ratio, float knee) noexcept
{
    const float over = x - thr;
    const float slope = 1.0f / std::max (ratio, 1.0f) - 1.0f;
    if (knee > 0.01f)
    {
        if (2.0f * over < -knee) return 0.0f;
        if (2.0f * over <= knee) { const float t = over + knee * 0.5f; return slope * t * t / (2.0f * knee); }
    }
    else if (over <= 0.0f) return 0.0f;
    return slope * over;
}

//==============================================================================
// Gate / Expander with hold, hysteresis and side-chain HPF
class Gate
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; env = 0; gainDb = 0; holdCounter = 0; isOpen = false;
        sc.reset(); lastSc = -1;
        envRel = msCoeff (8.0f, fs);
    }

    void set (bool expander, float thrDb, float rangeDb, float attMs, float holdMs, float relMs, float hystDb, float scHz)
    {
        expMode = expander; thr = thrDb; range = rangeDb; hyst = hystDb;
        attC = msCoeff (attMs, fs); relC = msCoeff (relMs, fs);
        holdSamples = (int) (holdMs * 0.001 * fs);
        if (std::abs (scHz - lastSc) > 0.5f) { sc.c = BiquadCoeffs::highPass (fs, scHz, 0.7071); lastSc = scHz; }
    }

    void process (float* L, float* R, int n)
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float d = std::max (std::abs (sc.process (L[i], 0)), std::abs (sc.process (R[i], 1)));
            env = d > env ? d : d + (env - d) * envRel;
            const float e = g2db (env);

            if (e > thr) { isOpen = true; holdCounter = holdSamples; }
            else if (e < thr - hyst)
            {
                if (holdCounter > 0) --holdCounter;
                else isOpen = false;
            }

            float target;
            if (isOpen) target = 0.0f;
            else if (expMode) target = std::max (-range, (e - thr) * 2.0f);   // 1:3 expander below threshold
            else target = -range;

            gainDb = target > gainDb ? target + (gainDb - target) * attC
                                     : target + (gainDb - target) * relC;
            const float g = db2g (gainDb);
            L[i] *= g; R[i] *= g;
            maxGr = std::min (maxGr, gainDb);
        }
        lastGr = -maxGr;
    }

    float getGR() const { return lastGr; }

private:
    double fs = 48000;
    Biquad sc; float lastSc = -1;
    bool expMode = false, isOpen = false;
    float thr = -50, range = 18, hyst = 4, attC = 0, relC = 0, envRel = 0;
    float env = 0, gainDb = 0, lastGr = 0;
    int holdSamples = 0, holdCounter = 0;
};

//==============================================================================
// FET compressor (fast, aggressive, 1176-style ballistics & ratios)
class FetComp
{
public:
    void prepare (double sampleRate) { fs = sampleRate; gr = 0; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0; sc.reset(); sc.c = BiquadCoeffs::highPass (fs, 60.0, 0.7071); }

    // ratioIdx: 0=4, 1=8, 2=12, 3=20, 4=ALL
    void set (float thrDb, int ratioIdx, float attMs, float relMs, float outDb, float mixPct, float colorPct)
    {
        thr = thrDb;
        allButtons = ratioIdx == 4;
        static const float ratios[] = { 4.0f, 8.0f, 12.0f, 20.0f, 20.0f };
        ratio = ratios[std::clamp (ratioIdx, 0, 4)];
        knee = allButtons ? 0.0f : (ratioIdx == 0 ? 4.0f : 2.0f);
        attC = msCoeff (attMs, fs);
        relC = msCoeff (relMs, fs);
        relBase = relMs;
        out = outDb; mix = mixPct * 0.01f; color = colorPct * 0.01f;
    }

    void process (float* L, float* R, int n)
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float d = std::max (std::abs (sc.process (L[i], 0)), std::abs (sc.process (R[i], 1)));
            float target = softKneeGR (g2db (d), thr, ratio, knee);
            if (allButtons) target *= 1.35f;   // "all buttons in" over-compression

            // program dependent release: deeper GR -> slightly slower recovery
            if (target < gr) gr = target + (gr - target) * attC;
            else
            {
                const float rc = gr < -10.0f ? std::max (relC, msCoeff (relBase * 1.6f, fs)) : relC;
                gr = target + (gr - target) * rc;
            }

            const float g = db2g (gr + out);
            float wl = L[i] * g, wr = R[i] * g;

            if (color > 0.001f)
            {
                const float grAmt = std::min (1.0f, -gr / 15.0f);
                const float k = 1.0f + color * (0.6f + 1.4f * grAmt) + (allButtons ? 0.8f * color : 0.0f);
                const float inv = 1.0f / k;
                // asymmetric FET-like saturation (adds 2nd + 3rd harmonics)
                const float bias = 0.12f * color;
                const float off = std::tanh (bias);
                wl = (std::tanh (k * wl + bias) - off) * inv;
                wr = (std::tanh (k * wr + bias) - off) * inv;
                // DC blocker (asymmetric curve creates a small offset)
                const float yl = wl - dcX[0] + 0.9995f * dcY[0]; dcX[0] = wl; dcY[0] = yl; wl = yl;
                const float yr = wr - dcX[1] + 0.9995f * dcY[1]; dcX[1] = wr; dcY[1] = yr; wr = yr;
            }

            L[i] = L[i] + (wl - L[i]) * mix;
            R[i] = R[i] + (wr - R[i]) * mix;
            maxGr = std::min (maxGr, gr);
        }
        lastGr = -maxGr;
    }

    float getGR() const { return lastGr; }

private:
    double fs = 48000;
    Biquad sc;
    bool allButtons = false;
    float thr = -18, ratio = 4, knee = 2, attC = 0, relC = 0, relBase = 250, out = 0, mix = 1, color = 0.3f;
    float gr = 0, lastGr = 0;
    float dcX[2] { 0, 0 }, dcY[2] { 0, 0 };
};

//==============================================================================
// VCA compressor (clean, precise, SSL/dbx style) with auto release
class VcaComp
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; gr = s1 = s2 = 0; ms = 0; sc.reset(); lastSc = -1;
        rmsC = msCoeff (8.0f, fs);
        autoFastRel = msCoeff (45.0f, fs);
        autoSlowAtt = msCoeff (350.0f, fs);
        autoSlowRel = msCoeff (1200.0f, fs);
    }

    void set (float thrDb, float ratioV, float attMs, float relMs, bool autoRel, float kneeDb, bool rms,
              float makeupDb, float mixPct, float scHz)
    {
        thr = thrDb; ratio = ratioV; knee = kneeDb; useAuto = autoRel; useRms = rms;
        attC = msCoeff (attMs, fs); relC = msCoeff (relMs, fs);
        makeup = makeupDb; mix = mixPct * 0.01f;
        if (std::abs (scHz - lastSc) > 0.5f) { sc.c = BiquadCoeffs::highPass (fs, scHz, 0.7071); lastSc = scHz; }
    }

    void process (float* L, float* R, int n)
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float a = sc.process (L[i], 0), b = sc.process (R[i], 1);
            float level;
            if (useRms)
            {
                const float sq = std::max (a * a, b * b);
                ms = sq + (ms - sq) * rmsC;
                level = std::sqrt (2.0f * ms);
            }
            else level = std::max (std::abs (a), std::abs (b));

            const float target = softKneeGR (g2db (level), thr, ratio, knee);

            if (useAuto)
            {
                s1 = target < s1 ? target + (s1 - target) * attC : target + (s1 - target) * autoFastRel;
                s2 = target < s2 ? target + (s2 - target) * autoSlowAtt : target + (s2 - target) * autoSlowRel;
                gr = std::min (s1, s2);
            }
            else
            {
                gr = target < gr ? target + (gr - target) * attC : target + (gr - target) * relC;
                s1 = s2 = gr;
            }

            const float g = db2g (gr + makeup);
            L[i] = L[i] + (L[i] * g - L[i]) * mix;
            R[i] = R[i] + (R[i] * g - R[i]) * mix;
            maxGr = std::min (maxGr, gr);
        }
        lastGr = -maxGr;
    }

    float getGR() const { return lastGr; }

private:
    double fs = 48000;
    Biquad sc; float lastSc = -1;
    bool useAuto = false, useRms = false;
    float thr = -20, ratio = 3, knee = 6, attC = 0, relC = 0, makeup = 0, mix = 1;
    float rmsC = 0, autoFastRel = 0, autoSlowAtt = 0, autoSlowRel = 0;
    float gr = 0, s1 = 0, s2 = 0, ms = 0, lastGr = 0;
};

//==============================================================================
// Opto compressor (slow, smooth, program dependent, LA-2A style)
class OptoComp
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; gr = 0; ms = 0; charge = 0;
        hp.reset(); emphasis.reset(); lastEmph = -1;
        hp.c = BiquadCoeffs::highPass (fs, 60.0, 0.7071);
        rmsC = msCoeff (4.0f, fs);
        attC = msCoeff (10.0f, fs);
        chargeUp = msCoeff (1500.0f, fs);
        chargeDown = msCoeff (5000.0f, fs);
    }

    void set (float peakReduction, float gainDb, bool limitMode, float emphPct, float mixPct)
    {
        thr = -2.0f - 0.45f * peakReduction;
        limit = limitMode;
        makeup = gainDb; mix = mixPct * 0.01f;
        if (std::abs (emphPct - lastEmph) > 0.1f)
        {
            emphasis.c = BiquadCoeffs::highShelf (fs, 2500.0, 0.7, emphPct * 0.12);
            lastEmph = emphPct;
        }
    }

    void process (float* L, float* R, int n)
    {
        const float ratio = limit ? 12.0f : 3.0f;
        const float knee  = limit ? 6.0f : 14.0f;
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float a = emphasis.process (hp.process (L[i], 0), 0);
            const float b = emphasis.process (hp.process (R[i], 1), 1);
            const float sq = std::max (a * a, b * b);
            ms = sq + (ms - sq) * rmsC;
            const float level = std::sqrt (2.0f * ms);
            const float target = softKneeGR (g2db (level), thr, ratio, knee);

            if (target < gr) gr = target + (gr - target) * attC;
            else
            {
                // two-stage opto release: quick first part, then slow tail depending on history
                const float relMs = 60.0f + 2400.0f * charge;
                const float rc = msCoeff (relMs, fs);
                gr = target + (gr - target) * rc;
            }

            const float ct = std::clamp (-gr / 12.0f, 0.0f, 1.0f);
            charge = ct > charge ? ct + (charge - ct) * chargeUp : ct + (charge - ct) * chargeDown;

            const float g = db2g (gr + makeup);
            L[i] = L[i] + (L[i] * g - L[i]) * mix;
            R[i] = R[i] + (R[i] * g - R[i]) * mix;
            maxGr = std::min (maxGr, gr);
        }
        lastGr = -maxGr;
    }

    float getGR() const { return lastGr; }

private:
    double fs = 48000;
    Biquad hp, emphasis; float lastEmph = -1;
    bool limit = false;
    float thr = -15, makeup = 0, mix = 1;
    float rmsC = 0, attC = 0, chargeUp = 0, chargeDown = 0;
    float gr = 0, ms = 0, charge = 0, lastGr = 0;
};

//==============================================================================
// Dynamic EQ band (de-harsh / resonance tamer)
class DynamicBand
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; env = 0; grSm = 0; counter = 0;
        bp.reset(); peak.reset(); lastF = lastQ = -1;
        peak.c = BiquadCoeffs::identity();
        smC = msCoeff (2.0f, fs);
    }

    void set (float freq, float q, float thrDb, float rangeDb, float attMs, float relMs, bool listenOn)
    {
        f = freq; qv = q; thr = thrDb; range = rangeDb; listen = listenOn;
        attC = msCoeff (attMs, fs); relC = msCoeff (relMs, fs);
        if (std::abs (f - lastF) > 0.5f || std::abs (qv - lastQ) > 1.0e-3f)
        {
            bp.c = BiquadCoeffs::bandPass (fs, f, qv);
            lastF = f; lastQ = qv;
            peak.c = BiquadCoeffs::peak (fs, f, qv, grSm);
        }
    }

    void process (float* L, float* R, int n)
    {
        float maxGr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]);
            const float d = bp.process (m, 0);
            const float a = std::abs (d);
            env = a > env ? a + (env - a) * attC : a + (env - a) * relC;

            const float over = g2db (env) - thr;
            const float target = over > 0.0f ? std::max (-range, -0.8f * over) : 0.0f;
            grSm = target + (grSm - target) * smC;

            if (++counter >= 16)
            {
                counter = 0;
                peak.c = BiquadCoeffs::peak (fs, f, qv, grSm);
            }

            if (listen) { L[i] = d; R[i] = d; }
            else { L[i] = peak.process (L[i], 0); R[i] = peak.process (R[i], 1); }
            maxGr = std::min (maxGr, grSm);
        }
        lastGr = -maxGr;
    }

    float getGR() const { return lastGr; }

private:
    double fs = 48000;
    Biquad bp, peak;
    float f = 3500, qv = 2, thr = -30, range = 6, attC = 0, relC = 0, smC = 0;
    float lastF = -1, lastQ = -1, env = 0, grSm = 0, lastGr = 0;
    bool listen = false;
    int counter = 0;
};
} // namespace vsp
