/* LocaleCollationSortPolicy.h -- mirror cycle
 * 720 (Linux). Android ffd685ee..8cabf528
 * (38 commits/105 files exact via PAT
 * compare; several already mirrored, e.g.
 * active-grid c715). Genuine new chunk
 * mirrored: 2801f421 "Migrate all 19 UI and
 * store list sorters to locale collation with
 * guardrail" -- every name sorter that used
 * raw UTF-16 / lowercase() ordering now uses
 * LocaleFormatters.stringComparator
 * (java.text.Collator, SECONDARY strength:
 * base letters and accents count, case does
 * not), keyed on the active locale so a
 * locale change re-sorts, with a stable id
 * tie-break; a guardrail test forbids raw
 * sorters returning. Apple 04a2492f..03b81d29
 * (Destination Guide feed hardening) queued.
 *
 * Linux translation (Qt6 desktop, keyboard +
 * mouse, AT-SPI): QCollator(QLocale) with
 * case sensitivity off is the mount-time
 * comparator (Qt collation is SECONDARY-like:
 * accents order, case does not); the sort
 * key below is the deterministic reference
 * model for the non-Qt harness -- primary
 * base-letter key, secondary accent ranks,
 * no tertiary case level. Locale tailoring
 * (e.g. German phonebook) belongs to
 * QCollator/ICU at mount, U-66 pending --
 * contract only, not claimed. List order is
 * what AT-SPI traversal and type-ahead see,
 * so it must match the visual order.
 *
 * Defects not copied: D1 upstream guardrail
 * is a source-regex test only (Linux: the
 * audit classifier is a policy decision the
 * shell/CI can run on any sorter site, with
 * counted violations); D2 descending sorts
 * upstream risk reversing the whole list,
 * flipping id ties (Linux: descending
 * inverts the name comparison only, id tie
 * stays ascending); D3 bounded top-N heaps
 * must evict by the same collator, not raw
 * code units, or accented names evict first
 * (Linux: top-N selection uses this policy).
 *
 * D-C720-1 collation key + comparator
 *          (SECONDARY: base, then accent,
 *          case ignored; 19 sorter sites),
 * D-C720-2 entry ordering (group, collated
 *          name, stable id tie; descending
 *          name-only; bounded top-N),
 * D-C720-3 locale session (locale change
 *          bumps generation, stale sorts
 *          refused) + sorter audit guardrail,
 * D-C720-4 consumer (counters, status,
 *          teardown; torn-down refuses).
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::localecollation {

inline constexpr int kCycle = 720;
inline constexpr int kDecisions = 4;
inline constexpr int kSorterSites = 19;
inline constexpr int kStrengthSecondary = 2;
inline constexpr const char* kStatusObjectName =
    "locale_collation_sort_status";
inline constexpr const char* kStatusKey =
    "shell.i18n.locale_collation_sort_status";

/* D-C720-1. Reference collation key. */
struct SortKey {
  std::string primary;          /* base letters */
  std::vector<int> secondary;   /* accent ranks */
};

inline uint32_t nextCodepoint(const std::string& s,
                              size_t& i) {
  const auto c = static_cast<unsigned char>(s[i]);
  if (c < 0x80) { i += 1; return c; }
  int len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
  uint32_t cp = c & (len == 2 ? 0x1F : len == 3 ? 0x0F : 0x07);
  for (int k = 1; k < len && i + k < s.size(); k++)
    cp = (cp << 6) |
         (static_cast<unsigned char>(s[i + k]) & 0x3F);
  i += static_cast<size_t>(len);
  return cp;
}

/* Base letter + accent rank for Latin-1 and
 * common Latin Extended letters; other
 * codepoints pass through as their UTF-8. */
inline void fold(uint32_t cp, std::string& primary,
                 std::vector<int>& secondary) {
  auto one = [&](char base, int accent) {
    primary.push_back(base);
    secondary.push_back(accent);
  };
  if (cp >= 'A' && cp <= 'Z') return one(
      static_cast<char>(cp - 'A' + 'a'), 0);
  if (cp < 0xC0) {
    if (cp < 0x80) return one(static_cast<char>(cp), 0);
    /* keep raw bytes for unmodelled scripts;
     * QCollator tailors them at mount */
    primary.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    primary.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    secondary.push_back(0);
    secondary.push_back(0);
    return;
  }
  uint32_t lo = cp;
  if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) lo = cp + 0x20;
  if (lo >= 0xE0 && lo <= 0xE5) return one('a', lo == 0xE5 ? 5 : static_cast<int>(lo - 0xDF));
  if (lo == 0xE6) { one('a', 6); return one('e', 6); }
  if (lo == 0xE7) return one('c', 1);
  if (lo >= 0xE8 && lo <= 0xEB) return one('e', static_cast<int>(lo - 0xE7));
  if (lo >= 0xEC && lo <= 0xEF) return one('i', static_cast<int>(lo - 0xEB));
  if (lo == 0xF0) return one('d', 1);
  if (lo == 0xF1) return one('n', 1);
  if (lo >= 0xF2 && lo <= 0xF6) return one('o', static_cast<int>(lo - 0xF1));
  if (lo == 0xF8) return one('o', 6);
  if (lo >= 0xF9 && lo <= 0xFC) return one('u', static_cast<int>(lo - 0xF8));
  if (lo == 0xFD || lo == 0xFF) return one('y', lo == 0xFD ? 1 : 2);
  if (lo == 0xFE) { one('t', 1); return one('h', 1); }
  if (cp == 0xDF) { one('s', 1); return one('s', 1); }
  if (cp == 0x152 || cp == 0x153) { one('o', 6); return one('e', 6); }
  if (cp == 0x141 || cp == 0x142) return one('l', 1);
  if (cp == 0x110 || cp == 0x111) return one('d', 2);
  primary.push_back(static_cast<char>(0xC0 | (cp >> 6)));
  primary.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  secondary.push_back(0);
  secondary.push_back(0);
}

