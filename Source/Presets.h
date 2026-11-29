#pragma once

#include "ParameterIDs.h"
#include <vector>

namespace sonolumi
{

struct PresetValue
{
    const char* id;
    float value;
};

struct FactoryPreset
{
    const char* name;
    std::vector<PresetValue> values;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    using namespace params;

    static const std::vector<FactoryPreset> presets
    {
        { "Init", {} },

        { "Transparent Master",
          { { mode, 1 }, { oversampling, 3 }, { input, 2.5f }, { ceiling, -1.0f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Loud Master",
          { { mode, 2 }, { oversampling, 4 }, { input, 6.0f }, { ceiling, -0.8f },
            { output, -0.2f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Punchy Drum Bus",
          { { mode, 3 }, { oversampling, 2 }, { input, 4.5f }, { ceiling, -2.0f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f },
            { multiband, 1 }, { crossover1, 100.0f }, { crossover2, 900.0f },
            { crossover3, 6000.0f },
            { bandMode1, 1 }, { bandMode2, 3 }, { bandMode3, 3 }, { bandMode4, 2 },
            { bandGain1, 0.0f }, { bandGain2, 0.5f }, { bandGain3, 0.0f }, { bandGain4, -0.5f } } },

        { "808 Glue",
          { { mode, 4 }, { oversampling, 2 }, { input, 3.0f }, { ceiling, -3.0f },
            { output, 0.0f }, { mix, 65.0f }, { shape, 100.0f },
            { midSide, 1 }, { stereo, 115.0f } } },

        { "Vocal Edge",
          { { mode, 7 }, { oversampling, 3 }, { input, 3.5f }, { ceiling, -2.0f },
            { output, 0.0f }, { mix, 45.0f }, { shape, 85.0f } } },

        { "Mix Bus Warmth",
          { { mode, 5 }, { oversampling, 3 }, { input, 1.5f }, { ceiling, -1.0f },
            { output, 0.0f }, { mix, 35.0f }, { shape, 100.0f } } },

        { "EDM Aggression",
          { { mode, 9 }, { oversampling, 4 }, { input, 8.0f }, { ceiling, -1.5f },
            { output, -0.5f }, { mix, 100.0f }, { shape, 100.0f },
            { multiband, 1 }, { crossover1, 120.0f }, { crossover2, 800.0f },
            { crossover3, 5000.0f },
            { bandMode1, 1 }, { bandMode2, 9 }, { bandMode3, 3 }, { bandMode4, 2 },
            { bandGain1, 0.0f }, { bandGain2, 0.0f }, { bandGain3, 0.0f }, { bandGain4, -1.0f } } },

        { "Acoustic Peak Tamer",
          { { mode, 2 }, { oversampling, 3 }, { input, 2.0f }, { ceiling, -1.5f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Lo-Fi Crush",
          { { mode, 8 }, { oversampling, 1 }, { input, 7.0f }, { ceiling, -3.0f },
            { output, -1.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Soft Pro Converter",
          { { mode, 10 }, { oversampling, 4 }, { input, 3.0f }, { ceiling, -0.7f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Crisp 32x",
          { { mode, 3 }, { oversampling, 5 }, { input, 4.0f }, { ceiling, -1.0f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Parallel Clip",
          { { mode, 2 }, { oversampling, 2 }, { input, 6.0f }, { ceiling, -2.0f },
            { output, 0.0f }, { mix, 30.0f }, { shape, 100.0f } } },

        { "M/S Width Clip",
          { { mode, 3 }, { oversampling, 3 }, { input, 2.5f }, { ceiling, -1.5f },
            { output, 0.0f }, { mix, 100.0f }, { shape, 100.0f },
            { midSide, 1 }, { stereo, 135.0f } } },

        { "Limiter Prep",
          { { mode, 1 }, { oversampling, 3 }, { input, 2.0f }, { ceiling, -1.2f },
            { output, -1.0f }, { mix, 100.0f }, { shape, 100.0f } } },

        { "Broken Radio",
          { { mode, 8 }, { oversampling, 1 }, { input, 9.0f }, { ceiling, -4.0f },
            { output, -2.0f }, { mix, 100.0f }, { shape, 100.0f } } }
    };

    return presets;
}

} // namespace sonolumi
