// Headless proof of requirement: knobs + sliders get brighter ("lit") the
// higher their value. Renders offscreen, measures total pixel brightness.
#include <JuceHeader.h>
#include "LookAndFeel.h"

using namespace sonolumi;

static double brightness (const juce::Image& img)
{
    double sum = 0.0;
    for (int y = 0; y < img.getHeight(); ++y)
        for (int x = 0; x < img.getWidth(); ++x)
        {
            const auto c = img.getPixelAt (x, y);
            sum += (double) c.getBrightness() * (double) c.getAlpha() / 255.0;
        }
    return sum;
}

static juce::Image renderRotary (SonolumiLookAndFeel& lnf, juce::Slider& s, float pos)
{
    juce::Image img (juce::Image::ARGB, 80, 80, true);
    juce::Graphics g (img);
    lnf.drawRotarySlider (g, 0, 0, 80, 80, pos, 4.0f, 8.5f, s);
    return img;
}

static juce::Image renderLinear (SonolumiLookAndFeel& lnf, juce::Slider& s, float pos01)
{
    juce::Image img (juce::Image::ARGB, 160, 40, true);
    juce::Graphics g (img);
    const float px = 8.0f + pos01 * (160.0f - 16.0f); // JUCE inner track span
    lnf.drawLinearSlider (g, 0, 0, 160, 40, px, 0.0f, 0.0f, juce::Slider::LinearHorizontal, s);
    return img;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    SonolumiLookAndFeel lnf;

    juce::Slider rot;
    rot.setSliderStyle (juce::Slider::Rotary);
    rot.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (245, 150, 40));

    juce::Slider lin;
    lin.setSliderStyle (juce::Slider::LinearHorizontal);
    lin.setColour (juce::Slider::trackColourId, juce::Colour::fromRGB (245, 150, 40));

    const double kLo = brightness (renderRotary (lnf, rot, 0.0f));
    const double kHi = brightness (renderRotary (lnf, rot, 1.0f));
    const double sLo = brightness (renderLinear (lnf, lin, 0.0f));
    const double sHi = brightness (renderLinear (lnf, lin, 1.0f));

    std::printf ("Rotary knob   brightness min=%.3f max=%.3f -> %s\n", kLo, kHi, kHi > kLo ? "PASS" : "FAIL");
    std::printf ("Linear slider brightness min=%.3f max=%.3f -> %s\n", sLo, sHi, sHi > sLo ? "PASS" : "FAIL");

    const bool ok = (kHi > kLo) && (sHi > sLo);
    std::printf ("LUMINOSITY RESPONSE: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
