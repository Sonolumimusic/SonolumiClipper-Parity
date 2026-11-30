#include "Components.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"
#include "ClipModes.h"

#include <JuceHeader.h>

namespace sonolumi
{

void drawScrewedPlate (juce::Graphics&, juce::Rectangle<float>, float corner = 6.0f, float screwRadius = 3.2f);

namespace
{
float rawValue (const SonolumiClipperAudioProcessor& processor, const char* id)
{
    if (auto* v = processor.apvts.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

juce::String frequencyLabel (float hz)
{
    if (hz >= 1000.0f)
        return juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String (juce::roundToInt (hz)) + " Hz";
}
} // namespace

void Screw::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.5f);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (r.translated (0.0f, 1.2f));

    juce::ColourGradient grad (ui::metalLight.brighter (0.15f), r.getX(), r.getY(),
                               ui::panelDark, r.getRight(), r.getBottom(), false);
    grad.addColour (0.45, ui::metal);
    g.setGradientFill (grad);
    g.fillEllipse (r);

    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (r, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawEllipse (r.reduced (1.2f), 0.8f);

    // Recessed slot.
    const auto slot = r.reduced (r.getWidth() * 0.22f, r.getHeight() * 0.34f);
    g.setColour (ui::background.withAlpha (0.9f));
    g.fillRoundedRectangle (slot, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (slot.getX(), slot.getBottom(), slot.getRight(), slot.getY(), 0.8f);
}

void Handle::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.5f);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 7.0f);

    juce::ColourGradient grad (ui::metalLight.brighter (0.2f), r.getX(), r.getY(),
                               ui::panelDark, r.getRight(), r.getBottom(), false);
    grad.addColour (0.35, ui::metal);
    grad.addColour (0.75, ui::panelDark.brighter (0.2f));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 7.0f);

    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (r, 7.0f, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (r.getX() + 3.5f, r.getY() + 8.0f, r.getX() + 3.5f, r.getBottom() - 8.0f, 1.2f);

    // Machined ridges.
    for (float y = r.getY() + 10.0f; y < r.getBottom() - 8.0f; y += 5.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.drawLine (r.getX() + 2.0f, y, r.getRight() - 2.0f, y, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawLine (r.getX() + 2.0f, y + 1.0f, r.getRight() - 2.0f, y + 1.0f, 1.0f);
    }
}

SonolumiLogo::SonolumiLogo()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (30);
}

void SonolumiLogo::setPowerState (bool shouldBeOn, bool)
{
    if (powerOn != shouldBeOn)
    {
        powerOn = shouldBeOn;
        repaint();
    }
}

void SonolumiLogo::mouseDown (const juce::MouseEvent&)
{
    if (onPowerToggle != nullptr)
        onPowerToggle();
}

void SonolumiLogo::mouseEnter (const juce::MouseEvent&) { repaint(); }
void SonolumiLogo::mouseExit (const juce::MouseEvent&) { repaint(); }

void SonolumiLogo::timerCallback()
{
    glowPhase += 0.09f;
    if (glowPhase > juce::MathConstants<float>::twoPi)
        glowPhase -= juce::MathConstants<float>::twoPi;

    if (powerOn)
        repaint();
}

void SonolumiLogo::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const auto logo = SonolumiLookAndFeel::logoFont (juce::jlimit (20.0f, 34.0f, area.getHeight() * 0.58f));
    const auto clipperFont = SonolumiLookAndFeel::uiFont (juce::jlimit (9.0f, 14.0f, area.getHeight() * 0.22f), false);

    // The logo plaque is raised off the rail: soft cast shadow, top catch-light
    // and a darker lower lip give it depth.
    const auto plate = area.reduced (2.0f);
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.05f * (float) i));
        g.fillRoundedRectangle (plate.translated (0.0f, (float) i * 1.5f), 9.0f);
    }
    drawScrewedPlate (g, plate, 8.0f, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawLine (plate.getX() + 9.0f, plate.getY() + 1.6f,
                plate.getRight() - 9.0f, plate.getY() + 1.6f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.drawLine (plate.getX() + 9.0f, plate.getBottom() - 1.6f,
                plate.getRight() - 9.0f, plate.getBottom() - 1.6f, 1.2f);

    area = area.reduced (10.0f);

    const auto hovered = isMouseOver();
    const auto pulse = 0.72f + 0.28f * std::sin (glowPhase);
    const auto lit = powerOn ? (0.55f + 0.45f * pulse) : 0.12f;
    const auto textAlpha = powerOn ? 1.0f : 0.35f;
    const auto cyan = powerOn ? ui::cyan : ui::muted;

    const juce::String son ("SON"), lumi ("LUMI"), clipper ("CLIPPER");
    const auto sonWidth = juce::GlyphArrangement::getStringWidth (logo, son);
    const auto lumiWidth = juce::GlyphArrangement::getStringWidth (logo, lumi);
    const auto clipperWidth = juce::GlyphArrangement::getStringWidth (clipperFont, clipper);
    const auto oSize = logo.getHeight() * 0.62f;
    const auto gap = logo.getHeight() * 0.10f;
    const auto total = sonWidth + oSize + lumiWidth + gap * 2.0f + clipperWidth;

    auto x = area.getCentreX() - total * 0.5f;
    const auto textY = area.getCentreY() - logo.getHeight() * 0.52f;

    g.setFont (logo);
    g.setColour (ui::text.withAlpha (textAlpha));
    g.drawText (son, juce::Rectangle<float> (x, textY, sonWidth + 2.0f, logo.getHeight()),
                juce::Justification::centredLeft, false);
    x += sonWidth + gap;

    const auto oCentre = juce::Point<float> (x + oSize * 0.5f, area.getCentreY() + 1.0f);
    const auto oRadius = oSize * 0.5f;
    const auto glowStep = juce::jmax (2.0f, oRadius * 0.18f);

    // The second O is a pure halo: an open ring of light when powered, a quiet
    // dark ring when off. No filled glass disc.
    for (int i = 12; i >= 1; --i)
    {
        const auto e = (float) i * juce::jmax (3.0f, oRadius * 0.22f);
        g.setColour (cyan.withAlpha (powerOn ? 0.115f / (float) i : 0.014f / (float) i));
        g.drawEllipse (oCentre.x - oRadius - e, oCentre.y - oRadius - e,
                       oRadius * 2.0f + e * 2.0f, oRadius * 2.0f + e * 2.0f,
                       i < 4 ? 2.0f : 1.4f);
    }

    if (hovered)
    {
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawEllipse (oCentre.x - oRadius - 3.0f, oCentre.y - oRadius - 3.0f,
                       oRadius * 2.0f + 6.0f, oRadius * 2.0f + 6.0f, 1.2f);
    }

    // Dark well inside the ring, with a soft inner shadow.
    g.setColour (ui::background.withAlpha (0.92f));
    g.fillEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f, 2.2f);

    juce::ColourGradient rim (cyan.withAlpha (powerOn ? 1.0f : 0.35f),
                              oCentre.x - oRadius * 0.6f, oCentre.y - oRadius * 0.7f,
                              cyan.withAlpha (powerOn ? 0.45f : 0.20f),
                              oCentre.x + oRadius * 0.7f, oCentre.y + oRadius * 0.8f, false);
    g.setGradientFill (rim);
    g.drawEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f,
                   juce::jmax (2.6f, oRadius * 0.21f) * (powerOn ? 1.0f : 0.6f));
    g.setColour (juce::Colours::white.withAlpha (powerOn ? 0.85f * (0.7f + 0.3f * pulse) : 0.20f));
    g.drawEllipse (oCentre.x - oRadius * 0.82f, oCentre.y - oRadius * 0.82f,
                    oRadius * 1.64f, oRadius * 1.64f, 1.0f);
    x += oSize + gap;
    g.setFont (logo);
    g.setColour (ui::text.withAlpha (textAlpha));
    g.drawText (lumi, juce::Rectangle<float> (x, textY, lumiWidth, logo.getHeight()),
                juce::Justification::centredLeft, false);

    x += lumiWidth + gap * 2.0f;
    g.setFont (clipperFont);
    g.setColour (ui::muted.withAlpha (powerOn ? 0.9f : 0.4f));
    g.drawText (clipper, juce::Rectangle<float> (x, area.getCentreY() - clipperFont.getHeight() * 0.55f,
                                                 clipperWidth + 4.0f, clipperFont.getHeight()),
                juce::Justification::centredLeft, false);
}

// 3D metal placquet screwed to the console.
void drawScrewAt (juce::Graphics& g, juce::Point<float> centre, float radius)
{
    juce::Rectangle<float> r (radius * 2.0f, radius * 2.0f); r = r.withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (r.translated (0.0f, 1.2f));
    juce::ColourGradient grad (ui::metalLight.brighter (0.15f), r.getX(), r.getY(), ui::panelDark, r.getRight(), r.getBottom(), false);
    grad.addColour (0.45f, ui::metal); g.setGradientFill (grad); g.fillEllipse (r);
    g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawEllipse (r, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawEllipse (r.reduced (1.2f), 0.8f);
    auto slot = r.reduced (r.getWidth()*0.22f, r.getHeight()*0.34f);
    g.setColour (ui::background.withAlpha (0.9f)); g.fillRoundedRectangle (slot, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawLine (slot.getX(), slot.getBottom(), slot.getRight(), slot.getY(), 0.8f);
}
void drawScrewedPlate (juce::Graphics& g, juce::Rectangle<float> r, float corner, float screwRadius)
{
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f).expanded (0.5f), corner + 1.0f);
    juce::ColourGradient plate (ui::metalLight, r.getX(), r.getY(), ui::panelDark, r.getX(), r.getBottom(), false);
    plate.addColour (0.5f, ui::metal); g.setGradientFill (plate); g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colours::black.withAlpha (0.75f)); g.drawRoundedRectangle (r, corner, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.14f)); g.drawLine (r.getX()+corner, r.getY()+0.8f, r.getRight()-corner, r.getY()+0.8f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (1.4f), corner - 1.0f, 1.0f);
    float in = screwRadius + 3.0f;
    drawScrewAt (g, { r.getX()+in, r.getY()+in }, screwRadius); drawScrewAt (g, { r.getRight()-in, r.getY()+in }, screwRadius);
    drawScrewAt (g, { r.getX()+in, r.getBottom()-in }, screwRadius); drawScrewAt (g, { r.getRight()-in, r.getBottom()-in }, screwRadius);
}
void PowerDimmer::paint (juce::Graphics& g)
{
    setInterceptsMouseClicks (false, false);
    const auto r = getLocalBounds();
    const auto lit = keepLit.getIntersection (r);
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.fillRect (r.withBottom (lit.getY()));
    g.fillRect (r.withTop (lit.getBottom()));
    const auto band = r.withTop (lit.getY()).withBottom (lit.getBottom());
    g.fillRect (band.withRight (lit.getX()));
    g.fillRect (band.withLeft (lit.getRight()));
}

