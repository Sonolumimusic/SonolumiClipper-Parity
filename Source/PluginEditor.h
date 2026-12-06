#pragma once

#include "Components.h"
#include "LookAndFeel.h"
#include "ValueEntry.h"
#include "TransportIcon.h"
#include "Licensing.h"
#include "Licensing/LicenseOverlay.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace sonolumi
{

class SonolumiClipperAudioProcessor;

class SonolumiClipperAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                  private juce::Timer
{
public:
    explicit SonolumiClipperAudioProcessorEditor (SonolumiClipperAudioProcessor&);
    ~SonolumiClipperAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct LicencePanel : public juce::Component
    {
        LicencePanel();
        void paint (juce::Graphics&) override;
        void resized() override;

        juce::Label title, status;
        juce::TextEditor key;
        juce::TextButton apply { "APPLY" }, close { "CLOSE" };
    };

    void timerCallback() override;
    void configureKnob (juce::Slider&, const juce::String& label);
    void updatePresetBox();
    void updatePhaseButton();
    void updateLicenseUI();

    SonolumiClipperAudioProcessor& processor;
    SonolumiLookAndFeel lookAndFeel;
    StoreLicenceProvider licence;
    std::unique_ptr<LicencePanel> licencePanel;

    SonolumiLogo logo;
    SwedenBadge swedenBadge;
    Tagline tagline;
    MainDisplay display;

    LedMeter inputMeter;
    LedMeter outputMeter;
    StatsPanel inputStats;
    StatsPanel outputStats;

    SonolumiSlider inputKnob, outputKnob, oversamplingSlider, ceilingSlider, shapeSlider,
                   mixSlider, stereoSlider;
    juce::Label inputLabel, outputLabel, ceilingLabel, shapeLabel, stereoLabel, mixLabel;
    juce::Label modeLabel, oversamplingLabel;
    juce::Label crossoverHint;

    juce::ComboBox presetBox, modeBox, oversamplingBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::TextButton infoButton { "i" };
    InfoOverlay infoOverlay;
    PowerDimmer powerDimmer;
    sonolumi::LitButton msButton { "M/S" };
    sonolumi::LitButton phaseButton { "PHASE" };
    juce::TextButton deltaButton { "DELTA" };
    juce::TextButton abButton { "A/B" };
    juce::TextButton linkButton { "LINK" };
#if JUCE_STANDALONE_APPLICATION
    TransportIcon importButton { TransportIcon::Icon::Import, "Import audio" };
    TransportIcon exportButton { TransportIcon::Icon::Export, "Export processed audio as WAV" };
    TransportIcon playButton { TransportIcon::Icon::Play, "Play" };
    TransportIcon pauseButton { TransportIcon::Icon::Pause, "Pause" };
    TransportIcon stopButton { TransportIcon::Icon::Stop, "Stop and return to start" };
    TransportIcon loopButton { TransportIcon::Icon::Loop, "Loop playback" };
    juce::Label importLabel;
    std::unique_ptr<juce::FileChooser> chooser;
#endif
    juce::TextButton bandButton { "EQ BANDS" };

    std::array<std::unique_ptr<BandStrip>, 4> bandStrips;
    std::array<std::unique_ptr<Screw>, 8> screws;
    Handle leftHandle, rightHandle;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceilingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> shapeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> stereoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> oversamplingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> msAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deltaAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bandAttachment;

    int licenseTickCounter = 0;
    juce::TextButton licensePillButton, sonolumiSiteButton;
    std::unique_ptr<LicenseOverlay> licenseOverlay;
    bool updatingPreset = false;
    bool lastPowerOn = true;
    float uiScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SonolumiClipperAudioProcessorEditor)
};

} // namespace sonolumi
