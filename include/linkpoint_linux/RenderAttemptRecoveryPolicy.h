/* Mirror cycle 640: Android 22137145..448af79a
 * (fa32f3cc #856 renderer auto-revert after
 * interrupted Filament start + staged-init
 * fallback; 53031753 friends #853 completion
 * already landed c638/c639, not re-landed).
 * Qt-free contract, Linux desktop parameters
 * (C++ Qt6, QSettings persistence, Filament
 * Vulkan experimental opt-in over linkpoint-
 * base linux .so C ABI) -- translation, never
 * copy. Qt/.so proof pending U-66.
 *
 * Linux gap: the experimental opt-in persists
 * in QSettings with no attempt marker, so a
 * native crash during Filament Vulkan engine
 * creation would retry the same configuration
 * on every launch (crash loop) with no way
 * back short of editing config by hand.
 *
 * D-C640-1 marker: written synchronously
 * (QSettings::sync) BEFORE native engine
 * creation, only when the experimental engine
 * is actually selected (full tier + opt-in);
 * cleared+synced once any engine is ready
 * (success or fallback) or the user switches
 * the opt-in off. Marker value names engine
 * and graphics API: "filament:vulkan".
 * D-C640-2 recovery: a valid leftover marker
 * at startup while the opt-in is still on
 * means the previous attempt never finished:
 * revert the persisted opt-in to off (proven
 * engine), surface an honest detail, and let
 * the user re-enable manually. Any leftover
 * marker (valid, malformed, or stale after
 * switching off) is cleared exactly once;
 * malformed/stale markers never revert.
 * D-C640-3 staged-init fallback: core preload
 * or engine-wiring failure outside the guarded
 * engine constructor falls back to the proven
 * engine at reduced tier with a banner and
 * clears the marker -- never a crash from a
 * settings toggle. Failure on the proven
 * engine itself is unavailable, never a retry
 * loop. Cancellation is not a failure.
 * D-C640-4 optional materials: one optional
 * material failing to prepare/attach/warm is
 * skipped and staging continues with the rest;
 * the published engine renders without it.
 * Cancellation propagates, never swallowed
 * as an optional failure.
 */
#pragma once
#include <string>
#include <vector>