void SwedenBadge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScrewedPlate (g, r.reduced (1.0f), 6.0f, 3.0f);
    r = r.reduced (8.0f);
    const float flagW = juce::jmin (54.0f, r.getWidth() * 0.60f);
    const float flagH = juce::jmin (34.0f, r.getHeight() * 0.70f);
    const auto flag = juce::Rectangle<float> (flagW, flagH).withCentre (r.getCentre());

    // Deep recessed window with a chrome lip, so the flag reads as inset glass.
    const auto well = flag.expanded (6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.92f)); g.fillRoundedRectangle (well, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f)); g.drawRoundedRectangle (well, 4.0f, 1.6f);
    g.setColour (juce::Colour (0xffdbe9f2).withAlpha (0.16f));
    g.drawLine (well.getX() + 2.0f, well.getBottom() - 1.0f,
                well.getRight() - 2.0f, well.getBottom() - 1.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (well.getX() + 2.0f, well.getY() + 1.0f,
                well.getRight() - 2.0f, well.getY() + 1.0f, 1.0f);

    // Bright Nordic blue with a lit upper-left corner.
    juce::ColourGradient blue (juce::Colour (0xff1a9ce0), flag.getX(), flag.getY(),
                               juce::Colour (0xff004e99), flag.getRight(), flag.getBottom(), false);
    blue.addColour (0.55, juce::Colour (0xff0074c4));
    g.setGradientFill (blue); g.fillRect (flag);

    // Nordic cross: golden, with its own glow and a bright top edge.
    const float bar = juce::jmax (4.0f, flag.getHeight() * 0.19f);
    const float crossX = flag.getX() + flag.getWidth() * 0.32f;
    const float crossY = flag.getY() + flag.getHeight() * 0.42f;
    g.setColour (juce::Colour (0xffffd25c).withAlpha (0.35f));
    g.fillRect (crossX - 2.0f, flag.getY(), bar + 4.0f, flag.getHeight());
    g.fillRect (flag.getX(), crossY - 2.0f, flag.getWidth(), bar + 4.0f);

    juce::ColourGradient gold (juce::Colour (0xffffef9a), crossX, flag.getY(),
                               juce::Colour (0xffe2ab00), crossX, flag.getBottom(), false);
    g.setGradientFill (gold);
    g.fillRect (crossX, flag.getY(), bar, flag.getHeight());
    g.fillRect (flag.getX(), crossY, flag.getWidth(), bar);

    // Glass sheen sweeping across the whole flag.
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.34f), flag.getX(), flag.getY(),
                                juce::Colours::transparentWhite, flag.getRight(), flag.getCentreY(), false);
    g.setGradientFill (sheen); g.fillRect (flag);
    juce::ColourGradient shade (juce::Colours::transparentBlack, flag.getCentreX(), flag.getCentreY(),
                                juce::Colours::black.withAlpha (0.22f), flag.getBottomRight().x,
                                flag.getBottomRight().y, true);
    g.setGradientFill (shade); g.fillRect (flag);

    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.drawRect (flag, 1.0f);
    g.setColour (juce::Colour (0xffeaf7ff).withAlpha (0.22f));
    g.drawRoundedRectangle (well.expanded (1.0f), 5.0f, 0.8f);
}
void Tagline::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawScrewedPlate (g, r.reduced (1.0f), 6.0f, 3.0f);
    if (infoLit) { g.setColour (ui::cyan.withAlpha (0.12f)); g.fillRoundedRectangle (r.reduced (2.0f), 6.0f); g.setColour (ui::cyan.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (2.0f), 6.0f, 1.4f); }
    r = r.reduced (8.0f);
    auto brand = r.removeFromTop (r.getHeight() * 0.5f);
    auto motto = r;

    // Engraved, raised wordmark: shadow first, then a lit metal face.
    g.setFont (SonolumiLookAndFeel::uiFont (12.0f, true));
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawText ("SONOLUMI AUDIO", brand.translated (0.0f, 1.6f), juce::Justification::centred, false);
    juce::ColourGradient face (ui::text.withAlpha (0.98f), 0.0f, brand.getY(),
                               ui::muted.withAlpha (0.85f), 0.0f, brand.getBottom(), false);
    face.addColour (0.45, juce::Colours::white.withAlpha (0.95f));
    g.setGradientFill (face);
    g.drawText ("SONOLUMI AUDIO", brand, juce::Justification::centred, false);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawText ("SONOLUMI AUDIO", brand.translated (0.0f, -0.7f), juce::Justification::centred, false);

    // The philosophy line glows from below, like light through frosted glass.
    g.setFont (SonolumiLookAndFeel::uiFont (11.5f, false));
    g.setColour (ui::cyan.withAlpha (0.18f));
    g.drawText ("sound 2 light", motto.translated (0.0f, 2.0f), juce::Justification::centred, false);
    juce::ColourGradient glow (ui::cyan.withAlpha (0.95f), 0.0f, motto.getY(),
                               ui::cyanDim.withAlpha (0.85f), 0.0f, motto.getBottom(), false);
    g.setGradientFill (glow);
    g.drawText ("sound 2 light", motto, juce::Justification::centred, false);
    g.setColour (ui::text.withAlpha (0.55f));
    g.drawText ("sound 2 light", motto.translated (0.0f, -0.6f), juce::Justification::centred, false);
}
void Tagline::mouseDown (const juce::MouseEvent&)
{
    infoLit = ! infoLit; repaint();
    if (onInfoToggle != nullptr) onInfoToggle();
}
MainDisplay::MainDisplay (SonolumiClipperAudioProcessor& p)
    : processor (p)
{
    setInterceptsMouseClicks (true, true);
    smoothedDb.fill (-90.0f);
    peakDb.fill (-90.0f);
    startTimerHz (50);
}

void MainDisplay::timerCallback()
{
    repaint();
}

float MainDisplay::xForFrequency (float frequency, juce::Rectangle<float> plot) const
{
    const auto minF = 20.0f;
    const auto maxF = 20000.0f;
    const auto t = std::log (juce::jlimit (minF, maxF, frequency) / minF) / std::log (maxF / minF);
    return plot.getX() + t * plot.getWidth();
}

float MainDisplay::frequencyForX (float x, juce::Rectangle<float> plot) const
{
    const auto t = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth()));
    return 20.0f * std::pow (1000.0f, t);
}

int MainDisplay::crossoverAt (juce::Point<float> position) const
{
    if (! lastPlot.contains (position))
        return -1;

    const std::array<float, 3> values {
        rawValue (processor, params::crossover1),
        rawValue (processor, params::crossover2),
        rawValue (processor, params::crossover3)
    };

    auto best = -1;
    auto bestDistance = 14.0f;

    for (int i = 0; i < 3; ++i)
    {
        const auto distance = std::abs (position.x - xForFrequency (values[(size_t) i], lastPlot));
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = i;
        }
    }

    return best;
}

void MainDisplay::setCrossover (int index, float frequency)
{
    if (! juce::isPositiveAndBelow (index, 3))
        return;

    const auto x1 = rawValue (processor, params::crossover1);
    const auto x2 = rawValue (processor, params::crossover2);
    const auto x3 = rawValue (processor, params::crossover3);

    float value = frequency;

    if (index == 0)
        value = juce::jlimit (40.0f, juce::jmin (500.0f, x2 - 1.0f), value);
    else if (index == 1)
        value = juce::jlimit (juce::jmax (200.0f, x1 + 1.0f), juce::jmin (2500.0f, x3 - 1.0f), value);
    else
        value = juce::jlimit (juce::jmax (2000.0f, x2 + 1.0f), 12000.0f, value);

    const auto id = index == 0 ? params::crossover1
                  : index == 1 ? params::crossover2 : params::crossover3;

    if (auto* parameter = processor.apvts.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));

    repaint();
}

