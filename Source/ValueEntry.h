#pragma once

#include <JuceHeader.h>
#include <functional>

namespace sonolumi
{

// Small modal text-entry for an exact value, shown on double-click.
// Works for sliders and custom-drawn controls alike (not DAW-modal safe,
// but fine for in-editor inspection).
inline void askExactValue (juce::Component* parent,
                           const juce::String& title,
                           double current, double minValue, double maxValue,
                           std::function<void (double)> apply)
{
    auto* w = new juce::AlertWindow (title, "Enter exact value", juce::AlertWindow::NoIcon, parent);
    w->addTextEditor ("value", juce::String (current, 4), "Value");
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    w->enterModalState (true,
        juce::ModalCallbackFunction::create (
            [w, apply, minValue, maxValue] (int result)
            {
                if (result == 1)
                {
                    auto text = w->getTextEditorContents ("value").trim();
                    // accept plain numbers; strip a trailing % if typed
                    if (text.endsWithChar ('%')) text = text.dropLastCharacters (1).trim();
                    const double v = text.getDoubleValue();
                    apply (juce::jlimit (minValue, maxValue, v));
                }
                delete w;
            }),
        true);
}

// juce::Slider that opens exact-value entry on double-click instead of
// resetting to default. Value->light glow is drawn by SonolumiLookAndFeel.
struct SonolumiSlider : public juce::Slider
{
    SonolumiSlider()
    {
        setDoubleClickReturnValue (false, 0.0);   // disable JUCE's reset-to-default
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        askExactValue (getParentComponent(), getName().isNotEmpty() ? getName() : "Value",
                       getValue(), getMinimum(), getMaximum(),
                       [this] (double v) { setValue (v, juce::sendNotificationSync); });
    }
};

} // namespace sonolumi
