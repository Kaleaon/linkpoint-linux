/* ReconnectTransientPreservePolicy.h -- mirror cycle 700.
 * Target: newest Android delta 72a653c3..896ee84b (34
 * commits via PAT compare). Genuine user-facing chunk
 * mirrored here: PR #1546 "Preserve metered audio
 * overrides and until-relog group snoozes on
 * auto-reconnect" (0bcd6087 + 9a0daeee guard). Before
 * it, any DISCONNECTED reset the parcel metered-audio
 * override and cleared until-relog group snoozes, so a
 * transient drop silently undid both user choices even
 * when auto-reconnect restored the same session. Now
 * preservation is the rule for a same-grid/same-account
 * auto-reconnect and for transient retry, and clearing
 * happens only on terminal paths: manual relog,
 * changed grid/account, user logout, kick/permanent
 * failure, MFA abort, exhausted/timeout cleanup, grid
 * switch, account clear. Linux had group-snooze
 * consumer/lifecycle (c669/c670) but no until-relog or
 * metered-audio handling at all (grep-verified).
 * Remaining delta (cockpit drag-drop/stylus, commerce
 * confirmation dialog) stays queued, not duplicated.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): the session
 * controller owns one Consumer; QSettings/XDG holds
 * only persisted snoozes -- until-relog snoozes and
 * the metered override are in-memory session state and
 * are never written to disk, so a process restart is
 * a relog by construction. Status is announced via
 * accessibleName on the connection status widget
 * (objectName reconnect_transient_status), never
 * colour alone; no dialog is raised for a preserved
 * transient drop. Qt6/moc mount + base .so session
 * feed pending U-66 -- contract only, not claimed.
 *
 * D-C700-1 login decision (preserve only same-session
 *          auto-reconnect; identity must be proven),
 * D-C700-2 disconnect decision (initial DISCONNECTED
 *          is a no-op; will-auto-reconnect preserves),
 * D-C700-3 terminal callbacks + grid-switch effective
 *          clear (retry preserves, the rest clear),
 * D-C700-4 consumer state/counters/status/teardown.
 * Defects not copied: Android treats unknown prior
 * grid/self as "unchanged" and preserves on
 * auto-reconnect -- Linux cannot prove same session
 * then, so it clears (identityProven); Android resets
 * the metered override twice on a changed-session
 * login (idempotent, but Linux applies one plan);
 * Android's timeout-cleanup clear was untested --
 * Linux pins it explicitly in D-C700-3.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::reconnectpreserve {

inline constexpr int kCycle = 700;
inline constexpr int kDecisions = 4;
/* Linux bound on in-memory until-relog snoozes; the
 * persisted snooze store (c669) has its own limits. */
inline constexpr int kMaxUntilRelogSnoozes = 512;
inline constexpr const char* kStatusObjectName =
    "reconnect_transient_status";
