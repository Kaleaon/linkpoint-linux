/* Mirror cycle 515: Android PR #386 AA slice (SSR
 * remainder recorded, not mirrored this cycle; SSAO
 * landed c514). Qt-free exact contract, Linux desktop
 * (C++ Qt6, keyboard-first, XDG config, Filament
 * Vulkan over linkpoint-base linuxX64/linuxArm64 .so
 * C ABI) -- translation, never copy. Android origin:
 * PR #386 merge dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3,
 * head 56499656d1e7f413433607f1639a460c62076206, base
 * 1b188f0068d1c536332b76c0c0b6f2d30a7efe79, 14 files
 * +802/-11 (exact remainder recorded c514). Credits
 * c116 render-settings (7-tier preset ladder,
 * LpGraphicsQualitySnapshot, saved-preset codec --
 * this slice adds the aa field beside ssao, no
 * duplicate ladder), c509 ThermalHeadroom, c510
 * FocusRing, c514 SsaoPolicy (guard/codec/sync
 * pattern). No prior Linux AA policy existed.
 * Camera-bookmark Linux leg still owed; noted.
 *
 * D-C515-1: AntiAliasingMode enum. NONE/FXAA/TAA/
 * MSAA_4X, keys none/fxaa/taa/msaa_4x, labels
 * None/FXAA/TAA/MSAA 4x, DEFAULT=FXAA. byKey is
 * case-insensitive, unknown/null -> DEFAULT (Android
 * exact). Hardened: surrounding whitespace trimmed
 * (same c514 defect-a fix).
 * D-C515-2: preset ladder aa field (c116 ladder):
 * level 0 Low, 1 Low-Mid, 2 Mid, 3 Mid-High = FXAA
 * (x4); 4 High, 5 High-Ultra, 6 Ultra = TAA (x3);
 * level clamps 0..6. Snapshot default aaMode=FXAA.
 * Customising aa breaks exact preset matching;
 * nearest-preset penalty 0.4*|ordinal difference|
 * (c514 SSAO weight, same ladder).
 * D-C515-3: resolve profile. throttled =
 * batterySaver || thermalThrottling -- ONE coherent
 * guard: battery and thermal are treated identically
 * in resolve, chips and summary (Android UI gated on
 * battery only while resolver honoured thermal,
 * c514 defect b -- not copied). Throttled: TAA off
 * (effective NONE, no FXAA substitution), MSAA
 * samples drop 4x -> 1 (effective NONE), FXAA stays
 * on, NONE stays none. Unthrottled: FXAA fxaa=true
 * samples=1; TAA taa=true feedback=0.04 samples=1
 * requiresPostProcessing=true; MSAA_4X samples=4.
 * requiresPostProcessing iff effective TAA (SSR
 * remainder adds its own term later). NO DEAD
 * FALLBACK: Android resolve carries a TAA-without-
 * post fallback to MSAA 4x that is unreachable --
 * TAA itself forces post-processing on, so the
 * branch can never fire; it is not copied. Here
 * TAA always sets requiresPostProcessing and
 * fallbackApplied is structurally false.
 * D-C515-4: guards + UI state. Chips enabled iff
 * Filament backend -- NOT disabled by throttling,
 * because FXAA stays effective under throttle and
 * the stored choice must remain editable (disabling
 * the group would strand a TAA/MSAA selection).
 * Summary picks unsupported, else battery-saver,
 * else thermal, else normal; throttled summaries
 * state TAA/MSAA are held and FXAA stays. A
 * non-Filament backend reports unsupported instead
 * of silently storing a value it never applies
 * (c514 defect c).
 * D-C515-5: persistence + codec. Pref key
 * anti_aliasing_mode (XDG QSettings
 * ~/.config/linkpoint/), stored as enum key, default
 * fxaa. Saved-preset JSON key "aa"; absent (legacy)
 * -> DEFAULT fxaa (Android exact) but flagged
 * needsReview: a legacy High+ preset silently loses
 * its ladder TAA to FXAA (c514 defect-d class).
 * Unknown stored value -> DEFAULT.
 * D-C515-6: dirty-tracked sync plan (c514 pattern).
 * Setter marks dirty only on change; battery-saver/
 * thermal change and glow/post sync also mark dirty;
 * sync skipped when not dirty and applied profile
 * equals resolved. Options write zeroes stale fields
 * when a technique is off (taaFeedback=0 unless TAA,
 * samples=1 unless MSAA_4X) -- c514 defect-e class.
 * Applying a snapshot/preset writes through the same
 * setter (persist + dirty), never a side channel.
 * D-C515-7: Linux translation. Qt6 Preferences ->
 * Graphics -> Anti-Aliasing radio group, keyboard-
 * first (arrow keys move, c510 focus ring, AT-SPI
 * radio roles, objectNames settings_aa_<key>);
 * Phototools snapshot override is TEMPORARY here
 * (Android phototools chips persist via host setter,
 * c514 defect f). Filament Vulkan per world view
 * (multi-window: each view resolves its own profile;
 * MSAA samples are a per-view swapchain/render-target
 * property, FXAA/TAA are View post options, TAA
 * history is per-view and resets on resize/teleport).
 * Power-saver source UPower / power-profiles-daemon,
 * thermal c509 hwmon -- desktop defaults both false,
 * never assumed.
 *
 * Defects not copied: (a) byKey no trim; (b) UI
 * battery-only gate vs resolver thermal (incoherent
 * battery/thermal); (c) non-Filament renderer stores
 * mode, never applies, no unsupported signal;
 * (d) legacy presets without "aa" decode FXAA
 * regardless of tier; (e) disabled technique fields
 * keep stale values; (f) phototools override
 * persists via host setter; (g) PR body claims
 * throttling disables SSAO/TAA/MSAA/SSR wholesale
 * but FXAA stays on -- pinned exact here, summary
 * says so; (h) dead TAA-without-post -> MSAA 4x
 * fallback branch (unreachable, TAA forces post).
 * SSR remainder (next slice): SSR off x4 then on x3,
 * codec key "ssr", pref ssr_enabled, gated
 * dynamicSkyIbl, thickness 0.10 bias 0.01
 * maxDistance 3.0 stride 2.0, requiresPostProcessing
 * gains || SSR, syncGlow neutral Linear tonemapper.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::aa {

inline constexpr int kPr = 386;
inline constexpr const char* kMergeSha =
    "dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3";
inline constexpr const char* kHeadSha =
    "56499656d1e7f413433607f1639a460c62076206";
inline constexpr const char* kPrefKey = "anti_aliasing_mode";
inline constexpr const char* kCodecKey = "aa";
inline constexpr float kTaaFeedback = 0.04f;

enum class Mode : int { None = 0, Fxaa = 1, Taa = 2,
                        Msaa4x = 3 };
inline constexpr Mode kDefault = Mode::Fxaa;

inline const char* key(Mode m) {
  switch (m) {
    case Mode::None: return "none";
    case Mode::Fxaa: return "fxaa";
    case Mode::Taa: return "taa";
    case Mode::Msaa4x: return "msaa_4x";
  }
  return "fxaa";
}
inline const char* label(Mode m) {
  switch (m) {
    case Mode::None: return "None";
    case Mode::Fxaa: return "FXAA";
    case Mode::Taa: return "TAA";
    case Mode::Msaa4x: return "MSAA 4x";
  }
  return "FXAA";
}
inline std::string lowerTrim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) b++;
  while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
  std::string out;
  for (size_t i = b; i < e; i++)
    out += (char)std::tolower((unsigned char)s[i]);
  return out;
}
/* D-C515-1: byKey, case-insensitive, fallback DEFAULT. */
inline Mode byKey(const std::string& k) {
  std::string v = lowerTrim(k);
  for (Mode m : {Mode::None, Mode::Fxaa, Mode::Taa,
                 Mode::Msaa4x})
    if (v == key(m)) return m;
  return kDefault;
}
inline Mode byKeyOrNull(const char* k) {
  return k ? byKey(k) : kDefault;
}

