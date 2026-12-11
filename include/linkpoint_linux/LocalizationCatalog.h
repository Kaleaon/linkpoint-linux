/*
 * Linkpoint Viewer for Linux — localization catalog + guardrail
 * policy (mirror cycle 457A, Android PR #115 sub-chunk A).
 *
 * SPDX-License-Identifier: MIT
 *
 * Source of truth: Android feature 188999315f0a0a76770556d2035a2c4719290bd8
 * (merge e3216501, 66 files +2168/-873) as consolidated at Android
 * HEAD 6030ffad: five domain catalogs strings_{shell,world,
 * settings,social,commerce}.xml (HEAD: 738 <string> + 8 <plurals>;
 * feature: 754 + 8 — later consolidation removed 20, added 4,
 * changed 4), UiLocalizationCoverageTest (+271), debug
 * isPseudoLocalesEnabled=true, model labels as resource IDs +
 * sealed RenderFallbackReason. Call-site migration is 457B, NOT
 * this chunk.
 *
 * Linux translation (Qt parameters, not an Android copy):
 *  - Catalog domains become QTranslator contexts "shell",
 *    "world", "settings", "social", "commerce" (the existing
 *    U-63 contexts in Strings.h are dotted-key prefixes; the
 *    346-key U-63 en/fr/ja .ts catalog is CREDITED and stays
 *    separate — PR #115's 738 English source strings have no
 *    translations yet on any platform, none are invented here).
 *  - Android %1$s/%1$d positional args become Qt %1/%2 + .arg()
 *    (order-free in translation); Qt numerus %n + <numerusform>
 *    carries plurals. This header validates the Android source
 *    form and pins the Qt mapping policy; it is Qt-free so the
 *    guardrail runs in the harness without Qt 6.
 *  - Fallback: missing .qm / missing translation / missing key
 *    renders the English source literal, never blank, never the
 *    key (QCoreApplication::translate returns source; Strings.h
 *    lpTr already relies on this). Pseudo-locale (Android
 *    en-rXA, debug only) maps to a generated accented/expanded
 *    en-XA .qm in debug builds only — D-C457-3, not shipped.
 */
