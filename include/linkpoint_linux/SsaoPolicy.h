/* Mirror cycle 514: Android PR #386 SSAO slice (AA/SSR
 * remainder recorded, not mirrored this cycle). Qt-free
 * exact contract, Linux desktop (C++ Qt6, keyboard-first,
 * XDG config, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never
 * copy. Android origin: PR #386 merge
 * dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3, head
 * 56499656d1e7f413433607f1639a460c62076206, base
 * 1b188f0068d1c536332b76c0c0b6f2d30a7efe79, 14 files
 * +802/-11, read exact via PAT (gh.py GET pulls/386 +
 * pulls/386/files, GH_LIMIT=10000000, uppercase).
 * Credits c116 render-settings (7-tier preset ladder,
 * LpGraphicsQualitySnapshot, saved-preset codec -- this
 * slice adds the ssao field beside them, no duplicate
 * ladder), c509 ThermalHeadroom (throttling source),
 * c510 FocusRing (keyboard radio group). Prior Linux
 * ambientOcclusion mentions are material ORM occlusion
 * only (amblit/E6) -- no SSAO policy existed.
 * Camera-bookmark Linux leg still owed; noted.
 *
 * D-C514-1: SsaoQuality enum. OFF/LOW/MEDIUM/HIGH,
 * keys off/low/medium/high, labels Off/Low/Medium/High,
 * short labels Off/Low/Med/High, DEFAULT=MEDIUM.
 * byKey is case-insensitive, unknown/null -> DEFAULT
 * (Android exact). Hardened: surrounding whitespace is
 * trimmed (Android byKey does not trim -- defect a).
 * D-C514-2: preset ladder ssao field (c116 ladder):
 * level 0 Low=OFF, 1 Low-Mid=LOW, 2 Mid=MEDIUM,
 * 3 Mid-High=MEDIUM, 4 High=HIGH, 5 High-Ultra=HIGH,
 * 6 Ultra=HIGH; level clamps 0..6. Snapshot default
 * ssaoQuality=MEDIUM. Customising ssao breaks exact
 * preset matching; nearest-preset penalty is
 * 0.4*|ordinal difference| (Android exact weights).
 * D-C514-3: resolve profile (resolveQualityPostOptions
 * SSAO fields). throttled = batterySaver ||
 * thermalThrottling -> effective OFF. Per effective
 * quality: resolution OFF/LOW/MEDIUM 0.5, HIGH 1.0;
 * radius OFF/LOW 0.30, MEDIUM 0.35, HIGH 0.40;
 * intensity OFF 0, LOW 0.85, MEDIUM 1.0, HIGH 1.15;
 * bilateralThreshold OFF/MEDIUM 0.05, LOW 0.08,
 * HIGH 0.04; enabled iff effective != OFF. Filament
 * QualityLevel maps LOW/MEDIUM/HIGH 1:1, OFF->LOW
 * (only written when enabled). SSAO alone never
 * requires post-processing (that is TAA/SSR, remainder).
 * D-C514-4: guards + UI state. Settings chips enabled
 * iff Filament backend && !batterySaver (Android
 * exact); summary picks GLES note, else battery-saver
 * note, else normal. Hardened: thermal throttling
 * also disables the chips and picks its own note
 * (Android UI ignores thermal while the resolver
 * honours it -- defect b), and a non-Filament backend
 * reports unsupported instead of silently storing a
 * value it never applies (GLES renderer defect c).
 * D-C514-5: persistence + codec. Pref key
 * ssao_quality (XDG QSettings ~/.config/linkpoint/),
 * stored as enum key, default medium. Saved-preset
 * JSON key "ssao"; absent (legacy) -> DEFAULT medium
 * (Android exact) but flagged needsReview here: a
 * legacy Low preset silently gains Medium SSAO on
 * Android (defect d). Unknown stored value -> DEFAULT.
 * D-C514-6: dirty-tracked sync plan. Setter marks
 * dirty only on change; battery-saver change and
 * glow/post sync also mark dirty; sync is skipped
 * when not dirty and applied profile equals resolved.
 * AmbientOcclusionOptions fields are written only
 * when enabled on Android, leaving stale radius/
 * intensity in the options struct when disabled
 * (defect e) -- hardened plan zeroes them. Applying
 * a snapshot/preset writes through the same setter
 * (persist + dirty), never a side channel.
 * D-C514-7: Linux translation. Qt6 Preferences ->
 * Graphics -> Lighting & Shadows radio group,
 * keyboard-first (arrow keys move, c510 focus ring,
 * AT-SPI radio roles, testTag-equivalent objectNames
 * settings_ssao_<key>); Phototools snapshot override
 * is TEMPORARY here -- Android's phototools chips call
 * the persisting host setter, so a snapshot tweak
 * permanently changes the setting (defect f).
 * Filament Vulkan View::AmbientOcclusionOptions per
 * world view (multi-window: each view resolves its
 * own profile; resolution is relative to that view's
 * viewport, HiDPI included). Power-saver source is
 * UPower / power-profiles-daemon, thermal from c509
 * hwmon -- desktop has no Android Battery Saver, so
 * both default false and are never assumed.
 *
 * Defects not copied: (a) byKey no trim; (b) settings/
 * phototools UI gates on battery saver only, thermal
 * throttling invisible in UI while resolver forces
 * OFF; (c) GLES renderer stores ssaoQuality and never
 * applies it, no unsupported signal; (d) legacy saved
 * presets without "ssao" decode to MEDIUM regardless
 * of their tier; (e) disabled AO options keep stale
 * fields; (f) phototools override persists via host
 * setter; (g) PR body claims forced disablement of
 * SSAO/TAA/MSAA/SSR under throttling but FXAA stays
 * on (AA remainder, recorded); (h) summary strings
 * say half-res Low/Med full-res High but OFF also
 * resolves 0.5 -- harmless, pinned as-is.
 * AA/SSR remainder (next slices): AntiAliasingMode
 * none/fxaa/taa/msaa_4x default FXAA, preset AA
 * FXAA x4 then TAA x3, SSR off x4 then on x3, codec
 * keys "aa"/"ssr", prefs anti_aliasing_mode/
 * ssr_enabled, resolve fxaa/taa/msaa + TAA-post
 * fallback to MSAA 4x, SSR gated dynamicSkyIbl with
 * thickness 0.10 bias 0.01 maxDistance 3.0 stride
 * 2.0, requiresPostProcessing = TAA||SSR, syncGlow
 * neutral Linear tonemapper, TAA feedback 0.04.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::ssao {

inline constexpr int kPr = 386;
inline constexpr const char* kMergeSha =
    "dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3";
inline constexpr const char* kHeadSha =
    "56499656d1e7f413433607f1639a460c62076206";
inline constexpr const char* kPrefKey = "ssao_quality";
inline constexpr const char* kCodecKey = "ssao";

enum class Quality : int { Off = 0, Low = 1, Medium = 2,
                           High = 3 };
inline constexpr Quality kDefault = Quality::Medium;

inline const char* key(Quality q) {
  switch (q) {
    case Quality::Off: return "off";
    case Quality::Low: return "low";
    case Quality::Medium: return "medium";
    case Quality::High: return "high";
  }
  return "medium";
}
inline const char* label(Quality q) {
  switch (q) {
    case Quality::Off: return "Off";
    case Quality::Low: return "Low";
    case Quality::Medium: return "Medium";
    case Quality::High: return "High";
  }
  return "Medium";
}
inline const char* shortLabel(Quality q) {
  return q == Quality::Medium ? "Med" : label(q);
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
/* D-C514-1: byKey, case-insensitive, fallback DEFAULT. */
inline Quality byKey(const std::string& k) {
  std::string v = lowerTrim(k);
  for (Quality q : {Quality::Off, Quality::Low,
                    Quality::Medium, Quality::High})
    if (v == key(q)) return q;
  return kDefault;
}
inline Quality byKeyOrNull(const char* k) {
  return k ? byKey(k) : kDefault;
}

