/* Mirror cycle 568: Android PR #569 "feat(locale): add
 * top-bar language pill and searchable LanguagePickerSheet".
 * Qt-free exact contract, Linux desktop (C++ + Qt6,
 * keyboard-first, multi-window, XDG). Origin merge
 * fd60d7fb7e1e24407d171d01cfbfb93d80d00e6e, head
 * 64337e38bdd779a6acbdbce74d1d362e6a47fddf, base
 * e00c5c5b5cd744d1fb92a841f964a781e8c071d5, 32 files
 * +1549/-80, read exact via PAT gh.py pulls/569+files.
 * Qt6 wiring + base linux .so U-66 pending, contract-only.
 *
 * D-C568-1 catalog: exactly 11 entries (c586 PR #649) en/es/fr/de/it/pt-BR/ru/ja/ko/zh-CN/ar, pill codes EN..AR, autonyms in
 * own script (English, Espanol-acute, Francais-cedilla,
 * Deutsch, Portugues-circumflex, Japanese, Korean,
 * Simplified-Chinese, Arabic), search keywords as pinned
 * below, RTL only ar. System default tag is "" (empty).
 * Autonyms never localize: a user stranded in an unfamiliar
 * UI language recovers by recognising their own script.
 * D-C568-2 normalize/byTag: trim, '_'->'-', exact
 * case-insensitive tag match first, then primary-subtag
 * match (es-MX->es, pt_BR->pt, zh-CN/zh-Hans-CN->zh-Hans,
 * ar-SA->ar, en-US->en). Empty/blank/null -> "". Unknown
 * (xx-UNKNOWN) -> "" on Android silently; Linux keeps the
 * stored-value result but flags it (normalizeFlagged) so
 * the shell logs + shows System default, never pretending
 * the unknown tag was honoured. zh-Hant also collapses to
 * zh-Hans by primary match on Android -- recorded, not
 * silently "fixed" here; a Traditional entry is a catalog
 * decision, not a normalization invention.
 * D-C568-3 resolve/pill/system-name: active = selected if
 * known, else system locale if known, else EN default.
 * Pill shows the 2-letter code of the RESOLVED language
 * (system FR -> "FR" with nothing selected). System-row
 * subtitle = autonym of system language, else the locale's
 * own display name (QLocale::nativeLanguageName), else
 * "English". isRtl: explicit selection wins; else system
 * entry; else RTL primary set {ar,fa,he,iw,ps,ur,yi} so an
 * unsupported RTL system locale still mirrors layout.
 * D-C568-4 filter: blank query -> system row + all 9.
 * Else case-insensitive substring over autonym, pill code,
 * tag, keywords; system row matches its localized label,
 * its native subtitle, or literal "system default". No
 * match at all -> empty state naming the trimmed query.
 * Linux adds ASCII/diacritic folding (espanol/francais/
 * portugues match even without the keyword crutch) and
 * trims/collapses the query; Android relies on hand-listed
 * unaccented keywords only.
 * D-C568-5 picker (Qt6 translation, not bottom sheet):
 * modal QDialog "language_picker_sheet", max width 640,
 * title + close ("language_sheet_close"), autofocused
 * search QLineEdit ("language_sheet_search", clear button
 * "language_sheet_search_clear" only when non-empty),
 * radio list (AT-SPI role radio, checked state), rows
 * "language_option_system" / "language_option_<tag>",
 * empty row "language_sheet_empty". System row first with
 * native subtitle; checkmark + tint on the selected row;
 * selecting applies + dismisses. Keyboard-first: type to
 * filter, Up/Down move, Enter/Space select, Esc dismiss
 * with NO change, Ctrl+F refocus search. Desktop row min
 * height 36 logical px + focus ring (48dp is touch-only).
 * Query resets on each open (Android rememberSaveable
 * resurrects a stale filter -- defect not copied);
 * selection comparison uses the NORMALIZED tag (Android
 * equals-ignore-case shows no check for stored "zh-CN").
 * D-C568-6 pill + settings panel: login top-bar pill
 * "login_language_button" (globe icon + resolved code,
 * accessible name names the language, not just "EN")
 * opens the same picker; Settings panel
 * "settings_language_panel" directly below appearance,
 * summary = "System default (<native>)" or the autonym,
 * change button "settings_language_picker_button"; works
 * pre-login and signed-in; scroll indices notifications
 * 4, connection 5 after insertion. One shared picker
 * implementation for both entry points, never two copies.
 * D-C568-7 persistence/apply (Linux parameters): XDG
 * QSettings key app_language_tag ("" = system), legacy
 * app_locale_tags read as fallback when the new key is
 * blank, both written on change (Android dual-write kept
 * for downgrade safety). Apply = install QTranslator for
 * bundled linkpoint_<tag>.qm (all 11 shipped, no split /
 * on-demand download), QLocale::setDefault, layout
 * direction RTL iff D-C568-3, live retranslate of every
 * open window -- NO activity-recreate/restart (Android
 * API 26-32 recreate loses transient state; defect not
 * copied). Initial system locale captured before any
 * override so returning to System default is exact.
 * D-C568-8 typed login blocker + strings: submit blocker
 * is {string-key, optional arg}, precedence Working >
 * name+password > name > password > invalid start
 * location > MFA code > grid-ToS (arg = grid label) >
 * plain ToS; null when submittable. Login world block
 * uses themed field/button, no raw widgets. All new
 * strings exist in all 11 locales incl. plurals; a missing
 * translation falls back to English, never to the key.
 * Defects not copied: silent unknown-tag swallow, stale
 * saved search query, un-normalized selected check,
 * remember{}-frozen system name / pill not observing
 * system-locale change, recreate-on-change state loss,
 * keyword-only diacritic handling.
 */
