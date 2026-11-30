// Offline VST3 benchmark - direct instantiation, no scanning.
#define JUCE_PLUGINHOST_VST3 1
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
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
    std::vector<float> fd ((size_t) F * 2, 0.0f);
    juce::dsp::WindowingFunction<float> win (F, juce::dsp::WindowingFunction<float>::hann, false);
    for (int i = 0; i < F && i < (int) v.size(); ++i) fd[(size_t) i] = v[(size_t) i];
    win.multiplyWithWindowingTable (fd.data(), F);
    fft.performFrequencyOnlyForwardTransform (fd.data());
    double total = 0, high = 0;
    for (int i = 1; i < F / 2; ++i)
    {
        const double e = (double) fd[(size_t) i] * fd[(size_t) i];
        total += e;
        if (i * (48000.0 / F) > 18000.0) high += e;
    }
    return { peak, rms, peak / std::max (1.0e-12, rms), total > 0 ? 100.0 * high / total : 0.0,
             100.0 * clip / std::max (1u, (unsigned) v.size()) };
}

static void printMetrics (const char* label, const Metrics& m)
{
    std::printf ("%-20s peak %7.2f  rms %7.2f  crest %5.1f  HF>18k %7.3f%%  clip %6.2f%%\n",
                 label, db (m.peak), db (m.rms), m.crest, m.hfPct, m.clipPct);
}

