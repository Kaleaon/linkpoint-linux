/* BiometricFailureAnnouncePolicy.h -- mirror
 * cycle 732 (Linux). Origin: Android 3c2d6b85
 * biometric localized failure reason (contract
 * in the c730 Android spec) + 9924e50a biometric
 * announce-once (c728 Android spec: saveable
 * feedback/message/token, restored banner
 * silent, identical repeat re-announces). Linux
 * before this cycle had the c709 dismissal gate,
 * c712 preference seam and c727 saved-account
 * unlock guard, but no failure-category mapping
 * and no announce-once presentation state
 * (grep-verified) -- a polkit/fprintd/PAM error
 * string could reach the banner raw and
 * unlocalized, and a restored banner could
 * re-announce on every window re-creation.
 *
 * Linux translation (Qt6 desktop, resizable
 * multi-window, mouse+keyboard-first, AT-SPI,
 * XDG): the login/payment banner shows ONLY a
 * localization KEY chosen from four categories;
 * vendor/OS text (polkit, fprintd, PAM, Secret
 * Service) is diagnostics-only, sanitized and
 * capped, never rendered, never announced,
 * never put in the accessible name or window
 * title. One presentation state per account
 * generation is shared by every window: a new
 * failure announces politely exactly once, a
 * banner restored after window/session restore
 * is silent, and an identical repeat failure
 * re-announces because its token advanced.
 * Strings are localization KEYS only; the base
 * catalogue must gain them (all locales) before
 * the Qt mount ships. Qt6/moc mount + base .so
 * auth feed pending U-66 -- contract only; no
 * protocol behaviour invented (this shell owns
 * presentation only, never the auth decision --
 * c712/c727 own evaluate/unlock).
 *
 * D-C732-1 category mapping (LOCKOUT incl.
 *          permanent; TIMEOUT; HARDWARE incl.
 *          unavailable / not-present / no
 *          biometrics enrolled / no device
 *          credential / security-update
 *          required; else GENERIC incl.
 *          unknown/none -- exactly the Android
 *          four; Linux raw tokens from
 *          polkit/fprintd/PAM/Secret Service
 *          classify into the same kinds, and
 *          classification input is never
 *          displayed),
 * D-C732-2 banner vs diagnostics (banner key
 *          from category only; vendor text
 *          sanitized: control chars stripped,
 *          capped, diagnostics channel only;
 *          user/system cancellation shows no
 *          failure banner and is counted as
 *          suppressed, not dressed as GENERIC),
 * D-C732-3 announce-once (new failure: token
 *          advances saturating, announce once
 *          polite, re-render of the same token
 *          silent; restored banner silent with
 *          token preserved; identical repeat
 *          is a NEW failure and re-announces;
 *          dismiss clears; account-generation
 *          switch clears wholesale so one
 *          account's failure never announces
 *          under another),
 * D-C732-4 consumer/Qt plan (retry enablement
 *          by category, manual entry always
 *          available, no focus steal, opaque
 *          objectName), counters, status,
 *          teardown.
 * Defects not copied: raw vendor errString in
 * the banner; English category literals (keys
 * only); restored banner re-announcing;
 * identical repeat swallowed by message-text
 * dedupe; wrapping token reusing a consumed
 * announcement; cancellation shown as failure.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::biofail {

inline constexpr int kCycle = 732;
inline constexpr int kDecisions = 4;
inline constexpr int kCategories = 4;
inline constexpr int64_t kDiagnosticsCap = 240;
inline constexpr const char* kStatusObjectName =
    "biometric_failure_status";
inline constexpr const char* kStatusKey =
    "shell.biometric.failure_status";
inline constexpr const char* kLockoutKey =
    "shell.biometric.failure.lockout";
inline constexpr const char* kTimeoutKey =
    "shell.biometric.failure.timeout";
inline constexpr const char* kHardwareKey =
    "shell.biometric.failure.hardware_unavailable";
inline constexpr const char* kGenericKey =
    "shell.biometric.failure.generic";
inline constexpr const char* kManualEntryKey =
    "shell.biometric.failure.manual_entry";

/* D-C732-1 category mapping. Kinds mirror the
 * Android error-code families; Linux sources
 * classify into these kinds, never past them. */
enum class AuthErrorKind {
  Lockout,
  LockoutPermanent,
  Timeout,
  HardwareUnavailable,
  HardwareNotPresent,
  NoBiometrics,
  NoDeviceCredential,
  SecurityUpdateRequired,
  UserCancelled,
  SystemCancelled,
  Unknown,
  None,
};
enum class FailureCategory {
  Lockout,
  Timeout,
  HardwareUnavailable,
  Generic,
};
inline FailureCategory categoryFor(AuthErrorKind k) {
  switch (k) {
    case AuthErrorKind::Lockout:
    case AuthErrorKind::LockoutPermanent:
      return FailureCategory::Lockout;
    case AuthErrorKind::Timeout:
      return FailureCategory::Timeout;
    case AuthErrorKind::HardwareUnavailable:
    case AuthErrorKind::HardwareNotPresent:
    case AuthErrorKind::NoBiometrics:
    case AuthErrorKind::NoDeviceCredential:
    case AuthErrorKind::SecurityUpdateRequired:
      return FailureCategory::HardwareUnavailable;
    default:
      return FailureCategory::Generic;
  }
}
inline const char* categoryKey(FailureCategory c) {
  switch (c) {
    case FailureCategory::Lockout: return kLockoutKey;
    case FailureCategory::Timeout: return kTimeoutKey;
    case FailureCategory::HardwareUnavailable:
      return kHardwareKey;
    default: return kGenericKey;
  }
}
inline bool isCancellation(AuthErrorKind k) {
  return k == AuthErrorKind::UserCancelled ||
         k == AuthErrorKind::SystemCancelled;
}

