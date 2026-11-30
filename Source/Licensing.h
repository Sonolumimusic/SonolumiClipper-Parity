#pragma once

#include <juce_core/juce_core.h>

namespace sonolumi
{
// Abstraction for store-managed authorisation. A store integration replaces
// the default provider with one that talks to its own SDK; the plug-in code
// only ever asks these three questions.
class LicenceProvider
{
public:
    virtual ~LicenceProvider() = default;

    virtual bool isLicensed() const noexcept { return true; }
    virtual juce::String statusText() const { return "Store licence — pending integration"; }
    virtual bool activate (const juce::String&) { return false; }
};

// Default provider: keeps the current build fully functional. When a store
// SDK is available, derive from LicenceProvider and override the methods.
class StoreLicenceProvider : public LicenceProvider
{
public:
    bool isLicensed() const noexcept override { return true; }
    juce::String statusText() const override
    {
        return "Store-managed licensing\nStatus: not connected (development build)\n"
               "A store integration will supply entitlement checks here.";
    }
};

} // namespace sonolumi
