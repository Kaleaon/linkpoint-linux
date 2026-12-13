/* Mirror cycle 516: Android PR #386 SSR slice (final
 * slice; SSAO landed c514, AA landed c515). Qt-free
 * exact contract, Linux desktop (C++ Qt6, keyboard-
 * first, XDG config, Filament Vulkan over linkpoint-
 * base linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy. Android origin: PR #386 merge
 * dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3, head
 * 56499656d1e7f413433607f1639a460c62076206, base
 * 1b188f0068d1c536332b76c0c0b6f2d30a7efe79, 14 files
 * +802/-11 (identified independently via PAT gh.py
 * pulls/386 + files, WorldRenderer.kt at merge).
 * Credits c116 render-settings (7-tier preset ladder,
 * snapshot, saved-preset codec -- this slice adds the
 * ssr field beside ssao/aa, no duplicate ladder),
 * c509 ThermalHeadroom, c510 FocusRing, c514
 * SsaoPolicy + c515 AntiAliasingPolicy (guard/codec/
 * sync pattern; c515 requiresPostProcessing is the
 * TAA term this slice's SSR term joins). No prior
 * Linux SSR policy existed. Camera-bookmark Linux
 * leg still owed; noted, not this target.
 *
 * D-C516-1: boolean setting, no enum, no quality
 * tiers. DEFAULT=false everywhere Android pins it:
 * pref ssr_enabled default false, snapshot
 * ssrEnabled=false, Filament renderer field false,
 * GLES renderer field false. Stored value is the
 * user's choice; effective value is resolved (D-3)
 * and never written back over the stored choice.
 * D-C516-2: preset ladder ssr field (c116 ladder):
 * level 0 Low, 1 Low-Mid, 2 Mid, 3 Mid-High = off
 * (x4); 4 High, 5 High-Ultra, 6 Ultra = on (x3);
 * level clamps 0..6. Customising ssr breaks exact
 * preset matching; nearest-preset penalty is 0.6
 * on mismatch (Android exact -- not the 0.4 SSAO
 * step weight, not the 0.5 AA mismatch weight).
 * D-C516-3: resolve profile. effective =
 * stored && dynamicSkyIbl && !throttled, where
 * throttled = batterySaver || thermalThrottling --
 * ONE coherent guard, battery and thermal identical
 * in resolve, toggle and summary (Android UI gated
 * on battery only while resolver honoured thermal,
 * c514/c515 defect class -- not copied). The IBL
 * gate is Android exact: SSR rays need the dynamic-
 * sky IBL fallback, so stored-on with IBL off is
 * held, not applied. Parameters are fixed constants
 * at every tier (no per-tier scaling): thickness
 * 0.10, bias 0.01, maxDistance 3.0, stride 2.0.
 * requiresPostProcessing (SSR term) iff effective
 * SSR: stored-on held by IBL/throttle does NOT
 * force post. Combined with c515: Android
 * requiresPost = wantTaa || effectiveSsr.
 * D-C516-4: guards + UI state. Toggle enabled iff
 * Filament backend -- NOT disabled by battery,
 * thermal or IBL-off, and checked always shows the
 * STORED value. Android masks checked =
 * filament && skyIbl && !batterySaver && stored and
 * disables the switch under the same guards, so a
 * stored-on SSR looks off and cannot be turned off
 * while held (stranded selection) -- not copied.
 * Summary order: unsupported, battery-saver,
 * thermal, needs-IBL, on, off (Android order with
 * the missing thermal summary inserted after
 * battery). A non-Filament (GLES) backend reports
 * unsupported instead of silently storing a value
 * it never applies (Android GLES renderer carries
 * the field, never reads it).
 * D-C516-5: persistence + codec. Pref key
 * ssr_enabled (XDG QSettings ~/.config/linkpoint/),
 * stored as boolean, default false. Saved-preset
 * JSON key "ssr"; absent (legacy) -> false
 * (Android exact optBoolean default) but flagged
 * needsReview: a legacy High+ preset silently loses
 * its ladder SSR (c514/c515 defect class). Applying
 * a snapshot/preset writes through the same setter
 * (persist + dirty), never a side channel.
 * D-C516-6: dirty-tracked sync + glow/post plan
 * (c514/c515 pattern). Setter marks dirty only on
 * change; battery-saver change marks dirty; IBL
 * change marks dirty here (Android's dynamicSkyIbl
 * setter does not -- it is saved only by profile
 * inequality in syncQualityPostOptions and the
 * qualityRequiresPost key in syncGlow; hardened to
 * an explicit dirty mark). Sync skipped when not
 * dirty and applied profile equals resolved.
 * Options write zeroes stale fields when SSR is
 * off (Android profile carries the constants even
 * when disabled and the renderer writes them only
 * when enabled into a fresh options object) --
 * hardened zeroing, c514 defect-e class. Glow/post
 * plan (Android syncGlow exact): needsPost =
 * (bloomEnabled && bloomPostEnabled) ||
 * gradeActive || qualityRequiresPost; when post is
 * on only for SSR/TAA (no active cinematic grade)
 * the tonemapper is neutral Linear -- materials
 * already output display-ready colour, post must
 * not tone-map twice; an active grade keeps its
 * curve (LINEAR->Linear, ACES, FILMIC,
 * NEUTRAL->Linear). A glow sync that changes the
 * post state marks quality dirty so SSR options
 * re-apply against the new post state.
 * D-C516-7: Linux translation. Qt6 Preferences ->
 * Graphics -> Lighting & Shadows SSR switch,
 * keyboard-first (Space toggles, c510 focus ring,
 * AT-SPI switch role, objectName
 * settings_ssr_toggle; phototools
 * phototools_ssr_switch). Phototools snapshot
 * override is TEMPORARY here (Android phototools
 * switch persists via host setter -- not copied).
 * Filament Vulkan View::ScreenSpaceReflectionsOptions
 * per world view (multi-window: each view resolves
 * its own profile against its own viewport incl.
 * HiDPI; the IBL fallback is that view's dynamic-
 * sky IndirectLight). Power-saver source UPower /
 * power-profiles-daemon, thermal c509 hwmon --
 * desktop defaults both false, never assumed. No
 * GLES behaviour to mirror: Linux has no GLES
 * renderer; a non-Filament backend is unsupported.
 *
 * Defects not copied: (a) UI/phototools battery-
 * only gate vs resolver thermal (incoherent
 * battery/thermal, no thermal summary); (b) checked
 * masked by guards + switch disabled while held --
 * stored-on looks off and is stranded; (c) non-
 * Filament/GLES renderer stores the toggle, never
 * applies, no unsupported signal in the engine;
 * (d) legacy presets without "ssr" decode false
 * regardless of tier; (e) disabled profile carries
 * live parameter constants, renderer writes them
 * only when enabled; (f) phototools override
 * persists via host setter; (g) dynamicSkyIbl
 * setter never marks quality dirty (saved only by
 * profile-inequality side effects); (h) PR body
 * "neutral Linear tonemapper" holds only when no
 * cinematic grade curve is active -- pinned exact
 * in the post plan, not assumed.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::ssr {

inline constexpr int kPr = 386;
inline constexpr const char* kMergeSha =
    "dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3";
inline constexpr const char* kHeadSha =
    "56499656d1e7f413433607f1639a460c62076206";
inline constexpr const char* kPrefKey = "ssr_enabled";
inline constexpr const char* kCodecKey = "ssr";
inline constexpr bool kDefault = false;
inline constexpr float kThickness = 0.10f;
inline constexpr float kBias = 0.01f;
inline constexpr float kMaxDistance = 3.0f;
inline constexpr float kStride = 2.0f;
inline constexpr double kNearestPenalty = 0.6;

/* D-C516-2: preset ladder ssr field, level clamps. */
inline bool presetEnabled(int level) {
  static const bool table[7] = {false, false, false,
                                false, true,  true,
                                true};
  return table[std::clamp(level, 0, 6)];
}
inline bool breaksExactMatch(int level, bool stored) {
  return presetEnabled(level) != stored;
}
inline double nearestPenalty(int level, bool stored) {
  return presetEnabled(level) == stored
             ? 0.0
             : kNearestPenalty;
}

