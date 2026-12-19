/* SettingsPanelSearchPolicy — mirror cycle 767.
 * Origin: Android 5874d684 "Make every settings
 * panel subtitle and category searchable" (queued;
 * c767 deltas Android c719f72a..3662b97d 6c/29f +
 * Apple a1c87a55..d6b62811 1c/2f carry no genuine
 * user-facing change: test/decompose/rename only),
 * translated to Linux: Qt6 desktop preferences
 * window, mouse+keyboard, resizable multi-window
 * over base linuxX64/linuxArm64 C ABI. Panel state
 * arrives from base/Qt catalogue; this governs
 * only which text settings search may match.
 *
 * D-C767-1 all 19 panels, all subtitle variants:
 *   every panel's displayed subtitle vocabulary is
 *   searchable, every state variant (not only the
 *   currently shown one), resolved from the same
 *   catalogue KEYs the headers display, blank
 *   format args where only template words matter.
 *   Dynamic subtitles (brand/appearance/graphics/
 *   Lovense/advanced/diagnostics) are passed in
 *   resolved by the caller; appearance also takes
 *   caller-resolved toggle vocabulary. A visible
 *   subtitle word must never find nothing.
 * D-C767-2 localized category beside English:
 *   10 categories, exact settings_panel_category_*
 *   KEYs, distinct non-blank titles; searchable
 *   text appends BOTH the English enum name
 *   (OVERVIEW..DIAGNOSTICS, retained) and the
 *   localized category, so "stockage" and
 *   "storage" both find backup in a French locale.
 * D-C767-3 filter semantics unchanged: query
 *   trimmed, tokenised, every token must be a
 *   substring of normalized (lowercase + diacritic-
 *   folded) title+subtitle+keywords+category;
 *   empty query returns all panels in order;
 *   "connectivite" matches "Connectivité".
 * D-C767-4 Qt consumer: KEY-only, objectName +
 *   polite AT-SPI, no focus steal, keyboard-first
 *   (Ctrl+F focuses search, Esc clears); counters
 *   matched/filtered; teardown clears + refuses
 *   counting (matching stays pure/safe).
 * Defects not copied: five-panel-only subtitles;
 * English-only category search; current-state-only
 * subtitle vocabulary; hardcoded English toggle
 * words; duplicate/blank category titles.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::settingspanelsearch {

inline constexpr int kCycle = 767;
inline constexpr int kDecisions = 4;
inline constexpr int kPanelCount = 19;
inline constexpr int kCategoryCount = 10;
inline constexpr int kSubtitleKeyCount = 35;
inline constexpr int kDynamicPanelCount = 6;
inline constexpr const char* kStatusObjectName =
    "settings_panel_search_status";
inline constexpr const char* kStatusKey =
    "shell.settings.panel_search_status";

struct Category { const char* enumName; const char* key; };
inline constexpr Category kCategories[kCategoryCount] = {
  {"OVERVIEW", "settings_panel_category_overview"},
  {"APPEARANCE", "settings_panel_category_appearance"},
  {"NOTIFICATIONS", "settings_panel_category_notifications"},
  {"CONNECTIVITY", "settings_panel_category_connectivity"},
  {"GRAPHICS", "settings_panel_category_graphics"},
  {"CONTROLS", "settings_panel_category_controls"},
  {"INTEGRATIONS", "settings_panel_category_integrations"},
  {"SECURITY", "settings_panel_category_security"},
  {"STORAGE", "settings_panel_category_storage"},
  {"DIAGNOSTICS", "settings_panel_category_diagnostics"},
};

struct Panel { const char* key; int category; bool dynamic; };
inline constexpr Panel kPanels[kPanelCount] = {
  {"settings_brand_header", 0, true},
  {"settings_appearance_panel", 1, true},
  {"settings_language_panel", 1, false},
  {"settings_display_name_panel", 1, false},
  {"settings_keyword_alerts_panel", 2, false},
  {"settings_notifications_panel", 2, false},
  {"settings_connection_panel", 3, false},
  {"settings_account_maturity_panel", 1, false},
  {"settings_graphics_panel", 4, true},
  {"settings_controls_panel", 5, false},
  {"settings_hud_overlay_layout_panel", 5, false},
  {"settings_chat_translation_panel", 2, false},
  {"settings_chat_intelligence_panel", 2, false},
  {"settings_lovense_panel", 6, true},
  {"settings_advanced_panel", 6, true},
  {"settings_local_region_panel", 6, false},
  {"settings_security_panel", 7, false},
  {"settings_backup_restore_reset_panel", 8, false},
  {"settings_diagnostics_panel", 9, true},
};

inline const Panel* panelByKey(const std::string& key) {
  for (const auto& p : kPanels)
    if (key == p.key) return &p;
  return nullptr;
}

/* D-C767-1: subtitle catalogue KEYs, all variants. */
inline std::vector<const char*> subtitleKeys(
    const std::string& panelKey) {
  using V = std::vector<const char*>;
  if (panelKey == "settings_language_panel")
    return V{"settings_language_system_default_summary"};
  if (panelKey == "settings_display_name_panel")
    return V{"social_display_name_format_display_and_username",
             "social_display_name_format_display_only",
             "social_display_name_format_legacy_only"};
  if (panelKey == "settings_keyword_alerts_panel")
    return V{"settings_keyword_alerts_subtitle"};
  if (panelKey == "settings_notifications_panel")
    return V{"settings_notifications_panel_subtitle",
             "settings_notifications_panel_subtitle_blocked"};
  if (panelKey == "settings_connection_panel")
    return V{"settings_connection_subtitle_reconnect_on",
             "settings_connection_subtitle_reconnect_off",
             "settings_connection_subtitle_battery_unrestricted",
             "settings_connection_subtitle_battery_optimized",
             "settings_connection_subtitle_battery_restricted"};
  if (panelKey == "settings_account_maturity_panel")
    return V{"settings_maturity_subtitle_current_max",
             "settings_maturity_subtitle_current_only",
             "settings_maturity_subtitle_unavailable"};
  if (panelKey == "settings_controls_panel")
    return V{"settings_controls_subtitle_gamepad",
             "settings_controls_subtitle_haptics_active",
             "settings_controls_subtitle_haptics_off"};
  if (panelKey == "settings_hud_overlay_layout_panel")
    return V{"hud_layout_panel_subtitle"};
  if (panelKey == "settings_chat_translation_panel")
    return V{"settings_chat_translation_subtitle"};
  if (panelKey == "settings_chat_intelligence_panel")
    return V{"settings_chat_ai_capability_aicore",
             "settings_chat_ai_capability_downloadable",
             "settings_chat_ai_capability_downloading",
             "settings_chat_ai_capability_extractive"};
  if (panelKey == "settings_local_region_panel")
    return V{"settings_local_region_status_idle",
             "settings_local_region_status_starting",
             "settings_local_region_status_hosting_lan",
             "settings_local_region_status_hosting_device",
             "settings_local_region_status_failed"};
  if (panelKey == "settings_security_panel")
    return V{"settings_security_subtitle_unavailable",
             "settings_security_subtitle_payments_all",
             "settings_security_subtitle_payments_threshold",
             "settings_security_subtitle_saved_accounts",
             "settings_security_subtitle_off"};
  if (panelKey == "settings_backup_restore_reset_panel")
    return V{"settings_backup_panel_subtitle"};
  return V{}; /* dynamic panels: caller-resolved text */
}