#pragma once
#include <cctype>
#include <string>
#include <vector>

namespace linkpoint::languagepicker {

struct AppLanguage {
  const char* tag; const char* shortCode;
  const char* nativeName; std::vector<const char*> keywords;
  bool isRtl;
};

inline const std::vector<AppLanguage>& catalog() {
  static const std::vector<AppLanguage> all = {
    {"en","EN","English",{"English","en"},false},
    {"es","ES","Espa\xc3\xb1ol",
     {"Spanish","Espanol","Espa\xc3\xb1ol","es"},false},
    {"fr","FR","Fran\xc3\xa7" "ais",
     {"French","Francais","Fran\xc3\xa7" "ais","fr"},false},
    {"de","DE","Deutsch",{"German","Deutsch","de"},false},
    {"it","IT","Italiano",{"Italian","Italiano","it"},false},
    {"pt-BR","PT","Portugu\xc3\xaa" "s",
     {"Portuguese","Portugues","Portugu\xc3\xaa" "s",
      "Brazilian Portuguese","pt","pt-BR"},false},
    {"ru","RU","\xd0\xa0\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9",
     {"Russian","Russkiy",
      "\xd0\xa0\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9","ru"},false},
    {"ja","JA","\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e",
     {"Japanese","Nihongo",
      "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e","ja"},false},
    {"ko","KO","\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4",
     {"Korean","Hangul",
      "\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4","ko"},false},
    {"zh-CN","ZH",
     "\xe7\xae\x80\xe4\xbd\x93\xe4\xb8\xad\xe6\x96\x87",
     {"Chinese","Simplified Chinese",
      "\xe7\xae\x80\xe4\xbd\x93\xe4\xb8\xad\xe6\x96\x87",
      "\xe4\xb8\xad\xe6\x96\x87","zh","zh-Hans","zh-CN"},false},
    {"ar","AR",
     "\xd8\xa7\xd9\x84\xd8\xb9\xd8\xb1\xd8\xa8\xd9\x8a\xd8\xa9",
     {"Arabic",
      "\xd8\xa7\xd9\x84\xd8\xb9\xd8\xb1\xd8\xa8\xd9\x8a\xd8\xa9",
      "ar"},true},
  };
  return all;
}
inline const char* systemDefaultTag() { return ""; }
inline const AppLanguage& defaultLanguage() {
  return catalog().front(); }

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) ++b;
  while (e > b && std::isspace((unsigned char)s[e-1])) --e;
  return s.substr(b, e - b);
}
inline std::string lowerAscii(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}
/* Fold common Latin-1 accents (UTF-8 C3 xx) to base letter
 * so unaccented queries match autonyms directly. */