void MainDisplay::mouseDown (const juce::MouseEvent& event)
{
    for (int b = 0; b < 4; ++b)
    {
        if (bandChipRects[(size_t) (2 * b)].contains (event.position))
        {
            if (auto* p = processor.apvts.getParameter (params::bandSolo))
            {
                const int cur = (int) rawValue (processor, params::bandSolo);
                p->setValueNotifyingHost (p->convertTo0to1 (cur == b + 1 ? 0.0f : (float) (b + 1)));
            }
            repaint(); return;
        }
        if (bandChipRects[(size_t) (2 * b + 1)].contains (event.position))
        {
            const auto id = juce::String ("bandMute") + juce::String (b + 1);
            if (auto* p = processor.apvts.getParameter (id))
                p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
            repaint(); return;
        }
    }
    draggingCrossover = crossoverAt (event.position);
    hoverCrossover = draggingCrossover;

    if (draggingCrossover >= 0 && event.mods.isRightButtonDown())
    {
        static const juce::String names[3] = { "Low X-Over", "Mid X-Over", "High X-Over" };
        static const float mins[3] = { 40.0f, 200.0f, 2000.0f };
        static const float maxs[3] = { 500.0f, 2500.0f, 12000.0f };
        const auto id = draggingCrossover == 0 ? params::crossover1
                      : draggingCrossover == 1 ? params::crossover2 : params::crossover3;
        const float current = rawValue (processor, id);
        const int idx = draggingCrossover;
        draggingCrossover = -1;
        sonolumi::askExactValue (this, names[idx] + " (Hz)", current, mins[idx], maxs[idx],
                                 [this, idx] (double v) { setCrossover (idx, (float) v); });
        return;
    }

    crossoverDownPos = event.position;
    repaint();
}

void MainDisplay::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingCrossover < 0)
        return;

    setCrossover (draggingCrossover, frequencyForX (event.position.x, lastPlot));
}

void MainDisplay::mouseUp (const juce::MouseEvent&)
{
    draggingCrossover = -1;
    repaint();
}

void MainDisplay::mouseMove (const juce::MouseEvent& event)
{
    const auto hover = crossoverAt (event.position);
    setMouseCursor (hover >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                               : juce::MouseCursor::NormalCursor);

    if (hover != hoverCrossover)
    {
        hoverCrossover = hover;
        repaint();
    }
}

void MainDisplay::mouseExit (const juce::MouseEvent&)
{
    hoverCrossover = -1;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

void MainDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    // Sunk-in console well.
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.fillRoundedRectangle (r.expanded (2.0f), 10.0f);
    juce::ColourGradient outer (ui::panelLight, r.getX(), r.getY(), ui::panelDark, r.getX(), r.getBottom(), false);
    g.setGradientFill (outer); g.fillRoundedRectangle (r, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.95f)); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 2.2f);
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawLine (r.getX()+8.0f, r.getY()+2.0f, r.getRight()-8.0f, r.getY()+2.0f, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.14f)); g.drawLine (r.getX()+8.0f, r.getBottom()-1.5f, r.getRight()-8.0f, r.getBottom()-1.5f, 1.0f);
    g.setColour (ui::cyanDim.withAlpha (0.22f)); g.drawRoundedRectangle (r.reduced (3.5f), 6.0f, 1.0f);

    auto inner = r.reduced (11.0f);
    auto header = inner.removeFromTop (8.0f);

    // Analyzer labels intentionally omitted for a clean hardware look.

    auto plot = inner.reduced (6.0f, 2.0f);

    // Grid.
    for (int i = 0; i <= 6; ++i)
    {
        const auto y = plot.getY() + plot.getHeight() * (float) i / 6.0f;
        g.setColour (ui::text.withAlpha (i == 0 ? 0.13f : 0.06f));
        g.drawLine (plot.getX(), y, plot.getRight(), y, 1.0f);
    }

    const std::array<float, 9> freqs { 40.0f, 80.0f, 120.0f, 300.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f, 15000.0f };
    for (auto f : freqs)
    {
        const auto x = xForFrequency (f, plot);
        g.setColour (ui::text.withAlpha (0.055f));
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.0f);
    }

    g.setFont (SonolumiLookAndFeel::monoFont (14.0f));
    g.setColour (ui::muted.withAlpha (0.8f));
    g.drawText ("40 Hz", juce::Rectangle<float> (xForFrequency (40.0f, plot) - 20.0f, plot.getY() - 11.0f, 40.0f, 10.0f),
                juce::Justification::centred, false);
    g.drawText ("120 Hz", juce::Rectangle<float> (xForFrequency (120.0f, plot) - 22.0f, plot.getY() - 11.0f, 44.0f, 10.0f),
                juce::Justification::centred, false);
    g.drawText ("1 kHz", juce::Rectangle<float> (xForFrequency (1000.0f, plot) - 20.0f, plot.getY() - 11.0f, 40.0f, 10.0f),
                juce::Justification::centred, false);
    g.drawText ("5 kHz", juce::Rectangle<float> (xForFrequency (5000.0f, plot) - 20.0f, plot.getY() - 11.0f, 40.0f, 10.0f),
                juce::Justification::centred, false);
    g.drawText ("15 kHz", juce::Rectangle<float> (xForFrequency (15000.0f, plot) - 22.0f, plot.getY() - 11.0f, 44.0f, 10.0f),
                juce::Justification::centred, false);

    lastPlot = plot;
    drawSpectrum (g, plot);
    drawCeiling (g, plot);
    drawCrossovers (g, plot);

    auto hud = plot.reduced (6.0f);
    auto bottom = hud.removeFromBottom (132.0f);
    drawTransfer (g, bottom.removeFromLeft (150.0f));
    drawScope (g, bottom.removeFromRight (470.0f));
    drawBandChips (g, plot);
}

void MainDisplay::drawCrossovers (juce::Graphics& g, juce::Rectangle<float> plot)
{
    const std::array<float, 3> values {
        rawValue (processor, params::crossover1),
        rawValue (processor, params::crossover2),
        rawValue (processor, params::crossover3)
    };
    const std::array<juce::Colour, 3> colours { ui::cyan, ui::green, ui::orange };
    const std::array<const char*, 3> names { "X1", "X2", "X3" };

    for (int i = 0; i < 3; ++i)
    {
        const auto x = xForFrequency (values[(size_t) i], plot);
        const auto emphasised = i == draggingCrossover || i == hoverCrossover;
        const auto colour = colours[(size_t) i];

        // Dashed band divider.
        g.setColour (colour.withAlpha (emphasised ? 0.85f : 0.38f));
        for (float y = plot.getY() + 20.0f; y < plot.getBottom(); y += 7.0f)
            g.drawLine (x, y, x, juce::jmin (y + 3.0f, plot.getBottom()),
                        emphasised ? 1.6f : 1.0f);

        // Grab handle at the top edge.
        juce::Path grip;
        grip.startNewSubPath (x - 5.0f, plot.getY() + 1.0f);
        grip.lineTo (x + 5.0f, plot.getY() + 1.0f);
        grip.lineTo (x, plot.getY() + 8.0f);
        grip.closeSubPath();
        g.setColour (colour.withAlpha (emphasised ? 1.0f : 0.75f));
        g.fillPath (grip);

        // Exact frequency read-out.
        const auto text = juce::String (names[(size_t) i]) + "  " + frequencyLabel (values[(size_t) i]);
        const auto width = emphasised ? 86.0f : 76.0f;
        const juce::Rectangle<float> pill (x - width * 0.5f, plot.getY() + 10.0f, width, 15.0f);

        g.setColour (ui::background.withAlpha (0.9f));
        g.fillRoundedRectangle (pill, 3.5f);
        g.setColour (colour.withAlpha (emphasised ? 0.95f : 0.55f));
        g.drawRoundedRectangle (pill, 3.5f, emphasised ? 1.2f : 0.8f);
        g.setFont (SonolumiLookAndFeel::monoFont (10.5f));
        g.setColour (colour.withAlpha (emphasised ? 1.0f : 0.85f));
        g.drawText (text, pill, juce::Justification::centred, false);
    }
}