/* D-C767-3: lowercase + diacritic fold (UTF-8 aware
 * for Latin-1 precomposed + combining marks). */
inline std::string normalize(const std::string& in) {
  std::string out;
  for (size_t i = 0; i < in.size();) {
    unsigned char c = static_cast<unsigned char>(in[i]);
    if (c < 0x80) {
      out += static_cast<char>(
          (c >= 'A' && c <= 'Z') ? c + 32 : c);
      ++i; continue;
    }
    if ((c & 0xE0) == 0xC0 && i + 1 < in.size()) {
      unsigned cp = ((c & 0x1F) << 6) |
          (static_cast<unsigned char>(in[i+1]) & 0x3F);
      ++i; i += 1;
      if (cp >= 0x300 && cp <= 0x36F) continue;
      char base = 0;
      if ((cp>=0xC0&&cp<=0xC5)||(cp>=0xE0&&cp<=0xE5)) base='a';
      else if (cp==0xC6||cp==0xE6) { out+="ae"; continue; }
      else if (cp==0xC7||cp==0xE7) base='c';
      else if ((cp>=0xC8&&cp<=0xCB)||(cp>=0xE8&&cp<=0xEB)) base='e';
      else if ((cp>=0xCC&&cp<=0xCF)||(cp>=0xEC&&cp<=0xEF)) base='i';
      else if (cp==0xD0||cp==0xF0) base='d';
      else if (cp==0xD1||cp==0xF1) base='n';
      else if ((cp>=0xD2&&cp<=0xD6)||(cp>=0xF2&&cp<=0xF6)||cp==0xD8||cp==0xF8) base='o';
      else if ((cp>=0xD9&&cp<=0xDC)||(cp>=0xF9&&cp<=0xFC)) base='u';
      else if (cp==0xDD||cp==0xFD||cp==0xFF) base='y';
      else if (cp==0xDE||cp==0xFE) { out+="th"; continue; }
      else if (cp==0xDF) { out+="ss"; continue; }
      else if (cp==0x152||cp==0x153) { out+="oe"; continue; }
      if (base) { out += base; continue; }
      out += in.substr(i-2, 2); continue;
    }
    out += in[i++];
  }
  return out;
}