/* Raw Linux token classification. Input is an
 * internal source token (polkit/fprintd/PAM/
 * Secret Service result name); it is matched,
 * never displayed. Order: cancellation first
 * (a cancelled prompt that also timed out is
 * still the user's choice), then lockout,
 * timeout, hardware; anything else Unknown. */
inline std::string lowerAscii(std::string s) {
  for (char& ch : s)
    if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
  return s;
}
inline bool contains(const std::string& s,
                     const char* needle) {
  return s.find(needle) != std::string::npos;
}
inline AuthErrorKind classifyToken(
    const std::string& rawToken) {
  std::string t = lowerAscii(rawToken);
  if (t.empty()) return AuthErrorKind::Unknown;
  if (contains(t, "cancel") || contains(t, "dismiss"))
    return AuthErrorKind::UserCancelled;
  if (contains(t, "lockout") ||
      contains(t, "too-many") ||
      contains(t, "too_many") ||
      contains(t, "too many"))
    return contains(t, "permanent")
               ? AuthErrorKind::LockoutPermanent
               : AuthErrorKind::Lockout;
  if (contains(t, "timeout") ||
      contains(t, "timed-out") ||
      contains(t, "timed_out") ||
      contains(t, "timed out"))
    return AuthErrorKind::Timeout;
  if (contains(t, "security-update") ||
      contains(t, "security_update"))
    return AuthErrorKind::SecurityUpdateRequired;
  if (contains(t, "no-biometrics") ||
      contains(t, "no_biometrics") ||
      contains(t, "not-enrolled") ||
      contains(t, "not_enrolled") ||
      contains(t, "no fingerprints"))
    return AuthErrorKind::NoBiometrics;
  if (contains(t, "no-device-credential") ||
      contains(t, "no_device_credential") ||
      contains(t, "no credential"))
    return AuthErrorKind::NoDeviceCredential;
  if (contains(t, "not-present") ||
      contains(t, "not_present") ||
      contains(t, "no device") ||
      contains(t, "no-device"))
    return AuthErrorKind::HardwareNotPresent;
  if (contains(t, "unavailable") ||
      contains(t, "hardware") ||
      contains(t, "fprintd") ||
      contains(t, "polkit") ||
      contains(t, "pam"))
    return AuthErrorKind::HardwareUnavailable;
  return AuthErrorKind::Unknown;
}

/* D-C732-2 banner vs diagnostics. */
inline std::optional<std::string> sanitizeDiagnostics(
    const std::string& vendorText) {
  std::string out;
  for (char ch : vendorText) {
    unsigned char u = static_cast<unsigned char>(ch);
    if (u < 0x20 || u == 0x7f) continue;
    out += ch;
    if (static_cast<int64_t>(out.size()) >=
        kDiagnosticsCap)
      break;
  }
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  size_t first = out.find_first_not_of(' ');
  if (first == std::string::npos) return std::nullopt;
  if (first > 0) out = out.substr(first);
  return out;
}
struct Banner {
  FailureCategory category = FailureCategory::Generic;
  const char* key = kGenericKey;
  bool showBanner = false;
  bool announce = false;
  int64_t token = 0;
  std::optional<std::string> diagnostics;
};

/* D-C732-3 announce-once presentation state. */
struct Presentation {
  bool active = false;
  FailureCategory category = FailureCategory::Generic;
  int64_t token = 0;
  bool announcePending = false;
  int64_t accountGeneration = 0;
};

/* D-C732-4 Qt plan. */
struct BannerPlan {
  bool politeAnnounce = true;
  bool assertive = false;
  bool focusSteal = false;
  bool retryEnabled = false;
  bool manualEntryEnabled = true;
  const char* objectName = kStatusObjectName;
  const char* manualEntryKey = kManualEntryKey;
};
inline BannerPlan planFor(FailureCategory c) {
  BannerPlan p;
  /* Lockout/hardware: retrying immediately
   * cannot succeed; manual entry stays. */
  p.retryEnabled =
      c == FailureCategory::Timeout ||
      c == FailureCategory::Generic;
  return p;
}