void MainDisplay::drawBandChips (juce::Graphics& g, juce::Rectangle<float> plot)
{
    const auto x1 = rawValue (processor, params::crossover1);
    const auto x2 = rawValue (processor, params::crossover2);
    const auto x3 = rawValue (processor, params::crossover3);
    const std::array<float, 4> centres { (20.0f + x1) * 0.5f, (x1 + x2) * 0.5f,
                                         (x2 + x3) * 0.5f, (x3 + 20000.0f) * 0.5f };
    const bool mbOn = rawValue (processor, params::multiband) > 0.5f;
    const int solo = (int) rawValue (processor, params::bandSolo);
    const float y = plot.getY() + 34.0f;

    for (int b = 0; b < 4; ++b)
    {
        const auto cx = xForFrequency (centres[(size_t) b], plot);
        const bool muted = rawValue (processor, (juce::String ("bandMute") + juce::String (b + 1)).toRawUTF8()) > 0.5f;
        const bool soloed = mbOn && solo == b + 1;
        for (int k = 0; k < 2; ++k)
        {
            const auto chip = juce::Rectangle<float> (cx - 24.0f + (float) k * 26.0f, y, 24.0f, 16.0f);
            bandChipRects[(size_t) (2 * b + k)] = chip;
            const bool on = (k == 0 ? soloed : muted);
            g.setColour (on ? (k == 0 ? ui::orange : ui::red).withAlpha (0.95f) : ui::panelLight.withAlpha (0.95f));
            g.fillRoundedRectangle (chip, 3.0f);
            g.setColour (on ? ui::background : ui::text);
            g.drawRoundedRectangle (chip, 3.0f, 0.8f);
            g.setFont (SonolumiLookAndFeel::monoFont (10.0f));
            g.drawText (k == 0 ? "S" : "M", chip, juce::Justification::centred, false);
        }
    }
}
void MainDisplay::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> plot)
{
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    processor.getScopeSamples (fftData.data(), 2048, SonolumiClipperAudioProcessor::ScopeSource::output);
    processor.getScopeSamples (inputFftData.data(), 2048, SonolumiClipperAudioProcessor::ScopeSource::input);
    for (int i = 0; i < 2048; ++i) clippedFftData[(size_t) i] = juce::jmax (0.0f, inputFftData[(size_t) i] - fftData[(size_t) i]);
    window.multiplyWithWindowingTable (fftData.data(), 2048);
    window.multiplyWithWindowingTable (clippedFftData.data(), 2048);
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    fft.performFrequencyOnlyForwardTransform (clippedFftData.data());

    const auto sampleRate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0;
    const auto bins = 1024;

    juce::Path spectrum;
    spectrum.startNewSubPath (plot.getX(), plot.getBottom());

    const auto steps = juce::jmax (2, (int) plot.getWidth());
    auto peakMagnitude = 0.0f;

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto bin = juce::jlimit (0, bins - 1, (int) std::round (freq / (float) (sampleRate * 0.5) * (float) bins));
        const auto exact = freq / (float) (sampleRate * 0.5) * (float) bins;
        const auto b0 = juce::jlimit (0, bins - 1, (int) exact);
        const auto b1 = juce::jlimit (0, bins - 1, b0 + 1);
        const auto frac = juce::jlimit (0.0f, 1.0f, exact - (float) b0);
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) b0] * (1.0f - frac) + fftData[(size_t) b1] * frac);
        peakMagnitude = juce::jmax (peakMagnitude, magnitude);
        const auto db = juce::jlimit (-80.0f, 6.0f, 20.0f * std::log10 (magnitude / 256.0f));
        const auto y = juce::jmap (db, -80.0f, 6.0f, plot.getBottom(), plot.getY() + 4.0f);
        spectrum.lineTo (plot.getX() + t * plot.getWidth(), y);
    }

    spectrum.lineTo (plot.getRight(), plot.getBottom());
    spectrum.closeSubPath();

    // Keep the plot clean when there is no signal.
    if (peakMagnitude < 2.0e-4f)
        return;

    juce::ColourGradient fill (ui::purple.withAlpha (0.42f), plot.getCentreX(), plot.getBottom(),
                               ui::orange.withAlpha (0.16f), plot.getCentreX(), plot.getY(), false);
    fill.addColour (0.35, ui::cyan.withAlpha (0.2f));
    g.setGradientFill (fill);
    g.fillPath (spectrum);

    juce::Path outline;
    outline.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto bin = juce::jlimit (0, bins - 1, (int) std::round (freq / (float) (sampleRate * 0.5) * (float) bins));
        const auto exact = freq / (float) (sampleRate * 0.5) * (float) bins;
        const auto b0 = juce::jlimit (0, bins - 1, (int) exact);
        const auto b1 = juce::jlimit (0, bins - 1, b0 + 1);
        const auto frac = juce::jlimit (0.0f, 1.0f, exact - (float) b0);
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) b0] * (1.0f - frac) + fftData[(size_t) b1] * frac);
        const auto db = juce::jlimit (-80.0f, 6.0f, 20.0f * std::log10 (magnitude / 256.0f));
        const auto y = juce::jmap (db, -80.0f, 6.0f, plot.getBottom(), plot.getY() + 4.0f);
        outline.lineTo (plot.getX() + t * plot.getWidth(), y);
    }

    g.setColour (ui::cyan.withAlpha (0.12f));
    g.strokePath (outline, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    g.setColour (ui::cyan.withAlpha (0.9f));
    g.strokePath (outline, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    // Dreamy multi-colour high-res bloom while active.
    g.setColour (ui::purple.withAlpha (0.16f));
    g.strokePath (outline, juce::PathStrokeType (11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ui::cyan.withAlpha (0.20f));
    g.strokePath (outline, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.strokePath (outline, juce::PathStrokeType (0.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // The part of the output spectrum above the ceiling glows red; everything
    // below the ceiling keeps the original cyan / purple wave colour.
    const auto ceilingDb = rawValue (processor, params::ceiling);
    juce::Path overPath;
    bool overStarted = false;

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto exact = freq / (float) (sampleRate * 0.5) * (float) bins;
        const auto b0 = juce::jlimit (0, bins - 1, (int) exact);
        const auto b1 = juce::jlimit (0, bins - 1, b0 + 1);
        const auto frac = juce::jlimit (0.0f, 1.0f, exact - (float) b0);
        const auto mag = juce::jmax (1.0e-7f, fftData[(size_t) b0] * (1.0f - frac)
                                              + fftData[(size_t) b1] * frac);
        const auto db = juce::jlimit (-80.0f, 6.0f, 20.0f * std::log10 (mag / 256.0f));
        if (db < ceilingDb) { overStarted = false; continue; }

        const auto y = juce::jmap (db, -80.0f, 6.0f, plot.getBottom(), plot.getY() + 4.0f);
        const auto x = plot.getX() + t * plot.getWidth();
        if (! overStarted) { overPath.startNewSubPath (x, y); overStarted = true; }
        else overPath.lineTo (x, y);
    }

    if (overStarted)
    {
        g.setColour (ui::red.withAlpha (0.22f));
        g.strokePath (overPath, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved));
        g.setColour (ui::red.withAlpha (0.95f));
        g.strokePath (overPath, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.strokePath (overPath, juce::PathStrokeType (0.6f, juce::PathStrokeType::curved));
    }
}
void MainDisplay::drawCeiling (juce::Graphics& g, juce::Rectangle<float> plot)
{
    const auto gains = std::array<float, 4> {
        rawValue (processor, params::bandGain1),
        rawValue (processor, params::bandGain2),
        rawValue (processor, params::bandGain3),
        rawValue (processor, params::bandGain4)
    };

    const auto x1 = rawValue (processor, params::crossover1);
    const auto x2 = rawValue (processor, params::crossover2);
    const auto x3 = rawValue (processor, params::crossover3);
    const auto ceilingDb = rawValue (processor, params::ceiling);
    const auto multiband = rawValue (processor, params::multiband) > 0.5f;

    const auto yForDb = [&plot] (float db)
    {
        return juce::jmap (juce::jlimit (-90.0f, 6.0f, db), -90.0f, 6.0f,
                           plot.getBottom(), plot.getY() + 3.0f);
    };

    const auto steps = juce::jmax (2, (int) plot.getWidth() / 3);

    juce::Path ceiling;

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto band = freq < x1 ? 0 : (freq < x2 ? 1 : (freq < x3 ? 2 : 3));
        const auto y = yForDb (ceilingDb + gains[(size_t) band]);
        const auto x = plot.getX() + t * plot.getWidth();

        if (i == 0)
            ceiling.startNewSubPath (x, y);
        else
            ceiling.lineTo (x, y);
    }

    // Forbidden-zone tint above the threshold.
    {
        auto zone = ceiling;
        zone.lineTo (plot.getRight(), plot.getY());
        zone.lineTo (plot.getX(), plot.getY());
        zone.closeSubPath();

        juce::ColourGradient tint (ui::red.withAlpha (0.10f), plot.getX(), plot.getY(),
                                   ui::red.withAlpha (0.01f), plot.getX(), plot.getBottom(), false);
        g.setGradientFill (tint);
        g.fillPath (zone);
    }

    g.setColour (ui::red.withAlpha (0.14f));
    g.strokePath (ceiling, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    g.setColour (ui::red.withAlpha (0.95f));
    g.strokePath (ceiling, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.strokePath (ceiling, juce::PathStrokeType (0.7f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));


    const std::array<float, 4> centres {
        (20.0f + x1) * 0.5f, (x1 + x2) * 0.5f, (x2 + x3) * 0.5f, (x3 + 20000.0f) * 0.5f
    };
}

void MainDisplay::drawTransfer (juce::Graphics& g, juce::Rectangle<float> area)
{
    area = area.reduced (2.0f);
    g.setColour (ui::background.withAlpha (0.86f));
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (ui::cyanDim.withAlpha (0.35f));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    auto inner = area.reduced (8.0f, 5.0f);
    auto title = inner.removeFromTop (12.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (10.5f));
    g.setColour (ui::muted);
    g.drawText ("SHAPE", title.removeFromLeft (52.0f), juce::Justification::centredLeft, false);
    g.setColour (ui::cyan.withAlpha (0.75f));
    g.drawText (getClipModeName ((int) rawValue (processor, params::mode)), title,
                juce::Justification::centredRight, false);

    const auto plot = inner.reduced (2.0f);
    g.setColour (ui::text.withAlpha (0.08f));
    g.drawLine (plot.getX(), plot.getCentreY(), plot.getRight(), plot.getCentreY(), 1.0f);
    g.drawLine (plot.getCentreX(), plot.getY(), plot.getCentreX(), plot.getBottom(), 1.0f);

    juce::Path diagonal;
    diagonal.startNewSubPath (plot.getX(), plot.getBottom());
    diagonal.lineTo (plot.getRight(), plot.getY());
    g.setColour (ui::muted.withAlpha (0.25f));
    g.strokePath (diagonal, juce::PathStrokeType (1.0f));

    const auto mode = (ClipMode) juce::jlimit (0, numClipModes - 1, (int) rawValue (processor, params::mode));
    const auto shape = rawValue (processor, params::shape);

    juce::Path curve;
    const auto steps = juce::jmax (2, (int) plot.getWidth());

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto x = juce::jmap (t, -1.4f, 1.4f);
        const auto y = clipSample (x, mode, shape * 0.01f);
        const auto px = plot.getX() + t * plot.getWidth();
        const auto py = juce::jmap (y, -1.05f, 1.05f, plot.getBottom(), plot.getY());
        if (i == 0)
            curve.startNewSubPath (px, py);
        else
            curve.lineTo (px, py);
    }

    g.setColour (ui::cyan.withAlpha (0.15f));
    g.strokePath (curve, juce::PathStrokeType (4.0f));
    g.setColour (ui::cyan);
    g.strokePath (curve, juce::PathStrokeType (1.2f));

    // Live operating point on the curve, driven by the input level.
    const auto inputLevel = juce::jlimit (0.0f, 1.0f,
        juce::Decibels::gainToDecibels (processor.getEngine().getInputPeak(), -60.0f) / 60.0f + 1.0f);
    const auto dotX = juce::jmap (inputLevel, 0.0f, 1.0f, -1.4f, 1.4f);
    const auto dotY = clipSample (dotX, mode, shape * 0.01f);
    const auto dotPx = plot.getX() + juce::jmap (dotX, -1.4f, 1.4f, 0.0f, 1.0f) * plot.getWidth();
    const auto dotPy = juce::jmap (dotY, -1.05f, 1.05f, plot.getBottom(), plot.getY());

    for (int i = 3; i >= 1; --i)
    {
        g.setColour (ui::orange.withAlpha (0.08f * (float) i));
        g.fillEllipse (dotPx - 3.0f - (float) i * 2.0f, dotPy - 3.0f - (float) i * 2.0f,
                       6.0f + (float) i * 4.0f, 6.0f + (float) i * 4.0f);
    }

    g.setColour (ui::orange);
    g.fillEllipse (dotPx - 2.6f, dotPy - 2.6f, 5.2f, 5.2f);
}

void MainDisplay::drawScope (juce::Graphics& g, juce::Rectangle<float> area)
{
    area = area.reduced (2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (area.translated (0.0f, 2.0f).expanded (0.5f), 5.0f);
    juce::ColourGradient frame (ui::metalLight, area.getX(), area.getY(),
                                ui::panelDark, area.getX(), area.getBottom(), false);
    g.setGradientFill (frame); g.fillRoundedRectangle (area, 5.0f);
    g.setColour (ui::cyanDim.withAlpha (0.45f)); g.drawRoundedRectangle (area, 5.0f, 1.2f);
    g.setColour (ui::panelDark); g.fillRoundedRectangle (area.reduced (3.0f), 3.0f);

    auto inner = area.reduced (9.0f, 6.0f);
    auto title = inner.removeFromTop (14.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (10.5f));
    g.setColour (ui::text);
    g.drawText ("CLIP ENVELOPE", title.removeFromLeft (160.0f), juce::Justification::centredLeft, false);

    const auto& engine = processor.getEngine();
    const auto grDb = juce::jmax (0.0f, engine.getGainReduction());
    auto grArea = title.removeFromLeft (title.getWidth() * 0.5f);
    g.setColour (ui::orange.withAlpha (0.95f));
    g.drawText ("GR " + juce::String (grDb, 1) + " dB", grArea,
                juce::Justification::centredLeft, false);

    const auto outClipDb = juce::Decibels::gainToDecibels (
        juce::jmax (1.0e-7f, engine.getTruePeak()), -72.0f);
    g.setColour (outClipDb > -0.2f ? ui::red : ui::purple);
    g.drawText ("CLIP " + juce::String (outClipDb, 1) + " dB", title,
                juce::Justification::centredRight, false);
    const auto plot = inner.reduced (1.0f);
    if (plot.getWidth() < 8.0f || plot.getHeight() < 8.0f)
        return;

    // Time grid and the ceiling threshold.
    g.setColour (ui::text.withAlpha (0.055f));
    for (int i = 1; i < 8; ++i)
    {
        const auto x = plot.getX() + plot.getWidth() * (float) i / 8.0f;
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 0.7f);
    }
    for (int i = 1; i < 4; ++i)
    {
        const auto y = plot.getY() + plot.getHeight() * (float) i / 4.0f;
        g.drawLine (plot.getX(), y, plot.getRight(), y, 0.7f);
    }

    const auto ceilingDb = rawValue (processor, params::ceiling);
    const float thresh = juce::jmax (0.001f, juce::Decibels::decibelsToGain (ceilingDb));
    const auto cx1 = rawValue (processor, params::crossover1);
    const auto cx2 = rawValue (processor, params::crossover2);
    const auto cx3 = rawValue (processor, params::crossover3);
    const std::array<float, 4> offsets {
        rawValue (processor, params::bandGain1), rawValue (processor, params::bandGain2),
        rawValue (processor, params::bandGain3), rawValue (processor, params::bandGain4)
    };
    // The DSP clips 0.6 dB below the ceiling so reconstruction ringing stays
    // underneath it. The display must watch that real threshold — and each
    // band's own offset — not the higher global ceiling line.
    float thresholdSum = ceilingDb;
    for (float offset : offsets) thresholdSum += offset;
    if (std::abs (thresholdSum - lastThresholdSum) > 1.0e-3f)
    {
        heldClipTop.fill (0.0f); heldClipBottom.fill (0.0f);
        lastThresholdSum = thresholdSum;
    }
    const auto limitAt = [&] (int col) -> float
    {
        const auto t = (float) col / (float) (scopeColumns - 1);
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto band = freq < cx1 ? 0 : (freq < cx2 ? 1 : (freq < cx3 ? 2 : 3));
        const auto db = juce::jlimit (-24.0f, 0.0f, ceilingDb - 0.6f + offsets[(size_t) band]);
        return juce::jmax (0.001f, juce::Decibels::decibelsToGain (db));
    };
    if (std::abs (thresh - lastClipThreshold) > 1.0e-4f)
    {
        heldClipTop.fill (0.0f); heldClipBottom.fill (0.0f);
        lastClipThreshold = thresh;
    }

    // Output scope: post all effects, so the display mirrors what leaves the plug-in.
    const int samplesPerCol = juce::jmax (1, scopeSampleCount / scopeColumns);
    processor.getScopeSamples (scopeScratch.data(), scopeSampleCount,
                               SonolumiClipperAudioProcessor::ScopeSource::output);
    std::array<float, scopeColumns> tops {}, bottoms {};
    for (int col = 0; col < scopeColumns; ++col)
    {
        const int from = col * samplesPerCol;
        const int to = juce::jmin (scopeSampleCount, from + samplesPerCol);
        float hi = 0.0f, lo = 0.0f;
        for (int i = from; i < to; ++i)
        {
            const float v = scopeScratch[(size_t) i];
            hi = juce::jmax (hi, v);
            lo = juce::jmin (lo, v);
        }
        tops[(size_t) col] = hi;
        bottoms[(size_t) col] = lo;
    }

    // Gently round the envelope so it reads as a smooth wave, not a picket fence.
    for (int pass = 0; pass < 2; ++pass)
    {
        auto prevT = tops; auto prevB = bottoms;
        for (int col = 1; col < scopeColumns - 1; ++col)
        {
            tops[(size_t) col] = 0.25f * prevT[(size_t) (col - 1)]
                                + 0.50f * prevT[(size_t) col]
                                + 0.25f * prevT[(size_t) (col + 1)];
            bottoms[(size_t) col] = 0.25f * prevB[(size_t) (col - 1)]
                                    + 0.50f * prevB[(size_t) col]
                                    + 0.25f * prevB[(size_t) (col + 1)];
        }
    }

    // Scroll the held peaks with the waveform, then decay them.
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const double dt = lastScopeTimeMs > 0.0 ? (nowMs - lastScopeTimeMs) * 0.001 : 0.0;
    lastScopeTimeMs = nowMs;
    const int shift = juce::jlimit (0, scopeColumns - 1,
        (int) std::lround (dt * juce::jmax (1.0, processor.getSampleRate()) / (double) samplesPerCol));
    if (shift > 0)
    {
        for (int col = 0; col < scopeColumns - shift; ++col)
        {
            heldClipTop[(size_t) col] = heldClipTop[(size_t) (col + shift)];
            heldClipBottom[(size_t) col] = heldClipBottom[(size_t) (col + shift)];
        }
        for (int col = scopeColumns - shift; col < scopeColumns; ++col)
        {
            heldClipTop[(size_t) col] = 0.0f;
            heldClipBottom[(size_t) col] = 0.0f;
        }
    }
    for (int col = 0; col < scopeColumns; ++col)
    {
        heldClipTop[(size_t) col] = juce::jmax (tops[(size_t) col],
                                               heldClipTop[(size_t) col] - 0.0025f);
        heldClipBottom[(size_t) col] = juce::jmin (bottoms[(size_t) col],
                                                  heldClipBottom[(size_t) col] + 0.0025f);
    }

    const float yRange = 1.25f;
    const auto yOf = [&] (float v)
    {
        return juce::jmap (juce::jlimit (-yRange, yRange, v), -yRange, yRange,
                           plot.getBottom(), plot.getY());
    };
    const auto xAt = [&] (int col)
    {
        return plot.getX() + (float) col / (float) (scopeColumns - 1) * plot.getWidth();
    };

    juce::Path limitTopLine, limitBottomLine;
    for (int col = 0; col < scopeColumns; ++col)
    {
        const auto x = xAt (col);
        const auto limit = limitAt (col);
        if (col == 0) { limitTopLine.startNewSubPath (x, yOf (limit)); limitBottomLine.startNewSubPath (x, yOf (-limit)); }
        else { limitTopLine.lineTo (x, yOf (limit)); limitBottomLine.lineTo (x, yOf (-limit)); }
    }
    g.setColour (ui::red.withAlpha (0.18f));
    g.strokePath (limitTopLine, juce::PathStrokeType (0.9f));
    g.strokePath (limitBottomLine, juce::PathStrokeType (0.9f));

    juce::Path top, bottom, body, clipTop, clipBottom, holdTop, holdBottom;
    bool topStarted = false, bottomStarted = false, clipTStarted = false,
         clipBStarted = false, holdTStarted = false, holdBStarted = false;

    for (int col = 0; col < scopeColumns; ++col)
    {
        const auto x = xAt (col);
        const auto yt = yOf (tops[(size_t) col]);
        const auto yb = yOf (bottoms[(size_t) col]);
        if (! topStarted) { top.startNewSubPath (x, yt); topStarted = true; } else top.lineTo (x, yt);
        if (! bottomStarted) { bottom.startNewSubPath (x, yb); bottomStarted = true; } else bottom.lineTo (x, yb);

        if (tops[(size_t) col] >= limitAt (col) * 0.995f)
        {
            if (! clipTStarted) { clipTop.startNewSubPath (x, yt); clipTStarted = true; } else clipTop.lineTo (x, yt);
        }
        else clipTStarted = false;

        if (bottoms[(size_t) col] <= -limitAt (col) * 0.995f)
        {
            if (! clipBStarted) { clipBottom.startNewSubPath (x, yb); clipBStarted = true; } else clipBottom.lineTo (x, yb);
        }
        else clipBStarted = false;

        if (heldClipTop[(size_t) col] >= limitAt (col) * 0.995f)
        {
            if (! holdTStarted) { holdTop.startNewSubPath (x, yOf (heldClipTop[(size_t) col])); holdTStarted = true; }
            else holdTop.lineTo (x, yOf (heldClipTop[(size_t) col]));
        }
        else holdTStarted = false;

        if (heldClipBottom[(size_t) col] <= -limitAt (col) * 0.995f)
        {
            if (! holdBStarted) { holdBottom.startNewSubPath (x, yOf (heldClipBottom[(size_t) col])); holdBStarted = true; }
            else holdBottom.lineTo (x, yOf (heldClipBottom[(size_t) col]));
        }
        else holdBStarted = false;
    }

    body = top;
    for (int col = scopeColumns - 1; col >= 0; --col)
        body.lineTo (xAt (col), yOf (bottoms[(size_t) col]));
    body.closeSubPath();

    // Teal glass body of the output wave.
    juce::ColourGradient wave (ui::cyan.withAlpha (0.42f), 0.0f, plot.getY(),
                               ui::cyanDim.withAlpha (0.10f), 0.0f, plot.getBottom(), false);
    wave.addColour (0.5, ui::cyan.withAlpha (0.26f));
    g.setGradientFill (wave);
    g.fillPath (body);

    // Only the held peaks that actually touch the ceiling are tinted red.
    // The body of the wave always stays in its original cyan colour.
    const auto drawClippedPeak = [&] (const std::array<float, scopeColumns>& peaks,
                                      const std::function<float (int)>& limitAtFn, bool above)
    {
        juce::Path region;
        bool started = false;
        int firstCol = 0, lastCol = 0;

        for (int col = 0; col < scopeColumns; ++col)
        {
            const auto v = peaks[(size_t) col];
            const auto limit = limitAtFn (col);
            const bool clipped = above ? (v >= limit * 0.995f) : (v <= -limit * 0.995f);
            if (! clipped) { started = false; continue; }

            const auto x = xAt (col);
            const auto yPeak = yOf (v);
            if (! started)
            {
                region.startNewSubPath (x, yOf (above ? limit : -limit));
                region.lineTo (x, yPeak);
                firstCol = col;
                started = true;
            }
            else region.lineTo (x, yPeak);
            lastCol = col;
        }
        if (! started) return;

        const auto lastLimit = limitAtFn (lastCol);
        region.lineTo (xAt (lastCol), yOf (above ? lastLimit : -lastLimit));
        region.closeSubPath();
        const auto limitY = yOf (above ? limitAtFn (firstCol)
                                       : -limitAtFn (firstCol));
        juce::ColourGradient fill (ui::red.withAlpha (0.62f), 0.0f, limitY,
                                   ui::orange.withAlpha (0.18f), 0.0f,
                                   above ? plot.getY() : plot.getBottom(), false);
        g.setGradientFill (fill);
        g.fillPath (region);
    };
    drawClippedPeak (heldClipTop, limitAt, true);
    drawClippedPeak (heldClipBottom, limitAt, false);

    g.setColour (ui::cyan.withAlpha (0.12f));
    g.strokePath (top, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
    g.strokePath (bottom, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
    juce::ColourGradient edge (ui::cyan.withAlpha (0.85f), 0.0f, plot.getY(),
                               ui::cyan.withAlpha (0.45f), 0.0f, plot.getBottom(), false);
    g.setGradientFill (edge);
    g.strokePath (top, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));
    g.strokePath (bottom, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));

    // Only the parts beyond the ceiling glow red - never the whole waveform.
    const auto strokeClipped = [&] (juce::Path& path, float alpha)
    {
        g.setColour (ui::red.withAlpha (0.22f * alpha));
        g.strokePath (path, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved));
        g.setColour (ui::orange.withAlpha (0.80f * alpha));
        g.strokePath (path, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved));
    };
    strokeClipped (holdTop, 0.55f);
    strokeClipped (holdBottom, 0.55f);
    strokeClipped (clipTop, 1.0f);
    strokeClipped (clipBottom, 1.0f);
}
LedMeter::LedMeter (SonolumiClipperAudioProcessor& p, bool isInput)
    : processor (p), input (isInput)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

void LedMeter::timerCallback()
{
    const auto peaks = input ? processor.getEngine().getInputPeaks()
                             : processor.getEngine().getOutputPeaks();

    // The INPUT meter shows the drive reaching the clipper, so it must follow
    // the INPUT knob. The OUTPUT meter is already post output-gain.
    float inGain = 1.0f;
    if (input)
    {
        const auto dbIn = rawValue (processor, params::input);
        inGain = dbIn <= -23.9f ? 0.0f : juce::Decibels::decibelsToGain (dbIn);
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto db = juce::Decibels::gainToDecibels (peaks[(size_t) ch] * inGain, -72.0f);
        levelDb[(size_t) ch] = db > levelDb[(size_t) ch]
            ? db
            : juce::jmax (-72.0f, levelDb[(size_t) ch] - 0.9f);
        peakHoldDb[(size_t) ch] = juce::jmax (db, peakHoldDb[(size_t) ch] - 0.30f);
    }

    repaint();
}

void LedMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    juce::ColourGradient panelGradient (ui::panelLight, r.getX(), r.getY(),
                                        ui::panelDark, r.getRight(), r.getBottom(), false);
    g.setGradientFill (panelGradient);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 0.8f);

    auto inner = r.reduced (7.0f, 6.0f);
    auto header = inner.removeFromTop (14.0f);

    g.setFont (SonolumiLookAndFeel::monoFont (14.0f));
    g.setColour (ui::muted);
    g.drawText (input ? "INPUT" : "OUTPUT", header, juce::Justification::centred, false);

    auto readout = inner.removeFromTop (22.0f);
    const auto maxDb = juce::jmax (levelDb[0], levelDb[1]);

    g.setFont (SonolumiLookAndFeel::monoFont (17.0f));
    g.setColour (maxDb > -0.1f ? ui::red : ui::text.withAlpha (0.95f));
    g.drawText (maxDb <= -60.0f ? "-inf dB" : juce::String (maxDb, 1) + " dB",
                readout, juce::Justification::centred, false);

    auto footer = inner.removeFromBottom (30.0f);
    auto labels = inner.removeFromBottom (10.0f);
    auto meter = inner.reduced (0.0f, 2.0f);

    const auto scaleWidth = 26.0f;
    auto scaleArea = meter.removeFromRight (scaleWidth);
    const auto barGap = 5.0f;
    const auto barsWidth = juce::jmin (meter.getWidth() - 6.0f, 50.0f);
    const auto barWidth = (barsWidth - barGap) * 0.5f;
    const auto barsLeft = meter.getCentreX() - barsWidth * 0.5f;

    const auto leftBar = juce::Rectangle<float> (barsLeft, meter.getY(), barWidth, meter.getHeight());
    const auto rightBar = leftBar.translated (barWidth + barGap, 0.0f);

    const auto drawBar = [&] (int channel, juce::Rectangle<float> bar)
    {
        juce::ColourGradient empty (ui::panelDark.brighter (0.07f), bar.getX(), bar.getY(),
                                    ui::background, bar.getX(), bar.getBottom(), false);
        g.setGradientFill (empty);
        g.fillRoundedRectangle (bar, 3.5f);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawRoundedRectangle (bar, 3.5f, 1.0f);

        const auto t = juce::jlimit (0.0f, 1.0f, (levelDb[(size_t) channel] + 60.0f) / 60.0f);
        const auto levelY = bar.getBottom() - t * bar.getHeight();

        if (t > 0.002f)
        {
            auto fill = bar.withTop (levelY).reduced (1.5f, 0.0f);

            juce::ColourGradient glowGradient (ui::cyan.withAlpha (0.35f), 0.0f, bar.getBottom(),
                                               ui::red.withAlpha (0.35f), 0.0f, bar.getY(), false);
            g.setGradientFill (glowGradient);
            g.fillRoundedRectangle (fill.expanded (3.0f, 1.0f), 5.0f);

            juce::ColourGradient fillGradient (ui::red, 0.0f, bar.getY(),
                                               ui::cyan, 0.0f, bar.getBottom(), false);
            fillGradient.addColour (0.22, ui::orange);
            fillGradient.addColour (0.50, ui::green);
            fillGradient.addColour (0.78, ui::cyan);
            g.setGradientFill (fillGradient);
            g.fillRoundedRectangle (fill, 2.5f);

            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillRect (fill.getX(), levelY, fill.getWidth(), 1.4f);
        }

        // LED-style segment grooves.
        g.setColour (ui::text.withAlpha (0.055f));
        for (float y = bar.getY() + 5.0f; y < bar.getBottom(); y += 6.0f)
            g.drawLine (bar.getX() + 1.0f, y, bar.getRight() - 1.0f, y, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        for (float y = bar.getY() + 6.0f; y < bar.getBottom(); y += 6.0f)
            g.drawLine (bar.getX() + 1.0f, y, bar.getRight() - 1.0f, y, 1.0f);

        const auto peakT = juce::jlimit (0.0f, 1.0f, (peakHoldDb[(size_t) channel] + 60.0f) / 60.0f);
        const auto peakY = bar.getBottom() - peakT * bar.getHeight();

        if (peakT > 0.01f)
        {
            g.setColour (ui::orange.withAlpha (0.25f));
            g.fillRect (bar.getX() - 1.0f, peakY - 1.5f, bar.getWidth() + 2.0f, 4.0f);
            g.setColour (ui::orange);
            g.fillRect (bar.getX(), peakY - 1.0f, bar.getWidth(), 2.0f);
        }

        g.setFont (SonolumiLookAndFeel::monoFont (11.0f));
        g.setColour (ui::muted.withAlpha (0.75f));
        g.drawText (channel == 0 ? "L" : "R",
                    juce::Rectangle<float> (bar.getX(), labels.getY(), bar.getWidth(), labels.getHeight()),
                    juce::Justification::centred, false);
    };

    drawBar (0, leftBar);
    drawBar (1, rightBar);

    g.setFont (SonolumiLookAndFeel::monoFont (13.0f));
    g.setColour (ui::muted.withAlpha (0.6f));

    for (int d : { 0, -6, -12, -18, -24, -30, -36, -42, -48, -54, -60 })
    {
        const auto y = meter.getBottom() - (float) (d + 60) / 60.0f * meter.getHeight();
        g.drawText (juce::String (d),
                    juce::Rectangle<float> (scaleArea.getX(), y - 5.0f, scaleArea.getWidth(), 10.0f),
                    juce::Justification::centredRight, false);
    }

    g.setFont (SonolumiLookAndFeel::monoFont (11.0f));

    // Meter footers intentionally empty: values are shown in the adjacent table.
}

StatsPanel::StatsPanel (SonolumiClipperAudioProcessor& p, bool isInput)
    : processor (p), input (isInput)
{
    setInterceptsMouseClicks (false, false);
    grHistory.fill (0.0f);
    startTimerHz (20);
}

void StatsPanel::timerCallback()
{
    const auto& engine = processor.getEngine();
    const auto peaks = input ? engine.getInputPeaks() : engine.getOutputPeaks();

    peakDb = juce::Decibels::gainToDecibels (juce::jmax (peaks[0], peaks[1]), -72.0f);
    rmsDb = juce::Decibels::gainToDecibels (input ? engine.getInputRms() : engine.getOutputRms(), -72.0f);
    truePeakDb = juce::Decibels::gainToDecibels (engine.getTruePeak(), -72.0f);
    lufsI = juce::jmax (-70.0f, engine.getIntegratedLufs());
    lufsS = juce::jmax (-70.0f, engine.getShortTermLufs());
    crest = juce::jlimit (0.0f, 40.0f, peakDb - rmsDb);

    const auto rawGr = engine.getGainReduction();
    gr = rawGr > gr ? rawGr : juce::jmax (0.0f, gr - 0.35f);

    grHistory[(size_t) historyWrite] = gr;
    historyWrite = (historyWrite + 1) % historySize;

    repaint();
}

void StatsPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    juce::ColourGradient panelGradient (ui::panelLight, r.getX(), r.getY(),
                                        ui::panelDark, r.getRight(), r.getBottom(), false);
    g.setGradientFill (panelGradient);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 0.8f);

    auto inner = r.reduced (7.0f, 6.0f);
    auto header = inner.removeFromTop (13.0f);


    struct Row { const char* label; juce::String value; juce::Colour colour; };
    std::array<Row, 3> rows;

    if (input)
    {
        rows = { { { "PEAK", juce::String (peakDb, 1) + " dB", ui::text },
                   { "RMS", juce::String (rmsDb, 1) + " dB", ui::cyan },
                   { "CREST", juce::String (crest, 1) + " dB", ui::orange } } };
    }
    else
    {
        rows = { { { "TP", juce::String (truePeakDb, 1) + " dB",
                     truePeakDb > -0.2f ? ui::red : ui::cyan },
                   { "LUFS-I", juce::String (lufsI, 1), ui::text },
                   { "LUFS-S", juce::String (lufsS, 1), ui::green } } };
    }

    const auto rowHeight = juce::jmax (12.0f, inner.getHeight() / 3.0f);

    for (auto& row : rows)
    {
        auto line = inner.removeFromTop (rowHeight);
        g.setFont (SonolumiLookAndFeel::monoFont (13.0f));
        g.setColour (ui::muted.withAlpha (0.9f));
        g.drawText (row.label, line.removeFromLeft (line.getWidth() * 0.52f),
                    juce::Justification::centredLeft, false);
        g.setFont (SonolumiLookAndFeel::monoFont (14.0f));
        g.setColour (row.colour.withAlpha (0.95f));
        g.drawText (row.value, line, juce::Justification::centredRight, false);

        g.setColour (ui::text.withAlpha (0.05f));
        g.drawLine (line.getX(), line.getBottom(), line.getRight(), line.getBottom(), 0.8f);
    }
}

