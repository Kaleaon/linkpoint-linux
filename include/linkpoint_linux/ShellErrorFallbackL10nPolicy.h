/* ShellErrorFallbackL10nPolicy - c807.
 * Origin: Android 76772fbe "i18n(shell):
 * localize abuse-report, environments,
 * calendar-share errors" (in c7305484..
 * 452874dd 27c/82f; rest merges, density
 * guardrails, compile fixes). Three
 * hardcoded-English fallbacks now resolve
 * through new keys x11 locales; backend
 * exception messages still preferred where
 * they were. Linux gap grep-verified: none
 * of the 3 keys existed. Translated to
 * Linux parameters: Qt6 desktop,
 * mouse+keyboard, multi-window, Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI; abuse dialog, environments picker
 * and calendar are Qt dialogs, ICS share
 * via desktop handler; KEY contract shared,
 * no Compose parameter copied.
 *
 * D-C807-1 catalogue: exactly 3 keys, all
 *   new x11, KEY-only, sorted, zero args:
 *   event_error_share_failed,
 *   my_environments_error_load_failed,
 *   report_abuse_error_submit_failed.
 * D-C807-2 backend preference: abuse submit
 *   and environments load failures show the
 *   backend exception message verbatim when
 *   present (even blank, Android null-
 *   coalescing), else the resolved key;
 *   environments cancellation propagates and
 *   shows no error.
 * D-C807-3 calendar share: failure resolves
 *   event_error_share_failed alone (no
 *   exception preference); the inline error
 *   and the snackbar carry the same text.
 * D-C807-4 consumer: missing locale shows
 *   the KEY itself; stable Qt objectNames
 *   never localized; polite AT-SPI
 *   announcement is the message alone;
 *   counters per surface plus unknown-key;
 *   teardown clears and refuses.
 * Defects not copied: hardcoded English
 * fallbacks, English masking a missing
 * locale, exception message dropped or
 * localized, cancellation shown as error,
 * divergent inline/snackbar text,
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::shellerrfallback {

inline constexpr int kCycle = 807;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 3;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kEventShareKey =
    "event_error_share_failed";
inline constexpr const char* kEnvironmentsLoadKey =
    "my_environments_error_load_failed";
inline constexpr const char* kAbuseSubmitKey =
    "report_abuse_error_submit_failed";
inline constexpr const char* kStatusObjectName =
    "shell_error_fallback_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.error_fallback.l10n_status";
inline constexpr const char* kUnknownKey =
    "shell_error_fallback_l10n_unknown_key";

inline bool isKnownKey(const char* key) {
  if (!key) return false;
  const char* keys[] = {kEventShareKey,
                        kEnvironmentsLoadKey,
                        kAbuseSubmitKey};
  for (const char* k : keys)
    if (std::strcmp(key, k) == 0) return true;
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
  std::string secondary;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool backendShown = false;
  bool cancelled = false;
  std::string announcement() const { return text; }
};

inline Message plain(const char* key,
                     const char* objectName,
                     const std::string& resolved) {
  Message out;
  out.key = key;
  out.objectName = objectName;
  out.valid = true;
  if (!blank(resolved)) {
    out.text = resolved;
  } else {
    out.text = key;
    out.keyShown = true;
  }
  return out;
}

inline Message backendOrKey(const char* key,
                            const char* objectName,
                            bool hasBackend,
                            const std::string& backend,
                            const std::string& resolved) {
  if (hasBackend) {
    Message out;
    out.key = key;
    out.objectName = objectName;
    out.text = backend;
    out.valid = true;
    out.backendShown = true;
    return out;
  }
  return plain(key, objectName, resolved);
}

inline Message abuseSubmitFailed(
    bool hasBackend, const std::string& backend,
    const std::string& resolved) {
  return backendOrKey(kAbuseSubmitKey,
                      "report_abuse_error", hasBackend,
                      backend, resolved);
}
inline Message environmentsLoadFailed(
    bool cancelled, bool hasBackend,
    const std::string& backend,
    const std::string& resolved) {
  if (cancelled) {
    Message out;
    out.key = kEnvironmentsLoadKey;
    out.objectName = "my_environments_error";
    out.cancelled = true;
    return out;
  }
  return backendOrKey(kEnvironmentsLoadKey,
                      "my_environments_error", hasBackend,
                      backend, resolved);
}
inline Message calendarShareFailed(
    const std::string& resolved) {
  Message out = plain(kEventShareKey,
                      "calendar_share_error", resolved);
  out.secondary = out.text;
  return out;
}

class Policy {
 public:
  Message abuse(bool hasBackend,
                const std::string& backend,
                const std::string& resolved) {
    if (tornDown_) return refused();
    ++abuse_;
    return abuseSubmitFailed(hasBackend, backend,
                             resolved);
  }
  Message environments(bool cancelled, bool hasBackend,
                       const std::string& backend,
                       const std::string& resolved) {
    if (tornDown_) return refused();
    ++environments_;
    return environmentsLoadFailed(cancelled, hasBackend,
                                  backend, resolved);
  }
  Message calendar(const std::string& resolved) {
    if (tornDown_) return refused();
    ++calendar_;
    return calendarShareFailed(resolved);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t abuseCount() const { return abuse_; }
  int64_t environmentsCount() const {
    return environments_;
  }
  int64_t calendarCount() const { return calendar_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    abuse_ = environments_ = calendar_ = unknown_ = 0;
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
  int64_t abuse_ = 0, environments_ = 0;
  int64_t calendar_ = 0, unknown_ = 0;
};

inline bool shellErrorFallbackOk807() {
  Policy p;
  auto abuseBackend = p.abuse(true, "Backend-x", "A-x");
  auto abuseBlank = abuseSubmitFailed(true, "", "A-x");
  auto abuseKey = abuseSubmitFailed(false, "", "A-x");
  auto envBackend =
      p.environments(false, true, "Load-x", "E-x");
  auto envKey =
      environmentsLoadFailed(false, false, "", "E-x");
  auto envCancel =
      environmentsLoadFailed(true, true, "Load-x", "E-x");
  auto cal = p.calendar("C-x");
  auto missing = calendarShareFailed(" ");
  const char* sorted[] = {kEventShareKey,
                          kEnvironmentsLoadKey,
                          kAbuseSubmitKey};
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(sorted[i - 1], sorted[i]) < 0 &&
              isKnownKey(sorted[i]);
  return kCycle == 807 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 3 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("event_error_unknown") &&
         abuseBackend.backendShown &&
         abuseBackend.text == "Backend-x" &&
         abuseBlank.backendShown &&
         abuseBlank.text.empty() &&
         abuseKey.text == "A-x" && !abuseKey.backendShown &&
         envBackend.text == "Load-x" &&
         envKey.text == "E-x" && envCancel.cancelled &&
         !envCancel.valid && envCancel.text.empty() &&
         cal.text == "C-x" && cal.secondary == cal.text &&
         missing.keyShown && missing.text == kEventShareKey &&
         missing.secondary == missing.text &&
         p.abuseCount() == 1 &&
         p.environmentsCount() == 1 &&
         p.calendarCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::shellerrfallback
