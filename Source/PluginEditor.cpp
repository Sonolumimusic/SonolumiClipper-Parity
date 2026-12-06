#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"
#include "Presets.h"

#include <JuceHeader.h>

namespace sonolumi
{

SonolumiClipperAudioProcessorEditor::SonolumiClipperAudioProcessorEditor (SonolumiClipperAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      display (p),
      inputMeter (p, true),
      outputMeter (p, false),
      inputStats (p, true),
      outputStats (p, false)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);

    addAndMakeVisible (logo);
    logo.onPowerToggle = [this]
    {
        if (auto* parameter = processor.apvts.getParameter (params::power))
        {
            const auto current = processor.apvts.getRawParameterValue (params::power)->load();
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (current > 0.5f ? 0.0f : 1.0f));
        }
    };
    addAndMakeVisible (swedenBadge);
    addAndMakeVisible (tagline);
    addAndMakeVisible (display);
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);
    addAndMakeVisible (inputStats);
    addAndMakeVisible (outputStats);

    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (oversamplingSlider);
    addAndMakeVisible (ceilingSlider);
    addAndMakeVisible (shapeSlider);
    addAndMakeVisible (stereoSlider);
    addAndMakeVisible (mixSlider);

    for (auto* label : { &inputLabel, &outputLabel, &ceilingLabel, &shapeLabel,
                         &stereoLabel, &mixLabel, &modeLabel, &oversamplingLabel })
    {
        label->setJustificationType (juce::Justification::centred);
        label->setFont (SonolumiLookAndFeel::uiFont (9.0f, true));
        label->setColour (juce::Label::textColourId, ui::muted);
        addAndMakeVisible (label);
    }

    inputLabel.setText ("INPUT", juce::dontSendNotification);
    outputLabel.setText ("OUTPUT", juce::dontSendNotification);
    ceilingLabel.setText ("CEILING", juce::dontSendNotification);
    shapeLabel.setText ("SHAPE", juce::dontSendNotification);
    stereoLabel.setText ("STEREO", juce::dontSendNotification);
    mixLabel.setText ("MIX", juce::dontSendNotification);
    modeLabel.setText ("SATURATION", juce::dontSendNotification);
    oversamplingLabel.setText ("OVERSAMPLE", juce::dontSendNotification);
    // The two menus are self-explanatory; their captions would only crowd the row.
    modeLabel.setVisible (false);

    crossoverHint.setText ("",
                           juce::dontSendNotification);
    crossoverHint.setJustificationType (juce::Justification::centredLeft);
    crossoverHint.setFont (SonolumiLookAndFeel::monoFont (10.5f));
    crossoverHint.setColour (juce::Label::textColourId, ui::muted.withAlpha (0.65f));
    crossoverHint.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (crossoverHint);

    configureKnob (inputKnob, "Input gain");
    configureKnob (outputKnob, "Output gain");

    // Five centre knobs, each with its own accent colour.
    configureKnob (oversamplingSlider, "Oversampling factor");
    oversamplingSlider.setRange (0.0, 5.0, 1.0);
    oversamplingSlider.setDoubleClickReturnValue (true, 2.0);
    oversamplingSlider.textFromValueFunction = [] (double v)
    {
        static const char* names[] = { "1x", "2x", "4x", "8x", "16x", "32x" };
        return juce::String (names[juce::jlimit (0, 5, (int) std::lround (v))]);
    };
    oversamplingSlider.setColour (juce::Slider::rotarySliderFillColourId, ui::red);

    configureKnob (ceilingSlider, "Clip ceiling");
    ceilingSlider.setColour (juce::Slider::rotarySliderFillColourId, ui::orange);
    configureKnob (shapeSlider, "Softness / shape");
    shapeSlider.setColour (juce::Slider::rotarySliderFillColourId, ui::cyan);
    configureKnob (stereoSlider, "Mid/side width");
    stereoSlider.setColour (juce::Slider::rotarySliderFillColourId, ui::purple);

    configureKnob (mixSlider, "Dry / wet mix");
    mixSlider.setColour (juce::Slider::rotarySliderFillColourId, ui::green);
    mixSlider.setRange (0.0, 100.0, 0.01);
    mixSlider.setDoubleClickReturnValue (true, 100.0);
    mixSlider.setNumDecimalPlacesToDisplay (0);
    mixSlider.setTextValueSuffix (" %");
    addAndMakeVisible (mixSlider);

    addAndMakeVisible (presetBox);
    presetBox.addItemList (processor.getPresetNames(), 1);
    presetBox.setSelectedItemIndex (processor.getSelectedPreset(), juce::dontSendNotification);
    // Every session starts from Init; other presets are always one click away.
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    processor.selectPreset (0);
    presetBox.onChange = [this]
    {
        if (updatingPreset)
            return;

        const auto index = presetBox.getSelectedItemIndex();
        if (index >= 0)
            processor.selectPreset (index);

        updatePhaseButton();
    };

    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    prevButton.onClick = [this]
    {
        const auto count = processor.getNumPrograms();
        if (count <= 0)
            return;
        const auto index = (processor.getSelectedPreset() - 1 + count) % count;
        processor.selectPreset (index);
        updatePresetBox();
    if (++licenseTickCounter >= 20) { licenseTickCounter = 0; processor.getLicenseManager().refresh(); updateLicenseUI(); }
        updatePhaseButton();
    };
    nextButton.onClick = [this]
    {
        const auto count = processor.getNumPrograms();
        if (count <= 0)
            return;
        const auto index = (processor.getSelectedPreset() + 1) % count;
        processor.selectPreset (index);
        updatePresetBox();
    if (++licenseTickCounter >= 20) { licenseTickCounter = 0; processor.getLicenseManager().refresh(); updateLicenseUI(); }
        updatePhaseButton();
    };

    addAndMakeVisible (msButton);
    msButton.setClickingTogglesState (true);
    msButton.setTooltip ("Process mid and side independently");

    // Clicking the SONOLUMI AUDIO placquet opens the brief guide.
    tagline.onInfoToggle = [this]
    {
        if (infoOverlay.isVisible()) { infoOverlay.setVisible (false); tagline.infoLit = false; tagline.repaint(); }
        else { infoOverlay.setBounds (getLocalBounds()); infoOverlay.show(); }
    };
    addChildComponent (infoOverlay);
    infoOverlay.setVisible (false);
    infoOverlay.onLicence = [this]
    {
        licencePanel = std::make_unique<LicencePanel>();
        addAndMakeVisible (*licencePanel);
        licencePanel->setBounds (getLocalBounds());
        licencePanel->toFront (true);
        licencePanel->status.setText (licence.statusText(), juce::dontSendNotification);
        licencePanel->apply.onClick = [this]
        {
            const bool ok = licence.activate (licencePanel->key.getText().trim());
            licencePanel->status.setText (ok ? "Licence accepted." : licence.statusText(),
                                          juce::dontSendNotification);
        };
        licencePanel->close.onClick = [this]
        {
            removeChildComponent (licencePanel.get());
            licencePanel.reset();
        };
    };

    addAndMakeVisible (phaseButton);
    phaseButton.setClickingTogglesState (false);
    phaseButton.setTooltip ("Minimum phase / linear phase oversampling filter");
    phaseButton.onClick = [this]
    {
        if (auto* parameter = processor.apvts.getParameter (params::phase))
        {
            auto* raw = processor.apvts.getRawParameterValue (params::phase);
            const auto current = raw != nullptr ? (int) raw->load() : 0;
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (current == 0 ? 1.0f : 0.0f));
            updatePhaseButton();
        }
    };

    addAndMakeVisible (deltaButton);
    deltaButton.setClickingTogglesState (true);
    deltaButton.setTooltip ("Monitor only the clipped difference");

    addAndMakeVisible (abButton);
    abButton.setColour (juce::TextButton::buttonOnColourId, ui::cyan);
    abButton.setTooltip ("A/B holds two snapshots of all settings. Press to save the state you are leaving and switch to the other; the button shows B while the B snapshot is active.");
    abButton.onClick = [this]
    {
        processor.toggleAB();
        repaint();
    };

