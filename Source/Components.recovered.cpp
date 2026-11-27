#include "Components.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"
#include "ClipModes.h"

#include <JuceHeader.h>
#include "Log.h"

namespace sonolumi
{

namespace
{
float rawValue (const SonolumiClipperAudioProcessor& processor, const char* id)
{
    if (auto* v = processor.apvts.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

juce::String frequencyText (float hz)
{
    if (hz >= 1000.0f)
        return juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + "k";
    return juce::String (juce::roundToInt (hz));
}
} // namespace

void Screw::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    juce::ColourGradient grad (ui::metalLight, r.getX(), r.getY(),
                               ui::panelDark, r.getRight(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillEllipse (r);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (r, 1.0f);
    g.setColour (ui::background.withAlpha (0.8f));
    g.drawLine (r.getX() + 4.0f, r.getCentreY() + 2.0f,
                r.getRight() - 4.0f, r.getCentreY() - 2.0f, 1.4f);
}

void Handle::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    juce::ColourGradient grad (ui::metalLight, r.getX(), r.getY(),
                               ui::panelDark, r.getRight(), r.getBottom(), false);
    grad.addColour (0.45, ui::metal);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (r, 7.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (r.getX() + 4.0f, r.getY() + 8.0f, r.getX() + 4.0f, r.getBottom() - 8.0f, 1.0f);
}

void SonolumiLogo::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const auto logo = SonolumiLookAndFeel::logoFont (juce::jlimit (20.0f, 34.0f, area.getHeight() * 0.58f));
    const auto clipperFont = SonolumiLookAndFeel::uiFont (juce::jlimit (9.0f, 14.0f, area.getHeight() * 0.22f), false);

    const juce::String son ("SON"), lumi ("LUMI"), clipper ("CLIPPER");
    const auto sonWidth = juce::GlyphArrangement::getStringWidth (logo, son);
    const auto lumiWidth = juce::GlyphArrangement::getStringWidth (logo, lumi);
    const auto clipperWidth = juce::GlyphArrangement::getStringWidth (clipperFont, clipper);
    const auto oSize = logo.getHeight() * 0.72f;
    const auto gap = logo.getHeight() * 0.06f;
    const auto total = sonWidth + oSize + lumiWidth + gap * 2.0f + clipperWidth;

    auto x = area.getCentreX() - total * 0.5f;
    const auto textY = area.getCentreY() - logo.getHeight() * 0.52f;

    g.setFont (logo);
    g.setColour (ui::text);
    g.drawText (son, juce::Rectangle<float> (x, textY, sonWidth, logo.getHeight()),
                juce::Justification::centredLeft, false);
    x += sonWidth + gap;

    const auto oCentre = juce::Point<float> (x + oSize * 0.5f, area.getCentreY() + 1.0f);
    const auto oRadius = oSize * 0.5f;

    for (int i = 5; i >= 1; --i)
    {
        g.setColour (ui::cyan.withAlpha (0.035f * (float) i));
        g.fillEllipse (oCentre.x - oRadius - (float) i * 4.0f,
                       oCentre.y - oRadius - (float) i * 4.0f,
                       oRadius * 2.0f + (float) i * 8.0f,
                       oRadius * 2.0f + (float) i * 8.0f);
    }

    juce::ColourGradient glow (juce::Colours::white, oCentre.x, oCentre.y,
                               ui::cyan.withAlpha (0.0f), oCentre.x + oRadius, oCentre.y, true);
    glow.addColour (0.3, ui::cyan.withAlpha (0.9f));
    g.setGradientFill (glow);
    g.fillEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f);

    g.setColour (ui::cyan);
    g.drawEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f, 3.5f);
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.drawEllipse (oCentre.x - oRadius * 0.55f, oCentre.y - oRadius * 0.55f,
                   oRadius * 1.1f, oRadius * 1.1f, 1.2f);
    g.setColour (juce::Colours::white);
                   oRadius * 1.1f, oRadius * 1.1f, 1.2f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (oCentre.x - oRadius * 0.12f, oCentre.y - oRadius * 0.12f,
                   oRadius * 0.24f, oRadius * 0.24f);

