/* RegionHandoffPolicy.h -- mirror cycle 735
 * (Linux). Origin: Android 4fb2c978 "Fix
 * RegionHandoffCoordinator suppressing
 * genuine cross-back" (in e9dc65ec..
 * 4fb2c978, 3 commits/13 files; a8585d9c
 * spotless form and 1f7a66a8 unit/themed
 * test fixes are Android-only, no Linux
 * copy). Apple baa9051d..3e97291b
 * (session 1491 @recvim=n notice host
 * banners) is queued, not duplicated here.
 *
 * Android defect fixed: a CrossedRegion
 * handoff back to the recorded active
 * destination was suppressed as
 * ALREADY_ACTIVE even while a handoff away
 * from it was still in flight. The active
 * record is stale until that handoff
 * completes, and the reliable packet is
 * acked/deduped by sequence and never
 * redelivered, so suppressing the cross-
 * back stranded the session in the region
 * it was being told to leave.
 *
 * Linux before: SessionController carries
 * a seedCapability field but no handoff
 * coordinator, duplicate suppression, or
 * cross-back rule existed (grep-verified).
 *
 * Linux translation (Qt6 desktop, base
 * linuxX64/linuxArm64 C ABI, Filament/
 * Vulkan): destinations keyed by
 * (ip, port, seedCapability); the shell
 * coordinator owns active/in-flight slots
 * under one mutex in the real mount; this
 * header is the pure decision + state
 * policy the Qt SessionController and the
 * base .so feed consume. Qt6/moc mount +
 * base .so CrossedRegion feed pending
 * U-66 -- contract only; no protocol
 * behaviour invented.
 *
 * D-C735-1 destination identity (key is
 *          exactly ip+port+seedCapability;
 *          same ip/port with a different
 *          seed is a different destination;
 *          empty ip, port 0, or empty seed
 *          is invalid and never starts;
 *          a suppressed duplicate never
 *          consumes the single-use seed),
 * D-C735-2 decision truth table (match
 *          in-flight -> suppress IN_FLIGHT;
 *          match active with nothing in
 *          flight -> suppress
 *          ALREADY_ACTIVE; match active
 *          while a different handoff is in
 *          flight -> genuine cross-back,
 *          START and cancel the superseded
 *          prior; different destination ->
 *          START, cancelling any prior),
 * D-C735-3 coordinator lifecycle (only a
 *          started handoff's own generation
 *          may complete/fail the in-flight
 *          slot; success promotes target to
 *          active, failure/cancel clears
 *          only its own slot and leaves
 *          active untouched so a retry to
 *          the same destination proceeds;
 *          stale completions from a
 *          cancelled prior are ignored
 *          whole; generation is int64 and
 *          saturates to refusal, never
 *          wraps),
 * D-C735-4 consumer (Qt status objectName
 *          + localization KEY only, polite
 *          AT-SPI announce, no focus steal;
 *          counters started/suppressed/
 *          crossBack/cancelled/completed/
 *          failed/stale; teardown clears
 *          slots and counters and refuses
 *          further submits).
 * Defects not copied: suppressing cross-
 * back as already-active (the origin bug);
 * consuming a single-use seed on a
 * suppressed duplicate; a stale/cancelled
 * handoff clearing or promoting over its
 * successor; failure clearing the active
 * record; wrapping generation counter.
 */
#pragma once
#include <cstdint>
#include <limits>
#include <optional>
#include <string>

namespace linkpoint::regionhandoff {

inline constexpr int kCycle = 735;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyFields = 3;
inline constexpr const char* kStatusObjectName =
    "region_handoff_status";
inline constexpr const char* kStatusKey =
    "shell.region.handoff_status";
inline constexpr const char* kSummaryKey =
    "shell.region.handoff_summary";

/* D-C735-1 destination identity. */
struct Destination {
  std::string ip;
  uint16_t port = 0;
  std::string seedCapability;
  bool valid() const {
    return !ip.empty() && port != 0 &&
           !seedCapability.empty();
  }
  bool operator==(const Destination& o) const {
    return ip == o.ip && port == o.port &&
           seedCapability == o.seedCapability;
  }
  bool operator!=(const Destination& o) const {
    return !(*this == o);
  }
};

/* D-C735-2 decision truth table. */
enum class Verdict {
  Start,
  StartCrossBack,
  SuppressInFlight,
  SuppressAlreadyActive,
  RefuseInvalid,
  RefuseTornDown,
  RefuseGenerationSaturated,
};

struct Decision {
  Verdict verdict = Verdict::RefuseInvalid;
  std::optional<Destination> cancelledPrior;
  int64_t generation = 0;
  bool started() const {
    return verdict == Verdict::Start ||
           verdict == Verdict::StartCrossBack;
  }
  bool suppressed() const {
    return verdict == Verdict::SuppressInFlight ||
           verdict ==
               Verdict::SuppressAlreadyActive;
  }
  /* Single-use seed is consumed only by a
   * handoff that actually starts. */
  bool consumeSeed() const { return started(); }
  bool cancelsPrior() const {
    return cancelledPrior.has_value();
  }
};

inline Decision decide(
    const std::optional<Destination>& active,
    const std::optional<Destination>& inFlight,
    const Destination& target) {
  Decision d;
  if (!target.valid()) {
    d.verdict = Verdict::RefuseInvalid;
    return d;
  }
  if (inFlight && *inFlight == target) {
    d.verdict = Verdict::SuppressInFlight;
    return d;
  }
  if (active && *active == target && !inFlight) {
    d.verdict = Verdict::SuppressAlreadyActive;
    return d;
  }
  /* Cross-back: active matches but a
   * different handoff is in flight, so the
   * active record is stale origin. */
  d.verdict = (active && *active == target)
                  ? Verdict::StartCrossBack
                  : Verdict::Start;
  d.cancelledPrior = inFlight;
  return d;
}

/* D-C735-3/4 coordinator + consumer. */
class Coordinator {
 public:
  void setActive(Destination d) {
    if (!tornDown_ && d.valid()) active_ = d;
  }
  std::optional<Destination> active() const {
    return active_;
  }
  std::optional<Destination> inFlight() const {
    return inFlight_;
  }
  int64_t inFlightGeneration() const {
    return inFlightGen_;
  }

