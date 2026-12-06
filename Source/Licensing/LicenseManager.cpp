#include "LicenseManager.h"

#include <algorithm>
#include <ctime>

namespace sonolumi
{

namespace
{
std::int64_t nowUtcSeconds()
{
    return static_cast<std::int64_t> (std::time (nullptr));
}
} // namespace

LicenseManager::LicenseManager()
{
    const juce::ScopedLock sl (lock);
    loadOrInitializeLocked();
}

juce::File LicenseManager::getLicenseFile()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Sonolumi Audio")
                   .getChildFile ("Sonolumi Clipper");
    dir.createDirectory();
    return dir.getChildFile ("trial_license.dat");
}

juce::File LicenseManager::getMirrorSettingsFile()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Sonolumi Audio")
                   .getChildFile ("Sonolumi Clipper");
    dir.createDirectory();
    return dir.getChildFile ("clipper_state.cfg");
}

juce::String LicenseManager::computeMachineHash()
{
    const juce::String raw = juce::SystemStats::getUniqueDeviceID() + "|"
                           + juce::SystemStats::getComputerName() + "|"
                           + juce::SystemStats::getOperatingSystemName();
    return juce::SHA256 (raw.toUTF8()).toHexString().substring (0, 24).toUpperCase();
}

juce::String LicenseManager::getDeviceCode() const
{
    const auto h = computeMachineHash();
    return "SNLM-" + h.substring (0, 4) + "-" + h.substring (4, 8);
}

juce::String LicenseManager::computeSignatureString (std::int64_t firstRun, std::int64_t lastSeen,
                                                     bool licensed, bool welcomeShown,
                                                     const juce::String& email,
                                                     const juce::String& keyHash,
                                                     const juce::String& machineHash)
{
    const juce::String payload = juce::String (LicenseConfig::kOfflineSalt) + "|"
                               + juce::String (firstRun) + "|"
                               + juce::String (lastSeen) + "|"
                               + (licensed ? "1" : "0") + "|"
                               + (welcomeShown ? "1" : "0") + "|"
                               + email + "|" + keyHash + "|" + machineHash;
    return juce::SHA256 (payload.toUTF8()).toHexString();
}

juce::String LicenseManager::signRecord (const Record& r)
{
    return computeSignatureString (r.firstRunUtc, r.lastSeenUtc, r.licensed, r.welcomeShown,
                                   r.email, r.keyHash, r.machineHash);
}

void LicenseManager::loadOrInitializeLocked()
{
    const std::int64_t now = nowUtcSeconds();
    const juce::String currentMachine = computeMachineHash();
    bool loadedValid = false;
    Record candidate;

    auto tryParse = [&] (const juce::File& file, Record& out) -> bool
    {
        if (! file.existsAsFile()) return false;
        const auto parsed = juce::JSON::parse (file.loadFileAsString());
        if (! parsed.isObject()) return false;
        out.firstRunUtc  = static_cast<std::int64_t> (static_cast<double> (parsed.getProperty ("f", 0.0)));
        out.lastSeenUtc  = static_cast<std::int64_t> (static_cast<double> (parsed.getProperty ("l", 0.0)));
        out.licensed     = static_cast<bool> (parsed.getProperty ("a", false));
        out.welcomeShown = static_cast<bool> (parsed.getProperty ("w", false));
        out.email        = parsed.getProperty ("e", juce::String()).toString();
        out.keyHash      = parsed.getProperty ("k", juce::String()).toString();
        out.machineHash  = parsed.getProperty ("m", juce::String()).toString();
        const juce::String sig = parsed.getProperty ("s", juce::String()).toString();
        if (out.firstRunUtc <= 0 || out.machineHash != currentMachine) return false;
        return sig == signRecord (out);
    };

    if (tryParse (getLicenseFile(), candidate) || tryParse (getMirrorSettingsFile(), candidate))
        loadedValid = true;

    if (! loadedValid)
    {
        candidate.firstRunUtc = now; candidate.lastSeenUtc = now;
        candidate.licensed = false; candidate.welcomeShown = false; candidate.clockTampered = false;
        candidate.email.clear(); candidate.keyHash.clear(); candidate.machineHash = currentMachine;
    }
    else
    {
        if (now + 86400 < candidate.lastSeenUtc) candidate.clockTampered = true;
        if (now > candidate.lastSeenUtc) candidate.lastSeenUtc = now;
    }

    record = candidate;
    saveRecordLocked();
    unlocked.store (record.licensed || (! record.clockTampered && getTrialDaysRemaining() > 0), std::memory_order_relaxed);
}

void LicenseManager::saveRecordLocked()
{
    auto obj = new juce::DynamicObject();
    obj->setProperty ("f", static_cast<double> (record.firstRunUtc));
    obj->setProperty ("l", static_cast<double> (record.lastSeenUtc));
    obj->setProperty ("a", record.licensed);
    obj->setProperty ("w", record.welcomeShown);
    obj->setProperty ("e", record.email);
    obj->setProperty ("k", record.keyHash);
    obj->setProperty ("m", record.machineHash);
    obj->setProperty ("s", signRecord (record));
    const juce::String json = juce::JSON::toString (juce::var (obj), true);
    getLicenseFile().replaceWithText (json);
    getMirrorSettingsFile().replaceWithText (json);
}

void LicenseManager::refresh()
{
    const juce::ScopedLock sl (lock);
    const std::int64_t now = nowUtcSeconds();
    if (now + 86400 < record.lastSeenUtc) record.clockTampered = true;
    else if (now > record.lastSeenUtc + 300) { record.lastSeenUtc = now; saveRecordLocked(); }
    unlocked.store (record.licensed || (! record.clockTampered && getTrialDaysRemaining() > 0), std::memory_order_relaxed);
}