/* D-C516-3: resolved profile. Parameter fields carry
 * the Android constants even when disabled (pinned
 * exact); optionsFor() zeroes them (defect e). */
struct Profile {
  bool stored = false;
  bool effective = false;
  bool dynamicSkyIbl = false;
  bool throttled = false;
  float thickness = kThickness;
  float bias = kBias;
  float maxDistance = kMaxDistance;
  float stride = kStride;
  bool requiresPostProcessing = false; /* SSR term */
  bool operator==(const Profile& o) const {
    return stored == o.stored &&
           effective == o.effective &&
           dynamicSkyIbl == o.dynamicSkyIbl &&
           throttled == o.throttled &&
           thickness == o.thickness && bias == o.bias &&
           maxDistance == o.maxDistance &&
           stride == o.stride &&
           requiresPostProcessing ==
               o.requiresPostProcessing;
  }
};
inline Profile resolve(bool stored, bool dynamicSkyIbl,
                       bool batterySaver,
                       bool thermalThrottling) {
  Profile p;
  p.stored = stored;
  p.dynamicSkyIbl = dynamicSkyIbl;
  p.throttled = batterySaver || thermalThrottling;
  p.effective = stored && dynamicSkyIbl && !p.throttled;
  p.requiresPostProcessing = p.effective;
  return p;
}
/* Android requiresPost = wantTaa || effectiveSsr;
 * c515 supplies the TAA term. */
inline bool combinedRequiresPost(bool aaRequiresPost,
                                 const Profile& p) {
  return aaRequiresPost || p.requiresPostProcessing;
}

/* D-C516-4: guards + summary selection. Checked is
 * always the stored value (defect b not copied). */
enum class Summary : int { Off = 0, On = 1,
                           NeedsIbl = 2,
                           BatterySaver = 3,
                           Thermal = 4,
                           Unsupported = 5 };
