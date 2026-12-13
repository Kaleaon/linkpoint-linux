/* Mirror cycle 509: Android PR #389 proactive thermal
 * headroom forecasting + PerformanceHintManager session.
 * Qt-free exact contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never
 * copy. Briefed PR #316 merge 16c8d69b was CI/tooling
 * only (5f +159/-94: 3 workflows + docs + 1 test tweak),
 * no shell surface; fell through per brief order to
 * #389 (not #385). Android origin: PR #389 merge
 * 2fe085abb27d07d52f8fc7ad3be8b49b0c73ad74, head
 * 794ca10ce1d786490cee933f9aea6c6080a6edd2, base
 * d3057b112149d01100fdc9aeb7d8c2983e11afa0, 9 files
 * +925/-120, read exact via PAT (gh.py GET pulls/389 +
 * pulls/389/files, GH_LIMIT=1000000, uppercase).
 * Credits existing VSync/power + resolution-profile +
 * post-FX contracts in this repo (integrate, no
 * duplicate). Camera-bookmark Linux leg still owed;
 * not claimed here.
 *
 * D-C509-1: sanitize + tiers. Headroom is a forecast
 * ratio (Android getThermalHeadroom(10): 1.0 = severe
 * throttling threshold). sanitize: null/NaN/inf/<0 ->
 * unavailable. Tier: OS thermalThrottling
 * (THERMAL_STATUS_MODERATE+) -> THROTTLED regardless;
 * else unavailable -> NORMAL; >=0.90 THROTTLED;
 * >=0.75 PRE_THROTTLE; else NORMAL. Boundaries exact
 * (0.75 pre, 0.90 throttled, 1.15 throttled).
 * isPowerConstrained swaps thermalThrottling for
 * protection-active (tier==THROTTLED): PRE_THROTTLE
 * alone does NOT constrain FPS. Hardened (defect c):
 * finite-but-implausible >10 rejected as unavailable
 * (Android accepts 1e30 as throttled forever).
 * D-C509-2: poller. Forecast 10s, min interval
 * 10000ms, first poll immediate, inside interval
 * returns cache without calling provider, at/after
 * interval re-polls; invalid/throwing provider keeps
 * last valid cache; unsupported platform no-ops
 * (null, provider never called). Hardened: (a) cache
 * expires after 3 intervals (30000ms) of failed polls
 * -- Android serves a stale hot reading forever;
 * (b) clock moving backwards counts as due, interval/
 * forecast validated (>0 / 1..60s, else defaults) --
 * Android negative interval polls every call.
 * D-C509-3: resolution profile by tier. NORMAL:
 * enabled=user dynamic-res toggle, min=baseMin,
 * max=1.0, HQ upscaling, capOptionalPostFx=false.
 * PRE_THROTTLE: enabled=true (forced, even if user
 * toggle off), min=min(baseMin,0.90), max=0.90, HQ,
 * cap=true. THROTTLED or batterySaver: enabled=true,
 * min=0.50, max=0.72, lightweight upscaling, cap=true.
 * Hardened (defect j): baseMin NaN/out-of-[0.1,1]
 * sanitized (Android propagates NaN into Filament).
 * D-C509-4: post-FX + refraction cap. cap =
 * tier != NORMAL (Android renderer) unified with
 * profile cap (defect e: Android battery-saver profile
 * says cap=true but glow/DOF only cap on thermal).
 * glow = glowOn && !cap; dof = dofEnabled &&
 * needsPost && !cap; lowBudgetOrOverloaded |= cap
 * (stereo refraction gate). Tier change marks
 * dynamic-res dirty + re-syncs glow; unchanged tier
 * is a no-op. Hardened (defect d): optional hysteresis
 * resolver (enter pre 0.75/exit 0.70, enter throttled
 * 0.90/exit 0.85) stops 10s flapping churn at a
 * boundary; pure tier() stays exact.
 * D-C509-5: performance-hint session. Target nanos =
 * trunc(1e9 / sanitizeRefreshHz(fps)) >= 1, refresh
 * sanitize: NaN/inf/<=0 -> 60, clamp [24,240] (30fps
 * -> 33333333, 120 -> 8333333). Lazy creation on first
 * update/report-with-target; update only on change;
 * failed update not recorded (retried next call);
 * report <=0 ignored; report without target and no
 * session is a no-op; close idempotent, closed
 * ignores everything; provider exceptions swallowed.
 * Hardened: (f) transient creation failure (factory
 * null/throw/bad tid) retries on a later call --
 * Android creationAttempted latches forever; only an
 * explicitly unsupported platform latches. (g) report
 * path also applies a changed target -- Android only
 * updates target via updateTargetFps.
 * D-C509-6: FPS step-down. THROTTLED joins the
 * constrained branch: clean divisor step to <=30 FPS
 * (BATTERY_SAVER_TARGET_FPS), reason priority
 * thermal > saver > low-bat. PRE_THROTTLE keeps full
 * target refresh (120 stays 120); only resolution/
 * post-FX step down proactively.
 * D-C509-7: Linux translation (contract only, wiring
 * pending): no PowerManager/ADPF on Linux. Provider =
 * hwmon/thermal-zone sysfs + power-profiles-daemon /
 * UPower over D-Bus, normalized by the platform layer
 * into the same ratio (mapping is platform-owned, not
 * invented here); QTimer 10000ms on the GUI thread;
 * QScreen refreshRate feeds sanitize; Filament
 * DynamicResolutionOptions from D-C509-3; hint sink =
 * record-only + optional sched latency hint, labelled
 * pending -- never claim ADPF equivalence. Multi-
 * window: one poller/session per process, tier applied
 * to every view. */