inline std::string fold(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size();) {
    unsigned char c = (unsigned char)s[i];
    if (c == 0xC3 && i + 1 < s.size()) {
      unsigned char d = (unsigned char)s[i+1];
      char base = 0;
      if ((d>=0x80&&d<=0x85)||(d>=0xA0&&d<=0xA5)) base='a';
      else if (d==0x87||d==0xA7) base='c';
      else if ((d>=0x88&&d<=0x8B)||(d>=0xA8&&d<=0xAB)) base='e';
      else if ((d>=0x8C&&d<=0x8F)||(d>=0xAC&&d<=0xAF)) base='i';
      else if (d==0x91||d==0xB1) base='n';
      else if ((d>=0x92&&d<=0x96)||(d>=0xB2&&d<=0xB6)) base='o';
      else if ((d>=0x99&&d<=0x9C)||(d>=0xB9&&d<=0xBC)) base='u';
      else if (d==0x9D||d==0xBD||d==0xBF) base='y';
      if (base) { out += base; i += 2; continue; }
    }
    out += (char)std::tolower(c); ++i;
  }
  return out;
}
inline bool containsFolded(const std::string& hay,
                           const std::string& needle) {
  return fold(hay).find(fold(needle)) != std::string::npos;
}

inline const AppLanguage* byTag(const std::string& raw) {
  std::string t = trim(raw);
  if (t.empty()) return nullptr;
  for (char& c : t) if (c == '_') c = '-';
  for (const auto& l : catalog())
    if (lowerAscii(l.tag) == lowerAscii(t)) return &l;
  std::string low = lowerAscii(t);
  /* c586: zh-Hant/zh-TW/zh-HK/zh-Mo and pt-PT are not
   * silently served Simplified/Brazilian pack. */
  if (low.rfind("zh-hant",0)==0 || low=="zh-tw" ||
      low=="zh-hk" || low=="zh-mo" || low=="pt-pt")
    return nullptr;
  if (low.rfind("zh-hans",0)==0 || low=="zh-sg") {
    for (const auto& l : catalog())
      if (std::string(l.tag)=="zh-CN") return &l;
  }
  std::string primary = lowerAscii(t.substr(0, t.find('-')));
  for (const auto& l : catalog()) {
    std::string lp = lowerAscii(
      std::string(l.tag).substr(0, std::string(l.tag).find('-')));
    if (lp == primary) return &l;
  }
  return nullptr;
}
inline std::string normalizeTag(const std::string& raw) {
  const AppLanguage* l = byTag(raw);
  return l ? l->tag : systemDefaultTag();
}
struct NormalizeResult { std::string tag; bool unknown; };
inline NormalizeResult normalizeFlagged(const std::string& raw) {
  if (trim(raw).empty()) return {"", false};
  const AppLanguage* l = byTag(raw);
  return l ? NormalizeResult{l->tag, false}
           : NormalizeResult{"", true};
}

inline const AppLanguage& resolveActive(
    const std::string& selected, const std::string& system) {
  if (const AppLanguage* l = byTag(selected)) return *l;
  if (const AppLanguage* l = byTag(system)) return *l;
  return defaultLanguage();
}
inline std::string pillCode(const std::string& selected,
                            const std::string& system) {
  return resolveActive(selected, system).shortCode;
}
inline std::string systemDefaultNativeName(
    const std::string& system, const std::string& display) {
  if (const AppLanguage* l = byTag(system)) return l->nativeName;
  std::string d = trim(display);
  return d.empty() ? defaultLanguage().nativeName : d;
}
inline bool isRtlLanguage(const std::string& selected,
                          const std::string& system) {
  if (const AppLanguage* l = byTag(selected)) return l->isRtl;
  if (const AppLanguage* l = byTag(system)) return l->isRtl;
  std::string p = lowerAscii(trim(system));
  for (char& c : p) if (c == '_') c = '-';
  p = p.substr(0, p.find('-'));
  for (const char* r : {"ar","fa","he","iw","ps","ur","yi"})
    if (p == r) return true;
  return false;
}

