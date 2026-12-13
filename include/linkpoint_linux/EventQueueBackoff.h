/* Mirror cycle 517: Android PR #378 duration-gated
 * EventQueue backoff slice (Caps.kt only; seed-retry
 * + watchdog remainder recorded exact below, NOT in
 * this slice). Qt-free exact contract, Linux desktop
 * (C++ Qt6, keyboard-first, XDG config, Filament
 * Vulkan over linkpoint-base linuxX64/linuxArm64 .so
 * C ABI) -- translation, never copy. Android origin:
 * PR #378 merge 4d6b9f65d89ce55e1e03776508bd6e72abe76e0c,
 * head 607d996601ebdc56df7beb180bbf7d1b9c68efbb, base
 * dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3, 5 files
 * +930/-82 (exact via PAT gh.py pulls/378 + files;
 * briefed aaf71c41 is a later main head containing
 * the merge, not the PR head). Credits c430 caps-
 * gone (404/410 + CAPS_FETCH_GONE), c431 seed-reuse
 * (single-use seed, ack preserved), c481 monotonic
 * clock discipline -- distinct, no duplicate. No
 * prior Linux duration-gated EQ contract existed.
 * Camera-bookmark Linux leg still owed; noted.
 *
 * D-C517-1: held-poll classification. Elapsed is
 * measured around the POST on a MONOTONIC clock
 * (Android default System.nanoTime()/1e6, injectable;
 * Linux std::chrono::steady_clock, never wall time),
 * clamped >= 0. HTTP 404/410 -> GONE exit regardless
 * of duration. HTTP 499/502 with elapsed >=
 * minHeldPollMs (default 5000) -> idle held-poll
 * timeout: failures reset 0, poll-success signalled,
 * ack kept, immediate re-poll. HTTP 499/502 below
 * the threshold and ALL 503/504 (held or not) are
 * transient failures -- the pre-#378 rule treated
 * all four as idle at any duration, so an immediate
 * gateway error spun a tight retry loop. Any other
 * non-ok status is transient (typed HttpStatus-
 * Exception carrying status + elapsed, replacing a
 * bare IOException). Ok responses: failures 0,
 * poll-success, ack/events processed.
 * D-C517-2: transient backoff, bounded exponential.
 * backoff(failures) = 0 when baseBackoffMs <= 0;
 * else min(base * 2^clamp(failures-1,0,10),
 * min(base*30, 30000)). Default base 1000 gives
 * 1,2,4,8,16,30,30...s (cap binds from failure 6).
 * Replaces the old linear min(base*failures, base*15).
 * Same formula on BOTH transient paths (connect-
 * timeout and generic exception incl. HTTP status).
 * Hardened: saturating arithmetic -- Android
 * base*30 and base*exp overflow Long for absurd
 * injected bases; Linux saturates, never wraps
 * negative (a negative delay would re-create the
 * tight loop this PR exists to kill).
 * D-C517-3: failure accounting. Each transient
 * failure increments failures, signals onTransient-
 * Failure(failures, message), and at failures >=
 * maxTransientFailures (default 15) exits MAX_
 * FAILURES after onError; otherwise delays the
 * D-2 backoff and re-polls. Poll success (events,
 * idle held-poll, read timeout) and offline periods
 * reset failures to 0 -- offline waits for the
 * online signal BEFORE polling and again inside
 * both exception paths, so offline time never
 * exhausts the budget. Cancellation propagates,
 * never counted as a failure.
 * D-C517-4: socket-timeout split (pre-existing,
 * pinned because #378's backoff now serves it):
 * a non-connect SocketTimeoutException is the
 * normal long-poll read timeout -- failures 0,
 * poll-success, delay min(baseBackoffMs, 250) when
 * base > 0, re-poll. A connect timeout (message
 * contains "connect", case-insensitive -- fragile
 * string sniff, recorded not endorsed) is transient
 * per D-3. Poll timeout default 45000ms.
 * D-C517-5: configuration guards (hardened).
 * minHeldPollMs <= 0 would classify every immediate
 * 499/502 as idle and defeat D-1 entirely (Android
 * accepts it silently); Linux falls back to the
 * 5000 default. baseBackoffMs <= 0 stays exact
 * Android (zero delay, test/simulation mode) but is
 * never a shipped default. maxTransientFailures
 * <= 0 exits on the first failure (Android exact:
 * failures(1) >= max) -- pinned, not sanitised.
 * D-C517-6: remainder of PR #378, recorded exact,
 * unmirrored on Linux: (i) in-loop seed-capability
 * retries inside capsJob -- MAX_SEED_TRANSIENT_
 * RETRIES 15, SEED_FETCH_MAX_BACKOFF_MS 30000,
 * shift clamp(failures-1,0,5), offline pause resets
 * the counter, telemetry CAPS_FETCH_OFFLINE /
 * CAPS_FETCH_RETRY (attempt 1 and every 5th) /
 * CAPS_FETCH_EXHAUSTED, first-failure notice only
 * when no ErrorRecoveryManager; consumed seed never
 * re-POSTed, existing EventQueueGet reused; (ii)
 * permanent non-404/410 4xx seed error clears caps
 * + environment, CAPS_FETCH_GONE telemetry, clean
 * teardown + Disconnected notice (was: silent exit
 * or Error notice); caps start deferred until after
 * CONNECTED so an immediate permanent error cannot
 * tear down mid-connect; (iii) watchdog EventQueue
 * liveness -- DEFAULT_EVENT_QUEUE_STALE_TIMEOUT_MS
 * 90000, DEFAULT_MAX_EVENT_QUEUE_WATCHDOG_
 * RECOVERIES 2, inactive-or-stalled capsJob restart
 * preserving ack + single-use seed without
 * refreshing lastOk or resetting attempts, telemetry
 * EVENT_QUEUE_WATCHDOG_RECOVERY, escalation to
 * teardown + Disconnected past the recovery cap;
 * (iv) unrelated SharedTextureCacheCoordinator
 * maxUploadTimeBudgetNs plumbing (+2/+1 test) --
 * texture-budget surface, not this slice.
 * D-C517-7: Linux translation. The poll loop lives
 * in linkpoint-base behind the .so C ABI; the Qt6
 * shell never re-implements classification. Shell
 * duties: monotonic clock source, online signal
 * from NetworkManager (QNetworkInformation where
 * available) feeding the offline pause, status-
 * strip/diagnostics surfacing of last status +
 * consecutive failures + next backoff (read-only,
 * no user toggle -- Android exposes none), and
 * clean MAX_FAILURES/GONE handling as session
 * notices. Multi-window: one session, one poll
 * loop; windows observe, never each poll. No
 * Filament/Vulkan surface in this slice.
 *
 * Defects not copied: (a) minHeldPollMs <= 0
 * silently defeats the duration gate; (b) backoff
 * multiplication overflows for absurd bases;
 * (c) cap min(base*30,30000) shrinks below base
 * when base > 30000 (first delay < base) -- pinned
 * exact in formula, flagged; (d) connect-vs-read
 * timeout decided by exception-message substring;
 * (e) immediate read-timeout still re-polls after
 * only min(base,250)ms -- bounded, not gated like
 * 499/502; (f) elapsed includes full body read, so
 * a slow-drip error body can cross the held
 * threshold; (g) PR body claims seed retries are
 * unbounded ("instead of exiting after 3-attempt
 * cap") -- diff caps at 15, pinned exact.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::eqbackoff {

inline constexpr int kPr = 378;
inline constexpr const char* kMergeSha =
    "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c";
inline constexpr const char* kHeadSha =
    "607d996601ebdc56df7beb180bbf7d1b9c68efbb";
inline constexpr int64_t kDefaultMinHeldPollMs = 5000;
inline constexpr int64_t kMaxBackoffMs = 30000;
inline constexpr int64_t kDefaultBaseBackoffMs = 1000;
inline constexpr int64_t kPollTimeoutMs = 45000;
inline constexpr int kDefaultMaxTransientFailures = 15;
/* D-C517-6 remainder constants (recorded, unmirrored). */
inline constexpr int kMaxSeedTransientRetries = 15;
inline constexpr int64_t kSeedFetchMaxBackoffMs = 30000;
inline constexpr int64_t kStaleTimeoutMs = 90000;
inline constexpr int kMaxWatchdogRecoveries = 2;