#if JUCE_STANDALONE_APPLICATION
    addAndMakeVisible (importButton);
    addAndMakeVisible (exportButton);
    for (auto* b : { &playButton, &pauseButton, &stopButton, &loopButton })
        addAndMakeVisible (b);
    addAndMakeVisible (importLabel);
    importLabel.setFont (SonolumiLookAndFeel::monoFont (9.0f));
    importLabel.setColour (juce::Label::textColourId, ui::muted);
    importLabel.setJustificationType (juce::Justification::centred);
    importButton.setTooltip ("Import a WAV or MP3 and play it through the clipper (standalone only)");
    playButton.onClick   = [this] { processor.setStandalonePlaying (true); };
    pauseButton.onClick  = [this] { processor.setStandalonePlaying (false); };
    stopButton.onClick   = [this] { processor.restartStandalone(); };
    loopButton.setClickingTogglesState (false);
    loopButton.onClick   = [this] { processor.setStandaloneLoop (! processor.isStandaloneLooping()); };

    importButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (
            "Import audio — WAV or MP3", juce::File {}, "*.wav;*.mp3;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (file.exists() && processor.loadStandaloneAudio (file))
                {
                    importLabel.setText (file.getFileName(), juce::dontSendNotification);
                    repaint();
                }
            });
    };

    exportButton.onClick = [this]
    {
        if (! processor.isStandaloneAudioLoaded())
            return;
        chooser = std::make_unique<juce::FileChooser> (
            "Export processed audio — 24-bit WAV", juce::File {}, "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.getFileExtension().isEmpty())
                    file = file.withFileExtension ("wav");
                if (file.exists() && ! juce::AlertWindow::showOkCancelBox (
                        juce::AlertWindow::WarningIcon, "Overwrite file",
                        "Replace " + file.getFileName() + "?", "Yes", "No", nullptr, nullptr))
                    return;
                if (! processor.exportStandaloneAudio (file))
                    juce::AlertWindow::showMessageBoxAsync (
                        juce::AlertWindow::WarningIcon, "Export failed",
                        "The processed WAV could not be written.");
            });
    };
