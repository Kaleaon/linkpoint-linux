/* Linkpoint Linux — canonical string-catalog ordering
 * (mirror cycle 599, Android PR #773 merge b91e7bcd).
 * SPDX-License-Identifier: MIT
 *
 * Origin residue only: PR #773 is mostly refactor (signature-
 * preserving splits of ViewerHost/MoreScreens/LoginScreen/Prefs,
 * sorted string XML, PrefsKeyRegistry hud_* keys merely moved —
 * already on Linux since c583). The genuine behavioural residue
 * is deterministic canonical alphabetical catalog ordering with
 * dynamic catalog discovery and a --check/--fix guardrail.
 * Linux translation (Qt parameters, not an Android copy):
 * catalogs are i18n/linkpoint_<locale>.ts (QTranslator contexts,
 * numerus plurals); ordering is by (context, key, kind) in
 * unsigned-byte (UTF-8 codepoint) order, matching origin's
 * (name, tag) tuple. C457 catalog parity is credited, not
 * duplicated. Qt Linguist / base .so proof pending U-66.
 *
 * Origin defects NOT copied (named, D-C599-5..7):
 *  - standalone comments silently DELETED by --fix;
 *  - --check passes sorted-but-noncanonical files that --fix
 *    rewrites (check/fix disagree);
 *  - duplicate (name,tag) keys pass check;
 *  - TOKEN_RE self-closing <string/> can swallow following
 *    entries; name= matched inside text, single-quoted attrs
 *    missed, '>' inside an attribute value breaks the match;
 *  - values-night/values-v21 etc treated as locale catalogs;
 *  - --fix writes file-by-file, partial fix left on error.
 */
#ifndef LINKPOINT_LINUX_CANONICAL_STRING_CATALOGS_H
#define LINKPOINT_LINUX_CANONICAL_STRING_CATALOGS_H
#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace linkpoint::canonicalcatalogs {
inline constexpr int kPr = 773;
inline constexpr int kCycle = 599;
inline constexpr int kChangedFiles = 115;
inline constexpr int kAdditions = 38776;
inline constexpr int kDeletions = 37012;
inline constexpr int kDecisions = 8;
inline constexpr int kSurfaces = 4;
inline constexpr int kOriginCatalogs = 66;   /* 11 locales x 6 */
inline constexpr int kOriginLocales = 11;
inline constexpr int kLinuxCatalogs = 3;     /* en, fr, ja */
inline constexpr int kLinuxMessagesEach = 346;

/* D-C599-1: canonical order. Kind mirrors origin tag order:
 * "plurals" < "string" bytewise, so a plurals entry precedes a
 * string entry of the same key (origin tuple (name, tag)). */
enum class Kind { Plurals = 0, String = 1 };
struct Entry {
  std::string context; /* Qt context; "" for flat catalogs */
  std::string key;
  Kind kind = Kind::String;
  bool translatable = true;
};
/* Unsigned-byte lexicographic: UTF-8 byte order == codepoint
 * order; case-sensitive, '_' (0x5F) after uppercase, before
 * lowercase — exactly origin Python str ordering for ASCII. */
inline int byteCompare(const std::string& a, const std::string& b) {
  const size_t n = std::min(a.size(), b.size());
  for (size_t i = 0; i < n; ++i) {
    const auto x = static_cast<unsigned char>(a[i]);
    const auto y = static_cast<unsigned char>(b[i]);
    if (x != y) return x < y ? -1 : 1;
  }
  if (a.size() == b.size()) return 0;
  return a.size() < b.size() ? -1 : 1;
}
inline int entryCompare(const Entry& a, const Entry& b) {
  if (int c = byteCompare(a.context, b.context)) return c;
  if (int c = byteCompare(a.key, b.key)) return c;
  if (a.kind != b.kind)
    return static_cast<int>(a.kind) < static_cast<int>(b.kind) ? -1 : 1;
  return 0;
}
inline bool entryLess(const Entry& a, const Entry& b) {
  return entryCompare(a, b) < 0;
}
/* Adjacent inversions, as origin reports them ("curr after
 * prev"); empty iff canonically ordered. Equal neighbours are
 * NOT inversions — they are duplicates (D-C599-5). */
inline std::vector<std::pair<size_t, size_t>> inversions(
    const std::vector<Entry>& v) {
  std::vector<std::pair<size_t, size_t>> out;
  for (size_t i = 1; i < v.size(); ++i)
    if (entryCompare(v[i], v[i - 1]) < 0) out.emplace_back(i - 1, i);
  return out;
}
inline bool isCanonicallyOrdered(const std::vector<Entry>& v) {
  return inversions(v).empty();
}
/* Stable sort: equal (context,key,kind) keep input order, so a
 * fix never shuffles duplicates past each other. Idempotent. */
