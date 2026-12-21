/* GesturesQuickPlayL10nPolicy - c855.
 * Origin: Apple fa67f05e s1688 "Gestures
 * quick-play labels i18n" (Android
 * aea0d64b origin): 31 world_gestures_*
 * keys x11 verbatim, WorldGestures-
 * QuickPlayLabels per-field English
 * degradation, section-count + play-cd
 * render helpers; quick-play sheet mount
 * queued on iOS too (GesturesView is the
 * manager). Linux gap grep-verified:
 * 29/31 keys missing (only active_section
 * / inventory_section in the c457 catalog).
 * Translated to Linux parameters: Qt6
 * desktop quick-play panel (mouse+
 * keyboard) -- QLineEdit search
 * (objectName world_gestures_search),
 * section QLabels, play/activate buttons
 * whose accessibleName is the localized
 * *_cd template, gestures-enabled
 * QCheckBox + muted banner QLabel,
 * Open-manager QPushButton; base
 * linuxX64/linuxArm64 C ABI. No SwiftUI
 * surface copied; widget mount is the
 * Qt shell's (U-66). Gesture playback /
 * enabled state stay with the base
 * session -- none invented here.
 *
 * D-C855-1 catalog: 31 keys x11, sorted
 *   KEY-only in kKeys. English seams
 *   byte-identical to Android defaults
 *   in Linux placeholder spelling
 *   %1$s / %1$d (Apple %1$@ / %1$lld).
 * D-C855-2 per-field degradation: a
 *   caller-resolved template is trimmed;
 *   blank, raw KEY, control-bearing,
 *   missing/duplicated required
 *   placeholder, or stray '%' falls
 *   back to that field's English seam
 *   ONLY. Unknown locale degrades all
 *   31 fields to English.
 * D-C855-3 sheet plan (origin seam):
 *   disabled banner shown iff gestures
 *   disabled, play/activate refused
 *   while paused (active gestures stay
 *   saved), enabled label + open-manager
 *   link always present; empty-active
 *   hint iff active count == 0; section
 *   headers carry live counts.
 * D-C855-4 consumer: render helpers
 *   substitute placeholders in one pass
 *   (inserted text never re-scanned);
 *   blank gesture name renders the
 *   fallback_name template; counters
 *   resolves/degraded/unknown-locale/
 *   renders; teardown refuses.
 * Defects not copied: none in origin.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::gesturesquickplay {

inline constexpr int kCycle = 855;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 31;
inline constexpr int kLocaleCount = 11;
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 31> kKeys = {
    "world_gestures_activate_cd",
    "world_gestures_active_section",
    "world_gestures_bulk_activate",
    "world_gestures_bulk_deactivate",
    "world_gestures_bulk_deselect_all",
    "world_gestures_bulk_select_all",
    "world_gestures_clear_search_cd",
    "world_gestures_deactivate_cd",
    "world_gestures_disabled_banner",
    "world_gestures_done_selecting",
    "world_gestures_enabled_label",
    "world_gestures_fallback_name",
    "world_gestures_filter_active_only",
    "world_gestures_filter_all",
    "world_gestures_hotkey_badge_cd",
    "world_gestures_inactive_gesture",
    "world_gestures_inventory_section",
    "world_gestures_loading_asset",
    "world_gestures_no_active_gestures_yet_activate",
    "world_gestures_no_search_matches",
    "world_gestures_open_manager",
    "world_gestures_open_your_gestures_folder_in",
    "world_gestures_play_cd",
    "world_gestures_search_placeholder",
    "world_gestures_select_action",
    "world_gestures_select_item_cd",
    "world_gestures_sort_active_first",
    "world_gestures_sort_az",
    "world_gestures_sort_chip",
    "world_gestures_title",
    "world_gestures_trigger_prefix"};
// English seams, same order as kKeys.
inline constexpr std::array<const char*, 31> kEnglish = {
    "Activate %1$s",
    "Active Gestures (%1$d)",
    "Activate",
    "Deactivate",
    "Deselect all",
    "Select all",
    "Clear search",
    "Deactivate %1$s",
    "Gestures are muted. Chat triggers and playback are paused while your active gestures stay saved.",
    "Done",
    "Gestures enabled",
    "Gesture %1$s",
    "Active only",
    "All",
    "Shortcut: %1$s",
    "Inactive gesture",
    "Inventory Gestures (%1$d)",
    "loading asset…",
    "No active gestures yet. Activate a gesture from your inventory below.",
    "No gestures match \"%1$s\".",
    "Open Gestures manager",
    "Open your Gestures folder in Inventory if your gestures have not loaded yet.",
    "Play %1$s",
    "Search gestures or triggers",
    "Select",
    "Select %1$s",
    "Active first",
    "A–Z",
    "Sort: %1$s",
    "Gestures",
    "Trigger: %1$s"};
// Placeholder kind per field: 0 none,
// 1 %1$s, 2 %1$d.
inline constexpr std::array<int, 31> kPlaceholder = {
    1,2,0,0,0,0,0,1,0,0,0,1,0,0,1,0,2,0,0,1,0,0,1,0,0,1,0,0,1,0,1};
enum Field {
  kActivateCd = 0, kActiveSection = 1,
  kDisabledBanner = 8, kEnabledLabel = 10,
  kFallbackName = 11, kInventorySection = 16,
  kNoActiveHint = 18, kNoSearchMatches = 19,
  kOpenManager = 20, kPlayCd = 22,
  kSearchPlaceholder = 23, kTitle = 29
};
inline constexpr const char* kSearchObjectName =
    "world_gestures_search";
inline constexpr const char* kBannerObjectName =
    "world_gestures_disabled_banner";
inline constexpr const char* kOpenManagerObjectName =
    "world_gestures_open_manager";
inline constexpr const char* kEnabledObjectName =
    "world_gestures_enabled";

struct Labels {
  std::array<std::string, 31> f;
  Labels() { for (int i = 0; i < 31; ++i) f[i] = kEnglish[i]; }
};
struct Plan {
  bool showBanner = false;
  bool playEnabled = false;
  bool showEnabledLabel = true;
  bool showOpenManager = true;
  bool showEmptyActiveHint = false;
};

inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  auto b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  auto e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

class Policy {
 public:
  // D-C855-2: per-field degradation.
  std::optional<Labels> resolve(
      const std::string& locale,
      const std::array<std::string, 31>& values) {
    if (tornDown_) { ++refusals_; return std::nullopt; }
    ++resolves_;
    const bool known = knownLocale(locale);
    if (!known) ++unknownLocale_;
    Labels out;
    for (int i = 0; i < 31; ++i)
      out.f[i] = field(known ? values[i] : "", i);
    return out;
  }
  // D-C855-3: sheet plan.
  std::optional<Plan> plan(bool gesturesEnabled,
                           int activeCount) {
    if (tornDown_ || activeCount < 0) {
      ++refusals_; return std::nullopt;
    }
    ++renders_;
    Plan p;
    p.showBanner = !gesturesEnabled;
    p.playEnabled = gesturesEnabled;
    p.showEmptyActiveHint = activeCount == 0;
    return p;
  }
  // D-C855-4: one-pass renders.
  std::optional<std::string> renderCount(
      int fieldIdx, long long count,
      const Labels& labels) {
    if (tornDown_ || fieldIdx < 0 || fieldIdx >= 31 ||
        kPlaceholder[fieldIdx] != 2 || count < 0) {
      ++refusals_; return std::nullopt;
    }
    ++renders_;
    return render(labels.f[fieldIdx],
                  std::to_string(count));
  }
  std::optional<std::string> renderName(
      int fieldIdx, const std::string& name,
      const Labels& labels) {
    if (tornDown_ || fieldIdx < 0 || fieldIdx >= 31 ||
        kPlaceholder[fieldIdx] != 1) {
      ++refusals_; return std::nullopt;
    }
    ++renders_;
    std::string n = trim(name);
    if (n.empty())
      n = render(labels.f[kFallbackName], "");
    return render(labels.f[fieldIdx], n);
  }
  void teardown() { tornDown_ = true; }
  int resolves() const { return resolves_; }
  int degraded() const { return degraded_; }
  int unknownLocale() const { return unknownLocale_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }

 private:
  std::string field(const std::string& value, int i) {
    std::string v = trim(value);
    bool bad = v.empty() || v == kKeys[i];
    for (unsigned char c : v)
      if (c < 0x20 || c == 0x7f) bad = true;
    const char* ph = kPlaceholder[i] == 1 ? "%1$s"
                     : kPlaceholder[i] == 2 ? "%1$d"
                                            : nullptr;
    std::string rest = v;
    if (ph) {
      std::size_t first = rest.find(ph);
      if (first == std::string::npos ||
          rest.find(ph, first + 1) !=
              std::string::npos)
        bad = true;
      else
        rest.erase(first, std::strlen(ph));
    }
    if (rest.find('%') != std::string::npos) bad = true;
    if (bad) { ++degraded_; return kEnglish[i]; }
    return v;
  }
  static std::string render(const std::string& tpl,
                            const std::string& arg) {
    std::string out;
    for (std::size_t i = 0; i < tpl.size();) {
      if (tpl.compare(i, 4, "%1$s") == 0 ||
          tpl.compare(i, 4, "%1$d") == 0) {
        out += arg; i += 4;
      } else out += tpl[i++];
    }
    return out;
  }
  bool tornDown_ = false;
  int resolves_ = 0, degraded_ = 0;
  int unknownLocale_ = 0, renders_ = 0;
  int refusals_ = 0;
};

inline bool gesturesQuickPlayOk855() {
  Policy p;
  std::array<std::string, 31> vals;
  for (int i = 0; i < 31; ++i) vals[i] = kEnglish[i];
  vals[kTitle] = "Gesten";
  vals[kPlayCd] = "Abspielen";  // missing %1$s
  vals[kActiveSection] = "Aktiv (%1$d) (%1$d)";
  auto de = p.resolve("de", vals);
  auto xx = p.resolve("xx", vals);
  Labels en;
  auto sec = p.renderCount(kActiveSection, 3, en);
  auto inv = p.renderCount(kInventorySection, 0, en);
  auto play = p.renderName(kPlayCd, "Wave", en);
  auto blank = p.renderName(kPlayCd, "  ", en);
  auto pct = p.renderName(kNoSearchMatches, "%1$s", en);
  auto on = p.plan(true, 2);
  auto off = p.plan(false, 0);
  const int rs = p.resolves(), dg = p.degraded(),
            un = p.unknownLocale(), rn = p.renders();
  p.teardown();
  auto after = p.plan(true, 1);
  bool sorted = true;
  for (int i = 1; i < 31; ++i)
    if (std::strcmp(kKeys[i-1], kKeys[i]) >= 0)
      sorted = false;
  return kCycle == 855 && kDecisions == 4 &&
         kKeyCount == 31 && kLocaleCount == 11 &&
         sorted && de &&
         de->f[kTitle] == "Gesten" &&
         de->f[kPlayCd] == kEnglish[kPlayCd] &&
         de->f[kActiveSection] ==
             kEnglish[kActiveSection] &&
         xx && xx->f[kTitle] == kEnglish[kTitle] &&
         sec && *sec == "Active Gestures (3)" &&
         inv && *inv == "Inventory Gestures (0)" &&
         play && *play == "Play Wave" &&
         blank && *blank == "Play Gesture " &&
         pct && *pct == "No gestures match \"%1$s\"." &&
         on && !on->showBanner && on->playEnabled &&
         !on->showEmptyActiveHint &&
         off && off->showBanner && !off->playEnabled &&
         off->showEmptyActiveHint &&
         off->showOpenManager && off->showEnabledLabel &&
         rs == 2 && dg == 2 + 31 && un == 1 &&
         rn == 7 && !after && p.refusals() == 1;
}

}  // namespace linkpoint::gesturesquickplay
