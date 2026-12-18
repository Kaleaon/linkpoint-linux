/* RlvaStandTeleportPolicy.h -- mirror
 * cycle 724 (Linux). Android
 * 9992110a..937ba33d is a 217-commit
 * Stitch burst; genuine contract
 * mirrored: 3f9383f5 "Enforce RLVa
 * @standtp=n by centralizing stand
 * origin state in RlvaEngine" plus
 * 814bffb3 "Track RLVa forced sit
 * origin in PendingSitRequest".
 * Linux had no standtp anywhere
 * (grep-verified).
 *
 * Android contract: RlvaEngine keeps
 * one pre-sit stand origin (region
 * handle + local xyz), recorded
 * first-wins (seat-to-seat switches
 * keep the initial standing spot),
 * rejected for handle 0 / non-finite
 * coords. Consuming always clears
 * it and yields a ForceTeleport only
 * while @standtp=n is active.
 * Pre-sit capture prefers the live
 * unparented position, then the last
 * tracked unparented position (its
 * handle, falling back to current),
 * then self/agent position. Stand-up
 * (explicit or sim-observed unparent
 * outside crossing grace / initial-
 * sit wait) consumes only when the
 * avatar was object-seated, and a
 * triggered return teleport
 * suppresses ground-sit-after-stand.
 * A timed-out object sit and a full
 * seated-state clear drop the origin
 * without teleporting. A forced sit
 * (@sit:<uuid>=force) carries
 * rlvaForced through request ->
 * autopilot so the seat switch is
 * not refused by @unsit=n; a manual
 * switch while seated still is.
 *
 * Linux translation (Qt6 desktop):
 * Stand button / keyboard stand key
 * and sit menu actions route through
 * this policy; the return teleport
 * is dispatched to the base .so
 * session (U-66), never invented
 * locally. Notice key surfaces via
 * AT-SPI polite status. Counted
 * outcomes, never silent.
 *
 * Defects not copied: D1 consume
 * silently discards the origin when
 * @standtp lifts first (Linux counts
 * discarded origins); D2 forced-sit
 * bypass is invisible (Linux counts
 * bypasses); D3 origin capture
 * fallback can record a seated
 * position with no marker (Linux
 * tags the capture source).
 *
 * D-C724-1 origin store (first-wins,
 *          validation, consume rules),
 * D-C724-2 pre-sit capture resolution
 *          + last-unparented tracking,
 * D-C724-3 stand transitions (explicit
 *          + sim-observed, suppression,
 *          timeout/clear drops),
 * D-C724-4 forced-sit origin, consumer
 *          counters/status/teardown.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

#include "linkpoint_linux/RlvaEngine.h"

namespace linkpoint::rlvastandtp {

inline constexpr int kCycle = 724;
inline constexpr int kDecisions = 4;
inline constexpr int kCaptureSources = 3;
inline constexpr const char* kStatusObjectName =
    "rlva_stand_teleport_status";
inline constexpr const char* kStatusKey =
    "shell.rlva.rlva_stand_teleport_status";
inline constexpr const char* kUnsitNoticeKey =
    "rlva_unsit_restricted_notice";

struct StandVec3 { float x = 0, y = 0, z = 0; };
struct StandOrigin {
  int64_t regionHandle = 0;
  StandVec3 local;
};
inline bool finite(StandVec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) &&
         std::isfinite(v.z);
}
inline bool requiresStandTeleport(
    const rlva::Engine& e) {
  return e.isRestricted("standtp");
}

/* D-C724-1. */
struct OriginStore {
  std::optional<StandOrigin> origin;
  /* First-wins: true only when stored. */
  bool record(int64_t handle, StandVec3 pos) {
    if (handle == 0 || !finite(pos)) return false;
    if (origin) return false;
    origin = StandOrigin{handle, pos};
    return true;
  }
  void clear() { origin.reset(); }
  /* Always clears; teleport only if
   * @standtp=n currently active. */
  std::optional<StandOrigin> consume(
      const rlva::Engine& e) {
    auto taken = origin;
    origin.reset();
    if (!taken || !requiresStandTeleport(e))
      return std::nullopt;
    return taken;
  }
};

