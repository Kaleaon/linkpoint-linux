/* EepSliderL10nPolicy — c788.
 * Origin: Android 5cea9ecc "i18n(eep,
 * settings): localize EEP slider +
 * local-region clipboard labels" (sole
 * commit in 95c03b42..5cea9ecc, 1c/13f
 * exact via PAT compare; Apple
 * 54d5b3e8..d7c973d4 hostLifecycle /
 * chat-drop splits platform). Android
 * exact: 29 world_eep_slider_* keys
 * (26 slider rows with exact ranges +
 * test tags, time-of-day scrub, day
 * length, %1$d hrs format) and 5
 * settings_local_region_* keys (entity
 * login-url/invite-code, clipboard
 * labels login-url/invite-code/invite;
 * invite payloads sensitive, login URL
 * not), each in 11 locales. Linux gap
 * grep-verified: none of these keys.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QSlider/QClipboard
 * and AT-SPI are shell concerns, the
 * KEY catalogue is the shared contract.
 *
 * D-C788-1 catalogue: exactly 34 keys,
 *   unique, KEY-only (no English label
 *   literals in the shell); the 26 EEP
 *   rows keep Android's exact test tag
 *   and value range (milli-units, exact,
 *   no float drift); time-scrub / day-
 *   length / day-hours are label/format
 *   keys with no invented range.
 * D-C788-2 lookup: by tag or by key;
 *   unknown tag/key is invalid and
 *   resolves to NO fallback literal —
 *   the caller shows the key itself, so
 *   a missing translation is visible,
 *   never silently English. Range check
 *   is inclusive both ends; NaN-equivalent
 *   (out-of-int64 milli) is refused.
 * D-C788-3 clipboard: three kinds only
 *   (login URL, invite code, invite);
 *   each plan carries entity KEY (where
 *   Android has one), clipboard-label
 *   KEY and the exact sensitive flag
 *   (invite code + invite sensitive,
 *   login URL not); empty payload
 *   refused; payload never enters the
 *   status/announcement (KEY only), so
 *   a sensitive invite cannot leak into
 *   AT-SPI or logs via the label path.
 *   Day-hours format must contain exactly
 *   one %1$d placeholder and no other %.
 * D-C788-4 consumer: Qt objectName + KEY
 *   only, reason ok/unknown/empty/
 *   bad-format; polite AT-SPI, no focus
 *   steal, keyboard-operable sliders;
 *   counters per reason; teardown clears
 *   counters and refuses until re-created.
 * Defects not copied: hardcoded English
 * slider/clipboard labels; sensitive
 * invite copied without the sensitive
 * flag; English fallback masking a
 * missing key; payload in announcement;
 * invented ranges for label-only keys.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::eepl10n {

inline constexpr int kCycle = 788;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 34;
inline constexpr int kSliderRowCount = 26;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kStatusObjectName =
    "eep_slider_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.world.eep_slider_l10n_status";
inline constexpr const char* kOkKey =
    "eep_slider_l10n_ok";
inline constexpr const char* kUnknownKey =
    "eep_slider_l10n_unknown_key";
inline constexpr const char* kEmptyKey =
    "eep_slider_l10n_empty_payload";
inline constexpr const char* kBadFormatKey =
    "eep_slider_l10n_bad_format";

enum class Reason : int {
  kOk = 0, kUnknown = 1, kEmpty = 2, kBadFormat = 3
};
enum class ClipKind : int {
  kLoginUrl = 0, kInviteCode = 1, kInvite = 2
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kUnknown: return kUnknownKey;
    case Reason::kEmpty: return kEmptyKey;
    case Reason::kBadFormat: return kBadFormatKey;
  }
  return kUnknownKey;
}

struct SliderRow {
  const char* key;
  const char* tag;
  int64_t minMilli;
  int64_t maxMilli;
};

/* D-C788-1: Android 5cea9ecc rows, exact
 * ranges/tags, in dialog order. */