/* D-C517-5: non-positive threshold falls back. */
inline int64_t sanitizeMinHeldPollMs(int64_t v) {
  return v > 0 ? v : kDefaultMinHeldPollMs;
}
inline int64_t elapsedMs(int64_t startMs, int64_t endMs) {
  return std::max<int64_t>(0, endMs - startMs);
}

enum class Outcome : int { Events = 0, IdleHeld = 1,
                           Gone = 2, Transient = 3 };
/* D-C517-1: duration-gated classification. `ok` is
 * the transport's ok flag (Android HttpResponse.ok),
 * never re-derived from the status here. */
inline Outcome classify(int status, bool ok,
                        int64_t elapsed,
                        int64_t minHeldPollMs =
                            kDefaultMinHeldPollMs) {
  if (status == 404 || status == 410)
    return Outcome::Gone;
  if ((status == 499 || status == 502) &&
      elapsed >= sanitizeMinHeldPollMs(minHeldPollMs))
    return Outcome::IdleHeld;
  if (!ok) return Outcome::Transient;
  return Outcome::Events;
}

/* D-C517-2: bounded exponential, saturating. */
inline int64_t satMul(int64_t a, int64_t b) {
  if (a <= 0 || b <= 0) return 0;
  if (a > INT64_MAX / b) return INT64_MAX;
  return a * b;
}
inline int64_t transientBackoffMs(int64_t baseBackoffMs,
                                  int failures) {
  if (baseBackoffMs <= 0) return 0;
  int shift = std::clamp(failures - 1, 0, 10);
  int64_t cap = std::min(satMul(baseBackoffMs, 30),
                         kMaxBackoffMs);
  return std::min(satMul(baseBackoffMs, int64_t{1} << shift),
                  cap);
}
/* D-C517-4: read-timeout re-poll delay. */
inline int64_t readTimeoutDelayMs(int64_t baseBackoffMs) {
  return baseBackoffMs > 0
             ? std::min(baseBackoffMs, int64_t{250})
             : 0;
}

