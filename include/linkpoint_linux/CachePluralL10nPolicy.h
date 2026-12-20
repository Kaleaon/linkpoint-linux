/* CachePluralL10nPolicy - c827.
 * Origin: queued Android 60d6af71 cache
 * plurals (f6aba4f1..60d6af71, queued at
 * c826 while Apple AO canonical decode
 * landed). Three c824 cache-telemetry
 * count strings converted from plain
 * strings to CLDR plurals x11 locales:
 * settings_cache_bg_writes,
 * settings_cache_bucket_items,
 * settings_cache_bucket_hits_misses.
 * Linux gap grep-verified: c824 keys are
 * plain-string only, no numerus/CLDR
 * policy governed them. Translated to
 * Linux parameters: Qt6 desktop, mouse+
 * keyboard, resizable multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; plurals are Qt
 * numerus forms selected by the locale
 * CLDR category, not Android
 * getQuantityString. Missing locale =
 * KEY, never English. No protocol
 * invented; c824 assembly/order/separators
 * unchanged, this policy governs only
 * plural form selection for the 3 keys.
 *
 * D-C827-1 catalogue: 3 plural keys
 *   sorted, KEY-only, x11 locales (en ar
 *   de es fr it ja ko pt-rBR ru zh-rCN),
 *   0 new keys (c824 keys reused).
 *   Conversions exactly: bg_writes and
 *   bucket_items one %1$d;
 *   bucket_hits_misses %1$d+%2$d. No
 *   "(s)" parenthetical survives.
 * D-C827-2 governing counts distinct:
 *   bg_writes keyed by writes (always
 *   rendered, zero included per c824);
 *   bucket_items keyed by entries;
 *   bucket_hits_misses keyed by HITS
 *   (never misses, never hits+misses).
 *   Full CLDR sets per locale: ar six
 *   (zero/one/two/few/many/other), ru
 *   one/few/many/other, es/fr/it/pt-BR
 *   one/many/other, ja/ko/zh-CN other,
 *   en/de one/other. Category outside
 *   the locale set is invalid, never
 *   coerced to other.
 * D-C827-3 zero suppression (c824
 *   verbatim): bucket_items fragment
 *   omitted whole iff entries==0;
 *   bucket_hits_misses omitted whole iff
 *   hits+misses==0 -- but hits==0 with
 *   misses>0 still renders, category
 *   selected by hits==0. Suppressed
 *   fragments resolve no template and
 *   count no key-shown. Negative counts
 *   invalid.
 * D-C827-4 consumer: missing/blank
 *   locale template shows the KEY itself,
 *   never English; malformed template
 *   (wrong/missing/extra conversion)
 *   invalid; single-pass substitution;
 *   stable unlocalized objectNames;
 *   AT-SPI text under settings cache
 *   panel, not a live region; counters
 *   writes/items/hits-misses/suppressed/
 *   key-shown/unknown; teardown clears
 *   + refuses.
 * Defects not copied: "(s)" plurals,
 * English one/other forced on every
 * locale, misses/total-keyed hits form,
 * zero-fragment rendering, English
 * masking, frozen locale, localized
 * objectName, live-region spam.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::cacheplural {

inline constexpr int kCycle = 827;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 0;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kBgWritesKey =
    "settings_cache_bg_writes";
inline constexpr const char* kBucketHitsMissesKey =
    "settings_cache_bucket_hits_misses";
inline constexpr const char* kBucketItemsKey =
    "settings_cache_bucket_items";
inline constexpr const char* kPanelObjectName =
    "settings_cache_panel";
inline constexpr const char* kStatusObjectName =
    "cache_plural_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.cache_plural.l10n_status";
inline constexpr const char* kUnknownKey =
    "cache_plural_l10n_unknown_key";

enum class Category { kZero, kOne, kTwo, kFew,
                      kMany, kOther, kInvalid };

inline const char* const* catalogue() {
  static const char* keys[] = {
      kBgWritesKey, kBucketHitsMissesKey,
      kBucketItemsKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
// CLDR category set size per locale tag.
inline int categorySetSize(const char* locale) {
  if (!locale) return 0;
  if (!std::strcmp(locale, "ar")) return 6;
  if (!std::strcmp(locale, "ru")) return 4;
  if (!std::strcmp(locale, "es") ||
      !std::strcmp(locale, "fr") ||
      !std::strcmp(locale, "it") ||
      !std::strcmp(locale, "pt-rBR"))
    return 3;
  if (!std::strcmp(locale, "ja") ||
      !std::strcmp(locale, "ko") ||
      !std::strcmp(locale, "zh-rCN"))
    return 1;
  if (!std::strcmp(locale, "en") ||
      !std::strcmp(locale, "de"))
    return 2;
  return 0;
}
inline bool categoryInLocale(const char* locale,
                             Category c) {
  if (c == Category::kInvalid) return false;
  int n = categorySetSize(locale);
  if (n == 0) return false;
  if (n == 6) return true;
  if (n == 1) return c == Category::kOther;
  if (n == 2)
    return c == Category::kOne ||
           c == Category::kOther;
  if (n == 3)
    return c == Category::kOne ||
           c == Category::kMany ||
           c == Category::kOther;
  return c == Category::kOne ||
         c == Category::kFew ||
         c == Category::kMany ||
         c == Category::kOther;
}
inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool templateOk(const std::string& t, int n) {
  if (blank(t)) return false;
  if (t.find("(s)") != std::string::npos)
    return false;
  int seen[3] = {0, 0, 0};
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 2] != '$' ||
        t[i + 3] != 'd')
      return false;
    int idx = t[i + 1] - '0';
    if (idx < 1 || idx > n) return false;
    ++seen[idx];
    i += 3;
  }
  for (int i = 1; i <= n; ++i)
    if (seen[i] != 1) return false;
  return true;
}
inline std::string subst(const std::string& t,
                         int64_t a, int64_t b) {
  std::string out;
  for (size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 2] == '$' && t[i + 3] == 'd') {
      out += std::to_string(t[i + 1] == '1' ? a : b);
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kPanelObjectName;
  Category category = Category::kInvalid;
  bool valid = false;
  bool suppressed = false;
  bool keyShown = false;
  bool liveRegion = false;
};

class Policy {
 public:
  // Caller supplies the CLDR category for the
  // governing count in the active locale and
  // that category's template (blank = missing
  // locale entry).
  Message bgWrites(int64_t writes,
                   const char* locale, Category cat,
                   const std::string& t) {
    return render(kBgWritesKey, writes, 0, locale,
                  cat, t, 1, writes_);
  }
  Message bucketItems(int64_t entries,
                      const char* locale,
                      Category cat,
                      const std::string& t) {
    if (tornDown_) return refused();
    if (entries < 0) return invalid(kBucketItemsKey);
    if (entries == 0) return suppress(kBucketItemsKey);
    return render(kBucketItemsKey, entries, 0,
                  locale, cat, t, 1, items_);
  }
  Message bucketHitsMisses(int64_t hits,
                           int64_t misses,
                           const char* locale,
                           Category cat,
                           const std::string& t) {
    if (tornDown_) return refused();
    if (hits < 0 || misses < 0)
      return invalid(kBucketHitsMissesKey);
    if (hits + misses == 0)
      return suppress(kBucketHitsMissesKey);
    // Category is hits-keyed by contract: the
    // caller selected it from hits alone.
    return render(kBucketHitsMissesKey, hits,
                  misses, locale, cat, t, 2,
                  hitsMisses_);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t writesCount() const { return writes_; }
  int64_t itemsCount() const { return items_; }
  int64_t hitsMissesCount() const {
    return hitsMisses_;
  }
  int64_t suppressedCount() const {
    return suppressed_;
  }
  int64_t keyShownCount() const { return keyShown_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    writes_ = items_ = hitsMisses_ = 0;
    suppressed_ = keyShown_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message render(const char* key, int64_t a,
                 int64_t b, const char* locale,
                 Category cat, const std::string& t,
                 int n, int64_t& counter) {
    if (tornDown_) return refused();
    if (a < 0 || b < 0) return invalid(key);
    Message out;
    out.key = key;
    out.category = cat;
    if (!categoryInLocale(locale, cat)) {
      ++unknown_;
      return out;
    }
    if (blank(t)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      ++keyShown_;
      ++counter;
      return out;
    }
    if (!templateOk(t, n)) {
      ++unknown_;
      return out;
    }
    out.text = subst(t, a, b);
    out.valid = true;
    ++counter;
    return out;
  }
  Message suppress(const char* key) {
    Message out;
    out.key = key;
    out.valid = true;
    out.suppressed = true;
    ++suppressed_;
    return out;
  }
  Message invalid(const char* key) {
    Message out;
    out.key = key;
    ++unknown_;
    return out;
  }
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t writes_ = 0, items_ = 0, hitsMisses_ = 0;
  int64_t suppressed_ = 0, keyShown_ = 0;
  int64_t unknown_ = 0;
};

inline bool cachePluralOk827() {
  Policy p;
  auto w0 = p.bgWrites(0, "en", Category::kOther,
                       "Writes: %1$d");
  auto w1 = p.bgWrites(1, "ru", Category::kOne,
                       "Записей: %1$d");
  auto wBadCat = p.bgWrites(2, "ja", Category::kOne,
                            "%1$d");
  auto items0 = p.bucketItems(0, "en",
                              Category::kOther, "");
  auto items = p.bucketItems(5, "ar",
                             Category::kFew,
                             " · %1$d items");
  auto hm0 = p.bucketHitsMisses(0, 0, "en",
                                Category::kOther, "");
  auto hmHits0 = p.bucketHitsMisses(
      0, 3, "en", Category::kOther,
      " · %1$d hits / %2$d misses");
  auto hm = p.bucketHitsMisses(1, 9, "en",
                               Category::kOne,
                               " · %1$d hit / %2$d misses");
  auto missing = p.bucketItems(2, "fr",
                               Category::kOther, " ");
  auto paren = p.bucketItems(2, "en",
                             Category::kOther,
                             " · %1$d item(s)");
  auto neg = p.bucketHitsMisses(-1, 0, "en",
                                Category::kOther,
                                "%1$d/%2$d");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
        std::strcmp(catalogue()[i - 1],
                    catalogue()[i]) < 0;
  int64_t w = p.writesCount(), it = p.itemsCount();
  int64_t hmC = p.hitsMissesCount();
  int64_t sup = p.suppressedCount();
  int64_t ks = p.keyShownCount(), unk = p.unknown();
  p.teardown();
  auto after = p.bgWrites(1, "en", Category::kOne,
                          "%1$d");
  return kCycle == 827 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 0 &&
         kLocaleCount == 11 && ordered &&
         categorySetSize("ar") == 6 &&
         categorySetSize("ru") == 4 &&
         categorySetSize("pt-rBR") == 3 &&
         categorySetSize("zh-rCN") == 1 &&
         categorySetSize("xx") == 0 &&
         w0.valid && w0.text == "Writes: 0" &&
         !w0.suppressed && !w0.liveRegion &&
         w1.valid && !wBadCat.valid &&
         items0.valid && items0.suppressed &&
         items0.text.empty() && !items0.keyShown &&
         items.valid && items.text == " · 5 items" &&
         hm0.valid && hm0.suppressed &&
         hmHits0.valid && !hmHits0.suppressed &&
         hmHits0.text == " · 0 hits / 3 misses" &&
         hm.valid && hm.category == Category::kOne &&
         missing.valid && missing.keyShown &&
         missing.text == kBucketItemsKey &&
         !paren.valid && !neg.valid &&
         w == 2 && it == 2 && hmC == 2 && sup == 2 &&
         ks == 1 && unk == 3 &&
         p.writesCount() == 0 && !after.valid;
}

}  // namespace linkpoint::cacheplural