/* D-C724-2. */
enum class CaptureSource {
  None, LiveUnparented, LastUnparented, Fallback
};
struct CaptureInputs {
  bool selfPresent = false;
  bool selfParented = false;
  std::optional<StandVec3> selfWorldPos;
  std::optional<StandVec3> lastUnparentedPos;
  int64_t lastUnparentedHandle = 0;
  std::optional<StandVec3> agentPos;
  int64_t currentHandle = 0;
};
struct CaptureResult {
  CaptureSource source = CaptureSource::None;
  bool recorded = false;
};
inline CaptureResult capturePreSitOrigin(
    OriginStore& store, const CaptureInputs& in) {
  CaptureResult r;
  std::optional<StandVec3> pos;
  int64_t handle = in.currentHandle;
  if (in.selfPresent && !in.selfParented &&
      in.selfWorldPos) {
    pos = in.selfWorldPos;
    r.source = CaptureSource::LiveUnparented;
  } else if (in.lastUnparentedPos) {
    pos = in.lastUnparentedPos;
    if (in.lastUnparentedHandle != 0)
      handle = in.lastUnparentedHandle;
    r.source = CaptureSource::LastUnparented;
  } else {
    pos = in.selfWorldPos ? in.selfWorldPos
                          : in.agentPos;
    if (pos) r.source = CaptureSource::Fallback;
  }
  if (pos && handle != 0)
    r.recorded = store.record(handle, *pos);
  if (!r.recorded && !store.origin)
    r.source = CaptureSource::None;
  return r;
}
/* Track last unparented spot from sim
 * updates; parented/absent never moves it. */
inline bool trackUnparented(
    CaptureInputs& in, bool selfPresent,
    bool parented, std::optional<StandVec3> pos,
    int64_t currentHandle) {
  if (!selfPresent || parented || !pos) return false;
  in.lastUnparentedPos = pos;
  in.lastUnparentedHandle = currentHandle;
  return true;
}

/* D-C724-3. */
struct SitTransitionState {
  OriginStore store;
  bool wasObjectSeated = false;
  bool pendingGroundSitAfterStand = false;
  CaptureInputs capture;
};
inline bool detectWasObjectSeated(
    bool wasFlag, bool seated, bool groundSitting,
    bool pendingObject, bool parented) {
  return wasFlag || (seated && !groundSitting) ||
         pendingObject || parented;
}
struct StandResult {
  bool teleportTriggered = false;
  std::optional<StandOrigin> teleport;
};
/* Explicit stand-up. */
inline StandResult standUp(
    SitTransitionState& s, const rlva::Engine& e,
    bool seated, bool groundSitting,
    bool pendingObject, bool parented) {
  StandResult r;
  const bool was = detectWasObjectSeated(
      s.wasObjectSeated, seated, groundSitting,
      pendingObject, parented);
  s.wasObjectSeated = false;
  if (was) r.teleport = s.store.consume(e);
  r.teleportTriggered = r.teleport.has_value();
  return r;
}
/* Ground-sit-after-stand is armed only
 * when no return teleport fired. */
inline bool armGroundSitAfterStand(
    SitTransitionState& s, const StandResult& r) {
  s.pendingGroundSitAfterStand =
      !r.teleportTriggered;
  return s.pendingGroundSitAfterStand;
}
/* Sim-observed parented -> unparented.
 * Returns teleport when consumed. */
inline StandResult observeParenting(
    SitTransitionState& s, const rlva::Engine& e,
    bool parented, bool crossingGrace,
    bool awaitingInitialObjectSit,
    const CaptureInputs& captureIn) {
  StandResult r;
  if (parented) {
    if (!s.wasObjectSeated) {
      capturePreSitOrigin(s.store, captureIn);
      s.wasObjectSeated = true;
    }
    return r;
  }
  if (!crossingGrace &&
      !awaitingInitialObjectSit &&
      s.wasObjectSeated) {
    s.wasObjectSeated = false;
    r.teleport = s.store.consume(e);
    r.teleportTriggered = r.teleport.has_value();
    if (r.teleportTriggered)
      s.pendingGroundSitAfterStand = false;
  }
  return r;
}
inline void onObjectSitTimeout(
    SitTransitionState& s, bool pendingObject,
    bool parented) {
  if (pendingObject && !s.wasObjectSeated &&
      !parented)
    s.store.clear();
}
inline void onClearSeatedState(
    SitTransitionState& s) {
  s.wasObjectSeated = false;
  s.store.clear();
}
inline void onSessionReset(SitTransitionState& s) {
  s.capture.lastUnparentedPos.reset();
  s.capture.lastUnparentedHandle = 0;
  s.pendingGroundSitAfterStand = false;
}