LicenseState LicenseManager::getState() const
{
    const juce::ScopedLock sl (lock);
    if (record.licensed) return LicenseState::Licensed;
    return (! record.clockTampered && getTrialDaysRemaining() > 0) ? LicenseState::TrialActive : LicenseState::TrialExpired;
}

int LicenseManager::getTrialDaysRemaining() const
{
    const juce::ScopedLock sl (lock);
    if (record.licensed) return LicenseConfig::kTrialDays;
    if (record.clockTampered) return 0;
    const std::int64_t now = std::max (nowUtcSeconds(), record.lastSeenUtc);
    const std::int64_t elapsed = std::max<std::int64_t> (0, now - record.firstRunUtc);
    const std::int64_t remSec = static_cast<std::int64_t> (LicenseConfig::kTrialDays) * 86400 - elapsed;
    return remSec <= 0 ? 0 : static_cast<int> ((remSec + 86399) / 86400);
}

juce::String LicenseManager::getLicensedEmail() const { const juce::ScopedLock sl (lock); return record.email; }
bool LicenseManager::wasClockTampered() const { const juce::ScopedLock sl (lock); return record.clockTampered; }
bool LicenseManager::shouldShowWelcomePrompt() const
{
    const juce::ScopedLock sl (lock);
    return ! record.licensed && ! record.welcomeShown && ! record.clockTampered && getTrialDaysRemaining() > 0;
}
void LicenseManager::markWelcomeShown()
{
    const juce::ScopedLock sl (lock);
    if (! record.welcomeShown) { record.welcomeShown = true; saveRecordLocked(); }
}

juce::String LicenseManager::generateOfflineVipKey (const juce::String& tag8Hex)
{
    const juce::String tag = tag8Hex.trim().toUpperCase().substring (0, 8);
    const juce::String sig = juce::SHA256 ((juce::String (LicenseConfig::kOfflineSalt) + "|VIP|" + tag).toUTF8())
                                 .toHexString().substring (0, 12).toUpperCase();
    return "CLIP-VIP-" + tag + "-" + sig.substring (0, 4) + "-" + sig.substring (4, 12);
}

bool LicenseManager::verifyOfflineVipKey (const juce::String& key, juce::String& emailOut) const
{
    const auto clean = key.trim().toUpperCase();
    if (! clean.startsWith ("CLIP-VIP-")) return false;
    const auto tokens = juce::StringArray::fromTokens (clean, "-", "");
    if (tokens.size() != 5) return false;
    const auto expected = juce::SHA256 ((juce::String (LicenseConfig::kOfflineSalt) + "|VIP|" + tokens[2]).toUTF8())
                              .toHexString().substring (0, 12).toUpperCase();
    if ((tokens[3] + tokens[4]) == expected) { emailOut = "Team / VIP License (" + tokens[2] + ")"; return true; }
    return false;
}

ActivationResult LicenseManager::activateLicenseKey (const juce::String& rawKey)
{
    const juce::String key = rawKey.trim();
    if (key.isEmpty()) return { false, "Please enter a license key." };
    juce::String vipLabel;
    if (verifyOfflineVipKey (key, vipLabel))
    {
        const juce::ScopedLock sl (lock);
        record.licensed = true; record.welcomeShown = true; record.clockTampered = false;
        record.email = vipLabel; record.keyHash = juce::SHA256 (key.toUTF8()).toHexString().substring (0, 24);
        record.machineHash = computeMachineHash(); saveRecordLocked();
        unlocked.store (true, std::memory_order_relaxed);
        return { true, "Activated: " + vipLabel };
    }
    const juce::String productId (LicenseConfig::kGumroadProductId);
    if (productId.isEmpty())
        return { false, "Invalid key (Pre-Release accepts VIP keys; commercial keys activate at v1.0 launch)." };
    const juce::URL url = juce::URL ("https://api.gumroad.com/v2/licenses/verify")
                              .withParameter ("product_id", productId).withParameter ("license_key", key)
                              .withParameter ("increment_uses_count", "true");
    const auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                          .withConnectionTimeoutMs (8000).withHttpRequestCmd ("POST");
    std::unique_ptr<juce::InputStream> stream (url.createInputStream (opts));
    if (stream == nullptr)
        return { false, "Could not reach licensing server. Check internet connection for first-time activation." };
    const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
    if (! json.isObject()) return { false, "Unexpected response from licensing server." };
    if (! static_cast<bool> (json.getProperty ("success", false)))
        return { false, json.getProperty ("message", "Invalid license key.").toString() };
    const auto purchase = json.getProperty ("purchase", juce::var());
    if (purchase.isObject() && (static_cast<bool> (purchase.getProperty ("refunded", false))
        || static_cast<bool> (purchase.getProperty ("chargebacked", false))))
        return { false, "This license key has been refunded or revoked." };
    if (static_cast<int> (json.getProperty ("uses", 1)) > LicenseConfig::kMaxSeatsPerKey)
        return { false, "Activation limit reached (" + juce::String (LicenseConfig::kMaxSeatsPerKey) + " devices max per personal key)." };
    juce::String buyerEmail = "Licensed User";
    if (purchase.isObject()) { const auto em = purchase.getProperty ("email", juce::String()).toString(); if (em.isNotEmpty()) buyerEmail = em; }
    {
        const juce::ScopedLock sl (lock);
        record.licensed = true; record.welcomeShown = true; record.clockTampered = false;
        record.email = buyerEmail; record.keyHash = juce::SHA256 (key.toUTF8()).toHexString().substring (0, 24);
        record.machineHash = computeMachineHash(); saveRecordLocked();
        unlocked.store (true, std::memory_order_relaxed);
    }
    return { true, "Activated for " + buyerEmail + " (offline enabled)!" };
}

} // namespace sonolumi