inline std::vector<Entry> canonicalOrder(std::vector<Entry> v) {
  std::stable_sort(v.begin(), v.end(), entryLess);
  return v;
}
inline bool fixIdempotent(const std::vector<Entry>& v) {
  auto once = canonicalOrder(v);
  auto twice = canonicalOrder(once);
  if (once.size() != twice.size()) return false;
  for (size_t i = 0; i < once.size(); ++i)
    if (entryCompare(once[i], twice[i]) != 0) return false;
  return isCanonicallyOrdered(once);
}

/* D-C599-2: dynamic discovery, never a hardcoded locale list.
 * Linux form: linkpoint_<locale>.ts where locale is
 * ll / ll_CC / ll_Cyrl_CC style (2-3 lower, optional _Title
 * script, optional _CC region). Backups, temp files, and
 * non-locale qualifiers (origin's values-night defect) are
 * rejected, as are hidden files. A newly added catalog (origin
 * strings_poser.xml case) is discovered with no code change. */
inline bool isLocaleTag(const std::string& s) {
  size_t i = 0;
  auto lower = [&](size_t lo, size_t hi) {
    size_t n = 0;
    while (i < s.size() && std::islower(
               static_cast<unsigned char>(s[i]))) { ++i; ++n; }
    return n >= lo && n <= hi;
  };
  if (!lower(2, 3)) return false;
  /* optional script _Xxxx */
  if (i < s.size() && s[i] == '_' && i + 5 <= s.size() &&
      std::isupper(static_cast<unsigned char>(s[i + 1])) &&
      std::islower(static_cast<unsigned char>(s[i + 2]))) {
    i += 5;
    if (i == s.size()) return true;
  }
  /* optional region _CC or _NNN */
  if (i < s.size() && s[i] == '_') {
    ++i;
    size_t n = 0;
    while (i < s.size() &&
           (std::isupper(static_cast<unsigned char>(s[i])) ||
            std::isdigit(static_cast<unsigned char>(s[i])))) {
      ++i; ++n;
    }
    if (n < 2 || n > 3) return false;
  }
  return i == s.size();
}
inline bool isCatalogFilename(const std::string& name) {
  const std::string pre = "linkpoint_", suf = ".ts";
  if (name.size() <= pre.size() + suf.size()) return false;
  if (name.compare(0, pre.size(), pre) != 0) return false;
  if (name.compare(name.size() - suf.size(), suf.size(), suf) != 0)
    return false;
  return isLocaleTag(
      name.substr(pre.size(), name.size() - pre.size() - suf.size()));
}
/* Deterministic discovery order: bytewise by filename. */
inline std::vector<std::string> discover(
    const std::vector<std::string>& filenames) {
  std::vector<std::string> out;
  for (auto& f : filenames)
    if (isCatalogFilename(f)) out.push_back(f);
  std::sort(out.begin(), out.end(),
            [](const std::string& a, const std::string& b) {
              return byteCompare(a, b) < 0;
            });
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

/* D-C599-3: cross-locale completeness surfaced by discovery.
 * Keys in the base catalog missing from a locale are reported
 * (origin: 3 missing it/ru world_planet_leave* surfaced);
 * translatable=false keys are exempt; extra keys in a locale
 * are reported separately, never silently dropped. */
inline std::vector<std::string> missingKeys(
    const std::vector<Entry>& base,
    const std::vector<Entry>& locale) {
  std::set<std::string> have;
  for (auto& e : locale) have.insert(e.context + "\x1f" + e.key);
  std::vector<std::string> out;
  for (auto& e : base)
    if (e.translatable && !have.count(e.context + "\x1f" + e.key))
      out.push_back(e.key);
  std::sort(out.begin(), out.end(),
            [](const std::string& a, const std::string& b) {
              return byteCompare(a, b) < 0;
            });
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}
inline std::vector<std::string> extraKeys(
    const std::vector<Entry>& base,
    const std::vector<Entry>& locale) {
  return missingKeys(locale, base);
}

/* D-C599-4: preservation. A fix reorders whole entry blocks
 * only: XML declaration, root attributes, translatable=false,
 * formatted=false, escaping, inline tags, UTF-8, AND standalone
 * comments (origin deletes them — not copied; a comment stays
 * attached to the entry that follows it, section headers move
 * with their first entry). Entry-block identity is by raw text,
 * so preservation is checkable as a multiset equality. */
inline bool blocksPreserved(std::vector<std::string> before,
                            std::vector<std::string> after) {
  auto byteLess = [](const std::string& a, const std::string& b) {
    return byteCompare(a, b) < 0;
  };
  std::sort(before.begin(), before.end(), byteLess);
  std::sort(after.begin(), after.end(), byteLess);
  return before == after;
}

/* D-C599-5: duplicates are an error, not a pass. Same
 * (context,key,kind) twice fails check and blocks fix (a human
 * decides which text wins); same key as string+plurals is
 * legal and ordered plurals-first. */
inline std::vector<std::string> duplicateKeys(
    const std::vector<Entry>& v) {
  auto s = canonicalOrder(v);
  std::vector<std::string> out;
  for (size_t i = 1; i < s.size(); ++i)
    if (entryCompare(s[i], s[i - 1]) == 0) out.push_back(s[i].key);
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

/* D-C599-6: check/fix agreement + all-or-nothing fix.
 * needsFix covers order AND canonical formatting (one entry
 * block per line group, LF, single trailing newline) — a file
 * check passes is byte-identical after fix, and vice versa
 * (origin disagrees). Fix validates every catalog first
 * (well-formed, duplicates, missing name) and writes none if
 * any fails; writes are atomic rename, never partial. No
 * catalogs found is an error (origin), exit 1; check failure
 * exit 1 with the fix command named; success exit 0. */
struct CatalogState {
  bool wellFormed = true;
  bool ordered = true;
  bool canonicalFormat = true;
  bool hasDuplicates = false;
  bool hasMissingName = false;
};
inline bool catalogValid(const CatalogState& c) {
  return c.wellFormed && !c.hasDuplicates && !c.hasMissingName;
}
inline bool needsFix(const CatalogState& c) {
  return catalogValid(c) && (!c.ordered || !c.canonicalFormat);
}
inline bool checkPasses(const CatalogState& c) {
  return catalogValid(c) && !needsFix(c);
}
struct RunPlan {
  int exitCode = 0;
  int catalogs = 0;
  int toFix = 0;
  bool writeAny = false;
};
inline RunPlan planRun(const std::vector<CatalogState>& cats,
                       bool fix) {
  RunPlan p;
  p.catalogs = static_cast<int>(cats.size());
  if (cats.empty()) { p.exitCode = 1; return p; }
  for (auto& c : cats) if (needsFix(c)) ++p.toFix;
  bool allValid = true;
  for (auto& c : cats) allValid = allValid && catalogValid(c);
  if (!allValid) { p.exitCode = 1; p.writeAny = false; return p; }
  if (fix) {
    p.exitCode = 0;
    p.writeAny = p.toFix > 0;
  } else {
    p.exitCode = p.toFix > 0 ? 1 : 0;
    p.writeAny = false;
  }
  return p;
}

/* D-C599-7: guardrail wiring. --check runs in pre-commit and
 * CI guardrails (origin wiring); --fix is manual only, never
 * run by a hook (hooks must not rewrite the tree). The tool
 * itself is a required executable; a missing tool fails the
 * guardrail rather than silently skipping (origin pre-commit
 * silently skips when the script is absent — not copied). */
inline constexpr bool kCheckInPreCommit = true;
inline constexpr bool kCheckInCiGuardrails = true;
inline constexpr bool kFixInHook = false;
inline constexpr bool kMissingToolFailsGuardrail = true;
inline constexpr const char* kFixCommand =
    "python3 tools/ci/sort_string_catalogs.py --fix";

/* D-C599-8: Qt 6 parameters. Catalogs load via QTranslator per
 * locale with English-source fallback (C457, credited); the
 * canonical-order check is a build/CI guardrail, not runtime
 * behaviour — no user-facing string changes, keyboard/AT-SPI
 * surface unchanged. Status is a localised key, never hard-
 * coded English. Linguist lupdate/lrelease + base .so U-66. */
inline constexpr const char* kStatusKey =
    "settings.language.catalog_status";
inline constexpr const char* kAtSpiName = "catalog_sort_status";
inline constexpr const char* kCatalogDir = "i18n";
inline constexpr bool kQtWiringPendingU66 = true;

inline bool defectsNotCopied() {
  /* duplicates fail; string+plurals same key legal, plurals
   * first; check/fix agree on formatting-only drift; invalid
   * catalog blocks all writes; non-locale names rejected;
   * comment blocks preserved as multiset. */
  std::vector<Entry> dup = {{"", "a"}, {"", "a"}};
  std::vector<Entry> both = {{"", "m", Kind::String},
                             {"", "m", Kind::Plurals}};
  auto orderedBoth = canonicalOrder(both);
  CatalogState fmtOnly; fmtOnly.canonicalFormat = false;
  CatalogState bad; bad.hasDuplicates = true;
  CatalogState good;
  auto blocked = planRun({good, bad}, true);
  return !duplicateKeys(dup).empty() &&
         orderedBoth[0].kind == Kind::Plurals &&
         duplicateKeys(both).empty() &&
         !checkPasses(fmtOnly) && needsFix(fmtOnly) &&
         blocked.exitCode == 1 && !blocked.writeAny &&
         !isCatalogFilename("linkpoint_night.ts") &&
         !isCatalogFilename("linkpoint_en.ts.bak") &&
         blocksPreserved({"<!-- hdr -->", "<string a/>"},
                         {"<string a/>", "<!-- hdr -->"}) &&
         !blocksPreserved({"<!-- hdr -->", "<string a/>"},
                          {"<string a/>"});
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::canonicalcatalogs
#endif
