// Sonolumi Clipper — offline DSP quality probe.
// Renders synthetic signals through the production ClipperEngine and prints
// measurable results (ceiling compliance, aliasing, bypass accuracy, M/S,
// latency, CPU cost). Not part of the shipping plugin.

#include "DSP.h"

#include <juce_dsp/juce_dsp.h>
#include <cstdio>
#include <functional>
#include <vector>

using namespace sonolumi;

namespace
{
constexpr double sr = 48000.0;
constexpr int blockSize = 256;

struct Result
{
    juce::String name;
    juce::String value;
    juce::String verdict;
};

std::vector<Result> results;

void report (const juce::String& name, const juce::String& value, const juce::String& verdict = {})
{
    results.push_back ({ name, value, verdict });
    std::printf ("%-42s %-28s %s\n", name.toRawUTF8(), value.toRawUTF8(), verdict.toRawUTF8());
}

struct Render
{
    juce::AudioBuffer<float> out;
    int latency = 0;
};

// Generates `seconds` of audio with the supplied fill callback (called per block,
// with the absolute sample index), processes it, and returns the wet output.
Render render (const ClipParameters& p, double seconds, int channels,
               const std::function<void (juce::AudioBuffer<float>&, int)>& fill)
{
    ClipperEngine engine;
    engine.prepare (sr, blockSize, channels);
    engine.reset();

    // Let every smoother settle before the measured region.
    {
        juce::AudioBuffer<float> warm (channels, blockSize);
        warm.clear();
        for (int i = 0; i < (int) (sr * 0.25 / blockSize); ++i)
            engine.process (warm, p);
    }

    const int total = (int) (seconds * sr);
    Render r;
    r.out.setSize (channels, total);
    r.out.clear();

    juce::AudioBuffer<float> block (channels, blockSize);

    for (int pos = 0; pos < total; pos += blockSize)
    {
        const int n = juce::jmin (blockSize, total - pos);
        block.setSize (channels, n, false, true, true);
        block.clear();
        fill (block, pos);
        engine.process (block, p);

        for (int c = 0; c < channels; ++c)
            r.out.copyFrom (c, pos, block, c, 0, n);
    }

    r.latency = engine.getLatencySamples();
    return r;
}

float rms (const juce::AudioBuffer<float>& b, int start, int length)
{
    double sum = 0.0;
    int count = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = start; i < start + length; ++i)
        {
            const auto v = b.getSample (c, i);
            sum += (double) v * v;
            ++count;
        }
    return count > 0 ? (float) std::sqrt (sum / count) : 0.0f;
}

float peak (const juce::AudioBuffer<float>& b, int start, int length)
{
    float m = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        m = juce::jmax (m, b.getMagnitude (c, start, length));
    return m;
}

juce::String dbStr (float linear)
{
    return juce::String (juce::Decibels::gainToDecibels (linear, -160.0f), 2) + " dB";
}

struct Spectrum
{
    std::vector<float> magnitudeDb; // per bin, 0..nyquist
    double binHz = 0.0;
};

Spectrum analyse (const juce::AudioBuffer<float>& b, int offset)
{
    constexpr int order = 16;
    constexpr int size = 1 << order;

    juce::dsp::FFT fft (order);
    std::vector<float> data ((size_t) size * 2, 0.0f);

    for (int i = 0; i < size; ++i)
    {
        const auto w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi
                                               * (float) i / (float) (size - 1));
        data[(size_t) i] = b.getSample (0, offset + i) * w;
    }

    fft.performFrequencyOnlyForwardTransform (data.data());

    Spectrum s;
    s.binHz = sr / (double) size;
    s.magnitudeDb.resize ((size_t) size / 2);
    const auto norm = 2.0f / (float) size;
    for (size_t i = 0; i < s.magnitudeDb.size(); ++i)
        s.magnitudeDb[i] = juce::Decibels::gainToDecibels (data[i] * norm, -200.0f);
    return s;
}

int peakBin (const Spectrum& s)
{
    int best = 1;
    for (int i = 1; i < (int) s.magnitudeDb.size(); ++i)
        if (s.magnitudeDb[(size_t) i] > s.magnitudeDb[(size_t) best])
            best = i;
    return best;
}

