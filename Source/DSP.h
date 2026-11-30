#pragma once

#include "ClipModes.h"
#include "LufsMeter.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <memory>

namespace sonolumi
{

struct ClipParameters
{
    float inputDb = 0.0f;
    float ceilingDb = -1.0f;
    float outputDb = 0.0f;
    float mix = 100.0f;
    float shape = 100.0f;
    float stereo = 100.0f;

    int mode = 1;
    int oversampling = 2;   // index into { 1, 2, 4, 8, 16, 32 }
    int phase = 0;          // 0 = minimum phase, 1 = linear phase
    int multiband = 0;
    int midSide = 0;
    int delta = 0;
    int link = 0;

    float crossover1 = 120.0f;
    float crossover2 = 800.0f;
    float crossover3 = 5000.0f;

    std::array<int, 4> bandModes { 0, 1, 2, 0 };
    // Per-band ceiling offsets in dB (pre-clip threshold relative to CEILING).
    std::array<float, 4> bandGains { 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<int, 4> bandMute { 0, 0, 0, 0 };
    int bandSolo = 0;       // 0 = off, 1..4 = solo that band
};

class DcBlocker
{
public:
    void prepare (double sr)
    {
        setSampleRate (sr);
        reset();
    }

    void setSampleRate (double sr)
    {
        const auto cutoff = 5.0;
        coefficient = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * cutoff / sr);
    }

    void reset() { x1 = y1 = 0.0f; }

    float process (float x) noexcept
    {
        const auto y = x - x1 + coefficient * y1;
        x1 = x;
        y1 = y;
        return y;
    }

private:
    float coefficient = 0.9995f;
    float x1 = 0.0f, y1 = 0.0f;
};

class FourBandSplitter
{
public:
    void prepare (double sr, int channels, int maxBlock)
    {
        sampleRate = sr;
        numChannels = juce::jmax (1, channels);
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), (juce::uint32) numChannels };

        for (auto& f : crossovers)
            f.prepare (spec);

        reset();
    }

    void reset()
    {
        for (auto& f : crossovers)
            f.reset();
    }

    void setCutoffs (float f1, float f2, float f3)
    {
        const auto nyquist = (float) (sampleRate * 0.5);
        const auto lo = juce::jlimit (25.0f, nyquist * 0.25f, f1);
        const auto mid = juce::jlimit (lo * 1.2f, nyquist * 0.45f, f2);
        const auto hi = juce::jlimit (mid * 1.2f, nyquist * 0.7f, f3);

        if (std::abs (lo - cutoff1) > 0.01f)
        {
            cutoff1 = lo;
            crossovers[0].setCutoffFrequency (lo);
        }

        if (std::abs (mid - cutoff2) > 0.01f)
        {
            cutoff2 = mid;
            crossovers[1].setCutoffFrequency (mid);
        }

        if (std::abs (hi - cutoff3) > 0.01f)
        {
            cutoff3 = hi;
            crossovers[2].setCutoffFrequency (hi);
        }
    }

    void split (const juce::dsp::AudioBlock<float>& block,
                std::array<juce::AudioBuffer<float>, 4>& bands,
                int numSamples)
    {
        const auto channels = juce::jmin ((int) block.getNumChannels(), numChannels);

        for (int ch = 0; ch < channels; ++ch)
        {
            auto* input = block.getChannelPointer ((size_t) ch);
            auto* b0 = bands[0].getWritePointer (ch);
            auto* b1 = bands[1].getWritePointer (ch);
            auto* b2 = bands[2].getWritePointer (ch);
            auto* b3 = bands[3].getWritePointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float low1 = 0.0f, high1 = 0.0f;
                float low2 = 0.0f, high2 = 0.0f;
                float low3 = 0.0f, high3 = 0.0f;

                crossovers[0].processSample (ch, input[i], low1, high1);
                crossovers[1].processSample (ch, high1, low2, high2);
                crossovers[2].processSample (ch, high2, low3, high3);

                b0[i] = low1;
                b1[i] = low2;
                b2[i] = low3;
                b3[i] = high3;
            }
        }
    }

private:
    double sampleRate = 48000.0;
    int numChannels = 2;
    float cutoff1 = -1.0f, cutoff2 = -1.0f, cutoff3 = -1.0f;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, 3> crossovers;
};

