/* HudVisibilityL10nPolicy - c852.
 * Origin: Apple a62d8259 s1682 "HUD
 * visibility catalog x11 + localized
 * labels" (Android 2679861b origin):
 * 14 hud_visibility_* keys x11 verbatim,
 * typed keys, HudClusterVisibilityLabels
 * localized(in:) with per-field English
 * degradation, QuickPrefs binds labels.
 * Linux gap grep-verified: no
 * hud_visibility_* key in this tree;
 * c850/c849 etc. untouched. Newest
 * Android 81be326f..ac80038d / Apple
 * a62d8259..37661d65 origin deltas are
 * the origin legs' to extract, not
 * guessed here.
 * Translated to Linux parameters: Qt6
 * desktop Quick Prefs QGroupBox of
 * QCheckBox cluster rows (mouse+
 * keyboard, Tab order = fixed cluster
 * order), stable unlocalized
 * objectNames, AT-SPI title+summary,
 * base linuxX64/linuxArm64 C ABI. No
 * SwiftUI surface copied; widget mount
 * is the Qt shell's (U-66). Cluster
 * visibility state itself is c850-era
 * settings, not re-owned here.
 *
 * D-C852-1 catalog: 14 keys x11, sorted
 *   KEY-only in kKeys; fields section,
 *   top-bar, movement-pad, action-
 *   cluster, bottom-chat-bar, minimap,
 *   performance (title+summary each =
 *   13) + show-all button. English
 *   seams byte-identical to Android/
 *   Apple defaults.
 * D-C852-2 per-field degradation: a
 *   caller-resolved value is trimmed;
 *   blank, the raw KEY itself, '%'
 *   bearing, or control-bearing falls
 *   back to that field's English seam
 *   ONLY -- other fields keep their
 *   localized values. Unknown locale
 *   degrades every field to English.
 * D-C852-3 row order: fixed cluster
 *   enum order (top, movement, action,
 *   bottom, minimap, performance),
 *   never sorted by localized title
 *   text. objectName per row is the
 *   unlocalized hud_visibility_<cluster>
 *   so AT-SPI/automation survive locale
 *   switches.
 * D-C852-4 consumer: resolveAll counts
 *   resolves/degraded-fields/unknown-
 *   locale; teardown refuses. Show-all
 *   is a button label only here -- its
 *   primary-only action semantics stay
 *   with the visibility settings policy.
 * Defects not copied: none in origin;
 *   localized-text ordering (c851
 *   defect class) avoided by D-C852-3.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::hudvisibility {

inline constexpr int kCycle = 852;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 14;
inline constexpr int kLocaleCount = 11;
inline constexpr int kClusterCount = 6;
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};

// Field order (struct order), not catalog order.
inline constexpr std::array<const char*, 14> kFieldKeys = {
    "hud_visibility_section_title",
    "hud_visibility_top_bar_title",
    "hud_visibility_top_bar_summary",
    "hud_visibility_movement_pad_title",
    "hud_visibility_movement_pad_summary",
    "hud_visibility_action_cluster_title",
    "hud_visibility_action_cluster_summary",
    "hud_visibility_bottom_chat_bar_title",
    "hud_visibility_bottom_chat_bar_summary",
    "hud_visibility_minimap_title",
    "hud_visibility_minimap_summary",
    "hud_visibility_performance_title",
    "hud_visibility_performance_summary",
    "hud_visibility_show_all_button"};
inline constexpr std::array<const char*, 14> kEnglish = {
    "2D HUD Visibility",
    "Top Essentials Bar",
    "Audio, Voice, Quick Prefs, and Tools pills",
    "Movement Pad",
    "On-screen joystick or directional buttons",
    "Action Cluster",
    "Fly, Camera, and worn HUD controls",
    "Bottom Chat Bar",
    "Local chat composer and quick history",
    "Mini-Map",
    "Floating 3D region mini-map overlay",
    "Performance Overlays",
    "Render stats, FPS monitor, and lag meter",
    "Show All HUD"};
// Sorted catalog order as landed x11.
inline constexpr std::array<const char*, 14> kKeys = {
    "hud_visibility_action_cluster_summary",
    "hud_visibility_action_cluster_title",
    "hud_visibility_bottom_chat_bar_summary",
    "hud_visibility_bottom_chat_bar_title",
    "hud_visibility_minimap_summary",
    "hud_visibility_minimap_title",
    "hud_visibility_movement_pad_summary",
    "hud_visibility_movement_pad_title",
    "hud_visibility_performance_summary",
    "hud_visibility_performance_title",
    "hud_visibility_section_title",
    "hud_visibility_show_all_button",
    "hud_visibility_top_bar_summary",
    "hud_visibility_top_bar_title"};
// D-C852-3 fixed cluster order + objectNames.
inline constexpr std::array<const char*, 6> kClusters = {
    "top_bar", "movement_pad", "action_cluster",
    "bottom_chat_bar", "minimap", "performance"};
inline constexpr const char* kObjectNamePrefix =
    "hud_visibility_";

struct Labels {
  std::array<std::string, 14> field;
  const std::string& sectionTitle() const {
    return field[0];
  }
  const std::string& showAll() const { return field[13]; }
  // Cluster i title/summary field indices.
  const std::string& clusterTitle(int i) const {
    return field[1 + 2 * i];
  }
  const std::string& clusterSummary(int i) const {
    return field[2 + 2 * i];
  }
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
  // D-C852-2: per-field degradation.
  std::optional<Labels> resolveAll(
      const std::string& locale,
      const std::array<std::string, 14>& values) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++resolves_;
    const bool known = knownLocale(locale);
    if (!known) ++unknownLocale_;
    Labels out;
    for (int i = 0; i < kKeyCount; ++i) {
      std::string v = known ? trim(values[i]) : "";
      bool bad = v.empty() || v == kFieldKeys[i] ||
                 v.find('%') != std::string::npos;
      for (unsigned char c : v)
        if (c < 0x20 || c == 0x7f) bad = true;
      if (bad) {
        ++degraded_;
        out.field[i] = kEnglish[i];
      } else {
        out.field[i] = v;
      }
    }
    return out;
  }

  // D-C852-3: stable unlocalized row objectName.
  std::optional<std::string> rowObjectName(int cluster) {
    if (tornDown_ || cluster < 0 ||
        cluster >= kClusterCount) {
      ++refusals_;
      return std::nullopt;
    }
    return std::string(kObjectNamePrefix) +
           kClusters[cluster];
  }

  void teardown() { tornDown_ = true; }
  int resolves() const { return resolves_; }
  int degraded() const { return degraded_; }
  int unknownLocale() const { return unknownLocale_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int resolves_ = 0, degraded_ = 0;
  int unknownLocale_ = 0, refusals_ = 0;
};

inline bool hudVisibilityOk852() {
  Policy p;
  std::array<std::string, 14> vals;
  for (int i = 0; i < 14; ++i) vals[i] = "L";
  vals[0] = "  Sichtbarkeit  ";   // trimmed, kept
  vals[1] = "";                    // blank -> English
  vals[3] = kFieldKeys[3];         // raw key -> English
  vals[5] = "%1$s";                // % -> English
  vals[7] = std::string("a\x01" "b");  // control
  auto de = p.resolveAll("de", vals);
  auto xx = p.resolveAll("xx", vals);
  auto row0 = p.rowObjectName(0);
  auto row5 = p.rowObjectName(5);
  auto badRow = p.rowObjectName(6);
  const int rs = p.resolves(), dg = p.degraded(),
            un = p.unknownLocale(), rf = p.refusals();
  p.teardown();
  auto after = p.resolveAll("de", vals);
  bool sorted = true;
  for (int i = 1; i < 14; ++i)
    if (std::strcmp(kKeys[i - 1], kKeys[i]) >= 0)
      sorted = false;
  return kCycle == 852 && kDecisions == 4 &&
         kKeyCount == 14 && kLocaleCount == 11 &&
         kClusterCount == 6 && sorted && de && xx &&
         de->sectionTitle() == "Sichtbarkeit" &&
         de->clusterTitle(0) == "Top Essentials Bar" &&
         de->clusterSummary(0) == "L" &&
         de->clusterTitle(1) == "Movement Pad" &&
         de->clusterTitle(2) == "Action Cluster" &&
         de->clusterTitle(3) == "Bottom Chat Bar" &&
         de->showAll() == "L" &&
         xx->sectionTitle() == "2D HUD Visibility" &&
         xx->showAll() == "Show All HUD" &&
         row0 && *row0 == "hud_visibility_top_bar" &&
         row5 && *row5 == "hud_visibility_performance" &&
         !badRow && rs == 2 && dg == 4 + 14 && un == 1 &&
         rf == 1 && !after;
}

}  // namespace linkpoint::hudvisibility
