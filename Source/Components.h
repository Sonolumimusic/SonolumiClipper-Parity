#pragma once

#include "LookAndFeel.h"
#include <functional>
#include "ValueEntry.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace sonolumi
{

class SonolumiClipperAudioProcessor;

class Screw final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
};

class Handle final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
};

class LitButton final : public juce::TextButton,
                        private juce::Timer
{
public:
    explicit LitButton (const juce::String& text = {});
    float getGlowLevel() const noexcept { return glow; }

private:
    void timerCallback() override;
    float glow = 0.0f;
};

class InfoOverlay final : public juce::Component
{
public:
    InfoOverlay();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void show();

    std::function<void()> onLicence;

private:
    juce::Rectangle<float> cardBounds() const;
    juce::Rectangle<float> doneBounds() const;
    juce::Rectangle<float> licenceBounds() const;
};

class SonolumiLogo final : public juce::Component,
                           private juce::Timer
{
public:
    SonolumiLogo();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    void setPowerState (bool shouldBeOn, bool animate = true);
    bool isPowerOn() const noexcept { return powerOn; }

    std::function<void()> onPowerToggle;

private:
    void timerCallback() override;

    bool powerOn = true;
    float glowPhase = 0.0f;
};

class SwedenBadge final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
};

// Darkens the whole console when the power is off, leaving the logo live so
// it can be switched back on.
class PowerDimmer final : public juce::Component
{
public:
    void setKeepLitArea (juce::Rectangle<int> area) { keepLit = area; repaint(); }
    void paint (juce::Graphics&) override;

private:
    juce::Rectangle<int> keepLit;
};

class Tagline final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onInfoToggle;
    bool infoLit = false;
};

class MainDisplay final : public juce::Component,
                          private juce::Timer
{
public:
    explicit MainDisplay (SonolumiClipperAudioProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void drawSpectrum (juce::Graphics&, juce::Rectangle<float> plot);
    void drawCeiling (juce::Graphics&, juce::Rectangle<float> plot);
    void drawCrossovers (juce::Graphics&, juce::Rectangle<float> plot);
    void drawTransfer (juce::Graphics&, juce::Rectangle<float> area);
    void drawScope (juce::Graphics&, juce::Rectangle<float> area);
    float xForFrequency (float frequency, juce::Rectangle<float> plot) const;
    float frequencyForX (float x, juce::Rectangle<float> plot) const;
    int crossoverAt (juce::Point<float> position) const;
    void setCrossover (int index, float frequency);
    void drawBandChips (juce::Graphics&, juce::Rectangle<float> plot);

    SonolumiClipperAudioProcessor& processor;
    juce::dsp::FFT fft { 12 };
    juce::dsp::WindowingFunction<float> window { 4096, juce::dsp::WindowingFunction<float>::hann, true };
    std::array<float, 8192> fftData {};
    std::array<float, 8192> inputFftData {};
    std::array<float, 8192> clippedFftData {};
    static constexpr int spectrumBins = 512;
    std::array<float, spectrumBins> smoothedDb {};
    std::array<float, spectrumBins> inputDb {};
    std::array<float, spectrumBins> clippedDb {};
    std::array<float, spectrumBins> peakDb {};
    int peakHoldFrames = 0;
    float levelMeter = 0.0f;
    juce::Rectangle<float> lastPlot;
    int draggingCrossover = -1;
    int hoverCrossover = -1;
    juce::Point<float> crossoverDownPos;
    std::array<juce::Rectangle<float>, 8> bandChipRects {};

    // Scrolling output-scope history (peak envelope per column).
    static constexpr int scopeColumns = 480;
    static constexpr int scopeSampleCount = 65536;
    std::array<float, scopeSampleCount> scopeScratch {};
    std::array<float, scopeColumns> scopePeakTop {};
    std::array<float, scopeColumns> scopePeakBottom {};
    std::array<float, scopeColumns> heldClipTop {};
    std::array<float, scopeColumns> heldClipBottom {};
    double lastScopeTimeMs = 0.0;
    float lastClipThreshold = -999.0f;
    float lastThresholdSum = -999.0f;
};

class LedMeter final : public juce::Component,
                       private juce::Timer
{
public:
    LedMeter (SonolumiClipperAudioProcessor&, bool isInput);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    SonolumiClipperAudioProcessor& processor;
    bool input = true;
    std::array<float, 2> peakHoldDb { -72.0f, -72.0f };
    std::array<float, 2> levelDb { -72.0f, -72.0f };
};

class StatsPanel final : public juce::Component,
                         private juce::Timer
{
public:
    StatsPanel (SonolumiClipperAudioProcessor&, bool isInput);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    SonolumiClipperAudioProcessor& processor;
    bool input = true;

    static constexpr int historySize = 192;
    std::array<float, historySize> grHistory {};
    int historyWrite = 0;

    float peakDb = -72.0f;
    float rmsDb = -72.0f;
    float truePeakDb = -72.0f;
    float lufsI = -70.0f;
    float lufsS = -70.0f;
    float gr = 0.0f;
    float crest = 0.0f;
};

class BandStrip final : public juce::Component,
                        private juce::Timer
{
public:
    BandStrip (SonolumiClipperAudioProcessor&, int bandIndex);
    void paint (juce::Graphics&) override;
    void resized() override;

    void setBandActive (bool shouldBeActive);

private:
    void timerCallback() override;

    SonolumiClipperAudioProcessor& processor;
    int band = 0;
    bool active = true;

    juce::ComboBox modeBox;
    SonolumiSlider gainSlider;
    LitButton muteButton { "M" };
    LitButton soloButton { "S" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment;

    // Smoothed metering state (mirrors the input/output LED meters).
    float levelDb = -72.0f;
    float peakHoldDb = -72.0f;
    float grDb = 0.0f;
    bool lastMbOn = false;
};

} // namespace sonolumi