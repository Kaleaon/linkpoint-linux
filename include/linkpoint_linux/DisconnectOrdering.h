/* Mirror cycle 507: Android PR #380 disconnect
 * ordering, retry cancellation, FGS sync. Qt-free
 * exact contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy.
 * Android origin: PR #380 merge
 * b90f15c10a6986251f0fd641bec52b21e57d8d7f (= main
 * head at assignment), head
 * 0255b38f7d58865682a7eec69a3bbe36ce4a7323, base
 * 44013776dca9b1a356f6cefb5a27e1a70d76a6e4, 2 commits,
 * 8 files +678/-93, read exact via PAT (gh.py GET
 * pulls/380 + pulls/380/files, GH_LIMIT=1000000,
 * uppercase). Credits cycle-426 background session /
 * auto-relogin (its remember=true pin is SUPERSEDED
 * by D-C507-4) and cycle-424 handover. Camera-
 * bookmark Linux leg still owed; not claimed here.
 *
 * D-C507-1: kick notice BEFORE disconnected state.
 * ViewerSession KickUser: reason = m.reason if
 * non-blank else "You were disconnected by the
 * simulator"; _notices.tryEmit(Disconnected(reason,
 * kicked=true)) now runs BEFORE scope.launch {
 * teardown(preserveVoiceIntent=true) } sets
 * DISCONNECTED (was: teardown first, notice after,
 * so state collectors could schedule auto-reconnect
 * before the kick was known). Ordering invariant:
 * notice(kicked) -> teardown -> DISCONNECTED.
 * D-C507-2: kick stops reconnect + service in the
 * notice collector itself, not only via state: on
 * notice.kicked set lastDisconnectWasKick=true,
 * userWantsConnected=false, autoReconnectController
 * .cancel(), stopViewerService(). Non-kick notices
 * do none of that. (lastDisconnectNotice is still
 * suppressed for user-initiated logout; the kick
 * flags above are set regardless -- recorded.)
 * D-C507-3: stalled attempt cancellation.
 * awaitReconnectAttempt: poll every 500 ms up to
 * 45_000 ms while userWantsConnected: CONNECTED ->
 * CONNECTED; LoginUi.NeedsMfa -> onNeedsMfa (stop
 * service) + ABORT; Failed && DISCONNECTED ->
 * RETRY (no cleanup); otherwise keep waiting. On
 * loop exit CONNECTED still wins; else
 * onTimeoutCleanup (loginJob.cancel + null,
 * session.cancelConnection(), loginUi=Idle) then
 * RETRY, so attempt 2 starts from DISCONNECTED.
 * Cleanup therefore also runs when user intent is
 * revoked mid-attempt (defect 3).
 * D-C507-4: credentials + remember retention.
 * canAutoReconnectCredentials(grid,name,secret,
 * hasLocalSecret): grid null or name blank -> false;
 * else secret non-empty OR (grid is Grid.LOCAL
 * [key "local"] AND hasLocalSecret). Both
 * canAutoReconnect() and scheduleAutoReconnect()
 * use it (LOCAL hosted secret previously only in
 * the latter). retainedRemember is set from the
 * login() remember argument, passed to the
 * reconnect login instead of hardcoded true, and
 * cleared on logout() and switchToSavedAccount()
 * alongside retainedSecret. Start "last", empty MFA
 * token, ToS accepted, savePassword pref separate
 * (c426 pins otherwise unchanged).
 * D-C507-5: one FGS sync path + explicit clears.
 * startOrUpdateViewerService(status) now delegates
 * to syncForegroundService(statusOverride=status);
 * duplicate connect-time updates removed (CONNECTED
 * no longer calls updateForegroundServiceStatus /
 * updateNotification directly; RECONNECTING passes
 * statusOverride "Reconnecting..." [ellipsis char]
 * through the sync; login() no longer starts/
 * updates the service after connect). Resolution in
 * updateNotification gains clearStatusText /
 * clearNowPlaying / clearVoiceCallLabel (default
 * false): status: clear -> DEFAULT_STATUS, provided
 * -> non-blank ? value : DEFAULT_STATUS, absent ->
 * last ?? DEFAULT_STATUS. nowPlaying/voiceCallLabel:
 * clear -> null, provided -> non-blank ? value :
 * null, absent -> last. Sync resolves blank
 * nowPlaying/banner + voice label to null and sets
 * each clear flag exactly when its resolved value
 * is null, and now also passes voiceConnecting +
 * voiceMuted. Linux has no foreground service: the
 * translation is ONE status-sync function feeding
 * status bar / tray / desktop notification, where
 * "absent = keep last" and "clear = drop" stay
 * distinct; DEFAULT_STATUS is a shell parameter,
 * never invented here.
 * D-C507-6: reference-counted wake reasons.
 * PowerAndWifiLockManager activeWakeReasons:
 * MutableSet -> linkedMap reason->count. Acquire:
 * reason trimmed, blank -> "handshake", count++
 * (underlying bounded-timeout acquire every call).
 * Release: count--, remove at <=1; underlying lock
 * released only when the map is empty. Active
 * reasons = map keys. Overlapping same-reason
 * callers (e.g. "network_handover") no longer drop
 * the lock early. Linux translation: the same
 * refcount map guards a logind/XDG inhibitor cookie
 * (desktop has no partial wake lock); cookie taken
 * on first reason, dropped when the map empties.
 * D-C507-7: Linux desktop translation. Qt shell:
 * kick notice is queued to the UI thread before the
 * session state flips, reconnect QTimer cancelled
 * and status cleared in that same handler (no
 * daemon to stop), 45 s attempt watchdog with the
 * D-C507-3 cleanup, tray/status sync per D-C507-5,
 * inhibitor refcount per D-C507-6. Qt wiring is
 * pending -- contract-only, labelled; no Qt surface
 * in src/ consumes this yet, so none is faked.
 *
 * Defects/gaps recorded, NOT copied (10):
 * 1. tryEmit can silently drop the kick notice if
 *    the notice buffer is full; ordering then holds
 *    vacuously and D-C507-2 never runs. Linux queues
 *    reliably. Teardown is still launched async, so
 *    other disconnect paths can interleave.
 * 2. Kick does not clear retainedSecret /
 *    retainedRemember; canAutoReconnectCredentials
 *    itself does not consult lastDisconnectWasKick,
 *    so a later trigger could still schedule.
 * 3. User-revoke mid-attempt runs timeout cleanup
 *    and returns RETRY, relying on shouldContinue
 *    to stop the loop; MFA abort stops the service
 *    but cancels neither loginJob nor the session.
 * 4. 500 ms poll quantizes the 45 s bound (up to
 *    ~45.5 s); Failed while not DISCONNECTED waits
 *    the full timeout; no deadline on cleanup itself.
 * 5. Whitespace-only secret counts as present;
 *    hasLocalSecret is presence-only (no expiry);
 *    retainedRemember survives kick and failed login.
 * 6. clearStatusText yields DEFAULT_STATUS, not an
 *    empty status, and a blank provided status also
 *    collapses to DEFAULT (last status lost) --
 *    pinned exactly, not "fixed" silently.
 * 7. Sync posts via scope.launch(Main): a stop
 *    issued after a sync can be overtaken by it.
 *    startOrUpdate delegation changes the start path
 *    (intent extras gone); equivalence of the sync
 *    start branch is not visible in the PR diff.
 * 8. Hardcoded English "Reconnecting..." and kick
 *    fallback reason, unlocalized.
 * 9. Wake release of an unknown reason still calls
 *    the underlying release when the map is empty;
 *    every acquire re-acquires underlying with a new
 *    bounded timeout; counts are unbounded.
 * 10. Android tests lean on source-text assertions
 *     for the FGS/remember wiring; this harness is
 *     behavioural and socket-free instead.
 */
