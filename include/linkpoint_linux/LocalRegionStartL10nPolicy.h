/* LocalRegionStartL10nPolicy - c814.
 * Origin: Android 11bfb72d "i18n(login):
 * localize local region start failure
 * messages" (fbb3a12e..11bfb72d 1c/12f;
 * Apple 9def0052..0d9381e8 cache-operation
 * clear labels, already mirrored c813).
 * Local-region start failures in ViewerHost
 * were hardcoded English while login UI is
 * localized; fix adds 3 login_local_region_*
 * keys x11 and injects resolved messages
 * into ensureLocalGridReady /
 * startLocalGridForegroundService, whose
 * English defaults remain only as internal
 * fallbacks. Linux gap grep-verified: none
 * of the keys existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; login is a Qt dialog,
 * KEY contract shared, no Compose/Android
 * foreground-service parameter copied.
 * "Background" maps to the desktop session/
 * window not being active/foreground when a
 * start is requested; "foreground service"
 * maps to the local simulator helper
 * process launch. Missing locale = KEY.
 *
 * D-C814-1 catalogue: 3 keys sorted,
 *   KEY-only, x11 locales;
 *   login_local_region_background_start and
 *   login_local_region_foreground_service_
 *   failed take no conversion,
 *   login_local_region_start_timeout takes
 *   %1$d exactly once; a template missing,
 *   duplicating, or adding a conversion is
 *   invalid.
 * D-C814-2 ensure/start decision: already
 *   Hosting returns hosting untouched (no
 *   start, no failure); Stopped/Failed with
 *   foreground start not allowed fails with
 *   background_start and never starts;
 *   Stopped/Failed allowed starts then
 *   waits; any other (starting) state waits
 *   only. A wait that expires fails with
 *   start_timeout, seconds = timeoutMs/1000
 *   integer-truncated exactly as Android
 *   (negative timeout invalid).
 * D-C814-3 helper-launch failure: launch
 *   not allowed (Android
 *   ForegroundServiceStartNotAllowed /
 *   shouldStart gate) fails with
 *   background_start and restores the prior
 *   enabled flag; any other launch failure
 *   clears enabled and prefers the exception
 *   message verbatim exactly where Android
 *   did (present even if empty), falling
 *   back to foreground_service_failed only
 *   when no exception message exists.
 * D-C814-4 consumer: missing locale shows
 *   the KEY itself, never English; stable
 *   Qt objectNames never localized;
 *   assertive AT-SPI announcement is the
 *   failure text alone; counters per
 *   surface plus unknown-key; teardown
 *   clears/refuses.
 * Defects not copied: hardcoded English,
 * English masking, background/timeout/
 * helper-failure swap, starting while
 * background-refused, seconds rounded or
 * raw-ms substituted, exception message
 * dropped for the fallback (or fallback
 * used despite a message), enabled-flag
 * restore/clear swap, arg drop/dup,
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::localregionstart {

inline constexpr int kCycle = 814;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 3;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kBackgroundStartKey =
    "login_local_region_background_start";
inline constexpr const char* kForegroundServiceFailedKey =
    "login_local_region_foreground_service_failed";
inline constexpr const char* kStartTimeoutKey =
    "login_local_region_start_timeout";
inline constexpr const char* kStatusObjectName =
    "local_region_start_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.local_region_start.l10n_status";
inline constexpr const char* kUnknownKey =
    "local_region_start_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {kBackgroundStartKey,
                               kForegroundServiceFailedKey,
                               kStartTimeoutKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool exceptionPreferred = false;
  std::string announcement() const { return text; }
};

inline bool substitute(
    const std::string& tmpl,
    const std::vector<std::pair<std::string, std::string>>&
        args,
    std::string* out) {
  std::string probe = tmpl;
  for (const auto& [token, value] : args) {
    (void)value;
    std::size_t pos = probe.find(token);
    if (pos == std::string::npos) return false;
    if (probe.find(token, pos + token.size()) !=
        std::string::npos)
      return false;
    probe.erase(pos, token.size());
  }
  if (probe.find('%') != std::string::npos)
    return false;
  std::string result = tmpl;
  for (const auto& [token, value] : args)
    result.replace(result.find(token), token.size(),
                   value);
  *out = result;
  return true;
}

inline Message finish(
    const char* key, const char* objectName,
    const std::string& resolvedTemplate,
    const std::vector<std::pair<std::string, std::string>>&
        args) {
  Message out;
  out.key = key;
  out.objectName = objectName;
  if (blank(resolvedTemplate)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid = substitute(resolvedTemplate, args, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}
inline Message invalid(const char* objectName) {
  Message out;
  out.objectName = objectName;
  return out;
}

inline Message backgroundStartMessage(
    const std::string& resolvedTemplate) {
  return finish(kBackgroundStartKey,
                "local_region_background_start",
                resolvedTemplate, {});
}
inline Message startTimeoutMessage(
    int64_t timeoutMs,
    const std::string& resolvedTemplate) {
  if (timeoutMs < 0)
    return invalid("local_region_start_timeout");
  return finish(kStartTimeoutKey,
                "local_region_start_timeout",
                resolvedTemplate,
                {{"%1$d",
                  std::to_string(timeoutMs / 1000)}});
}
inline Message foregroundServiceFailureMessage(
    bool hasExceptionMessage,
    const std::string& exceptionMessage,
    const std::string& resolvedTemplate) {
  if (hasExceptionMessage) {
    Message out;
    out.key = kForegroundServiceFailedKey;
    out.objectName = "local_region_foreground_service";
    out.text = exceptionMessage;
    out.valid = true;
    out.exceptionPreferred = true;
    return out;
  }
  return finish(kForegroundServiceFailedKey,
                "local_region_foreground_service",
                resolvedTemplate, {});
}

enum class RegionState { Hosting, Stopped, Failed, Starting };
enum class EnsureAction {
  AlreadyHosting,
  FailBackground,
  StartThenWait,
  WaitOnly
};
inline EnsureAction ensureAction(RegionState state,
                                 bool canStartInForeground) {
  if (state == RegionState::Hosting)
    return EnsureAction::AlreadyHosting;
  if (state == RegionState::Stopped ||
      state == RegionState::Failed)
    return canStartInForeground
               ? EnsureAction::StartThenWait
               : EnsureAction::FailBackground;
  return EnsureAction::WaitOnly;
}

enum class LaunchFailure { NotAllowed, Other };
struct LaunchOutcome {
  const char* key = kUnknownKey;
  bool restoreEnabled = false;
  bool clearEnabled = false;
};
inline LaunchOutcome launchFailureOutcome(
    LaunchFailure failure) {
  if (failure == LaunchFailure::NotAllowed)
    return {kBackgroundStartKey, true, false};
  return {kForegroundServiceFailedKey, false, true};
}

class Policy {
 public:
  Message background(const std::string& tmpl) {
    if (tornDown_) return refused();
    ++background_;
    return backgroundStartMessage(tmpl);
  }
  Message timeout(int64_t timeoutMs,
                  const std::string& tmpl) {
    if (tornDown_) return refused();
    ++timeout_;
    return startTimeoutMessage(timeoutMs, tmpl);
  }
  Message helperFailure(bool hasExceptionMessage,
                        const std::string& exceptionMessage,
                        const std::string& tmpl) {
    if (tornDown_) return refused();
    ++helper_;
    return foregroundServiceFailureMessage(
        hasExceptionMessage, exceptionMessage, tmpl);
  }
  Message label(const char* key,
                const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++label_;
    return finish(key, kStatusObjectName,
                  resolvedTemplate, {});
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t backgroundCount() const { return background_; }
  int64_t timeoutCount() const { return timeout_; }
  int64_t helperCount() const { return helper_; }
  int64_t labelCount() const { return label_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    background_ = timeout_ = helper_ = label_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t background_ = 0, timeout_ = 0, helper_ = 0,
          label_ = 0, unknown_ = 0;
};

inline bool localRegionStartOk814() {
  Policy p;
  auto bg = p.background("BG-x");
  auto timeout = p.timeout(
      45999, "did not start within %1$d seconds.");
  auto timeoutZero = startTimeoutMessage(999, "in %1$d s");
  auto timeoutNeg = startTimeoutMessage(-1, "in %1$d s");
  auto helperExc = p.helperFailure(
      true, "boom: helper exited", "HELPER-x");
  auto helperEmptyExc =
      foregroundServiceFailureMessage(true, "", "HELPER-x");
  auto helperFallback =
      foregroundServiceFailureMessage(false, "", "HELPER-x");
  auto dup = startTimeoutMessage(5000, "%1$d %1$d");
  auto stray = backgroundStartMessage("BG %1$s");
  auto missing = backgroundStartMessage(" ");
  auto notAllowed =
      launchFailureOutcome(LaunchFailure::NotAllowed);
  auto other = launchFailureOutcome(LaunchFailure::Other);
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 814 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 3 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("login_local_region_unknown") &&
         bg.key == kBackgroundStartKey && bg.text == "BG-x" &&
         timeout.key == kStartTimeoutKey &&
         timeout.text == "did not start within 45 seconds." &&
         timeoutZero.text == "in 0 s" &&
         !timeoutNeg.valid &&
         helperExc.key == kForegroundServiceFailedKey &&
         helperExc.text == "boom: helper exited" &&
         helperExc.exceptionPreferred &&
         helperEmptyExc.valid &&
         helperEmptyExc.exceptionPreferred &&
         helperEmptyExc.text.empty() &&
         helperFallback.text == "HELPER-x" &&
         !helperFallback.exceptionPreferred && !dup.valid &&
         !stray.valid && missing.keyShown &&
         missing.text == kBackgroundStartKey &&
         ensureAction(RegionState::Hosting, false) ==
             EnsureAction::AlreadyHosting &&
         ensureAction(RegionState::Stopped, false) ==
             EnsureAction::FailBackground &&
         ensureAction(RegionState::Failed, false) ==
             EnsureAction::FailBackground &&
         ensureAction(RegionState::Stopped, true) ==
             EnsureAction::StartThenWait &&
         ensureAction(RegionState::Starting, false) ==
             EnsureAction::WaitOnly &&
         notAllowed.key == kBackgroundStartKey &&
         notAllowed.restoreEnabled &&
         !notAllowed.clearEnabled &&
         other.key == kForegroundServiceFailedKey &&
         other.clearEnabled && !other.restoreEnabled &&
         p.backgroundCount() == 1 && p.timeoutCount() == 1 &&
         p.helperCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::localregionstart
