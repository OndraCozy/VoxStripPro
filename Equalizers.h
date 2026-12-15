#pragma once
#include "Biquad.h"
#include <array>

namespace vsp
{
//==============================================================================
// Input HPF / LPF with selectable Butterworth slopes
class InputFilters
{
public:
    static constexpr int kMaxStages = 4;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& b : hp) b.reset();
        for (auto& b : lp) b.reset();
        hpFreq.initialised = lpFreq.initialised = false;
    }

    // slope index: 0 = 12 dB/oct, 1 = 24, 2 = 36, 3 = 48
    void set (bool hpOn, float hpHz, int hpSlope, bool lpOn, float lpHz, int lpSlope)
    {
        hpEnabled = hpOn; lpEnabled = lpOn;
        const int newHpStages = std::clamp (hpSlope + 1, 1, kMaxStages);
        const int newLpStages = std::clamp (lpSlope + 1, 1, 2);
        const float hf = std::exp (hpFreq.next (std::log (hpHz)));
        const float lf = std::exp (lpFreq.next (std::log (lpHz)));

        if (newHpStages != hpStages) { for (auto& b : hp) b.reset(); hpStages = newHpStages; lastHp = -1; }
        if (newLpStages != lpStages) { for (auto& b : lp) b.reset(); lpStages = newLpStages; lastLp = -1; }

        if (std::abs (hf - lastHp) > 1.0e-3f)
        {
            const auto& qs = butterQ (hpStages);
            for (int i = 0; i < hpStages; ++i) hp[(size_t) i].c = BiquadCoeffs::highPass (fs, hf, qs[(size_t) i]);
            lastHp = hf;
        }
        if (std::abs (lf - lastLp) > 1.0e-3f)
        {
            const auto& qs = butterQ (lpStages);
            for (int i = 0; i < lpStages; ++i) lp[(size_t) i].c = BiquadCoeffs::lowPass (fs, lf, qs[(size_t) i]);
            lastLp = lf;
        }
    }

    void process (float* L, float* R, int n)
    {
        if (hpEnabled)
            for (int s = 0; s < hpStages; ++s)
                for (int i = 0; i < n; ++i) { L[i] = hp[(size_t) s].process (L[i], 0); R[i] = hp[(size_t) s].process (R[i], 1); }

        if (lpEnabled)
            for (int s = 0; s < lpStages; ++s)
                for (int i = 0; i < n; ++i) { L[i] = lp[(size_t) s].process (L[i], 0); R[i] = lp[(size_t) s].process (R[i], 1); }
    }

    static const std::array<double, 4>& butterQ (int stages)
    {
        static const std::array<double, 4> q1 { 0.70710678, 0, 0, 0 };
        static const std::array<double, 4> q2 { 0.54119610, 1.30656296, 0, 0 };
        static const std::array<double, 4> q3 { 0.51763809, 0.70710678, 1.93185165, 0 };
        static const std::array<double, 4> q4 { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };
        switch (stages) { case 1: return q1; case 2: return q2; case 3: return q3; default: return q4; }
    }

    // Magnitude helper for the UI
    static double hpMagnitude (double f, double fs, double fc, int slopeIdx)
    {
        const int st = std::clamp (slopeIdx + 1, 1, kMaxStages);
        double m = 1.0;
        for (int i = 0; i < st; ++i) m *= BiquadCoeffs::highPass (fs, fc, butterQ (st)[(size_t) i]).magnitude (f, fs);
        return m;
    }
    static double lpMagnitude (double f, double fs, double fc, int slopeIdx)
    {
        const int st = std::clamp (slopeIdx + 1, 1, 2);
        double m = 1.0;
        for (int i = 0; i < st; ++i) m *= BiquadCoeffs::lowPass (fs, fc, butterQ (st)[(size_t) i]).magnitude (f, fs);
        return m;
    }

private:
    double fs = 48000.0;
    bool hpEnabled = false, lpEnabled = false;
    int hpStages = 2, lpStages = 1;
    float lastHp = -1, lastLp = -1;
    CtrlSmoother hpFreq, lpFreq;
    std::array<Biquad, kMaxStages> hp, lp;
};

//==============================================================================
// 6-band tone EQ: Low shelf, 3x bell, High shelf, Air shelf
class ToneEQ
{
public:
    static constexpr int kBands = 6;
    enum class Type { LowShelf, Bell, HighShelf };

    static Type bandType (int b)
    {
        if (b == 0) return Type::LowShelf;
        if (b >= 4) return Type::HighShelf;
        return Type::Bell;
    }

    static BiquadCoeffs makeCoeffs (int band, double fs, double f, double q, double g)
    {
        switch (bandType (band))
        {
            case Type::LowShelf:  return BiquadCoeffs::lowShelf (fs, f, q, g);
            case Type::HighShelf: return BiquadCoeffs::highShelf (fs, f, q, g);
            case Type::Bell:
            default:              return BiquadCoeffs::peak (fs, f, q, g);
        }
    }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& b : bands) { b.filter.reset(); b.f.initialised = b.g.initialised = b.q.initialised = false; b.lastF = -1; }
    }

    void setBand (int idx, bool on, float freq, float gainDb, float q)
    {
        auto& b = bands[(size_t) idx];
        const float tf = std::log (freq);
        const float tg = on ? gainDb : 0.0f;
        const float f = std::exp (b.f.next (tf));
        const float g = b.g.next (tg);
        const float qq = b.q.next (q);

        b.active = std::abs (g) > 0.001f;
        if (std::abs (f - b.lastF) > 1.0e-3f || std::abs (g - b.lastG) > 1.0e-4f || std::abs (qq - b.lastQ) > 1.0e-4f)
        {
            b.filter.c = makeCoeffs (idx, fs, f, qq, g);
            b.lastF = f; b.lastG = g; b.lastQ = qq;
        }
    }

    void process (float* L, float* R, int n)
    {
        for (auto& b : bands)
        {
            if (! b.active) continue;
            for (int i = 0; i < n; ++i) { L[i] = b.filter.process (L[i], 0); R[i] = b.filter.process (R[i], 1); }
        }
    }

private:
    struct Band
    {
        Biquad filter;
        CtrlSmoother f, g, q;
        float lastF = -1, lastG = 0, lastQ = 0;
        bool active = false;
    };
    double fs = 48000.0;
    std::array<Band, kBands> bands;
};
} // namespace vsp