inline float catmullRom (float y0, float y1, float y2, float y3, float t) noexcept
{
    const auto t2 = t * t;
    const auto t3 = t2 * t;
    return 0.5f * (2.0f * y1
                   + (-y0 + y2) * t
                   + (2.0f * y0 - 5.0f * y1 + 4.0f * y2 - y3) * t2
                   + (-y0 + 3.0f * y1 - 3.0f * y2 + y3) * t3);
}

class ClipperEngine
{
public:
    static constexpr int maxOversamplingIndex = 5; // 2^5 = 32x
    static constexpr int numOversamplingChoices = 6;
    static constexpr int maxBands = 4;

    ClipperEngine()
    {
        for (auto& pair : oversamplers)
            for (auto& os : pair)
                os = nullptr;
    }

    void prepare (double newSampleRate, int newMaximumBlockSize, int channels)
    {
        sampleRate = newSampleRate;
        maximumBlockSize = juce::jmax (1, newMaximumBlockSize);
        numChannels = juce::jlimit (1, 2, channels);

        const auto maxOversampledBlock = maximumBlockSize * (1 << maxOversamplingIndex);

        dryBuffer.setSize (numChannels, maximumBlockSize, false, true, true);
        for (auto& b : bandBuffers)
            b.setSize (numChannels, maxOversampledBlock, false, true, true);

        for (int phase = 0; phase < 2; ++phase)
        {
            for (int index = 0; index <= maxOversamplingIndex; ++index)
            {
                auto& os = oversamplers[(size_t) phase][(size_t) index];
                os.reset();

                if (index > 0)
                {
                    const auto type = phase == 0
                        ? juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR
                        : juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple;

                    os = std::make_unique<juce::dsp::Oversampling<float>> (
                        (size_t) numChannels, (size_t) index, type, true, true);
                    os->initProcessing ((size_t) maximumBlockSize);
                }
            }
        }

        for (int index = 0; index <= maxOversamplingIndex; ++index)
        {
            const auto factor = 1 << index;
            splitters[(size_t) index].prepare (sampleRate * factor, numChannels, maximumBlockSize * factor);
        }

        int maxLatency = 0;
        for (int phase = 0; phase < 2; ++phase)
            for (int index = 1; index <= maxOversamplingIndex; ++index)
                maxLatency = juce::jmax (maxLatency, latencyFor (index, phase));

        dryDelay.setMaximumDelayInSamples (maxLatency + 4);
        dryDelay.prepare ({ sampleRate, (juce::uint32) maximumBlockSize, (juce::uint32) numChannels });
        dryDelay.setDelay (0.0f);

        for (auto& d : dcBlockers)
            d.prepare (sampleRate);

        inputGain.reset (sampleRate, 0.02);
        outputGain.reset (sampleRate, 0.02);
        mixSmoothed.reset (sampleRate, 0.02);

        lufs.prepare (sampleRate, numChannels);
        reset();
    }

    void reset()
    {
        for (auto& pair : oversamplers)
            for (auto& os : pair)
                if (os != nullptr)
                    os->reset();

        for (auto& s : splitters)
            s.reset();

        dryDelay.reset();
        for (auto& d : dcBlockers)
            d.reset();
        for (auto& d : outputDcBlockers)
            d.reset();
        outputDcIndex = -1;

        dryBuffer.clear();
        for (auto& b : bandBuffers)
            b.clear();

        lufs.reset();
        inputPeak.store (0.0f);
        drivePeak.store (0.0f);
        outputPeak.store (0.0f);
        inputRms.store (0.0f);
        outputRms.store (0.0f);
        outputTruePeak.store (0.0f);
        for (auto& v : bandGainReduction)
            v.store (0.0f);
        for (auto& v : bandPeaks)
            v.store (0.0f);
        gainReduction.store (0.0f);
        lastLatency = -1;
    }

    int latencyFor (int oversamplingIndex, int phase) const noexcept
    {
        if (oversamplingIndex <= 0)
            return 0;

        const auto& os = oversamplers[(size_t) juce::jlimit (0, 1, phase)]
                                     [(size_t) juce::jlimit (0, maxOversamplingIndex, oversamplingIndex)];
        return os == nullptr ? 0 : (int) std::lround (os->getLatencyInSamples());
    }

