#pragma once

#include "LicenseManager.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <thread>

namespace sonolumi
{

class LicenseOverlay final : public juce::Component
{
public:
    explicit LicenseOverlay (LicenseManager& lm) : manager (lm)
    {
        setWantsKeyboardFocus (true);

        keyInput.setFont (makeFont (14.0f, false));
        keyInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff07111e));
        keyInput.setColour (juce::TextEditor::textColourId, juce::Colour (0xffeaf4ff));
        keyInput.setColour (juce::TextEditor::outlineColourId, juce::Colour (0x884a6a92));
        keyInput.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xff9fd8ff));
        keyInput.setTextToShowWhenEmpty ("Paste your personal license key...", juce::Colour (0xff6f82a6));
        keyInput.onReturnKey = [this] { startActivation(); };
        addAndMakeVisible (keyInput);

        activateButton.setButtonText ("ACTIVATE");
        activateButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b6cb0));
        activateButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        activateButton.onClick = [this] { startActivation(); };
        addAndMakeVisible (activateButton);

        buyButton.setButtonText ("BUY LICENSE");
        buyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c3554));
        buyButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9fd8ff));
        buyButton.onClick = [] { juce::URL (LicenseConfig::kPurchaseUrl).launchInDefaultBrowser(); };
        addAndMakeVisible (buyButton);

        continueButton.setButtonText ("START 30-DAY TRIAL");
        continueButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1b4d3e));
        continueButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff8fe6c0));
        continueButton.onClick = [this]
        {
            if (manager.getState() != LicenseState::TrialExpired)
            {
                manager.markWelcomeShown();
                welcomeMode = false;
                setVisible (false);
                if (onDismiss) onDismiss();
            }
        };
        addAndMakeVisible (continueButton);

        syncFromManager();
    }

    ~LicenseOverlay() override
    {
        if (workerThread.joinable())
            workerThread.join();
    }

    std::function<void()> onUnlocked;
    std::function<void()> onDismiss;

    void setWelcomeMode (bool isWelcome)
    {
        welcomeMode = isWelcome;
        syncFromManager();
    }

    void syncFromManager()
    {
        const auto st = manager.getState();
        const bool canContinue = (st == LicenseState::TrialActive || st == LicenseState::Licensed);
        continueButton.setVisible (canContinue);

        if (st == LicenseState::Licensed)
        {
            welcomeMode = false;
            continueButton.setButtonText ("CLOSE");
            statusText = "Activated: " + manager.getLicensedEmail();
            statusError = false;
        }
        else if (st == LicenseState::TrialActive)
        {
            const int days = manager.getTrialDaysRemaining();
            continueButton.setButtonText (welcomeMode ? "START 30-DAY TRIAL" : "CONTINUE TRIAL");
            statusText = "30-Day Free Trial: " + juce::String (days)
                       + (days == 1 ? " day remaining." : " days remaining.");
            statusError = false;
        }
        else
        {
            welcomeMode = false;
            statusText = manager.wasClockTampered()
                ? "System clock change detected. Please enter a license key to unlock."
                : "Your 30-day free trial has ended. Enter your personal key to unlock.";
            statusError = true;
        }
        resized();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xd803070e));

        const auto card = getCardBounds().toFloat();
        g.setColour (juce::Colour (0x88000000));
        g.fillRoundedRectangle (card.translated (0.0f, 6.0f), 14.0f);

        juce::ColourGradient bg (juce::Colour (0xf40b1626), card.getX(), card.getY(),
                                 juce::Colour (0xf4040a12), card.getX(), card.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (card, 14.0f);

        g.setColour (juce::Colour (0x884a6a92));
        g.drawRoundedRectangle (card.reduced (0.5f), 14.0f, 1.2f);
        g.setColour (juce::Colour (0x22ffffff));
        g.drawLine (card.getX() + 18.0f, card.getY() + 1.0f, card.getRight() - 18.0f, card.getY() + 1.0f, 1.0f);

        const auto st = manager.getState();
        const bool expired = (st == LicenseState::TrialExpired);
        const juce::String heading = expired ? "30-DAY TRIAL ENDED"
                                   : (welcomeMode ? "WELCOME TO SONOLUMI CLIPPER" : "SONOLUMI CLIPPER LICENSE");

        auto area = getCardBounds().reduced (28, 22);
        g.setFont (makeFont (20.0f, true));
        g.setColour (expired ? juce::Colour (0xffff9a9a) : juce::Colour (0xffeaf4ff));
        g.drawText (heading, area.removeFromTop (30), juce::Justification::centredLeft);

        g.setFont (makeFont (13.0f, false));
        g.setColour (statusError ? juce::Colour (0xffff8f8f)
                                 : (st == LicenseState::Licensed ? juce::Colour (0xff8fe6c0) : juce::Colour (0xff9fd8ff)));
        g.drawFittedText (statusText, area.removeFromTop (34), juce::Justification::centredLeft, 2);

        g.setFont (makeFont (12.0f, false));
        g.setColour (juce::Colour (0xff9fb4d4));
        const juce::String info =
            "Personal lifetime license (up to " + juce::String (LicenseConfig::kMaxSeatsPerKey)
            + " devices, works offline after activation).\n"
            + "Device ID: " + manager.getDeviceCode()
            + "   |   Pair with Sonolumi LUMI & GURU at www.sonolumi.com";
        g.drawFittedText (info, area.removeFromTop (44), juce::Justification::centredLeft, 3);
    }

    void resized() override
    {
        auto area = getCardBounds().reduced (28, 22);
        area.removeFromTop (118);

        keyInput.setBounds (area.removeFromTop (34));
        area.removeFromTop (18);

        auto row = area.removeFromTop (36);
        activateButton.setBounds (row.removeFromLeft (120));
        row.removeFromLeft (10);
        buyButton.setBounds (row.removeFromLeft (130));
        if (continueButton.isVisible())
        {
            row.removeFromLeft (10);
            continueButton.setBounds (row);
        }
    }