enum class Action : int { Repoll = 0, ExitGone = 1,
                          ExitMaxFailures = 2 };
struct Step {
  Action action = Action::Repoll;
  int failures = 0;
  int64_t delayMs = 0;
  bool pollSuccess = false;
  bool transientSignal = false;
};
/* D-C517-3: failure accounting state machine. */
struct Supervisor {
  int failures = 0;
  int maxTransientFailures = kDefaultMaxTransientFailures;
  int64_t baseBackoffMs = kDefaultBaseBackoffMs;
  Step onOutcome(Outcome o) {
    Step s;
    switch (o) {
      case Outcome::Gone:
        s.action = Action::ExitGone; break;
      case Outcome::Events:
      case Outcome::IdleHeld:
        failures = 0; s.pollSuccess = true; break;
      case Outcome::Transient:
        return onTransient();
    }
    s.failures = failures;
    return s;
  }
  Step onTransient() {
    Step s;
    failures++;
    s.failures = failures;
    s.transientSignal = true;
    if (failures >= maxTransientFailures) {
      s.action = Action::ExitMaxFailures;
      return s;
    }
    s.delayMs = transientBackoffMs(baseBackoffMs, failures);
    return s;
  }
  /* D-C517-4: read timeout = success + short delay;
   * connect timeout = transient. */
  Step onSocketTimeout(bool connectTimeout) {
    if (connectTimeout) return onTransient();
    Step s;
    failures = 0;
    s.failures = 0;
    s.pollSuccess = true;
    s.delayMs = readTimeoutDelayMs(baseBackoffMs);
    return s;
  }
  /* Offline pause: budget never consumed offline. */
  void onOfflineWaited() { failures = 0; }
};

inline std::vector<std::string> telemetryCodes() {
  return {"CAPS_FETCH_OFFLINE", "CAPS_FETCH_RETRY",
          "CAPS_FETCH_EXHAUSTED", "CAPS_FETCH_GONE",
          "EVENT_QUEUE_WATCHDOG_RECOVERY"};
}
inline bool planOk(bool durationGated, bool backoffBounded,
                   bool offlineSafe, bool monotonicClock,
                   bool ackPreserved, bool remainderRecorded,
                   bool diagnosticsOnly, bool singlePollLoop,
                   bool guardsHardened, bool noUserToggle) {
  return durationGated && backoffBounded && offlineSafe &&
         monotonicClock && ackPreserved &&
         remainderRecorded && diagnosticsOnly &&
         singlePollLoop && guardsHardened && noUserToggle;
}
}  // namespace linkpoint::eqbackoff