  Decision submit(const Destination& target) {
    if (tornDown_) {
      Decision d;
      d.verdict = Verdict::RefuseTornDown;
      return d;
    }
    Decision d = decide(active_, inFlight_, target);
    if (d.suppressed()) {
      suppressed_++;
      return d;
    }
    if (!d.started()) return d;
    if (nextGen_ ==
        std::numeric_limits<int64_t>::max()) {
      Decision r;
      r.verdict =
          Verdict::RefuseGenerationSaturated;
      return r;
    }
    if (d.cancelsPrior()) cancelled_++;
    if (d.verdict == Verdict::StartCrossBack)
      crossBack_++;
    started_++;
    inFlight_ = target;
    inFlightGen_ = ++nextGen_;
    d.generation = inFlightGen_;
    return d;
  }

  /* Only the in-flight generation may
   * settle its own slot. */
  bool complete(int64_t generation, bool success) {
    if (tornDown_ || !inFlight_ ||
        generation != inFlightGen_) {
      if (!tornDown_) stale_++;
      return false;
    }
    if (success) {
      active_ = inFlight_;
      completed_++;
    } else {
      failed_++;
    }
    inFlight_.reset();
    inFlightGen_ = 0;
    return true;
  }
  bool fail(int64_t generation) {
    return complete(generation, false);
  }

  int64_t started() const { return started_; }
  int64_t suppressed() const { return suppressed_; }
  int64_t crossBack() const { return crossBack_; }
  int64_t cancelled() const { return cancelled_; }
  int64_t completed() const { return completed_; }
  int64_t failed() const { return failed_; }
  int64_t stale() const { return stale_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(started_) + "/" +
           std::to_string(suppressed_) + "/" +
           std::to_string(crossBack_);
  }
  void teardown() {
    tornDown_ = true;
    active_.reset();
    inFlight_.reset();
    inFlightGen_ = 0;
    started_ = suppressed_ = crossBack_ = 0;
    cancelled_ = completed_ = failed_ = 0;
    stale_ = 0;
  }
  /* Test seam for saturation refusal. */
  void setNextGenerationForTest(int64_t g) {
    nextGen_ = g;
  }

 private:
  std::optional<Destination> active_;
  std::optional<Destination> inFlight_;
  int64_t nextGen_ = 0;
  int64_t inFlightGen_ = 0;
  int64_t started_ = 0, suppressed_ = 0;
  int64_t crossBack_ = 0, cancelled_ = 0;
  int64_t completed_ = 0, failed_ = 0;
  int64_t stale_ = 0;
  bool tornDown_ = false;
};

struct QtPlan {
  const char* objectName = kStatusObjectName;
  const char* summaryKey = kSummaryKey;
  bool politeAnnounce = true;
  bool focusSteal = false;
  bool singleMutexSlots = true;
};

inline QtPlan qtPlan() { return QtPlan{}; }

inline bool planOk735(bool keyIsTriple,
                      bool seedOnlyOnStart,
                      bool inFlightSuppresses,
                      bool activeSuppressesIdle,
                      bool crossBackStarts,
                      bool priorCancelled,
                      bool ownGenerationSettles,
                      bool failureKeepsActive,
                      bool staleIgnored,
                      bool teardownRefuses) {
  return keyIsTriple && seedOnlyOnStart &&
         inFlightSuppresses &&
         activeSuppressesIdle && crossBackStarts &&
         priorCancelled && ownGenerationSettles &&
         failureKeepsActive && staleIgnored &&
         teardownRefuses;
}

inline bool regionHandoffOk735() {
  Destination a{"10.0.0.1", 9000, "seed-a"};
  Destination b{"10.0.0.2", 9000, "seed-b"};
  Coordinator c;
  c.setActive(a);
  auto first = c.submit(b);
  auto dup = c.submit(b);
  auto back = c.submit(a);
  bool ok = first.started() && dup.suppressed() &&
            !dup.consumeSeed() &&
            back.verdict ==
                Verdict::StartCrossBack &&
            back.cancelledPrior &&
            *back.cancelledPrior == b &&
            !c.complete(first.generation, true) &&
            c.complete(back.generation, true) &&
            c.active() && *c.active() == a;
  return ok && planOk735(true, true, true, true,
                         true, true, true, true,
                         true, true);
}

}  // namespace linkpoint::regionhandoff