static void setParam (juce::AudioProcessor* proc, const char* name, const char* text)
{
    for (auto* p : proc->getParameters())
        if (p->getName (100).equalsIgnoreCase (name))
        {
            const float v = p->getValueForText (text);
            p->setValueNotifyingHost (v);
            std::printf ("    set %-16s -> %-12s (%.4f)\n", name, p->getCurrentValueAsText().toRawUTF8(), v);
            return;
        }
    std::printf ("    MISSING param %s\n", name);
}
int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    constexpr double sr = 48000.0; constexpr int block = 256;

    juce::AudioFormatManager fmgr; fmgr.registerBasicFormats();
    auto loadWav = [&fmgr] (const char* path) -> std::vector<float>
    {
        juce::AudioFormatReader* rdr = fmgr.createReaderFor (juce::File (path));
        if (! rdr) { std::printf ("Cannot load %s\n", path); return {}; }
        const int n = (int) rdr->lengthInSamples;
        const int ch = juce::jmax (1, (int) rdr->numChannels);
        std::vector<float> l ((size_t) n), rr ((size_t) n);
        float* dest[2] { l.data(), rr.data() };
        rdr->read (dest, ch, 0, n);
        std::vector<float> out ((size_t) n);
        for (int i = 0; i < n; ++i) out[i] = ch > 1 ? 0.5f * (l[(size_t) i] + rr[(size_t) i]) : l[(size_t) i];
        return out;
    };

    struct Material { const char* name; std::vector<float> data; };
    std::vector<Material> mats;
    auto music = loadWav ("C:/Users/Deep/Documents/Default Project/ParityClip/docs/reference-music.wav");
    auto speech = loadWav ("C:/Users/Deep/Documents/Default Project/ParityClip/docs/reference-speech.wav");
    if (! music.empty())  mats.push_back ({ "Real music",  std::move (music) });
    if (! speech.empty()) mats.push_back ({ "Real speech", std::move (speech) });
    if (mats.empty()) { std::printf ("No audio files found\n"); return 1; }

    struct Target { const char* label; const char* path; };
    std::vector<Target> targets {
        { "Sonolumi Clipper", "C:/Program Files/Common Files/VST3/Sonolumi Clipper.vst3" },
        { "SIR StandardCLIP", "C:/Program Files/Common Files/VST3/SIR Audio Tools/StandardCLIP.vst3" },
        { "Kazrog KClip 3",   "C:/Program Files/Common Files/VST3/KClip3.vst3" }
    };

    juce::VST3PluginFormatHeadless format;
    juce::AudioPluginFormatManager pmgr;
    pmgr.addFormat (new juce::VST3PluginFormatHeadless());

    for (auto& mat : mats)
    {
        std::printf ("\n=== %s ===\n", mat.name);
        const size_t frames = std::min ((size_t) sr * 3, mat.data.size());
        std::vector<float> src (mat.data.begin(), mat.data.begin() + (std::ptrdiff_t) frames);

        for (auto& t : targets)
        {
            juce::OwnedArray<juce::PluginDescription> types;
            format.findAllTypesForFile (types, t.path);
            if (types.isEmpty()) { std::printf ("%-20s no plugin description\n", t.label); continue; }
            juce::String err;
            auto proc = pmgr.createPluginInstance (*types[0], sr, block, err);
            if (! proc) { std::printf ("%-20s load error: %s\n", t.label, err.toRawUTF8()); continue; }

            if (std::strcmp (t.label, "Sonolumi Clipper") == 0)
            {
                setParam (proc.get(), "Mode", "SMOOTH");
                setParam (proc.get(), "Input", "9.0");
                setParam (proc.get(), "Ceiling", "-1.0");
                setParam (proc.get(), "4-Band", "On");
                setParam (proc.get(), "Band 1 Mode", "HARD");
                setParam (proc.get(), "Band 2 Mode", "SMOOTH");
                setParam (proc.get(), "Band 3 Mode", "CRISP");
                setParam (proc.get(), "Band 4 Mode", "HARD");
                setParam (proc.get(), "Oversampling", "4x");
            }
            else if (std::strcmp (t.label, "SIR StandardCLIP") == 0)
            {
                setParam (proc.get(), "Input Gain", "9.00dB");
                setParam (proc.get(), "Ceiling On/Off", "On");
                setParam (proc.get(), "Ceiling", "-1.00dB");
                setParam (proc.get(), "Clipping", "9.00dB");
            }
            else
            {
                setParam (proc.get(), "Input Gain", "9.0");
                setParam (proc.get(), "Ceiling", "-1.0");
            }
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
    }

    // Power-off mute: the lit O is a real mute, not a bypass.
    {
        juce::OwnedArray<juce::PluginDescription> types;
        juce::String err;
        format.findAllTypesForFile (types, "C:/Program Files/Common Files/VST3/Sonolumi Clipper.vst3");
        if (! types.isEmpty())
        {
            if (auto proc = pmgr.createPluginInstance (*types[0], sr, block, err))
            {
                setParam (proc.get(), "Power", "Off");
                proc->setPlayConfigDetails (2, 2, sr, block);
                proc->prepareToPlay (sr, block);
                juce::MidiBuffer midi;
                juce::AudioBuffer<float> b (2, block);
                b.clear();
                for (int i = 0; i < 200; ++i) proc->processBlock (b, midi);
                double peak = 0.0, worstDiff = 0.0;
                for (int s = 0; s < (int) sr; s += block)
                {
                    const int n = (int) std::min ((size_t) block, (size_t) ((int) sr - s));
                    b.clear();
                    for (int i = 0; i < n; ++i)
                    {
                        const float v = 0.8f * std::sin (6.28318 * 220.0 * (s + i) / sr);
                        b.setSample (0, i, v); b.setSample (1, i, v);
                    }
                    std::vector<float> input (b.getReadPointer (0), b.getReadPointer (0) + n);
                    proc->processBlock (b, midi);
                    for (int i = 0; i < n; ++i)
                    {
                        peak = std::max (peak, (double) std::abs (b.getSample (0, i)));
                        worstDiff = std::max (worstDiff,
                            (double) std::abs (b.getSample (0, i) - input[(size_t) i]));
                    }
                }
                std::printf ("\nPOWER OFF CHECK  peak = %.4f  diff = %.10f  %s\n", peak, worstDiff,
                             worstDiff < 1.0e-6 ? "BIT-CLEAN BYPASS" : "NOT BYPASSED");
            }
        }
    }
    return 0;
}