#endif

    addAndMakeVisible (linkButton);
    linkButton.setClickingTogglesState (true);
    linkButton.setTooltip ("Link input and output gain");

    addAndMakeVisible (bandButton);
    bandButton.setClickingTogglesState (true);
    bandButton.setTooltip ("Enable four-band EQ clipping");

    addAndMakeVisible (modeBox);
    modeBox.addItemList (getClipModeNames(), 1);
    // Oversampling is now the fifth knob; the dropdown is hidden but kept for state compatibility.
    oversamplingBox.setVisible (false);

    for (int i = 0; i < 4; ++i)
    {
        bandStrips[(size_t) i] = std::make_unique<BandStrip> (processor, i);
        addAndMakeVisible (*bandStrips[(size_t) i]);
    }

    for (auto& screw : screws)
    {
        screw = std::make_unique<Screw>();
        addAndMakeVisible (*screw);
    }

    addAndMakeVisible (leftHandle);
    addAndMakeVisible (rightHandle);

    {
        const auto* displayInfo = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const auto workArea = displayInfo != nullptr ? displayInfo->userBounds.toNearestInt()
                                                     : juce::Rectangle<int> (0, 0, 1280, 800);
        // Work-area bounds are physical pixels; component sizes are logical points.
        const auto dpi = displayInfo != nullptr ? (float) displayInfo->scale : 1.0f;
        const auto fit = juce::jmin (1.0f,
                                     (float) workArea.getWidth() * 0.94f / (1280.0f * dpi),
                                     (float) workArea.getHeight() * 0.82f / (820.0f * dpi));
        const auto scale = juce::jlimit (0.5f, 1.0f, fit);
        setSize (juce::roundToInt (1280.0f * scale), juce::roundToInt (820.0f * scale));
    }

    setResizable (true, true);
    setResizeLimits (760, 490, 1920, 1230);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (1280.0 / 820.0);

    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::input, inputKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::output, outputKnob);
    ceilingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::ceiling, ceilingSlider);
    shapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::shape, shapeSlider);
    stereoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::stereo, stereoSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::mix, mixSlider);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, params::mode, modeBox);
    oversamplingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::oversampling, oversamplingSlider);
    msAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::midSide, msButton);
    deltaAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::delta, deltaButton);
    linkAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::link, linkButton);
    bandAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::multiband, bandButton);

    // Store each knob's factory default so a plain left click restores it.
    const auto rememberDefault = [this] (juce::Slider& slider, const char* id)
    {
        if (auto* parameter = processor.apvts.getParameter (id))
            if (auto* sonolumi = dynamic_cast<SonolumiSlider*> (&slider))
                sonolumi->setResetValue (parameter->convertFrom0to1 (parameter->getDefaultValue()));
    };
    rememberDefault (inputKnob, params::input);
    rememberDefault (outputKnob, params::output);
    rememberDefault (oversamplingSlider, params::oversampling);
    rememberDefault (ceilingSlider, params::ceiling);
    rememberDefault (shapeSlider, params::shape);
    rememberDefault (stereoSlider, params::stereo);
    rememberDefault (mixSlider, params::mix);

    addAndMakeVisible (powerDimmer);
    powerDimmer.toFront (true);
    powerDimmer.setVisible (false);

    sonolumiSiteButton.setButtonText ("LUMI & GURU | www.sonolumi.com");
    sonolumiSiteButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xcc081220));
    sonolumiSiteButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9fd8ff));
    sonolumiSiteButton.setTooltip ("Explore Sonolumi LUMI & Sonolumi GURU at http://www.sonolumi.com");
    sonolumiSiteButton.onClick = [] { juce::URL (LicenseConfig::kPurchaseUrl).launchInDefaultBrowser(); };
    addAndMakeVisible (sonolumiSiteButton);
    licensePillButton.setTooltip ("View trial status or activate your Sonolumi Clipper license.");
    licensePillButton.onClick = [this] { if (licenseOverlay) { licenseOverlay->setWelcomeMode (false); licenseOverlay->setVisible (true); licenseOverlay->toFront (true); } };
    addAndMakeVisible (licensePillButton);
    licenseOverlay = std::make_unique<LicenseOverlay> (processor.getLicenseManager());
    licenseOverlay->onUnlocked = [this] { updateLicenseUI(); }; licenseOverlay->onDismiss = [this] { updateLicenseUI(); };
    addChildComponent (*licenseOverlay);
    auto& initLm = processor.getLicenseManager();
    if (initLm.getState() == LicenseState::TrialExpired || initLm.shouldShowWelcomePrompt()) {
        licenseOverlay->setWelcomeMode (initLm.getState() != LicenseState::TrialExpired);
        licenseOverlay->setVisible (true); licenseOverlay->toFront (true);
    }
    updateLicenseUI();
    updatePhaseButton();
    startTimerHz (20);
}

