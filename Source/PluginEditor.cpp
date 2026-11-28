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
    addAndMakeVisible (ceilingKnob);
    addAndMakeVisible (shapeKnob);
    addAndMakeVisible (stereoKnob);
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

    crossoverHint.setText ("",
                           juce::dontSendNotification);
    crossoverHint.setJustificationType (juce::Justification::centredLeft);
    crossoverHint.setFont (SonolumiLookAndFeel::monoFont (10.5f));
    crossoverHint.setColour (juce::Label::textColourId, ui::muted.withAlpha (0.65f));
    crossoverHint.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (crossoverHint);

    configureKnob (inputKnob, "Input gain");
    configureKnob (outputKnob, "Output gain");
    configureMiniKnob (ceilingKnob, "Clip ceiling");
    configureMiniKnob (shapeKnob, "Softness / shape");
    configureMiniKnob (stereoKnob, "Mid/side width");
    ceilingKnob.setColour (juce::Slider::rotarySliderFillColourId, ui::orange);
    shapeKnob.setColour (juce::Slider::rotarySliderFillColourId, ui::cyan);
    stereoKnob.setColour (juce::Slider::rotarySliderFillColourId, ui::purple);

    mixSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 14);
    mixSlider.setRange (0.0, 100.0, 0.01);
    mixSlider.setDoubleClickReturnValue (true, 100.0);
    mixSlider.setNumDecimalPlacesToDisplay (0);
    mixSlider.setTextValueSuffix (" %");
    addAndMakeVisible (mixSlider);

    addAndMakeVisible (presetBox);
    presetBox.addItemList (processor.getPresetNames(), 1);
    presetBox.setSelectedItemIndex (processor.getSelectedPreset(), juce::dontSendNotification);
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
    abButton.setTooltip ("Compare two parameter snapshots");
    abButton.onClick = [this]
    {
        processor.toggleAB();
        repaint();
    };

    addAndMakeVisible (linkButton);
    linkButton.setClickingTogglesState (true);
    linkButton.setTooltip ("Link input and output gain");

    addAndMakeVisible (bandButton);
    bandButton.setClickingTogglesState (true);
    bandButton.setTooltip ("Enable four-band clipping");

    addAndMakeVisible (modeBox);
    modeBox.addItemList (getClipModeNames(), 1);
    addAndMakeVisible (oversamplingBox);
    oversamplingBox.addItemList ({ "1x", "2x", "4x", "8x", "16x", "32x" }, 1);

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
        const auto fit = juce::jmin (1.0f,
                                     (float) workArea.getWidth() * 0.94f / 1280.0f,
                                     (float) workArea.getHeight() * 0.82f / 820.0f);
        const auto scale = juce::jlimit (0.5f, 1.0f, fit);
        setSize (juce::roundToInt (1280.0f * scale), juce::roundToInt (820.0f * scale));
    }

    setResizable (true, true);
    setResizeLimits (900, 577, 1920, 1230);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (1280.0 / 820.0);

    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::input, inputKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::output, outputKnob);
    ceilingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::ceiling, ceilingKnob);
    shapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::shape, shapeKnob);
    stereoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::stereo, stereoKnob);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, params::mix, mixSlider);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, params::mode, modeBox);
    oversamplingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, params::oversampling, oversamplingBox);
    msAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::midSide, msButton);
    deltaAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::delta, deltaButton);
    linkAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::link, linkButton);
    bandAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, params::multiband, bandButton);

    updatePhaseButton();
    startTimerHz (20);
}

SonolumiClipperAudioProcessorEditor::~SonolumiClipperAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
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