struct FilterResult {
  bool showSystem; std::vector<const AppLanguage*> languages;
  bool empty() const { return !showSystem && languages.empty(); }
};
inline FilterResult filterLanguages(
    const std::string& query, const std::string& systemLabel,
    const std::string& system) {
  std::string q = trim(query);
  FilterResult r{true, {}};
  if (q.empty()) {
    for (const auto& l : catalog()) r.languages.push_back(&l);
    return r;
  }
  r.showSystem = containsFolded(systemLabel, q) ||
    containsFolded(systemDefaultNativeName(system, ""), q) ||
    containsFolded("system default", q);
  for (const auto& l : catalog()) {
    bool hit = containsFolded(l.nativeName, q) ||
      containsFolded(l.shortCode, q) ||
      containsFolded(l.tag, q);
    for (const char* k : l.keywords)
      hit = hit || containsFolded(k, q);
    if (hit) r.languages.push_back(&l);
  }
  return r;
}

/* Picker/pill/settings object names + geometry pins. */
inline const char* pillObjectName() { return "login_language_button"; }
inline const char* sheetObjectName() { return "language_picker_sheet"; }
inline const char* searchObjectName() { return "language_sheet_search"; }
inline const char* panelObjectName() { return "settings_language_panel"; }
inline const char* changeObjectName() {
  return "settings_language_picker_button"; }
inline std::string rowObjectName(const std::string& tag) {
  return tag.empty() ? "language_option_system"
                     : "language_option_" + tag; }
inline int pickerMaxWidth() { return 640; }
inline int desktopRowMinHeight() { return 36; }
inline int androidTouchMinDp() { return 48; }
inline bool queryResetsOnOpen() { return true; }
inline bool escDismissesWithoutChange() { return true; }
inline bool selectedUsesNormalized(const std::string& stored,
                                   const std::string& rowTag) {
  return normalizeTag(stored) == rowTag; }
inline int settingsNotificationsIndex() { return 4; }
inline int settingsConnectionIndex() { return 5; }
inline std::string settingsSummary(
    const std::string& selected, const std::string& system,
    const std::string& systemDefaultFmt) {
  if (normalizeTag(selected).empty()) {
    std::string s = systemDefaultFmt;
    const std::string ph = "%1";
    size_t p = s.find(ph);
    if (p != std::string::npos)
      s.replace(p, ph.size(),
                systemDefaultNativeName(system, ""));
    return s;
  }
  return resolveActive(selected, system).nativeName;
}

/* Persistence/apply pins (XDG/QSettings/QTranslator). */
inline const char* prefKey() { return "app_language_tag"; }
inline const char* legacyPrefKey() { return "app_locale_tags"; }
inline std::string initialTag(const std::string& stored,
                              const std::string& legacy) {
  return normalizeTag(trim(stored).empty() ? legacy : stored);
}
inline bool writesBothKeys() { return true; }
inline bool allLocalesBundled() { return true; }
inline bool liveRetranslateNoRestart() { return true; }
inline std::string translatorFile(const std::string& tag) {
  std::string n = normalizeTag(tag);
  if (n.empty()) return std::string();
  for (char& c : n) if (c == '-') c = '_';
  return "linkpoint_" + n + ".qm"; }

/* Typed login submit blocker (D-C568-8). */
struct LoginBlocker { const char* key; std::string arg;
                      bool present; };
inline LoginBlocker loginBlocker(
    bool working, const std::string& name, bool hasPassword,
    bool passwordOptional, bool startValid, bool needsMfa,
    const std::string& mfa, bool tosRequired, bool tosAccepted,
    const std::string& gridLabel) {
  auto b = [](const char* k, std::string a = "") {
    return LoginBlocker{k, a, true}; };
  if (working) return b("shell_login_blocker_signing_in");
  bool nameBlank = trim(name).empty();
  if (nameBlank && !hasPassword && !passwordOptional)
    return b("shell_login_blocker_enter_name_and_password");
  if (nameBlank) return b("shell_login_blocker_enter_name");
  if (!passwordOptional && !hasPassword)
    return b("shell_login_blocker_enter_password");
  if (!startValid)
    return b("shell_login_blocker_invalid_start_location");
  if (needsMfa && trim(mfa).empty())
    return b("shell_login_blocker_enter_mfa_code");
  if (tosRequired && !tosAccepted)
    return gridLabel.empty()
      ? b("shell_login_blocker_accept_tos")
      : b("shell_login_blocker_accept_grid_tos", gridLabel);
  return {nullptr, "", false};
}
inline int localeCount() { return (int)catalog().size(); }
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::languagepicker
