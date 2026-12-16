/* SettingsSearchPolicy.h — mirror cycle 676.
 * Origin: Linkpoint-Android 797e8664..59167024
 * (7 commits/23f exact via PAT compare), genuine
 * delta b7f3d3a5 "Localize Settings panel
 * keywords, subtitles, and diacritic-folding
 * search" (PR #1183): every one of the 18
 * settings panels gained a localized keywords
 * resource alongside a trimmed language-neutral
 * technical fallback list (RLVa/FPS/HUD still
 * match in every locale); search normalizes
 * query and searchable text alike —
 * lowercase(locale), NFD, strip combining
 * diacritical marks U+0300..U+036F — then every
 * whitespace token must substring-match
 * title+subtitle+localized keywords+fallback
 * keywords. Accented/unaccented queries match
 * identically, Turkish I/İ folding is locale
 * correct, and non-Latin scripts keep their
 * base characters (Japanese dakuten distinct).
 * The 9f68f696 chat_im_* change in the same
 * range is resource translations only — no
 * shell contract; Linux catalogue strings are
 * the i18n follow-up, not faked here.
 * Linux gap was real: LanguagePicker (c568)
 * folds diacritics for language names only;
 * no settings-panel descriptor set, localized
 * keyword key, or panel filter existed.
 * Linux parameters: desktop keyboard/mouse
 * shell, Qt 6 + Vulkan over the base
 * linuxX64/linuxArm64 C ABI. The Qt search
 * field supplies title/subtitle/localized
 * keywords from the U-63 catalogue by the keys
 * below; this policy owns descriptors,
 * normalization, filtering, and consumer state
 * only. Qt6/moc compile and the base .so are
 * U-66 pending, labelled; arm64 CI pending.
 * Find Original (#1086) stays queued.
 * Never invent protocol behaviour. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::settingssearch {

inline constexpr int kCycle = 676;
inline constexpr int kDecisions = 4;
inline constexpr int kPanelCount = 18;
inline constexpr const char* kSearchFieldObjectName =
    "settings_search_input";
inline constexpr const char* kPlaceholderKey =
    "settings_search_placeholder";
inline constexpr const char* kClearLabelKey =
    "settings_search_clear_cd";
inline constexpr const char* kEmptyTitleKey =
    "settings_search_empty_title";
inline constexpr const char* kEmptyMessageKey =
    "settings_search_empty_message";
inline constexpr const char* kResetLabelKey =
    "settings_search_reset_action";
inline constexpr const char* kStatusTextKey =
    "shell.settings.search_status";

/* D-C676-1 panel descriptors. Order, category,
 * default-expanded and collapsible flags, and
 * the trimmed technical fallback keywords are
 * Android's b7f3d3a5 values verbatim; each
 * panel also carries its localized keywords
 * catalogue key (Android keywordsRes), which
 * must resolve non-blank in every shipped
 * locale — a blank resolution is a catalogue
 * defect the consumer reports, never a silent
 * English substitution. */
enum class Category {
  Overview, Appearance, Notifications,
  Connectivity, Graphics, Controls,
  Integrations, Security, Storage, Diagnostics
};

struct PanelDescriptor {
  const char* key = "";
  const char* titleKey = "";
  const char* keywordsKey = "";
  const char* fallbackKeywords = "";
  Category category = Category::Overview;
  bool defaultExpanded = true;
  bool collapsible = true;
};

