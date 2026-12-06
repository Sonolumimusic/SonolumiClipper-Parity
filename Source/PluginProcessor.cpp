#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "ParameterIDs.h"

#include <juce_audio_utils/juce_audio_utils.h>
#if JUCE_STANDALONE_APPLICATION
#include <juce_audio_formats/juce_audio_formats.h>
#endif

namespace sonolumi
{

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace params;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto dbRange = juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f);
    const auto ceilingRange = juce::NormalisableRange<float> (-12.0f, 0.0f, 0.01f);
    const auto percentRange = juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f);
    const auto stereoRange = juce::NormalisableRange<float> (0.0f, 200.0f, 0.01f);

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { input, 1 }, "Input", dbRange, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ceiling, 1 }, "Ceiling", ceilingRange, -1.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { output, 1 }, "Output", dbRange, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mix, 1 }, "Mix", percentRange, 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { shape, 1 }, "Shape", percentRange, 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { stereo, 1 }, "Stereo", stereoRange, 100.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { mode, 1 }, "Mode", getClipModeNames(), 0));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { oversampling, 1 }, "Oversampling",
        juce::StringArray { "1x", "2x", "4x", "8x", "16x", "32x" }, 2));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { phase, 1 }, "Filter",
        juce::StringArray { "MIN PHASE", "LINEAR PHASE" }, 0));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { multiband, 1 }, "4-Band", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { midSide, 1 }, "Mid/Side", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { delta, 1 }, "Delta", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { link, 1 }, "Link", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { power, 1 }, "Power", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { crossover1, 1 }, "Low X-Over",
        juce::NormalisableRange<float> (40.0f, 500.0f, 1.0f, 0.5f), 120.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { crossover2, 1 }, "Mid X-Over",
        juce::NormalisableRange<float> (200.0f, 2500.0f, 1.0f, 0.5f), 800.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { crossover3, 1 }, "High X-Over",
        juce::NormalisableRange<float> (2000.0f, 12000.0f, 1.0f, 0.5f), 5000.0f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { bandSolo, 1 }, "Band Solo",
        juce::StringArray { "OFF", "BAND 1", "BAND 2", "BAND 3", "BAND 4" }, 0));

    const auto modeNames = getClipModeNames();

    for (int band = 0; band < 4; ++band)
    {
        const auto number = juce::String (band + 1);
        const auto modeId = juce::String ("bandMode") + number;
        const auto gainId = juce::String ("bandGain") + number;
        const auto muteId = juce::String ("bandMute") + number;

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { modeId, 1 }, "Band " + number + " Mode",
            modeNames, 0));

        // Pre-clip threshold offset in dB relative to the global ceiling.
        // Negative = clip earlier and harder; positive = clip later and cleaner.
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { gainId, 1 }, "Band " + number + " Threshold",
            juce::NormalisableRange<float> (-12.0f, 6.0f, 0.01f), 0.0f));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { muteId, 1 }, "Band " + number + " Mute", false));
    }

    return layout;
}
} // namespace

SonolumiClipperAudioProcessor::SonolumiClipperAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    apvts.addParameterListener (params::input, this);
    apvts.addParameterListener (params::output, this);
    apvts.addParameterListener (params::link, this);
    resetABSnapshots();
}

SonolumiClipperAudioProcessor::~SonolumiClipperAudioProcessor()
{
    apvts.removeParameterListener (params::input, this);
    apvts.removeParameterListener (params::output, this);
    apvts.removeParameterListener (params::link, this);
    cancelPendingUpdate();
}

void SonolumiClipperAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto channels = juce::jmax (1, getTotalNumOutputChannels());
    engine.prepare (sampleRate, samplesPerBlock, channels);

    lastOversampling = (int) apvts.getRawParameterValue (params::oversampling)->load();
    lastPhase = (int) apvts.getRawParameterValue (params::phase)->load();

    const auto latency = getLatencyForCurrentSettings();
    latencySamples.store (latency);
    setLatencySamples (latency);

    scopeBuffer.fill (0.0f);
    scopeWrite.store (0);
    inputScopeBuffer.fill (0.0f);
    inputScopeWrite.store (0);
}

void SonolumiClipperAudioProcessor::releaseResources()
{
    engine.reset();
}

bool SonolumiClipperAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (in != out)
        return false;

    return in == juce::AudioChannelSet::mono()
        || in == juce::AudioChannelSet::stereo();
}

