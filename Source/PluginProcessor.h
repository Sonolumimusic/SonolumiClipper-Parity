#pragma once

#include "DSP.h"
#include "Licensing/LicenseManager.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

namespace sonolumi
{

class SonolumiClipperAudioProcessor final : public juce::AudioProcessor,
                                            private juce::AsyncUpdater,
                                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    SonolumiClipperAudioProcessor();
    ~SonolumiClipperAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    ClipperEngine& getEngine() noexcept { return engine; }
    LicenseManager& getLicenseManager() noexcept { return licenseManager; }
    const ClipperEngine& getEngine() const noexcept { return engine; }

    void toggleAB();
    bool isB() const noexcept { return abIsB; }

    enum class ScopeSource { input, output };
    void getScopeSamples (float* destination, int numSamples,
                          ScopeSource source = ScopeSource::output) const noexcept;
    int getCurrentLatencySamples() const noexcept { return latencySamples.load(); }

    juce::StringArray getPresetNames() const;
    void selectPreset (int index);
    int getSelectedPreset() const noexcept { return currentProgram; }

#if JUCE_STANDALONE_APPLICATION
    // Standalone-only audio file source, so the app can be used without a DAW.
    bool loadStandaloneAudio (const juce::File& file);
    bool exportStandaloneAudio (const juce::File& file);
    bool isStandaloneAudioLoaded() const noexcept { return standaloneLoaded.load(); }
    juce::String getStandaloneAudioName() const { return standaloneName; }
    void setStandalonePlaying (bool shouldPlay) noexcept { standalonePlaying = shouldPlay; }
    bool isStandalonePlaying() const noexcept { return standalonePlaying; }
    // Rewind to the start and stop — STOP must never start playback.
    void restartStandalone() noexcept { standalonePosition = 0.0; standalonePlaying = false; }
    void setStandaloneLoop (bool shouldLoop) noexcept { standaloneLoop = shouldLoop; }
    bool isStandaloneLooping() const noexcept { return standaloneLoop; }
#endif

private:
    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void applyLinkCompensation();
    ClipParameters readParameters() const;
    int getLatencyForCurrentSettings() const;
    void applyPreset (int index);
    void resetABSnapshots();

    float getParameterValue (const char* id) const;
    void setParameterValue (const char* id, float value);

    ClipperEngine engine;
    LicenseManager licenseManager;
    std::atomic<int> latencySamples { 0 };
    int lastOversampling = -1;
    int lastPhase = -1;

    bool linkEngaged = false;
    bool updatingLink = false;
    bool linkOutputChanged = false;
    float linkTrimDb = 0.0f;

    static constexpr int scopeSize = 65536;   // ~1.4 s at 48 kHz for a smooth scrolling scope
    std::array<float, scopeSize> scopeBuffer {};
    std::array<float, scopeSize> inputScopeBuffer {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> inputScopeWrite { 0 };

    juce::ValueTree stateA, stateB;
    bool abIsB = false;
    int currentProgram = 0;
    bool lastPowered = true;

#if JUCE_STANDALONE_APPLICATION
    std::unique_ptr<juce::AudioBuffer<float>> standaloneBuffer;
    double standaloneSampleRate = 0.0;
    double standalonePosition = 0.0;
    bool standalonePlaying = false;
    bool standaloneLoop = false;
    std::atomic<bool> standaloneLoaded { false };
    juce::String standaloneName;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SonolumiClipperAudioProcessor)
};

} // namespace sonolumi