    x += oSize + gap;
    g.setFont (logo);
    g.setColour (ui::text);
    g.drawText (lumi, juce::Rectangle<float> (x, textY, lumiWidth, logo.getHeight()),
                juce::Justification::centredLeft, false);

    x += lumiWidth + gap * 2.0f;
    g.setFont (clipperFont);
    g.setColour (ui::muted);
    g.drawText (clipper, juce::Rectangle<float> (x, area.getCentreY() - clipperFont.getHeight() * 0.55f,
                                                 clipperWidth + 4.0f, clipperFont.getHeight()),
                juce::Justification::centredLeft, false);
}

void SwedenBadge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto flag = r.removeFromLeft (42.0f).withSizeKeepingCentre (38.0f, 25.0f);
    g.setColour (juce::Colour (0xff006aa7));
    g.fillRect (flag);
    g.setColour (juce::Colour (0xfffecc00));
    g.fillRect (flag.getX() + flag.getWidth() * 0.32f, flag.getY(), 5.0f, flag.getHeight());
    g.fillRect (flag.getX(), flag.getY() + flag.getHeight() * 0.43f, flag.getWidth(), 5.0f);
    g.setColour (ui::text.withAlpha (0.18f));
    g.drawRect (flag, 1.0f);

    r.removeFromLeft (7.0f);
    g.setFont (SonolumiLookAndFeel::uiFont (9.5f, false));
    g.setColour (ui::muted);
    g.drawText ("MADE IN", r.removeFromTop (r.getHeight() * 0.5f),
                juce::Justification::bottomLeft, false);
    g.setFont (SonolumiLookAndFeel::uiFont (11.0f, true));
    g.setColour (ui::text);
    g.drawText ("SWEDEN", r, juce::Justification::topLeft, false);
}

void Tagline::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setFont (SonolumiLookAndFeel::uiFont (10.0f, true));
    g.setColour (ui::text);
    // Glass reflection.
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f * (powerOn ? 1.0f : 0.3f)),
                                             oCentre.x, oCentre.y - oRadius,
                                             juce::Colours::transparentWhite,
                                             oCentre.x, oCentre.y, false));
    g.fillEllipse (oCentre.x - oRadius * 0.78f, oCentre.y - oRadius * 0.85f,
                   oRadius * 1.5f, oRadius * 0.75f);

    x += oSize + gap;
    g.setFont (logo);
    g.setColour (ui::text.withAlpha (textAlpha));
    g.drawText (lumi, juce::Rectangle<float> (x, textY, lumiWidth, logo.getHeight()),
                juce::Justification::centredLeft, false);

    x += lumiWidth + gap * 2.0f;
    g.setFont (clipperFont);
    g.setColour (ui::muted.withAlpha (powerOn ? 1.0f : 0.4f));
    g.drawText (clipper, juce::Rectangle<float> (x, area.getCentreY() - clipperFont.getHeight() * 0.55f,
                                                 clipperWidth + 4.0f, clipperFont.getHeight()),
                juce::Justification::centredLeft, false);
}
{
    auto area = getLocalBounds().toFloat();
    const auto logo = SonolumiLookAndFeel::logoFont (juce::jlimit (20.0f, 34.0f, area.getHeight() * 0.58f));
    const auto clipperFont = SonolumiLookAndFeel::uiFont (juce::jlimit (9.0f, 14.0f, area.getHeight() * 0.22f), false);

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
    g.setColour (ui::text);
    g.drawText (son, juce::Rectangle<float> (x, textY, sonWidth + 2.0f, logo.getHeight()),
                juce::Justification::centredLeft, false);
    x += sonWidth + gap;

    const auto oCentre = juce::Point<float> (x + oSize * 0.5f, area.getCentreY() + 1.0f);
    const auto oRadius = oSize * 0.5f;
    const auto glowStep = juce::jmax (2.0f, oRadius * 0.18f);

    for (int i = 5; i >= 1; --i)
    {
        g.setColour (ui::cyan.withAlpha (0.035f * (float) i));
        g.fillEllipse (oCentre.x - oRadius - (float) i * glowStep,
                       oCentre.y - oRadius - (float) i * glowStep,
                       oRadius * 2.0f + (float) i * glowStep * 2.0f,
                       oRadius * 2.0f + (float) i * glowStep * 2.0f);
    }

    juce::ColourGradient glow (juce::Colours::white, oCentre.x, oCentre.y,
                               ui::cyan.withAlpha (0.0f), oCentre.x + oRadius, oCentre.y, true);
    glow.addColour (0.3, ui::cyan.withAlpha (0.9f));
    g.setGradientFill (glow);
    g.fillEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f);

    g.setColour (ui::cyan);
    g.drawEllipse (oCentre.x - oRadius, oCentre.y - oRadius, oRadius * 2.0f, oRadius * 2.0f,
                   juce::jmax (2.0f, oRadius * 0.16f));
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.drawEllipse (oCentre.x - oRadius * 0.55f, oCentre.y - oRadius * 0.55f,
                   oRadius * 1.1f, oRadius * 1.1f, 1.2f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (oCentre.x - oRadius * 0.12f, oCentre.y - oRadius * 0.12f,
                   oRadius * 0.24f, oRadius * 0.24f);

    x += oSize + gap;
    g.setFont (logo);
    g.setColour (ui::text);
    g.drawText (lumi, juce::Rectangle<float> (x, textY, lumiWidth, logo.getHeight()),
                juce::Justification::centredLeft, false);

    x += lumiWidth + gap * 2.0f;
    g.setFont (clipperFont);
    g.setColour (ui::muted);
    g.drawText (clipper, juce::Rectangle<float> (x, area.getCentreY() - clipperFont.getHeight() * 0.55f,
                                                 clipperWidth + 4.0f, clipperFont.getHeight()),
                juce::Justification::centredLeft, false);
}

