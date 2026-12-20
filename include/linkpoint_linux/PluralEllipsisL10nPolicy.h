/* PluralEllipsisL10nPolicy - c817.
 * Origin: queued Android 744f3da9
 * "fix(lint,i18n): ellipsis typography,
 * cache/bug-report plurals, spotless"
 * (newest Apple 594f5276..19c8f7c8 is
 * PiP announcement, already Linux c816).
 * Lint 71: 66 TypographyEllipsis
 * ("..." -> U+2026 in 6 cache-operation
 * running strings x11); 5 Plurals-
 * Candidate plain strings converted to
 * plurals base+locales with quantity
 * call sites. Linux gap: keys existed
 * as plain strings (c810/c812/c813), no
 * numerus/ellipsis policy governed them.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; plurals are Qt
 * numerus forms selected by the locale
 * CLDR category (c586/c734 sets), not
 * Android getQuantityString; running
 * status is polite AT-SPI text. Missing
 * locale = KEY. No protocol invented.
 *
 * D-C817-1 catalogue: 11 keys sorted,
 *   KEY-only, x11 = 5 plural keys
 *   (settings_cache_operation_purged,
 *   shell_bug_report_manual_scene_title,
 *   shell_bug_report_mesh_scanner_summary,
 *   shell_bug_report_save_result_saved_
 *   reports, shell_bug_report_scene_
 *   snapshot_title) + 6 ellipsis running
 *   keys (clear_all_running, clear_
 *   running, move_running_external,
 *   move_running_internal, purge_running,
 *   remove_running under settings_cache_
 *   operation_). No key is both.
 * D-C817-2 plurals: each key's governing
 *   count is designated and distinct --
 *   purged: filesRemoved (>0 only, zero
 *   stays maintenance per c813), manual/
 *   scene titles: sceneObjectCount,
 *   mesh summary: totalAssetsScanned
 *   (never flagged/reversed/UV/scale),
 *   saved reports: snapshot size. Every
 *   CLDR form for the locale (ar six,
 *   ru one/few/many/other, es/fr/it/
 *   pt-BR one/many/other, ja/ko/zh-CN
 *   other, en/de one/other) preserves
 *   conversions exactly once (purged
 *   %1$d+%2$s, titles %1$d, mesh
 *   %1$d..%5$d, saved %1$d+%2$s); no
 *   "(s)" parenthetical survives.
 * D-C817-3 ellipsis: running templates
 *   end in exactly one U+2026, never
 *   "..."; clear_running/remove_running
 *   keep %1$s exactly once, the other
 *   four take no conversion. Ellipsis
 *   is catalog prose only -- URLs, paths
 *   and code spans are never rewritten
 *   (c734), and a resolved value carrying
 *   "..." is invalid, not normalized.
 * D-C817-4 consumer: missing/blank
 *   locale shows the KEY itself, never
 *   English; unknown key/category/locale
 *   counted, never guessed; stable Qt
 *   objectNames never localized; polite
 *   AT-SPI, no focus steal; counters
 *   plural/ellipsis/unknown; teardown
 *   clears counters and refuses.
 * Defects not copied: hardcoded English,
 * English masking, "(s)" plurals, English
 * one/other forced on every locale,
 * wrong governing count, dropped/extra
 * conversion, "..." typography, ellipsis
 * rewriting URLs/paths/code, localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace linkpoint::pluralellipsis {

inline constexpr int kCycle = 817;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 11;
inline constexpr int kPluralKeyCount = 5;
inline constexpr int kEllipsisKeyCount = 6;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kEllipsis =
    "\xe2\x80\xa6"; /* U+2026 */
inline constexpr const char* kStatusObjectName =
    "plural_ellipsis_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.plural_ellipsis.l10n_status";
inline constexpr const char* kUnknownKey =
    "plural_ellipsis_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      "settings_cache_operation_clear_all_running",
      "settings_cache_operation_clear_running",
      "settings_cache_operation_move_running_external",
      "settings_cache_operation_move_running_internal",
      "settings_cache_operation_purge_running",
      "settings_cache_operation_purged",
      "settings_cache_operation_remove_running",
      "shell_bug_report_manual_scene_title",
      "shell_bug_report_mesh_scanner_summary",
      "shell_bug_report_save_result_saved_reports",
      "shell_bug_report_scene_snapshot_title"};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}
inline int occurrences(const std::string& s,
                       const char* needle) {
  int n = 0;
  std::size_t pos = 0, len = std::strlen(needle);
  while ((pos = s.find(needle, pos)) !=
         std::string::npos) {
    ++n;
    pos += len;
  }
  return n;
}
inline int conversions(const std::string& s) {
  return occurrences(s, "%");
}

