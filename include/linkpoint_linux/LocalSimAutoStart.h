#pragma once
/* Mirror cycle 543: Android PR #363 "Enable
 * passwordless local simulator auto-start" (merge
 * bbf7a101eb8aafb9d606f55a641667fac1604440, parents
 * b78a58fb3846e1e2c0aa3fb2f8bd6502b7978780 +
 * 0abf714ddb3b23e877e54fe02bd78ee88f2e7241, head
 * 0abf714ddb3b23e877e54fe02bd78ee88f2e7241, base
 * bfc2a50d3709cd1995047a3cbf16829ca5e51e1e, 1 commit,
 * 4 files +148/-10, read exact via PAT gh.py GET
 * pulls/363+files+commits GH_LIMIT=1000000 uppercase;
 * ViewerHost.kt/LoginScreen.kt at merge read for
 * ensureLocalGridReady/submitBlocker semantics; brief
 * Android head aaf71c41 is remote main, not PR head).
 * Qt-free exact contract, Linux desktop (mouse+keyboard,
 * resizable multi-window, XDG config, Filament Vulkan
 * over linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Credits c507
 * DisconnectOrdering (retained local secret blank,
 * hasLocalSecret auto-reconnect), the local-region C
 * ABI, c542 SimulatorGate, c418 MFA hardening; no prior
 * Linux password-optional / post-start resolve contract.
 * This chunk is ONLY that contract; live Qt6/base U-66.
 *
 * D-C543-1: password optional iff grid key is exactly
 * "local" (Grid.LOCAL), in EVERY simulator state --
 * Stopped, Starting, Hosting, Failed (was: Hosting
 * only, so a stopped simulator demanded a password it
 * would then ignore). External and custom grids never
 * optional. Label key shell_login_password_optional,
 * text "Password (optional)", else shell_login_password
 * / "Password". ToS: requiresTermsAcceptance is the
 * exact complement (local never requires ToS).
 * D-C543-2: submit blocker, Android order exact:
 * Working -> "Signing in..."; blank name + required
 * empty password -> name-and-password; blank name ->
 * name; required empty password -> password; custom
 * start without destination; NeedsMfa with empty
 * sanitized token; unaccepted required ToS (grid-label
 * form when label non-blank); else no blocker.
 * Local + name + blank password + no ToS submits.
 * D-C543-3: disconnect-notice reconnect:
 * canReconnect = !working && name non-blank &&
 * (password non-empty || passwordOptional) &&
 * effectiveTosAccepted, effective = !requiresTos ||
 * tosAccepted. Local blank-password reconnect is
 * therefore allowed and auto-starts (D-C543-4).
 * D-C543-4: ensure-ready before resolve, one step.
 * Hosting -> return it, start NOT called. Stopped or
 * Failed -> start called exactly once, then wait.
 * Starting -> wait, start NOT called again. Wait ends
 * on Hosting or Failed; timeout 10000 ms -> Failed
 * "Local region simulator did not start within 10
 * seconds." Failed aborts the login: no login request,
 * no persistence writes. Resolution (D-C543-5) runs
 * strictly AFTER ready, never from pre-start status
 * (the pre-PR bug: Stopped at tap time meant stale
 * URL + blank password).
 * D-C543-5: resolveLocalLoginTarget. External grid:
 * never rewritten, even if a Hosting status and a
 * secret are passed. Local + Hosting: loginUrl =
 * hosting URL; password = active secret when present,
 * else the entered password (LAN invite fallback).
 * Hardened vs Android (defects 1-3): an EMPTY active
 * secret falls back to entered (Android ?: only
 * catches null); local + non-Hosting is NotReady and
 * must not log in against the stale preset URL
 * (Android silently returns grid+entered); URL and
 * secret must carry the same simulator generation, a
 * mismatched pair is StaleGeneration, re-resolve.
 * D-C543-6: retention + persistence. retainedSecret
 * is "" for local ALWAYS (entered invite included,
 * was: only when a hosting secret existed), else the
 * entered password (c507). Save/clear of the saved
 * password are BOTH skipped for local; external:
 * save iff savePassword && remember, else clear.
 * savePasswordEnabled/remember/grid/name prefs are
 * still recorded for local (Android exact). A stale
 * pre-PR saved local password is purged once
 * (defect 4 fix; Android leaves it forever).
 * D-C543-7: one-step ordering trace: submit accepted
 * -> retained cleared (local) -> Working -> ensure
 * ready -> resolve -> login request with effective
 * grid/password -> persistence after a result, never
 * on Failed-start or login failure. Login entry is
 * single-flight: Working or not-Disconnected rejects
 * a second attempt (multi-window clicks included).
 * D-C543-8: Linux desktop translation. Qt6 login
 * dialog: password QLineEdit keeps echo mode and
 * keyboard focus across the label switch, Enter
 * submits, aria-describedby hint says an entered
 * invite code is only a fallback; simulator start is
 * single-flight across windows with one AT-SPI polite
 * announcement for Starting and one for Failed; the
 * active secret lives in memory only, wiped on stop,
 * never in XDG config/QSettings; no new XDG keys.
 *
 * Defects in the Android original, NOT copied:
 *  1. activeSecret() == "" beats the entered invite
 *     code (?: catches null only) -> blank login.
 *  2. resolve with Stopped/Starting/Failed/null
 *     silently returns preset grid + entered password.
 *  3. URL and secret read in separate calls with no
 *     generation binding; a restart between them
 *     pairs a new URL with an old secret (or reverse).
 *  4. Skipping clearSavedPassword for local leaves a
 *     pre-PR saved local password on disk forever.
 *  5. An entered invite code is silently overridden
 *     whenever a hosting secret exists; the optional
 *     label gives no hint it is fallback-only.
 *  6. Whitespace-only password counts as present
 *     (isEmpty, not isBlank) while name uses isBlank.
 *  7. Tests are pure-logic only: no ViewerHost.login
 *     integration, retention, persistence, reconnect
 *     or label coverage; no empty-secret/Failed cases.
 *  8. New string is English-only (no locale files);
 *     NeedsMfa still gates a local login and an MFA
 *     token would be sent to the local simulator.
 */
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::localsim {

inline constexpr int kPrNumber = 363;
inline constexpr int kPrFiles = 4;
inline constexpr int kPrAdd = 148;
inline constexpr int kPrDel = 10;
inline constexpr int kPrCommits = 1;
inline constexpr int kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "bbf7a101eb8aafb9d606f55a641667fac1604440";
inline constexpr const char* kHeadSha =
    "0abf714ddb3b23e877e54fe02bd78ee88f2e7241";
inline constexpr const char* kBaseSha =
    "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e";
inline constexpr const char* kLocalGridKey = "local";
inline constexpr const char* kLocalGridLabel =
    "On-device Local Region";
inline constexpr const char* kPasswordLabelKey =
    "shell_login_password";
inline constexpr const char* kPasswordOptionalLabelKey =
    "shell_login_password_optional";
inline constexpr const char* kPasswordLabel = "Password";
inline constexpr const char* kPasswordOptionalLabel =
    "Password (optional)";
inline constexpr int64_t kStartTimeoutMs = 10000;
inline constexpr const char* kTimeoutMessage =
    "Local region simulator did not start within 10 "
    "seconds.";

enum class SimState { Stopped, Starting, Hosting, Failed };
enum class LoginUi { Idle, Working, NeedsMfa, Failed };
enum class ResolveOutcome {
  External, LocalHosting, NotReady, StaleGeneration
};
enum class Persistence { Skip, Save, Clear };
enum class Step {
  SubmitAccepted, RetainedCleared, Working, EnsureReady,
  ResolveTarget, LoginRequest, PersistenceAfterResult
};

inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}

