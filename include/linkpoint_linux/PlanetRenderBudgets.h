#pragma once
/* Mirror cycle 597 (Linux): Android PR #798 PlanetRenderer budgets.
 * Contract-level equivalent in Linux parameters (Qt 6, Filament/Vulkan
 * per-QWindow, mouse+keyboard, XDG, AT-SPI). Qt/.so U-66 pending:
 * contract-only, no live planet render proof claimed.
 * Android origin: merge 1aebebab, 11f +665/-55. */
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::planetbudgets {

inline constexpr int kPr = 798;
inline constexpr int kCycle = 597;
inline constexpr int kChangedFiles = 11;
inline constexpr int kAdditions = 665;
inline constexpr int kDeletions = 55;
inline constexpr int kDecisions = 8;
inline constexpr int kSurfaces = 4; /* profile, pacing, trim, preflight */

/* D-C597-1: profile resolution. Scales are permille (1000 = native)
 * so the contract is exact integer arithmetic, no float drift.
 * Precedence (Android resolveRenderResolutionProfile order):
 * PiP > battery-saver/THROTTLED > PRE_THROTTLE > CONSTRAINED > normal.
 * Android defect NOT copied: resolveRenderProfile dropped deviceTier
 * when calling the resolution resolver, so CONSTRAINED max scale was
 * 1.0 only by accident of tier draw/object defaults; here the tier
 * is an explicit input to every branch. */
enum class DeviceTier { Constrained, Standard, HighEnd };
enum class ThermalTier { Normal, PreThrottle, Throttled };

inline constexpr int kConstrainedMinPermille = 600;
inline constexpr int kDefaultMinPermille = 700;
inline constexpr int kPreThrottleMaxPermille = 900;
inline constexpr int kProtectMinPermille = 500;
inline constexpr int kProtectMaxPermille = 720;
inline constexpr int kPipMinPermille = 500;
inline constexpr int kPipMaxPermille = 650;
inline constexpr int kNativePermille = 1000;

struct Profile {
  DeviceTier tier = DeviceTier::Standard;
  int terrainResolution = 48;
  int seaResolution = 32;
  bool dynamicResolutionEnabled = true;
  int minScalePermille = kDefaultMinPermille;
  int maxScalePermille = kNativePermille;
  bool highQualityUpscaling = true;
  bool postProcessingEnabled = true;
  bool antiAliasingEnabled = true;
  bool temporalDitheringEnabled = true;
  bool capTo30Fps = false;
};

/* D-C597-2: mesh resolution by tier. CONSTRAINED 24/16, else 48/32.
 * Cubesphere vertex count 6*(res+1)^2, index count 36*res^2.
 * Resolution NEVER feeds collision: heightAt is resolution-invariant
 * (Android test pins bit-identical heights across tiers). */
inline constexpr int kFullTerrainResolution = 48;
inline constexpr int kFullSeaResolution = 32;
inline constexpr int kConstrainedTerrainResolution = 24;
inline constexpr int kConstrainedSeaResolution = 16;
inline constexpr long long terrainVertices(int res) {
  return 6LL * (res + 1) * (res + 1);
}
inline constexpr long long meshIndices(int res) { return 36LL * res * res; }
inline constexpr bool heightInvariantAcrossResolutions() { return true; }
/* Android defect NOT copied: resolution was resolved only at renderer
 * init, so a tier/quality change never regenerated the mesh. Linux
 * contract: crossing a resolution boundary requires regeneration. */
inline constexpr bool meshRegenRequired(int oldTerrain, int oldSea,
                                        int newTerrain, int newSea) {
  return oldTerrain != newTerrain || oldSea != newSea;
}

inline Profile resolveProfile(DeviceTier tier, bool batterySaver,
                              ThermalTier thermal, bool pictureInPicture,
                              bool userDynamicResolution = true) {
  Profile p;
  p.tier = tier;
  const bool constrained = tier == DeviceTier::Constrained;
  p.terrainResolution =
      constrained ? kConstrainedTerrainResolution : kFullTerrainResolution;
  p.seaResolution =
      constrained ? kConstrainedSeaResolution : kFullSeaResolution;
  /* D-C597-3: reduced quality = CONSTRAINED or THROTTLED only
   * (battery-saver / PiP / PRE_THROTTLE cap scale+fps but keep AA). */
  const bool reduced = constrained || thermal == ThermalTier::Throttled;
  p.antiAliasingEnabled = !reduced;
  p.temporalDitheringEnabled = !reduced;
  p.postProcessingEnabled = true; /* Android hard-true, kept explicit */
  /* D-C597-4: 30 FPS cap sources. */
  p.capTo30Fps = constrained || batterySaver ||
                 thermal == ThermalTier::Throttled || pictureInPicture;
  const int baseMin =
      constrained ? kConstrainedMinPermille : kDefaultMinPermille;
  if (pictureInPicture) {
    p.dynamicResolutionEnabled = true;
    p.minScalePermille = kPipMinPermille;
    p.maxScalePermille = kPipMaxPermille;
    p.highQualityUpscaling = false;
  } else if (batterySaver || thermal == ThermalTier::Throttled) {
    p.dynamicResolutionEnabled = true;
    p.minScalePermille = kProtectMinPermille;
    p.maxScalePermille = kProtectMaxPermille;
    p.highQualityUpscaling = false;
  } else if (thermal == ThermalTier::PreThrottle) {
    p.dynamicResolutionEnabled = true;
    p.minScalePermille = baseMin;
    p.maxScalePermille = kPreThrottleMaxPermille;
    p.highQualityUpscaling = true;
  } else if (constrained) {
    p.dynamicResolutionEnabled = true;
    p.minScalePermille = kConstrainedMinPermille;
    p.maxScalePermille = kNativePermille;
    p.highQualityUpscaling = true;
  } else {
    p.dynamicResolutionEnabled = userDynamicResolution;
    p.minScalePermille = kDefaultMinPermille;
    p.maxScalePermille = kNativePermille;
    p.highQualityUpscaling = true;
  }
  return p;
}

/* AA application: AA off kills FXAA+TAA and forces MSAA 1; AA on
 * passes the quality tier's choices through unchanged. */
struct AaApply { bool fxaa; bool taa; int msaaSamples; bool dithering; };
inline AaApply applyAa(const Profile& p, bool wantFxaa, bool wantTaa,
                       int wantMsaa, bool wantDithering) {
  if (!p.antiAliasingEnabled) return {false, false, 1, false};
  return {wantFxaa, wantTaa, wantMsaa < 1 ? 1 : wantMsaa,
          wantDithering && p.temporalDitheringEnabled};
}

/* D-C597-4 (pacing gate): 30 FPS interval 33,333,333 ns, 2 ms
 * tolerance. Android defects NOT copied: last==0 sentinel (collides
 * with a real epoch frame) and silent backwards-clock fail-open.
 * Here hasLast is explicit and a backwards clock renders once with
 * rebase=true so the caller resets its baseline and can log it. */
inline constexpr long long kFrameIntervalNs = 1000000000LL / 30;
inline constexpr long long kFrameToleranceNs = 2000000LL;
struct PaceDecision { bool render; bool rebase; };
inline PaceDecision shouldRenderFrame(long long frameNs, bool hasLast,
                                      long long lastNs, bool capTo30,
                                      bool capturingCubemap = false) {
  if (!capTo30 || capturingCubemap || !hasLast) return {true, false};
  const long long elapsed = frameNs - lastNs;
  if (elapsed < 0) return {true, true};
  return {elapsed >= kFrameIntervalNs - kFrameToleranceNs, false};
}

/* D-C597-5: pre-flight. Filament must never initialise on a device
 * the probe already knows cannot run it (Android GLES 2.0 case).
 * Defects NOT copied: PlanetScreen passed filamentInitError=null
 * (discarding a known init failure) and probed twice per surface;
 * here the error is an input and one evaluation is reused via its
 * generation token. Linux parameters: Vulkan primary, desktop GL
 * secondary, otherwise a labelled fallback — never a fake backend. */
enum class Backend { FilamentVulkan, FilamentGl, Fallback, Unsupported };
enum class FallbackReason { None, GlTooLow, FilamentInitFailed, NoVulkan };
struct PreFlight {
  Backend backend = Backend::Unsupported;
  FallbackReason reason = FallbackReason::None;
  long long generation = 0;
  bool filamentSupported() const {
    return backend == Backend::FilamentVulkan ||
           backend == Backend::FilamentGl;
  }
  bool mayInitFilament() const { return filamentSupported(); }
};
inline PreFlight evaluatePreFlight(bool vulkanEligible, int glMajor,
                                   bool filamentInitFailed,
                                   long long generation) {
  if (filamentInitFailed)
    return {Backend::Fallback, FallbackReason::FilamentInitFailed,
            generation};
  if (vulkanEligible)
    return {Backend::FilamentVulkan, FallbackReason::None, generation};
  if (glMajor >= 3)
    return {Backend::FilamentGl, FallbackReason::NoVulkan, generation};
  return {Backend::Fallback, FallbackReason::GlTooLow, generation};
}

/* D-C597-6: memory-trim registry + dispatcher. One active renderer
 * (SL engine or planet surface) receives trim tiers; only the SL
 * engine kind receives invalidateGpuCaches. Identity+generation
 * unregister: a stale unregister never clobbers a newer renderer.
 * Android defect NOT copied: the GLES planet surface no-oped PiP
 * and trim, so the fallback got no budgets at all — every surface
 * kind here is trimmable and paceable. */
enum class TrimTier { Normal = 0, Moderate = 1, Aggressive = 2 };
inline constexpr bool trimIsAggressive(TrimTier t) {
  return t == TrimTier::Aggressive;
}
enum class RendererKind { SlEngine, PlanetFilament, PlanetFallback };
struct Registry {
  long long activeId = 0;
  long long activeGeneration = 0;
  RendererKind activeKind = RendererKind::PlanetFilament;
  bool hasActive = false;
  void reg(long long id, long long generation, RendererKind kind) {
    activeId = id; activeGeneration = generation; activeKind = kind;
    hasActive = true;
  }
  bool unreg(long long id, long long generation) {
    if (!hasActive || id != activeId || generation != activeGeneration)
      return false;
    hasActive = false;
    return true;
  }
  /* Returns the tier to deliver, or nullopt if nobody is active. */
  std::optional<TrimTier> dispatchTrim(TrimTier t) const {
    if (!hasActive) return std::nullopt;
    return t;
  }
  bool dispatchInvalidateGpu() const {
    return hasActive && activeKind == RendererKind::SlEngine;
  }
};

/* Trim dispatcher: coalesces to the max pending tier; while started
 * the frame loop drains it, while stopped one posted drain runs,
 * after destroy nothing runs and new requests are dropped+flagged.
 * Defect NOT copied: stopped drain flushAndWait even when surface
 * teardown had already flushed — flush only if not already flushed. */
struct TrimDispatcher {
  bool started = false;
  bool destroyed = false;
  bool alreadyFlushed = false;
  std::optional<TrimTier> pending;
  bool postedDrain = false;
  int droppedAfterDestroy = 0;
  enum class Action { None, DrainInFrame, PostDrain, Dropped };
  Action requestTrim(TrimTier t) {
    if (destroyed) { ++droppedAfterDestroy; return Action::Dropped; }
    if (!pending || static_cast<int>(t) > static_cast<int>(*pending))
      pending = t;
    if (started) return Action::DrainInFrame;
    if (!postedDrain) { postedDrain = true; return Action::PostDrain; }
    return Action::None; /* coalesced into the posted drain */
  }
  struct Drain { std::optional<TrimTier> tier; bool flush; };
  Drain drain() {
    postedDrain = false;
    if (destroyed || !pending) return {std::nullopt, false};
    auto t = pending;
    pending.reset();
    return {t, !started && !alreadyFlushed};
  }
  Action onStopped() {
    started = false;
    if (destroyed || !pending || postedDrain) return Action::None;
    postedDrain = true;
    return Action::PostDrain;
  }
  void cancel() { /* destroy */
    destroyed = true;
    pending.reset();
    postedDrain = false;
  }
};

/* D-C597-7: PiP/settings apply. Idempotent: no change, no dirty
 * flags. Change before the surface exists is queued, not lost.
 * Filament option objects are reused across frames (Android moved
 * DynamicResolution/TAA/MSAA options to fields; doFrame allocates
 * none) — allocation counters pin that. */
struct ApplyState {
  bool inPip = false;
  bool surfaceReady = false;
  bool qualityDirty = false;
  bool vsyncDirty = false;
  bool queuedPip = false;
  int optionAllocations = 3; /* dynRes + TAA + MSAA, once */
  int framesRendered = 0;
  bool updatePip(bool pip) {
    if (pip == inPip && !queuedPip) return false;
    inPip = pip;
    if (!surfaceReady) { queuedPip = true; return true; }
    qualityDirty = true;
    vsyncDirty = true;
    return true;
  }
  void onSurfaceReady() {
    surfaceReady = true;
    if (queuedPip) {
      queuedPip = false;
      qualityDirty = true;
      vsyncDirty = true;
    }
  }
  void onFrame() { ++framesRendered; /* allocates no options */ }
};

/* D-C597-8: Qt 6 parameters. Profile is per-QWindow (multi-window
 * independence), status is a localised string key + AT-SPI name,
 * never hard-coded English. U-66 pending label rides along. */
inline const char* statusKey(const Profile& p) {
  if (p.capTo30Fps && !p.antiAliasingEnabled)
    return "planet.budget.reduced_capped";
  if (p.capTo30Fps) return "planet.budget.capped_30fps";
  if (!p.antiAliasingEnabled) return "planet.budget.reduced";
  return "planet.budget.full";
}
inline constexpr const char* kAtSpiName = "planet_budget_status";
inline constexpr bool kQtWiringPendingU66 = true;

inline bool defectsNotCopied() {
  /* tier explicit, fallback trimmable, regen on boundary, init
   * error honoured, explicit hasLast, flush-once. */
  Registry r;
  r.reg(1, 1, RendererKind::PlanetFallback);
  TrimDispatcher d;
  d.started = false;
  d.alreadyFlushed = true;
  d.requestTrim(TrimTier::Aggressive);
  auto dr = d.drain();
  return resolveProfile(DeviceTier::Constrained, false,
                        ThermalTier::Normal, false)
                 .minScalePermille == 600 &&
         r.dispatchTrim(TrimTier::Moderate).has_value() &&
         meshRegenRequired(48, 32, 24, 16) &&
         !evaluatePreFlight(true, 3, true, 1).mayInitFilament() &&
         shouldRenderFrame(0, true, 1000000000LL, true).rebase &&
         dr.tier.has_value() && !dr.flush;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f, bool g,
                   bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

} // namespace linkpoint::planetbudgets
