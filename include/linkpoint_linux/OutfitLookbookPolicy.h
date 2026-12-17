/* OutfitLookbookPolicy.h -- mirror cycle 699 (Linux).
 * Target: queued lookbook parity. Android 7c463ad8..72a653c3
 * was internal only (RLVa @tpto test fix + a compile arg), so
 * this cycle advances the burst remainder: Android
 * OutfitLookbookStore.kt @72a653c3 -- per-account pinned
 * outfit folders, cached outfit metadata codec (offline
 * titles/item counts), <=256x320 WebP portrait thumbnails,
 * offline entry merge/sort, delete/clear-account/clear-grid.
 * Linux had outfit item actions (c678) but no lookbook store
 * policy at all (grep-verified, no duplicate).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard, resizable
 * multi-window): lookbook is a dock (QListView icon mode,
 * objectName outfit_lookbook_dock), pin is a checkable
 * QToolButton / context-menu action (Ctrl+P), thumbnails
 * live under $XDG_DATA_HOME/linkpoint/outfit-lookbook/
 * <scope>/<folderId>.webp (QStandardPaths::AppDataLocation),
 * metadata/pins in QSettings keys outfit_pinned_v1_<scope> /
 * outfit_metadata_v1_<scope>, capture scales via
 * QImage::scaled(256,320,KeepAspectRatio,SmoothTransformation)
 * and saves WebP quality 80 through QSaveFile (atomic).
 * Arrow keys move in the grid, Enter wears, Esc closes a
 * context menu and returns focus to the grid; pinned state
 * is in accessibleName (AT-SPI), never colour alone.
 * Qt6/moc mount + base .so inventory feed pending U-66 --
 * contract only, not claimed.
 *
 * D-C699-1 cached-metadata codec (cap 128, escape, dedupe),
 * D-C699-2 pinned set ops + pinned-first / offline sort,
 * D-C699-3 offline merge + thumbnail plan + scope/delete/
 *          clear plans,
 * D-C699-4 consumer counters/status/teardown.
 * Defects not copied: Android codec accepts the zero UUID
 * and silently drops fields past the third -- Linux refuses
 * zero-UUID rows and counts malformed rows; Android scope
 * sanitising is delegated opaquely -- Linux pins an explicit
 * allowlist and refuses empty/./.. scopes so a scope can
 * never traverse out of the lookbook root; Android writes
 * thumbnails via a predictable <id>.webp.tmp -- Linux plan
 * requires QSaveFile-style unique temp + atomic rename.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::outfitlookbook {

inline constexpr int kCycle = 699;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxCachedOutfits = 128;   // MAX_CACHED_OUTFITS
inline constexpr int kMaxThumbWidth = 256;      // MAX_THUMB_WIDTH
inline constexpr int kMaxThumbHeight = 320;     // MAX_THUMB_HEIGHT
inline constexpr int kThumbQuality = 80;        // THUMB_QUALITY
inline constexpr const char* kDockObjectName = "outfit_lookbook_dock";
inline constexpr const char* kStatusKey = "shell.outfit.lookbook_status";
inline constexpr const char* kPinnedKeyPrefix = "outfit_pinned_v1_";
inline constexpr const char* kMetadataKeyPrefix = "outfit_metadata_v1_";
inline constexpr const char* kThumbExtension = ".webp";

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}
inline std::string lowerAscii(std::string s) {
  for (char& c : s) c = static_cast<char>(
      std::tolower(static_cast<unsigned char>(c)));
  return s;
}
/* Canonical 8-4-4-4-12 hex UUID, normalised lowercase.
 * Zero UUID refused (defect not copied). */
inline std::optional<std::string> normalizeUuid(const std::string& raw) {
  std::string s = lowerAscii(trim(raw));
  if (s.size() != 36) return std::nullopt;
  for (size_t i = 0; i < s.size(); ++i) {
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (s[i] != '-') return std::nullopt;
    } else if (!std::isxdigit(static_cast<unsigned char>(s[i]))) {
      return std::nullopt;
    }
  }
  if (s == "00000000-0000-0000-0000-000000000000") return std::nullopt;
  return s;
}