SonolumiClipperAudioProcessorEditor::~SonolumiClipperAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

SonolumiClipperAudioProcessorEditor::LicencePanel::LicencePanel()
{
    title.setText ("SONOLUMI CLIPPER — LICENCE", juce::dontSendNotification);
    title.setFont (SonolumiLookAndFeel::uiFont (16.0f, true));
    title.setColour (juce::Label::textColourId, ui::orange);
    addAndMakeVisible (title);

    status.setFont (SonolumiLookAndFeel::monoFont (12.0f));
    status.setColour (juce::Label::textColourId, ui::text);
    status.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (status);

    key.setColour (juce::TextEditor::backgroundColourId, ui::panelDark);
    key.setColour (juce::TextEditor::textColourId, ui::text);
    key.setColour (juce::TextEditor::outlineColourId, ui::cyanDim.withAlpha (0.6f));
    addAndMakeVisible (key);

    for (auto* b : { &apply, &close })
    {
        b->setColour (juce::TextButton::buttonColourId, ui::panelLight);
        b->setColour (juce::TextButton::textColourOffId, ui::text);
        addAndMakeVisible (b);
    }
}

void SonolumiClipperAudioProcessorEditor::LicencePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.88f));
    auto card = getLocalBounds().toFloat().reduced (60.0f, 90.0f);
    g.setColour (ui::panelDark); g.fillRoundedRectangle (card, 12.0f);
    g.setColour (ui::cyanDim.withAlpha (0.8f)); g.drawRoundedRectangle (card, 12.0f, 1.4f);
}

void SonolumiClipperAudioProcessorEditor::LicencePanel::resized()
{
    auto card = getLocalBounds().reduced (60, 90);
    title.setBounds (card.removeFromTop (40));
    status.setBounds (card.removeFromTop (80));
    key.setBounds (card.removeFromTop (36).reduced (0, 4));
    card.removeFromTop (12);
    apply.setBounds (card.removeFromLeft (120).withHeight (32));
    card.removeFromLeft (12);
    close.setBounds (card.removeFromLeft (120).withHeight (32));
}