inline std::vector<std::string> tokens(const std::string& q) {
  std::vector<std::string> t; std::string cur;
  for (char c : normalize(q)) {
    if (c==' '||c=='\t'||c=='\n'||c=='\r') {
      if (!cur.empty()) { t.push_back(cur); cur.clear(); }
    } else cur += c;
  }
  if (!cur.empty()) t.push_back(cur);
  return t;
}

/* D-C767-2/3: searchable text for one panel. */
inline std::string searchableText(
    const Panel& panel, const std::string& title,
    const std::string& subtitleVocabulary,
    const std::string& keywords,
    const std::string& localizedCategory) {
  std::string s = title + " " + subtitleVocabulary;
  if (!keywords.empty()) s += " " + keywords;
  s += " ";
  s += kCategories[panel.category].enumName;
  if (!localizedCategory.empty()) s += " " + localizedCategory;
  return normalize(s);
}

inline bool matches(const Panel& panel,
                    const std::string& query,
                    const std::string& title,
                    const std::string& subtitleVocabulary,
                    const std::string& keywords,
                    const std::string& localizedCategory) {
  auto toks = tokens(query);
  if (toks.empty()) return true;
  std::string hay = searchableText(panel, title,
      subtitleVocabulary, keywords, localizedCategory);
  for (const auto& tok : toks)
    if (hay.find(tok) == std::string::npos) return false;
  return true;
}

inline bool settingsPanelSearchOk767() {
  if (kCycle != 767 || kDecisions != 4) return false;
  int dyn = 0, keys = 0;
  for (const auto& p : kPanels) {
    if (p.dynamic) ++dyn;
    keys += static_cast<int>(subtitleKeys(p.key).size());
    if (p.category < 0 || p.category >= kCategoryCount)
      return false;
  }
  return dyn == kDynamicPanelCount &&
         keys == kSubtitleKeyCount;
}

class Policy {
 public:
  bool match(const Panel& p, const std::string& q,
             const std::string& title,
             const std::string& subtitle,
             const std::string& keywords,
             const std::string& localizedCategory) {
    bool m = matches(p, q, title, subtitle, keywords,
                     localizedCategory);
    if (!tornDown_) { if (m) ++matched_; else ++filtered_; }
    return m;
  }
  int64_t matched() const { return matched_; }
  int64_t filtered() const { return filtered_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    matched_ = filtered_ = 0; tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t matched_ = 0, filtered_ = 0;
};

}  // namespace linkpoint::settingspanelsearch