enum class Kind { Unknown, Plural, Ellipsis };
enum class Governing {
  None,
  FilesRemoved,
  SceneObjectCount,
  TotalAssetsScanned,
  SnapshotSize
};

inline Kind kindOf(const char* key) {
  if (!isKnownKey(key)) return Kind::Unknown;
  if (std::strcmp(key, catalogue()[5]) == 0 ||
      std::strcmp(key, catalogue()[7]) == 0 ||
      std::strcmp(key, catalogue()[8]) == 0 ||
      std::strcmp(key, catalogue()[9]) == 0 ||
      std::strcmp(key, catalogue()[10]) == 0)
    return Kind::Plural;
  return Kind::Ellipsis;
}
inline Governing governingOf(const char* key) {
  if (!key) return Governing::None;
  if (std::strcmp(key, catalogue()[5]) == 0)
    return Governing::FilesRemoved;
  if (std::strcmp(key, catalogue()[7]) == 0 ||
      std::strcmp(key, catalogue()[10]) == 0)
    return Governing::SceneObjectCount;
  if (std::strcmp(key, catalogue()[8]) == 0)
    return Governing::TotalAssetsScanned;
  if (std::strcmp(key, catalogue()[9]) == 0)
    return Governing::SnapshotSize;
  return Governing::None;
}
/* CLDR quantity sets, c586/c734 verbatim. */
inline std::vector<std::string> quantitiesFor(
    const std::string& tag) {
  if (tag == "ar")
    return {"zero", "one", "two",
            "few",  "many", "other"};
  if (tag == "ru")
    return {"one", "few", "many", "other"};
  if (tag == "es" || tag == "fr" || tag == "it" ||
      tag == "pt-BR")
    return {"one", "many", "other"};
  if (tag == "ja" || tag == "ko" || tag == "zh-CN")
    return {"other"};
  if (tag == "en" || tag == "de")
    return {"one", "other"};
  return {};
}
inline bool categoryValid(const std::string& tag,
                          const std::string& cat) {
  for (const auto& q : quantitiesFor(tag))
    if (q == cat) return true;
  return false;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool polite = true;
};

inline bool pluralConversionsOk(const char* key,
                                const std::string& t) {
  if (std::strcmp(key, catalogue()[5]) == 0 ||
      std::strcmp(key, catalogue()[9]) == 0)
    return occurrences(t, "%1$d") == 1 &&
           occurrences(t, "%2$s") == 1 &&
           conversions(t) == 2;
  if (std::strcmp(key, catalogue()[8]) == 0)
    return occurrences(t, "%1$d") == 1 &&
           occurrences(t, "%2$d") == 1 &&
           occurrences(t, "%3$d") == 1 &&
           occurrences(t, "%4$d") == 1 &&
           occurrences(t, "%5$d") == 1 &&
           conversions(t) == 5;
  return occurrences(t, "%1$d") == 1 &&
         conversions(t) == 1;
}