BandStrip::BandStrip (SonolumiClipperAudioProcessor& p, int bandIndex)
    : processor (p), band (bandIndex)
{
    modeBox.addItemList (getClipModeNames(), 1);
    modeBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modeBox);

    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setRange (-12.0, 12.0, 0.01);
    gainSlider.setDoubleClickReturnValue (true, 0.0);
    gainSlider.setResetValue (0.0);
    gainSlider.setName ("Band " + juce::String (band + 1) + " threshold");
    gainSlider.setTooltip ("Per-band ceiling offset. Negative clips this band harder; positive leaves it cleaner.");
    addAndMakeVisible (gainSlider);

    muteButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (false);
    muteButton.setTooltip ("Mute this band");
    soloButton.setTooltip ("Solo this band");
    muteButton.setColour (juce::TextButton::buttonOnColourId, ui::cyan);
    soloButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
    lastMbOn = rawValue (processor, params::multiband) > 0.5f;
    gainSlider.setColour (juce::Slider::trackColourId, lastMbOn ? ui::cyan : ui::muted.withAlpha (0.25f));
    muteButton.setVisible (false);
    soloButton.setVisible (false);

    const auto number = juce::String (band + 1);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, juce::String ("bandMode") + number, modeBox);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, juce::String ("bandGain") + number, gainSlider);
    muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, juce::String ("bandMute") + number, muteButton);

    soloButton.onClick = [this]
    {
        if (auto* parameter = processor.apvts.getParameter (params::bandSolo))
        {
            auto* raw = processor.apvts.getRawParameterValue (params::bandSolo);
            const auto current = raw != nullptr ? (int) raw->load() : 0;
            const auto next = current == band + 1 ? 0 : band + 1;
            parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) next));
        }
    };

    startTimerHz (12);
}

