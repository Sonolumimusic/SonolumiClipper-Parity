#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace sonolumi
{

namespace ui
{
inline const juce::Colour background   { 0xff090d11 };
inline const juce::Colour panel        { 0xff121920 };
inline const juce::Colour panelLight   { 0xff1b242d };
inline const juce::Colour panelDark    { 0xff080b0e };
inline const juce::Colour metal        { 0xff2b333d };
inline const juce::Colour metalLight   { 0xff46515e };
inline const juce::Colour cyan         { 0xff63e8ff };
inline const juce::Colour cyanDim      { 0xff1c8fa8 };
inline const juce::Colour orange       { 0xffff9a3c };
inline const juce::Colour red          { 0xffff4e58 };
inline const juce::Colour text         { 0xffdbe9f2 };
inline const juce::Colour muted        { 0xff6f8796 };
inline const juce::Colour purple       { 0xff8f6bff };
inline const juce::Colour green        { 0xff8dffc4 };
}

class SonolumiLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    SonolumiLookAndFeel();
    ~SonolumiLookAndFeel() override = default;

    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    static juce::Font uiFont (float height, bool semiBold = false);
    static juce::Font logoFont (float height);
    static juce::Font monoFont (float height);

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SonolumiLookAndFeel)
};

} // namespace sonolumi