struct CachedOutfit {
  std::string folderId;
  std::string name;
  std::optional<int> itemCount;
  bool operator==(const CachedOutfit& o) const {
    return folderId == o.folderId && name == o.name &&
           itemCount == o.itemCount;
  }
};
inline std::optional<CachedOutfit> sanitize(CachedOutfit e) {
  auto id = normalizeUuid(e.folderId);
  if (!id) return std::nullopt;
  e.folderId = *id;
  e.name = trim(e.name);
  if (e.name.empty()) return std::nullopt;
  if (e.itemCount && *e.itemCount < 0) e.itemCount = 0;
  return e;
}
inline std::string escapeName(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '\\') out += "\\\\";
    else if (c == '|') out += "\\p";
    else if (c != '\r' && c != '\n') out += c;
  }
  return out;
}
inline std::string unescapeName(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '\\' && i + 1 < s.size()) {
      char n = s[++i];
      out += (n == 'p' ? '|' : n);
    } else {
      out += s[i];
    }
  }
  return out;
}

/* D-C699-1: Android CachedOutfitMetadataCodec verbatim in
 * behaviour (sanitize -> distinct-by-id first-wins -> cap
 * 128 -> "id|escaped-name|count-or-empty" lines), plus the
 * zero-UUID refusal above. */
inline std::string encodeMetadata(const std::vector<CachedOutfit>& in) {
  std::string out;
  std::set<std::string> seen;
  int kept = 0;
  for (const auto& raw : in) {
    auto e = sanitize(raw);
    if (!e || !seen.insert(e->folderId).second) continue;
    if (kept >= kMaxCachedOutfits) break;
    if (!out.empty()) out += '\n';
    out += e->folderId + "|" + escapeName(e->name) + "|" +
           (e->itemCount ? std::to_string(*e->itemCount) : std::string());
    ++kept;
  }
  return out;
}
struct DecodeResult {
  std::vector<CachedOutfit> entries;
  int malformed = 0;
};
inline DecodeResult decodeMetadata(const std::string& raw) {
  DecodeResult r;
  if (trim(raw).empty()) return r;
  std::set<std::string> seen;
  size_t pos = 0;
  while (pos <= raw.size()) {
    size_t nl = raw.find('\n', pos);
    std::string line = raw.substr(
        pos, nl == std::string::npos ? std::string::npos : nl - pos);
    pos = nl == std::string::npos ? raw.size() + 1 : nl + 1;
    if (trim(line).empty()) continue;
    std::vector<std::string> parts;
    size_t p = 0;
    while (true) {
      size_t bar = line.find('|', p);
      parts.push_back(line.substr(
          p, bar == std::string::npos ? std::string::npos : bar - p));
      if (bar == std::string::npos) break;
      p = bar + 1;
    }
    if (parts.size() < 2 || parts.size() > 3) { ++r.malformed; continue; }
    std::optional<int> count;
    if (parts.size() == 3 && !trim(parts[2]).empty()) {
      try {
        size_t used = 0;
        int v = std::stoi(trim(parts[2]), &used);
        if (used != trim(parts[2]).size()) { ++r.malformed; continue; }
        count = std::max(0, v);
      } catch (...) { ++r.malformed; continue; }
    }
    auto e = sanitize({parts[0], unescapeName(parts[1]), count});
    if (!e) { ++r.malformed; continue; }
    if (seen.insert(e->folderId).second) {
      r.entries.push_back(*e);
      if (static_cast<int>(r.entries.size()) >= kMaxCachedOutfits) break;
    }
  }
  return r;
}

/* D-C699-2: pinned set ops (toggle/set/remove, all returning
 * the new set; remove of an unpinned id is a no-op) and the
 * two Android sorts. */
using PinnedSet = std::set<std::string>;
inline PinnedSet togglePinned(PinnedSet cur, const std::string& id) {
  auto n = normalizeUuid(id);
  if (!n) return cur;
  if (!cur.erase(*n)) cur.insert(*n);
  return cur;
}
inline PinnedSet setPinned(PinnedSet cur, const std::string& id,
                           bool pinned) {
  auto n = normalizeUuid(id);
  if (!n) return cur;
  if (pinned) cur.insert(*n); else cur.erase(*n);
  return cur;
}
inline PinnedSet removePinned(PinnedSet cur, const std::string& id) {
  auto n = normalizeUuid(id);
  if (n) cur.erase(*n);
  return cur;
}
/* Stable partition: pinned first, relative order preserved
 * within each group; empty pin set / <=1 folder unchanged. */
inline std::vector<std::string> sortPinnedFirst(
    std::vector<std::string> folderIds, const PinnedSet& pinned) {
  if (pinned.empty() || folderIds.size() <= 1) return folderIds;
  std::stable_partition(folderIds.begin(), folderIds.end(),
      [&](const std::string& id) {
        auto n = normalizeUuid(id);
        return n && pinned.count(*n) > 0;
      });
  return folderIds;
}
struct OfflineEntry {
  std::string folderId;
  std::optional<std::string> name;
  std::optional<int> itemCount;
  bool isPinned = false;
  bool hasThumbnail = false;
};
/* Android sortOfflineOutfitsWithPinnedFirst: pinned desc,
 * thumbnail desc, named before unnamed, name lowercase asc,
 * folderId asc. */