/* D-C515-2: preset ladder aa field, level clamps. */
inline Mode presetMode(int level) {
  static const Mode table[7] = {
      Mode::Fxaa, Mode::Fxaa, Mode::Fxaa, Mode::Fxaa,
      Mode::Taa, Mode::Taa, Mode::Taa};
  return table[std::clamp(level, 0, 6)];
}
inline bool breaksExactMatch(int level, Mode m) {
  return presetMode(level) != m;
}
inline double nearestPenalty(int level, Mode m) {
  return 0.4 * std::abs((int)presetMode(level) - (int)m);
}

/* D-C515-3: resolved profile. */
struct Profile {
  Mode effective = Mode::None;
  bool fxaa = false;
  bool taa = false;
  int msaaSamples = 1;
  float taaFeedback = 0.0f;
  bool requiresPostProcessing = false;
  bool fallbackApplied = false; /* structurally false */
  bool throttled = false;
  bool operator==(const Profile& o) const {
    return effective == o.effective && fxaa == o.fxaa &&
           taa == o.taa && msaaSamples == o.msaaSamples &&
           taaFeedback == o.taaFeedback &&
           requiresPostProcessing ==
               o.requiresPostProcessing &&
           fallbackApplied == o.fallbackApplied &&
           throttled == o.throttled;
  }
};
inline Profile resolve(Mode m, bool batterySaver,
                       bool thermalThrottling) {
  Profile p;
  p.throttled = batterySaver || thermalThrottling;
  /* Throttle: TAA off, MSAA 4x -> 1 sample, FXAA stays. */
  p.effective = (p.throttled && m != Mode::Fxaa)
                    ? Mode::None
                    : m;
  p.fxaa = p.effective == Mode::Fxaa;
  p.taa = p.effective == Mode::Taa;
  p.msaaSamples = p.effective == Mode::Msaa4x ? 4 : 1;
  p.taaFeedback = p.taa ? kTaaFeedback : 0.0f;
  p.requiresPostProcessing = p.taa; /* no dead fallback */
  p.fallbackApplied = false;
  return p;
}

