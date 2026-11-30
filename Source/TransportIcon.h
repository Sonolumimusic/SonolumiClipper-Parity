#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Small icon-only button for the standalone transport strip.
class TransportIcon : public juce::Button
{
public:
    enum class Icon { Import, Export, Play, Pause, Stop, Loop };

    TransportIcon(Icon icon, const juce::String& tooltip)
        : juce::Button(tooltip), icon(icon)
    {
        setTooltip(tooltip);
        setClickingTogglesState(icon == Icon::Loop);
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        const bool on = getToggleState();

        g.setColour(juce::Colour(0xcc000000));
        g.fillRoundedRectangle(r.translated(0.f, 1.f), 4.f);

        juce::ColourGradient body(on || over ? juce::Colour(0xff2a4868) : juce::Colour(0xff16283c),
                                  r.getX(), r.getY(),
                                  juce::Colour(0xff0a1522), r.getX(), r.getBottom(), false);
        g.setGradientFill(body);
        g.fillRoundedRectangle(r, 4.f);
        g.setColour(juce::Colour(down ? 0xff9fd8ff : 0x66bcd6ff));
        g.drawRoundedRectangle(r.reduced(0.5f), 4.f, 1.f);

        const auto c = r.getCentre();
        const float s = juce::jmin(r.getWidth(), r.getHeight());
        const auto ink = juce::Colour(on || down ? 0xffffffff : 0xffbfe8ff);

        g.setColour(ink);
        g.setColour(ink.withAlpha(0.18f));
        // (the bright pass below draws the actual glyph)
        g.setColour(ink);

        switch (icon)
        {
            case Icon::Import:
            {
                juce::Path tray;
                tray.startNewSubPath(c.x - s * 0.30f, c.y + s * 0.06f);
                tray.lineTo(c.x - s * 0.30f, c.y - s * 0.30f);
                tray.lineTo(c.x + s * 0.30f, c.y - s * 0.30f);
                tray.lineTo(c.x + s * 0.30f, c.y + s * 0.06f);
                g.strokePath(tray, juce::PathStrokeType(1.4f));
                g.drawLine(c.x, c.y - s * 0.24f, c.x, c.y + s * 0.26f, 1.4f);
                g.drawLine(c.x - s * 0.13f, c.y + s * 0.10f, c.x, c.y + s * 0.26f, 1.4f);
                g.drawLine(c.x + s * 0.13f, c.y + s * 0.10f, c.x, c.y + s * 0.26f, 1.4f);
                break;
            }
            case Icon::Export:
            {
                juce::Path tray;
                tray.startNewSubPath(c.x - s * 0.30f, c.y + s * 0.30f);
                tray.lineTo(c.x - s * 0.30f, c.y - s * 0.06f);
                tray.lineTo(c.x + s * 0.30f, c.y - s * 0.06f);
                tray.lineTo(c.x + s * 0.30f, c.y + s * 0.30f);
                g.strokePath(tray, juce::PathStrokeType(1.4f));
                g.drawLine(c.x, c.y + s * 0.24f, c.x, c.y - s * 0.26f, 1.4f);
                g.drawLine(c.x - s * 0.13f, c.y - s * 0.10f, c.x, c.y - s * 0.26f, 1.4f);
                g.drawLine(c.x + s * 0.13f, c.y - s * 0.10f, c.x, c.y - s * 0.26f, 1.4f);
                break;
            }
            case Icon::Play:
            {
                juce::Path p;
                p.startNewSubPath(c.x - s * 0.13f, c.y - s * 0.25f);
                p.lineTo(c.x + s * 0.24f, c.y);
                p.lineTo(c.x - s * 0.13f, c.y + s * 0.25f);
                p.closeSubPath();
                g.fillPath(p);
                break;
            }
            case Icon::Pause:
            {
                g.fillRoundedRectangle(c.x - s * 0.22f, c.y - s * 0.25f, s * 0.15f, s * 0.50f, 1.f);
                g.fillRoundedRectangle(c.x + s * 0.07f, c.y - s * 0.25f, s * 0.15f, s * 0.50f, 1.f);
                break;
            }
            case Icon::Stop:
            {
                g.fillRoundedRectangle(c.x - s * 0.20f, c.y - s * 0.20f, s * 0.40f, s * 0.40f, 1.5f);
                break;
            }
            case Icon::Loop:
            {
                juce::Path arc1, arc2;
                arc1.addCentredArc(c.x - s * 0.09f, c.y - s * 0.01f, s * 0.17f, s * 0.17f, 0.f,
                                   juce::MathConstants<float>::pi * 0.15f,
                                   juce::MathConstants<float>::pi * 1.55f, true);
                arc2.addCentredArc(c.x + s * 0.09f, c.y + s * 0.01f, s * 0.17f, s * 0.17f, 0.f,
                                   juce::MathConstants<float>::pi * 1.15f,
                                   juce::MathConstants<float>::pi * 2.55f, true);
                g.strokePath(arc1, juce::PathStrokeType(1.4f));
                g.strokePath(arc2, juce::PathStrokeType(1.4f));
                break;
            }
        }
    }

private:
    Icon icon;
};
