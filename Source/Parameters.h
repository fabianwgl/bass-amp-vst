#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace bassamp
{
namespace ParamIDs
{
inline constexpr auto input = "input";
inline constexpr auto profile = "profile";
inline constexpr auto drive = "drive";
inline constexpr auto compression = "compression";
inline constexpr auto bass = "bass";
inline constexpr auto lowMid = "lowMid";
inline constexpr auto highMid = "highMid";
inline constexpr auto treble = "treble";
inline constexpr auto cabinet = "cabinet";
inline constexpr auto blend = "blend";
inline constexpr auto quality = "quality";
inline constexpr auto output = "output";
inline constexpr auto bypass = "bypass";
}

inline const juce::StringArray profileNames {
    "Vintage Combo", "Classic Stack", "Bi-Amp Attack", "Modern Punch", "Modern Grind"
};

inline const juce::StringArray cabinetNames {
    "Matched", "Vintage 1x15", "Punch 4x10", "Stack 8x10", "Cabinet Off"
};

inline const juce::StringArray qualityNames { "Tracking", "Mix" };

struct EngineParameters
{
    float inputDb = 0.0f;
    int profile = 0;
    float drive = 35.0f;
    float compression = 25.0f;
    float bassDb = 0.0f;
    float lowMidDb = 0.0f;
    float highMidDb = 0.0f;
    float trebleDb = 0.0f;
    int cabinet = 0;
    float blend = 80.0f;
    int quality = 0;
    float outputDb = -3.0f;
    bool bypass = false;
};
}