inline constexpr SliderRow kSliderRows[] = {
  {"world_eep_slider_sun_azimuth", "eep_sun_az", 0, 360000},
  {"world_eep_slider_sun_elevation", "eep_sun_el", -45000, 88000},
  {"world_eep_slider_moon_brightness", "eep_moon_bright", 0, 2000},
  {"world_eep_slider_star_brightness", "eep_star_bright", 0, 500000},
  {"world_eep_slider_sunlight_red", "eep_sun_r", 0, 1500},
  {"world_eep_slider_sunlight_green", "eep_sun_g", 0, 1500},
  {"world_eep_slider_sunlight_blue", "eep_sun_b", 0, 1500},
  {"world_eep_slider_ambient_light", "eep_ambient", 0, 1000},
  {"world_eep_slider_horizon_red", "eep_hor_r", 0, 1200},
  {"world_eep_slider_horizon_green", "eep_hor_g", 0, 1200},
  {"world_eep_slider_horizon_blue", "eep_hor_b", 0, 1200},
  {"world_eep_slider_haze_horizon", "eep_haze_hor", 0, 2000},
  {"world_eep_slider_haze_density", "eep_haze_den", 0, 3000},
  {"world_eep_slider_cloud_coverage", "eep_cloud_cov", 0, 1000},
  {"world_eep_slider_cloud_scale", "eep_cloud_scale", 100, 3000},
  {"world_eep_slider_sky_gamma", "eep_gamma", 400, 3000},
  {"world_eep_slider_probe_ambiance", "eep_probe_amb", 0, 2000},
  {"world_eep_slider_water_fog_red", "eep_water_r", 0, 1000},
  {"world_eep_slider_water_fog_green", "eep_water_g", 0, 1000},
  {"world_eep_slider_water_fog_blue", "eep_water_b", 0, 1000},
  {"world_eep_slider_fog_density", "eep_water_den", 0, 10000},
  {"world_eep_slider_underwater_fog_mod", "eep_underwater_mod", 50, 2000},
  {"world_eep_slider_fresnel_scale", "eep_fresnel_scale", 0, 1000},
  {"world_eep_slider_fresnel_offset", "eep_fresnel_off", 0, 1000},
  {"world_eep_slider_blur_multiplier", "eep_blur_mult", 0, 250},
  {"world_eep_slider_wave_speed", "eep_wave_speed", -3000, 3000},
};

/* Label/format-only slider keys (no range
 * in the Android delta — none invented). */
inline constexpr const char* kLabelOnlyKeys[] = {
  "world_eep_slider_time_of_day_scrub",
  "world_eep_slider_day_length",
  "world_eep_slider_day_length_hours",
};

struct ClipSpec {
  ClipKind kind;
  const char* entityKey;   /* nullptr: none */
  const char* labelKey;
  bool sensitive;
};
inline constexpr ClipSpec kClipSpecs[] = {
  {ClipKind::kLoginUrl,
   "settings_local_region_entity_login_url",
   "settings_local_region_clipboard_login_url_label",
   false},
  {ClipKind::kInviteCode,
   "settings_local_region_entity_invite_code",
   "settings_local_region_clipboard_invite_code_label",
   true},
  {ClipKind::kInvite, nullptr,
   "settings_local_region_clipboard_invite_label",
   true},
};

/* 26 rows + 3 label-only + 5 local-region
 * (2 entity + 3 clipboard) = 34. */
inline bool catalogueValid() {
  int n = 0;
  for (const auto& r : kSliderRows) {
    ++n;
    if (!r.key || !r.tag || r.minMilli > r.maxMilli)
      return false;
  }
  for (const char* k : kLabelOnlyKeys) {
    ++n;
    if (!k || !*k) return false;
  }
  for (const auto& c : kClipSpecs) {
    ++n; /* label key */
    if (c.entityKey) ++n;
    if (!c.labelKey) return false;
  }
  if (n != kKeyCount) return false;
  /* uniqueness across every key */
  const char* all[kKeyCount];
  int i = 0;
  for (const auto& r : kSliderRows) all[i++] = r.key;
  for (const char* k : kLabelOnlyKeys) all[i++] = k;
  for (const auto& c : kClipSpecs) {
    if (c.entityKey) all[i++] = c.entityKey;
    all[i++] = c.labelKey;
  }
  for (int a = 0; a < kKeyCount; ++a)
    for (int b = a + 1; b < kKeyCount; ++b)
      if (std::strcmp(all[a], all[b]) == 0)
        return false;
  return true;
}

