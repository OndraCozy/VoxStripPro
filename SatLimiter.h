#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Dynamics.h"
#include <vector>

namespace vsp
{
//==============================================================================
// Saturation (Tube / Tape / Console), 4x oversampled, always runs the
// oversampler so the latency is constant whether the module is on or off.
class Saturator
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 2,
                juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os->initProcessing ((size_t) maxBlock);
        os->reset();
        tiltLo.reset(); tiltHi.reset(); lastTone = 1000.0f;
        drive.initialised = mixS.initialised = false;
        tapeLp[0] = tapeLp[1] = 0.0f;
        tapeC = (float) std::exp (-2.0 * kPi * 15000.0 / (fs * 4.0));
    }

    float getLatency() const { return os ? os->getLatencyInSamples() : 0.0f; }

    void set (bool on, int typeIdx, float driveDb, float toneDb, float mixPct)
    {
        enabled = on; type = typeIdx;
        targetDrive = on ? driveDb : 0.0f;
        targetMix = on ? mixPct * 0.01f : 0.0f;
        if (std::abs (toneDb - lastTone) > 0.01f)
        {
            tiltLo.c = BiquadCoeffs::lowShelf  (fs, 900.0, 0.5, -toneDb * 0.5);
            tiltHi.c = BiquadCoeffs::highShelf (fs, 1100.0, 0.5,  toneDb * 0.5);
            lastTone = toneDb;
        }
        tone = toneDb;
    }

    void process (float* L, float* R, int n)
    {
        float* chans[2] = { L, R };
        juce::dsp::AudioBlock<float> block (chans, 2, (size_t) n);
        auto up = os->processSamplesUp (block);

        const float d0 = drive.value, m0 = mixS.value;
        const float d1 = drive.next (targetDrive, 0.35f), m1 = mixS.next (targetMix, 0.35f);
        const bool active = (d0 > 0.001f || d1 > 0.001f) && (m0 > 0.0001f || m1 > 0.0001f);

        if (active)
        {
            const int un = (int) up.getNumSamples();
            for (int ch = 0; ch < 2; ++ch)
            {
                float* x = up.getChannelPointer ((size_t) ch);
                for (int i = 0; i < un; ++i)
                {
                    const float t = (float) i / (float) un;
                    const float g = db2g (d0 + (d1 - d0) * t);
                    const float mix = m0 + (m1 - m0) * t;
                    const float dry = x[i];
                    float wet = shape (dry, g, ch);
                    x[i] = dry + (wet - dry) * mix;
                }
            }
        }

        os->processSamplesDown (block);

        if (enabled && std::abs (tone) > 0.01f)
            for (int i = 0; i < n; ++i) { L[i] = tiltHi.process (tiltLo.process (L[i], 0), 0); R[i] = tiltHi.process (tiltLo.process (R[i], 1), 1); }
    }

private:
    inline float shape (float x, float g, int ch)
    {
        const float invG = 1.0f / g;
        switch (type)
        {
            case 0: // Tube: asymmetric, even harmonics
            {
                const float bias = 0.25f;
                const float tb = std::tanh (bias);
                const float slope = 1.0f - tb * tb;
                float y = (std::tanh (g * x + bias) - tb) / (slope * g);
                // DC blocker for asymmetric curve
                const float out = y - dcX[ch] + 0.99985f * dcY[ch];
                dcX[ch] = y; dcY[ch] = out;
                return out;
            }
            case 1: // Tape: soft symmetric compression + gentle HF loss
            {
                const float u = g * x;
                float y = (2.0f / (float) kPi) * std::atan ((float) kPi * 0.5f * u) * invG;
                tapeLp[ch] = y + (tapeLp[ch] - y) * tapeC;
                return tapeLp[ch];
            }
            default: // Console: cubic soft clip, odd harmonics
            {
                float u = g * x;
                float y = std::abs (u) < 1.0f ? u - (u * u * u) / 3.0f : (u > 0 ? 2.0f / 3.0f : -2.0f / 3.0f);
                return y * invG;
            }
        }
    }

    double fs = 48000;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    Biquad tiltLo, tiltHi;
    float lastTone = 1000.0f, tone = 0.0f;
    CtrlSmoother drive, mixS;
    float targetDrive = 0, targetMix = 0;
    bool enabled = false;
    int type = 0;
    float dcX[2] { 0, 0 }, dcY[2] { 0, 0 };
    float tapeLp[2] { 0, 0 }, tapeC = 0;
};

