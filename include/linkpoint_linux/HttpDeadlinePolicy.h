/* HttpDeadlinePolicy — mirror cycle 746.
 * Origin: Android 33059635..4d898205 = 2c/4f
 * (16c53341 "HTTP deadline: count IO queueing,
 * eager TLS factory" — the only production
 * change; 4d898205 deterministic-waits test
 * fixes for UI-sound cooldown buckets and the
 * gesture picker idle wait), translated to
 * Linux parameters: Qt6 desktop, mouse+keyboard,
 * multi-window panes over the base
 * linuxX64/linuxArm64 C ABI. No protocol
 * behaviour invented: this only governs how a
 * caller-supplied HTTP timeout budget is spent;
 * transport/TLS themselves arrive from base/Qt.
 *
 * D-C746-1 deadline starts at submission, before
 *   IO-pool queueing: queue wait is caller-
 *   visible latency and consumes the budget.
 *   A deadline computed inside the dispatched
 *   work silently extends timeoutMs by however
 *   long the request waited for a thread.
 *   Expired before dispatch starts: timeout,
 *   no socket/TLS work begun. timeoutMs <= 0
 *   means unbounded (Android Long.MAX_VALUE).
 * D-C746-2 TLS factory/context resolved eagerly
 *   at client construction, outside any request
 *   deadline, and reused: one-time provider /
 *   trust-store init is blocking work no socket
 *   timeout can bound, so the first request must
 *   never pay it inside its budget. A client
 *   whose factory failed to resolve refuses
 *   distinctly (not as a timeout).
 * D-C746-3 every phase (connect, TLS handshake,
 *   read, redirect hop) arms only the REMAINING
 *   budget at phase start — never a fresh full
 *   timeout per phase. Remaining clamps at 0;
 *   at/after the deadline the phase does not
 *   start. Monotonic clock only; a backwards
 *   reading never extends the budget.
 * D-C746-4 consumer + deterministic proof: Qt
 *   objectName + localization KEY only, polite
 *   AT-SPI timeout announce, no focus steal,
 *   Esc/cancel stays with the owning pane;
 *   counters submitted/queue-expired/timeouts/
 *   factory-refused; teardown clears + refuses.
 *   Verification vectors inject the monotonic
 *   clock (no wall-clock sleeps); a stalled-
 *   handshake proof uses a 1000 ms budget with
 *   a 2x ceiling and a >= budget/2 lower bound,
 *   so an instant unrelated error cannot pass
 *   as a deadline timeout (Android 16c53341).
 * Defects not copied: deadline computed inside
 * IO dispatch (queueing extends budget); first-
 * use TLS factory init inside a request; full
 * timeout re-armed per phase/redirect; instant
 * error masquerading as deadline timeout;
 * shared-bucket/unbounded-idle test coupling
 * (Android 4d898205) in Linux harnesses.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

namespace linkpoint::httpdeadline {

inline constexpr int kCycle = 746;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kTestBudgetMs = 1000;
inline constexpr int64_t kTestCeilingMultiple = 2;
inline constexpr const char* kStatusObjectName =
    "http_deadline_status";
inline constexpr const char* kStatusKey =
    "shell.net.http_deadline_status";

inline int64_t saturatingAdd(int64_t a, int64_t b) {
  if (b > 0 &&
      a > std::numeric_limits<int64_t>::max() - b)
    return std::numeric_limits<int64_t>::max();
  if (b < 0 &&
      a < std::numeric_limits<int64_t>::min() - b)
    return std::numeric_limits<int64_t>::min();
  return a + b;
}

struct Deadline {
  bool bounded = false;
  int64_t submittedMs = 0;
  int64_t timeoutMs = 0;
  int64_t deadlineMs =
      std::numeric_limits<int64_t>::max();
};

/* D-C746-1: call at submission, before queueing. */
inline Deadline makeDeadline(int64_t submittedMs,
                             int64_t timeoutMs) {
  Deadline d;
  d.submittedMs = submittedMs;
  d.timeoutMs = timeoutMs;
  d.bounded = timeoutMs > 0;
  d.deadlineMs = d.bounded
      ? saturatingAdd(submittedMs, timeoutMs)
      : std::numeric_limits<int64_t>::max();
  return d;
}

