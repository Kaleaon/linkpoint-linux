/* Mirror cycle 641: Android 448af79a..15918e72
 * (15918e72 fix(renderer): suppress
 * ApplySharedPref lint on crash-marker commit
 * #856 -- the marker deliberately uses
 * synchronous commit() so it survives a native
 * Filament crash; annotation only, +2/-0, no
 * behaviour change). Qt-free contract, Linux
 * desktop parameters (C++ Qt6, QSettings,
 * Filament Vulkan over linkpoint-base linux
 * .so C ABI) -- translation, never copy: Qt
 * has no ApplySharedPref lint to suppress, so
 * the Linux leg is the durability audit the
 * annotation names. Qt/.so proof pending U-66.
 *
 * Linux gaps found in the c640 Qt consumer:
 * (1) startup recovery removed a stale or
 *     malformed marker WITHOUT QSettings::sync
 *     when it did not also revert the opt-in --
 *     a crash before Qt flushed would resurrect
 *     the marker, and a stale valid marker
 *     resurrecting after the user re-enabled
 *     the opt-in would falsely auto-revert it;
 * (2) the opt-in toggle persisted setValue
 *     unsynced whenever no marker was present
 *     to clear -- switching the opt-in off (or
 *     on) could be lost to the very crash the
 *     marker exists for, resurrecting the old
 *     opt-in on next launch;
 * (3) no verdict for a failed sync: a marker
 *     that is not durable must not gate a
 *     native attempt, or the crash loop the
 *     marker prevents comes back silently.
 *
 * D-C641-1 startup: any startup mutation
 * (marker clear, opt-in revert, or both) is
 * followed by exactly one sync; no mutation,
 * no sync (never write on a clean launch).
 * D-C641-2 toggle: every opt-in toggle syncs,
 * marker or not; switching off also clears
 * any marker in the same sync.
 * D-C641-3 begin: marker write + sync BEFORE
 * native creation, and the attempt proceeds
 * only if the sync is durable -- sync failure
 * falls back to the proven engine with a
 * banner, never an unmarked native attempt.
 * D-C641-4 verdicts: startup/toggle/complete
 * sync failure keeps the in-memory decision
 * for this launch (proven after recovery,
 * toggled value shown) and surfaces the
 * failure; it never reverts in-memory state
 * to match a stale file, and a later launch
 * re-derives from whatever actually persisted.
 */
#pragma once
#include <string>

#include "linkpoint_linux/RenderAttemptRecoveryPolicy.h"

namespace linkpoint::renderdurability {

inline constexpr int kCycle = 641;
inline constexpr const char* kOriginSha =
    "15918e72da5b";

enum class Op : int {
  Startup = 0, OptInToggle = 1,
  Begin = 2, Complete = 3
};

struct DurablePlan {
  bool writeOptIn = false;
  bool optInValue = false;
  bool writeMarker = false;
  bool clearMarker = false;
  std::string markerValue;
  bool sync = false; /* exactly one, after writes */
  bool syncBeforeNative = false;
  bool proceedOnlyIfSyncOk = false;
};

/* D-C641-1: startup mutation always syncs. */
inline DurablePlan planStartupDurable(
    const std::string& marker, bool persistedOptIn,
    renderattempt::Tier tier) {
  const auto s = renderattempt::planStartup(
      marker, persistedOptIn, tier);
  DurablePlan p;
  p.clearMarker = s.clearMarker;
  p.writeOptIn = s.recover;
  p.optInValue = s.optInAfter;
  p.sync = p.clearMarker || p.writeOptIn;
  return p;
}

/* D-C641-2: toggle always syncs. */
inline DurablePlan planOptInToggle(
    bool enabled, const std::string& marker) {
  DurablePlan p;
  p.writeOptIn = true;
  p.optInValue = enabled;
  p.clearMarker =
      renderattempt::optInSwitched(enabled, marker)
          .clear;
  p.sync = true;
  return p;
}

/* D-C641-3: unmarked native attempt never runs. */
inline DurablePlan planBeginDurable(
    renderattempt::Engine selected) {
  const auto a = renderattempt::beginAttempt(selected);
  DurablePlan p;
  p.writeMarker = a.write;
  p.markerValue = a.value;
  p.sync = a.sync;
  p.syncBeforeNative = a.write;
  p.proceedOnlyIfSyncOk = a.write;
  return p;
}

inline DurablePlan planCompleteDurable(
    const std::string& marker) {
  const auto a = renderattempt::completeAttempt(marker);
  DurablePlan p;
  p.clearMarker = a.clear;
  p.sync = a.sync;
  return p;
}

/* D-C641-3/4: what a sync result means. */
struct SyncVerdict {
  bool durable = false;
  bool proceedNative = false;
  bool useProven = false;
  bool banner = false;
  bool surfaceFailure = false;
  bool keepInMemoryDecision = false;
};
inline SyncVerdict syncVerdict(Op op, bool syncOk) {
  SyncVerdict v;
  v.durable = syncOk;
  if (syncOk) {
    v.proceedNative = op == Op::Begin;
    return v;
  }
  v.surfaceFailure = true;
  if (op == Op::Begin) {
    /* No durable marker: no native attempt. */
    v.useProven = true;
    v.banner = true;
  } else {
    /* This launch already decided safely. */
    v.keepInMemoryDecision = true;
    v.useProven = op == Op::Startup;
  }
  return v;
}

inline bool renderDurabilityOk641() {
  using namespace renderattempt;
  const auto stale =
      planStartupDurable(kMarkerValue, false, Tier::Full);
  const auto bad =
      planStartupDurable("garbage", true, Tier::Full);
  const auto rec =
      planStartupDurable(kMarkerValue, true, Tier::Full);
  const auto clean = planStartupDurable("", true, Tier::Full);
  const auto off = planOptInToggle(false, "");
  const auto on = planOptInToggle(true, "");
  const auto offMarked = planOptInToggle(false, kMarkerValue);
  const auto begin =
      planBeginDurable(Engine::ExperimentalFilament);
  const auto beginProven = planBeginDurable(Engine::Proven);
  const auto done = planCompleteDurable(kMarkerValue);
  const auto doneEmpty = planCompleteDurable("");
  const auto beginFail = syncVerdict(Op::Begin, false);
  const auto beginOk = syncVerdict(Op::Begin, true);
  const auto startFail = syncVerdict(Op::Startup, false);
  return stale.clearMarker && stale.sync &&
         !stale.writeOptIn && bad.clearMarker &&
         bad.sync && !bad.writeOptIn &&
         rec.clearMarker && rec.writeOptIn &&
         !rec.optInValue && rec.sync &&
         !clean.sync && !clean.clearMarker &&
         off.writeOptIn && !off.optInValue && off.sync &&
         !off.clearMarker && on.optInValue && on.sync &&
         offMarked.clearMarker && offMarked.sync &&
         begin.writeMarker && begin.sync &&
         begin.syncBeforeNative &&
         begin.proceedOnlyIfSyncOk &&
         begin.markerValue == kMarkerValue &&
         !beginProven.writeMarker && !beginProven.sync &&
         done.clearMarker && done.sync &&
         !doneEmpty.clearMarker && !doneEmpty.sync &&
         !beginFail.proceedNative && beginFail.useProven &&
         beginFail.banner && beginFail.surfaceFailure &&
         beginOk.durable && beginOk.proceedNative &&
         startFail.keepInMemoryDecision &&
         startFail.useProven && startFail.surfaceFailure;
}

}  // namespace linkpoint::renderdurability