/* D-C724-4. Forced-sit origin. */
struct PendingSit {
  bool rlvaForced = false;
  bool awaitingAutoPilot = false;
};
inline PendingSit makePendingSit(bool rlvaForced) {
  return PendingSit{rlvaForced, false};
}
inline PendingSit toAutoPilot(PendingSit p) {
  p.awaitingAutoPilot = true;
  return p;  /* rlvaForced preserved */
}
enum class SeatSwitch { Proceed, RefusedUnsit };
inline SeatSwitch seatSwitchDecision(
    const rlva::Engine& e, bool seated,
    bool rlvaForced) {
  if (seated && !rlvaForced && !e.canUnsit())
    return SeatSwitch::RefusedUnsit;
  return SeatSwitch::Proceed;
}

inline bool rlvaStandTpOk724() {
  rlva::Engine e(true);
  OriginStore store;
  if (!store.record(7, StandVec3{1, 2, 3})) return false;
  if (store.record(8, StandVec3{9, 9, 9})) return false;
  if (store.consume(e)) return false;  /* no standtp */
  if (store.origin) return false;      /* cleared */
  e.processCommand("o1", "Collar", "@standtp=n");
  if (!requiresStandTeleport(e)) return false;
  if (!store.record(7, StandVec3{1, 2, 3})) return false;
  auto tp = store.consume(e);
  if (!tp || tp->regionHandle != 7 ||
      tp->local.x != 1.0f)
    return false;
  if (store.origin) return false;
  e.processCommand("o1", "Collar", "@unsit=n");
  if (seatSwitchDecision(e, true, true) !=
      SeatSwitch::Proceed)
    return false;
  if (seatSwitchDecision(e, true, false) !=
      SeatSwitch::RefusedUnsit)
    return false;
  return true;
}

class RlvaStandTpConsumer {
 public:
  bool record(OriginStore& s, int64_t h, StandVec3 p) {
    if (tornDown_) return false;
    const bool ok = s.record(h, p);
    if (ok) ++recorded_;
    else ++recordRefused_;
    return ok;
  }
  StandResult stand(SitTransitionState& s,
                    const rlva::Engine& e,
                    bool seated, bool ground,
                    bool pendingObject,
                    bool parented) {
    if (tornDown_) return StandResult{};
    const bool hadOrigin = s.store.origin.has_value();
    StandResult r = standUp(s, e, seated, ground,
                            pendingObject, parented);
    if (r.teleportTriggered) ++teleports_;
    else if (hadOrigin && !s.store.origin)
      ++discarded_;
    return r;
  }
  SeatSwitch seatSwitch(const rlva::Engine& e,
                        bool seated, bool forced) {
    if (tornDown_) return SeatSwitch::RefusedUnsit;
    auto d = seatSwitchDecision(e, seated, forced);
    if (d == SeatSwitch::RefusedUnsit) ++refusedUnsit_;
    else if (seated && forced && !e.canUnsit())
      ++forcedBypasses_;
    return d;
  }
  int recorded() const { return recorded_; }
  int recordRefused() const { return recordRefused_; }
  int teleports() const { return teleports_; }
  int discarded() const { return discarded_; }
  int refusedUnsit() const { return refusedUnsit_; }
  int forcedBypasses() const { return forcedBypasses_; }
  bool tornDown() const { return tornDown_; }
  const char* status() const {
    return tornDown_ ? "torn_down" : "ready";
  }
  void teardown() {
    tornDown_ = true;
    recorded_ = recordRefused_ = teleports_ =
        discarded_ = refusedUnsit_ =
            forcedBypasses_ = 0;
  }
 private:
  bool tornDown_ = false;
  int recorded_ = 0, recordRefused_ = 0;
  int teleports_ = 0, discarded_ = 0;
  int refusedUnsit_ = 0, forcedBypasses_ = 0;
};

inline bool planOk724(bool firstWins, bool validation,
                      bool consumeClears,
                      bool captureOrder,
                      bool standConsumes,
                      bool groundSuppressed,
                      bool timeoutDrops,
                      bool forcedBypass, bool qtMount,
                      bool teardownRefuses) {
  return firstWins && validation && consumeClears &&
         captureOrder && standConsumes &&
         groundSuppressed && timeoutDrops &&
         forcedBypass && qtMount && teardownRefuses;
}

}  // namespace linkpoint::rlvastandtp