void SonolumiClipperAudioProcessorEditor::configureKnob (juce::Slider& slider, const juce::String& tooltip)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTooltip (tooltip);
    slider.setDoubleClickReturnValue (true, 0.0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, ui::cyan);
}

void SonolumiClipperAudioProcessorEditor::updatePresetBox()
{
    const auto index = processor.getSelectedPreset();
    if (presetBox.getSelectedItemIndex() != index)
    {
        updatingPreset = true;
        presetBox.setSelectedItemIndex (index, juce::dontSendNotification);
        updatingPreset = false;
    }
}

void SonolumiClipperAudioProcessorEditor::updatePhaseButton()
{
    const auto phase = (int) processor.apvts.getRawParameterValue (params::phase)->load();
    phaseButton.setButtonText (phase == 0 ? "PHASE" : "PHASE");
    phaseButton.setToggleState (phase == 1, juce::dontSendNotification);
    phaseButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
}

void SonolumiClipperAudioProcessorEditor::timerCallback()
{
    updatePresetBox();
    if (++licenseTickCounter >= 20) { licenseTickCounter = 0; processor.getLicenseManager().refresh(); updateLicenseUI(); }
    updatePhaseButton();

    bool powerOn = true;
    if (auto* power = processor.apvts.getRawParameterValue (params::power))
        powerOn = power->load() > 0.5f;
    if (powerOn != lastPowerOn)
    {
        lastPowerOn = powerOn;
        logo.setPowerState (powerOn);
        powerDimmer.setVisible (! powerOn);
        repaint();
    }

    const auto abText = processor.isB() ? "B" : "A/B";
    if (abButton.getButtonText() != abText)
        abButton.setButtonText (abText);
    abButton.setToggleState (processor.isB(), juce::dontSendNotification);

#if JUCE_STANDALONE_APPLICATION
    loopButton.setToggleState (processor.isStandaloneLooping(), juce::dontSendNotification);
#endif
}

