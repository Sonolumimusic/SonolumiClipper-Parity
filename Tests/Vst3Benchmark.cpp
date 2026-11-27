// Offline VST3 benchmark - direct instantiation of three named clippers.
// Renders identical real audio and prints comparable quality metrics.
#define JUCE_PLUGINHOST_VST3 1
#include "DSP.h"
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

struct Metrics { double peak, rms, crest, hfPct, clipPct; };
static double db (double x) { return 20.0 * std::log10 (std::max (1.0e-12, x)); }

static Metrics measure (const std::vector<float>& v)
{
    const double ceiling = std::pow (10.0, -1.0 / 20.0);
    double peak = 0, sum = 0, clip = 0;
    for (float x : v) { peak = std::max (peak, (double) std::abs (x)); sum += x * x; if (std::abs (x) > ceiling * 0.995) ++clip; }
    const double rms = std::sqrt (sum / std::max (1u, (unsigned) v.size()));

    constexpr int F = 16384;
    juce::dsp::FFT fft (14);
    std::vector<float> fd (F * 2, 0.0f);
    juce::dsp::WindowingFunction<float> win (F, juce::dsp::WindowingFunction<float>::hann, false);
    for (int i = 0; i < F && i < (int) v.size(); ++i) fd[i] = v[(size_t) i];
    win.multiplyWithWindowingTable (fd.data(), F);
    fft.performFrequencyOnlyForwardTransform (fd.data());
    double total = 0, high = 0;
    for (int i = 1; i < F / 2; ++i)
    {
        const double e = (double) fd[i] * fd[i];
        total += e;
        if (i * (48000.0 / F) > 18000.0) high += e;
    }
    return { peak, rms, peak / std::max (1.0e-12, rms), total > 0 ? 100.0 * high / total : 0.0, 100.0 * clip / std::max (1u, (unsigned) v.size()) };
}

static void printMetrics (const char* label, const Metrics& m, bool direct = false)
{
    std::printf ("%-22s peak %7.2f  rms %7.2f  crest %5.1f  HF>18k %7.3f%%  clip %6.2f%%%s\n",
                 label, db (m.peak), db (m.rms), m.crest, m.hfPct, m.clipPct,
                 direct ? "  (direct engine)" : "");
}

static std::vector<float> renderOurs (const std::vector<float>& src)
{
    sonolumi::ClipParameters p;
    p.inputDb = 9.0f; p.ceilingDb = -1.0f; p.mode = 1; p.oversampling = 2;
    p.multiband = 1; p.shape = 100.0f; p.mix = 100.0f; p.stereo = 100.0f;
    constexpr double sr = 48000.0; constexpr int block = 256;
    sonolumi::ClipperEngine e; e.prepare (sr, block, 2); e.reset();
    juce::AudioBuffer<float> b (2, block); b.clear();
    for (int i = 0; i < 200; ++i) e.process (b, p);
    std::vector<float> out (src.size());
    for (size_t s = 0; s < src.size(); s += block)
    {
        const int n = (int) std::min ((size_t) block, src.size() - s);
        b.clear();
        for (int i = 0; i < n; ++i) { b.setSample (0, i, src[s+i]); b.setSample (1, i, src[s+i]); }
        e.process (b, p);
        for (int i = 0; i < n; ++i) out[s+i] = 0.5f * (b.getSample (0, i) + b.getSample (1, i));
    }
    return out;
}

int main()
{

    std::printf ("start\\n");
    constexpr double sr = 48000.0; constexpr int block = 256;

    juce::AudioFormatManager fmgr; fmgr.registerBasicFormats();
    auto loadWav = [&fmgr] (const char* path) -> std::vector<float>
    {
        juce::AudioFormatReader* rdr = fmgr.createReaderFor (juce::File (path));
        if (! rdr) { std::printf ("Cannot load %s\n", path); return {}; }
        juce::AudioBuffer<float> b;
        rdr->read (&b, 0, (int) rdr->lengthInSamples, 0, true, true);
        std::vector<float> out ((size_t) b.getNumSamples());
        for (int i = 0; i < b.getNumSamples(); ++i)
            out[i] = 0.5f * (b.getSample (0, i) + b.getSample (b.getNumChannels() > 1 ? 1 : 0, i));
        return out;
    };

    std::vector<std::pair<const char*, std::vector<float>>> mats;
    auto music = loadWav ("C:/Users/Deep/Documents/Default Project/ParityClip/docs/reference-music.wav");
    auto speech = loadWav ("C:/Users/Deep/Documents/Default Project/ParityClip/docs/reference-speech.wav");
    if (! music.empty())  mats.push_back ({ "Real music",  std::move (music) });
    if (! speech.empty()) mats.push_back ({ "Real speech", std::move (speech) });
    if (mats.empty()) { std::printf ("No audio files found\n"); return 1; }

    struct Target { const char* label; juce::String path; };
    std::vector<Target> targets {
        { "Sonolumi Clipper", "C:/Program Files/Common Files/VST3/Sonolumi Clipper.vst3/Contents/x86_64-win/Sonolumi Clipper.vst3" },
        { "SIR StandardCLIP", "C:/Program Files/Common Files/VST3/SIR Audio Tools/StandardCLIP.vst3/Contents/x86_64-win/StandardCLIP.vst3" },
        { "Kazrog KClip 3",   "C:/Program Files/Common Files/VST3/KClip3.vst3/Contents/x86_64-win/KClip3.vst3" }
    };

    juce::AudioPluginFormatManager pmgr;
    pmgr.addFormat (std::make_unique<juce::VST3PluginFormatHeadless>());

    for (auto& mat : mats)
    {
        std::printf ("\n=== %s ===\n", mat.first);
        const size_t frames = std::min ((size_t) sr * 3, mat.second.size());
        std::vector<float> src (mat.second.begin(), mat.second.begin() + (std::ptrdiff_t) frames);

        for (auto& t : targets)
        {
            juce::PluginDescription desc;
            desc.pluginFormatName = "VST3";
            desc.fileOrIdentifier = t.path;
            desc.name = t.label;
            juce::String err;
            auto proc = pmgr.createPluginInstance (desc, sr, block, err);
            if (! proc) { std::printf ("%-22s load error: %s\n", t.label, err.toRawUTF8()); continue; }

            if (mat.first[0] == 'R' && t.label[0] == 'S')
                for (auto* p : proc->getParameters())
                    std::printf ("  PARAM %-28s %.4f [%s]\n", p->getName(100).toRawUTF8(), p->getValue(), p->getCurrentValueAsText().toRawUTF8());

            proc->setPlayConfigDetails (2, 2, sr, block);
            proc->prepareToPlay (sr, block);
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> b (2, block); b.clear();
            for (int i = 0; i < 200; ++i) proc->processBlock (b, midi);

            std::vector<float> out (src.size());
            for (size_t s = 0; s < src.size(); s += block)
            {
                const int n = (int) std::min ((size_t) block, src.size() - s);
                b.clear();
                for (int i = 0; i < n; ++i) { b.setSample (0, i, src[s+i]); b.setSample (1, i, src[s+i]); }
                proc->processBlock (b, midi);
                for (int i = 0; i < n; ++i) out[s+i] = 0.5f * (b.getSample (0, i) + b.getSample (1, i));
            }
            printMetrics (t.label, measure (out));
        }
        printMetrics ("Sonolumi direct", measure (renderOurs (src)), true);
    }
    return 0;
}
