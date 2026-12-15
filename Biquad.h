#pragma once
#include <cmath>
#include <complex>
#include <algorithm>

namespace vsp
{
constexpr double kPi = 3.14159265358979323846;

//==============================================================================
// RBJ cookbook biquad coefficients (normalised, a0 = 1)
struct BiquadCoeffs
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;

    static double clampFreq (double f, double fs) { return std::clamp (f, 10.0, fs * 0.49); }

    static BiquadCoeffs identity() { return {}; }

    static BiquadCoeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
    {
        BiquadCoeffs c;
        c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0;
        c.a1 = a1 / a0; c.a2 = a2 / a0;
        return c;
    }

    static BiquadCoeffs peak (double fs, double f, double q, double gainDb)
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * std::max (q, 0.05));
        return normalise (1 + alpha * A, -2 * cw, 1 - alpha * A,
                          1 + alpha / A, -2 * cw, 1 - alpha / A);
    }

    static BiquadCoeffs lowShelf (double fs, double f, double q, double gainDb)
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * std::max (q, 0.05));
        const double sA = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1) - (A - 1) * cw + sA),
                          2 * A * ((A - 1) - (A + 1) * cw),
                          A * ((A + 1) - (A - 1) * cw - sA),
                          (A + 1) + (A - 1) * cw + sA,
                          -2 * ((A - 1) + (A + 1) * cw),
                          (A + 1) + (A - 1) * cw - sA);
    }

    static BiquadCoeffs highShelf (double fs, double f, double q, double gainDb)
    {
        f = clampFreq (f, fs);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * std::max (q, 0.05));
        const double sA = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1) + (A - 1) * cw + sA),
                          -2 * A * ((A - 1) + (A + 1) * cw),
                          A * ((A + 1) + (A - 1) * cw - sA),
                          (A + 1) - (A - 1) * cw + sA,
                          2 * ((A - 1) - (A + 1) * cw),
                          (A + 1) - (A - 1) * cw - sA);
    }

    static BiquadCoeffs lowPass (double fs, double f, double q)
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        return normalise ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + alpha, -2 * cw, 1 - alpha);
    }

    static BiquadCoeffs highPass (double fs, double f, double q)
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        return normalise ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + alpha, -2 * cw, 1 - alpha);
    }

    // Band-pass with 0 dB peak gain
    static BiquadCoeffs bandPass (double fs, double f, double q)
    {
        f = clampFreq (f, fs);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        return normalise (alpha, 0.0, -alpha, 1 + alpha, -2 * cw, 1 - alpha);
    }

    double magnitude (double f, double fs) const
    {
        const double w = 2.0 * kPi * f / fs;
        const std::complex<double> z1 = std::polar (1.0, -w);
        const std::complex<double> z2 = z1 * z1;
        const auto num = b0 + b1 * z1 + b2 * z2;
        const auto den = 1.0 + a1 * z1 + a2 * z2;
        return std::abs (num / den);
    }
};

//==============================================================================
// Transposed direct form II, double precision state, up to 2 channels
struct Biquad
{
    BiquadCoeffs c;
    double s1[2] { 0, 0 }, s2[2] { 0, 0 };

    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0.0; }

    inline float process (float xf, int ch) noexcept
    {
        const double x = xf;
        const double y = c.b0 * x + s1[ch];
        s1[ch] = c.b1 * x - c.a1 * y + s2[ch];
        s2[ch] = c.b2 * x - c.a2 * y;
        return (float) y;
    }
};

//==============================================================================
// One-pole smoother evaluated at control (chunk) rate
struct CtrlSmoother
{
    float value = 0.0f;
    bool initialised = false;

    float next (float target, float amount = 0.3f)
    {
        if (! initialised) { value = target; initialised = true; return value; }
        value += (target - value) * amount;
        if (std::abs (target - value) < 1.0e-5f) value = target;
        return value;
    }
    void snap (float v) { value = v; initialised = true; }
};
} // namespace vsp