inline const std::vector<PanelDescriptor>& panels() {
  static const std::vector<PanelDescriptor> kPanels = {
      {"brand_header", "settings_brand_header_title",
       "settings_search_keywords_brand_header",
       "linkpoint overview version",
       Category::Overview, true, false},
      {"appearance", "settings_appearance_panel_title",
       "settings_search_keywords_appearance",
       "appearance theme palette crt",
       Category::Appearance, true, true},
      {"language", "settings_language_title",
       "settings_search_keywords_language",
       "language locale rtl english",
       Category::Appearance, true, true},
      {"display_name", "social_display_name_format_title",
       "settings_search_keywords_display_name",
       "display name username legacy avatar",
       Category::Appearance, true, true},
      {"keyword_alerts", "settings_keyword_alerts_title",
       "settings_search_keywords_keyword_alerts",
       "keyword alerts chat mention",
       Category::Notifications, true, true},
      {"notifications", "settings_notifications_panel_title",
       "settings_search_keywords_notifications",
       "notifications alerts im radar",
       Category::Notifications, true, true},
      {"connection", "settings_connection_panel_title",
       "settings_search_keywords_connection",
       "connection reconnect wifi network",
       Category::Connectivity, true, true},
      {"maturity", "settings_maturity_title",
       "settings_search_keywords_maturity",
       "maturity rating general moderate adult",
       Category::Appearance, true, true},
      {"graphics", "settings_graphics_panel_title",
       "settings_search_keywords_graphics",
       "graphics fps shadows lod filament vram arc xr aa",
       Category::Graphics, true, true},
      {"controls", "settings_controls_panel_title",
       "settings_search_keywords_controls",
       "controls gamepad controller haptics",
       Category::Controls, true, true},
      {"hud_overlay_layout", "hud_layout_section_title",
       "settings_search_keywords_hud_overlay_layout",
       "hud overlay layout scale",
       Category::Controls, true, true},
      {"chat_translation", "settings_chat_translation_title",
       "settings_search_keywords_chat_translation",
       "chat translation translate ml offline",
       Category::Notifications, true, true},
      {"lovense", "settings_lovense_panel_title",
       "settings_search_keywords_lovense",
       "lovense haptic bluetooth lan",
       Category::Integrations, false, true},
      {"advanced", "settings_advanced_rlva_panel_title",
       "settings_search_keywords_advanced",
       "advanced rlva rlv restrained",
       Category::Integrations, false, true},
      {"local_region", "settings_local_region_panel_title",
       "settings_search_keywords_local_region",
       "local region sandbox opensim lan grid",
       Category::Integrations, false, true},
      {"security", "settings_security_panel_title",
       "settings_search_keywords_security",
       "security biometric linden payment",
       Category::Security, true, true},
      {"backup_restore_reset", "settings_backup_panel_title",
       "settings_search_keywords_backup_restore_reset",
       "backup restore reset json",
       Category::Storage, false, true},
      {"diagnostics", "settings_diagnostics_panel_title",
       "settings_search_keywords_diagnostics",
       "developer diagnostics bug logs crash",
       Category::Diagnostics, false, true},
  };
  return kPanels;
}

inline std::optional<PanelDescriptor> panelForKey(
    std::string_view key) {
  for (const auto& p : panels())
    if (key == p.key) return p;
  return std::nullopt;
}

/* Catalogue audit: keys unique, every panel
 * declares title + localized keywords keys and
 * a non-empty technical fallback. */
inline bool descriptorCatalogueSound() {
  const auto& all = panels();
  if ((int)all.size() != kPanelCount) return false;
  for (std::size_t i = 0; i < all.size(); i++) {
    if (!all[i].key[0] || !all[i].titleKey[0] ||
        !all[i].keywordsKey[0] ||
        !all[i].fallbackKeywords[0])
      return false;
    for (std::size_t j = i + 1; j < all.size(); j++)
      if (std::string_view(all[i].key) == all[j].key)
        return false;
  }
  return true;
}

/* D-C676-2 normalization. Mirrors Android
 * normalizeSettingsSearchText without ICU:
 * UTF-8 decode (invalid byte -> U+FFFD, advance
 * one), locale-aware lowercase (Turkish/Azeri
 * I -> dotless ı, İ -> i; elsewhere İ -> i via
 * the combining-dot strip, exactly as
 * lowercase+NFD+strip yields), precomposed
 * Latin/Greek/Cyrillic letters fold to their
 * NFD base, combining marks U+0300..U+036F are
 * stripped, Hangul syllables decompose to jamo
 * as NFD does. Letters NFD does not decompose
 * (ø æ œ ß đ ł ð þ) and marks outside the
 * stripped block (Japanese dakuten U+3099,
 * Arabic/Hebrew vowel points) are preserved —
 * folding them would invent matches Android
 * does not make. */
inline bool isTurkicLocale(std::string_view tag) {
  return tag.rfind("tr", 0) == 0 ||
         tag.rfind("az", 0) == 0;
}