inline std::vector<OfflineEntry> sortOffline(
    std::vector<OfflineEntry> entries) {
  std::stable_sort(entries.begin(), entries.end(),
      [](const OfflineEntry& a, const OfflineEntry& b) {
        if (a.isPinned != b.isPinned) return a.isPinned;
        if (a.hasThumbnail != b.hasThumbnail) return a.hasThumbnail;
        bool an = !a.name || trim(*a.name).empty();
        bool bn = !b.name || trim(*b.name).empty();
        if (an != bn) return bn;
        std::string al = lowerAscii(a.name.value_or(""));
        std::string bl = lowerAscii(b.name.value_or(""));
        if (al != bl) return al < bl;
        return a.folderId < b.folderId;
      });
  return entries;
}

/* D-C699-3: scope, thumbnail, offline merge, delete/clear. */
/* Explicit allowlist scope: [A-Za-z0-9._-] kept, everything
 * else '_'; empty / "." / ".." refused (no traversal). */
inline std::optional<std::string> sanitizeScope(const std::string& raw) {
  std::string out;
  for (char c : trim(raw)) {
    bool ok = std::isalnum(static_cast<unsigned char>(c)) ||
              c == '.' || c == '_' || c == '-';
    out += ok ? c : '_';
  }
  if (out.empty() || out == "." || out == "..") return std::nullopt;
  return out;
}
inline std::optional<std::string> thumbnailFileName(
    const std::string& folderId) {
  auto id = normalizeUuid(folderId);
  if (!id) return std::nullopt;
  return *id + kThumbExtension;
}
/* Folder ids from a directory listing: *.webp (any case)
 * whose stem is a valid non-zero UUID; others ignored. */
inline PinnedSet thumbnailIdsFromListing(
    const std::vector<std::string>& fileNames) {
  PinnedSet ids;
  for (const auto& name : fileNames) {
    if (name.size() <= 5) continue;
    if (lowerAscii(name.substr(name.size() - 5)) != kThumbExtension)
      continue;
    if (auto id = normalizeUuid(name.substr(0, name.size() - 5)))
      ids.insert(*id);
  }
  return ids;
}
struct ThumbPlan {
  bool accept = false;
  int dstWidth = 0, dstHeight = 0;
  bool scaled = false;
  int quality = kThumbQuality;
  bool atomicUniqueTemp = true;  // QSaveFile, never <id>.webp.tmp
};
/* Android downscaleThumbnail + encodeWebp quality clamp:
 * non-positive source refused; already-fitting source kept
 * unscaled; else proportional fit in 256x320, rounded,
 * clamped to [1,max]. Empty encoded bytes refused by the
 * caller plan flag below. */
inline ThumbPlan planThumbnail(int srcW, int srcH, int quality = kThumbQuality,
                               bool encodedEmpty = false) {
  ThumbPlan p;
  p.quality = std::clamp(quality, 1, 100);
  if (srcW <= 0 || srcH <= 0 || encodedEmpty) return p;
  p.accept = true;
  if (srcW <= kMaxThumbWidth && srcH <= kMaxThumbHeight) {
    p.dstWidth = srcW; p.dstHeight = srcH;
    return p;
  }
  double scale = std::min(
      static_cast<double>(kMaxThumbWidth) / srcW,
      static_cast<double>(kMaxThumbHeight) / srcH);
  p.dstWidth = std::clamp(
      static_cast<int>(std::lround(srcW * scale)), 1, kMaxThumbWidth);
  p.dstHeight = std::clamp(
      static_cast<int>(std::lround(srcH * scale)), 1, kMaxThumbHeight);
  p.scaled = true;
  return p;
}
/* Offline merge: union of metadata + thumbnail + pinned ids
 * (metadata order first, then thumbnails, then pins), each
 * entry carrying name/count/pinned/thumbnail, offline-sorted. */