inline bool expired(const Deadline& d, int64_t nowMs) {
  return d.bounded && nowMs >= d.deadlineMs;
}

/* Remaining budget; unbounded = int64 max,
 * expired = 0, backwards clock never extends
 * past the original timeout. */
inline int64_t remainingMs(const Deadline& d,
                           int64_t nowMs) {
  if (!d.bounded)
    return std::numeric_limits<int64_t>::max();
  if (nowMs >= d.deadlineMs) return 0;
  return std::min(d.deadlineMs - nowMs, d.timeoutMs);
}

/* Queue wait charged against the budget. */
inline int64_t queueWaitMs(const Deadline& d,
                           int64_t dispatchMs) {
  return std::max<int64_t>(0, dispatchMs - d.submittedMs);
}

/* D-C746-3: arm a phase with remaining only,
 * clamped to a socket-timeout-sized int32. */
inline int32_t phaseTimeoutMs(const Deadline& d,
                              int64_t nowMs) {
  const int64_t r = remainingMs(d, nowMs);
  return static_cast<int32_t>(std::min<int64_t>(
      r, std::numeric_limits<int32_t>::max()));
}

/* D-C746-4 proof shape: elapsed must prove the
 * wait (>= budget/2) and respect the ceiling. */
inline bool stalledProofOk(int64_t elapsedMs,
                           int64_t budgetMs) {
  return budgetMs > 0 && elapsedMs >= budgetMs / 2 &&
         elapsedMs < budgetMs * kTestCeilingMultiple;
}

inline bool httpDeadlineOk746() {
  return kCycle == 746 && kDecisions == 4 &&
         kTestBudgetMs == 1000 &&
         kTestCeilingMultiple == 2;
}

enum class Begin : int {
  kProceed = 0,
  kQueueExpired = 1,    /* D-C746-1 */
  kFactoryNotReady = 2, /* D-C746-2, not timeout */
  kTornDown = 3,
};

class Policy {
 public:
  /* D-C746-2: factoryResolvedAtConstruction is
   * the eager TLS factory/context resolution,
   * done before any request exists. */
  explicit Policy(bool factoryResolvedAtConstruction)
      : factoryReady_(factoryResolvedAtConstruction) {}

  Begin begin(const Deadline& d, int64_t dispatchMs) {
    if (tornDown_) return Begin::kTornDown;
    ++submitted_;
    if (!factoryReady_) {
      ++factoryRefused_;
      return Begin::kFactoryNotReady;
    }
    if (expired(d, dispatchMs)) {
      ++queueExpired_;
      ++timeouts_;
      return Begin::kQueueExpired;
    }
    return Begin::kProceed;
  }

  /* A phase that finds no remaining budget is a
   * deadline timeout, counted once per call. */
  bool phaseMayStart(const Deadline& d, int64_t nowMs) {
    if (tornDown_) return false;
    if (expired(d, nowMs)) {
      ++timeouts_;
      return false;
    }
    return true;
  }

  bool factoryReady() const { return factoryReady_; }
  int64_t submitted() const { return submitted_; }
  int64_t queueExpired() const { return queueExpired_; }
  int64_t timeouts() const { return timeouts_; }
  int64_t factoryRefused() const {
    return factoryRefused_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    submitted_ = queueExpired_ = timeouts_ =
        factoryRefused_ = 0;
    tornDown_ = true;
  }

 private:
  bool factoryReady_;
  bool tornDown_ = false;
  int64_t submitted_ = 0, queueExpired_ = 0;
  int64_t timeouts_ = 0, factoryRefused_ = 0;
};

}  // namespace linkpoint::httpdeadline