void SwedenBadge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto flag = r.removeFromLeft (42.0f).withSizeKeepingCentre (38.0f, 25.0f);
}

void MainDisplay::timerCallback()
{
    repaint();
}

float MainDisplay::xForFrequency (float frequency, juce::Rectangle<float> plot) const
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    processor.getScopeSamples (fftData.data(), 2048);
    window.multiplyWithWindowingTable (fftData.data(), 2048);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const auto sampleRate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0;
    const auto bins = 1024;

    juce::Path spectrum;
    spectrum.startNewSubPath (plot.getX(), plot.getBottom());

    const auto steps = juce::jmax (2, (int) plot.getWidth() / 2);

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto bin = juce::jlimit (0, bins - 1, (int) std::round (freq / (float) (sampleRate * 0.5) * (float) bins));
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) bin]);
        const auto db = juce::jlimit (-80.0f, 6.0f, 20.0f * std::log10 (magnitude / 256.0f));
        const auto y = juce::jmap (db, -80.0f, 6.0f, plot.getBottom(), plot.getY() + 4.0f);
        spectrum.lineTo (plot.getX() + t * plot.getWidth(), y);
    }

    spectrum.lineTo (plot.getRight(), plot.getBottom());
    spectrum.closeSubPath();

    juce::ColourGradient fill (ui::purple.withAlpha (0.35f), plot.getCentreX(), plot.getBottom(),
                               ui::cyan.withAlpha (0.1f), plot.getCentreX(), plot.getY(), false);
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
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) bin]);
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

    g.setFont (SonolumiLookAndFeel::monoFont (9.5f));
    g.setColour (ui::muted.withAlpha (0.8f));
    g.drawText ("40 Hz", juce::Rectangle<float> (xForFrequency (40.0f, plot) - 20.0f, plot.getY() - 14.0f, 40.0f, 12.0f),
                juce::Justification::centred, false);
    g.drawText ("120 Hz", juce::Rectangle<float> (xForFrequency (120.0f, plot) - 22.0f, plot.getY() - 14.0f, 44.0f, 12.0f),
                juce::Justification::centred, false);
    g.drawText ("1 kHz", juce::Rectangle<float> (xForFrequency (1000.0f, plot) - 20.0f, plot.getY() - 14.0f, 40.0f, 12.0f),
                juce::Justification::centred, false);
    g.drawText ("5 kHz", juce::Rectangle<float> (xForFrequency (5000.0f, plot) - 20.0f, plot.getY() - 14.0f, 40.0f, 12.0f),
                juce::Justification::centred, false);
    g.drawText ("15 kHz", juce::Rectangle<float> (xForFrequency (15000.0f, plot) - 22.0f, plot.getY() - 14.0f, 44.0f, 12.0f),
                juce::Justification::centred, false);

    // Crossover markers.
    const auto x1 = rawValue (processor, params::crossover1);
    const auto x2 = rawValue (processor, params::crossover2);
    const auto x3 = rawValue (processor, params::crossover3);
    for (auto f : { x1, x2, x3 })
    {
        const auto x = xForFrequency (f, plot);
        g.setColour (ui::orange.withAlpha (0.28f));
        for (float y = plot.getY(); y < plot.getBottom(); y += 7.0f)
            g.drawLine (x, y, x, juce::jmin (y + 3.0f, plot.getBottom()), 1.0f);
    }

    drawSpectrum (g, plot);
    drawCeiling (g, plot);

    auto transferArea = plot.removeFromBottom (78.0f).removeFromLeft (210.0f);
    drawTransfer (g, transferArea);
}