// Energy above `fromHz` that does not sit on a harmonic of the fundamental.
float aliasLevelDb (const Spectrum& s, double fundamentalHz)
{
    const auto fundamental = s.magnitudeDb[(size_t) peakBin (s)];
    const int fromBin = (int) std::ceil (20000.0 / s.binHz);
    const int toBin = (int) s.magnitudeDb.size() - 2;

    double energy = 0.0;
    for (int i = fromBin; i <= toBin; ++i)
    {
        const auto f = (double) i * s.binHz;
        const auto harmonic = std::round (f / fundamentalHz);
        const auto distance = std::abs (f - harmonic * fundamentalHz);

        if (harmonic >= 1.0 && distance < 4.0 * s.binHz)
            continue; // legitimate harmonic of the test tone

        energy += std::pow (10.0, (double) s.magnitudeDb[(size_t) i] / 10.0);
    }

    const auto aliasDb = 10.0 * std::log10 (juce::jmax (1.0e-30, energy));
    return (float) aliasDb - fundamental;
}

ClipParameters baseParams()
{
    ClipParameters p;
    p.inputDb = 0.0f;
    p.ceilingDb = -1.0f;
    p.outputDb = 0.0f;
    p.mix = 100.0f;
    p.shape = 100.0f;
    p.stereo = 100.0f;
    p.mode = (int) ClipMode::smooth;
    p.oversampling = 2; // 4x
    return p;
}

void sine (juce::AudioBuffer<float>& b, int pos, double freq, float amp, int channels)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const auto v = amp * (float) std::sin (juce::MathConstants<double>::twoPi * freq
                                               * (double) (pos + i) / sr);
        for (int c = 0; c < channels; ++c)
            b.setSample (c, i, v);
    }
}

void testCeiling()
{
    // Skip TRANSPARENT (index 0): by design it does not limit the ceiling.
    const std::array<int, 10> modes { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    float worst = -1000.0f;
    int worstMode = 0;

    for (auto mode : modes)
    {
        auto p = baseParams();
        p.mode = mode;
        p.inputDb = 12.0f;
        p.ceilingDb = -1.0f;

        const auto r = render (p, 1.0, 2, [&] (juce::AudioBuffer<float>& b, int pos)
        {
            sine (b, pos, 997.0, 0.95f, 2);
        });

        const auto pk = peak (r.out, (int) (sr * 0.5), (int) (sr * 0.4));
        const auto over = juce::Decibels::gainToDecibels (pk) - p.ceilingDb;
        std::printf ("    %-14s overshoot %+.2f dB\n", getClipModeName (mode).toRawUTF8(), over);
        if (over > worst) { worst = over; worstMode = mode; }
    }

    report ("Ceiling overshoot (all 10 modes, +12 dB)",
            juce::String (worst, 3) + " dB (worst: " + getClipModeName (worstMode) + ")",
            worst <= 0.10f ? "PASS" : "CHECK");
}

void testAliasing()
{
    struct Case { int os; const char* label; };
    const Case cases[] { { 0, "1x" }, { 2, "4x" }, { 5, "32x" } };

    for (auto c : cases)
    {
        auto p = baseParams();
        p.mode = (int) ClipMode::hard;
        p.inputDb = 12.0f;
        p.ceilingDb = -1.0f;
        p.oversampling = c.os;

        const auto r = render (p, 3.0, 1, [&] (juce::AudioBuffer<float>& b, int pos)
        {
            sine (b, pos, 997.0, 0.95f, 1);
        });

        const auto spec = analyse (r.out, (int) (sr * 0.5));
        const auto alias = aliasLevelDb (spec, 997.0);
        report (juce::String ("Aliasing >20 kHz, hard clip, ") + c.label,
                juce::String (alias, 1) + " dBc",
                alias < -60.0f ? "CLEAN" : (alias < -40.0f ? "OK" : "HIGH"));
    }
}

void testBypass()
{
    auto p = baseParams();
    p.mix = 0.0f;
    p.oversampling = 5;
    p.inputDb = 0.0f;
    p.outputDb = 0.0f;

    const auto r = render (p, 1.0, 2, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        sine (b, pos, 440.0, 0.5f, 2);
    });

    // Compare against the analytically delayed input.
    double worst = 0.0;
    const int latency = r.latency;
    for (int i = latency + 1000; i < r.out.getNumSamples() - 10; ++i)
    {
        const auto expected = 0.5 * std::sin (juce::MathConstants<double>::twoPi * 440.0
                                              * (double) (i - latency) / sr);
        worst = juce::jmax (worst, std::abs ((double) r.out.getSample (0, i) - expected));
    }

    report ("Bypass (mix 0%) error vs delayed input",
            juce::String (20.0 * std::log10 (juce::jmax (1.0e-12, worst)), 1) + " dBFS",
            worst < 1.0e-5 ? "BIT-CLEAN" : "CHECK");
}