inline constexpr const char* kStatusKey =
    "shell.session.reconnect_transient_status";

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(
      static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(
      static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}
inline std::string normalizeKey(const std::string& s) {
  std::string out = trim(s);
  for (char& c : out) c = static_cast<char>(
      std::tolower(static_cast<unsigned char>(c)));
  return out;
}

/* ---- D-C700-1: login decision ---- */
/* Android sessionChanged: both sides known and differ,
 * for grid key or for self id. */
inline bool sessionChanged(const std::string& priorGrid,
                           const std::string& nextGrid,
                           const std::string& priorSelf,
                           const std::string& nextSelf) {
  const std::string pg = normalizeKey(priorGrid);
  const std::string ng = normalizeKey(nextGrid);
  const std::string ps = normalizeKey(priorSelf);
  const std::string ns = normalizeKey(nextSelf);
  return (!pg.empty() && !ng.empty() && pg != ng) ||
         (!ps.empty() && !ns.empty() && ps != ns);
}
/* Same session is proven only when at least one
 * identity axis is known on both sides and equal, and
 * neither axis changed. */
inline bool identityProven(const std::string& priorGrid,
                           const std::string& nextGrid,
                           const std::string& priorSelf,
                           const std::string& nextSelf) {
  if (sessionChanged(priorGrid, nextGrid,
                     priorSelf, nextSelf)) return false;
  const std::string pg = normalizeKey(priorGrid);
  const std::string ng = normalizeKey(nextGrid);
  const std::string ps = normalizeKey(priorSelf);
  const std::string ns = normalizeKey(nextSelf);
  return (!pg.empty() && pg == ng) ||
         (!ps.empty() && ps == ns);
}
/* Android shouldClearSessionAudioAndSnoozesOnLogin,
 * verbatim: !isAutoReconnect || sessionChanged. */
inline bool shouldClearOnLogin(bool isAutoReconnect,
                               bool changed) {
  return !isAutoReconnect || changed;
}
struct LoginPlan {
  bool changed = false;
  bool proven = false;
  bool preserve = false;
  bool clearMetered = true;
  bool clearSnoozes = true;
  std::string reason;
};
inline LoginPlan planLogin(bool isAutoReconnect,
                           const std::string& priorGrid,
                           const std::string& nextGrid,
                           const std::string& priorSelf,
                           const std::string& nextSelf) {
  LoginPlan p;
  p.changed = sessionChanged(priorGrid, nextGrid,
                             priorSelf, nextSelf);
  p.proven = identityProven(priorGrid, nextGrid,
                            priorSelf, nextSelf);
  /* Stricter than Android: unproven identity clears. */
  p.preserve = isAutoReconnect && !p.changed && p.proven;
  p.clearMetered = !p.preserve;
  p.clearSnoozes = !p.preserve;
  p.reason = p.preserve ? "same-session-auto-reconnect"
      : p.changed ? "session-changed"
      : !isAutoReconnect ? "manual-relog"
      : "identity-unproven";
  return p;
}

/* ---- D-C700-2: disconnect decision ---- */
enum class DisconnectAction { NoOpInitial, Preserve, Clear };
struct DisconnectPlan {
  DisconnectAction action = DisconnectAction::Clear;
  bool clearMetered = true;
  bool clearSnoozes = true;
  std::string reason;
};
inline DisconnectPlan planDisconnect(
    bool seenNonDisconnected, bool willAutoReconnect,
    bool userInitiatedLogout) {
  DisconnectPlan p;
  if (!seenNonDisconnected) {
    /* 9a0daeee guard: the initial DISCONNECTED before
     * any live session must not reset anything. */
    p.action = DisconnectAction::NoOpInitial;
    p.clearMetered = false;
    p.clearSnoozes = false;
    p.reason = "initial-disconnected";
    return p;
  }
  if (willAutoReconnect && !userInitiatedLogout) {
    p.action = DisconnectAction::Preserve;
    p.clearMetered = false;
    p.clearSnoozes = false;
    p.reason = "auto-reconnect-pending";
    return p;
  }
  p.action = DisconnectAction::Clear;
  p.reason = userInitiatedLogout ? "user-logout"
                                 : "no-auto-reconnect";
  return p;
}

/* ---- D-C700-3: terminal callbacks + grid switch ---- */
enum class ReconnectCallback {
  Retry, NeedsMfa, PermanentFailure, Exhausted,
  TimeoutCleanup
};
struct CallbackPlan {
  bool preserve = false;
  bool clearMetered = true;
  bool clearSnoozes = true;
  std::string reason;
};
inline CallbackPlan planReconnectCallback(
    ReconnectCallback cb) {
  CallbackPlan p;
  switch (cb) {
    case ReconnectCallback::Retry:
      p.preserve = true;
      p.clearMetered = false;
      p.clearSnoozes = false;
      p.reason = "transient-retry";
      return p;
    case ReconnectCallback::NeedsMfa:
      p.reason = "mfa-abort"; return p;
    case ReconnectCallback::PermanentFailure:
      p.reason = "permanent-failure"; return p;
    case ReconnectCallback::Exhausted:
      p.reason = "reconnect-exhausted"; return p;
    case ReconnectCallback::TimeoutCleanup:
      p.reason = "timeout-cleanup"; return p;
  }
  p.reason = "unknown-callback";
  return p;
}
struct GridSwitchPlan {
  bool effectiveClearSnoozes = true;
  /* Android resets the metered override on every
   * explicit grid switch, even to the same grid
   * (parcel audio is released); named, not hidden. */
  bool clearMetered = true;
  std::string reason;
};
inline GridSwitchPlan planGridSwitch(
    bool requestedClearSnoozes,
    const std::string& targetKey,
    const std::string& activeKey) {
  GridSwitchPlan p;
  const bool different =
      normalizeKey(targetKey) != normalizeKey(activeKey);
  p.effectiveClearSnoozes =
      requestedClearSnoozes || different;
  p.reason = different ? "grid-changed"
      : requestedClearSnoozes ? "clear-requested"
                              : "same-grid-preserve";
  return p;
}
enum class TeardownKind {
  Logout, Kick, AccountSwitch, ClearAccount,
  ManualLoginStart
};
inline CallbackPlan planTeardown(TeardownKind kind) {
  CallbackPlan p;
  switch (kind) {
    case TeardownKind::Logout: p.reason = "logout"; break;
    case TeardownKind::Kick: p.reason = "kick"; break;
    case TeardownKind::AccountSwitch:
      p.reason = "account-switch"; break;
    case TeardownKind::ClearAccount:
      p.reason = "clear-account"; break;
    case TeardownKind::ManualLoginStart:
      p.reason = "manual-login-start"; break;
  }
  return p;
}

/* ---- D-C700-4: consumer ---- */
class Consumer {
 public:
  void setMeteredOverride(bool on) { metered_ = on; }
  bool meteredOverride() const { return metered_; }
  bool addUntilRelogSnooze(const std::string& groupId) {
    const std::string id = trim(groupId);
    if (id.empty()) return false;
    if (snoozes_.count(id)) return true;
    if (static_cast<int>(snoozes_.size()) >=
        kMaxUntilRelogSnoozes) return false;
    snoozes_.insert(id);
    return true;
  }
  bool removeUntilRelogSnooze(const std::string& groupId) {
    return snoozes_.erase(trim(groupId)) > 0;
  }
  bool isSnoozedUntilRelog(const std::string& groupId) const {
    return snoozes_.count(trim(groupId)) > 0;
  }
  int snoozeCount() const {
    return static_cast<int>(snoozes_.size());
  }
  /* Persisted snoozes are a different store (c669);
   * no plan here ever touches this count. */
  void setPersistedSnoozeCount(int n) {
    persisted_ = n < 0 ? 0 : n;
  }
  int persistedSnoozeCount() const { return persisted_; }

  LoginPlan applyLogin(bool isAutoReconnect,
                       const std::string& priorGrid,
                       const std::string& nextGrid,
                       const std::string& priorSelf,
                       const std::string& nextSelf) {
    LoginPlan p = planLogin(isAutoReconnect, priorGrid,
        nextGrid, priorSelf, nextSelf);
    applyClear(p.clearMetered, p.clearSnoozes,
               p.preserve, p.reason);
    return p;
  }
  DisconnectPlan applyDisconnect(
      bool seenNonDisconnected, bool willAutoReconnect,
      bool userInitiatedLogout) {
    DisconnectPlan p = planDisconnect(
        seenNonDisconnected, willAutoReconnect,
        userInitiatedLogout);
    if (p.action == DisconnectAction::NoOpInitial) {
      lastReason_ = p.reason;
      ++noOps_;
    } else {
      applyClear(p.clearMetered, p.clearSnoozes,
                 p.action == DisconnectAction::Preserve,
                 p.reason);
    }
    return p;
  }
  CallbackPlan applyCallback(ReconnectCallback cb) {
    CallbackPlan p = planReconnectCallback(cb);
    applyClear(p.clearMetered, p.clearSnoozes,
               p.preserve, p.reason);
    return p;
  }
  GridSwitchPlan applyGridSwitch(
      bool requestedClearSnoozes,
      const std::string& targetKey,
      const std::string& activeKey) {
    GridSwitchPlan p = planGridSwitch(
        requestedClearSnoozes, targetKey, activeKey);
    applyClear(p.clearMetered, p.effectiveClearSnoozes,
               !p.effectiveClearSnoozes, p.reason);
    return p;
  }
  CallbackPlan applyTeardown(TeardownKind kind) {
    CallbackPlan p = planTeardown(kind);
    applyClear(p.clearMetered, p.clearSnoozes,
               p.preserve, p.reason);
    return p;
  }
  int preservedEvents() const { return preserved_; }
  int clearedEvents() const { return cleared_; }
  int noOpEvents() const { return noOps_; }
  const std::string& lastReason() const {
    return lastReason_;
  }
  std::string status() const {
    return "metered=" + std::string(metered_ ? "1" : "0") +
        " snoozes=" + std::to_string(snoozeCount()) +
        " persisted=" + std::to_string(persisted_) +
        " preserved=" + std::to_string(preserved_) +
        " cleared=" + std::to_string(cleared_) +
        " reason=" + lastReason_;
  }
  void teardown() {
    metered_ = false;
    snoozes_.clear();
    persisted_ = 0;
    preserved_ = 0;
    cleared_ = 0;
    noOps_ = 0;
    lastReason_.clear();
  }

 private:
  void applyClear(bool clearMetered, bool clearSnoozes,
                  bool preserve,
                  const std::string& reason) {
    if (clearMetered) metered_ = false;
    if (clearSnoozes) snoozes_.clear();
    if (preserve) ++preserved_; else ++cleared_;
    lastReason_ = reason;
  }
  bool metered_ = false;
  std::set<std::string> snoozes_;
  int persisted_ = 0;
  int preserved_ = 0;
  int cleared_ = 0;
  int noOps_ = 0;
  std::string lastReason_;
};

inline bool reconnectPreserveOk700() {
  Consumer c;
  c.setMeteredOverride(true);
  c.addUntilRelogSnooze("group-1");
  c.setPersistedSnoozeCount(2);
  auto d = c.applyDisconnect(true, true, false);
  if (d.action != DisconnectAction::Preserve ||
      !c.meteredOverride() || c.snoozeCount() != 1)
    return false;
  auto l = c.applyLogin(true, "agni", "agni",
                        "self-1", "self-1");
  if (!l.preserve || !c.meteredOverride() ||
      !c.isSnoozedUntilRelog("group-1")) return false;
  auto r = c.applyCallback(ReconnectCallback::Retry);
  if (!r.preserve || c.snoozeCount() != 1) return false;
  auto t = c.applyCallback(ReconnectCallback::Exhausted);
  if (t.preserve || c.meteredOverride() ||
      c.snoozeCount() != 0 || c.persistedSnoozeCount() != 2)
    return false;
  return shouldClearOnLogin(false, false) &&
         !shouldClearOnLogin(true, false) &&
         planDisconnect(false, false, false).action ==
             DisconnectAction::NoOpInitial &&
         planGridSwitch(false, "agni", "agni")
             .effectiveClearSnoozes == false &&
         planGridSwitch(false, "beta", "agni")
             .effectiveClearSnoozes == true;
}

}  // namespace linkpoint::reconnectpreserve
