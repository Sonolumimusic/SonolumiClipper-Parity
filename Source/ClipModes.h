#pragma once

#include <juce_core/juce_core.h>
#include <cmath>
#include <array>

namespace sonolumi
{

enum class ClipMode : int
{
    transparent = 0,
    hard,
    smooth,
    crisp,
    tube,
    tape,
    germanium,
    silicon,
    brokenSpeaker,
    guitarAmp,
    softPro,
    numModes
};

inline constexpr int numClipModes = static_cast<int> (ClipMode::numModes);

inline juce::StringArray getClipModeNames()
{
    return { "TRANSPARENT", "HARD", "SMOOTH", "CRISP", "TUBE", "TAPE",
             "GERMANIUM", "SILICON", "BROKEN SPEAKER", "GUITAR AMP", "SOFT PRO" };
}

inline juce::String getClipModeName (int index)
{
    const auto names = getClipModeNames();
    return juce::isPositiveAndBelow (index, names.size()) ? names[index] : names[0];
}

inline float clampUnit (float x) noexcept
{
    return juce::jlimit (-1.0f, 1.0f, x);
}

inline float signOf (float x) noexcept
{
    return x < 0.0f ? -1.0f : 1.0f;
}

/** A family of bounded, musically useful transfer curves.

    All curves are normalised so that a full-scale positive input maps close to
    +1.0. They are intentionally original approximations, not copies of any
    commercial algorithm.
*/
inline float clipShape (float x, ClipMode mode) noexcept
{
    switch (mode)
    {
        case ClipMode::transparent:
            return x;

        case ClipMode::hard:
            return clampUnit (x);

        case ClipMode::smooth:
        {
            constexpr auto k = 1.35f;
            return std::tanh (k * x) / std::tanh (k);
        }

        case ClipMode::crisp:
        {
            const auto ax = std::abs (x);
            if (ax >= 1.0f)
                return signOf (x);

            return x * (1.5f - 0.5f * x * x);
        }

        case ClipMode::tube:
        {
            const auto k = x >= 0.0f ? 1.9f : 1.05f;
            return std::tanh (k * x) / std::tanh (k);
        }

        case ClipMode::tape:
        {
            const auto y = std::tanh (1.45f * x) / std::tanh (1.45f);
            return clampUnit (y + 0.045f * x * x);
        }

        case ClipMode::germanium:
        {
            const auto k = x >= 0.0f ? 2.2f : 1.15f;
            const auto n = 1.0f - std::exp (-k);
            const auto y = (1.0f - std::exp (-k * std::abs (x))) / n;
            return x < 0.0f ? -y : y;
        }

        case ClipMode::silicon:
            return clampUnit (2.0f * x / (1.0f + std::abs (x)));

        case ClipMode::brokenSpeaker:
        {
            constexpr auto fold = 1.62f;
            return std::sin (juce::jlimit (-juce::MathConstants<float>::halfPi,
                                            juce::MathConstants<float>::halfPi,
                                            fold * x))
                   / std::sin (fold);
        }

        case ClipMode::guitarAmp:
        {
            const auto k = x >= 0.0f ? 3.2f : 1.85f;
            return std::tanh (k * x) / std::tanh (k);
        }

        case ClipMode::softPro:
        {
            const auto y = 0.5f * x + 0.5f * std::tanh (2.0f * x) / std::tanh (2.0f);
            return clampUnit (y);
        }

        case ClipMode::numModes:
        default:
            return clampUnit (x);
    }
}

/** Blends between a hard clip and the selected curve. */
inline float clipSample (float x, ClipMode mode, float shapeAmount) noexcept
{
    if (mode == ClipMode::transparent)
        return x;

    const auto hard = clampUnit (x);
    const auto shaped = clipShape (x, mode);
    return hard + juce::jlimit (0.0f, 1.0f, shapeAmount) * (shaped - hard);
}

} // namespace sonolumi