void BandStrip::setBandActive (bool shouldBeActive)
{
    active = shouldBeActive;
    repaint();
}

void BandStrip::timerCallback()
{
    // Solo / mute state — light the strip when a band is soloed or muted.
    bool isSolo = false;
    int solo = 0;
    if (auto* raw = processor.apvts.getRawParameterValue (params::bandSolo))
    {
        solo = (int) raw->load();
        isSolo = solo == band + 1;
        soloButton.setToggleState (isSolo, juce::dontSendNotification);
    }
    const auto muteId = (juce::String ("bandMute") + juce::String (band + 1)).toRawUTF8();
    const bool isMute = rawValue (processor, muteId) > 0.5f;
    // Own the active state here only: the editor used to set it from a second
    // timer at a different rate, which made the band frames flicker.
    const bool mbOn = rawValue (processor, params::multiband) > 0.5f;
    if (mbOn != lastMbOn)
    {
        lastMbOn = mbOn;
        gainSlider.setColour (juce::Slider::trackColourId, mbOn ? ui::cyan : ui::muted.withAlpha (0.25f));
    }
    active = mbOn;

    // Real per-band metering, smoothed like the input/output LED meters.
    const auto& engine = processor.getEngine();
    const bool audible = rawValue (processor, params::multiband) > 0.5f
                         && !isMute && (solo == 0 || isSolo);
    const auto peak = audible ? engine.getBandPeak (band) : 0.0f;
    const auto db = juce::Decibels::gainToDecibels (peak, -72.0f);

    levelDb = db > levelDb ? db : juce::jmax (-72.0f, levelDb - 1.2f);
    peakHoldDb = juce::jmax (db, peakHoldDb - 0.35f);
    // With EQ off there is no per-band processing; show the global GR in each
    // band so the readout still responds to drive and threshold changes.
    const auto rawGr = mbOn ? engine.getBandGainReduction (band)
                            : engine.getGainReduction();
    grDb = rawGr > grDb ? rawGr : juce::jmax (0.0f, grDb - 0.25f);

    repaint();
}

void BandStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool mbOn = rawValue (processor, params::multiband) > 0.5f;

    // Channel-strip enclosure.
    juce::ColourGradient panel (ui::panelLight.withAlpha (0.30f), r.getX(), r.getY(),
                                ui::panelDark.withAlpha (0.85f), r.getX(), r.getBottom(), false);
    g.setGradientFill (panel);
    g.fillRoundedRectangle (r, 6.0f);
    // EQ on lights only the frame — the panel skin stays dark and calm.
    g.setColour (active ? ui::cyan.withAlpha (0.90f) : ui::muted.withAlpha (0.25f));
    g.drawRoundedRectangle (r, 6.0f, active ? 2.4f : 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 0.8f);

    auto inner = r.reduced (8.0f, 6.0f);

    // Header: BAND label, its gain, and its gain reduction in dB.
    auto header = inner.removeFromTop (18.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (10.0f));
    g.setColour (ui::cyan.withAlpha (mbOn ? 0.95f : 0.5f));
    g.drawText ("BAND " + juce::String (band + 1),
                header.removeFromLeft (header.getWidth() * 0.32f),
                juce::Justification::centredLeft, false);
    auto grArea = header.removeFromRight (header.getWidth() * 0.42f);

    const auto gainId = juce::String ("bandGain") + juce::String (band + 1);
    const auto thresholdOffset = rawValue (processor, gainId.toRawUTF8());
    g.setColour (ui::orange.withAlpha (mbOn ? 0.95f : 0.5f));
    g.drawText ("THR " + juce::String (thresholdOffset > 0.0f ? "+" : "")
                       + juce::String (thresholdOffset, 1),
                header, juce::Justification::centred, false);
    g.setColour (ui::red.withAlpha (mbOn ? 0.95f : 0.4f));
    g.drawText ("GR " + juce::String (grDb, 1) + " dB", grArea,
                juce::Justification::centredRight, false);

    // Components reserved by resized(): mode box, gap, gain slider.
    inner.removeFromTop (22.0f + 10.0f + 30.0f);

    // Meter and its readout are anchored to the bottom so they stay visible at
    // the smallest window size.
    auto meter = inner.removeFromBottom (24.0f);
    inner.removeFromBottom (2.0f);
    auto readout = inner.removeFromBottom (14.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (10.5f));
    g.setColour (ui::cyan.withAlpha (mbOn ? 0.95f : 0.4f));
    g.drawText ("LVL " + (levelDb <= -60.0f ? juce::String ("-inf") : juce::String (levelDb, 1)),
                readout.removeFromLeft (readout.getWidth() * 0.55f),
                juce::Justification::centredLeft, false);
    g.setColour (ui::orange.withAlpha (mbOn ? 0.95f : 0.4f));
    g.drawText ("GR " + juce::String (grDb, 1) + " dB", readout,
                juce::Justification::centredRight, false);

    // One-line LED-style meter: cyan→green→orange→red by band level,
    // with a peak-hold marker and an orange gain-reduction bar beneath it.
    g.setColour (ui::background.withAlpha (0.95f)); g.fillRoundedRectangle (meter, 3.0f);
    g.setColour (ui::muted.withAlpha (0.28f)); g.drawRoundedRectangle (meter, 3.0f, 0.8f);

    const auto t = juce::jlimit (0.0f, 1.0f, (levelDb + 60.0f) / 60.0f);
    if (t > 0.002f)
    {
        auto fill = meter.withWidth (meter.getWidth() * t).reduced (1.0f, 1.0f);
        juce::ColourGradient grad (ui::cyan, fill.getX(), 0.0f,
                                   ui::red, fill.getRight(), 0.0f, false);
        grad.addColour (0.35, ui::green);
        grad.addColour (0.70, ui::orange);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fill, 2.0f);
    }

    // LED segment grooves.
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (float x = meter.getX() + 5.0f; x < meter.getRight() - 1.0f; x += 6.0f)
        g.drawVerticalLine (juce::roundToInt (x), juce::roundToInt (meter.getY() + 1.0f),
                            juce::roundToInt (meter.getBottom() - 1.0f));

    // Peak hold.
    const auto pt = juce::jlimit (0.0f, 1.0f, (peakHoldDb + 60.0f) / 60.0f);
    if (pt > 0.01f)
    {
        const auto px = meter.getX() + meter.getWidth() * pt;
        g.setColour (ui::orange.withAlpha (0.30f)); g.fillRect (px - 2.0f, meter.getY(), 4.0f, meter.getHeight());
        g.setColour (ui::orange); g.fillRect (px - 1.0f, meter.getY(), 2.0f, meter.getHeight());
    }

    // Gain reduction as a thin orange bar along the base of the same meter.
    const auto gt = juce::jlimit (0.0f, 1.0f, grDb / 24.0f);
    if (gt > 0.01f)
    {
        auto grBar = meter.withLeft (meter.getRight() - meter.getWidth() * gt)
                          .withY (meter.getBottom() - 4.0f).withHeight (3.0f);
        g.setColour (ui::orange.withAlpha (0.90f)); g.fillRect (grBar);
    }

}

