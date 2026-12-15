#pragma once
/* Mirror cycle 598 (Linux): Android PR #765 unify light/particle/
 * weather budgets explicitly. Contract-level equivalent in Linux
 * parameters (Qt 6 resizable desktop, keyboard-first, Filament/
 * Vulkan primary + GL fallback, XDG, AT-SPI). Qt/.so U-66 pending:
 * contract-only, no live render proof claimed.
 * Android origin: merge de425195, 13f +725/-34. Scales are permille
 * (1000 = 1.0) so the contract is exact integer arithmetic. */
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

namespace linkpoint::effectsbudgets {

inline constexpr int kPr = 765;
inline constexpr int kCycle = 598;
inline constexpr int kChangedFiles = 13;
inline constexpr int kAdditions = 725;
inline constexpr int kDeletions = 34;
inline constexpr int kDecisions = 8;
inline constexpr int kSurfaces = 4; /* lights, particles, weather, shelter */

struct Caps {
  int filamentLights = 0;
  int glLights = 0; /* Android GLES caps; Linux GL fallback */
  int particles = 0;
  int weatherDrops = 0;
};

/* D-C598-1: preset ceilings, levels 0..6 (LOW..ULTRA), exact
 * Android GraphicsPreset values, monotonic non-regressing. HIGH,
 * HIGH_ULTRA and ULTRA share the full-fidelity ceiling. Saved
 * presets omitting the new fields decode to these defaults
 * (codec backward compatibility, no new UI control required). */
inline constexpr Caps kPresetCaps[7] = {
    {6, 2, 256, 256},     /* LOW */
    {10, 4, 512, 384},    /* level 1 */
    {16, 6, 1024, 640},   /* MID */
    {20, 7, 1280, 768},   /* MID_HIGH */
    {24, 8, 1536, 1024},  /* HIGH */
    {24, 8, 1536, 1024},  /* HIGH_ULTRA */
    {24, 8, 1536, 1024},  /* ULTRA */
};
inline Caps presetCaps(int level) {
  if (level < 0) level = 0;
  if (level > 6) level = 6;
  return kPresetCaps[level];
}
inline bool presetMonotonic() {
  for (int i = 1; i < 7; ++i) {
    const Caps& a = kPresetCaps[i - 1];
    const Caps& b = kPresetCaps[i];
    if (b.filamentLights < a.filamentLights || b.glLights < a.glLights ||
        b.particles < a.particles || b.weatherDrops < a.weatherDrops)
      return false;
  }
  return true;
}

/* D-C598-2: device-tier ceilings, exact Android DeviceTierDefaults.
 * Android defect NOT copied: its resolver applied the tier ceiling
 * only for CONSTRAINED, leaving STANDARD/HIGH_END ceilings dead
 * code despite the "unify explicitly" title. Here every tier is an
 * explicit ceiling: base = min(preset, tier) for all four caps, so
 * LOW/CONSTRAINED cap from frame one and ULTRA on STANDARD is
 * honestly capped at the STANDARD ceiling. */
enum class DeviceTier { Constrained, Standard, HighEnd };
inline constexpr Caps kTierCaps[3] = {
    {6, 2, 256, 256},     /* CONSTRAINED */
    {16, 6, 1024, 640},   /* STANDARD */
    {24, 8, 1536, 1024},  /* HIGH_END */
};
inline Caps tierCaps(DeviceTier t) {
  return kTierCaps[static_cast<int>(t)];
}
inline Caps baseCaps(int presetLevel, DeviceTier tier) {
  const Caps p = presetCaps(presetLevel);
  const Caps t = tierCaps(tier);
  return {p.filamentLights < t.filamentLights ? p.filamentLights
                                              : t.filamentLights,
          p.glLights < t.glLights ? p.glLights : t.glLights,
          p.particles < t.particles ? p.particles : t.particles,
          p.weatherDrops < t.weatherDrops ? p.weatherDrops
                                          : t.weatherDrops};
}

/* D-C598-3: governor snapshot scales (Android BudgetSnapshot).
 * FULL 1.0/1.0 shelter x1 prefetch; BALANCED 0.5/0.5 shelter x2
 * prefetch; CONSERVE 0.25/0 shelter x4 no prefetch. Governor
 * particle cap/divisor and draw-distance scale are inputs (their
 * tier values predate #765 and are not re-invented here). */
enum class GovernorTier { Full, Balanced, Conserve };
struct Governor {
  GovernorTier tier = GovernorTier::Full;
  int localLightScalePermille = 1000;
  bool allowProjectorPrefetch = true;
  int weatherDropScalePermille = 1000;
  int shelterIntervalScalePermille = 1000;
  int maxParticles = std::numeric_limits<int>::max();
  int particleStepDivisor = 1;
  int drawDistanceScalePermille = 1000;
};
inline Governor governorFor(GovernorTier tier) {
  Governor g;
  g.tier = tier;
  if (tier == GovernorTier::Balanced) {
    g.localLightScalePermille = 500;
    g.weatherDropScalePermille = 500;
    g.shelterIntervalScalePermille = 2000;
  } else if (tier == GovernorTier::Conserve) {
    g.localLightScalePermille = 250;
    g.allowProjectorPrefetch = false;
    g.weatherDropScalePermille = 0;
    g.shelterIntervalScalePermille = 4000;
  }
  return g;
}

/* Hard-throttle constants (Android CONSERVE_* in the resolver). */
inline constexpr int kConserveLightScalePermille = 250;
inline constexpr int kConserveMaxParticles = 384;
inline constexpr int kConserveParticleStepDivisor = 3;
inline constexpr int kConserveShelterScalePermille = 4000;
inline constexpr int kMinLocalLights = 1;
inline constexpr int kFilamentLightCap = 24;
inline constexpr int kGlLightCap = 8;
inline constexpr int kWeatherDropCapacity = 1024;
inline constexpr double kDefaultLightFarClipMeters = 256.0;
inline constexpr int64_t kDefaultShelterIntervalNs = 350000000LL;

enum class Thermal { None, Elevated, Throttling };

struct Input {
  int presetLevel = 2; /* explicit, never re-inferred (see D-C598-7) */
  DeviceTier deviceTier = DeviceTier::Standard;
  double drawDistanceMeters = 128.0;
  Governor governor{};
  bool batterySaver = false;
  Thermal thermal = Thermal::None;
  double lightFarClipMeters = kDefaultLightFarClipMeters;
  int64_t baseShelterIntervalNs = kDefaultShelterIntervalNs;
};

struct Resolved {
  int maxFilamentLocalLights = 0;
  int maxGlLocalLights = 0;
  double maxLightRangeMeters = 0.0;
  bool allowProjectorPrefetch = false;
  int maxParticles = 0;
  int particleStepDivisor = 1;
  int maxWeatherDrops = 0;
  bool allowWeather = false;
  bool allowWeatherShelterQuery = false;
  int64_t weatherShelterCheckIntervalNs = kDefaultShelterIntervalNs;
  bool hardThrottle = false;
  bool inputSanitized = false; /* a NaN/inf/negative input was fixed */
};

inline int clampPermille(int v, int lo, int hi, bool& sanitized) {
  if (v < lo) { sanitized = true; return lo; }
  if (v > hi) { sanitized = true; return hi; }
  return v;
}
/* Round half up, exact: (base*permille + 500) / 1000. */
inline int scaledCount(int base, int permille) {
  if (base <= 0 || permille <= 0) return 0;
  return static_cast<int>(
      (static_cast<int64_t>(base) * permille + 500) / 1000);
}

/* D-C598-4: the resolver. One deterministic merge of preset, tier,
 * draw distance, governor, battery-saver and thermal.
 * Defects NOT copied: Android coerced scales with coerceIn on
 * floats (NaN slips through to roundToInt, which throws) and
 * forced MIN_LOCAL_LIGHTS=1 even at scale 0; here permille ints
 * are clamped, non-finite distances are sanitized+flagged, and an
 * explicit zero scale means zero lights/drops. A positive scale
 * on a positive base still yields at least 1. Shelter interval
 * saturates instead of overflowing/truncating through float. */
inline Resolved resolve(const Input& in) {
  Resolved r;
  bool san = false;
  const Caps base = baseCaps(in.presetLevel, in.deviceTier);
  r.hardThrottle = in.batterySaver || in.thermal == Thermal::Throttling;

  int lightScale = clampPermille(in.governor.localLightScalePermille,
                                 0, 1000, san);
  if (r.hardThrottle && lightScale > kConserveLightScalePermille)
    lightScale = kConserveLightScalePermille;
  int weatherScale = clampPermille(in.governor.weatherDropScalePermille,
                                   0, 1000, san);
  if (r.hardThrottle) weatherScale = 0;
  int govParticles = in.governor.maxParticles;
  if (govParticles < 0) { san = true; govParticles = 0; }
  if (r.hardThrottle && govParticles > kConserveMaxParticles)
    govParticles = kConserveMaxParticles;
  int divisor = in.governor.particleStepDivisor;
  if (divisor < 1) { san = true; divisor = 1; }
  if (r.hardThrottle && divisor < kConserveParticleStepDivisor)
    divisor = kConserveParticleStepDivisor;
  int shelterScale = in.governor.shelterIntervalScalePermille;
  if (shelterScale < 1000) { san = true; shelterScale = 1000; }
  if (r.hardThrottle && shelterScale < kConserveShelterScalePermille)
    shelterScale = kConserveShelterScalePermille;

  auto lights = [&](int baseCount, int cap) {
    if (baseCount <= 0 || lightScale <= 0) return 0;
    int n = scaledCount(baseCount, lightScale);
    if (n < kMinLocalLights) n = kMinLocalLights;
    return n > cap ? cap : n;
  };
  r.maxFilamentLocalLights = lights(base.filamentLights, kFilamentLightCap);
  r.maxGlLocalLights = lights(base.glLights, kGlLightCap);

  /* D-C598-5: light range = min(effective draw distance, clamped
   * draw distance, far clip). Effective applies the governor
   * draw-distance scale; far clip floors at 1 m. */
  double draw = in.drawDistanceMeters;
  if (!std::isfinite(draw) || draw < 0.0) { san = true; draw = 0.0; }
  int drawScale = clampPermille(in.governor.drawDistanceScalePermille,
                                0, 1000, san);
  const double effective = draw * drawScale / 1000.0;
  double farClip = in.lightFarClipMeters;
  if (!std::isfinite(farClip)) { san = true; farClip = kDefaultLightFarClipMeters; }
  if (farClip < 1.0) farClip = 1.0;
  double range = effective < draw ? effective : draw;
  r.maxLightRangeMeters = range < farClip ? range : farClip;

  r.allowProjectorPrefetch =
      !r.hardThrottle && in.governor.allowProjectorPrefetch;
  r.maxParticles = base.particles < govParticles ? base.particles
                                                  : govParticles;
  if (r.maxParticles < 0) r.maxParticles = 0;
  r.particleStepDivisor = divisor;

  if (base.weatherDrops <= 0 || weatherScale <= 0) {
    r.maxWeatherDrops = 0;
  } else {
    int n = scaledCount(base.weatherDrops, weatherScale);
    if (n < 1) n = 1;
    r.maxWeatherDrops = n > kWeatherDropCapacity ? kWeatherDropCapacity : n;
  }
  r.allowWeather = !r.hardThrottle && r.maxWeatherDrops > 0;
  r.allowWeatherShelterQuery = r.allowWeather;

  int64_t baseNs = in.baseShelterIntervalNs;
  if (baseNs < 1) { san = true; baseNs = 1; }
  const __int128 interval =
      static_cast<__int128>(baseNs) * shelterScale / 1000;
  r.weatherShelterCheckIntervalNs =
      interval > std::numeric_limits<int64_t>::max()
          ? std::numeric_limits<int64_t>::max()
          : static_cast<int64_t>(interval);
  r.inputSanitized = san;
  return r;
}

/* Monotonic step-down FULL >= BALANCED >= CONSERVE on every cap,
 * shelter interval non-decreasing (Android resolver test shape). */
inline bool monotonicAcrossGovernor(int presetLevel, DeviceTier tier,
                                    double drawDistance) {
  Resolved prev{};
  bool first = true;
  for (GovernorTier t :
       {GovernorTier::Full, GovernorTier::Balanced, GovernorTier::Conserve}) {
    Input in;
    in.presetLevel = presetLevel;
    in.deviceTier = tier;
    in.drawDistanceMeters = drawDistance;
    in.governor = governorFor(t);
    const Resolved r = resolve(in);
    if (!first &&
        (r.maxFilamentLocalLights > prev.maxFilamentLocalLights ||
         r.maxGlLocalLights > prev.maxGlLocalLights ||
         r.maxParticles > prev.maxParticles ||
         r.maxWeatherDrops > prev.maxWeatherDrops ||
         r.weatherShelterCheckIntervalNs <
             prev.weatherShelterCheckIntervalNs))
      return false;
    prev = r;
    first = false;
  }
  return true;
}

/* D-C598-6: zero-reallocation weather scaling. Buffers are sized
 * once at capacity; scaling only changes the drawn index count
 * (drops*6), and only when it actually changed. Defect NOT
 * copied: Android updated appliedDropCount inside the ri!=0
 * branch with no failure signal if setGeometryAt silently did
 * nothing; here the geometry-set result is explicit and applied
 * count moves only on success, so a failed set retries next
 * frame instead of drifting. Destroy resets to capacity. */
inline int resolveActiveDropCount(int maxDropCount, int capacity) {
  if (capacity < 0) capacity = 0;
  if (maxDropCount < 0) return 0;
  return maxDropCount > capacity ? capacity : maxDropCount;
}
struct WeatherDrawState {
  int capacity = kWeatherDropCapacity;
  int appliedDropCount = kWeatherDropCapacity;
  int geometrySets = 0;
  int reallocations = 0; /* scaling never reallocates */
  bool destroyed = false;
  /* Returns index count to draw, or -1 to skip the draw. */
  int update(int maxDropCount, bool geometrySetSucceeds) {
    if (destroyed) return -1;
    const int effective = resolveActiveDropCount(maxDropCount, capacity);
    if (effective <= 0) return -1;
    if (appliedDropCount != effective) {
      if (!geometrySetSucceeds) return -1; /* retry next frame */
      ++geometrySets;
      appliedDropCount = effective;
    }
    return effective * 6;
  }
  void destroy() {
    destroyed = true;
    appliedDropCount = capacity;
  }
  void recreate() {
    destroyed = false;
    appliedDropCount = capacity;
  }
};

/* D-C598-7: one resolve per frame. Android re-resolved 3-4x per
 * frame (weather, lights, particles, draw) and re-inferred the
 * preset each time via nearestPresetLevel with hardcoded
 * vramBudgetMb=256 / maxAvatarComplexity=120000, so surfaces
 * could disagree mid-frame and the inference ignored real VRAM.
 * Here the preset level is an explicit input and the resolved
 * budget is cached per frame generation, shared by all surfaces
 * (Filament/Vulkan and GL fallback read the same snapshot). */
struct FrameBudgetCache {
  int64_t generation = -1;
  Resolved resolved{};
  int resolveCount = 0;
  const Resolved& forFrame(int64_t gen, const Input& in) {
    if (gen != generation) {
      generation = gen;
      resolved = resolve(in);
      ++resolveCount;
    }
    return resolved;
  }
};

/* D-C598-8: Qt 6 parameters. Budget is per-QWindow (multi-window
 * independence, resize/DPR per window), preset chosen by keyboard
 * in Preferences, persisted under XDG config; status is a
 * localised string key + AT-SPI name, never hard-coded English.
 * Shelter query runs only when weather is allowed, at the
 * resolved interval; lightning boost follows showWeather. */
inline const char* statusKey(const Resolved& r) {
  if (r.hardThrottle) return "effects.budget.hard_throttle";
  if (!r.allowWeather) return "effects.budget.weather_off";
  if (!r.allowProjectorPrefetch) return "effects.budget.reduced";
  return "effects.budget.full";
}
inline constexpr const char* kAtSpiName = "effects_budget_status";
inline constexpr const char* kXdgPresetKey = "graphics/preset_level";
inline constexpr bool kQtWiringPendingU66 = true;

inline bool defectsNotCopied() {
  Input in;
  in.presetLevel = 6;
  in.deviceTier = DeviceTier::Standard;
  const Resolved std = resolve(in); /* tier ceiling applies */
  Input zero;
  zero.governor.localLightScalePermille = 0;
  const Resolved z = resolve(zero); /* zero scale = zero lights */
  Input nan;
  nan.drawDistanceMeters = std::numeric_limits<double>::quiet_NaN();
  const Resolved n = resolve(nan);
  Input big;
  big.baseShelterIntervalNs = std::numeric_limits<int64_t>::max() / 2;
  big.governor = governorFor(GovernorTier::Conserve);
  const Resolved b = resolve(big); /* saturates, never wraps */
  WeatherDrawState w;
  const bool retry = w.update(256, false) == -1 &&
                     w.appliedDropCount == kWeatherDropCapacity &&
                     w.update(256, true) == 256 * 6;
  FrameBudgetCache cache;
  Input f;
  cache.forFrame(1, f);
  cache.forFrame(1, f);
  return std.maxFilamentLocalLights == 16 &&
         z.maxFilamentLocalLights == 0 && n.inputSanitized &&
         n.maxLightRangeMeters == 0.0 &&
         b.weatherShelterCheckIntervalNs ==
             std::numeric_limits<int64_t>::max() &&
         retry && cache.resolveCount == 1;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f, bool g,
                   bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::effectsbudgets
