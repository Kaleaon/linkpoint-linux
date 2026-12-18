/* GestureMergeLoadedPolicy — mirror
 * cycle 754. Origin: Android 4e5eec5d
 * (c94e8482..4e5eec5d): guard batch
 * gesture loads by asset as well as
 * item. The single loader already
 * required itemId+assetId to still
 * match the active entry, but the
 * batch loader replaced by itemId
 * alone, so a gesture replaced (same
 * item, new asset) while its batch
 * fetch was in flight was overwritten
 * by the stale load. Both loaders now
 * share one merge. Linux had gesture
 * play over the base C ABI but no
 * merge-loaded active-gesture policy.
 * Translated, not copied: Qt6 desktop
 * mouse+keyboard, multi-window panes
 * over base linuxX64/linuxArm64 C ABI;
 * ids arrive as UUID text, so identity
 * compares normalised (case/hyphens/
 * braces ignored), output preserves
 * the loaded entry verbatim. No
 * protocol behaviour invented.
 *
 * D-C754-1 item+asset guard: a loaded
 *   gesture replaces an active entry
 *   only when BOTH itemId and assetId
 *   still match. Same item, new asset
 *   (replaced in flight) is stale and
 *   never overwrites; an item no
 *   longer active (deactivated in
 *   flight) is never resurrected.
 *   Single and batch loads share this
 *   one merge — no second path.
 * D-C754-2 no-change identity: empty
 *   existing/loaded, or a batch where
 *   nothing matches, returns the
 *   existing list unchanged with
 *   changed=false, so the shell emits
 *   no spurious state update / Qt
 *   model reset. Order and unmatched
 *   entries are preserved exactly;
 *   duplicate active entries for one
 *   item+asset all merge.
 * D-C754-3 explicit-play return: a
 *   fetched+parsed gesture may be
 *   returned/played explicitly even
 *   when no longer active (deliberate
 *   play paths); a non-null return is
 *   NOT proof of active. classify()
 *   separates merged / stale-asset /
 *   not-active / invalid-id so callers
 *   cannot conflate them. Null/empty
 *   item or asset id never merges and
 *   is never explicitly playable.
 * D-C754-4 consumer: Qt objectName +
 *   localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   merged/stale/notActive/invalid/
 *   unchanged; teardown clears and
 *   refuses more.
 * Defects not copied: batch replace
 * by itemId alone, resurrecting a
 * deactivated gesture, associateBy
 * last-wins letting a stale duplicate
 * shadow a valid loaded entry (any
 * item+asset match in the batch
 * merges), null-id matching, English
 * literal labels.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::gesturemerge {

inline constexpr int kCycle = 754;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "gesture_merge_loaded_status";
inline constexpr const char* kStatusKey =
    "shell.gesture.merge_loaded_status";

struct Entry {
  std::string itemId, assetId, name;
  bool loaded = false;
};

inline std::string normalisedId(const std::string& id) {
  std::string out;
  for (char c : id) {
    if (c == '-' || c == '{' || c == '}' || c == ' ' ||
        c == '\t')
      continue;
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    out += c;
  }
  return out;
}
inline bool isNullId(const std::string& id) {
  const std::string n = normalisedId(id);
  if (n.empty()) return true;
  for (char c : n)
    if (c != '0') return false;
  return true;
}
inline bool idsEqual(const std::string& a,
                     const std::string& b) {
  return !isNullId(a) && !isNullId(b) &&
         normalisedId(a) == normalisedId(b);
}
inline bool validEntry(const Entry& e) {
  return !isNullId(e.itemId) && !isNullId(e.assetId);
}

enum class Outcome {
  kMerged,
  kStaleAsset,
  kNotActive,
  kInvalidId,
};

/* D-C754-3: what one loaded gesture is
 * relative to the active list. */
inline Outcome classify(
    const std::vector<Entry>& existing,
    const Entry& loaded) {
  if (!validEntry(loaded)) return Outcome::kInvalidId;
  bool itemSeen = false;
  for (const Entry& e : existing) {
    if (!idsEqual(e.itemId, loaded.itemId)) continue;
    itemSeen = true;
    if (idsEqual(e.assetId, loaded.assetId))
      return Outcome::kMerged;
  }
  return itemSeen ? Outcome::kStaleAsset
                  : Outcome::kNotActive;
}

/* D-C754-3: explicit play may use a
 * parsed gesture that is not active;
 * this never implies active. */
inline bool mayPlayExplicitly(const Entry& parsed) {
  return validEntry(parsed) && parsed.loaded;
}

struct Result {
  std::vector<Entry> entries;
  bool changed = false;
  int merged = 0, stale = 0, notActive = 0, invalid = 0;
};

/* D-C754-1/2: the one shared merge for
 * single and batch loads. */
inline Result mergeLoaded(
    const std::vector<Entry>& existing,
    const std::vector<Entry>& loaded) {
  Result r;
  r.entries = existing;
  if (existing.empty() || loaded.empty()) {
    for (const Entry& l : loaded) {
      switch (classify(existing, l)) {
        case Outcome::kMerged: ++r.merged; break;
        case Outcome::kStaleAsset: ++r.stale; break;
        case Outcome::kNotActive: ++r.notActive; break;
        case Outcome::kInvalidId: ++r.invalid; break;
      }
    }
    return r;
  }
  for (const Entry& l : loaded) {
    switch (classify(existing, l)) {
      case Outcome::kMerged: ++r.merged; break;
      case Outcome::kStaleAsset: ++r.stale; break;
      case Outcome::kNotActive: ++r.notActive; break;
      case Outcome::kInvalidId: ++r.invalid; break;
    }
  }
  for (Entry& e : r.entries) {
    for (const Entry& l : loaded) {
      if (idsEqual(e.itemId, l.itemId) &&
          idsEqual(e.assetId, l.assetId)) {
        e = l;
        r.changed = true;
        break;
      }
    }
  }
  if (!r.changed) r.entries = existing;
  return r;
}

inline bool gestureMergeOk754() {
  return kCycle == 754 && kDecisions == 4;
}

class Policy {
 public:
  bool onMerge(const std::vector<Entry>& existing,
               const std::vector<Entry>& loaded,
               Result* out) {
    if (tornDown_ || !out) return false;
    *out = mergeLoaded(existing, loaded);
    merged_ += out->merged;
    stale_ += out->stale;
    notActive_ += out->notActive;
    invalid_ += out->invalid;
    if (!out->changed) ++unchanged_;
    return true;
  }
  int64_t merged() const { return merged_; }
  int64_t stale() const { return stale_; }
  int64_t notActive() const { return notActive_; }
  int64_t invalid() const { return invalid_; }
  int64_t unchanged() const { return unchanged_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    merged_ = stale_ = notActive_ = invalid_ =
        unchanged_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t merged_ = 0, stale_ = 0, notActive_ = 0;
  int64_t invalid_ = 0, unchanged_ = 0;
};

}  // namespace linkpoint::gesturemerge
