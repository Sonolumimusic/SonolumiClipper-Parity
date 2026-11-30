// Sonolumi Audio - full functional/benchmark probe.
// Renders representative material through the production engine and through
// neutral mathematical reference processors (no third-party products), then
// prints measurable quality metrics for the manual's comparison table.
#include "DSP.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace sonolumi;

namespace
{
constexpr double sr = 96000.0;
constexpr int N = 16384;
constexpr int block = 256;

struct Metrics { double peak, rms, crest, aliasPct, hardPct; };
struct Row { std::string material, algo, peak, rms, crest, aliasPct, hardPct; };
std::vector<Row> rows;

double db (double x) { return 20.0 * std::log10 (std::max (1.0e-12, x)); }

Metrics measure (const std::vector<float>& v)
{
    const double ceiling = std::pow (10.0, -1.0 / 20.0);
    double peak = 0, sum = 0, clipped = 0;
    for (float x : v) { peak = std::max (peak, (double) std::abs (x)); sum += x * x; if (std::abs (x) > ceiling * 0.995) ++clipped; }
    const double rms = std::sqrt (sum / v.size());

    juce::dsp::FFT fft (14);
    std::vector<float> fftData (N * 2, 0.0f);
    juce::dsp::WindowingFunction<float> win (N, juce::dsp::WindowingFunction<float>::hann, false);
    const int offset = 0;
    for (int i = 0; i < N; ++i) fftData[offset + i] = v[(size_t) i];
    win.multiplyWithWindowingTable (fftData.data() + offset, N);
    fft.performFrequencyOnlyForwardTransform (fftData.data() + offset);
    double total = 0, high = 0;
    const double binHz = sr / N;
    for (int i = 1; i < N / 2; ++i)
    {
        const double e = (double) fftData[offset + i] * fftData[offset + i];
        total += e;
        if (i * binHz > 18000.0) high += e;
    }
    return { peak, rms, peak / std::max (1.0e-12, rms), total > 0 ? 100.0 * high / total : 0.0, 100.0 * clipped / v.size() };
}

void emit (const char* material, const char* algo, const std::vector<float>& v)
{
    const auto m = measure (v);
    char p[32], r[32], c[32], a[32], h[32];
    std::snprintf (p, 32, "%.2f", db (m.peak)); std::snprintf (r, 32, "%.2f", db (m.rms));
    std::snprintf (c, 32, "%.1f", m.crest); std::snprintf (a, 32, "%.3f", m.aliasPct);
    std::snprintf (h, 32, "%.1f", m.hardPct);
    rows.push_back ({ material, algo, p, r, c, a, h });
    std::printf ("%-12s %-24s peak %7s  rms %7s  crest %5s  >18k %7s%%  clip %5s%%\n", material, algo, p, r, c, a, h);
}

std::vector<float> ours (const std::vector<float>& src)
{
    ClipParameters p;
    p.inputDb = 9.0f; p.ceilingDb = -1.0f; p.outputDb = 0.0f; p.mix = 100.0f;
    p.shape = 100.0f; p.stereo = 100.0f; p.mode = 1; p.oversampling = 2;
    p.phase = 0; p.multiband = 1; p.midSide = 0; p.delta = 0; p.link = 0;
    p.crossover1 = 120.0f; p.crossover2 = 800.0f; p.crossover3 = 5000.0f;
    p.bandModes = { 0, 1, 2, 0 };

    ClipperEngine engine;
    engine.prepare (sr, block, 1); engine.reset();
    juce::AudioBuffer<float> buf (1, block);
    buf.clear();
    for (int i = 0; i < (int) (sr * 0.25 / block); ++i) engine.process (buf, p);
    std::vector<float> out (src.size());
    for (size_t s = 0; s < src.size(); s += block)
    {
        const int n = (int) std::min ((size_t) block, src.size() - s);
        buf.clear();
        for (int i = 0; i < n; ++i) buf.setSample (0, i, src[s + i]);
        engine.process (buf, p);
        for (int i = 0; i < n; ++i) out[s + i] = buf.getSample (0, i);
    }
    return out;
}

std::vector<float> refHard (const std::vector<float>& src, int os)
{
    const double ceil = std::pow (10.0, -1.0 / 20.0);
    const double lin = std::pow (10.0, 9.0 / 20.0);
    std::vector<float> out (src.size());
    for (size_t i = 0; i < src.size(); ++i)
    {
        double v = src[i] * lin;
        if (os == 1) { out[i] = (float) juce::jlimit (-ceil, ceil, v); continue; }
        double acc = 0;
        for (int k = 0; k < os; ++k)
        {
            const double u = (double) k / os;
            const double a = i > 0 ? src[i - 1] * lin : v;
            const double inter = a + (v - a) * u;
            acc += juce::jlimit (-ceil, ceil, inter);
        }
        out[i] = (float) (acc / os);
    }
    return out;
}

std::vector<float> refSoft (const std::vector<float>& src)
{
    const double ceil = std::pow (10.0, -1.0 / 20.0);
    const double lin = std::pow (10.0, 9.0 / 20.0);
    std::vector<float> out (src.size());
    for (size_t i = 0; i < src.size(); ++i)
    {
        const double x = src[i] * lin / ceil;
        out[i] = (float) (ceil * std::tanh (x) / std::tanh (1.0));
    }
    return out;
}
}

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("\nSonolumi Audio - benchmark probe @ %.0f Hz / %d-sample analysis\n\n", sr, N);
    std::vector<float> v (N);
    unsigned seed = 999;
    auto rnd = [&] () { seed = seed * 1664525u + 1013904223u; return ((seed >> 8) / 16777216.0f) * 2.0f - 1.0f; };

    struct Material { const char* name; std::vector<float> data; };
    std::vector<Material> materials;
    auto add = [&] (const char* name, auto fn) { std::vector<float> d (N); for (int i = 0; i < N; ++i) d[i] = (float) fn (i / sr); materials.push_back ({ name, d }); };

    add ("Kick", [&] (double t) { return 1.0 * std::exp (-t * 5.0) * std::sin (6.28318 * (55 + 80 * std::exp (-t * 12)) * t); });
    add ("Vocal", [&] (double t) { double s = 0; for (int h = 1; h <= 6; ++h) s += std::sin (6.28318 * 180 * h * t) / h; return 0.55 * (0.6 + 0.4 * std::sin (6.28318 * 3.0 * t)) * s; });
    add ("Speech", [&] (double t) { return 0.9 * std::abs (std::sin (6.28318 * 2.8 * t)) * (0.5 * rnd() + 0.5 * std::sin (6.28318 * 130 * t)); });
    add ("Guitar", [&] (double t) { double ph = t * 196 - std::floor (t * 196); return 0.9 * (2 * ph - 1); });
    add ("Full mix", [&] (double t) { double hit = std::exp (-std::fmod (t, 0.5) * 18.0); return 0.4 * rnd() + 0.45 * std::sin (6.28318 * 75 * t) + 0.3 * hit * rnd(); });

    for (auto& mat : materials)
    {
        emit (mat.name, "Reference A (ideal clip)", refHard (mat.data, 1));
        emit (mat.name, "Reference B (4x oversampled)", refHard (mat.data, 4));
        emit (mat.name, "Reference C (soft saturation)", refSoft (mat.data));
        emit (mat.name, "SONOLUMI CLIPPER", ours (mat.data));
    }

    // Mute verification: input / output at their minimum (-24 dB) must be silent.
    auto checkMute = [] (const char* label, float inDb, float outDb)
    {
        ClipParameters p; p.inputDb = inDb; p.outputDb = outDb; p.ceilingDb = -1.0f;
        p.mode = 1; p.oversampling = 2; p.multiband = 1; p.shape = 100.0f; p.mix = 100.0f; p.stereo = 100.0f;
        std::printf ("DBGMODE p.mode=%d transparent=%d num=%d\n", p.mode, (int) ClipMode::transparent, numClipModes);
        ClipperEngine e; e.prepare (sr, block, 1); e.reset();
        juce::AudioBuffer<float> b (1, block); b.clear();
        for (int i = 0; i < 32; ++i) e.process (b, p);
        b.clear();
        for (int i = 0; i < 32; ++i) e.process (b, p);
        double peak = 0;
        for (int s = 0; s < N; s += block)
        {
            const int n = (int) std::min ((size_t) block, (size_t) (N - s));
            b.clear();
            for (int i = 0; i < n; ++i) b.setSample (0, i, 0.8f * std::sin (6.28318 * 220.0 * (s + i) / sr));
            e.process (b, p);
            for (int i = 0; i < n; ++i) peak = std::max (peak, (double) std::abs (b.getSample (0, i)));
        }
        std::printf ("MUTE CHECK %-28s peak = %.10f  %s\n", label, peak, peak < 1.0e-6 ? "SILENT" : "AUDIBLE");
    };
    checkMute ("input -24 dB", -24.0f, 0.0f);
    checkMute ("output -24 dB", 0.0f, -24.0f);

    // TRANSPARENT must pass signals above the ceiling without limiting them.
    {
        ClipParameters p; p.inputDb = 0.f; p.outputDb = 0.f; p.ceilingDb = -1.f;
        p.mode = (int) ClipMode::transparent; p.oversampling = 0; p.multiband = 0;
        p.shape = 100.f; p.mix = 100.f; p.stereo = 100.f;
        p.bandModes = { (int) ClipMode::transparent, (int) ClipMode::transparent,
                        (int) ClipMode::transparent, (int) ClipMode::transparent };
        ClipperEngine e; e.prepare (sr, block, 1); e.reset();
        juce::AudioBuffer<float> b (1, block); b.clear();
        for (int i = 0; i < 64; ++i) e.process (b, p);
        float peak = 0.f;
        for (int s = 0; s < N; s += block)
        {
            const int n = (int) std::min ((size_t) block, (size_t) (N - s));
            b.clear();
            for (int i = 0; i < n; ++i)
                b.setSample (0, i, 1.6f * std::sin (6.28318 * 220.0 * (s + i) / sr));
            e.process (b, p);
            for (int i = 0; i < n; ++i)
                if (s + i > 2048) peak = std::max (peak, std::abs (b.getSample (0, i)));
        }
        std::printf ("TRANSPARENT CHECK  peak=%.4f  %s\n", peak,
                     peak > 1.2f ? "UNCLIPPED" : "LIMITED");
    }

    // Gain reduction must respond in real time to clipped peaks.
    {
        ClipParameters p; p.inputDb = 12.f; p.outputDb = 0.f; p.ceilingDb = -1.f;
        p.mode = (int) ClipMode::hard; p.oversampling = 0; p.multiband = 0;
        p.shape = 100.f; p.mix = 100.f; p.stereo = 100.f;
        ClipperEngine e; e.prepare (sr, block, 1); e.reset();
        juce::AudioBuffer<float> b (1, block);
        float gr = 0.f;
        for (int s = 0; s < N; s += block)
        {
            const int n = (int) std::min ((size_t) block, (size_t) (N - s));
            b.clear();
            for (int i = 0; i < n; ++i)
                b.setSample (0, i, 1.6f * std::sin (6.28318 * 220.0 * (s + i) / sr));
            e.process (b, p);
            gr = std::max (gr, e.getGainReduction());
        }
        std::printf ("GR CHECK       global = %.3f dB  %s\n", gr, gr > 0.5f ? "LIVE" : "INACTIVE");
    }

    // Lowering a band's threshold offset must increase that band's clipping.
    {
        auto bandGr = [] (float offsetDb)
        {
            ClipParameters p; p.inputDb = 0.f; p.outputDb = 0.f; p.ceilingDb = -1.f;
            p.mode = (int) ClipMode::hard; p.oversampling = 0; p.multiband = 1;
            p.shape = 100.f; p.mix = 100.f; p.stereo = 100.f;
            p.bandModes = { (int) ClipMode::hard, (int) ClipMode::hard,
                            (int) ClipMode::hard, (int) ClipMode::hard };
            p.bandGains = { offsetDb, offsetDb, offsetDb, offsetDb };
            ClipperEngine e; e.prepare (sr, block, 1); e.reset();
            juce::AudioBuffer<float> b (1, block);
            float gr = 0.f;
            for (int s = 0; s < N; s += block)
            {
                const int n = (int) std::min ((size_t) block, (size_t) (N - s));
                b.clear();
                for (int i = 0; i < n; ++i)
                    b.setSample (0, i, 1.2f * std::sin (6.28318 * 80.0 * (s + i) / sr));
                e.process (b, p);
                gr = std::max (gr, e.getBandGainReduction (0));
            }
            return gr;
        };
        const float neutral = bandGr (0.f);
        const float harder = bandGr (-6.f);
        std::printf ("BAND THRESHOLD neutral=%.3f dB  minus6dB=%.3f dB  %s\n",
                     neutral, harder, harder > neutral + 1.0f ? "CLIPS HARDER" : "NO EFFECT");
    }
    std::printf ("\nMATRIX_CSV\n");
    std::printf ("Material;Processor;Peak(dBFS);RMS(dBFS);Crest;HF>18k(%);Clipped(%)\n");
    for (auto& r : rows)
        std::printf ("%s;%s;%s;%s;%s;%s;%s\n", r.material.c_str(), r.algo.c_str(), r.peak.c_str(), r.rms.c_str(), r.crest.c_str(), r.aliasPct.c_str(), r.hardPct.c_str());
    return 0;
}
