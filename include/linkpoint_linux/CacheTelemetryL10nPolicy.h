/* CacheTelemetryL10nPolicy - c824.
 * Origin: Android cac708a5 "i18n(settings):
 * localize cache telemetry, bucket stats and
 * size presets" (newest b4be5978..5176cc1e
 * = 2c/19f; 5176cc1e CI/calendar/picker-
 * starvation facets queued, Apple 3a3c17b9..
 * d0a60766 is c823 expandable-state mirror).
 * Android: CacheSettingsSection hardcoded
 * English in the background-cache telemetry
 * line, each bucket's stats line, and the
 * size preset chips + GB/MB unit toggle
 * (units not universal: fr Go/Mo, ru ГБ/МБ).
 * Ten settings_cache_* keys x11; preset
 * lists hold plain MiB and derive labels via
 * size templates; fragments resolved before
 * buildString assembly, conditionals and
 * separators preserved.
 * Linux gap grep-verified: no
 * settings_cache_bg_/bucket_ key in tree.
 * Translated: Qt6 desktop mouse+keyboard,
 * stable unlocalized objectNames, AT-SPI
 * text under settings cache panel; no
 * Compose parameter copied. Missing locale
 * = KEY, never English.
 *
 * D-C824-1 catalogue: 10 new keys sorted,
 *   KEY-only, x11 locales (en ar de es fr
 *   it ja ko pt-rBR ru zh-rCN). Conversions
 *   exactly: bg_gltf_cached/bg_queued/
 *   bg_writes/bucket_items/size_gb/size_mb
 *   one %1$d; bucket_hits_misses %1$d+%2$d;
 *   bucket_disabled/unit_gb/unit_mb none.
 * D-C824-2 presets/units (Android verbatim):
 *   cache presets MiB 512/2048/10240/25600/
 *   51200/102400, min-free 256/512/1024/
 *   2048; label via size_gb (MiB/1024) iff
 *   MiB>=1024 and MiB%1024==0, else size_mb
 *   (MiB) -- reproduces 512 MB, 2/10/25/50/
 *   100 GB, 256 MB, 1 GB. Unit toggle label
 *   is unit_gb/unit_mb, never literal GB/MB.
 *   Non-positive preset invalid.
 * D-C824-3 assembly (Android verbatim):
 *   bg line = bg_writes(writes) + optional
 *   " (<bytes>)" iff bytesWritten>0 +
 *   bg_gltf_cached iff gltf>0 + bg_queued
 *   iff pending>0, in that order, fragments
 *   carry their own leading separator.
 *   Bucket line = used + " / " + (enabled ?
 *   limit : bucket_disabled) + bucket_items
 *   iff entries>0 + bucket_hits_misses iff
 *   hits+misses>0. Negative counts invalid;
 *   zero fragments omitted whole, never
 *   rendered as zero. Formatted byte strings
 *   are caller data, substituted verbatim.
 * D-C824-4 consumer: missing/blank locale
 *   shows the KEY itself, never English;
 *   malformed template (wrong/missing/extra
 *   conversion) invalid; single-pass
 *   substitution; counters preset/bg/bucket/
 *   unit/key-shown/unknown; teardown clears
 *   + refuses. Not a live region.
 * Defects not copied: hardcoded English
 * telemetry/stats/presets/units, English
 * masking, frozen locale, zero-fragment
 * rendering, fragment reordering, localized
 * objectName, live-region spam.
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::cachetelemetry {

inline constexpr int kCycle = 824;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 10;
inline constexpr int kNewKeyCount = 10;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kBgGltfKey =
    "settings_cache_bg_gltf_cached";
inline constexpr const char* kBgQueuedKey =
    "settings_cache_bg_queued";
inline constexpr const char* kBgWritesKey =
    "settings_cache_bg_writes";
inline constexpr const char* kBucketDisabledKey =
    "settings_cache_bucket_disabled";
inline constexpr const char* kBucketHitsMissesKey =
    "settings_cache_bucket_hits_misses";
inline constexpr const char* kBucketItemsKey =
    "settings_cache_bucket_items";
inline constexpr const char* kSizeGbKey =
    "settings_cache_size_gb";
inline constexpr const char* kSizeMbKey =
    "settings_cache_size_mb";
inline constexpr const char* kUnitGbKey =
    "settings_cache_unit_gb";
inline constexpr const char* kUnitMbKey =
    "settings_cache_unit_mb";
inline constexpr const char* kPanelObjectName =
    "settings_cache_panel";
inline constexpr const char* kStatusObjectName =
    "cache_telemetry_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.cache_telemetry.l10n_status";
inline constexpr const char* kUnknownKey =
    "cache_telemetry_l10n_unknown_key";
inline constexpr int64_t kCachePresetsMb[] = {
    512, 2048, 10240, 25600, 51200, 102400};
inline constexpr int64_t kMinFreePresetsMb[] = {
    256, 512, 1024, 2048};

inline const char* const* catalogue() {
  static const char* keys[] = {
      kBgGltfKey,   kBgQueuedKey, kBgWritesKey,
      kBucketDisabledKey, kBucketHitsMissesKey,
      kBucketItemsKey,    kSizeGbKey,
      kSizeMbKey,   kUnitGbKey,  kUnitMbKey};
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
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
// Exact conversion set: args 1..n each once as
// %<i>$d, no other '%'. n==0 means no '%'.
inline bool templateOk(const std::string& t, int n) {
  if (blank(t)) return false;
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
  bool valid = false;
  bool keyShown = false;
  bool liveRegion = false;
};

class Policy {
 public:
  Message presetLabel(int64_t presetMb,
                      const std::string& gbT,
                      const std::string& mbT) {
    if (tornDown_) return refused();
    bool gb = presetMb >= 1024 && presetMb % 1024 == 0;
    Message out;
    out.key = gb ? kSizeGbKey : kSizeMbKey;
    if (presetMb <= 0) { ++unknown_; return out; }
    if (!fill(out, gb ? gbT : mbT, 1,
              gb ? presetMb / 1024 : presetMb, 0))
      return out;
    ++preset_;
    return out;
  }
  Message unitLabel(bool inGb, const std::string& gbT,
                    const std::string& mbT) {
    if (tornDown_) return refused();
    Message out;
    out.key = inGb ? kUnitGbKey : kUnitMbKey;
    if (!fill(out, inGb ? gbT : mbT, 0, 0, 0))
      return out;
    ++unit_;
    return out;
  }
  Message bgSummary(int64_t writes, int64_t bytes,
                    const std::string& bytesFmt,
                    int64_t gltf, int64_t pending,
                    const std::string& writesT,
                    const std::string& gltfT,
                    const std::string& queuedT) {
    if (tornDown_) return refused();
    Message out;
    out.key = kBgWritesKey;
    if (writes < 0 || bytes < 0 || gltf < 0 ||
        pending < 0 || (bytes > 0 && blank(bytesFmt))) {
      ++unknown_;
      return out;
    }
    std::string frag;
    if (!fragment(frag, out, kBgWritesKey, writesT, 1,
                  writes, 0))
      return out;
    out.text = frag;
    if (bytes > 0) out.text += " (" + bytesFmt + ")";
    if (gltf > 0) {
      if (!fragment(frag, out, kBgGltfKey, gltfT, 1,
                    gltf, 0))
        return out;
      out.text += frag;
    }
    if (pending > 0) {
      if (!fragment(frag, out, kBgQueuedKey, queuedT, 1,
                    pending, 0))
        return out;
      out.text += frag;
    }
    out.valid = true;
    ++bg_;
    return out;
  }
  Message bucketStats(const std::string& usedFmt,
                      const std::string& limitFmt,
                      bool enabled, int64_t entries,
                      int64_t hits, int64_t misses,
                      const std::string& disabledT,
                      const std::string& itemsT,
                      const std::string& hitsMissesT) {
    if (tornDown_) return refused();
    Message out;
    out.key = kBucketItemsKey;
    if (blank(usedFmt) || entries < 0 || hits < 0 ||
        misses < 0 ||
        (enabled && blank(limitFmt))) {
      ++unknown_;
      return out;
    }
    out.text = usedFmt + " / ";
    if (enabled) {
      out.text += limitFmt;
    } else {
      std::string frag;
      if (!fragment(frag, out, kBucketDisabledKey,
                    disabledT, 0, 0, 0))
        return out;
      out.text += frag;
    }
    std::string frag;
    if (entries > 0) {
      if (!fragment(frag, out, kBucketItemsKey, itemsT,
                    1, entries, 0))
        return out;
      out.text += frag;
    }
    if (hits + misses > 0) {
      if (!fragment(frag, out, kBucketHitsMissesKey,
                    hitsMissesT, 2, hits, misses))
        return out;
      out.text += frag;
    }
    out.valid = true;
    ++bucket_;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t presetCount() const { return preset_; }
  int64_t bgCount() const { return bg_; }
  int64_t bucketCount() const { return bucket_; }
  int64_t unitCount() const { return unit_; }
  int64_t keyShownCount() const { return keyShown_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    preset_ = bg_ = bucket_ = unit_ = 0;
    keyShown_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  // Blank template = missing locale: show KEY.
  // Malformed = invalid (unknown++).
  bool fragment(std::string& frag, Message& out,
                const char* key, const std::string& t,
                int n, int64_t a, int64_t b) {
    if (blank(t)) {
      frag = key;
      out.keyShown = true;
      ++keyShown_;
      return true;
    }
    if (!templateOk(t, n)) {
      out.valid = false;
      out.text.clear();
      ++unknown_;
      return false;
    }
    frag = subst(t, a, b);
    return true;
  }
  bool fill(Message& out, const std::string& t, int n,
            int64_t a, int64_t b) {
    std::string frag;
    if (!fragment(frag, out, out.key, t, n, a, b))
      return false;
    out.text = frag;
    out.valid = true;
    return true;
  }
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t preset_ = 0, bg_ = 0, bucket_ = 0;
  int64_t unit_ = 0, keyShown_ = 0, unknown_ = 0;
};

inline bool cacheTelemetryOk824() {
  Policy p;
  auto mb = p.presetLabel(512, "%1$d Go", "%1$d Mo");
  auto gb = p.presetLabel(10240, "%1$d Go", "%1$d Mo");
  auto odd = p.presetLabel(1536, "%1$d Go", "%1$d Mo");
  auto badPreset = p.presetLabel(0, "%1$d Go", "%1$d Mo");
  auto unit = p.unitLabel(true, "Go", "Mo");
  auto unitMissing = p.unitLabel(false, "Go", " ");
  auto bg = p.bgSummary(7, 2048, "2 KB", 3, 2,
                        "Writes: %1$d",
                        " · %1$d glTF", " · %1$d queued");
  auto bgBare = p.bgSummary(0, 0, "", 0, 0,
                            "Writes: %1$d",
                            " · %1$d glTF",
                            " · %1$d queued");
  auto bgBad = p.bgSummary(-1, 0, "", 0, 0,
                           "Writes: %1$d", "", "");
  auto bucket = p.bucketStats("1 GB", "2 GB", true, 5,
                              4, 1, "Disabled",
                              " · %1$d items",
                              " · %1$d hits / %2$d misses");
  auto bucketOff = p.bucketStats("1 GB", "", false, 0,
                                 0, 0, "Désactivé",
                                 " · %1$d items",
                                 " · %1$d/%2$d");
  auto bucketBad = p.bucketStats("1 GB", "2 GB", true,
                                 5, 4, 1, "Disabled",
                                 "items",
                                 " · %1$d/%2$d");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
        std::strcmp(catalogue()[i - 1],
                    catalogue()[i]) < 0;
  int64_t pr = p.presetCount(), bgc = p.bgCount();
  int64_t bk = p.bucketCount(), un = p.unitCount();
  int64_t ks = p.keyShownCount(), unk = p.unknown();
  p.teardown();
  auto after = p.unitLabel(true, "Go", "Mo");
  return kCycle == 824 && kDecisions == 4 &&
         kKeyCount == 10 && kNewKeyCount == 10 &&
         kLocaleCount == 11 && ordered &&
         kCachePresetsMb[0] == 512 &&
         kCachePresetsMb[5] == 102400 &&
         kMinFreePresetsMb[3] == 2048 &&
         mb.valid && mb.text == "512 Mo" &&
         mb.key == kSizeMbKey && !mb.liveRegion &&
         gb.valid && gb.text == "10 Go" &&
         odd.valid && odd.text == "1536 Mo" &&
         !badPreset.valid &&
         unit.valid && unit.text == "Go" &&
         unitMissing.valid && unitMissing.keyShown &&
         unitMissing.text == kUnitMbKey &&
         bg.valid &&
         bg.text == "Writes: 7 (2 KB) · 3 glTF"
                    " · 2 queued" &&
         bgBare.valid && bgBare.text == "Writes: 0" &&
         !bgBad.valid &&
         bucket.valid &&
         bucket.text == "1 GB / 2 GB · 5 items"
                        " · 4 hits / 1 misses" &&
         bucketOff.valid &&
         bucketOff.text == "1 GB / Désactivé" &&
         !bucketBad.valid && pr == 3 && bgc == 2 &&
         bk == 2 && un == 2 && ks == 1 && unk == 3 &&
         p.presetCount() == 0 && !after.valid;
}

}  // namespace linkpoint::cachetelemetry