//==============================================================================
// Look-ahead brickwall limiter. The delay is always applied so latency is constant.
class Limiter
{
public:
    void prepare (double sampleRate, int /*maxBlock*/)
    {
        fs = sampleRate;
        look = std::max (1, (int) std::round (0.0015 * fs));
        size = look + 1;
        delay[0].assign ((size_t) size, 0.0f);
        delay[1].assign ((size_t) size, 0.0f);
        gainHist.assign ((size_t) size, 1.0f);
        boxHist.assign ((size_t) look, 1.0f);
        dqIdx.assign ((size_t) (size + 1), 0);
        dqVal.assign ((size_t) (size + 1), 1.0f);
        dqHead = dqTail = 0;
        writePos = 0; boxPos = 0; boxSum = (double) look; relState = 1.0f; sampleCounter = 0;
        lastGr = 0;
    }

    int getLatency() const { return look; }

    void set (bool on, float driveDb, float ceilingDb, float relMs)
    {
        enabled = on;
        drive = on ? db2g (driveDb) : 1.0f;
        ceiling = db2g (ceilingDb);
        relC = msCoeff (relMs, fs);
    }

    void process (float* L, float* R, int n)
    {
        float minG = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i] * drive, xr = R[i] * drive;
            const float pk = std::max (std::abs (xl), std::abs (xr));
            const float g = (enabled && pk > ceiling) ? ceiling / pk : 1.0f;

            // delay line
            const int rp = (writePos + 1) % size;          // oldest sample = look samples ago
            const float dl = delay[0][(size_t) rp], dr = delay[1][(size_t) rp];
            delay[0][(size_t) writePos] = xl;
            delay[1][(size_t) writePos] = xr;
            writePos = rp;

            // sliding minimum over the last (look + 1) gains (monotonic deque)
            const long long t = sampleCounter++;
            while (dqHead != dqTail && dqVal[(size_t) prevIdx (dqTail)] >= g) dqTail = prevIdx (dqTail);
            dqVal[(size_t) dqTail] = g; dqIdx[(size_t) dqTail] = t; dqTail = nextIdx (dqTail);
            while (dqIdx[(size_t) dqHead] <= t - size) dqHead = nextIdx (dqHead);
            const float held = dqVal[(size_t) dqHead];

            // box-car smoothing over the look-ahead window -> attack ramp that is always in time
            boxSum += (double) held - (double) boxHist[(size_t) boxPos];
            boxHist[(size_t) boxPos] = held;
            boxPos = (boxPos + 1) % look;
            const float smooth = std::min (1.0f, (float) (boxSum / (double) look));

            relState = smooth < relState ? smooth : smooth + (relState - smooth) * relC;
            float gg = enabled ? relState : 1.0f;

            float ol = dl * gg, orr = dr * gg;
            if (enabled)
            {
                ol = std::clamp (ol, -ceiling, ceiling);
                orr = std::clamp (orr, -ceiling, ceiling);
            }
            L[i] = ol; R[i] = orr;
            minG = std::min (minG, gg);
        }
        lastGr = -g2db (minG);
    }

    float getGR() const { return lastGr; }

private:
    int nextIdx (int i) const { return (i + 1) % (size + 1); }
    int prevIdx (int i) const { return (i + size) % (size + 1); }

    double fs = 48000;
    int look = 64, size = 65, writePos = 0, boxPos = 0;
    std::vector<float> delay[2], gainHist, boxHist, dqVal;
    std::vector<long long> dqIdx;
    int dqHead = 0, dqTail = 0;
    long long sampleCounter = 0;
    double boxSum = 0;
    float relState = 1.0f, relC = 0, drive = 1, ceiling = 1, lastGr = 0;
    bool enabled = true;
};
} // namespace vsp
