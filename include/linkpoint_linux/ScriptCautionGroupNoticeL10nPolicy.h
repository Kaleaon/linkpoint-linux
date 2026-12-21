/* ScriptCautionGroupNoticeL10nPolicy - c848.
 * Origin: Android 190ba614 "feat(i18n):
 * localized script-caution announcement
 * and group notice fallback" (iOS s1671
 * same contract, verified-already).
 * ScriptCautionModal built its assertive
 * screen-reader announcement from a
 * hardcoded English template ("<title>
 * from <object>, owner <owner>.
 * <warning>") around already-localized
 * title/warning; new social_script_
 * caution_announcement, x11, sorted,
 * English byte-identical. Group-notice
 * link handler fell back to hardcoded
 * "Group Notice" on blank title; now
 * reuses social_info_group_notice_
 * fallback. 2 keys (1 new, 1 reuse).
 * Linux gap grep-verified: neither key
 * in this tree.
 * Translated to Linux parameters: Qt6
 * desktop script-caution dialog +
 * group-notice link (mouse+keyboard,
 * resizable), stable unlocalized
 * objectNames, AT-SPI assertive live
 * region, base linuxX64/linuxArm64
 * C ABI. No Compose/TalkBack surface
 * copied; dialog plumbing is the Qt
 * mount's (U-66).
 *
 * D-C848-1 announcement: caller-resolved
 *   template must carry %1$s..%4$s each
 *   exactly once; single-pass verbatim
 *   substitution of title/object/owner/
 *   warning (values bearing % are never
 *   re-expanded). Blank field = no
 *   announcement. Invalid template or
 *   unknown locale shows the KEY.
 * D-C848-2 group-notice source label:
 *   non-blank title (trimmed) wins;
 *   blank title resolves reused
 *   social_info_group_notice_fallback.
 *   Blank/%-bearing fallback label or
 *   unknown locale shows the KEY.
 * D-C848-3 priority: announcement is
 *   assertive, never downgraded to
 *   polite; objectNames script_caution_
 *   announcement / group_notice_source.
 * D-C848-4 consumer/fallback: English
 *   seams are test seams only, never
 *   production fallback; counters
 *   announcements/groupTitles/
 *   groupFallbacks/key-shown/refusals;
 *   teardown refuses further work.
 * Defects not copied: hardcoded English
 * connective announcement text and
 * hardcoded "Group Notice" fallback.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::scriptcautiongroupnotice {

inline constexpr int kCycle = 848;
inline constexpr int kDecisions = 4;
inline constexpr int kNewKeyCount = 1;
inline constexpr int kKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kAnnouncementKey =
    "social_script_caution_announcement";
inline constexpr const char* kGroupFallbackKey =
    "social_info_group_notice_fallback";
inline constexpr const char* kEnglishAnnouncementSeam =
    "%1$s from %2$s, owner %3$s. %4$s";
inline constexpr const char* kEnglishGroupFallbackSeam =
    "Group Notice";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
// Sorted key order as landed in catalogs.
inline constexpr std::array<const char*, 2> kKeys = {
    kGroupFallbackKey, kAnnouncementKey};
inline constexpr std::array<const char*, 2> kObjectNames = {
    "script_caution_announcement", "group_notice_source"};
inline constexpr bool kAssertive = true;

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline std::string trim(const std::string& s) {
  const auto b = s.find_first_not_of(" \t\r\n\f\v");
  if (b == std::string::npos) return "";
  const auto e = s.find_last_not_of(" \t\r\n\f\v");
  return s.substr(b, e - b + 1);
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline int countOf(const std::string& s,
                   const char* needle) {
  int n = 0;
  for (std::size_t p = s.find(needle);
       p != std::string::npos;
       p = s.find(needle, p + std::strlen(needle)))
    ++n;
  return n;
}

class Policy {
 public:
  // D-C848-1: assertive announcement, single-pass.
  std::optional<std::string> announcement(
      const std::string& locale,
      const std::string& tmpl, const std::string& title,
      const std::string& object, const std::string& owner,
      const std::string& warning) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (blank(title) || blank(object) || blank(owner) ||
        blank(warning)) {
      ++refusals_;
      return std::nullopt;
    }
    ++announcements_;
    if (!knownLocale(locale) ||
        countOf(tmpl, "%1$s") != 1 ||
        countOf(tmpl, "%2$s") != 1 ||
        countOf(tmpl, "%3$s") != 1 ||
        countOf(tmpl, "%4$s") != 1) {
      ++keyShown_;
      return std::string(kAnnouncementKey);
    }
    const std::string vals[4] = {title, object, owner,
                                 warning};
    std::string out;
    for (std::size_t i = 0; i < tmpl.size();) {
      if (tmpl[i] == '%' && i + 3 < tmpl.size() &&
          tmpl[i + 1] >= '1' && tmpl[i + 1] <= '4' &&
          tmpl[i + 2] == '$' && tmpl[i + 3] == 's') {
        out += vals[tmpl[i + 1] - '1'];
        i += 4;
      } else {
        out += tmpl[i++];
      }
    }
    return out;
  }

  // D-C848-2: group-notice source label.
  std::optional<std::string> groupNoticeSource(
      const std::string& locale, const std::string& title,
      const std::string& fallbackLabel) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (!blank(title)) {
      ++groupTitles_;
      return trim(title);
    }
    ++groupFallbacks_;
    if (!knownLocale(locale) || blank(fallbackLabel) ||
        fallbackLabel.find('%') != std::string::npos) {
      ++keyShown_;
      return std::string(kGroupFallbackKey);
    }
    return fallbackLabel;
  }

  void teardown() { tornDown_ = true; }
  int announcements() const { return announcements_; }
  int groupTitles() const { return groupTitles_; }
  int groupFallbacks() const { return groupFallbacks_; }
  int keyShown() const { return keyShown_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int announcements_ = 0, groupTitles_ = 0;
  int groupFallbacks_ = 0, keyShown_ = 0, refusals_ = 0;
};

inline bool scriptCautionGroupNoticeOk848() {
  Policy p;
  auto a = p.announcement(
      "de", "%1$s von %2$s, Besitzer %3$s. %4$s",
      "Achtung", "Objekt", "Ada", "Debit %2$s");
  auto en = p.announcement("en", kEnglishAnnouncementSeam,
                           "Caution", "Box", "Ada", "Warn");
  auto badTmpl = p.announcement("de", "%1$s %2$s", "T",
                                "O", "A", "W");
  auto blankField = p.announcement(
      "de", kEnglishAnnouncementSeam, " ", "O", "A", "W");
  auto titled = p.groupNoticeSource("de", "  Party  ", "x");
  auto fallback =
      p.groupNoticeSource("de", "  ", "Gruppennotiz");
  auto blankFallback = p.groupNoticeSource("de", "", " ");
  auto unknownLocale = p.groupNoticeSource("xx", "", "x");
  const int ann = p.announcements(), gt = p.groupTitles(),
            gf = p.groupFallbacks(), ks = p.keyShown(),
            rf = p.refusals();
  p.teardown();
  auto after = p.groupNoticeSource("de", "Party", "x");
  return kCycle == 848 && kDecisions == 4 &&
         kNewKeyCount == 1 && kKeyCount == 2 &&
         kLocaleCount == 11 && kAssertive &&
         std::strcmp(kKeys[0], kGroupFallbackKey) == 0 &&
         std::strcmp(kKeys[1], kAnnouncementKey) == 0 &&
         a && *a == "Achtung von Objekt, Besitzer Ada. "
                    "Debit %2$s" &&
         en && *en == "Caution from Box, owner Ada. Warn" &&
         badTmpl && *badTmpl == kAnnouncementKey &&
         !blankField && titled && *titled == "Party" &&
         fallback && *fallback == "Gruppennotiz" &&
         blankFallback && *blankFallback == kGroupFallbackKey &&
         unknownLocale &&
         *unknownLocale == kGroupFallbackKey &&
         std::string(kEnglishGroupFallbackSeam) ==
             "Group Notice" &&
         ann == 3 && gt == 1 && gf == 3 && ks == 3 &&
         rf == 1 && !after;
}

}  // namespace linkpoint::scriptcautiongroupnotice