void SonolumiClipperAudioProcessorEditor::updateLicenseUI()
{
    auto& lm = processor.getLicenseManager();
    const auto st = lm.getState();
    if (st == LicenseState::Licensed) { licensePillButton.setButtonText ("LICENSED"); licensePillButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xd8133a2c)); licensePillButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff8fe6c0)); }
    else if (st == LicenseState::TrialActive) { licensePillButton.setButtonText ("TRIAL: " + juce::String (lm.getTrialDaysRemaining()) + "D LEFT"); licensePillButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xd810233a)); licensePillButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9fd8ff)); }
    else { licensePillButton.setButtonText ("TRIAL ENDED"); licensePillButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xd84a1822)); licensePillButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffffb4c0)); if (licenseOverlay && ! licenseOverlay->isVisible()) { licenseOverlay->setWelcomeMode (false); licenseOverlay->setVisible (true); licenseOverlay->toFront (true); } }
    if (licenseOverlay && licenseOverlay->isVisible()) licenseOverlay->syncFromManager();
}
void SonolumiClipperAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto s = uiScale;
    auto r = getLocalBounds().toFloat();

    juce::ColourGradient outer (ui::metal, 0.0f, 0.0f, ui::background, 0.0f, r.getBottom(), false);
    outer.addColour (0.35, ui::panel);
    g.setGradientFill (outer);
    g.fillRect (r);

    // Brushed-metal vertical texture.
    const auto step = juce::jmax (2, juce::roundToInt (3.0f * s));
    for (int x = 0; x < getWidth(); x += step)
    {
        const auto hash = std::sin ((float) x * 12.9898f) * 43758.5453f;
        const auto grain = hash - std::floor (hash);
        g.setColour (juce::Colours::white.withAlpha (0.004f + 0.012f * grain));
        g.drawVerticalLine (x, 0.0f, r.getBottom());
    }

    // Fine horizontal grain.
    for (int y = 0; y < getHeight(); y += 3)
    {
        const auto hash = std::sin ((float) y * 78.233f) * 12345.6789f;
        const auto grain = hash - std::floor (hash);
        g.setColour (juce::Colours::black.withAlpha (0.02f + 0.03f * grain));
        g.drawHorizontalLine (y, 0.0f, r.getRight());
    }

    auto frame = r.reduced (3.0f * s);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (frame, 11.0f * s, 2.0f * s);
    g.setColour (ui::metalLight.withAlpha (0.25f));
    g.drawRoundedRectangle (frame.reduced (2.0f * s), 9.0f * s, 1.0f * s);

    // Header and footer rails.
    g.setColour (ui::panelDark.withAlpha (0.72f));
    g.fillRect (0.0f, 68.0f * s, (float) getWidth(), 2.0f * s);
    g.setColour (ui::cyan.withAlpha (0.28f));
    g.fillRect (0.0f, 70.0f * s, (float) getWidth(), 1.0f * s);
    g.setColour (ui::panelDark.withAlpha (0.8f));
    g.fillRect (0.0f, (float) getHeight() - 25.0f * s, (float) getWidth(), 25.0f * s);

    // Side rails.
    auto leftRail = juce::Rectangle<float> (18.0f * s, 86.0f * s, 112.0f * s, (float) getHeight() - 126.0f * s);
    auto rightRail = leftRail.translated ((float) getWidth() - 260.0f * s, 0.0f);
    for (auto rail : { leftRail, rightRail })
    {
        juce::ColourGradient railGradient (ui::panelLight.withAlpha (0.5f), rail.getX(), rail.getY(),
                                           ui::panelDark.withAlpha (0.6f), rail.getRight(), rail.getBottom(), false);
        g.setGradientFill (railGradient);
        g.fillRoundedRectangle (rail, 9.0f * s);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (rail, 9.0f * s, 1.0f * s);
    }

    // Main console recess.
    auto console = juce::Rectangle<float> (148.0f * s, 84.0f * s,
                                           (float) getWidth() - 296.0f * s,
                                           (float) getHeight() - 124.0f * s);
    juce::ColourGradient recess (ui::background.withAlpha (0.62f), console.getX(), console.getY(),
                                 ui::panel.withAlpha (0.30f), console.getX(), console.getBottom(), false);
    g.setGradientFill (recess);
    g.fillRoundedRectangle (console, 10.0f * s);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (console, 10.0f * s, 1.5f * s);
    g.setColour (ui::cyanDim.withAlpha (0.20f));
    g.drawRoundedRectangle (console.reduced (1.5f * s), 9.0f * s, 0.9f * s);
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.drawRoundedRectangle (console.reduced (3.0f * s), 8.0f * s, 0.8f * s);

    // Footer copy.
    g.setFont (SonolumiLookAndFeel::monoFont (9.0f * s));
    g.setColour (ui::muted);
    g.drawText ("SONOLUMI AUDIO  /  SOUND 2 LIGHT",
                juce::Rectangle<float> (24.0f * s, (float) getHeight() - 21.0f * s, 420.0f * s, 14.0f * s),
                juce::Justification::centredLeft, false);
    g.setColour (ui::cyanDim.withAlpha (0.75f));
    g.drawText ("PARITY CLIP ENGINE  /  V1.0",
                juce::Rectangle<float> ((float) getWidth() - 340.0f * s, (float) getHeight() - 21.0f * s,
                                        316.0f * s, 14.0f * s),
                juce::Justification::centredRight, false);

    // Edge vignette for depth.
    juce::ColourGradient vignette (juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                   juce::Colours::black.withAlpha (0.34f), r.getCentreX(), r.getY(), true);
    g.setGradientFill (vignette);
    g.fillRect (r);
}