#ifndef LINKPOINT_LINUX_LOCALIZATION_CATALOG_H
#define LINKPOINT_LINUX_LOCALIZATION_CATALOG_H

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint {
namespace l10n {

// ---- Catalog shape (HEAD form pinned; feature form recorded) ----
struct Domain { const char* file; const char* context;
  int headStrings; int headPlurals; int featureStrings;
  int featurePlurals; };
inline const std::vector<Domain>& domains() {
  static const std::vector<Domain> v = {
    {"strings_shell.xml",    "shell",    223, 0, 226, 0},
    {"strings_world.xml",    "world",    153, 4, 154, 4},
    {"strings_settings.xml", "settings", 156, 0, 159, 0},
    {"strings_social.xml",   "social",   148, 3, 157, 3},
    {"strings_commerce.xml", "commerce",  58, 1,  58, 1},
  };
  return v;
}
inline constexpr int kHeadStrings = 738;
inline constexpr int kHeadPlurals = 8;
inline constexpr int kFeatureStrings = 754;
inline constexpr int kFeaturePlurals = 8;
// Guardrail floors (UiLocalizationCoverageTest): totals include
// the pre-existing strings.xml on Android; Linux applies the
// same floors to its domain catalogs.
inline constexpr int kMinCatalogStrings = 400;
inline constexpr int kMinCatalogPlurals = 5;
inline constexpr int kMinUiFiles = 55;
inline constexpr double kMinCoverage = 0.95;
// Existing Linux U-63 catalog, credited not re-landed.
inline constexpr int kU63Keys = 346;
inline constexpr int kU63Languages = 3;  // en, fr, ja

// The 8 plurals (name, one, other) — identical feature/HEAD.
struct Plural { const char* domain; const char* name;
  const char* one; const char* other; };
inline const std::vector<Plural>& plurals() {
  static const std::vector<Plural> v = {
    {"commerce","upload_cost_linden","L$%1$d","L$%1$d"},
    {"social","chat_group_notice_count","%1$d notice","%1$d notices"},
    {"social","chat_group_notices_button","Notices (%1$d)","Notices (%1$d)"},
    {"social","radar_nearby_count_header",
     "%1$d nearby (this region) \xC2\xB7 20m say / 96m shout rings",
     "%1$d nearby (this region) \xC2\xB7 20m say / 96m shout rings"},
    {"world","world_gestures_active_subtitle",
     "%1$d active \xC2\xB7 tap play to use a gesture in-world",
     "%1$d active \xC2\xB7 tap play to use a gesture in-world"},
    {"world","world_gestures_active_section",
     "Active Gestures (%1$d)","Active Gestures (%1$d)"},
    {"world","world_gestures_inventory_section",
     "Inventory Gestures (%1$d)","Inventory Gestures (%1$d)"},
    {"world","world_gesture_step_count","%1$d step","%1$d steps"},
  };
  return v;
}
// English quantity selection; other locales use their Qt/CLDR
// plural rule over numerusforms, falling back to "other".
inline const char* quantityForm(long long n) {
  return n == 1 ? "one" : "other";
}
inline std::string pluralText(const Plural& p, long long n) {
  return n == 1 ? p.one : p.other;
}

// ---- Coverage guardrail (exact Android algorithm) ----
inline const std::vector<std::string>& exemptExactTokens() {
  static const std::vector<std::string> v = {"L$", "FPS", "HUD", "GLES", "PBR", "UUID", "SLURL", "MCP", "AO", "RLVa", "EEP", "BOM", "LSL", "LOD", "VRAM", "RGB", "XYZ", "X", "Y", "Z", "W", "2D", "3D", "360°", "UI", "IM", "ID", "IP", "URL", "HTTP", "HTTPS", "UDP", "TCP", "DNS", "API", "JSON", "GLSL", "GLB", "DAE", "PNG", "JPEG", "J2K", "WAV", "OGG", "BVH", "ANIM", "COLLADA", "glTF", "MFA", "TOTP", "1x", "2x", "4x", "MS", "KB", "MB", "GB", "Hz", "dB", "m", "km", "s", "A", "B", "C", "D", "L1", "L2", "R1", "R2", "LB", "RB", "LT", "RT", "D-Pad", "L3", "R3", "Start", "Select"};
  return v;
}
inline const std::vector<std::string>& exemptUnits() {
  static const std::vector<std::string> v = {"m", "s", "ms", "px", "dp", "KB", "MB", "GB", "FPS", "Hz", "dB", "x", "X", "Y", "Z", "L"};
  return v;
}

inline bool isExemptToken(const std::string& s) {
  const auto& v = exemptExactTokens();
  return std::find(v.begin(), v.end(), s) != v.end();
}
inline bool isExemptUnit(const std::string& s) {
  const auto& v = exemptUnits();
  return std::find(v.begin(), v.end(), s) != v.end();
}
inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) ++a;
  while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
  return s.substr(a, b - a);
}
// Literal-only text of a Kotlin string body: escapes dropped,
// $name and ${...} interpolation dropped (hasInterpolation set).
inline std::pair<std::string, bool> extractLiteralOnlyText(
    const std::string& raw) {
  std::string sb; bool interp = false;
  for (size_t i = 0; i < raw.size();) {
    char ch = raw[i];
    if (ch == '\\' && i + 1 < raw.size()) { i += 2; continue; }
    if (ch == '$' && i + 1 < raw.size() && raw[i + 1] == '{') {
      interp = true; int depth = 1; size_t j = i + 2; bool inStr = false;
      while (j < raw.size() && depth > 0) {
        char c = raw[j];
        if (inStr) {
          if (c == '\\') { j += 2; continue; }
          if (c == '"') inStr = false;
        } else {
          if (c == '"') inStr = true;
          else if (c == '{') ++depth;
          else if (c == '}') --depth;
        }
        ++j;
      }
      i = j; continue;
    }
    if (ch == '$' && i + 1 < raw.size() &&
        (std::isalpha((unsigned char)raw[i + 1]) || raw[i + 1] == '_')) {
      interp = true; size_t j = i + 1;
      while (j < raw.size() &&
             (std::isalnum((unsigned char)raw[j]) || raw[j] == '_')) ++j;
      i = j; continue;
    }
    sb += ch; ++i;
  }
  return {trim(sb), interp};
}
inline std::vector<std::string> alphaWords(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (char c : s) {
    if (std::isalpha((unsigned char)c)) cur += c;
    else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
inline bool isNonExemptEnglishLiteral(const std::string& raw) {
  auto [lit, interp] = extractLiteralOnlyText(raw);
  if (lit.empty() || isExemptToken(lit)) return false;
  auto words = alphaWords(lit);
  if (words.empty()) return false;
  if (interp && std::all_of(words.begin(), words.end(),
        [](const std::string& w) { return isExemptUnit(w); }))
    return false;
  return true;
}
struct Coverage { int localized; int hardcoded; int total;
  double ratio; bool pass; };
inline Coverage coverage(int localized, int hardcoded) {
  int total = localized + hardcoded;
  double ratio = total > 0 ? (double)localized / total : 0.0;
  return {localized, hardcoded, total, ratio,
          total > 0 && ratio >= kMinCoverage};
}

// ---- Format-argument policy ----
// Android guardrail regex: (?<!%)%(?!%|\d+\$)[sdfoxegac]
// i.e. %% is a literal percent; every real arg is numbered
// positional (%1$s, %2$d, ... up to %7$s in the HEAD catalog).
inline bool hasUnnumberedFormat(const std::string& text) {
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') continue;
    if (i > 0 && text[i - 1] == '%') continue;  // (?<!%)
    if (i + 1 < text.size() && text[i + 1] == '%') continue;
    size_t j = i + 1; bool digits = false;
    while (j < text.size() && std::isdigit((unsigned char)text[j])) {
      ++j; digits = true;
    }
    if (digits && j < text.size() && text[j] == '$') continue;
    if (i + 1 < text.size() &&
        std::string("sdfoxegac").find(text[i + 1]) != std::string::npos)
      return true;
  }
  return false;
}
// formatted="false" exempts a <string> (exactly one in HEAD:
// settings_cache_settings_automatically_evicts_older_cached_files,
// its %% is literal); plurals items are never exempt. The
// pre-existing strings.xml is exempt on Android — Linux domain
// catalogs get no such blanket exemption (D-C457-2).
inline bool formatViolation(const std::string& text, bool isPluralItem,
                            bool formattedFalse) {
  if (!isPluralItem && formattedFalse) return false;
  return hasUnnumberedFormat(text);
}
struct FormatArg { int position; char type; };
inline std::vector<FormatArg> formatArgs(const std::string& text) {
  std::vector<FormatArg> out;
  for (size_t i = 0; i + 3 < text.size(); ++i) {
    if (text[i] != '%' || !std::isdigit((unsigned char)text[i + 1]))
      continue;
    size_t j = i + 1; int pos = 0;
    while (j < text.size() && std::isdigit((unsigned char)text[j]))
      pos = pos * 10 + (text[j++] - '0');
    if (j + 1 < text.size() && text[j] == '$' &&
        std::string("sdfoxegac").find(text[j + 1]) != std::string::npos) {
      out.push_back({pos, text[j + 1]}); i = j + 1;
    }
  }
  return out;
}
inline int maxFormatPosition(const std::string& text) {
  int m = 0;
  for (auto a : formatArgs(text)) m = std::max(m, a.position);
  return m;
}
// Qt mapping: %1$s/%1$d -> %1 (type carried by .arg overload);
// %% -> literal %. Translation may reorder %n placeholders.
inline std::string toQtFormat(const std::string& android) {
  std::string out;
  for (size_t i = 0; i < android.size();) {
    if (android[i] == '%' && i + 1 < android.size() &&
        android[i + 1] == '%') { out += '%'; i += 2; continue; }
    auto args = formatArgs(android.substr(i));
    if (android[i] == '%' && !args.empty() &&
        android.find('$', i) != std::string::npos &&
        android.find('$', i) < i + 5) {
      size_t dollar = android.find('$', i);
      out += android.substr(i, dollar - i);  // %<pos>
      i = dollar + 2;  // skip $ + type char
      continue;
    }
    out += android[i++];
  }
  return out;
}

// ---- Catalog validity (duplicate / completeness) ----
// Key identity is "<tag>:<name>" across ALL catalog files
// (Android includes strings.xml in the same seen-set).
inline bool duplicateKey(const std::vector<std::pair<std::string,
    std::string>>& tagNames) {
  std::set<std::string> seen;
  for (auto& tn : tagNames) {
    if (tn.second.empty()) return true;  // name must be non-blank
    if (!seen.insert(tn.first + ":" + tn.second).second) return true;
  }
  return false;
}
inline bool pluralComplete(const std::vector<std::string>& quantities) {
  std::set<std::string> q(quantities.begin(), quantities.end());
  return q.count("one") && q.count("other");
}
inline bool catalogFloorsMet(int strings, int pluralsCount) {
  return strings >= kMinCatalogStrings &&
         pluralsCount >= kMinCatalogPlurals;
}

// ---- Model labels (resource IDs, never prose in the model) ----
struct BackendLabel { const char* key; const char* shortLabel;
  const char* nameKey; const char* nameEn;
  const char* subtitleKey; const char* subtitleEn; };
inline const std::vector<BackendLabel>& backendLabels() {
  static const std::vector<BackendLabel> v = {
    {"filament", "Filament", "render_engine_filament_name",
     "Filament (PBR)", "render_engine_filament_subtitle",
     "Physically based PBR materials, sky IBL, cascaded sun "
     "shadows, and bloom"},
    {"opengl_es", "OpenGL ES", "render_engine_gles_name",
     "OpenGL ES (Lumiya)", "render_engine_gles_subtitle",
     "Lightweight GLES 3.0 (with ES 2.0 fallback) shader & "
     "draw-list engine modeled on Lumiya"},
  };
  return v;
}
enum class RenderFallbackKind { None, GlesVersionTooLow,
  FilamentInitFailed };
inline const char* fallbackKey(RenderFallbackKind k) {
  switch (k) {
    case RenderFallbackKind::GlesVersionTooLow:
      return "render_fallback_gles_too_low";
    case RenderFallbackKind::FilamentInitFailed:
      return "render_fallback_filament_init_failed";
    default: return "";
  }
}
inline const char* fallbackEnglish(RenderFallbackKind k) {
  switch (k) {
    case RenderFallbackKind::GlesVersionTooLow:
      return "This device reports OpenGL ES %1$d.%2$d, while "
        "Filament requires OpenGL ES 3.0+. Linkpoint "
        "automatically switched to the OpenGL ES engine.";
    case RenderFallbackKind::FilamentInitFailed:
      return "Filament could not initialize on this GPU (%1$s). "
        "Linkpoint automatically switched to the OpenGL ES engine.";
    default: return "";
  }
}
inline constexpr const char* kFallbackBannerKey =
    "render_fallback_running_gles";
inline constexpr const char* kFallbackBannerEn =
    "Running on OpenGL ES (%1$s).";

// ---- Fallback + pseudo-locale policy ----
// Resolution ladder: installed translation -> English source.
// Never blank, never the key, never a startup failure.
inline std::string resolve(const std::string& source,
                           const std::string& translation,
                           bool catalogInstalled) {
  if (catalogInstalled && !translation.empty()) return translation;
  return source;
}
inline bool pseudoLocaleAllowed(bool debugBuild) { return debugBuild; }
inline constexpr const char* kPseudoLocale = "en-XA";  // Android en-rXA

// 457A plan: catalog domains pinned, guardrail exact, plurals
// complete, format positional, fallback source, model labels
// by key, pseudo debug-only, U-63 credited separate, call
// sites deferred to 457B (not claimed here).
inline bool planOk(bool domainsPinned, bool guardrailExact,
    bool pluralsComplete, bool formatPositional,
    bool fallbackSource, bool modelByKey, bool pseudoDebugOnly,
    bool u63Credited, bool callSitesDeferred) {
  return domainsPinned && guardrailExact && pluralsComplete &&
    formatPositional && fallbackSource && modelByKey &&
    pseudoDebugOnly && u63Credited && callSitesDeferred;
}

}  // namespace l10n
}  // namespace linkpoint
#endif