#if JUCE_STANDALONE_APPLICATION
bool SonolumiClipperAudioProcessor::loadStandaloneAudio (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr)
        return false;

    auto buffer = std::make_unique<juce::AudioBuffer<float>> (
        (int) reader->numChannels, (int) reader->lengthInSamples);
    if (! reader->read (buffer.get(), 0, (int) reader->lengthInSamples, 0, true, true))
        return false;

    standaloneBuffer = std::move (buffer);
    standaloneSampleRate = reader->sampleRate;
    standalonePosition = 0.0;
    standalonePlaying = true;
    standaloneLoop = false;
    standaloneName = file.getFileName();
    standaloneLoaded.store (true);
    return true;
}

bool SonolumiClipperAudioProcessor::exportStandaloneAudio (const juce::File& file)
{
    if (! licenseManager.isUnlocked())
        return false;

    if (! standaloneLoaded.load() || standaloneBuffer == nullptr)
        return false;

    const auto sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    const int channels = juce::jmin (2, standaloneBuffer->getNumChannels());
    const int length = standaloneBuffer->getNumSamples();
    constexpr int block = 512;

    juce::AudioBuffer<float> out (channels, length);
    ClipperEngine render;
    render.prepare (sr, block, channels);
    render.reset();
    const auto p = readParameters();

    for (int pos = 0; pos < length; pos += block)
    {
        const int n = juce::jmin (block, length - pos);
        juce::AudioBuffer<float> slice (channels, n);
        for (int c = 0; c < channels; ++c)
            slice.copyFrom (c, 0, *standaloneBuffer, c, pos, n);

        // Feed through the engine at the file's own rate when it differs.
        if (std::abs (standaloneSampleRate - sr) > 1.0)
        {
            const auto ratio = standaloneSampleRate / sr;
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const auto sourcePos = pos + i;
                    const auto idx = (int) (sourcePos * ratio);
                    const auto next = juce::jmin (length - 1, idx + 1);
                    const auto frac = (float) (sourcePos * ratio - idx);
                    const float a = standaloneBuffer->getSample (c, idx);
                    const float b = standaloneBuffer->getSample (c, next);
                    slice.setSample (c, i, a + frac * (b - a));
                }
        }

        render.process (slice, p);
        for (int c = 0; c < channels; ++c)
            out.copyFrom (c, pos, slice, c, 0, n);
    }

    auto* format = new juce::WavAudioFormat();
    std::unique_ptr<juce::AudioFormatWriter> writer (
        format->createWriterFor (file.createOutputStream().release(), sr,
                                 (unsigned) channels, 24, {}, 0));
    if (writer == nullptr)
    {
        delete format;
        return false;
    }
    const bool ok = writer->writeFromAudioSampleBuffer (out, 0, length);
    writer.reset();
    delete format;
    return ok;
}
#endif

void SonolumiClipperAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalIn = getTotalNumInputChannels();
    const auto totalOut = getTotalNumOutputChannels();

    for (int channel = totalIn; channel < totalOut; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    if (totalOut <= 0 || buffer.getNumSamples() <= 0)
        return;

#if JUCE_STANDALONE_APPLICATION
    // The standalone app can feed an imported WAV / MP3 through the plug-in.
    if (standaloneLoaded.load() && standaloneBuffer && standalonePlaying
        && standaloneSampleRate > 0.0)
    {
        const auto n = buffer.getNumSamples();
        const auto ratio = standaloneSampleRate / getSampleRate();
        const auto length = standaloneBuffer->getNumSamples();
        const auto srcChannels = standaloneBuffer->getNumChannels();

        for (int i = 0; i < n; ++i)
        {
            const auto pos = standalonePosition;
            const auto idx = (int) pos;
            const auto frac = (float) (pos - idx);

            if (idx >= length)
            {
                if (standaloneLoop && length > 0)
                {
                    standalonePosition = 0.0;
                }
                else
                {
                    standalonePosition = 0.0;
                    standalonePlaying = false;
                    for (int c = 0; c < totalIn; ++c)
                        buffer.setSample (c, i, 0.0f);
                    continue;
                }
            }

            for (int c = 0; c < totalIn; ++c)
            {
                const auto ch = juce::jmin (c, srcChannels - 1);
                const float a = standaloneBuffer->getSample (ch, idx);
                const float b = standaloneBuffer->getSample (ch, juce::jmin (idx + 1, length - 1));
                buffer.setSample (c, i, a + frac * (b - a));
            }
            standalonePosition += ratio;
        }
    }
#endif

    const bool powered = licenseManager.isUnlocked() && (getParameterValue (params::power) > 0.5f);
    if (powered != lastPowered)
    {
        lastPowered = powered;
        triggerAsyncUpdate();   // latency compensation is off in bypass
    }

    auto p = readParameters();

    // Capture the input for the analyzer before any processing.
    {
        const auto n = buffer.getNumSamples();
        const auto channels = buffer.getNumChannels();
        auto index = inputScopeWrite.load (std::memory_order_relaxed);

        for (int i = 0; i < n; ++i)
        {
            float mono = 0.0f;
            for (int c = 0; c < channels; ++c)
                mono += buffer.getSample (c, i);
            mono /= (float) juce::jmax (1, channels);

            inputScopeBuffer[(size_t) index] = mono;
            index = (index + 1) % scopeSize;
        }

        inputScopeWrite.store (index, std::memory_order_relaxed);
    }

    if (! powered)
    {
        // True bypass: the halo switches every function off and the incoming
        // audio passes straight through, completely unprocessed.
        auto outIndex = scopeWrite.load (std::memory_order_relaxed);
        const auto n = buffer.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            float mono = 0.0f;
            for (int c = 0; c < juce::jmin (totalIn, buffer.getNumChannels()); ++c)
                mono += buffer.getSample (c, i);
            mono /= (float) juce::jmax (1, juce::jmin (totalIn, buffer.getNumChannels()));
            scopeBuffer[(size_t) outIndex] = mono;
            outIndex = (outIndex + 1) % scopeSize;
        }
        scopeWrite.store (outIndex, std::memory_order_relaxed);
        return;
    }

    // Mute states: input and output at their minimum are true silence.
    const bool silent = getParameterValue (params::input) <= -23.9f
                     || getParameterValue (params::output) <= -23.9f;

    engine.process (buffer, p);
    if (silent)
        buffer.clear();

    if (p.oversampling != lastOversampling || p.phase != lastPhase)
    {
        lastOversampling = p.oversampling;
        lastPhase = p.phase;
        triggerAsyncUpdate();
    }

    const auto n = buffer.getNumSamples();
    const auto channels = buffer.getNumChannels();

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int c = 0; c < channels; ++c)
            mono += buffer.getSample (c, i);
        mono /= (float) juce::jmax (1, channels);

        const auto index = scopeWrite.load (std::memory_order_relaxed);
        scopeBuffer[(size_t) index] = mono;
        scopeWrite.store ((index + 1) % scopeSize, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* SonolumiClipperAudioProcessor::createEditor()
{
    return new SonolumiClipperAudioProcessorEditor (*this);
}

int SonolumiClipperAudioProcessor::getNumPrograms()
{
    return (int) getFactoryPresets().size();
}

int SonolumiClipperAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void SonolumiClipperAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String SonolumiClipperAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size())
        ? juce::String (presets[(size_t) index].name)
        : juce::String();
}

void SonolumiClipperAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void SonolumiClipperAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    for (auto* id : { params::input, params::ceiling, params::output, params::mix, params::shape, params::stereo, params::mode, params::oversampling, params::phase, params::multiband, params::midSide, params::delta, params::link, params::crossover1, params::crossover2, params::crossover3, params::bandSolo, params::power, params::bandMode1, params::bandMode2, params::bandMode3, params::bandMode4, params::bandGain1, params::bandGain2, params::bandGain3, params::bandGain4, params::bandMute1, params::bandMute2, params::bandMute3, params::bandMute4 })
        if (auto* p = apvts.getParameter (id)) state.setProperty (juce::String ("pv_") + id, p->getValue(), nullptr);
    state.setProperty ("abIsB", abIsB, nullptr);
    state.setProperty ("program", currentProgram, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SonolumiClipperAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    apvts.replaceState (tree);
    for (auto* id : { params::input, params::ceiling, params::output, params::mix, params::shape, params::stereo, params::mode, params::oversampling, params::phase, params::multiband, params::midSide, params::delta, params::link, params::crossover1, params::crossover2, params::crossover3, params::bandSolo, params::power, params::bandMode1, params::bandMode2, params::bandMode3, params::bandMode4, params::bandGain1, params::bandGain2, params::bandGain3, params::bandGain4, params::bandMute1, params::bandMute2, params::bandMute3, params::bandMute4 })
        if (auto* p = apvts.getParameter (id))
        {
            const auto key = juce::String ("pv_") + id;
            if (tree.hasProperty (key)) p->setValueNotifyingHost ((float) tree.getProperty (key));
        }

    const auto savedAB = (bool) tree.getProperty ("abIsB", false);
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
    resetABSnapshots();
    abIsB = savedAB;

    lastOversampling = (int) apvts.getRawParameterValue (params::oversampling)->load();
    lastPhase = (int) apvts.getRawParameterValue (params::phase)->load();
    triggerAsyncUpdate();
}