inline const SliderRow* rowForTag(const char* tag) {
  if (!tag) return nullptr;
  for (const auto& r : kSliderRows)
    if (std::strcmp(r.tag, tag) == 0) return &r;
  return nullptr;
}
inline const SliderRow* rowForKey(const char* key) {
  if (!key) return nullptr;
  for (const auto& r : kSliderRows)
    if (std::strcmp(r.key, key) == 0) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  if (rowForKey(key)) return true;
  for (const char* k : kLabelOnlyKeys)
    if (std::strcmp(k, key) == 0) return true;
  for (const auto& c : kClipSpecs) {
    if (c.entityKey &&
        std::strcmp(c.entityKey, key) == 0)
      return true;
    if (std::strcmp(c.labelKey, key) == 0)
      return true;
  }
  return false;
}
inline bool inRange(const SliderRow& r,
                    int64_t milli) {
  return milli >= r.minMilli && milli <= r.maxMilli;
}

/* D-C788-3: exactly one %1$d, no other %. */
inline bool dayHoursFormatValid(const char* fmt) {
  if (!fmt) return false;
  int placeholders = 0;
  for (const char* p = fmt; *p; ++p) {
    if (*p != '%') continue;
    if (std::strncmp(p, "%1$d", 4) != 0)
      return false;
    ++placeholders;
    p += 3;
  }
  return placeholders == 1;
}

struct ClipPlan {
  bool valid = false;
  Reason reason = Reason::kUnknown;
  const char* key = kUnknownKey;
  const char* entityKey = nullptr;
  const char* labelKey = nullptr;
  bool sensitive = false;
};

class Policy {
 public:
  /* D-C788-2: unknown -> invalid, key shown. */
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kUnknown);
      return key ? key : kUnknownKey;
    }
    finish(Reason::kOk);
    return key;
  }
  bool sliderValueOk(const char* tag, int64_t milli) {
    const SliderRow* r = rowForTag(tag);
    if (tornDown_ || !r) {
      finish(Reason::kUnknown);
      return false;
    }
    const bool ok = inRange(*r, milli);
    finish(ok ? Reason::kOk : Reason::kUnknown);
    return ok;
  }
  /* D-C788-3: payload checked for emptiness
   * only; never stored or announced. */
  ClipPlan planClipboard(ClipKind kind,
                         const char* payload) {
    ClipPlan plan;
    if (tornDown_) return plan;
    for (const auto& c : kClipSpecs) {
      if (c.kind != kind) continue;
      if (!payload || !*payload) {
        plan.reason = Reason::kEmpty;
        plan.key = reasonKey(plan.reason);
        finish(plan.reason);
        return plan;
      }
      plan.valid = true;
      plan.reason = Reason::kOk;
      plan.key = reasonKey(plan.reason);
      plan.entityKey = c.entityKey;
      plan.labelKey = c.labelKey;
      plan.sensitive = c.sensitive;
      finish(plan.reason);
      return plan;
    }
    finish(Reason::kUnknown);
    return plan;
  }
  bool checkDayHoursFormat(const char* fmt) {
    const bool ok = !tornDown_ &&
                    dayHoursFormatValid(fmt);
    finish(ok ? Reason::kOk : Reason::kBadFormat);
    return ok;
  }
  int64_t ok() const { return ok_; }
  int64_t unknown() const { return unknown_; }
  int64_t empty() const { return empty_; }
  int64_t badFormat() const { return badFormat_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = unknown_ = empty_ = badFormat_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kUnknown) ++unknown_;
    else if (r == Reason::kEmpty) ++empty_;
    else ++badFormat_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, unknown_ = 0, empty_ = 0,
          badFormat_ = 0;
};

inline bool eepSliderL10nOk788() {
  Policy p;
  auto invite = p.planClipboard(
      ClipKind::kInviteCode, "secret-code");
  auto login = p.planClipboard(
      ClipKind::kLoginUrl, "http://127.0.0.1:9000/");
  const SliderRow* az = rowForTag("eep_sun_az");
  return kCycle == 788 && kDecisions == 4 &&
         kKeyCount == 34 && kSliderRowCount == 26 &&
         kLocaleCount == 11 && catalogueValid() &&
         az && az->minMilli == 0 &&
         az->maxMilli == 360000 &&
         inRange(*az, 360000) && !inRange(*az, 360001) &&
         rowForTag("nope") == nullptr &&
         isKnownKey("world_eep_slider_day_length") &&
         !isKnownKey("world_eep_slider_nope") &&
         invite.valid && invite.sensitive &&
         login.valid && !login.sensitive &&
         dayHoursFormatValid("%1$d hrs") &&
         !dayHoursFormatValid("%d hrs") &&
         !dayHoursFormatValid("%1$d %1$d");
}

}  // namespace linkpoint::eepl10n
