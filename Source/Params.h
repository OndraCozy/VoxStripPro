#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace vsp::params
{
struct EqBandInfo
{
    const char* name;
    float fMin, fMax, fDef, qMin, qMax, qDef;
};

inline const EqBandInfo eqBands[6] = {
    { "LOW",      30.0f,   600.0f,   120.0f, 0.3f, 2.0f,  0.71f },
    { "LO-MID",   60.0f,   1500.0f,  300.0f, 0.2f, 10.0f, 1.0f  },
    { "MID",      200.0f,  6000.0f,  1200.0f,0.2f, 10.0f, 1.0f  },
    { "PRESENCE", 800.0f,  12000.0f, 4000.0f,0.2f, 10.0f, 1.2f  },
    { "HIGH",     1500.0f, 16000.0f, 8000.0f,0.3f, 2.0f,  0.71f },
    { "AIR",      6000.0f, 40000.0f, 16000.0f,0.3f,1.5f,  0.5f  },
};

inline juce::String eqId (int band, const char* suffix) { return "eq" + juce::String (band + 1) + "_" + suffix; }

inline const juce::StringArray compOrderNames {
    "FET > VCA > OPTO", "FET > OPTO > VCA", "VCA > FET > OPTO",
    "VCA > OPTO > FET", "OPTO > FET > VCA", "OPTO > VCA > FET" };

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
} // namespace vsp::params