class Policy {
 public:
  /* One CLDR form of a plural key. Category
   * selection itself is Qt numerus/CLDR;
   * this validates membership + template. */
  Message pluralForm(const char* key,
                     const std::string& localeTag,
                     const std::string& category,
                     int64_t governingCount,
                     const std::string& resolved) {
    if (tornDown_) return refused();
    if (kindOf(key) != Kind::Plural ||
        !categoryValid(localeTag, category) ||
        governingCount < 0 ||
        (governingOf(key) ==
             Governing::FilesRemoved &&
         governingCount == 0)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++plural_;
    Message out;
    out.key = key;
    if (blank(resolved)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      return out;
    }
    if (resolved.find("(s)") !=
            std::string::npos ||
        resolved.find("...") !=
            std::string::npos ||
        !pluralConversionsOk(key, resolved))
      return out;
    out.text = resolved;
    out.valid = true;
    return out;
  }
  Message ellipsisLabel(const char* key,
                        const std::string& resolved) {
    if (tornDown_) return refused();
    if (kindOf(key) != Kind::Ellipsis) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++ellipsis_;
    Message out;
    out.key = key;
    if (blank(resolved)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      return out;
    }
    const std::string ell = kEllipsis;
    bool endsEllipsis =
        resolved.size() >= ell.size() &&
        resolved.compare(resolved.size() -
                             ell.size(),
                         ell.size(), ell) == 0;
    bool takesArg =
        std::strcmp(key, catalogue()[1]) == 0 ||
        std::strcmp(key, catalogue()[6]) == 0;
    bool convOk = takesArg
        ? (occurrences(resolved, "%1$s") == 1 &&
           conversions(resolved) == 1)
        : conversions(resolved) == 0;
    if (!endsEllipsis ||
        resolved.find("...") !=
            std::string::npos ||
        !convOk)
      return out;
    out.text = resolved;
    out.valid = true;
    return out;
  }
  int64_t pluralCount() const { return plural_; }
  int64_t ellipsisCount() const {
    return ellipsis_;
  }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    plural_ = ellipsis_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t plural_ = 0, ellipsis_ = 0, unknown_ = 0;
};

inline bool pluralEllipsisOk817() {
  Policy p;
  const char* purged = catalogue()[5];
  const char* manual = catalogue()[7];
  const char* mesh = catalogue()[8];
  const char* saved = catalogue()[9];
  const char* scene = catalogue()[10];
  auto one = p.pluralForm(purged, "en", "one", 1,
                          "P %1$d file (%2$s).");
  auto other = p.pluralForm(
      purged, "en", "other", 3,
      "P %1$d files (%2$s).");
  auto zeroPurge = p.pluralForm(
      purged, "en", "other", 0,
      "P %1$d files (%2$s).");
  auto esMany = p.pluralForm(saved, "es", "many",
                             1000000,
                             "S %1$d en %2$s");
  auto ruFew = p.pluralForm(manual, "ru", "few", 2,
                            "M (%1$d)");
  auto jaOne = p.pluralForm(scene, "ja", "one", 1,
                            "S (%1$d)");
  auto meshOk = p.pluralForm(
      mesh, "de", "other", 9,
      "%1$d %2$d %3$d %4$d %5$d");
  auto meshBad = p.pluralForm(
      mesh, "de", "other", 9, "%1$d %2$d");
  auto paren = p.pluralForm(
      saved, "en", "other", 2,
      "Saved %1$d report(s) to %2$s");
  auto missing = p.pluralForm(manual, "fr", "one",
                              1, " ");
  auto run = p.ellipsisLabel(
      catalogue()[1],
      std::string("Clearing %1$s cache") +
          kEllipsis);
  auto runAll = p.ellipsisLabel(
      catalogue()[0],
      std::string("Clearing all") + kEllipsis);
  auto dots = p.ellipsisLabel(catalogue()[0],
                              "Clearing all...");
  auto strayArg = p.ellipsisLabel(
      catalogue()[0],
      std::string("Clearing %1$s") + kEllipsis);
  bool ordered = true;
  int plurals = 0, ellipses = 0;
  for (int i = 0; i < kKeyCount; ++i) {
    if (kindOf(catalogue()[i]) == Kind::Plural)
      ++plurals;
    if (kindOf(catalogue()[i]) == Kind::Ellipsis)
      ++ellipses;
    if (i > 0)
      ordered = ordered &&
                std::strcmp(catalogue()[i - 1],
                            catalogue()[i]) < 0;
  }
  p.teardown();
  auto after = p.ellipsisLabel(catalogue()[0], "x");
  return kCycle == 817 && kDecisions == 4 &&
         kKeyCount == 11 && kPluralKeyCount == 5 &&
         kEllipsisKeyCount == 6 &&
         kLocaleCount == 11 && ordered &&
         plurals == 5 && ellipses == 6 &&
         governingOf(purged) ==
             Governing::FilesRemoved &&
         governingOf(mesh) ==
             Governing::TotalAssetsScanned &&
         governingOf(saved) ==
             Governing::SnapshotSize &&
         governingOf(catalogue()[0]) ==
             Governing::None &&
         quantitiesFor("ar").size() == 6 &&
         quantitiesFor("ru").size() == 4 &&
         quantitiesFor("es").size() == 3 &&
         quantitiesFor("ja").size() == 1 &&
         quantitiesFor("xx").empty() &&
         one.valid && other.valid &&
         !zeroPurge.valid && esMany.valid &&
         ruFew.valid && !jaOne.valid &&
         meshOk.valid && !meshBad.valid &&
         !paren.valid && missing.valid &&
         missing.keyShown &&
         missing.text == manual && run.valid &&
         runAll.valid && run.polite &&
         std::strcmp(run.objectName,
                     kStatusObjectName) == 0 &&
         !dots.valid && !strayArg.valid &&
         !after.valid && p.pluralCount() == 0;
}

}  // namespace linkpoint::pluralellipsis