void BandStrip::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (18);                 // BAND header (drawn in paint)
    modeBox.setBounds (r.removeFromTop (22));
    r.removeFromTop (10);                  // breathing room under the saturation menu
    gainSlider.setBounds (r.removeFromTop (30));
    // Remaining space is the readout + one-line level/GR meter (drawn in paint).
}


// ---- Sonolumi additions (restored after source recovery) ----
LitButton::LitButton (const juce::String& text) : juce::TextButton (text) { startTimerHz (30); }
void LitButton::timerCallback() { const float target=(isDown()||getToggleState())?1.0f:0.0f; const float next=glow+(target-glow)*0.3f; glow=(next-target>-0.01f&&next-target<0.01f)?target:next; getProperties().set("glow",glow); repaint(); }

InfoOverlay::InfoOverlay() { setInterceptsMouseClicks (true, true); }
void InfoOverlay::show() { if (getParentComponent()) setBounds (getParentComponent()->getLocalBounds()); setVisible (true); toFront (true); grabKeyboardFocus(); }

void MainDisplay::mouseDoubleClick (const juce::MouseEvent& event)
{
    // Double-click restores the factory crossover; right-click enters an exact value.
    const int idx = crossoverAt (event.position);
    if (idx < 0) return;
    static const float defaults[3] = { 120.0f, 800.0f, 5000.0f };
    setCrossover (idx, defaults[idx]);
}

void InfoOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.60f));
    auto card = juce::Rectangle<float> (620.0f, 530.0f).withCentre (juce::Point<float> (getWidth()*0.5f, getHeight()*0.5f));
    g.setColour (ui::panelDark); g.fillRoundedRectangle (card, 12.0f);
    g.setColour (ui::orange.withAlpha (0.85f)); g.drawRoundedRectangle (card, 12.0f, 1.4f);
    float y = card.getY() + 16.0f;
    auto line = [&] (const char* text, float size, juce::Colour col, bool bold=false)
    {
        if (y > card.getBottom() - 50.0f) return;
        g.setColour (col); g.setFont (SonolumiLookAndFeel::uiFont (size, bold));
        g.drawFittedText (text, juce::Rectangle<int> ((int)card.getX()+18, (int)y, (int)card.getWidth()-36, (int)(size+10)), juce::Justification::centredLeft, 2);
        y += size + 12.0f;
    };
    line ("SONOLUMI CLIPPER", 20.0f, ui::orange, true);
    line ("by Sonolumi Audio  -  SOUND 2 LIGHT", 12.0f, ui::muted);
    line ("WHAT IT IS", 13.0f, ui::orange, true);
    line ("A mastering clipper: 4-band clipping, 11 curves including TRANSPARENT, M/S, oversampling to 32x, delta and A/B.", 11.0f, ui::text);
    line ("WHY UNIQUE", 13.0f, ui::orange, true);
    line ("SOUND 2 LIGHT: controls and analyzer glow with signal level. The waveform marks the ceiling and paints clipped peaks red - you see what is being clipped instantly.", 11.0f, ui::text);
    line ("SECTIONS", 13.0f, ui::orange, true);
    line ("ANALYZER - spectrum + waveform; drag or double-click crossover lines to set exact Hz.", 11.0f, ui::text);
    line ("INPUT / OUTPUT / CEILING - gain and clip ceiling. MIX / SHAPE / STEREO - blend and width.", 11.0f, ui::text);
    line ("MODE - HARD, SMOOTH, CRISP, TUBE, TAPE, GERMANIUM, SILICON, BROKEN SPEAKER, GUITAR AMP, SOFT PRO.", 11.0f, ui::text);
    line ("4-BAND - three crossovers, per-band mode / gain / mute / solo. M/S, DELTA, LINK, A/B, 4-BAND.", 11.0f, ui::text);
    line ("Knobs/sliders: click or drag to set, double-click restores init, right-click types an exact value.", 11.0f, ui::muted);
    auto done = juce::Rectangle<float> (90.0f, 26.0f).withCentre (juce::Point<float> (card.getCentreX(), card.getBottom() - 22.0f));
    g.setColour (ui::orange); g.fillRoundedRectangle (done, 6.0f);
    g.setColour (juce::Colours::black); g.setFont (SonolumiLookAndFeel::uiFont (12.0f, true));
    g.drawText ("DONE", done.toNearestInt(), juce::Justification::centred, false);

    const auto licence = licenceBounds();
    g.setColour (ui::cyanDim.withAlpha (0.9f)); g.fillRoundedRectangle (licence, 6.0f);
    g.setColour (ui::text); g.setFont (SonolumiLookAndFeel::uiFont (11.0f));
    g.drawText ("LICENCE", licence.toNearestInt(), juce::Justification::centred, false);
}
juce::Rectangle<float> InfoOverlay::licenceBounds() const
{
    const auto card = juce::Rectangle<float> (620.0f, 530.0f)
        .withCentre (juce::Point<float> (getWidth() * 0.5f, getHeight() * 0.5f));
    return juce::Rectangle<float> (110.0f, 26.0f)
        .withCentre (juce::Point<float> (card.getCentreX() - 120.0f, card.getBottom() - 22.0f));
}
void InfoOverlay::mouseDown (const juce::MouseEvent& event)
{
    if (licenceBounds().contains (event.position))
    {
        if (onLicence) onLicence();
        return;
    }
    setVisible (false);
}
bool InfoOverlay::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { setVisible (false); return true; } return false; }
} // namespace sonolumi