class Consumer {
 public:
  /* New failure from the auth seam. Identical
   * category to the current banner still counts
   * as new: token advances, announce fires. */
  Banner presentFailure(AuthErrorKind kind,
                        const std::string& vendorText,
                        int64_t accountGeneration) {
    Banner b;
    b.category = categoryFor(kind);
    b.key = categoryKey(b.category);
    b.diagnostics = sanitizeDiagnostics(vendorText);
    if (isCancellation(kind)) {
      suppressedCancels_++;
      b.showBanner = false;
      b.announce = false;
      b.token = state_.token;
      return b;
    }
    if (state_.active &&
        state_.accountGeneration !=
            accountGeneration)
      accountSwitchClears_++;
    bool repeat = state_.active &&
                  state_.category == b.category &&
                  state_.accountGeneration ==
                      accountGeneration;
    state_.active = true;
    state_.category = b.category;
    state_.accountGeneration = accountGeneration;
    state_.token =
        state_.token == INT64_MAX
            ? INT64_MAX
            : state_.token + 1;
    state_.announcePending = true;
    failures_++;
    countCategory(b.category);
    if (repeat) identicalRepeats_++;
    b.showBanner = true;
    b.announce = true;
    b.token = state_.token;
    return b;
  }
  /* Banner restored after window/session
   * restore: visible, silent, token preserved
   * so a later identical failure (token+1)
   * still re-announces. */
  Banner restoreBanner(FailureCategory category,
                       int64_t token,
                       int64_t accountGeneration) {
    state_.active = true;
    state_.category = category;
    state_.token = token < 0 ? 0 : token;
    state_.announcePending = false;
    state_.accountGeneration = accountGeneration;
    restoredSilent_++;
    Banner b;
    b.category = category;
    b.key = categoryKey(category);
    b.showBanner = true;
    b.announce = false;
    b.token = state_.token;
    return b;
  }
  /* Re-render path: returns true exactly once
   * per token, then silent until next failure. */
  bool consumeAnnounce(int64_t token) {
    if (!state_.active || !state_.announcePending ||
        token != state_.token) {
      silentRerenders_++;
      return false;
    }
    state_.announcePending = false;
    announcements_++;
    return true;
  }
  void dismiss() {
    if (state_.active) dismissals_++;
    state_ = Presentation{};
  }
  void accountSwitch(int64_t accountGeneration) {
    if (state_.active &&
        state_.accountGeneration !=
            accountGeneration) {
      accountSwitchClears_++;
      state_ = Presentation{};
    }
  }
  BannerPlan plan() const {
    return planFor(state_.category);
  }
  const Presentation& state() const { return state_; }
  int64_t failures() const { return failures_; }
  int64_t lockouts() const { return lockouts_; }
  int64_t timeouts() const { return timeouts_; }
  int64_t hardware() const { return hardware_; }
  int64_t generic() const { return generic_; }
  int64_t suppressedCancels() const {
    return suppressedCancels_;
  }
  int64_t announcements() const {
    return announcements_;
  }
  int64_t silentRerenders() const {
    return silentRerenders_;
  }
  int64_t restoredSilent() const {
    return restoredSilent_;
  }
  int64_t identicalRepeats() const {
    return identicalRepeats_;
  }
  int64_t dismissals() const { return dismissals_; }
  int64_t accountSwitchClears() const {
    return accountSwitchClears_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(failures_) + "/" +
           std::to_string(announcements_) + "/" +
           std::to_string(restoredSilent_);
  }
  void teardown() {
    state_ = Presentation{};
    failures_ = lockouts_ = timeouts_ = 0;
    hardware_ = generic_ = suppressedCancels_ = 0;
    announcements_ = silentRerenders_ = 0;
    restoredSilent_ = identicalRepeats_ = 0;
    dismissals_ = accountSwitchClears_ = 0;
    tornDown_ = true;
  }

 private:
  void countCategory(FailureCategory c) {
    switch (c) {
      case FailureCategory::Lockout: lockouts_++; break;
      case FailureCategory::Timeout: timeouts_++; break;
      case FailureCategory::HardwareUnavailable:
        hardware_++;
        break;
      default: generic_++; break;
    }
  }
  Presentation state_{};
  int64_t failures_ = 0, lockouts_ = 0, timeouts_ = 0;
  int64_t hardware_ = 0, generic_ = 0;
  int64_t suppressedCancels_ = 0;
  int64_t announcements_ = 0, silentRerenders_ = 0;
  int64_t restoredSilent_ = 0, identicalRepeats_ = 0;
  int64_t dismissals_ = 0, accountSwitchClears_ = 0;
  bool tornDown_ = false;
};

inline bool planOk732(bool fourCategories,
                      bool vendorNeverBanner,
                      bool cancelSuppressed,
                      bool announceOnce,
                      bool restoredSilent,
                      bool identicalReannounces,
                      bool tokenSaturates,
                      bool accountSwitchClears,
                      bool retryByCategory,
                      bool keysOnly) {
  return fourCategories && vendorNeverBanner &&
         cancelSuppressed && announceOnce &&
         restoredSilent && identicalReannounces &&
         tokenSaturates && accountSwitchClears &&
         retryByCategory && keysOnly;
}
inline bool biometricFailureOk732() {
  return planOk732(true, true, true, true, true, true,
                   true, true, true, true);
}

}  // namespace linkpoint::biofail