inline SortKey sortKey(const std::string& name) {
  SortKey k;
  size_t i = 0;
  while (i < name.size())
    fold(nextCodepoint(name, i), k.primary, k.secondary);
  return k;
}

/* -1 / 0 / +1 at SECONDARY strength. */
inline int compareNames(const std::string& a,
                        const std::string& b) {
  const SortKey ka = sortKey(a), kb = sortKey(b);
  if (ka.primary != kb.primary)
    return ka.primary < kb.primary ? -1 : 1;
  const size_t n = std::min(ka.secondary.size(),
                            kb.secondary.size());
  for (size_t i = 0; i < n; i++)
    if (ka.secondary[i] != kb.secondary[i])
      return ka.secondary[i] < kb.secondary[i] ? -1 : 1;
  return 0; /* case-only difference: equal */
}

/* D-C720-2. Entry ordering. */
struct Entry {
  std::string name;
  std::string id;
  int group = 0;
};

inline int compareEntries(const Entry& a, const Entry& b,
                          bool descending = false) {
  if (a.group != b.group) return a.group < b.group ? -1 : 1;
  const int byName = compareNames(a.name, b.name);
  if (byName != 0) return descending ? -byName : byName;
  if (a.id != b.id) return a.id < b.id ? -1 : 1;
  return 0;
}

inline std::vector<Entry> sortEntries(
    std::vector<Entry> entries, bool descending = false) {
  std::stable_sort(entries.begin(), entries.end(),
      [&](const Entry& a, const Entry& b) {
        return compareEntries(a, b, descending) < 0;
      });
  return entries;
}

/* Bounded top-N by the same comparator: an
 * accented name whose base letters rank
 * early is never evicted by raw code units. */
inline std::vector<Entry> topN(std::vector<Entry> entries,
                               size_t limit) {
  std::vector<Entry> sorted = sortEntries(std::move(entries));
  if (sorted.size() > limit) sorted.resize(limit);
  return sorted;
}

/* D-C720-3. Locale session + audit. */
enum class SorterKind { Collated, RawLowercase, RawCodeUnit, Unknown };

inline SorterKind auditSorter(const std::string& source) {
  auto has = [&](const char* needle) {
    return source.find(needle) != std::string::npos;
  };
  if (has("QCollator") || has("localeComparator") ||
      has("stringComparator") || has("compareNames"))
    return SorterKind::Collated;
  if (has("lowercase") || has("toLower") || has("casefold"))
    return SorterKind::RawLowercase;
  if (has("sortedBy") || has("sortBy") || has("std::sort"))
    return SorterKind::RawCodeUnit;
  return SorterKind::Unknown;
}

class LocaleSession {
 public:
  int64_t setLocale(const std::string& tag) {
    if (tornDown_) return -1;
    if (tag == tag_) return generation_;
    tag_ = tag;
    return ++generation_;
  }
  const std::string& locale() const { return tag_; }
  int64_t generation() const { return generation_; }
  bool accepts(int64_t generation) const {
    return !tornDown_ && generation == generation_;
  }
  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
 private:
  std::string tag_ = "en";
  int64_t generation_ = 1;
  bool tornDown_ = false;
};

/* D-C720-4. Consumer. */
class LocaleCollationConsumer {
 public:
  std::vector<Entry> sort(const std::vector<Entry>& in,
                          int64_t generation,
                          bool descending = false) {
    if (tornDown_ || !session_.accepts(generation)) {
      refused_++;
      return {};
    }
    sorts_++;
    return sortEntries(in, descending);
  }
  SorterKind audit(const std::string& source) {
    const SorterKind k = auditSorter(source);
    if (k == SorterKind::RawLowercase ||
        k == SorterKind::RawCodeUnit)
      violations_++;
    return k;
  }
  LocaleSession& session() { return session_; }
  int64_t sorts() const { return sorts_; }
  int64_t refused() const { return refused_; }
  int64_t violations() const { return violations_; }
  const char* status() const {
    return tornDown_ ? "torn_down" : "ready";
  }
  void teardown() {
    tornDown_ = true;
    session_.teardown();
    sorts_ = refused_ = violations_ = 0;
  }
  bool tornDown() const { return tornDown_; }
 private:
  LocaleSession session_;
  int64_t sorts_ = 0, refused_ = 0, violations_ = 0;
  bool tornDown_ = false;
};

inline bool localeCollationOk720() {
  if (compareNames("apple", "Apple") != 0) return false;
  if (compareNames("resume", "r\xC3\xA9sum\xC3\xA9") >= 0)
    return false;
  if (compareNames("\xC3\x84ra", "Beta") >= 0) return false;
  const auto sorted = sortEntries(
      {{"Beta", "2", 0}, {"\xC3\x84ra", "1", 0},
       {"alpha", "3", 0}});
  if (sorted.size() != 3 || sorted[0].id != "3" ||
      sorted[1].id != "1" || sorted[2].id != "2")
    return false;
  return auditSorter("QCollator c(locale);") ==
         SorterKind::Collated;
}

}  // namespace linkpoint::localecollation