inline std::vector<OfflineEntry> mergeOffline(
    const std::vector<CachedOutfit>& metadata,
    const PinnedSet& thumbnailIds, const PinnedSet& pinned) {
  std::vector<std::string> order;
  std::set<std::string> seen;
  auto add = [&](const std::string& id) {
    if (auto n = normalizeUuid(id); n && seen.insert(*n).second)
      order.push_back(*n);
  };
  for (const auto& m : metadata) add(m.folderId);
  for (const auto& id : thumbnailIds) add(id);
  for (const auto& id : pinned) add(id);
  std::vector<OfflineEntry> out;
  for (const auto& id : order) {
    OfflineEntry e;
    e.folderId = id;
    for (const auto& m : metadata)
      if (auto n = normalizeUuid(m.folderId); n && *n == id) {
        e.name = m.name; e.itemCount = m.itemCount; break;
      }
    e.isPinned = pinned.count(id) > 0;
    e.hasThumbnail = thumbnailIds.count(id) > 0;
    out.push_back(e);
  }
  return sortOffline(std::move(out));
}
inline bool hasAnyOffline(const std::vector<CachedOutfit>& metadata,
                          const PinnedSet& thumbnailIds,
                          const PinnedSet& pinned) {
  return !pinned.empty() || !metadata.empty() || !thumbnailIds.empty();
}
struct DeletePlan {
  bool deleteThumbnail = true;
  bool dropMetadata = false;   // only if present (Android)
  bool removePin = true;
};
inline DeletePlan planDeleteOutfit(
    const std::vector<CachedOutfit>& metadata, const std::string& id) {
  DeletePlan p;
  auto n = normalizeUuid(id);
  p.dropMetadata = n && std::any_of(metadata.begin(), metadata.end(),
      [&](const CachedOutfit& m) {
        auto mn = normalizeUuid(m.folderId);
        return mn && *mn == *n;
      });
  return p;
}
/* clearGrid: a child dir belongs to the grid iff its name is
 * exactly the sanitized grid scope or starts "<grid>_". */
inline bool dirBelongsToGrid(const std::string& dirName,
                             const std::string& gridScope) {
  auto g = sanitizeScope(gridScope);
  if (!g) return false;
  return dirName == *g ||
         dirName.rfind(*g + "_", 0) == 0;
}

/* D-C699-4: consumer -- feeds merged offline entries,
 * counters, status, teardown. */
class Consumer {
 public:
  std::vector<OfflineEntry> feed(
      const std::vector<CachedOutfit>& metadata,
      const PinnedSet& thumbnailIds, const PinnedSet& pinned) {
    auto entries = mergeOffline(metadata, thumbnailIds, pinned);
    feeds_++;
    lastCount_ = static_cast<int>(entries.size());
    lastPinned_ = static_cast<int>(std::count_if(
        entries.begin(), entries.end(),
        [](const OfflineEntry& e) { return e.isPinned; }));
    lastThumbs_ = static_cast<int>(std::count_if(
        entries.begin(), entries.end(),
        [](const OfflineEntry& e) { return e.hasThumbnail; }));
    return entries;
  }
  int feeds() const { return feeds_; }
  int lastCount() const { return lastCount_; }
  int lastPinned() const { return lastPinned_; }
  int lastThumbs() const { return lastThumbs_; }
  std::string status() const {
    return std::string(kStatusKey) + ": feeds=" +
           std::to_string(feeds_) + " outfits=" +
           std::to_string(lastCount_) + " pinned=" +
           std::to_string(lastPinned_);
  }
  void teardown() { feeds_ = lastCount_ = lastPinned_ = lastThumbs_ = 0; }

 private:
  int feeds_ = 0, lastCount_ = 0, lastPinned_ = 0, lastThumbs_ = 0;
};

inline bool outfitLookbookOk699() {
  const std::string a = "11111111-1111-4111-8111-111111111111";
  const std::string b = "22222222-2222-4222-8222-222222222222";
  const std::string c = "33333333-3333-4333-8333-333333333333";
  // Codec round-trip with escapes + dedupe + blank-name drop.
  std::string wire = encodeMetadata(
      {{a, " Gala | Night \\ ", 12}, {a, "Dupe", 1}, {b, "  ", 3}});
  auto back = decodeMetadata(wire);
  if (back.entries.size() != 1 || back.entries[0].name != "Gala | Night \\" ||
      back.entries[0].itemCount != std::optional<int>(12))
    return false;
  // Pinned-first stable partition (Android test vector shape).
  auto sorted = sortPinnedFirst({a, b, c}, {c});
  if (sorted != std::vector<std::string>({c, a, b})) return false;
  // Thumbnail downscale vectors from the Android test.
  auto land = planThumbnail(1920, 1080);
  auto port = planThumbnail(1080, 1920);
  if (land.dstWidth != 256 || land.dstHeight != 144 ||
      port.dstWidth != 180 || port.dstHeight != 320)
    return false;
  // Offline merge union + pinned first.
  auto merged = mergeOffline({{a, "Alpha", 2}}, {b}, {c});
  return merged.size() == 3 && merged[0].folderId == c &&
         merged[0].isPinned && !merged[0].name.has_value();
}

}  // namespace linkpoint::outfitlookbook