inline bool toggleEnabled(bool filamentBackend,
                          bool batterySaver,
                          bool thermalThrottling,
                          bool dynamicSkyIbl) {
  (void)batterySaver; (void)thermalThrottling;
  (void)dynamicSkyIbl;
  return filamentBackend; /* stored choice editable */
}
inline bool checked(bool stored) { return stored; }
inline Summary summary(bool filamentBackend,
                       bool batterySaver,
                       bool thermalThrottling,
                       bool dynamicSkyIbl, bool stored) {
  if (!filamentBackend) return Summary::Unsupported;
  if (batterySaver) return Summary::BatterySaver;
  if (thermalThrottling) return Summary::Thermal;
  if (!dynamicSkyIbl) return Summary::NeedsIbl;
  return stored ? Summary::On : Summary::Off;
}

/* D-C516-5: codec decode with legacy flag. */
struct Decoded { bool enabled; bool needsReview; };
inline Decoded decodeCodec(bool present, bool value) {
  if (!present) return {kDefault, true}; /* defect d */
  return {value, false};
}

/* D-C516-6: dirty-tracked sync plan. */
struct SyncState {
  bool current = kDefault;
  bool dirty = true; /* Android initial qualityPostDirty */
  bool hasApplied = false;
  Profile applied;
  bool set(bool v) {
    if (v == current) return false;
    current = v; dirty = true; return true;
  }
  void markDirty() { dirty = true; } /* guard/IBL/glow */
  bool shouldSync(const Profile& p) const {
    return dirty || !hasApplied || !(applied == p);
  }
  void markApplied(const Profile& p) {
    applied = p; hasApplied = true; dirty = false;
  }
};
/* Hardened options write: off zeroes stale fields. */
struct SsrOptions {
  bool enabled = false;
  float thickness = 0.0f;
  float bias = 0.0f;
  float maxDistance = 0.0f;
  float stride = 0.0f;
  bool postProcessing = false;
};
inline SsrOptions optionsFor(const Profile& p) {
  SsrOptions o;
  o.enabled = p.effective;
  if (p.effective) {
    o.thickness = p.thickness;
    o.bias = p.bias;
    o.maxDistance = p.maxDistance;
    o.stride = p.stride;
  }
  o.postProcessing = p.requiresPostProcessing;
  return o;
}
/* D-C516-6: glow/post plan (Android syncGlow). */
enum class GradeCurve : int { Linear = 0, Aces = 1,
                              Filmic = 2, Neutral = 3 };
enum class ToneMapper : int { None = 0, Linear = 1,
                              Aces = 2, Filmic = 3 };
struct PostPlan {
  bool needsPost = false;
  ToneMapper toneMapper = ToneMapper::None;
  bool qualityDirtyAfterGlow = false;
};
inline PostPlan resolvePost(bool bloomEnabled,
                            bool bloomPostEnabled,
                            bool gradeActive,
                            GradeCurve gradeCurve,
                            bool qualityRequiresPost) {
  PostPlan plan;
  plan.needsPost = (bloomEnabled && bloomPostEnabled) ||
                   gradeActive || qualityRequiresPost;
  if (plan.needsPost) {
    plan.toneMapper = ToneMapper::Linear;
    if (gradeActive) {
      switch (gradeCurve) {
        case GradeCurve::Aces:
          plan.toneMapper = ToneMapper::Aces; break;
        case GradeCurve::Filmic:
          plan.toneMapper = ToneMapper::Filmic; break;
        case GradeCurve::Linear:
        case GradeCurve::Neutral:
          plan.toneMapper = ToneMapper::Linear; break;
      }
    }
    plan.qualityDirtyAfterGlow = true;
  }
  return plan;
}

/* D-C516-7: Linux object names / string keys. */
inline std::string objectName() {
  return "settings_ssr_toggle";
}
inline std::string phototoolsObjectName() {
  return "phototools_ssr_switch";
}
inline std::vector<std::string> stringKeys() {
  return {"settings.graphics.ssr.title",
          "settings.graphics.ssr.summary_on",
          "settings.graphics.ssr.summary_off",
          "settings.graphics.ssr.summary_needs_ibl",
          "settings.graphics.ssr.summary_battery_saver",
          "settings.graphics.ssr.summary_thermal",
          "settings.graphics.ssr.summary_unsupported",
          "world.phototools.quality.ssr_title",
          "world.phototools.quality.ssr_summary"};
}
inline bool planOk(bool presetFieldOnly, bool guardsExact,
                   bool codecLegacyFlagged,
                   bool dirtyTracked, bool staleZeroed,
                   bool phototoolsTemporary,
                   bool perViewProfile, bool keyboardSwitch,
                   bool checkedUnmasked,
                   bool postPlanExact) {
  return presetFieldOnly && guardsExact &&
         codecLegacyFlagged && dirtyTracked && staleZeroed &&
         phototoolsTemporary && perViewProfile &&
         keyboardSwitch && checkedUnmasked &&
         postPlanExact;
}
}  // namespace linkpoint::ssr