void MainDisplay::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> plot)
{
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    processor.getScopeSamples (fftData.data(), 2048);
    window.multiplyWithWindowingTable (fftData.data(), 2048);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const auto sampleRate = processor.getSampleRate() > 0.0 ? processor.getSampleRate() : 48000.0;
    const auto bins = 1024;

    juce::Path spectrum;
    spectrum.startNewSubPath (plot.getX(), plot.getBottom());

    const auto steps = juce::jmax (2, (int) plot.getWidth() / 2);
    auto peakMagnitude = 0.0f;

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto bin = juce::jlimit (0, bins - 1, (int) std::round (freq / (float) (sampleRate * 0.5) * (float) bins));
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) bin]);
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

    juce::ColourGradient fill (ui::purple.withAlpha (0.35f), plot.getCentreX(), plot.getBottom(),
                               ui::cyan.withAlpha (0.1f), plot.getCentreX(), plot.getY(), false);
    fill.addColour (0.35, ui::cyan.withAlpha (0.2f));
    g.setGradientFill (fill);
    g.fillPath (spectrum);

    juce::Path outline;
    outline.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 0; i <= steps; ++i)
    spectrum.startNewSubPath (plot.getX(), plot.getBottom());

    const auto steps = juce::jmax (2, (int) plot.getWidth() / 2);
    auto peakMagnitude = 0.0f;

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto bin = juce::jlimit (0, bins - 1, (int) std::round (freq / (float) (sampleRate * 0.5) * (float) bins));
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) bin]);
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

    juce::ColourGradient fill (ui::purple.withAlpha (0.35f), plot.getCentreX(), plot.getBottom(),
                               ui::cyan.withAlpha (0.1f), plot.getCentreX(), plot.getY(), false);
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
        const auto magnitude = juce::jmax (1.0e-7f, fftData[(size_t) bin]);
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
    const auto baseY = plot.getY() + 20.0f;

    juce::Path ceiling;
    ceiling.startNewSubPath (plot.getX(), baseY);

    const auto steps = juce::jmax (2, (int) plot.getWidth() / 3);

    for (int i = 0; i <= steps; ++i)
    {
        const auto t = (float) i / (float) steps;
        const auto freq = 20.0f * std::pow (1000.0f, t);
        const auto band = freq < x1 ? 0 : (freq < x2 ? 1 : (freq < x3 ? 2 : 3));
        const auto y = juce::jlimit (plot.getY() + 6.0f, plot.getY() + 64.0f,
                                     baseY + (-gains[(size_t) band] * 2.4f));
        ceiling.lineTo (plot.getX() + t * plot.getWidth(), y);
    }

    g.setColour (ui::red.withAlpha (0.12f));
    g.strokePath (ceiling, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    g.setColour (ui::red.withAlpha (0.95f));
    g.strokePath (ceiling, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    g.setFont (SonolumiLookAndFeel::monoFont (9.0f));
    g.setColour (ui::red.withAlpha (0.9f));
    g.drawText (juce::String (rawValue (processor, params::ceiling), 1) + " dB CEILING",
                juce::Rectangle<float> (plot.getX(), plot.getY() - 1.0f, 150.0f, 12.0f),
                juce::Justification::centredLeft, false);

    const std::array<float, 4> centres {
        (20.0f + x1) * 0.5f, (x1 + x2) * 0.5f, (x2 + x3) * 0.5f, (x3 + 20000.0f) * 0.5f
    g.drawText (juce::String (rawValue (processor, params::ceiling), 1) + " dB CEILING",
                juce::Rectangle<float> (plot.getX(), plot.getY() - 1.0f, 150.0f, 12.0f),
                juce::Justification::centredLeft, false);

    const std::array<float, 4> centres {
        (20.0f + x1) * 0.5f, (x1 + x2) * 0.5f, (x2 + x3) * 0.5f, (x3 + 20000.0f) * 0.5f
    };

    for (int i = 0; i < 4; ++i)
    {
        const auto x = xForFrequency (centres[(size_t) i], plot);
        const auto text = juce::String (gains[(size_t) i] >= 0.0f ? "+" : "") + juce::String (gains[(size_t) i], 1) + " dB";
        g.setFont (SonolumiLookAndFeel::monoFont (9.0f));
        g.setColour (ui::orange.withAlpha (0.9f));
        g.drawText (text, juce::Rectangle<float> (x - 27.0f, baseY + 20.0f, 54.0f, 14.0f),
                    juce::Justification::centred, false);
    }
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
    g.setFont (SonolumiLookAndFeel::monoFont (8.5f));
    g.setColour (ui::muted);
    g.drawText ("TRANSFER", title.removeFromLeft (52.0f), juce::Justification::centredLeft, false);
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
void MainDisplay::drawTransfer (juce::Graphics& g, juce::Rectangle<float> area)
{
    area = area.reduced (2.0f);
    g.setColour (ui::background.withAlpha (0.86f));
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (ui::cyanDim.withAlpha (0.35f));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    auto inner = area.reduced (8.0f, 5.0f);
    auto title = inner.removeFromTop (12.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (8.5f));
    g.setColour (ui::muted);
    g.drawText ("TRANSFER", title.removeFromLeft (52.0f), juce::Justification::centredLeft, false);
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
}

LedMeter::LedMeter (SonolumiClipperAudioProcessor& p, bool isInput)
    : processor (p), input (isInput)











































LedMeter::LedMeter (SonolumiClipperAudioProcessor& p, bool isInput)
    : processor (p), input (isInput)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}
    }

    const auto span = juce::jmax (64, (int) plot.getWidth() * 2);
    juce::Path wave;
    bool started = false;

    for (int i = 0; i < span; ++i)
    {
        const auto index = juce::jlimit (0, (int) samples.size() - 1, start + i);
        const auto x = plot.getX() + (float) i / (float) span * plot.getWidth();
        const auto y = juce::jmap (juce::jlimit (-1.0f, 1.0f, samples[(size_t) index] * 1.1f),
                                   -1.0f, 1.0f, plot.getBottom() - 2.0f, plot.getY() + 2.0f);
        if (! started)
        {
            wave.startNewSubPath (x, y);
            started = true;
        }
        else
        {
            wave.lineTo (x, y);
        }
    }

    g.setColour (ui::purple.withAlpha (0.18f));
    g.strokePath (wave, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (ui::cyan.withAlpha (0.9f));
    g.strokePath (wave, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
}

LedMeter::LedMeter (SonolumiClipperAudioProcessor& p, bool isInput)
    : processor (p), input (isInput)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

void LedMeter::timerCallback()
{
    const auto level = input ? processor.getEngine().getInputPeak()
                             : processor.getEngine().getOutputPeak();
    const auto db = juce::Decibels::gainToDecibels (level, -72.0f);
    peakHoldDb = juce::jmax (db, peakHoldDb - 0.35f);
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

    auto inner = r.reduced (6.0f);
    auto header = inner.removeFromTop (18.0f);
    auto footer = inner.removeFromBottom (28.0f);
    auto meter = inner.reduced (4.0f, 3.0f);

    g.setFont (SonolumiLookAndFeel::monoFont (10.0f));
    g.setColour (ui::muted);
    g.drawText (input ? "INPUT" : "OUTPUT", header, juce::Justification::centred, false);

    const auto level = input ? processor.getEngine().getInputPeak()
                             : processor.getEngine().getOutputPeak();
    const auto db = juce::Decibels::gainToDecibels (level, -72.0f);

    constexpr int segments = 22;
    const auto gap = 2.0f;
    const auto segHeight = (meter.getHeight() - gap * (segments - 1)) / (float) segments;

    for (int i = 0; i < segments; ++i)
    {
        const auto t = (float) i / (float) (segments - 1);
        const auto dbAt = -60.0f + t * 60.0f;
        const auto y = meter.getBottom() - (float) (i + 1) * segHeight - (float) i * gap;
        const auto seg = juce::Rectangle<float> (meter.getX(), y, meter.getWidth(), segHeight);

        juce::Colour colour = t < 0.7f
            ? ui::cyan.interpolatedWith (ui::green, t / 0.7f)
            : ui::orange.interpolatedWith (ui::red, (t - 0.7f) / 0.3f);

        if (db >= dbAt)
        {
            g.setColour (colour.withAlpha (0.18f));
            g.fillRoundedRectangle (seg.expanded (1.0f), 1.5f);
            g.setColour (colour);
            g.fillRoundedRectangle (seg, 1.5f);
        }
        else
        {
            g.setColour (ui::text.withAlpha (0.055f));
            g.fillRoundedRectangle (seg, 1.5f);
        }
    }

    const auto peakT = juce::jlimit (0.0f, 1.0f, (peakHoldDb + 60.0f) / 60.0f);
    const auto peakY = meter.getBottom() - peakT * meter.getHeight();
    g.setColour (ui::orange.withAlpha (0.9f));
    g.fillRect (meter.getX(), peakY - 1.0f, meter.getWidth(), 2.0f);

    g.setFont (SonolumiLookAndFeel::monoFont (9.0f));
    g.setColour (ui::text.withAlpha (0.8f));
    g.drawText (juce::String (juce::jmax (-60.0f, db), 1) + " dB", footer.removeFromTop (13.0f),
                juce::Justification::centred, false);
    g.setFont (SonolumiLookAndFeel::monoFont (8.5f));
    g.setColour (ui::orange.withAlpha (0.85f));
    g.drawText ("GR " + juce::String (processor.getEngine().getGainReduction(), 1) + " dB",
                footer, juce::Justification::centred, false);

    g.setFont (SonolumiLookAndFeel::monoFont (7.5f));
    g.setColour (ui::muted.withAlpha (0.65f));
    for (int d = 0; d >= -60; d -= 12)
    {
        const auto y = meter.getBottom() - (float) (d + 60) / 60.0f * meter.getHeight();
        g.drawText (juce::String (d), juce::Rectangle<float> (meter.getRight() - 18.0f, y - 5.0f, 18.0f, 10.0f),
                    juce::Justification::centredRight, false);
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
    addAndMakeVisible (gainSlider);

    muteButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (false);
    muteButton.setTooltip ("Mute this band");
    soloButton.setTooltip ("Solo this band");
    addAndMakeVisible (muteButton);
    addAndMakeVisible (soloButton);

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

































    const auto gainId = juce::String ("bandGain") + juce::String (band + 1);
    const auto gain = rawValue (processor, gainId.toRawUTF8());
    g.setColour (ui::orange.withAlpha (0.85f));
    g.drawText (juce::String (gain, 1) + " dB",
                r.reduced (7.0f).removeFromBottom (12.0f), juce::Justification::centredRight, false);
}

void BandStrip::resized()
{
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (16.0f);
    modeBox.setBounds (r.removeFromTop (22));
    r.removeFromTop (2);
    gainSlider.setBounds (r.removeFromTop (18));
    r.removeFromTop (2);

    auto buttons = r.removeFromTop (20);
    muteButton.setBounds (buttons.removeFromLeft (28));
    buttons.removeFromLeft (3);
    soloButton.setBounds (buttons.removeFromLeft (28));
}

} // namespace sonolumi








































































































































        rows = { { { "PEAK", juce::String (peakDb, 1) + " dB", ui::text },
                   { "RMS", juce::String (rmsDb, 1) + " dB", ui::cyan },
                   { "CREST", juce::String (crest, 1) + " dB", ui::orange } } };
    }
    else
    {
        rows = { { { "TRUE PEAK", juce::String (truePeakDb, 1) + " dB",
                     truePeakDb > -0.2f ? ui::red : ui::cyan },
                   { "LUFS-I", juce::String (lufsI, 1), ui::text },
                   { "LUFS-S", juce::String (lufsS, 1), ui::green } } };
    }

    const auto rowHeight = juce::jmax (12.0f, inner.getHeight() / 3.0f);

    for (auto& row : rows)
    {
        auto line = inner.removeFromTop (rowHeight);
        g.setFont (SonolumiLookAndFeel::monoFont (8.0f));
        g.setColour (ui::muted.withAlpha (0.9f));
        g.drawText (row.label, line.removeFromLeft (line.getWidth() * 0.52f),
                    juce::Justification::centredLeft, false);
        g.setFont (SonolumiLookAndFeel::monoFont (9.5f));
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
    addAndMakeVisible (gainSlider);

    muteButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (false);
    muteButton.setTooltip ("Mute this band");
    soloButton.setTooltip ("Solo this band");
    muteButton.setColour (juce::TextButton::buttonOnColourId, ui::cyan);
    soloButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
    addAndMakeVisible (muteButton);
    addAndMakeVisible (soloButton);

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
    modeBox.setEnabled (active);
    gainSlider.setEnabled (active);
    muteButton.setEnabled (active);
    soloButton.setEnabled (active);
    setAlpha (active ? 1.0f : 0.42f);
    repaint();
}

    if (auto* raw = processor.apvts.getRawParameterValue (params::bandSolo))
        soloButton.setToggleState ((int) raw->load() == band + 1, juce::dontSendNotification);

    soloButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
    repaint();
}

void BandStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (ui::panelDark.withAlpha (0.72f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (active ? ui::cyanDim.withAlpha (0.4f) : ui::muted.withAlpha (0.2f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    auto title = r.reduced (7.0f).removeFromTop (14.0f);
    g.setFont (SonolumiLookAndFeel::monoFont (9.0f));
    g.setColour (ui::cyan.withAlpha (0.9f));
    g.drawText ("BAND " + juce::String (band + 1), title.removeFromLeft (48.0f),
                juce::Justification::centredLeft, false);

    const auto x1 = rawValue (processor, params::crossover1);
    const auto x2 = rawValue (processor, params::crossover2);
    const auto x3 = rawValue (processor, params::crossover3);
    const auto low = band == 0 ? 20.0f : (band == 1 ? x1 : (band == 2 ? x2 : x3));
    const auto high = band == 0 ? x1 : (band == 1 ? x2 : (band == 2 ? x3 : 20000.0f));
    g.setColour (ui::muted);
    g.setFont (SonolumiLookAndFeel::monoFont (8.0f));
    g.drawText (frequencyText (low) + " GÇô " + frequencyText (high), title,
                juce::Justification::centredRight, false);

    const auto gainId = juce::String ("bandGain") + juce::String (band + 1);
    const auto gain = rawValue (processor, gainId.toRawUTF8());
    g.setColour (ui::orange.withAlpha (0.85f));
    g.drawText (juce::String (gain, 1) + " dB",
                r.reduced (7.0f).removeFromBottom (12.0f), juce::Justification::centredRight, false);
}

void BandStrip::resized()
{
    auto r = getLocalBounds().reduced (7);
    r.removeFromTop (16);
    modeBox.setBounds (r.removeFromTop (22));
    r.removeFromTop (2);
    gainSlider.setBounds (r.removeFromTop (18));
    r.removeFromTop (2);

    auto buttons = r.removeFromTop (20);
    muteButton.setBounds (buttons.removeFromLeft (28));
    buttons.removeFromLeft (3);
    soloButton.setBounds (buttons.removeFromLeft (28));
}

} // namespace sonolumi


        for (int col = 0; col < cols; ++col)
        {
            const auto index = row * cols + col;
            const auto t = (float) index / (float) (cols * rows - 1);
            const auto colour = t < 0.5f
                ? ui::cyan.interpolatedWith (ui::green, t / 0.5f)
                : ui::orange.interpolatedWith (ui::red, (t - 0.5f) / 0.5f);

            const auto x = dots.getX() + (float) col * (dot + gap);
            const auto y = dots.getY() + (float) row * (dot + 2.0f);
            const juce::Rectangle<float> cell (x, y, dot, dot);

            if (index < lit)
            {
                g.setColour (colour.withAlpha (0.25f));
                g.fillEllipse (cell.expanded (1.5f));
                g.setColour (colour);
                g.fillEllipse (cell);
            }
            else
            {
                g.setColour (ui::text.withAlpha (0.06f));
                g.fillEllipse (cell);
            }
        }
    }

    g.setFont (SonolumiLookAndFeel::monoFont (8.0f));
    g.setColour (ui::orange.withAlpha (0.9f * alpha));
    g.drawText ("GR " + juce::String (gr, 1),
                bottom.withTrimmedLeft (4.0f), juce::Justification::centredRight, false);
}