    void process (juce::AudioBuffer<float>& buffer, const ClipParameters& p)
    {
        const auto n = buffer.getNumSamples();
        const auto ch = juce::jmin (numChannels, buffer.getNumChannels());

        if (n <= 0 || ch <= 0)
            return;

        if (dryBuffer.getNumSamples() < n)
            dryBuffer.setSize (numChannels, n, false, true, true);

        float inPeak = 0.0f;
        float inPeakL = 0.0f;
        float inPeakR = 0.0f;
        double inSumSq = 0.0;

        for (int c = 0; c < ch; ++c)
        {
            auto* src = buffer.getReadPointer (c);
            auto* dry = dryBuffer.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                const auto x = src[i];
                dry[i] = x;
                inPeak = juce::jmax (inPeak, std::abs (x));
                inSumSq += (double) x * x;
                if (c == 0) inPeakL = juce::jmax (inPeakL, std::abs (x));
                if (c == 1) inPeakR = juce::jmax (inPeakR, std::abs (x));
            }
        }

        if (ch == 1)
            inPeakR = inPeakL;

        inputGain.setTargetValue (p.inputDb <= -23.9f ? 0.0f : juce::Decibels::decibelsToGain (p.inputDb));
        outputGain.setTargetValue (p.outputDb <= -23.9f ? 0.0f : juce::Decibels::decibelsToGain (p.outputDb));
        mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, p.mix * 0.01f));

        for (int i = 0; i < n; ++i)
        {
            const auto gain = inputGain.getNextValue();
            for (int c = 0; c < ch; ++c)
                buffer.getWritePointer (c)[i] *= gain;
        }

        // Remove source DC from the wet path so it cannot bias the clipping
        // threshold. The dry path is left untouched for bit-exact bypass.
        for (int c = 0; c < ch; ++c)
        {
            auto* data = buffer.getWritePointer (c);
            for (int i = 0; i < n; ++i)
                data[i] = dcBlockers[(size_t) c].process (data[i]);
        }

        float drive = 0.0f;
        for (int c = 0; c < ch; ++c)
            drive = juce::jmax (drive, buffer.getMagnitude (c, 0, n));
        drivePeak.store (drive);

        const auto osIndex = juce::jlimit (0, maxOversamplingIndex, p.oversampling);
        const auto phase = juce::jlimit (0, 1, p.phase);
        auto* os = oversamplers[(size_t) phase][(size_t) osIndex].get();
        const auto latency = os != nullptr ? latencyFor (osIndex, phase) : 0;

        if (latency != lastLatency)
        {
            lastLatency = latency;
            dryDelay.setDelay ((float) latency);
            dryDelay.reset();
        }

        if (os != nullptr)
        {
            const juce::dsp::AudioBlock<const float> inputBlock (
                buffer.getArrayOfReadPointers(), (size_t) ch, 0, (size_t) n);
            auto upBlock = os->processSamplesUp (inputBlock);
            processOversampled (upBlock, p, osIndex);
            juce::dsp::AudioBlock<float> outputBlock (
                buffer.getArrayOfWritePointers(), (size_t) ch, 0, (size_t) n);
            os->processSamplesDown (outputBlock);
        }
        else
        {
            juce::dsp::AudioBlock<float> block (
                buffer.getArrayOfWritePointers(), (size_t) ch, 0, (size_t) n);
            processOversampled (block, p, osIndex);
        }

        // Final sample-peak guarantee after the reconstruction filter. The
        // oversampled stage clips half a dB below the ceiling so the
        // reconstruction ringing lands underneath it; this hard clamp is only
        // a last-resort safety net and rarely engages.
        const auto globalMode = (ClipMode) juce::jlimit (0, numClipModes - 1, (int) p.mode);
        bool anyClipping = globalMode != ClipMode::transparent;
        if (p.multiband != 0 && ! anyClipping)
        {
            for (int band = 0; band < maxBands; ++band)
                if ((ClipMode) juce::jlimit (0, numClipModes - 1, p.bandModes[(size_t) band])
                    != ClipMode::transparent)
                    anyClipping = true;
        }

        if (anyClipping)
        {
            const auto ceilingLinear = juce::jmax (0.001f, juce::Decibels::decibelsToGain (p.ceilingDb));
            for (int c = 0; c < ch; ++c)
            {
                auto* data = buffer.getWritePointer (c);
                for (int i = 0; i < n; ++i)
                    data[i] = juce::jlimit (-ceilingLinear, ceilingLinear, data[i]);
            }
        }

        float wetPeak = 0.0f;
        for (int c = 0; c < ch; ++c)
            wetPeak = juce::jmax (wetPeak, buffer.getMagnitude (c, 0, n));

        const auto delta = p.delta != 0;
        for (int i = 0; i < n; ++i)
        {
            const auto mix = mixSmoothed.getNextValue();
            const auto outGain = outputGain.getNextValue();

            for (int c = 0; c < ch; ++c)
            {
                const auto dry = dryBuffer.getSample (c, i);
                const auto wet = buffer.getSample (c, i);

                dryDelay.pushSample (c, dry);
                const auto alignedDry = dryDelay.popSample (c);

                const auto mixed = delta ? (wet - alignedDry)
                                         : alignedDry + (wet - alignedDry) * mix;
                // DELTA is a monitor of the processing itself, so output gain
                // must not mask how much clipping is happening.
                buffer.setSample (c, i, delta ? mixed : mixed * outGain);
            }
        }

        lufs.process (buffer, n);

        float outPeak = 0.0f;
        float outPeakL = 0.0f;
        float outPeakR = 0.0f;
        double outSumSq = 0.0;

        for (int c = 0; c < ch; ++c)
        {
            const auto peak = buffer.getMagnitude (c, 0, n);
            outPeak = juce::jmax (outPeak, peak);
            if (c == 0) outPeakL = peak;
            if (c == 1) outPeakR = peak;

            auto* data = buffer.getReadPointer (c);
            for (int i = 0; i < n; ++i)
                outSumSq += (double) data[i] * data[i];
        }

        if (ch == 1)
            outPeakR = outPeakL;

        inputPeaks[0].store (inPeakL);
        inputPeaks[1].store (inPeakR);
        outputPeaks[0].store (outPeakL);
        outputPeaks[1].store (outPeakR);
        inputPeak.store (inPeak);
        outputPeak.store (outPeak);
        inputRms.store ((float) std::sqrt (inSumSq / (double) juce::jmax (1, n * ch)));
        outputRms.store ((float) std::sqrt (outSumSq / (double) juce::jmax (1, n * ch)));

        // Approximate true peak with 4x Catmull-Rom interpolation.
        float truePeak = outPeak;
        if (n >= 4)
        {
            for (int c = 0; c < ch; ++c)
            {
                auto* data = buffer.getReadPointer (c);
                for (int i = 0; i < n; ++i)
                {
                    const auto y0 = data[juce::jmax (0, i - 1)];
                    const auto y1 = data[i];
                    const auto y2 = data[juce::jmin (n - 1, i + 1)];
                    const auto y3 = data[juce::jmin (n - 1, i + 2)];

                    for (float t : { 0.25f, 0.5f, 0.75f })
                        truePeak = juce::jmax (truePeak, std::abs (catmullRom (y0, y1, y2, y3, t)));
                }
            }
        }
        outputTruePeak.store (truePeak);
        const auto gr = drive > 1.0e-6f && wetPeak > 1.0e-6f
            ? juce::jmax (0.0f, 20.0f * std::log10 (drive / wetPeak))
            : 0.0f;
        gainReduction.store (juce::jlimit (0.0f, 48.0f, gr));
    }

    float getInputPeak() const noexcept { return inputPeak.load(); }
    float getOutputPeak() const noexcept { return outputPeak.load(); }
    std::array<float, 2> getInputPeaks() const noexcept
    {
        return { inputPeaks[0].load(), inputPeaks[1].load() };
    }
    std::array<float, 2> getOutputPeaks() const noexcept
    {
        return { outputPeaks[0].load(), outputPeaks[1].load() };
    }
    float getGainReduction() const noexcept { return gainReduction.load(); }
    float getInputRms() const noexcept { return inputRms.load(); }
    float getOutputRms() const noexcept { return outputRms.load(); }
    float getTruePeak() const noexcept { return outputTruePeak.load(); }
    float getBandGainReduction (int band) const noexcept
    {
        return juce::isPositiveAndBelow (band, maxBands)
            ? bandGainReduction[(size_t) band].load() : 0.0f;
    }
    float getBandPeak (int band) const noexcept
    {
        return juce::isPositiveAndBelow (band, maxBands)
            ? bandPeaks[(size_t) band].load() : 0.0f;
    }
    float getIntegratedLufs() const noexcept { return lufs.getIntegrated(); }
    float getShortTermLufs() const noexcept { return lufs.getShortTerm(); }
    int getLatencySamples() const noexcept { return lastLatency; }