ClipParameters SonolumiClipperAudioProcessor::readParameters() const
{
    auto get = [this] (const char* id)
    {
        if (auto* value = apvts.getRawParameterValue (id))
            return value->load();
        return 0.0f;
    };

    ClipParameters p;
    p.inputDb = get (params::input);
    p.ceilingDb = get (params::ceiling);
    p.outputDb = get (params::output);
    p.mix = get (params::mix);
    p.shape = get (params::shape);
    p.stereo = get (params::stereo);
    p.mode = (int) get (params::mode);
    p.oversampling = (int) get (params::oversampling);
    p.phase = (int) get (params::phase);
    p.multiband = (int) get (params::multiband);
    p.midSide = (int) get (params::midSide);
    p.delta = (int) get (params::delta);
    p.link = (int) get (params::link);
    p.crossover1 = get (params::crossover1);
    p.crossover2 = get (params::crossover2);
    p.crossover3 = get (params::crossover3);
    p.bandSolo = (int) get (params::bandSolo);

    p.bandModes = {
        (int) get (params::bandMode1),
        (int) get (params::bandMode2),
        (int) get (params::bandMode3),
        (int) get (params::bandMode4)
    };

    p.bandGains = {
        get (params::bandGain1),
        get (params::bandGain2),
        get (params::bandGain3),
        get (params::bandGain4)
    };

    // Lowering a band's threshold is an instruction to clip that band harder.
    // If it is still in TRANSPARENT, use HARD so the gesture actually works.
    for (int band = 0; band < 4; ++band)
        if (p.bandModes[(size_t) band] == (int) ClipMode::transparent
            && p.bandGains[(size_t) band] < -0.01f)
            p.bandModes[(size_t) band] = (int) ClipMode::hard;

    p.bandMute = {
        (int) get (params::bandMute1),
        (int) get (params::bandMute2),
        (int) get (params::bandMute3),
        (int) get (params::bandMute4)
    };

    return p;
}

int SonolumiClipperAudioProcessor::getLatencyForCurrentSettings() const
{
    // In bypass the signal is untouched, so there is no processing latency.
    if (getParameterValue (params::power) < 0.5f)
        return 0;

    if (auto* os = apvts.getRawParameterValue (params::oversampling))
    {
        const auto index = (int) os->load();
        const auto phase = (int) apvts.getRawParameterValue (params::phase)->load();
        return engine.latencyFor (index, phase);
    }

    return 0;
}

void SonolumiClipperAudioProcessor::handleAsyncUpdate()
{
    const auto latency = getLatencyForCurrentSettings();
    latencySamples.store (latency);
    setLatencySamples (latency);

    applyLinkCompensation();
}

float SonolumiClipperAudioProcessor::getParameterValue (const char* id) const
{
    if (auto* value = apvts.getRawParameterValue (id))
        return value->load();
    return 0.0f;
}

void SonolumiClipperAudioProcessor::setParameterValue (const char* id, float value)
{
    if (auto* parameter = apvts.getParameter (id))
    {
        const auto range = apvts.getParameterRange (id);
        const auto clamped = juce::jlimit (range.start, range.end, value);
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (clamped));
    }
}

void SonolumiClipperAudioProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    if (updatingLink)
        return;

    if (parameterID == params::link)
    {
        linkEngaged = newValue > 0.5f;
        linkTrimDb = linkEngaged
            ? getParameterValue (params::input) + getParameterValue (params::output)
            : 0.0f;
        linkOutputChanged = false;
        triggerAsyncUpdate();
        return;
    }

    if (! linkEngaged)
        return;

    if (parameterID == params::input)
    {
        // The user moved INPUT: mirror the change onto OUTPUT.
        linkOutputChanged = false;
        triggerAsyncUpdate();
    }
    else if (parameterID == params::output)
    {
        // The user moved OUTPUT: mirror the change onto INPUT. The trim stays
        // constant so INPUT moves by the opposite amount, just like OUTPUT does.
        linkOutputChanged = true;
        triggerAsyncUpdate();
    }
}

