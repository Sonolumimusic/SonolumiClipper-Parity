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

// juce::Slider with the console's mouse convention:
//   left click (without dragging) restores the parameter's default value
//   right click opens exact numeric entry
struct SonolumiSlider : public juce::Slider
{
    SonolumiSlider()
    {
        setDoubleClickReturnValue (false, 0.0);   // disable JUCE's reset-to-default
    }

    void setResetValue (double value) noexcept { resetValue = value; }
    double getResetValue() const noexcept { return resetValue; }

    void mouseDown (const juce::MouseEvent& event) override
    {
        if (event.mods.isRightButtonDown())
        {
            askExactValue (getParentComponent(), getName().isNotEmpty() ? getName() : "Value",
                           getValue(), getMinimum(), getMaximum(),
                           [this] (double v) { setValue (v, juce::sendNotificationSync); });
            return;
        }
        juce::Slider::mouseDown (event);
    }

    void mouseUp (const juce::MouseEvent& event) override
    {
        juce::Slider::mouseUp (event);
        if (! event.mods.isRightButtonDown() && event.getDistanceFromDragStart() < 4.0f)
            setValue (resetValue, juce::sendNotificationSync);
    }

private:
    double resetValue = 0.0;
};

} // namespace sonolumi