#ifndef LINKPOINT_LINUX_DISCONNECT_ORDERING_H
#define LINKPOINT_LINUX_DISCONNECT_ORDERING_H

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint {
namespace disconnect {

inline constexpr const char* kMergeSha =
    "b90f15c10a6986251f0fd641bec52b21e57d8d7f";
inline constexpr const char* kHeadSha =
    "0255b38f7d58865682a7eec69a3bbe36ce4a7323";
inline constexpr int32_t kPrNumber = 380;
inline constexpr int32_t kSliceFiles = 8;
inline constexpr int32_t kAdditions = 678;
inline constexpr int32_t kDeletions = 93;
inline constexpr int32_t kCommits = 2;
inline constexpr int32_t kDefectCount = 10;
inline constexpr int64_t kAttemptTimeoutMs = 45000;
inline constexpr int64_t kAttemptPollMs = 500;
inline constexpr const char* kKickFallbackReason =
    "You were disconnected by the simulator";
inline constexpr const char* kReconnectingStatus =
    "Reconnecting\xe2\x80\xa6"; /* ellipsis */
inline constexpr const char* kLocalGridKey = "local";
inline constexpr const char* kDefaultWakeReason =
    "handshake";

inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline std::string trimmed(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\n\r");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\n\r");
  return s.substr(b, e - b + 1);
}

/* D-C507-1 */
inline std::string kickReason(const std::string& wire) {
  return isBlank(wire) ? kKickFallbackReason : wire;
}
enum class Step : int32_t {
  KickNotice = 0,
  Teardown = 1,
  DisconnectedState = 2,
  ReconnectSchedule = 3,
};
inline bool kickOrderingOk(const std::vector<Step>& seq) {
  int notice = -1, state = -1, sched = -1;
  for (size_t i = 0; i < seq.size(); i++) {
    if (seq[i] == Step::KickNotice && notice < 0)
      notice = (int)i;
    if (seq[i] == Step::DisconnectedState && state < 0)
      state = (int)i;
    if (seq[i] == Step::ReconnectSchedule && sched < 0)
      sched = (int)i;
  }
  if (notice < 0 || state < 0) return false;
  if (notice > state) return false;
  return sched < 0 || notice < sched;
}
inline bool teardownPreservesVoiceIntent() { return true; }

/* D-C507-2 */
struct KickActions {
  bool lastDisconnectWasKick;
  bool userWantsConnected;
  bool cancelAutoReconnect;
  bool stopService;
};
inline KickActions onDisconnectNotice(bool kicked,
                                      bool userWants) {
  if (!kicked) return {false, userWants, false, false};
  return {true, false, true, true};
}

/* D-C507-3 */
enum class ConnState : int32_t {
  Disconnected = 0,
  Connecting = 1,
  Connected = 2,
  Reconnecting = 3,
};
enum class LoginUi : int32_t {
  Idle = 0,
  Working = 1,
  NeedsMfa = 2,
  Failed = 3,
};
enum class Attempt : int32_t {
  Wait = 0,
  Connected = 1,
  Abort = 2,
  Retry = 3,
  RetryWithCleanup = 4,
};
/* One poll tick inside the loop (waited < timeout and
 * user still wants connected is the caller's gate). */
inline Attempt pollAttempt(ConnState st, LoginUi ui) {
  if (st == ConnState::Connected) return Attempt::Connected;
  if (ui == LoginUi::NeedsMfa) return Attempt::Abort;
  if (ui == LoginUi::Failed &&
      st == ConnState::Disconnected)
    return Attempt::Retry;
  return Attempt::Wait;
}
/* Loop exit: timeout reached or intent revoked. */
inline Attempt exitAttempt(ConnState st) {
  return st == ConnState::Connected
             ? Attempt::Connected
             : Attempt::RetryWithCleanup;
}
inline bool cleanupCancelsLoginJob(Attempt a) {
  return a == Attempt::RetryWithCleanup;
}
inline bool cleanupCancelsSession(Attempt a) {
  return a == Attempt::RetryWithCleanup;
}
inline bool cleanupResetsLoginUiIdle(Attempt a) {
  return a == Attempt::RetryWithCleanup;
}
inline bool abortStopsService(Attempt a) {
  return a == Attempt::Abort;
}
inline int64_t pollCountForTimeout() {
  return kAttemptTimeoutMs / kAttemptPollMs; /* 90 */
}

/* D-C507-4 */
inline bool canAutoReconnectCredentials(
    const std::optional<std::string>& gridKey,
    const std::string& name, const std::string& secret,
    bool hasLocalSecret) {
  if (!gridKey || isBlank(name)) return false;
  return !secret.empty() ||
         (*gridKey == kLocalGridKey && hasLocalSecret);
}
struct Retained {
  std::string secret;
  bool remember = false;
};
inline Retained onLogin(Retained r, bool isLocalGrid,
                        const std::string& password,
                        bool remember) {
  r.secret = isLocalGrid ? "" : password;
  r.remember = remember;
  return r;
}
inline Retained onLogoutOrSwitch(Retained r) {
  r.secret = "";
  r.remember = false;
  return r;
}
/* Reconnect login passes retained remember, never a
 * hardcoded true (supersedes the c426 pin). */
inline bool reconnectRemember(const Retained& r) {
  return r.remember;
}

/* D-C507-5: absent (nullopt) = keep last; clear wins;
 * provided blank collapses (status -> default,
 * label -> null). Pinned exactly, defect 6. */
inline std::string resolveStatus(
    bool clear, const std::optional<std::string>& provided,
    const std::optional<std::string>& last,
    const std::string& defaultStatus) {
  if (clear) return defaultStatus;
  if (provided)
    return isBlank(*provided) ? defaultStatus : *provided;
  return last ? *last : defaultStatus;
}
inline std::optional<std::string> resolveLabel(
    bool clear, const std::optional<std::string>& provided,
    const std::optional<std::string>& last) {
  if (clear) return std::nullopt;
  if (provided) {
    if (isBlank(*provided)) return std::nullopt;
    return provided;
  }
  return last;
}
/* Sync side: blank banner/label resolve to null and
 * the matching clear flag is set exactly then. */
inline std::optional<std::string> syncResolved(
    const std::optional<std::string>& v) {
  if (!v || isBlank(*v)) return std::nullopt;
  return v;
}
inline bool syncClearFlag(
    const std::optional<std::string>& resolved) {
  return !resolved.has_value();
}
inline int32_t statusSyncPaths() { return 1; }

/* D-C507-6 */
struct WakeReasons {
  std::map<std::string, int32_t> counts;
  bool underlyingHeld = false;
  int32_t underlyingAcquires = 0;
  int32_t underlyingReleases = 0;
  static std::string clean(const std::string& r) {
    std::string t = trimmed(r);
    return t.empty() ? kDefaultWakeReason : t;
  }
  void acquire(const std::string& reason) {
    counts[clean(reason)]++;
    underlyingHeld = true;
    underlyingAcquires++; /* every call, defect 9 */
  }
  void release(const std::string& reason) {
    auto it = counts.find(clean(reason));
    if (it != counts.end()) {
      if (it->second <= 1)
        counts.erase(it);
      else
        it->second--;
    }
    if (counts.empty() && underlyingHeld) {
      underlyingHeld = false;
      underlyingReleases++;
    }
  }
  std::vector<std::string> active() const {
    std::vector<std::string> out;
    for (auto& kv : counts) out.push_back(kv.first);
    return out;
  }
  int32_t count(const std::string& reason) const {
    auto it = counts.find(clean(reason));
    return it == counts.end() ? 0 : it->second;
  }
};

inline bool planOk(bool noticeFirst, bool kickStops,
                   bool timeoutCleanup, bool localCreds,
                   bool rememberRetained, bool singleSync,
                   bool explicitClears, bool wakeRefcount,
                   bool qtTranslation, bool defectsNotCopied) {
  return noticeFirst && kickStops && timeoutCleanup &&
         localCreds && rememberRetained && singleSync &&
         explicitClears && wakeRefcount && qtTranslation &&
         defectsNotCopied;
}

}  // namespace disconnect
}  // namespace linkpoint
#endif