#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
namespace linkpoint::thermal {

inline constexpr float kWarnThreshold = 0.75f;
inline constexpr float kCriticalThreshold = 0.90f;
inline constexpr float kMaxPlausibleHeadroom = 10.0f;
inline constexpr int kForecastSeconds = 10;
inline constexpr int64_t kPollIntervalMs = 10000;
inline constexpr int64_t kCacheStaleMs = 30000;
inline constexpr float kPreThrottleMaxResScale = 0.90f;
inline constexpr float kProtectMinResScale = 0.50f;
inline constexpr float kProtectMaxResScale = 0.72f;
inline constexpr float kBatterySaverTargetFps = 30.0f;
inline constexpr float kDefaultRefreshHz = 60.0f;
inline constexpr float kMinRefreshHz = 24.0f;
inline constexpr float kMaxRefreshHz = 240.0f;
inline constexpr float kPreExitThreshold = 0.70f;
inline constexpr float kThrottledExitThreshold = 0.85f;

enum class Tier : int32_t { Normal = 0, PreThrottle = 1, Throttled = 2 };

inline std::optional<float> sanitizeHeadroom(std::optional<float> raw) {
  if (!raw || std::isnan(*raw) || std::isinf(*raw) || *raw < 0.0f ||
      *raw > kMaxPlausibleHeadroom)
    return std::nullopt;
  return raw;
}
inline Tier tier(bool thermalThrottling, std::optional<float> headroom) {
  if (thermalThrottling) return Tier::Throttled;
  auto h = sanitizeHeadroom(headroom);
  if (!h) return Tier::Normal;
  if (*h >= kCriticalThreshold) return Tier::Throttled;
  if (*h >= kWarnThreshold) return Tier::PreThrottle;
  return Tier::Normal;
}
/* Hysteresis variant (defect d); OS throttling still wins. */
inline Tier tierWithHysteresis(Tier prev, bool thermalThrottling,
                               std::optional<float> headroom) {
  if (thermalThrottling) return Tier::Throttled;
  auto h = sanitizeHeadroom(headroom);
  if (!h) return Tier::Normal;
  if (*h >= kCriticalThreshold) return Tier::Throttled;
  if (prev == Tier::Throttled && *h >= kThrottledExitThreshold)
    return Tier::Throttled;
  if (*h >= kWarnThreshold) return Tier::PreThrottle;
  if (prev != Tier::Normal && *h >= kPreExitThreshold)
    return Tier::PreThrottle;
  return Tier::Normal;
}
inline bool protectionActive(Tier t) { return t == Tier::Throttled; }
inline bool preThrottle(Tier t) { return t == Tier::PreThrottle; }
inline bool powerConstrained(bool appBatterySaver, bool osPowerSave,
                             Tier t, bool isCharging, int batteryPercent) {
  return appBatterySaver || osPowerSave || protectionActive(t) ||
         (!isCharging && batteryPercent >= 1 && batteryPercent <= 20);
}
inline const char* stepDownReason(Tier t, bool osPowerSave) {
  if (protectionActive(t)) return "thermal";
  if (osPowerSave) return "saver";
  return "low-bat";
}
/* Constrained FPS: divisor step to <=30 (exact Android). */
inline float constrainedTargetFps(float refreshHz) {
  float r = refreshHz;
  if (std::isnan(r) || std::isinf(r) || r <= 0.0f) r = kDefaultRefreshHz;
  /* divisorForTarget exact: round(refresh/target) clamp [1,8]
   * (100Hz -> divisor 3, fps coerced 33.3->30: interval/fps
   * mismatch is Android's, recorded not hidden). */
  int divisor = (int)std::lround(r / kBatterySaverTargetFps);
  if (divisor < 1) divisor = 1;
  if (divisor > 8) divisor = 8;
  float fps = r / (float)divisor;
  return fps > kBatterySaverTargetFps ? kBatterySaverTargetFps : fps;
}

struct Poller {
  bool supported = true;
  int64_t minIntervalMs = kPollIntervalMs;
  int forecastSeconds = kForecastSeconds;
  std::function<int64_t()> clockMs;
  std::function<std::optional<float>(int)> provider;
  std::optional<int64_t> lastPollMs;
  std::optional<float> cached;
  int64_t cachedAtMs = 0;
  int providerCalls = 0;