void BandStrip::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (12);
    modeBox.setBounds (r.removeFromTop (20));
    r.removeFromTop (2);
    gainSlider.setBounds (r.removeFromTop (26));
    r.removeFromTop (2);

    auto buttons = r.removeFromTop (28);
    soloButton.setBounds (buttons.removeFromLeft (24).reduced (0, 3));
    buttons.removeFromLeft (3);
    muteButton.setBounds (buttons.removeFromLeft (24).reduced (0, 3));
}

} // namespace sonolumi


    gainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.setRange (-12.0, 12.0, 0.01);
    gainSlider.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (gainSlider);

    muteButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (false);
    muteButton.setTooltip ("Mute this band");
    soloButton.setTooltip ("Solo this band");
    muteButton.setColour (juce::TextButton::buttonOnColourId, ui::cyan);
    soloButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
    addAndMakeVisible (muteButton);
    addAndMakeVisible (soloButton);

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
    if (auto* raw = processor.apvts.getRawParameterValue (params::bandSolo))
        soloButton.setToggleState ((int) raw->load() == band + 1, juce::dontSendNotification);

    soloButton.setColour (juce::TextButton::buttonOnColourId, ui::orange);
    repaint();
}

void BandStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto k = juce::jmax (0.6f, r.getHeight() / 108.0f);
    const auto accentAlpha = active ? 1.0f : 0.55f;

    juce::ColourGradient panel (ui::panelLight.withAlpha (0.88f), r.getX(), r.getY(),
                                ui::panelDark.withAlpha (0.94f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (panel);
    g.fillRoundedRectangle (r, 5.0f * k);
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.drawRoundedRectangle (r, 5.0f * k, 1.2f * k);
    g.setColour (active ? ui::cyanDim.withAlpha (0.5f) : ui::muted.withAlpha (0.18f));
    g.drawRoundedRectangle (r.reduced (1.5f * k), 4.0f * k, 0.8f * k);

    auto inner = r.reduced (8.0f * k, 6.0f * k);
    auto title = inner.removeFromTop (12.0f * k);

    g.setFont (SonolumiLookAndFeel::monoFont (juce::jmax (7.5f, 8.5f * k)));
    g.setColour (ui::cyan.withAlpha (0.9f * accentAlpha));
    g.drawText ("BAND " + juce::String (band + 1), title.removeFromLeft (48.0f * k),