namespace linkpoint::renderattempt {

inline constexpr int kCycle = 640;
inline constexpr const char* kOriginSha =
    "fa32f3ccd567";
inline constexpr const char* kMarkerKey =
    "linkpoint.renderAttemptInProgress";
inline constexpr const char* kMarkerValue =
    "filament:vulkan";

enum class Engine : int {
  Proven = 0, ExperimentalFilament = 1,
  Unavailable = 2
};
enum class Tier : int { Full = 0, Reduced = 1 };

/* D-C640-1: marker only for a real attempt. */
inline std::string encodeMarker(Engine selected) {
  return selected == Engine::ExperimentalFilament
             ? std::string(kMarkerValue)
             : std::string();
}
inline bool markerValid(const std::string& marker) {
  return marker == kMarkerValue;
}

struct StartupPlan {
  bool recover = false;      /* revert opt-in */
  bool clearMarker = false;  /* exactly once */
  bool optInAfter = false;
  Engine engine = Engine::Proven;
  std::string detail;        /* honest notice */
};

/* D-C640-2: decide startup recovery. */
inline StartupPlan planStartup(
    const std::string& marker, bool persistedOptIn,
    Tier tier) {
  StartupPlan p;
  p.clearMarker = !marker.empty();
  p.optInAfter = persistedOptIn;
  if (markerValid(marker) && persistedOptIn) {
    p.recover = true;
    p.optInAfter = false;
    p.detail =
        "previous Filament (Vulkan) start did "
        "not finish";
  }
  p.engine = (tier == Tier::Full && p.optInAfter)
                 ? Engine::ExperimentalFilament
                 : Engine::Proven;
  return p;
}

/* D-C640-1: completion / opt-in-off clears. */
struct MarkerAction {
  bool write = false;
  bool clear = false;
  bool sync = false; /* durable before return */
  std::string value;
};
inline MarkerAction beginAttempt(Engine selected) {
  MarkerAction a;
  a.value = encodeMarker(selected);
  a.write = !a.value.empty();
  a.sync = a.write;
  return a;
}
inline MarkerAction completeAttempt(
    const std::string& marker) {
  MarkerAction a;
  a.clear = !marker.empty();
  a.sync = a.clear;
  return a;
}
inline MarkerAction optInSwitched(bool enabled,
                                  const std::string& marker) {
  if (enabled) return MarkerAction{};
  return completeAttempt(marker);
}

/* D-C640-3: staged-init failure routing. */
enum class InitOutcome : int {
  Ready = 0, FallbackProvenReduced = 1,
  Unavailable = 2, Cancelled = 3
};
struct InitPlan {
  InitOutcome outcome = InitOutcome::Ready;
  Engine engine = Engine::Proven;
  Tier tier = Tier::Full;
  bool banner = false;
  bool clearMarker = false;
};
inline InitPlan planInitResult(Engine attempted,
                               Tier tier, bool failed,
                               bool cancelled) {
  InitPlan p;
  p.tier = tier;
  if (cancelled) {
    p.outcome = InitOutcome::Cancelled;
    p.engine = attempted;
    return p; /* marker kept: attempt unresolved */
  }
  p.clearMarker = true; /* any engine ready/fallback */
  if (!failed) {
    p.outcome = InitOutcome::Ready;
    p.engine = attempted;
    return p;
  }
  p.banner = true;
  if (attempted == Engine::ExperimentalFilament) {
    p.outcome = InitOutcome::FallbackProvenReduced;
    p.engine = Engine::Proven;
    p.tier = Tier::Reduced;
  } else {
    p.outcome = InitOutcome::Unavailable;
    p.engine = Engine::Unavailable;
  }
  return p;
}

/* D-C640-4: optional staging never fatal. */
struct OptionalResult {
  std::string name;
  bool ok = false;
  bool cancelled = false;
};
struct OptionalPlan {
  std::vector<std::string> attached;
  std::vector<std::string> skipped;
  bool cancelled = false;
  bool engineUsable = true;
};
inline OptionalPlan planOptionalStaging(
    const std::vector<OptionalResult>& results) {
  OptionalPlan p;
  for (const auto& r : results) {
    if (r.cancelled) {
      p.cancelled = true;
      break; /* stop staging, propagate */
    }
    if (r.ok)
      p.attached.push_back(r.name);
    else
      p.skipped.push_back(r.name);
  }
  return p;
}

inline bool renderAttemptOk640() {
  auto s = planStartup(kMarkerValue, true, Tier::Full);
  auto stale = planStartup(kMarkerValue, false,
                           Tier::Full);
  auto bad = planStartup("garbage", true, Tier::Full);
  auto none = planStartup("", true, Tier::Full);
  auto init = planInitResult(
      Engine::ExperimentalFilament, Tier::Full,
      true, false);
  auto opt = planOptionalStaging(
      {{"broken", false, false},
       {"good", true, false}});
  return s.recover && !s.optInAfter &&
         s.engine == Engine::Proven &&
         s.clearMarker && !s.detail.empty() &&
         !stale.recover && stale.clearMarker &&
         !bad.recover && bad.clearMarker &&
         bad.optInAfter && !none.clearMarker &&
         none.engine ==
             Engine::ExperimentalFilament &&
         beginAttempt(Engine::ExperimentalFilament)
                 .sync &&
         !beginAttempt(Engine::Proven).write &&
         init.outcome ==
             InitOutcome::FallbackProvenReduced &&
         init.banner && init.clearMarker &&
         opt.attached.size() == 1 &&
         opt.skipped.size() == 1 &&
         opt.engineUsable && !opt.cancelled;
}

}  // namespace linkpoint::renderattempt