/* D-C515-4: guards + summary selection. */
enum class Summary : int { Normal = 0, BatterySaver = 1,
                           Thermal = 2, Unsupported = 3 };
inline bool chipsEnabled(bool filamentBackend,
                         bool batterySaver,
                         bool thermalThrottling) {
  (void)batterySaver; (void)thermalThrottling;
  return filamentBackend; /* FXAA stays: group editable */
}
inline Summary summary(bool filamentBackend,
                       bool batterySaver,
                       bool thermalThrottling) {
  if (!filamentBackend) return Summary::Unsupported;
  if (batterySaver) return Summary::BatterySaver;
  if (thermalThrottling) return Summary::Thermal;
  return Summary::Normal;
}

/* D-C515-5: codec decode with legacy flag. */
struct Decoded { Mode mode; bool needsReview; };
inline Decoded decodeCodec(bool present,
                           const std::string& value) {
  if (!present) return {kDefault, true}; /* defect d */
  return {byKey(value), false};
}

/* D-C515-6: dirty-tracked sync plan. */
struct SyncState {
  Mode current = kDefault;
  bool dirty = true; /* Android initial qualityPostDirty */
  bool hasApplied = false;
  Profile applied;
  bool set(Mode m) {
    if (m == current) return false;
    current = m; dirty = true; return true;
  }
  void markDirty() { dirty = true; } /* guard/glow sync */
  bool shouldSync(const Profile& p) const {
    return dirty || !hasApplied || !(applied == p);
  }
  void markApplied(const Profile& p) {
    applied = p; hasApplied = true; dirty = false;
  }
};
/* Hardened options write: off techniques zero stale. */
struct AaOptions {
  bool fxaa = false;
  bool taa = false;
  int msaaSamples = 1;
  float taaFeedback = 0.0f;
  bool postProcessing = false;
};
inline AaOptions optionsFor(const Profile& p) {
  AaOptions o;
  o.fxaa = p.fxaa;
  o.taa = p.taa;
  o.msaaSamples = p.msaaSamples;
  o.taaFeedback = p.taa ? p.taaFeedback : 0.0f;
  o.postProcessing = p.requiresPostProcessing;
  return o;
}

/* D-C515-7: Linux object names / string keys. */
inline std::string objectName(Mode m) {
  return std::string("settings_aa_") + key(m);
}
inline std::vector<std::string> stringKeys() {
  return {"settings.graphics.aa.title",
          "settings.graphics.aa.summary",
          "settings.graphics.aa.summary_battery_saver",
          "settings.graphics.aa.summary_thermal",
          "settings.graphics.aa.summary_unsupported",
          "world.phototools.quality.aa_label"};
}
inline bool planOk(bool presetFieldOnly, bool guardsExact,
                   bool codecLegacyFlagged,
                   bool dirtyTracked, bool staleZeroed,
                   bool phototoolsTemporary,
                   bool perViewProfile, bool keyboardRadio,
                   bool ssrRemainderRecorded,
                   bool noDeadFallback) {
  return presetFieldOnly && guardsExact &&
         codecLegacyFlagged && dirtyTracked && staleZeroed &&
         phototoolsTemporary && perViewProfile &&
         keyboardRadio && ssrRemainderRecorded &&
         noDeadFallback;
}
}  // namespace linkpoint::aa