void SonolumiClipperAudioProcessorEditor::resized()
{
    if (bandStrips[0] == nullptr || screws[0] == nullptr)
        return;

    uiScale = (float) getWidth() / 1280.0f;
    const auto S = [this] (float v) { return juce::roundToInt (v * uiScale); };

    auto header = getLocalBounds().removeFromTop (S (70)).reduced (S (10), S (7));
    const int plaqueW = S (180);
    const auto plaqueBounds = header.removeFromLeft (plaqueW);
    swedenBadge.setBounds (plaqueBounds);
    tagline.setBounds (header.removeFromRight (plaqueW));

    // Symmetrical header: equal margins for the preset group (left) and mode buttons (right).
    const int margin = S (22);
    auto bar = header.reduced (margin, 0).withTrimmedTop (S (9)).withTrimmedBottom (S (9));
    const int presetW = S (198) + S (4) + S (26);
    const int buttonW = S (70) + S (6) + S (70);
    auto presetArea = bar.removeFromLeft (presetW);
    presetBox.setBounds (presetArea.removeFromLeft (S (198)));
    presetArea.removeFromLeft (S (4));
    auto arrowStack = presetArea.withWidth (S (26));
    prevButton.setBounds (arrowStack.removeFromTop (arrowStack.getHeight() / 2).reduced (0, 1));
    nextButton.setBounds (arrowStack.reduced (0, 1));

    auto btnArea = bar.removeFromRight (buttonW);
    auto stackPair = [] (juce::Rectangle<int> slot, juce::Button& upper, juce::Button& lower)
    { auto h = slot.getHeight() / 2; upper.setBounds (slot.removeFromTop (h).reduced (0, 1)); lower.setBounds (slot.reduced (0, 1)); };
    stackPair (btnArea.removeFromLeft (S (70)), deltaButton, abButton);
    btnArea.removeFromLeft (S (6));
    stackPair (btnArea.withWidth (S (70)), msButton, phaseButton);

    // Logo plaque matches the combined width of the two side placquettes and is
    // centred between the preset and mode groups.
    logo.setBounds (juce::Rectangle<int> (bar.getCentreX() - plaqueW,
                                          plaqueBounds.getY(), plaqueW * 2,
                                          plaqueBounds.getHeight()));

    auto area = getLocalBounds();
    area.removeFromTop (S (74));
    area.removeFromBottom (S (30));
    auto content = area.reduced (S (22), S (8));

    auto left = content.removeFromLeft (S (112));
    auto right = content.removeFromRight (S (112));
    auto centre = content.reduced (S (14), 0);

    left.removeFromTop (S (4));
    inputMeter.setBounds (left.removeFromTop (S (330)));
    left.removeFromTop (S (8));
    inputStats.setBounds (left.removeFromTop (S (150)));

    auto leftBottom = left.removeFromBottom (S (164));
    bandButton.setBounds (leftBottom.removeFromTop (S (30)).reduced (S (4), 0));
    leftBottom.removeFromTop (S (4));
    inputKnob.setBounds (leftBottom.removeFromTop (S (104)).reduced (S (4), 0));
    inputLabel.setBounds (leftBottom.removeFromTop (S (18)));

    right.removeFromTop (S (4));
    outputMeter.setBounds (right.removeFromTop (S (330)));
    right.removeFromTop (S (8));
    outputStats.setBounds (right.removeFromTop (S (150)));

    auto rightBottom = right.removeFromBottom (S (164));
    linkButton.setBounds (rightBottom.removeFromTop (S (30)).reduced (S (8), 0));
    rightBottom.removeFromTop (S (4));
    outputKnob.setBounds (rightBottom.removeFromTop (S (104)).reduced (S (4), 0));
    outputLabel.setBounds (rightBottom.removeFromTop (S (18)));


    infoOverlay.setBounds (getLocalBounds());
    powerDimmer.setBounds (getLocalBounds());
    powerDimmer.setKeepLitArea (logo.getBounds());

    // ---- Centre console: one top-down vertical budget that scales at every size ----
    const int specH = S (376);
    const int bandH = S (150);
    const int knobRowH = S (142);
    const int gap1  = S (10);
    const int gap2  = S (14);

    int cy = centre.getY();

    // Spectrum analyzer.
    display.setBounds (juce::Rectangle<int> (centre.getX(), cy, centre.getWidth(), specH));
    cy += specH + gap1;

    // Four EQ band strips, each with a real level + GR meter.
    auto bandArea = juce::Rectangle<int> (centre.getX(), cy, centre.getWidth(), bandH);
    auto bandHeader = bandArea.removeFromTop (S (18));
    crossoverHint.setBounds (bandHeader.withTrimmedLeft (S (8)).withTrimmedBottom (S (2)));
    const int stripGap = S (8);
    const int stripWidth = (bandArea.getWidth() - stripGap * 3) / 4;
    for (int i = 0; i < 4; ++i)
    {
        bandStrips[(size_t) i]->setBounds (bandArea.removeFromLeft (stripWidth));
        if (i < 3) bandArea.removeFromLeft (stripGap);
    }
    cy += bandH + gap2;

    // EQ toggle sits under BAND 1, just right of centre; SATURATION sits under
    // BAND 4 beside LINK in the right rail.
    oversamplingBox.setBounds (juce::Rectangle<int> (0, 0, 0, 0));

    // Five centre knobs, MIX in the middle and 15% larger than the others.
    const int kW = S (96), kMixW = S (152), kGap = S (20);
    const int kSmallH = S (100), kMixH = S (126);
    const int kTotal = 4 * kW + kMixW + 4 * kGap;
    const int kX = centre.getCentreX() - kTotal / 2;

#if JUCE_STANDALONE_APPLICATION
    // IMPORT sits between the INPUT knob and the OVERSAMPLE knob.
    importButton.setBounds (juce::Rectangle<int> (centre.getX() + S (26),
                                                  cy + (knobRowH - S (34)) / 2,
                                                  S (110), S (34)));
    // A centred icon row above IMPORT; EXPORT is the same size directly below.
    const int iconW = S (22);
    const int iconGap = S (4);
    const int iconTotal = 4 * iconW + 3 * iconGap;
    const int iconX = importButton.getBounds().getCentreX() - iconTotal / 2;
    const int iconY = importButton.getY() - iconW - S (6);
    playButton.setBounds  (iconX, iconY, iconW, iconW);
    pauseButton.setBounds (iconX + iconW + iconGap, iconY, iconW, iconW);
    stopButton.setBounds  (iconX + 2 * (iconW + iconGap), iconY, iconW, iconW);
    loopButton.setBounds  (iconX + 3 * (iconW + iconGap), iconY, iconW, iconW);

    exportButton.setBounds (importButton.getX(), importButton.getBottom() + S (4),
                            importButton.getWidth(), importButton.getHeight());

    importLabel.setBounds (juce::Rectangle<int> (centre.getX() + S (10),
                                                 exportButton.getBottom() + S (2),
                                                 S (142), S (14)));
#endif
    const auto putKnob = [S, cy, knobRowH] (int x, int w, int h,
                                               juce::Label& label, juce::Slider& knob)
    {
        const int top = cy + (knobRowH - h - S (16)) / 2;
        knob.setBounds (juce::Rectangle<int> (x, top, w, h));
        label.setBounds (juce::Rectangle<int> (x, top + h, w, S (16)));
    };
    int x = kX;
    putKnob (x, kW, kSmallH, oversamplingLabel, oversamplingSlider);           x += kW + kGap;
    putKnob (x, kW, kSmallH, ceilingLabel, ceilingSlider);                     x += kW + kGap;
    putKnob (x, kMixW, kMixH, mixLabel, mixSlider);                         x += kMixW + kGap;
    putKnob (x, kW, kSmallH, stereoLabel, stereoSlider);                       x += kW + kGap;
    putKnob (x, kW, kSmallH, shapeLabel, shapeSlider);                         x += kW + kGap;

    // SATURATION is centred vertically on the SHAPE knob, between it and OUTPUT.
    modeBox.setBounds (juce::Rectangle<int> (x + S (12), cy + (knobRowH - S (30)) / 2,
                                             S (140), S (30)));
    const auto screwSize = S (14);
    const std::array<juce::Point<int>, 8> screwPositions {
        juce::Point<int> { S (10), S (10) }, { getWidth() - S (24), S (10) },
        { S (10), S (80) }, { getWidth() - S (24), S (80) },
        { S (10), getHeight() - S (38) }, { getWidth() - S (24), getHeight() - S (38) },
        { S (10), getHeight() - S (66) }, { getWidth() - S (24), getHeight() - S (66) }
    };

    for (size_t i = 0; i < screws.size(); ++i)
        screws[i]->setBounds (screwPositions[i].x, screwPositions[i].y, screwSize, screwSize);

    leftHandle.setBounds (S (3), S (96), S (11), getHeight() - S (192));
    rightHandle.setBounds (getWidth() - S (14), S (96), S (11), getHeight() - S (192));
    licensePillButton.setBounds (getWidth() - S (166), getHeight() - S (26), S (132), S (22));
    sonolumiSiteButton.setBounds (getWidth() - S (390), getHeight() - S (26), S (216), S (22));
    if (licenseOverlay) licenseOverlay->setBounds (getLocalBounds());
}

} // namespace sonolumi

