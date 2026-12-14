// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <array>

namespace pedal
{
inline constexpr std::array modeNames { "Fuzz", "Distortion", "Overdrive" };
inline constexpr std::array capNames { "47 nF", "15 nF", "6.8 nF" };
inline constexpr std::array capCutoffs { 41.3f, 129.4f, 285.4f };
inline constexpr int modeCount = static_cast<int> (modeNames.size());

struct Mode
{
    const char* capId;
    const char* clipId;
    const char* filterId;
    const char* macroId;
    std::array<const char*, 2> clipOptions;
    const char* macroName;
    const char* character;
    int defaultCap;
    float defaultToneCutoff;
};

inline constexpr std::array<Mode, modeCount> modes {{
    { "fuzzCap", "fuzzClip", "fuzzFilter", "fuzzMacro", { "Smooth bias", "Starved bias" },
      "Bias", "Thick saturation with an adjustable gated decay.", 0, 3400.0f },
    { "distCap", "distClip", "distFilter", "distMacro", { "Symmetric", "Asymmetric" },
      "Threshold", "Hard clipping with a choice of diode symmetry.", 1, 4900.0f },
    { "odCap", "odClip", "odFilter", "odMacro", { "Low threshold", "High threshold" },
      "Threshold", "Soft clipping with room for pick dynamics.", 2, 6500.0f }
}};

struct Settings
{
    float drive = 0.5f;
    float tone = 0.5f;
    float level = 1.0f;
    float macro = 0.5f;
    float bypass = 0.0f;
    int mode = 1;

    struct Circuit
    {
        int cap = 0;
        float clip = 0.0f;
        float filter = 1.0f;
        int assignment = 0;
    };

    std::array<Circuit, modeCount> circuits;
};
}