/* D-C514-2: preset ladder ssao field, level clamps. */
inline Quality presetQuality(int level) {
  static const Quality table[7] = {
      Quality::Off, Quality::Low, Quality::Medium,
      Quality::Medium, Quality::High, Quality::High,
      Quality::High};
  return table[std::clamp(level, 0, 6)];
}
inline bool breaksExactMatch(int level, Quality q) {
  return presetQuality(level) != q;
}
inline double nearestPenalty(int level, Quality q) {
  return 0.4 * std::abs((int)presetQuality(level) -
                        (int)q);
}

/* D-C514-3: resolved profile. */
struct Profile {
  Quality effective = Quality::Off;
  bool enabled = false;
  float resolution = 0.5f;
  float radius = 0.30f;
  float intensity = 0.0f;
  float bilateralThreshold = 0.05f;
  int filamentQualityLevel = 0; /* 0 LOW 1 MEDIUM 2 HIGH */
  bool requiresPostProcessing = false;
  bool operator==(const Profile& o) const {
    return effective == o.effective && enabled == o.enabled &&
           resolution == o.resolution && radius == o.radius &&
           intensity == o.intensity &&
           bilateralThreshold == o.bilateralThreshold &&
           filamentQualityLevel == o.filamentQualityLevel &&
           requiresPostProcessing == o.requiresPostProcessing;
  }
};
inline Profile resolve(Quality q, bool batterySaver,
                       bool thermalThrottling) {
  Profile p;
  bool throttled = batterySaver || thermalThrottling;
  p.effective = throttled ? Quality::Off : q;
  p.enabled = p.effective != Quality::Off;
  p.resolution = p.effective == Quality::High ? 1.0f : 0.5f;
  p.radius = p.effective == Quality::Medium ? 0.35f
             : p.effective == Quality::High ? 0.40f
                                            : 0.30f;
  p.intensity = p.effective == Quality::Low    ? 0.85f
                : p.effective == Quality::Medium ? 1.0f
                : p.effective == Quality::High   ? 1.15f
                                                 : 0.0f;
  p.bilateralThreshold =
      p.effective == Quality::Low    ? 0.08f
      : p.effective == Quality::High ? 0.04f
                                     : 0.05f;
  p.filamentQualityLevel =
      p.effective == Quality::Medium ? 1
      : p.effective == Quality::High ? 2
                                     : 0;
  p.requiresPostProcessing = false; /* SSAO never forces */
  return p;
}