void testLatency()
{
    auto p = baseParams();
    p.mix = 100.0f;
    p.inputDb = 0.0f;
    p.outputDb = 0.0f;
    p.ceilingDb = 0.0f;
    p.oversampling = 2;

    // Silence, then a single impulse, then silence.
    const auto r = render (p, 0.5, 1, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        if (pos <= 12000 && pos + b.getNumSamples() > 12000)
            b.setSample (0, 12000 - pos, 0.25f);
    });

    int peakIndex = 0;
    float best = 0.0f;
    for (int i = 11000; i < 16000; ++i)
    {
        const auto v = std::abs (r.out.getSample (0, i));
        if (v > best) { best = v; peakIndex = i; }
    }

    report ("Reported vs measured latency (4x)",
            juce::String (r.latency) + " / " + juce::String (peakIndex - 12000) + " samples",
            r.latency == peakIndex - 12000 ? "MATCH" : "CHECK");
}

void testMidSide()
{
    auto mono = baseParams();
    mono.stereo = 0.0f;
    mono.shape = 0.0f;
    mono.mode = (int) ClipMode::hard;

    const auto r = render (mono, 0.5, 2, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto l = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 300.0
                                                    * (double) (pos + i) / sr);
            const auto rr = 0.35f * (float) std::sin (juce::MathConstants<double>::twoPi * 1700.0
                                                      * (double) (pos + i) / sr);
            b.setSample (0, i, l);
            b.setSample (1, i, rr);
        }
    });

    double diff = 0.0;
    const int start = (int) (sr * 0.2);
    for (int i = start; i < r.out.getNumSamples(); ++i)
        diff = juce::jmax (diff, std::abs ((double) r.out.getSample (0, i) - r.out.getSample (1, i)));

    report ("Stereo width 0%: L-R residual",
            juce::String (20.0 * std::log10 (juce::jmax (1.0e-12, diff)), 1) + " dBFS",
            diff < 1.0e-4 ? "MONO" : "CHECK");

    auto wide = baseParams();
    wide.stereo = 200.0f;
    wide.shape = 0.0f;
    wide.mode = (int) ClipMode::hard;
    const auto r2 = render (wide, 0.5, 2, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto l = 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 300.0
                                                    * (double) (pos + i) / sr);
            const auto rr = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 1700.0
                                                      * (double) (pos + i) / sr);
            b.setSample (0, i, l);
            b.setSample (1, i, rr);
        }
    });

    auto neutral = baseParams();
    neutral.stereo = 100.0f;
    neutral.shape = 0.0f;
    neutral.mode = (int) ClipMode::hard;
    const auto rn = render (neutral, 0.5, 2, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto l = 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 300.0
                                                    * (double) (pos + i) / sr);
            const auto rr = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 1700.0
                                                      * (double) (pos + i) / sr);
            b.setSample (0, i, l);
            b.setSample (1, i, rr);
        }
    });

    auto sideRms = [&] (const juce::AudioBuffer<float>& b)
    {
        double sum = 0.0;
        int n = 0;
        for (int i = start; i < b.getNumSamples(); ++i)
        {
            const auto s = 0.5 * ((double) b.getSample (0, i) - b.getSample (1, i));
            sum += s * s;
            ++n;
        }
        return std::sqrt (sum / juce::jmax (1, n));
    };

    const auto ratio = 20.0 * std::log10 (juce::jmax (1.0e-12, sideRms (r2.out) / sideRms (rn.out)));
    report ("Stereo width 200% vs 100% side gain", juce::String (ratio, 2) + " dB",
            std::abs (ratio - 6.02) < 0.4 ? "PASS" : "CHECK");
}