  std::optional<float> poll() {
    if (!supported) return std::nullopt;
    int64_t interval = minIntervalMs > 0 ? minIntervalMs : kPollIntervalMs;
    int forecast = (forecastSeconds >= 1 && forecastSeconds <= 60)
                       ? forecastSeconds : kForecastSeconds;
    int64_t now = clockMs ? clockMs() : 0;
    if (lastPollMs && now >= *lastPollMs && (now - *lastPollMs) < interval)
      return cached;
    lastPollMs = now;
    std::optional<float> raw;
    try { providerCalls++; raw = provider ? provider(forecast)
                                          : std::nullopt; }
    catch (...) { raw = std::nullopt; }
    if (auto s = sanitizeHeadroom(raw)) { cached = s; cachedAtMs = now; }
    else if (cached && now >= cachedAtMs &&
             (now - cachedAtMs) > kCacheStaleMs)
      cached = std::nullopt;  /* defect a: stale expiry */
    return cached;
  }
};

struct ResolutionProfile {
  bool enabled; float minScale; float maxScale;
  bool highQualityUpscaling; bool capOptionalPostFx;
};
inline float sanitizeBaseMin(float baseMin) {
  if (std::isnan(baseMin) || std::isinf(baseMin)) return 0.80f;
  if (baseMin < 0.10f) return 0.10f;
  if (baseMin > 1.0f) return 1.0f;
  return baseMin;
}
inline ResolutionProfile resolveProfile(bool dynamicResEnabled,
                                        float baseMin,
                                        bool batterySaver, Tier t) {
  float bm = sanitizeBaseMin(baseMin);
  if (batterySaver || t == Tier::Throttled)
    return {true, kProtectMinResScale, kProtectMaxResScale, false, true};
  if (t == Tier::PreThrottle)
    return {true, bm < kPreThrottleMaxResScale ? bm
                                               : kPreThrottleMaxResScale,
            kPreThrottleMaxResScale, true, true};
  return {dynamicResEnabled, bm, 1.0f, true, false};
}
inline bool capOptionalPostFx(Tier t, bool batterySaver) {
  return t != Tier::Normal || batterySaver;  /* defect e unified */
}
struct PostFxGate { bool glow; bool dof; bool lowBudget; };
inline PostFxGate postFxGate(bool glowOn, bool dofEnabled, bool needsPost,
                             bool steppedDown, bool conserve, bool cap) {
  return {glowOn && !cap, dofEnabled && needsPost && !cap,
          steppedDown || conserve || cap};
}
struct TierApplier {
  Tier applied = Tier::Normal; bool postFxCapped = false;
  /* Returns true when tier changed (dyn-res dirty + glow resync). */
  bool apply(Tier t) {
    if (t == applied) return false;
    applied = t; return true;
  }
};

inline float sanitizeRefreshHz(float raw) {
  if (std::isnan(raw) || std::isinf(raw) || raw <= 0.0f)
    return kDefaultRefreshHz;
  if (raw < kMinRefreshHz) return kMinRefreshHz;
  if (raw > kMaxRefreshHz) return kMaxRefreshHz;
  return raw;
}
inline int64_t targetWorkDurationNanos(float targetFps) {
  int64_t ns = (int64_t)(1000000000.0 / (double)sanitizeRefreshHz(targetFps));
  return ns < 1 ? 1 : ns;
}

struct HintSession {
  virtual ~HintSession() = default;
  virtual void report(int64_t actualNanos) = 0;
  virtual void updateTarget(int64_t targetNanos) = 0;
  virtual void close() = 0;
};
struct HintController {
  bool supported = true;               /* false latches (no ADPF) */
  std::function<HintSession*(int tid, int64_t targetNanos)> factory;
  std::function<int()> tidProvider;
  HintSession* session = nullptr;      /* not owned here (sink-owned) */
  int64_t lastTargetNanos = 0;
  bool closed = false;
  int createAttempts = 0;

  bool isActive() const { return !closed && session != nullptr; }
  void updateTargetFps(float fps) {
    if (closed || !supported) return;
    int64_t target = targetWorkDurationNanos(fps);
    if (!session) { create(target); return; }
    applyTarget(target);
  }
  void reportActual(int64_t actualNanos,
                    std::optional<float> targetFps = std::nullopt) {
    if (closed || !supported || actualNanos <= 0) return;
    if (!session && targetFps) create(targetWorkDurationNanos(*targetFps));
    if (!session) return;
    if (targetFps) applyTarget(targetWorkDurationNanos(*targetFps));
    try { session->report(actualNanos); } catch (...) {}
  }
  void close() {
    if (closed) return;
    closed = true;
    HintSession* s = session; session = nullptr; lastTargetNanos = 0;
    if (s) { try { s->close(); } catch (...) {} }
  }
 private:
  void applyTarget(int64_t target) {
    if (!session || target == lastTargetNanos) return;
    try { session->updateTarget(target); lastTargetNanos = target; }
    catch (...) {}  /* not recorded: retried next call */
  }
  void create(int64_t target) {
    createAttempts++;  /* defect f: transient failure may retry */
    int tid = tidProvider ? tidProvider() : 0;
    if (tid <= 0 || target <= 0) return;
    HintSession* s = nullptr;
    try { s = factory ? factory(tid, target) : nullptr; } catch (...) {}
    if (s) { session = s; lastTargetNanos = target; }
  }
};

inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j) {
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;
}
}  // namespace linkpoint::thermal