void SonolumiClipperAudioProcessorEditor::configureMiniKnob (juce::Slider& slider, const juce::String& tooltip)
{
    configureKnob (slider, tooltip);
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
    updatePhaseButton();

    if (auto* power = processor.apvts.getRawParameterValue (params::power))
        logo.setPowerState (power->load() > 0.5f);

    const auto multiband = processor.apvts.getRawParameterValue (params::multiband)->load() > 0.5f;
    for (auto& strip : bandStrips)
        strip->setBandActive (multiband);

    abButton.setButtonText (processor.isB() ? "B" : "A/B");
    repaint();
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
    swedenBadge.setBounds (header.removeFromLeft (S (180)));
    tagline.setBounds (header.removeFromRight (S (180)));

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

    // Logo centred in the space that remains between the two groups.
    logo.setBounds (bar);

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

    auto leftBottom = left.removeFromBottom (S (160));
    inputKnob.setBounds (leftBottom.removeFromTop (S (108)).reduced (S (4), 0));
    inputLabel.setBounds (leftBottom.removeFromTop (S (18)));
    leftBottom.removeFromTop (S (4));
    linkButton.setBounds (leftBottom.removeFromTop (S (28)).reduced (S (8), 0));

    right.removeFromTop (S (4));
    outputMeter.setBounds (right.removeFromTop (S (330)));
    right.removeFromTop (S (8));
    outputStats.setBounds (right.removeFromTop (S (150)));

    auto rightBottom = right.removeFromBottom (S (140));
    outputKnob.setBounds (rightBottom.removeFromTop (S (108)).reduced (S (4), 0));
    outputLabel.setBounds (rightBottom.removeFromTop (S (18)));


    infoOverlay.setBounds (getLocalBounds());

    // ---- Single vertical budget anchored on the LINK row; scales at every window size ----
    const int linkY = linkButton.getY();
    const int ctrlH = S (28);
    const int knobH = S (92);
    const int bandH = S (110);
    const int gap   = S (6);

    const int bandY = linkY - ctrlH - gap - knobH - gap - bandH;
    const int specH = bandY - gap - centre.getY();

    display.setBounds (juce::Rectangle<int> (centre.getX(), centre.getY(), centre.getWidth(), specH));

    // Four EQ band strips
    auto bandArea = juce::Rectangle<int> (centre.getX(), bandY, centre.getWidth(), bandH);
    auto bandHeader = bandArea.removeFromTop (S (18));
    crossoverHint.setBounds (bandHeader.withTrimmedLeft (S (8)).withTrimmedBottom (S (2)));
    const int stripGap = S (6);
    const int stripWidth = (bandArea.getWidth() - stripGap * 3) / 4;
    const int band4Centre = bandArea.getX() + 3 * stripWidth + stripGap * 3 + stripWidth / 2;
    for (int i = 0; i < 4; ++i)
    {
        bandStrips[(size_t) i]->setBounds (bandArea.removeFromLeft (stripWidth));
        if (i < 3) bandArea.removeFromLeft (stripGap);
    }

    // Bottom row on the LINK line: 4-BAND + OVERSAMPLE + MIX + SATURATION, evenly spaced.
    bandButton.setBounds (juce::Rectangle<int> (centre.getX(), linkY, S (92), ctrlH).reduced (S (8), 0));
    const int osW = S (150), mixW = S (300), satW = S (220), gW = S (22);
    const int groupW = osW + gW + mixW + gW + satW;
    const int groupX = centre.getCentreX() - groupW / 2;
    auto osArea = juce::Rectangle<int> (groupX, linkY, osW, S (38));
    oversamplingBox.setBounds (osArea.withHeight (S (30)).reduced (0, S (1)));
    oversamplingLabel.setBounds (osArea.withY (linkY - S (14)).withHeight (S (14)));
    auto mixArea = juce::Rectangle<int> (osArea.getRight() + gW, linkY, mixW, S (38));
    mixSlider.setBounds (mixArea.withHeight (S (38)));
    mixLabel.setBounds (mixArea.withY (linkY - S (14)).withHeight (S (14)));
    auto satArea = juce::Rectangle<int> (mixArea.getRight() + gW, linkY, satW, S (38));
    modeBox.setBounds (satArea.withHeight (S (30)).reduced (0, S (1)));
    modeLabel.setBounds (satArea.withY (linkY - S (14)).withHeight (S (14)));

    // Full-size CEILING / SHAPE / STEREO knobs in their own row, above the controls.
    const int knobW = S (88), knobGap = S (8);
    const int knobTotal = 3 * knobW + 2 * knobGap;
    const int knobX = juce::jmin (centre.getRight() - S (10) - knobTotal, band4Centre - knobTotal / 2);
    const int knobY = linkY - S (22) - gap - knobH;
    auto k1 = juce::Rectangle<int> (knobX, knobY, knobW, knobH);
    ceilingLabel.setBounds (k1.removeFromBottom (S (14)));
    ceilingKnob.setBounds (k1);
    auto k2 = juce::Rectangle<int> (knobX + knobW + knobGap, knobY, knobW, knobH);
    shapeLabel.setBounds (k2.removeFromBottom (S (14)));
    shapeKnob.setBounds (k2);
    auto k3 = juce::Rectangle<int> (knobX + 2 * (knobW + knobGap), knobY, knobW, knobH);
    stereoLabel.setBounds (k3.removeFromBottom (S (14)));
    stereoKnob.setBounds (k3);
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
}

} // namespace sonolumi