void testDc()
{
    auto p = baseParams();
    p.mode = (int) ClipMode::guitarAmp;
    p.inputDb = 10.0f;
    p.ceilingDb = -2.0f;

    const auto r = render (p, 1.5, 1, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        sine (b, pos, 220.0, 0.9f, 1);
    });

    double dc = 0.0;
    const int start = (int) (sr * 0.8);
    for (int i = start; i < r.out.getNumSamples(); ++i)
        dc += r.out.getSample (0, i);
    dc /= (double) (r.out.getNumSamples() - start);

    report ("Residual DC (asymmetric guitar-amp)", juce::String (20.0 * std::log10 (juce::jmax (1.0e-12, std::abs (dc))), 1) + " dBFS",
            std::abs (dc) < 1.0e-4 ? "CLEAN" : "CHECK");
}

void testCpu()
{
    for (int osIndex : { 2, 5 })
    {
        auto p = baseParams();
        p.oversampling = osIndex;
        p.inputDb = 6.0f;

        ClipperEngine engine;
        engine.prepare (sr, blockSize, 2);
        engine.reset();

        juce::AudioBuffer<float> b (2, blockSize);
        b.clear();
        for (int i = 0; i < blockSize; ++i)
            b.setSample (0, i, 0.3f * std::sin ((float) i * 0.1f));

        const int blocks = (int) (sr * 5.0 / blockSize);

        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < blocks; ++i)
            engine.process (b, p);
        const auto elapsed = juce::Time::getMillisecondCounterHiRes() - t0;

        const auto factor = (elapsed / 1000.0) / 5.0;
        report (juce::String ("CPU, stereo @48 kHz, ") + (osIndex == 5 ? "32x" : "4x"),
                juce::String (factor * 100.0, 1) + " % of one core",
                factor < 0.25 ? "LIGHT" : (factor < 0.6 ? "OK" : "HEAVY"));
    }
}

void testMultiband()
{
    auto p = baseParams();
    p.multiband = 1;
    p.inputDb = 10.0f;
    p.bandModes = { (int) ClipMode::hard, (int) ClipMode::smooth, (int) ClipMode::tube, (int) ClipMode::crisp };

    const auto r = render (p, 1.0, 2, [&] (juce::AudioBuffer<float>& b, int pos)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto t = (double) (pos + i) / sr;
            const auto v = 0.5f * (float) (std::sin (juce::MathConstants<double>::twoPi * 80.0 * t)
                                          + std::sin (juce::MathConstants<double>::twoPi * 1200.0 * t)
                                          + std::sin (juce::MathConstants<double>::twoPi * 9000.0 * t));
            b.setSample (0, i, v);
            b.setSample (1, i, v);
        }
    });

    const auto pk = peak (r.out, (int) (sr * 0.4), (int) (sr * 0.4));
    report ("4-band split + recombine peak", dbStr (pk),
            pk <= juce::Decibels::decibelsToGain (-1.0f) + 0.01f ? "PASS" : "CHECK");
}
} // namespace

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("\nSonolumi Clipper — offline quality probe\n");
    std::printf ("=========================================\n\n");

    std::printf ("[stage] ceiling\n");   testCeiling();
    std::printf ("[stage] aliasing\n");  testAliasing();
    std::printf ("[stage] bypass\n");    testBypass();
    std::printf ("[stage] latency\n");   testLatency();
    std::printf ("[stage] mid/side\n");  testMidSide();
    std::printf ("[stage] dc\n");        testDc();
    std::printf ("[stage] multiband\n"); testMultiband();
    std::printf ("[stage] cpu\n");       testCpu();

    std::printf ("\nDone.\n");

    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile ("quality-report.txt"));
    juce::String text ("Sonolumi Clipper quality probe\n\n");
    for (auto& r : results)
        text << r.name << " = " << r.value << "  [" << r.verdict << "]\n";
    out.replaceWithText (text);

    return 0;
}