private:
    void processOversampled (juce::dsp::AudioBlock<float>& block, const ClipParameters& p, int osIndex)
    {
        const auto channels = (int) block.getNumChannels();
        const auto n = (int) block.getNumSamples();
        const auto threshold = juce::jmax (0.001f, juce::Decibels::decibelsToGain (p.ceilingDb - 0.6f));
        const auto width = juce::jlimit (0.0f, 2.0f, p.stereo * 0.01f);
        const auto midSide = p.midSide != 0 && channels >= 2;

        // Stereo width is applied before clipping, so the ceiling guarantee
        // holds even at 200% width. M/S mode clips mid and side separately.
        if (channels >= 2)
        {
            if (midSide)
            {
                for (int i = 0; i < n; ++i)
                {
                    const auto l = block.getSample (0, (size_t) i);
                    const auto r = block.getSample (1, (size_t) i);
                    block.setSample (0, (size_t) i, 0.5f * (l + r));
                    block.setSample (1, (size_t) i, 0.5f * (l - r) * width);
                }
            }
            else if (std::abs (width - 1.0f) > 0.001f)
            {
                for (int i = 0; i < n; ++i)
                {
                    const auto l = block.getSample (0, (size_t) i);
                    const auto r = block.getSample (1, (size_t) i);
                    const auto mid = 0.5f * (l + r);
                    const auto side = 0.5f * (l - r) * width;
                    block.setSample (0, (size_t) i, mid + side);
                    block.setSample (1, (size_t) i, mid - side);
                }
            }
        }

        if (p.multiband != 0)
        {
            auto& splitter = splitters[(size_t) juce::jlimit (0, maxOversamplingIndex, osIndex)];
            splitter.setCutoffs (p.crossover1, p.crossover2, p.crossover3);
            splitter.split (block, bandBuffers, n);

            block.clear();

            for (int band = 0; band < maxBands; ++band)
            {
                if (p.bandMute[(size_t) band] != 0)
                    continue;

                if (p.bandSolo != 0 && p.bandSolo != band + 1)
                    continue;

                juce::dsp::AudioBlock<float> bandBlock (
                    bandBuffers[(size_t) band].getArrayOfWritePointers(),
                    (size_t) channels, 0, (size_t) n);

                float bandInPeak = 0.0f;
                for (int c = 0; c < channels; ++c)
                {
                    auto* src = bandBlock.getChannelPointer ((size_t) c);
                    for (int i = 0; i < n; ++i)
                        bandInPeak = juce::jmax (bandInPeak, std::abs (src[i]));
                }

                // The band fader is a pre-clip threshold offset, not makeup
                // gain: negative clips this band harder, positive leaves it cleaner.
                const auto bandCeilingDb = p.ceilingDb - 0.6f
                    + juce::jlimit (-12.0f, 6.0f, p.bandGains[(size_t) band]);
                const auto bandThreshold = juce::jmax (0.001f,
                    juce::Decibels::decibelsToGain (bandCeilingDb));

                clipBlock (bandBlock,
                           (ClipMode) juce::jlimit (0, numClipModes - 1, p.bandModes[(size_t) band]),
                           p.shape,
                           bandThreshold,
                           1.0f);

                float bandOutPeak = 0.0f;
                for (int c = 0; c < channels; ++c)
                {
                    auto* src = bandBlock.getChannelPointer ((size_t) c);
                    for (int i = 0; i < n; ++i)
                        bandOutPeak = juce::jmax (bandOutPeak, std::abs (src[i]));
                }

                const auto bandGr = bandInPeak > 1.0e-6f && bandOutPeak > 1.0e-6f
                    ? juce::jmax (0.0f, 20.0f * std::log10 (bandInPeak / bandOutPeak))
                    : 0.0f;
                bandGainReduction[(size_t) band].store (juce::jlimit (0.0f, 36.0f, bandGr));
                bandPeaks[(size_t) band].store (bandOutPeak);

                for (int c = 0; c < channels; ++c)
                {
                    auto* dst = block.getChannelPointer ((size_t) c);
                    auto* src = bandBlock.getChannelPointer ((size_t) c);
                    for (int i = 0; i < n; ++i)
                        dst[i] += src[i];
                }
            }
        }
        else
        {
            clipBlock (block, (ClipMode) juce::jlimit (0, numClipModes - 1, p.mode),
                       p.shape, threshold, 1.0f);
        }

        // Decode mid/side back to left/right.
        if (midSide)
        {
            for (int i = 0; i < n; ++i)
            {
                const auto mid = block.getSample (0, (size_t) i);
                const auto side = block.getSample (1, (size_t) i);
                block.setSample (0, (size_t) i, mid + side);
                block.setSample (1, (size_t) i, mid - side);
            }
        }

        // Remove DC generated by asymmetric curves, then hard-guarantee the
        // ceiling. Running both stages oversampled keeps the clamp from
        // aliasing back into the audible band.
        const auto factor = 1 << juce::jlimit (0, maxOversamplingIndex, osIndex);

        if (osIndex != outputDcIndex)
        {
            outputDcIndex = osIndex;
            for (auto& d : outputDcBlockers)
                d.prepare (sampleRate * (double) factor);
        }

        const auto globalMode = (ClipMode) juce::jlimit (0, numClipModes - 1, (int) p.mode);
        bool anyClipping = globalMode != ClipMode::transparent;
        if (p.multiband != 0 && ! anyClipping)
        {
            for (int band = 0; band < maxBands; ++band)
                if ((ClipMode) juce::jlimit (0, numClipModes - 1, p.bandModes[(size_t) band])
                    != ClipMode::transparent)
                    anyClipping = true;
        }

        for (int c = 0; c < channels; ++c)
        {
            auto* data = block.getChannelPointer ((size_t) c);
            auto& dc = outputDcBlockers[(size_t) c];
            for (int i = 0; i < n; ++i)
            {
                const float v = dc.process (data[i]);
                data[i] = anyClipping ? juce::jlimit (-threshold, threshold, v) : v;
            }
        }
    }

    static void clipBlock (juce::dsp::AudioBlock<float>& block,
                           ClipMode mode,
                           float shape,
                           float threshold,
                           float bandGain)
    {
        const auto channels = (int) block.getNumChannels();
        const auto n = (int) block.getNumSamples();
        const auto shapeAmount = juce::jlimit (0.0f, 1.0f, shape * 0.01f);
        const auto scale = threshold * bandGain;
        const bool transparent = mode == ClipMode::transparent;

        for (int c = 0; c < channels; ++c)
        {
            auto* data = block.getChannelPointer ((size_t) c);
            for (int i = 0; i < n; ++i)
            {
                // TRANSPARENT applies gain but no curve and no clipping at all.
                data[i] = transparent ? data[i] * bandGain
                                      : clipSample (data[i] / threshold, mode, shapeAmount) * scale;
            }
        }
    }

    double sampleRate = 48000.0;
    int maximumBlockSize = 512;
    int numChannels = 2;
    int lastLatency = -1;

    std::array<std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, numOversamplingChoices>, 2> oversamplers;
    std::array<FourBandSplitter, numOversamplingChoices> splitters;
    std::array<juce::AudioBuffer<float>, maxBands> bandBuffers;
    juce::AudioBuffer<float> dryBuffer;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 8192 };
    std::array<DcBlocker, 2> dcBlockers;
    std::array<DcBlocker, 2> outputDcBlockers;
    int outputDcIndex = -1;
    LufsMeter lufs;

    juce::SmoothedValue<float> inputGain, outputGain, mixSmoothed;
    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> drivePeak { 0.0f };   // post INPUT gain, pre clipping — reference for GR
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<float> inputRms { 0.0f };
    std::atomic<float> outputRms { 0.0f };
    std::atomic<float> outputTruePeak { 0.0f };
    std::array<std::atomic<float>, maxBands> bandGainReduction { };
    std::array<std::atomic<float>, maxBands> bandPeaks { };
    std::array<std::atomic<float>, 2> inputPeaks { };
    std::array<std::atomic<float>, 2> outputPeaks { };
    std::atomic<float> gainReduction { 0.0f };
};

} // namespace sonolumi