void SonolumiClipperAudioProcessor::applyLinkCompensation()
{
    if (! linkEngaged || updatingLink)
        return;

    if (linkOutputChanged)
    {
        const auto outputDb = getParameterValue (params::output);
        const auto targetInput = juce::jlimit (-24.0f, 24.0f, linkTrimDb - outputDb);
        if (std::abs (targetInput - getParameterValue (params::input)) < 0.01f)
            return;

        updatingLink = true;
        setParameterValue (params::input, targetInput);
        updatingLink = false;
    }
    else
    {
        const auto inputDb = getParameterValue (params::input);
        const auto targetOutput = juce::jlimit (-24.0f, 24.0f, linkTrimDb - inputDb);
        if (std::abs (targetOutput - getParameterValue (params::output)) < 0.01f)
            return;

        updatingLink = true;
        setParameterValue (params::output, targetOutput);
        updatingLink = false;
    }
}

void SonolumiClipperAudioProcessor::toggleAB()
{
    auto current = apvts.copyState();

    if (abIsB)
        stateB = current;
    else
        stateA = current;

    abIsB = ! abIsB;
    apvts.replaceState (abIsB ? stateB : stateA);
}

void SonolumiClipperAudioProcessor::getScopeSamples (float* destination, int numSamples,
                                                     ScopeSource source) const noexcept
{
    if (destination == nullptr || numSamples <= 0)
        return;

    const auto count = juce::jmin (numSamples, scopeSize);
    const auto isInput = source == ScopeSource::input;
    const auto& buffer = isInput ? inputScopeBuffer : scopeBuffer;
    const auto write = (isInput ? inputScopeWrite.load (std::memory_order_relaxed)
                                : scopeWrite.load (std::memory_order_relaxed));
    const auto align = isInput ? latencySamples.load() : 0;

    for (int i = 0; i < count; ++i)
    {
        const auto index = (write - count - align + i + scopeSize * 4) % scopeSize;
        destination[i] = buffer[(size_t) index];
    }
}

juce::StringArray SonolumiClipperAudioProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& preset : getFactoryPresets())
        names.add (preset.name);
    return names;
}

void SonolumiClipperAudioProcessor::selectPreset (int index)
{
    applyPreset (index);
}

void SonolumiClipperAudioProcessor::applyPreset (int index)
{
    const auto& presets = getFactoryPresets();

    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    currentProgram = index;

    for (auto* parameter : getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());

    for (const auto& value : presets[(size_t) index].values)
    {
        if (auto* parameter = apvts.getParameter (value.id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value.value));
    }

    // A preset that clips must have clipping modes in its bands; otherwise
    // band GR stays at zero even when a threshold offset is lowered.
    if (index > 1)
    {
        for (int band = 1; band <= 4; ++band)
            setParameterValue ((juce::String ("bandMode") + juce::String (band)).toRawUTF8(), 1.0f);
    }

    resetABSnapshots();
}

void SonolumiClipperAudioProcessor::resetABSnapshots()
{
    auto current = apvts.copyState();

    // B is the neutral reference: Transparent Master with MIX at zero.
    for (auto* parameter : getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
    setParameterValue (params::mode, 0.0f);          // TRANSPARENT
    setParameterValue (params::oversampling, 3.0f);
    setParameterValue (params::input, 2.5f);
    setParameterValue (params::ceiling, -1.0f);
    setParameterValue (params::output, 0.0f);
    setParameterValue (params::mix, 0.0f);
    setParameterValue (params::shape, 100.0f);
    for (int band = 1; band <= 4; ++band)
    {
        setParameterValue ((juce::String ("bandMode") + juce::String (band)).toRawUTF8(), 0.0f);
        setParameterValue ((juce::String ("bandGain") + juce::String (band)).toRawUTF8(), 0.0f);
    }
    stateB = apvts.copyState();

    apvts.replaceState (current);
    stateA = current.createCopy();
    abIsB = false;
}

} // namespace sonolumi

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new sonolumi::SonolumiClipperAudioProcessor();
}


