#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>

namespace sonolumi
{

/** A lightweight ITU-R BS.1770-style loudness meter.

    The filter coefficients are derived from the published K-weighting curve.
    The result is intended for useful in-plugin feedback; it is not a
    replacement for a dedicated compliance meter.
*/
class LufsMeter
{
public:
    void prepare (double newSampleRate, int numChannels)
    {
        sampleRate = newSampleRate;
        channels = juce::jlimit (1, 2, numChannels);

        const auto sr = static_cast<float> (sampleRate);
        shelf = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            sr, 1681.0f, 0.7071f, juce::Decibels::decibelsToGain (4.0f));
        highPass = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 38.0f, 0.5f);

        for (int ch = 0; ch < 2; ++ch)
        {
            stage1[(size_t) ch].prepare ({ sampleRate, 1, 1 });
            stage2[(size_t) ch].prepare ({ sampleRate, 1, 1 });
            stage1[(size_t) ch].coefficients = shelf;
            stage2[(size_t) ch].coefficients = highPass;
        }

        blockLength = juce::jmax (1, (int) std::round (sampleRate * 0.4));
        blockEnergy.assign (3600, 0.0f);
        blockCount = 0;
        writeIndex = 0;
        energyAccumulator = 0.0;
        samplesInBlock = 0;
        integrated.store (-100.0f);
        shortTerm.store (-100.0f);
        reset();
    }

    void reset()
    {
        for (auto& f : stage1)
            f.reset();
        for (auto& f : stage2)
            f.reset();

        energyAccumulator = 0.0;
        samplesInBlock = 0;
        std::fill (blockEnergy.begin(), blockEnergy.end(), 0.0f);
        blockCount = 0;
        writeIndex = 0;
        integrated.store (-100.0f);
        shortTerm.store (-100.0f);
    }

    void process (const juce::AudioBuffer<float>& buffer, int numSamples)
    {
        if (sampleRate <= 0.0 || numSamples <= 0)
            return;

        const auto n = juce::jmin (numSamples, buffer.getNumSamples());
        const auto ch = juce::jmin (channels, buffer.getNumChannels());

        for (int i = 0; i < n; ++i)
        {
            double sum = 0.0;

            for (int c = 0; c < ch; ++c)
            {
                auto x = buffer.getSample (c, i);
                x = stage1[(size_t) c].processSample (x);
                x = stage2[(size_t) c].processSample (x);
                sum += (double) x * (double) x;
            }

            energyAccumulator += sum;
            if (++samplesInBlock >= blockLength)
                finishBlock();
        }

        updateShortTerm();
    }

    float getIntegrated() const noexcept { return integrated.load(); }
    float getShortTerm() const noexcept { return shortTerm.load(); }

private:
    void finishBlock()
    {
        if (samplesInBlock <= 0)
            return;

        const auto meanSquare = energyAccumulator / (double) (samplesInBlock * juce::jmax (1, channels));
        const auto loudness = meanSquare > 0.0
            ? (float) (-0.691 + 10.0 * std::log10 (meanSquare))
            : -100.0f;

        blockEnergy[(size_t) writeIndex] = juce::jlimit (-100.0f, 20.0f, loudness);
        writeIndex = (writeIndex + 1) % (int) blockEnergy.size();
        blockCount = juce::jmin (blockCount + 1, (int) blockEnergy.size());

        energyAccumulator = 0.0;
        samplesInBlock = 0;
        updateIntegrated();
    }

    void updateIntegrated()
    {
        if (blockCount == 0)
        {
            integrated.store (-100.0f);
            return;
        }

        double sum = 0.0;
        int count = 0;

        for (int i = 0; i < blockCount; ++i)
        {
            const auto v = blockEnergy[(size_t) i];
            if (v > -70.0f)
            {
                sum += std::pow (10.0, (double) v / 10.0);
                ++count;
            }
        }

        if (count == 0)
        {
            integrated.store (-100.0f);
            return;
        }

        const auto absoluteMean = sum / (double) count;
        const auto relativeGate = (float) (-0.691 + 10.0 * std::log10 (absoluteMean) - 10.0);
        sum = 0.0;
        count = 0;

        for (int i = 0; i < blockCount; ++i)
        {
            const auto v = blockEnergy[(size_t) i];
            if (v > -70.0f && v > relativeGate)
            {
                sum += std::pow (10.0, (double) v / 10.0);
                ++count;
            }
        }

        if (count == 0)
            integrated.store (-100.0f);
        else
            integrated.store ((float) (-0.691 + 10.0 * std::log10 (sum / (double) count)));
    }

    void updateShortTerm()
    {
        if (blockCount == 0)
            return;

        const auto window = juce::jmin (blockCount, 8);
        double sum = 0.0;

        for (int i = 1; i <= window; ++i)
        {
            const auto index = (writeIndex - i + (int) blockEnergy.size()) % (int) blockEnergy.size();
            sum += std::pow (10.0, (double) blockEnergy[(size_t) index] / 10.0);
        }

        const auto mean = sum / (double) window;
        shortTerm.store (mean > 0.0
            ? (float) (-0.691 + 10.0 * std::log10 (mean))
            : -100.0f);
    }

    double sampleRate = 48000.0;
    int channels = 2;
    int blockLength = 19200;
    int samplesInBlock = 0;
    int blockCount = 0;
    int writeIndex = 0;
    double energyAccumulator = 0.0;
    std::vector<float> blockEnergy;
    std::array<juce::dsp::IIR::Filter<float>, 2> stage1, stage2;
    juce::dsp::IIR::Coefficients<float>::Ptr shelf, highPass;
    std::atomic<float> integrated { -100.0f };
    std::atomic<float> shortTerm { -100.0f };
};

} // namespace sonolumi
