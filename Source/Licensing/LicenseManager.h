#pragma once

#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>

#include <atomic>
#include <cstdint>

namespace sonolumi
{

namespace LicenseConfig
{
    inline constexpr int         kTrialDays        = 30;
    inline constexpr int         kMaxSeatsPerKey   = 3;
    inline constexpr const char* kPurchaseUrl      = "http://www.sonolumi.com";
    inline constexpr const char* kGumroadProductId = "";
    inline constexpr const char* kOfflineSalt      = "SNLM-CLIPPER-2026-PEAK-0DB-V1";
}

enum class LicenseState
{
    TrialActive,
    TrialExpired,
    Licensed
};

struct ActivationResult
{
    bool success = false;
    juce::String message;
};

class LicenseManager
{
public:
    LicenseManager();

    bool isUnlocked() const noexcept
    {
#ifdef SONOLUMI_TEST_HARNESS
        return true;
#else
        return unlocked.load (std::memory_order_relaxed);
#endif
    }

    LicenseState getState() const;
    int getTrialDaysRemaining() const;
    juce::String getLicensedEmail() const;
    juce::String getDeviceCode() const;
    bool wasClockTampered() const;
    bool shouldShowWelcomePrompt() const;
    void markWelcomeShown();

    void refresh();
    ActivationResult activateLicenseKey (const juce::String& rawKey);
    static juce::String generateOfflineVipKey (const juce::String& tag8Hex);

private:
    struct Record
    {
        std::int64_t firstRunUtc = 0;
        std::int64_t lastSeenUtc = 0;
        bool licensed = false;
        bool welcomeShown = false;
        bool clockTampered = false;
        juce::String email;
        juce::String keyHash;
        juce::String machineHash;
    };

    static juce::File getLicenseFile();
    static juce::File getMirrorSettingsFile();
    static juce::String computeMachineHash();
    static juce::String signRecord (const Record& r);
    static juce::String computeSignatureString (std::int64_t firstRun, std::int64_t lastSeen,
                                                bool licensed, bool welcomeShown,
                                                const juce::String& email,
                                                const juce::String& keyHash,
                                                const juce::String& machineHash);
    void loadOrInitializeLocked();
    void saveRecordLocked();
    bool verifyOfflineVipKey (const juce::String& key, juce::String& emailOut) const;

    mutable juce::CriticalSection lock;
    Record record;
    std::atomic<bool> unlocked { true };
};

} // namespace sonolumi