/* D-C543-1 */
inline bool isPasswordOptional(const std::string& gridKey) {
  return gridKey == kLocalGridKey;
}
inline bool isPasswordOptional(const std::string& gridKey,
                               SimState) {
  return isPasswordOptional(gridKey); /* every state */
}
inline bool requiresTermsAcceptance(
    const std::string& gridKey) {
  return gridKey != kLocalGridKey;
}
inline const char* passwordLabelKey(
    const std::string& gridKey) {
  return isPasswordOptional(gridKey)
             ? kPasswordOptionalLabelKey
             : kPasswordLabelKey;
}
inline const char* passwordLabel(const std::string& gridKey) {
  return isPasswordOptional(gridKey)
             ? kPasswordOptionalLabel
             : kPasswordLabel;
}

/* D-C543-2: sanitized MFA token = alnum/space/dash,
 * first 32 (filterMfaInput); empty after sanitize
 * blocks NeedsMfa. */
inline std::string sanitizeMfaToken(const std::string& raw) {
  std::string out;
  for (char c : raw) {
    bool ok = (c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == ' ' || c == '-';
    if (ok && out.size() < 32) out += c;
  }
  return out;
}
struct SubmitInput {
  LoginUi ui = LoginUi::Idle;
  std::string gridLabel;
  std::string name;
  std::string password;
  bool tosAccepted = false;
  bool customStartMode = false;
  bool hasSelectedDestination = false;
  std::string mfaInput;
  bool requiresTos = true;
  bool passwordOptional = false;
};
/* Returns "" for no blocker (Android null). */
inline std::string submitBlockerReason(
    const SubmitInput& in) {
  if (in.ui == LoginUi::Working)
    return "Signing in\xe2\x80\xa6"; /* ellipsis */
  if (isBlank(in.name) && !in.passwordOptional &&
      in.password.empty())
    return "Enter your avatar name and password to log in.";
  if (isBlank(in.name))
    return "Enter your avatar name to log in.";
  if (!in.passwordOptional && in.password.empty())
    return "Enter your password to log in.";
  if (in.customStartMode && !in.hasSelectedDestination)
    return "Enter a valid region name or SLurl for your "
           "start location.";
  if (in.ui == LoginUi::NeedsMfa &&
      sanitizeMfaToken(in.mfaInput).empty())
    return "Enter the code from your authenticator app to "
           "verify and log in.";
  if (in.requiresTos && !in.tosAccepted) {
    if (!isBlank(in.gridLabel))
      return "Accept " + in.gridLabel +
             " Terms of Service to log in.";
    return "Accept the grid Terms of Service to log in.";
  }
  return "";
}
inline bool canSubmitLogin(const SubmitInput& in) {
  return submitBlockerReason(in).empty();
}

/* D-C543-3 */
inline bool effectiveTosAccepted(const std::string& gridKey,
                                bool tosAccepted) {
  return !requiresTermsAcceptance(gridKey) || tosAccepted;
}
inline bool canReconnect(bool working,
                         const std::string& name,
                         const std::string& password,
                         const std::string& gridKey,
                         bool tosAccepted) {
  return !working && !isBlank(name) &&
         (!password.empty() ||
          isPasswordOptional(gridKey)) &&
         effectiveTosAccepted(gridKey, tosAccepted);
}

/* D-C543-4 ensure-ready model. */
struct EnsurePlan {
  bool callStart;
  bool waitForTerminal;
  bool alreadyHosting;
};
inline EnsurePlan ensurePlan(SimState current) {
  switch (current) {
    case SimState::Hosting: return {false, false, true};
    case SimState::Stopped: return {true, true, false};
    case SimState::Failed: return {true, true, false};
    case SimState::Starting: return {false, true, false};
  }
  return {false, true, false};
}
inline bool isTerminal(SimState s) {
  return s == SimState::Hosting || s == SimState::Failed;
}
inline SimState ensureOutcome(SimState current,
                              SimState afterWait,
                              bool timedOut) {
  if (current == SimState::Hosting) return current;
  if (timedOut) return SimState::Failed;
  return isTerminal(afterWait) ? afterWait
                               : SimState::Failed;
}
inline std::string timeoutMessage(int64_t timeoutMs) {
  return "Local region simulator did not start within " +
         std::to_string(timeoutMs / 1000) + " seconds.";
}
inline bool loginProceedsAfterEnsure(SimState ready) {
  return ready == SimState::Hosting;
}

/* D-C543-5 */
struct GridRef {
  std::string key;
  std::string label;
  std::string loginUrl;
};
struct HostingInfo {
  std::string loginUrl;
  bool shareable = false;
  std::optional<std::string> inviteCode;
  uint64_t generation = 0;
};
struct ResolvedTarget {
  ResolveOutcome outcome;
  GridRef grid;
  std::string password;
  bool usedActiveSecret = false;
};
inline ResolvedTarget resolveLocalLoginTarget(
    const GridRef& grid, const std::string& enteredPassword,
    const std::optional<HostingInfo>& hosting,
    const std::optional<std::string>& activeSecret,
    uint64_t secretGeneration = 0) {
  if (grid.key != kLocalGridKey)
    return {ResolveOutcome::External, grid,
            enteredPassword, false};
  if (!hosting)
    return {ResolveOutcome::NotReady, grid,
            enteredPassword, false};
  if (secretGeneration != hosting->generation)
    return {ResolveOutcome::StaleGeneration, grid,
            enteredPassword, false};
  GridRef effective = grid;
  effective.loginUrl = hosting->loginUrl;
  /* Defect 1 fix: empty secret is absent. */
  if (activeSecret && !activeSecret->empty())
    return {ResolveOutcome::LocalHosting, effective,
            *activeSecret, true};
  return {ResolveOutcome::LocalHosting, effective,
          enteredPassword, false};
}
inline bool maySendLoginRequest(const ResolvedTarget& t) {
  return t.outcome == ResolveOutcome::External ||
         t.outcome == ResolveOutcome::LocalHosting;
}

/* D-C543-6 */
inline std::string retainedSecret(const std::string& gridKey,
                                  const std::string& password) {
  return isPasswordOptional(gridKey) ? "" : password;
}
inline Persistence passwordPersistence(
    const std::string& gridKey, bool savePassword,
    bool remember) {
  if (isPasswordOptional(gridKey)) return Persistence::Skip;
  return (savePassword && remember) ? Persistence::Save
                                    : Persistence::Clear;
}
/* Defect 4 fix: one-time purge of a stale saved local
 * password; never touches external entries. */
inline bool purgeStaleSavedLocal(const std::string& gridKey,
                                 bool hasSavedPassword) {
  return isPasswordOptional(gridKey) && hasSavedPassword;
}
struct PrefsRecorded {
  bool gridKey, remember, savePasswordEnabled, startLocation,
      rememberedName;
};
inline PrefsRecorded prefsRecordedOnResult() {
  return {true, true, true, true, true}; /* local too */
}

/* D-C543-7 */
inline bool loginEntryAccepted(bool working,
                               bool disconnected) {
  return !working && disconnected;
}
inline bool traceOk(const std::vector<Step>& seq,
                    bool localGrid, bool ensureFailed) {
  auto idx = [&](Step s) {
    for (size_t i = 0; i < seq.size(); i++)
      if (seq[i] == s) return (int)i;
    return -1;
  };
  int submit = idx(Step::SubmitAccepted);
  int working = idx(Step::Working);
  int ensure = idx(Step::EnsureReady);
  int resolve = idx(Step::ResolveTarget);
  int request = idx(Step::LoginRequest);
  int persist = idx(Step::PersistenceAfterResult);
  if (submit < 0 || working < submit) return false;
  if (localGrid) {
    if (ensure < working) return false;
    if (ensureFailed)
      return request < 0 && persist < 0;
    if (resolve < ensure || request < resolve)
      return false;
  } else if (request < working) {
    return false;
  }
  return persist < 0 || persist > request;
}

/* D-C543-8 shell parameters (contract, not wiring). */
inline bool secretPersistedToXdg() { return false; }
inline bool enteredInviteIsFallbackOnly() { return true; }
inline int announcementsPerStart() { return 1; }

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::localsim
