#include "LookAndFeel.h"
#include <JuceHeader.h>

namespace sonolumi
{

namespace
{
struct FontAssets
{
    FontAssets()
    {
        montserratMedium = juce::Typeface::createSystemTypefaceFor (
            BinaryData::MontserratMedium_ttf, BinaryData::MontserratMedium_ttfSize);
        montserratSemiBold = juce::Typeface::createSystemTypefaceFor (
            BinaryData::MontserratSemiBold_ttf, BinaryData::MontserratSemiBold_ttfSize);
        rajdhaniMedium = juce::Typeface::createSystemTypefaceFor (
            BinaryData::RajdhaniMedium_ttf, BinaryData::RajdhaniMedium_ttfSize);
        rajdhaniSemiBold = juce::Typeface::createSystemTypefaceFor (
            BinaryData::RajdhaniSemiBold_ttf, BinaryData::RajdhaniSemiBold_ttfSize);
        michroma = juce::Typeface::createSystemTypefaceFor (
            BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
    }

    juce::Typeface::Ptr montserratMedium, montserratSemiBold;
    juce::Typeface::Ptr rajdhaniMedium, rajdhaniSemiBold;
    juce::Typeface::Ptr michroma;
};

FontAssets& fonts()
{
    static FontAssets assets;
    return assets;
}

juce::Font makeFont (const juce::Typeface::Ptr& typeface, float height)
{
    return juce::Font (juce::FontOptions (typeface).withHeight (height));
}

juce::Point<float> pointOnCircle (juce::Point<float> centre, float radius, float angle)
{
    return { centre.x + std::sin (angle) * radius,
             centre.y - std::cos (angle) * radius };
}
} // namespace

SonolumiLookAndFeel::SonolumiLookAndFeel()
{
    setDefaultSansSerifTypeface (fonts().montserratMedium);
    setColour (juce::Label::textColourId, ui::text);
    setColour (juce::TextButton::buttonColourId, ui::panelLight);
    setColour (juce::TextButton::buttonOnColourId, ui::cyanDim);
    setColour (juce::TextButton::textColourOffId, ui::text);
    setColour (juce::TextButton::textColourOnId, ui::background);
    setColour (juce::ComboBox::backgroundColourId, ui::panelDark);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::ComboBox::outlineColourId, ui::cyanDim.withAlpha (0.6f));
    setColour (juce::ComboBox::arrowColourId, ui::cyan);
    setColour (juce::PopupMenu::backgroundColourId, ui::panel);
    setColour (juce::PopupMenu::textColourId, ui::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::cyanDim);
    setColour (juce::PopupMenu::highlightedTextColourId, ui::background);
    setColour (juce::Slider::rotarySliderFillColourId, ui::cyan);
    setColour (juce::Slider::rotarySliderOutlineColourId, ui::metal);
    setColour (juce::Slider::thumbColourId, ui::cyan);
    setColour (juce::Slider::trackColourId, ui::cyanDim);
    setColour (juce::Slider::backgroundColourId, ui::panelDark);
    setColour (juce::Slider::textBoxTextColourId, ui::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ToggleButton::textColourId, ui::text);
    setColour (juce::ToggleButton::tickColourId, ui::cyan);
    setColour (juce::ToggleButton::tickDisabledColourId, ui::muted);
}

juce::Font SonolumiLookAndFeel::uiFont (float height, bool semiBold)
{
    return makeFont (semiBold ? fonts().montserratSemiBold : fonts().montserratMedium, height);
}

juce::Font SonolumiLookAndFeel::logoFont (float height)
{
    return makeFont (fonts().michroma, height);
}

juce::Font SonolumiLookAndFeel::monoFont (float height)
{
    return makeFont (fonts().rajdhaniSemiBold, height);
}

juce::Font SonolumiLookAndFeel::getLabelFont (juce::Label& label)
{
    return uiFont (juce::jmax (10.0f, label.getFont().getHeight()));
}

juce::Font SonolumiLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return uiFont (juce::jlimit (10.0f, 16.0f, buttonHeight * 0.38f), true);
}

juce::Font SonolumiLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return uiFont (13.0f);
}

juce::Font SonolumiLookAndFeel::getPopupMenuFont()
{
    return uiFont (14.0f);
}

void SonolumiLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                            juce::Slider& slider)
{
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto size = juce::jmax (8.0f, juce::jmin (area.getWidth(), area.getHeight()) - 6.0f);
    const auto bounds = juce::Rectangle<float> (size, size).withCentre (area.getCentre());
    const auto radius = size * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto hover = slider.isMouseOver() ? 1.0f : 0.0f;
    const auto energy = juce::jlimit (0.0f, 1.0f, sliderPos);

    // Soft drop shadow under the knob.
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.05f * (float) i));
        g.fillEllipse (bounds.translated (0.0f, radius * 0.06f * (float) i)
                                 .expanded (radius * 0.02f * (float) i));
    }

    // (No outer glow; luminosity stays inside the knob territory.)

    // Metal outer ring.
    juce::ColourGradient ring (ui::metalLight, centre.x - radius * 0.5f, centre.y - radius * 0.75f,
                               ui::panelDark, centre.x + radius * 0.7f, centre.y + radius * 0.8f, false);
    ring.addColour (0.35, ui::metal);
    ring.addColour (0.72, ui::panelDark.brighter (0.15f));
    g.setGradientFill (ring);
    g.fillEllipse (bounds);

    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawEllipse (bounds.reduced (0.5f), 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (bounds.reduced (1.6f), 0.9f);

    // Tick ring outside the track.
    const auto tickOuter = radius - 1.5f;
    const auto tickInner = radius - 5.0f;
    for (int i = 0; i < 15; ++i)
    {
        const auto t = (float) i / 14.0f;
        const auto a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const auto p1 = pointOnCircle (centre, tickInner, a);
        const auto p2 = pointOnCircle (centre, tickOuter, a);
        const auto lit = t <= sliderPos + 0.001f;
        g.setColour (lit ? accent.withAlpha (0.15f + 0.75f * energy) : ui::muted.withAlpha (0.30f));
        g.drawLine ({ p1, p2 }, lit ? 1.4f : 1.0f);
    }

    // Recessed groove.
    const auto arcRadius = radius - 9.0f;
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (ui::background.withAlpha (0.9f));
    g.strokePath (track, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Lit arc with bloom.
    juce::Path lit;
    lit.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (accent.withAlpha (0.05f + 0.18f * energy + 0.08f * hover));
    g.strokePath (lit, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour (accent.brighter (0.55f).withAlpha (0.12f + 1.0f * energy));
    g.strokePath (lit, juce::PathStrokeType (4.2f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::white.withAlpha (0.05f + 0.95f * energy));
    g.strokePath (lit, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Glowing arc tip.
    const auto arcEnd = pointOnCircle (centre, arcRadius, angle);
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (accent.brighter (0.55f).withAlpha ((0.006f + 0.20f * energy) * (float) i));
        g.fillEllipse (arcEnd.x - 1.0f - (float) i * 1.0f, arcEnd.y - 1.0f - (float) i * 1.0f,
                       2.0f + (float) i * 1.5f, 2.0f + (float) i * 1.5f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.04f + 0.98f * energy));
    g.fillEllipse (arcEnd.x - 1.6f, arcEnd.y - 1.6f, 3.2f, 3.2f);

    // Recessed cap well.
    const auto capOuter = bounds.reduced (radius * 0.34f);
    g.setColour (ui::panelDark);
    g.fillEllipse (capOuter);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (capOuter, 1.2f);

    // Brushed cap.
    const auto cap = capOuter.reduced (2.2f);
    juce::ColourGradient capGradient (ui::metalLight, cap.getCentreX(), cap.getY(),
                                      ui::panelDark, cap.getCentreX(), cap.getBottom(), false);
    capGradient.addColour (0.25, ui::metal.brighter (0.14f));
    capGradient.addColour (0.55, ui::metal);
    capGradient.addColour (0.82, ui::panelDark.brighter (0.18f));
    g.setGradientFill (capGradient);
    g.fillEllipse (cap);

    // Specular top highlight.
    juce::ColourGradient shine (juce::Colours::white.withAlpha (0.16f),
                                cap.getCentreX(), cap.getY(),
                                juce::Colours::transparentWhite,
                                cap.getCentreX(), cap.getCentreY(), false);
    g.setGradientFill (shine);
    g.fillEllipse (cap.withHeight (cap.getHeight() * 0.55f));
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (cap.reduced (0.5f), 0.8f);

    // Machined knurling around the cap edge.
    const auto capRadius = cap.getWidth() * 0.5f;
    const auto knurlInner = capRadius - 5.5f;
    const auto knurlOuter = capRadius - 0.5f;

    for (int i = 0; i < 64; ++i)
    {
        const auto a = (float) i / 64.0f * juce::MathConstants<float>::twoPi;
        const auto p1 = pointOnCircle (cap.getCentre(), knurlInner, a);
        const auto p2 = pointOnCircle (cap.getCentre(), knurlOuter, a);
        g.setColour (juce::Colours::black.withAlpha ((i % 2) ? 0.20f : 0.07f));
        g.drawLine ({ p1, p2 }, 1.1f);
    }

    for (int i = 1; i <= 3; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (0.025f));
        g.drawEllipse (cap.reduced ((float) i * 4.0f), 0.8f);
    }

    // Pointer with glow.
    const auto pointerStart = pointOnCircle (centre, radius * 0.12f, angle);
    const auto pointerEnd = pointOnCircle (centre, radius * 0.58f, angle);
    g.setColour (accent.brighter (0.55f).withAlpha (0.03f + 0.60f * energy));
    g.drawLine ({ pointerStart, pointerEnd }, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.25f + 0.85f * energy));
    g.drawLine ({ pointerStart, pointerEnd }, 1.8f);

    // Engraved value read-out.
    const auto text = slider.getTextFromValue (slider.getValue());
    const auto textArea = capOuter.reduced (radius * 0.18f).translated (0.0f, radius * 0.02f);
    g.setFont (monoFont (juce::jlimit (8.0f, 12.5f, radius * 0.21f)));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (text, textArea.translated (0.6f, 0.8f), juce::Justification::centred, false);
    g.setColour (ui::text.withAlpha (0.55f + 0.45f * energy));
    g.drawText (text, textArea, juce::Justification::centred, false);
}

void SonolumiLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float, float,
                                            juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, slider);
        return;
    }

    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto track = juce::Rectangle<float> (bounds.getX() + 8.0f, bounds.getCentreY() - 5.0f,
                                               bounds.getWidth() - 16.0f, 10.0f);
    const auto accent = slider.findColour (juce::Slider::trackColourId);
    const float value01 = juce::jlimit (0.0f, 1.0f, (sliderPos - track.getX()) / juce::jmax (1.0f, track.getWidth()));
    const auto energy = juce::jlimit (0.0f, 1.0f,
        (sliderPos - track.getX()) / juce::jmax (1.0f, track.getWidth()));

    // Inset groove with a top shadow.
    juce::ColourGradient groove (ui::background, track.getX(), track.getY(),
                                 ui::panelDark.brighter (0.10f), track.getX(), track.getBottom(), false);
    g.setGradientFill (groove);
    g.fillRoundedRectangle (track, 5.0f);
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.drawRoundedRectangle (track, 5.0f, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (track.reduced (1.2f), 4.0f, 0.8f);

    // Filled portion.
    auto fill = track.withWidth (juce::jmax (0.0f, sliderPos - track.getX())).reduced (1.6f, 1.6f);
    if (fill.getWidth() > 1.0f)
    {
        const auto dark = accent.darker (0.88f).withAlpha (0.85f);
        const auto lit  = accent.brighter (0.75f).withAlpha (1.0f);
        const auto fillColour = dark.interpolatedWith (lit, value01);

        g.setColour (accent.withAlpha (0.06f + 0.34f * value01));
        g.fillRoundedRectangle (fill.expanded (4.0f, 4.0f), 6.0f);

        juce::ColourGradient gradient (fillColour.darker (0.35f), fill.getX(), 0.0f,
                                       fillColour, fill.getRight(), 0.0f, false);
        g.setGradientFill (gradient);
        g.fillRoundedRectangle (fill, 3.5f);
        g.setColour (fillColour.withAlpha (0.55f + 0.45f * value01));
        g.fillRoundedRectangle (fill.expanded (1.5f, 1.0f), 4.5f);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.fillRect (fill.getX(), fill.getCentreY() - 0.6f, fill.getWidth(), 1.2f);
    }

    const auto thumb = juce::Point<float> (sliderPos, bounds.getCentreY());
    const auto thumbRadius = 9.5f;



    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (thumb.x - thumbRadius, thumb.y - thumbRadius + 2.0f,
                   thumbRadius * 2.0f, thumbRadius * 2.0f);

    juce::ColourGradient cap (ui::metalLight, thumb.x - 4.0f, thumb.y - 7.0f,
                              ui::panelDark, thumb.x + 6.0f, thumb.y + 7.0f, false);
    cap.addColour (0.45, ui::metal);
    g.setGradientFill (cap);
    g.fillEllipse (thumb.x - thumbRadius, thumb.y - thumbRadius,
                   thumbRadius * 2.0f, thumbRadius * 2.0f);
    g.setColour (accent.withAlpha (0.30f + 0.70f * value01));
    g.drawEllipse (thumb.x - thumbRadius, thumb.y - thumbRadius,
                   thumbRadius * 2.0f, thumbRadius * 2.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.fillEllipse (thumb.x - 3.5f, thumb.y - 7.0f, 7.0f, 4.0f);
}

void SonolumiLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);

    juce::ColourGradient inset (ui::background.brighter (0.05f), bounds.getX(), bounds.getY(),
                                ui::panelDark, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (inset);
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (ui::panelDark.darker (0.3f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 4.0f, 1.0f);
    g.setColour (box.isMouseOver() ? ui::cyan.withAlpha (0.9f) : ui::cyanDim.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 4.0f, 0.8f);

    if (box.getProperties()["noArrow"])
        return;

    juce::Path arrow;
    const auto cx = (float) width - 15.0f;
    const auto cy = (float) height * 0.5f;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
    arrow.lineTo (cx, cy + 3.0f);
    arrow.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (ui::cyan);
    g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void SonolumiLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const auto on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);
    const auto base = shouldDrawButtonAsDown ? ui::panelDark
                     : shouldDrawButtonAsHighlighted ? ui::metal
                                                     : backgroundColour;

    // Luminosity: sonolumi::LitButton reports a glow level; brighter when on/down.
    const float glow = (float) button.getProperties().getWithDefault ("glow", 0.0);
    const float lit = juce::jlimit (0.0f, 1.0f, (on ? 0.55f : 0.0f) + glow);

    for (int i = 3; i >= 1; --i)
    {
        g.setColour (accent.withAlpha ((0.03f + 0.10f * lit) * (float) i));
        g.fillRoundedRectangle (bounds.expanded ((float) i * 2.0f), 6.0f);
    }

    if (lit > 0.01f)
    {
        g.setColour (accent.withAlpha (0.10f * lit));
        g.fillRoundedRectangle (bounds, 5.0f);
    }

    juce::ColourGradient gradient (base.brighter (0.08f), bounds.getX(), bounds.getY(),
                                   base.darker (0.25f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour (on ? accent.withAlpha (0.95f) : ui::metalLight.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds, 5.0f, on ? 1.5f : 1.0f);

    if (on)
    {
        g.setColour (accent.withAlpha (0.55f));
        g.fillRoundedRectangle (bounds.getX() + 5.0f, bounds.getBottom() - 3.0f,
                                bounds.getWidth() - 10.0f, 1.5f, 0.75f);
    }

    // Sunken switch well: dark lip above, catch-light below, so the button
    // reads as lowered into the header rail.
    const auto well = bounds.reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (shouldDrawButtonAsDown ? 0.30f : 0.55f));
    g.drawRoundedRectangle (well, 4.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (shouldDrawButtonAsDown ? 0.05f : 0.13f));
    g.drawLine (well.getX() + 3.0f, well.getBottom() - 1.0f,
                well.getRight() - 3.0f, well.getBottom() - 1.0f, 1.0f);
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f), well.getX(), well.getY(),
                                juce::Colours::transparentWhite, well.getX(), well.getCentreY(), false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (well, 4.0f);
}

void SonolumiLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                          bool, bool)
{
    const auto on = button.getToggleState();
    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (on ? ui::background : button.findColour (juce::TextButton::textColourOffId));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (6, 1),
                      juce::Justification::centred, 1);
}

} // namespace sonolumi