/* D-C514-4: guards + summary selection. */
enum class Summary : int { Normal = 0, BatterySaver = 1,
                           Thermal = 2, Unsupported = 3 };
inline bool chipsEnabled(bool filamentBackend,
                         bool batterySaver,
                         bool thermalThrottling) {
  return filamentBackend && !batterySaver &&
         !thermalThrottling;
}
inline Summary summary(bool filamentBackend,
                       bool batterySaver,
                       bool thermalThrottling) {
  if (!filamentBackend) return Summary::Unsupported;
  if (batterySaver) return Summary::BatterySaver;
  if (thermalThrottling) return Summary::Thermal;
  return Summary::Normal;
}

/* D-C514-5: codec decode with legacy flag. */
struct Decoded { Quality quality; bool needsReview; };
inline Decoded decodeCodec(bool present,
                           const std::string& value) {
  if (!present) return {kDefault, true}; /* defect d */
  return {byKey(value), false};
}

/* D-C514-6: dirty-tracked sync plan. */
struct SyncState {
  Quality current = kDefault;
  bool dirty = true; /* Android initial qualityPostDirty */
  bool hasApplied = false;
  Profile applied;
  bool set(Quality q) {
    if (q == current) return false;
    current = q; dirty = true; return true;
  }
  void markDirty() { dirty = true; } /* saver/glow sync */
  bool shouldSync(const Profile& p) const {
    return dirty || !hasApplied || !(applied == p);
  }
  void markApplied(const Profile& p) {
    applied = p; hasApplied = true; dirty = false;
  }
};
/* Hardened options write: disabled zeroes stale fields. */
struct AoOptions {
  bool enabled = false;
  float resolution = 0, radius = 0, intensity = 0,
        bilateralThreshold = 0;
  int qualityLevel = 0;
};
inline AoOptions optionsFor(const Profile& p) {
  AoOptions o;
  o.enabled = p.enabled;
  if (p.enabled) {
    o.resolution = p.resolution; o.radius = p.radius;
    o.intensity = p.intensity;
    o.bilateralThreshold = p.bilateralThreshold;
    o.qualityLevel = p.filamentQualityLevel;
  }
  return o;
}

/* D-C514-7: Linux object names / string keys. */
inline std::string objectName(Quality q) {
  return std::string("settings_ssao_") + key(q);
}
inline std::vector<std::string> stringKeys() {
  return {"settings.graphics.ssao.title",
          "settings.graphics.ssao.summary",
          "settings.graphics.ssao.summary_battery_saver",
          "settings.graphics.ssao.summary_thermal",
          "settings.graphics.ssao.summary_unsupported",
          "world.phototools.quality.ssao_label"};
}
inline bool planOk(bool presetFieldOnly, bool guardsExact,
                   bool codecLegacyFlagged,
                   bool dirtyTracked, bool staleZeroed,
                   bool phototoolsTemporary,
                   bool perViewProfile, bool keyboardRadio,
                   bool aaSsrRemainderRecorded,
                   bool noPostForcing) {
  return presetFieldOnly && guardsExact &&
         codecLegacyFlagged && dirtyTracked && staleZeroed &&
         phototoolsTemporary && perViewProfile &&
         keyboardRadio && aaSsrRemainderRecorded &&
         noPostForcing;
}
}  // namespace linkpoint::ssao