private:
    static juce::Font makeFont (float size, bool bold)
    {
#if JUCE_VERSION >= 0x090000
        auto opts = juce::FontOptions{}.withHeight (size);
        if (bold) opts = opts.withStyleFlags (juce::Font::bold);
        return juce::Font (opts);
#else
        return juce::Font (size, bold ? juce::Font::bold : juce::Font::plain);
#endif
    }

    juce::Rectangle<int> getCardBounds() const
    {
        const int w = juce::jmin (getWidth() - 40, 560);
        const int h = juce::jmin (getHeight() - 40, 260);
        return { (getWidth() - w) / 2, (getHeight() - h) / 2, w, h };
    }

    void startActivation()
    {
        const auto key = keyInput.getText().trim();
        if (key.isEmpty())
        {
            statusText = "Please paste your license key first.";
            statusError = true;
            repaint();
            return;
        }

        if (workerThread.joinable())
            workerThread.join();

        activateButton.setEnabled (false);
        statusText = "Verifying license key...";
        statusError = false;
        repaint();

        juce::Component::SafePointer<LicenseOverlay> safeThis (this);
        LicenseManager* mgr = &manager;
        workerThread = std::thread ([safeThis, mgr, key]()
        {
            const auto res = mgr->activateLicenseKey (key);
            juce::MessageManager::callAsync ([safeThis, res]()
            {
                if (safeThis == nullptr) return;
                safeThis->activateButton.setEnabled (true);
                safeThis->statusText = res.message;
                safeThis->statusError = ! res.success;
                if (res.success)
                {
                    safeThis->keyInput.clear();
                    safeThis->syncFromManager();
                    safeThis->setVisible (false);
                    if (safeThis->onUnlocked) safeThis->onUnlocked();
                }
                else
                {
                    safeThis->repaint();
                }
            });
        });
    }

    LicenseManager& manager;
    juce::TextEditor keyInput;
    juce::TextButton activateButton, buyButton, continueButton;
    juce::String statusText;
    bool statusError = false;
    bool welcomeMode = false;
    std::thread workerThread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LicenseOverlay)
};

} // namespace sonolumi