inline void appendUtf8(std::string& out, std::uint32_t cp) {
  if (cp < 0x80) {
    out += (char)cp;
  } else if (cp < 0x800) {
    out += (char)(0xC0 | (cp >> 6));
    out += (char)(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += (char)(0xE0 | (cp >> 12));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  } else {
    out += (char)(0xF0 | (cp >> 18));
    out += (char)(0x80 | ((cp >> 12) & 0x3F));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  }
}

inline std::uint32_t foldCodePoint(std::uint32_t cp,
                                   bool turkic) {
  if (cp >= 'A' && cp <= 'Z') {
    if (turkic && cp == 'I') return 0x0131;  // ı
    return cp + 32;
  }
  if (cp == 0x0130) return 'i';  // İ, both locales
  if (cp >= 0x0300 && cp <= 0x036F) return 0;  // strip
  /* Latin-1 precomposed -> NFD base. */
  if ((cp >= 0x00C0 && cp <= 0x00C5) ||
      (cp >= 0x00E0 && cp <= 0x00E5)) return 'a';
  if (cp == 0x00C7 || cp == 0x00E7) return 'c';
  if ((cp >= 0x00C8 && cp <= 0x00CB) ||
      (cp >= 0x00E8 && cp <= 0x00EB)) return 'e';
  if ((cp >= 0x00CC && cp <= 0x00CF) ||
      (cp >= 0x00EC && cp <= 0x00EF)) return 'i';
  if (cp == 0x00D1 || cp == 0x00F1) return 'n';
  if ((cp >= 0x00D2 && cp <= 0x00D6) ||
      (cp >= 0x00F2 && cp <= 0x00F6)) return 'o';
  if ((cp >= 0x00D9 && cp <= 0x00DC) ||
      (cp >= 0x00F9 && cp <= 0x00FC)) return 'u';
  if (cp == 0x00DD || cp == 0x00FD || cp == 0x00FF)
    return 'y';
  if (cp >= 0x00C0 && cp <= 0x00DE && cp != 0x00D7)
    return cp + 32;  // Æ Ð Ø Þ lowercase, undecomposed
  /* Latin Extended-A precomposed -> base.
   * Pairs are (upper, lower); both fold. */
  struct Fold { std::uint32_t lo, hi; char base; };
  static const Fold kFolds[] = {
      {0x0100, 0x0105, 'a'}, {0x0106, 0x010D, 'c'},
      {0x010E, 0x010F, 'd'}, {0x0112, 0x011B, 'e'},
      {0x011C, 0x0123, 'g'}, {0x0124, 0x0125, 'h'},
      {0x0128, 0x0130, 'i'}, {0x0134, 0x0135, 'j'},
      {0x0136, 0x0137, 'k'}, {0x0139, 0x0140, 'l'},
      {0x0143, 0x0148, 'n'}, {0x014C, 0x0151, 'o'},
      {0x0154, 0x0159, 'r'}, {0x015A, 0x0161, 's'},
      {0x0162, 0x0165, 't'}, {0x0168, 0x0173, 'u'},
      {0x0174, 0x0175, 'w'}, {0x0176, 0x0178, 'y'},
      {0x0179, 0x017E, 'z'}, {0x01A0, 0x01A1, 'o'},
      {0x01AF, 0x01B0, 'u'}, {0x01CD, 0x01CE, 'a'},
      {0x01CF, 0x01D0, 'i'}, {0x01D1, 0x01D2, 'o'},
      {0x01D3, 0x01DC, 'u'}, {0x0218, 0x0219, 's'},
      {0x021A, 0x021B, 't'},
  };
  for (const auto& f : kFolds)
    if (cp >= f.lo && cp <= f.hi) return (std::uint32_t)f.base;
  /* Greek: lowercase, tonos folds to base. */
  if (cp >= 0x0391 && cp <= 0x03A1) return cp + 32;
  if (cp >= 0x03A3 && cp <= 0x03AB) return cp + 32;
  switch (cp) {
    case 0x0386: case 0x03AC: return 0x03B1;
    case 0x0388: case 0x03AD: return 0x03B5;
    case 0x0389: case 0x03AE: return 0x03B7;
    case 0x038A: case 0x03AF: case 0x0390: return 0x03B9;
    case 0x038C: case 0x03CC: return 0x03BF;
    case 0x038E: case 0x03CD: case 0x03B0: return 0x03C5;
    case 0x038F: case 0x03CE: return 0x03C9;
    default: break;
  }
  /* Cyrillic: lowercase; ё/й/ї decompose under
   * NFD to base + stripped mark. */
  if (cp >= 0x0410 && cp <= 0x042F) return cp + 32;
  if (cp == 0x0401 || cp == 0x0451) return 0x0435;
  if (cp == 0x0419 || cp == 0x0439) return 0x0438;
  if (cp == 0x0407 || cp == 0x0457) return 0x0456;
  if (cp >= 0x0400 && cp <= 0x040F) return cp + 80;
  return cp;
}

inline std::string normalize(std::string_view text,
                             std::string_view localeTag) {
  const bool turkic = isTurkicLocale(localeTag);
  std::string out;
  std::size_t i = 0;
  while (i < text.size()) {
    unsigned char c = (unsigned char)text[i];
    std::uint32_t cp = 0;
    std::size_t len = 0;
    if (c < 0x80) { cp = c; len = 1; }
    else if ((c & 0xE0) == 0xC0 && i + 1 < text.size() &&
             ((unsigned char)text[i + 1] & 0xC0) == 0x80) {
      cp = ((c & 0x1F) << 6) |
           ((unsigned char)text[i + 1] & 0x3F);
      len = 2;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < text.size() &&
               ((unsigned char)text[i + 1] & 0xC0) == 0x80 &&
               ((unsigned char)text[i + 2] & 0xC0) == 0x80) {
      cp = ((c & 0x0F) << 12) |
           (((unsigned char)text[i + 1] & 0x3F) << 6) |
           ((unsigned char)text[i + 2] & 0x3F);
      len = 3;
    } else if ((c & 0xF8) == 0xF0 && i + 3 < text.size() &&
               ((unsigned char)text[i + 1] & 0xC0) == 0x80 &&
               ((unsigned char)text[i + 2] & 0xC0) == 0x80 &&
               ((unsigned char)text[i + 3] & 0xC0) == 0x80) {
      cp = ((c & 0x07) << 18) |
           (((unsigned char)text[i + 1] & 0x3F) << 12) |
           (((unsigned char)text[i + 2] & 0x3F) << 6) |
           ((unsigned char)text[i + 3] & 0x3F);
      len = 4;
    } else {
      cp = 0xFFFD; len = 1;
    }
    i += len;
    /* Hangul syllable -> jamo, as NFD does. */
    if (cp >= 0xAC00 && cp <= 0xD7A3) {
      std::uint32_t s = cp - 0xAC00;
      appendUtf8(out, 0x1100 + s / 588);
      appendUtf8(out, 0x1161 + (s % 588) / 28);
      if (s % 28) appendUtf8(out, 0x11A7 + s % 28);
      continue;
    }
    std::uint32_t folded = foldCodePoint(cp, turkic);
    if (folded) appendUtf8(out, folded);
  }
  return out;
}

inline std::vector<std::string> queryTokens(
    std::string_view query, std::string_view localeTag) {
  std::string norm = normalize(query, localeTag);
  std::vector<std::string> tokens;
  std::size_t i = 0;
  while (i < norm.size()) {
    while (i < norm.size() &&
           (norm[i] == ' ' || norm[i] == '\t' ||
            norm[i] == '\n' || norm[i] == '\r'))
      i++;
    std::size_t b = i;
    while (i < norm.size() && norm[i] != ' ' &&
           norm[i] != '\t' && norm[i] != '\n' &&
           norm[i] != '\r')
      i++;
    if (i > b) tokens.push_back(norm.substr(b, i - b));
  }
  return tokens;
}

/* D-C676-3 filter. Searchable text is title +
 * subtitle + localized keywords + technical
 * fallback, normalized as one string; every
 * query token must substring-match (AND, as
 * Android tokens.all). Empty/whitespace query
 * returns every panel in descriptor order.
 * Order is never re-ranked by match quality. */
struct PanelText {
  std::string title;
  std::string subtitle;
  std::string localizedKeywords;
};

inline std::string searchableText(
    const PanelDescriptor& panel, const PanelText& text,
    std::string_view localeTag) {
  std::string joined = text.title + " " + text.subtitle;
  if (!text.localizedKeywords.empty())
    joined += " " + text.localizedKeywords;
  joined += " ";
  joined += panel.fallbackKeywords;
  return normalize(joined, localeTag);
}

inline bool panelMatches(const PanelDescriptor& panel,
                         const PanelText& text,
                         const std::vector<std::string>& tokens,
                         std::string_view localeTag) {
  if (tokens.empty()) return true;
  std::string hay = searchableText(panel, text, localeTag);
  for (const auto& token : tokens)
    if (hay.find(token) == std::string::npos)
      return false;
  return true;
}

/* texts[i] is the catalogue resolution for
 * panels()[i]; a short texts vector means the
 * missing panels search on fallback only and
 * are counted by missingTextCount, never
 * silently dropped. */
inline std::vector<PanelDescriptor> filterPanels(
    std::string_view query, std::string_view localeTag,
    const std::vector<PanelText>& texts) {
  auto tokens = queryTokens(query, localeTag);
  std::vector<PanelDescriptor> out;
  const auto& all = panels();
  for (std::size_t i = 0; i < all.size(); i++) {
    PanelText text = i < texts.size() ? texts[i] : PanelText{};
    if (panelMatches(all[i], text, tokens, localeTag))
      out.push_back(all[i]);
  }
  return out;
}

inline int missingTextCount(
    const std::vector<PanelText>& texts) {
  int missing = 0;
  for (std::size_t i = 0; i < panels().size(); i++)
    if (i >= texts.size() ||
        texts[i].localizedKeywords.empty())
      missing++;
  return missing;
}

/* D-C676-4 consumer. Desktop parameters:
 * Ctrl+F focuses the search field, Esc clears
 * a non-empty query (and only then — Esc on an
 * empty query belongs to the dialog), clear and
 * reset both restore the full panel list.
 * Locale change re-filters under the new
 * folding rules with the query kept. Empty
 * result shows the localized empty state with
 * the raw query, never a blank pane. Teardown
 * refuses further edits. */
enum class SearchVerdict {
  Applied, Cleared, RefusedTeardown, RefusedEmptyClear
};

class SettingsSearch {
 public:
  void setTexts(std::vector<PanelText> texts) {
    texts_ = std::move(texts);
  }
  SearchVerdict setQuery(std::string query) {
    if (tornDown_) return SearchVerdict::RefusedTeardown;
    query_ = std::move(query);
    edits_++;
    return SearchVerdict::Applied;
  }
  SearchVerdict clear() {
    if (tornDown_) return SearchVerdict::RefusedTeardown;
    if (query_.empty())
      return SearchVerdict::RefusedEmptyClear;
    query_.clear();
    clears_++;
    return SearchVerdict::Cleared;
  }
  /* Esc key: clears only when there is text. */
  bool escapeClears() const {
    return !tornDown_ && !query_.empty();
  }
  SearchVerdict setLocale(std::string tag) {
    if (tornDown_) return SearchVerdict::RefusedTeardown;
    locale_ = std::move(tag);
    return SearchVerdict::Applied;
  }
  const std::string& query() const { return query_; }
  const std::string& locale() const { return locale_; }
  std::vector<PanelDescriptor> results() const {
    return filterPanels(query_, locale_, texts_);
  }
  bool showEmptyState() const {
    return !queryTokens(query_, locale_).empty() &&
           results().empty();
  }
  int missingKeywords() const {
    return missingTextCount(texts_);
  }
  int editCount() const { return edits_; }
  int clearCount() const { return clears_; }
  std::string statusLine() const {
    return std::string(kStatusTextKey) +
           ": locale=" + locale_ +
           " results=" + std::to_string(results().size()) +
           " missing=" + std::to_string(missingKeywords());
  }
  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }

 private:
  std::vector<PanelText> texts_;
  std::string query_;
  std::string locale_ = "en";
  bool tornDown_ = false;
  int edits_ = 0;
  int clears_ = 0;
};

inline bool settingsSearchOk676() {
  if (!descriptorCatalogueSound()) return false;
  if (normalize("SÉCURITÉ", "fr") != "securite")
    return false;
  if (normalize("notificación", "es") !=
      normalize("notificacion", "es"))
    return false;
  if (normalize("ISIK", "tr") != normalize("Işık", "tr"))
    return false;
  if (normalize("ILETISIM", "en") !=
      normalize("İletişim", "en"))
    return false;
  if (normalize("が", "ja") == normalize("か", "ja"))
    return false;
  std::vector<PanelText> texts(panels().size());
  auto rlva = filterPanels("RLVa", "es", texts);
  bool advanced = false;
  for (const auto& p : rlva)
    if (std::string_view(p.key) == "advanced")
      advanced = true;
  return advanced &&
         filterPanels("", "en", texts).size() ==
             (std::size_t)kPanelCount &&
         filterPanels("  ", "en", texts).size() ==
             (std::size_t)kPanelCount;
}

}  // namespace linkpoint::settingssearch
