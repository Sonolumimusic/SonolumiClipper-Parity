// Sonolumi Audio - offline material probe.
// Synthesises representative programme material, renders it through the
// production ClipperEngine and prints measured quality metrics.
#include "DSP.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

using namespace sonolumi;

struct Row { std::string material, peakIn, peakOut, over, rmsIn, rmsOut, crestIn, crestOut, clipPct, hf; };
static std::vector<Row> rows;

static double db (double x) { return 20.0 * std::log10 (std::max (1.0e-12, x)); }

static void probe (const char* name, const std::vector<float>& src, bool multiband)
{
    constexpr double sr = 48000.0;
    constexpr int block = 256;
    ClipParameters p;
    p.inputDb = 9.0f; p.ceilingDb = -1.0f; p.mode = 3; p.oversampling = 2;
    p.shape = 100.0f; p.multiband = multiband ? 1 : 0;

    ClipperEngine engine;
    engine.prepare (sr, block, 1); engine.reset();
    juce::AudioBuffer<float> buf (1, block);
    std::vector<float> out (src.size());
    int warm = (int) (sr * 0.25 / block);
    buf.clear();
    for (int i = 0; i < warm; ++i) engine.process (buf, p);
    for (size_t s = 0; s < src.size(); s += block)
    {
        const int n = (int) std::min ((size_t) block, src.size() - s);
        buf.clear();
        for (int i = 0; i < n; ++i) buf.setSample (0, i, src[s + i]);
        engine.process (buf, p);
        for (int i = 0; i < n; ++i) out[s + i] = buf.getSample (0, i);
    }

    auto metrics = [] (const std::vector<float>& v)
    {
        double peak = 0, sum = 0, hfSum = 0, lp = 0;
        int clipped = 0;
        const double ceiling = std::pow (10.0, -1.0 / 20.0);
        for (float x : v)
        {
            peak = std::max (peak, (double) std::abs (x));
            sum += (double) x * x;
            lp += 0.05 * ((double) x - lp);
            hfSum += ((double) x - lp) * ((double) x - lp);
            if (std::abs (x) > ceiling * 0.995) ++clipped;
        }
        const double rms = std::sqrt (sum / v.size());
        return std::make_tuple (peak, rms, hfSum / v.size(), 100.0 * clipped / v.size());
    };
    auto [pi, ri, hi, ci] = metrics (src);
    auto [po, ro, ho, co] = metrics (out);
    char b[8][48];
    std::snprintf (b[0], 48, "%.2f", db (pi)); std::snprintf (b[1], 48, "%.2f", db (po));
    std::snprintf (b[2], 48, "%+.2f", db (po) + 1.0);
    std::snprintf (b[3], 48, "%.2f", db (ri)); std::snprintf (b[4], 48, "%.2f", db (ro));
    std::snprintf (b[5], 48, "%.1f", db (pi) - db (ri));
    std::snprintf (b[6], 48, "%.1f", db (po) - db (ro));
    std::snprintf (b[7], 48, "%.1f", co);
    char hfs[48]; std::snprintf (hfs, 48, "%+.1f", db (std::sqrt (ho)) - db (std::sqrt (hi)));
    rows.push_back ({ name, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], hfs });
    std::printf ("%-16s in %7s out %7s over %6s rms %7s->%7s crest %4s->%4s clip %5s%% HF %6s dB\n",
                 name, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], hfs);
}

int main()
{
    constexpr int sr = 48000, N = sr * 3;
    std::vector<float> v (N);
    unsigned seed = 12345;
    auto rnd = [&] () { seed = seed * 1664525u + 1013904223u; return ((seed >> 8) / 16777216.0f) * 2.0f - 1.0f; };

    // Kick / 808: decaying sine with pitch drop
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double env = std::exp (-t * 4.0); double f = 55 + 90 * std::exp (-t * 12); v[i] = (float) (1.1 * env * std::sin (6.28318 * f * t)); }
    probe ("Kick / 808", v, true);

    // Snare: noise burst + body tone
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double env = std::exp (-t * 9.0); v[i] = (float) (0.85 * env * (0.7 * rnd() + 0.3 * std::sin (6.28318 * 185 * t))); }
    probe ("Snare", v, true);

    // Vocal: harmonic stack with slow formant-ish envelope
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double env = 0.6 + 0.4 * std::sin (6.28318 * 3.2 * t); double s = 0; for (int h = 1; h <= 6; ++h) s += std::sin (6.28318 * 150 * h * t) / h; v[i] = (float) (0.55 * env * s); }
    probe ("Vocal", v, true);

    // Speech: modulated noise + low tone
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double env = std::abs (std::sin (6.28318 * 2.6 * t)) * (0.6 + 0.4 * std::sin (6.28318 * 17 * t)); v[i] = (float) (1.0 * env * (0.5 * rnd() + 0.5 * std::sin (6.28318 * 120 * t))); }
    probe ("Speech", v, true);

    // Guitar amp: asymmetric saw-ish overdrive source
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double ph = t * 220 - std::floor (t * 220); double s = 2 * ph - 1; v[i] = (float) (0.95 * s * (0.7 + 0.3 * std::sin (6.28318 * 0.7 * t))); }
    probe ("Guitar amp", v, true);

    // Cymbal / air: bright noise with slow decay
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double env = std::exp (-t * 1.6); v[i] = (float) (0.75 * env * rnd()); }
    probe ("Cymbal / air", v, true);

    // Full mix: pink-ish noise + bass + transient hits
    for (int i = 0; i < N; ++i) { double t = i / (double) sr; double hit = std::exp (-std::fmod (t, 0.5) * 18.0); v[i] = (float) (0.45 * rnd() + 0.5 * std::sin (6.28318 * 80 * t) + 0.35 * hit * rnd()); }
    probe ("Full mix", v, true);

    std::printf ("\nMATRIX_CSV\n");
    std::printf ("Material;PeakIn;PeakOut;Over;RmsIn;RmsOut;CrestIn;CrestOut;ClipPct;HFchange\n");
    for (auto& r : rows)
        std::printf ("%s;%s;%s;%s;%s;%s;%s;%s;%s;%s\n", r.material.c_str(), r.peakIn.c_str(), r.peakOut.c_str(), r.over.c_str(), r.rmsIn.c_str(), r.rmsOut.c_str(), r.crestIn.c_str(), r.crestOut.c_str(), r.clipPct.c_str(), r.hf.c_str());
    return 0;
}
