/* LandmarkFavoritesPolicy.h -- mirror cycle 714
 * (Linux). Newest Android 36038b74..08bec09a is
 * one commit / one file (exact via PAT compare):
 * 08bec09a fixes a Phototools gyro pin string
 * literal for the Spotless parser -- test-only,
 * no shell contract. Newest Apple
 * 3fd145ad..b17b8ccc is 52 commits (exact via PAT
 * compare) with many genuine contracts; this
 * cycle mirrors one bounded piece: the per-grid
 * pinned landmark favorites store Apple added
 * with the Places drawer (9c115195,
 * LandmarkFavoritesStore.swift + tests). Linux
 * already has Places tabs and the favorites-bar
 * visibility switch (c673) but no pinned
 * landmark store: nothing owns per-grid pin
 * order, reorder, orphan pruning, or ordered
 * resolution (grep-verified).
 *
 * Linux translation (Qt6 desktop, mouse+
 * keyboard, resizable multi-window, AT-SPI,
 * freedesktop): the favorites bar is a dock
 * strip in the Places panel; pin/unpin is a
 * context-menu / star toggle, reorder is
 * drag-and-drop plus Alt+Left/Alt+Right (and
 * Alt+Up/Alt+Down in the vertical drawer list)
 * so keyboard-only users get the same ordering
 * contract, and each chip carries an AT-SPI
 * name from the catalogue. Persistence is a
 * QSettings group under the XDG config home
 * keyed exactly like Apple's defaults key
 * (prefix + sanitized grid key), so a grid's
 * favorites never leak into another grid.
 * Qt6/moc mount + base .so landmark feed
 * pending U-66 -- contract only, not claimed;
 * no protocol behaviour invented (landmark
 * inventory itself is owned elsewhere).
 *
 * Defects not copied: Apple accepts any
 * non-empty string as a landmark ID and pins
 * unboundedly; Linux requires UUID shape,
 * refuses the zero UUID, and caps the bar.
 * Apple also lets pin() run while unbound,
 * where the write persists nowhere and the
 * next bindGrid silently discards it; Linux
 * refuses mutations while unbound.
 *
 * D-C714-1 normalization (grid key trim/lower/
 *          sanitize, empty = "default", key
 *          prefix; landmark ID trim/lower,
 *          UUID shape, zero refused),
 * D-C714-2 pin store (per-grid isolation,
 *          bind/unbind/clear, pin/unpin/toggle
 *          idempotent, tolerant load dedupe,
 *          persist only on change),
 * D-C714-3 order (move/moveEarlier/moveLater,
 *          multi-offset reorder, prune
 *          orphans, ordered resolution with
 *          stale IDs omitted, first duplicate
 *          wins),
 * D-C714-4 consumer (counters, status,
 *          teardown; unbound mutations
 *          refused and counted).
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::landmarkfavorites {

inline constexpr int kCycle = 714;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "landmark_favorites_status";
inline constexpr const char* kStatusKey =
    "shell.places.landmark_favorites_status";
/* Apple defaultsKeyPrefix verbatim; on Linux it
 * names the QSettings group, not UserDefaults. */
inline constexpr const char* kKeyPrefix =
    "linkpoint.landmarkFavorites.v1.";
inline constexpr const char* kDefaultGridKey =
    "default";
inline constexpr int kMaxPinned = 128;
inline constexpr const char* kZeroUuid =
    "00000000-0000-0000-0000-000000000000";

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e &&
         std::isspace(
             static_cast<unsigned char>(s[b])))
    ++b;
  while (e > b &&
         std::isspace(
             static_cast<unsigned char>(s[e - 1])))
    --e;
  return s.substr(b, e - b);
}
inline std::string lower(const std::string& s) {
  std::string out = s;
  for (char& c : out)
    c = static_cast<char>(std::tolower(
        static_cast<unsigned char>(c)));
  return out;
}

/* ---- D-C714-1: normalization ---- */
/* Apple normalizedGridKey: trim, lowercase,
 * empty becomes "default", anything outside
 * [a-z0-9._-] becomes '_'. Note the documented
 * collision this inherits ("a/b" and "a_b" share
 * a key) -- grid keys are hostnames in practice,
 * and matching Apple's key keeps the two shells'
 * stores describing the same grid. */
inline std::string normalizedGridKey(
    const std::string& gridKey) {
  const std::string t = lower(trim(gridKey));
  if (t.empty()) return kDefaultGridKey;
  std::string out;
  for (char c : t) {
    const bool ok =
        (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') || c == '.' ||
        c == '_' || c == '-';
    out += ok ? c : '_';
  }
  return out.empty() ? kDefaultGridKey : out;
}
inline std::string storageKey(
    const std::string& gridKey) {
  return std::string(kKeyPrefix) +
         normalizedGridKey(gridKey);
}
/* Landmark IDs are inventory UUIDs. Apple only
 * trims/lowercases; Linux additionally requires
 * canonical 8-4-4-4-12 hex shape and refuses
 * the zero UUID, so a corrupt persisted entry
 * can never pin a phantom favorite. Returns ""
 * for anything invalid. */
inline std::string normalizedLandmarkId(
    const std::string& landmarkId) {
  const std::string t = lower(trim(landmarkId));
  if (t.size() != 36) return "";
  for (size_t i = 0; i < t.size(); ++i) {
    const bool dash =
        i == 8 || i == 13 || i == 18 || i == 23;
    if (dash) {
      if (t[i] != '-') return "";
    } else if (!std::isxdigit(
                   static_cast<unsigned char>(t[i]))) {
      return "";
    }
  }
  if (t == kZeroUuid) return "";
  return t;
}
inline bool isValidLandmarkId(
    const std::string& landmarkId) {
  return !normalizedLandmarkId(landmarkId).empty();
}

/* ---- D-C714-2/3/4: the store ---- */
/* Persisted model: storage key -> ordered pinned
 * IDs, exactly Apple's UserDefaults shape. The
 * Qt mount backs this with QSettings; the policy
 * owns every decision about what lands in it. */
using PersistedStore =
    std::map<std::string, std::vector<std::string>>;

struct LandmarkRef {
  std::string id;
  std::string name;
};

class Store {
 public:
  /* Bind to a grid and load its ordered pins,
   * tolerantly: invalid, zero, and duplicate
   * persisted entries are dropped, first
   * occurrence keeps its slot (Apple load). */
  void bindGrid(const std::string& gridKey,
                const PersistedStore& persisted) {
    activeGridKey_ = normalizedGridKey(gridKey);
    bound_ = true;
    pinned_.clear();
    const auto it =
        persisted.find(storageKey(activeGridKey_));
    if (it != persisted.end()) {
      std::set<std::string> seen;
      for (const std::string& raw : it->second) {
        const std::string id =
            normalizedLandmarkId(raw);
        if (id.empty() || seen.count(id)) continue;
        if (static_cast<int>(pinned_.size()) >=
            kMaxPinned)
          break;
        seen.insert(id);
        pinned_.push_back(id);
      }
    }
    ++binds_;
  }
  /* Logout: in-memory state clears, persisted
   * per-grid favorites survive (Apple unbind). */
  void unbindGrid() {
    bound_ = false;
    activeGridKey_.clear();
    pinned_.clear();
    ++unbinds_;
  }
  /* Delete one grid's persisted favorites; if it
   * is the bound grid the bar empties too. */
  void clearGridData(const std::string& gridKey,
                     PersistedStore& persisted) {
    const std::string key = normalizedGridKey(gridKey);
    persisted.erase(storageKey(key));
    if (bound_ && activeGridKey_ == key)
      pinned_.clear();
    ++clears_;
  }

  bool bound() const { return bound_; }
  const std::string& activeGridKey() const {
    return activeGridKey_;
  }
  const std::vector<std::string>& pinned() const {
    return pinned_;
  }
  bool isPinned(const std::string& landmarkId) const {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    if (id.empty()) return false;
    return std::find(pinned_.begin(), pinned_.end(),
                     id) != pinned_.end();
  }

  /* Pin to the end of the bar. Idempotent:
   * re-pinning keeps order and does not persist
   * again. Refused (and counted) while unbound,
   * for invalid IDs, and at the cap. */
  bool pin(const std::string& landmarkId,
           PersistedStore& persisted) {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    if (!bound_ || id.empty() ||
        static_cast<int>(pinned_.size()) >=
            kMaxPinned) {
      ++refused_;
      return false;
    }
    if (isPinned(id)) return true;
    pinned_.push_back(id);
    persist(persisted);
    ++pins_;
    return true;
  }
  bool unpin(const std::string& landmarkId,
             PersistedStore& persisted) {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    if (!bound_ || id.empty()) {
      ++refused_;
      return false;
    }
    const size_t before = pinned_.size();
    pinned_.erase(
        std::remove(pinned_.begin(), pinned_.end(), id),
        pinned_.end());
    if (pinned_.size() == before) return false;
    persist(persisted);
    ++unpins_;
    return true;
  }
  /* Returns the new pinned state. */
  bool togglePin(const std::string& landmarkId,
                 PersistedStore& persisted) {
    if (isPinned(landmarkId)) {
      unpin(landmarkId, persisted);
      return false;
    }
    pin(landmarkId, persisted);
    return isPinned(landmarkId);
  }

  /* ---- D-C714-3: order ---- */
  bool move(const std::string& landmarkId,
            int targetIndex,
            PersistedStore& persisted) {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    const auto it =
        std::find(pinned_.begin(), pinned_.end(), id);
    if (!bound_ || id.empty() || it == pinned_.end()) {
      ++refused_;
      return false;
    }
    const int current =
        static_cast<int>(it - pinned_.begin());
    const int clamped =
        std::max(0, std::min(targetIndex,
                             static_cast<int>(
                                 pinned_.size()) -
                                 1));
    if (current == clamped) return false;
    pinned_.erase(it);
    pinned_.insert(pinned_.begin() + clamped, id);
    persist(persisted);
    ++moves_;
    return true;
  }
  /* Alt+Up / Alt+Left in the drawer. */
  bool moveEarlier(const std::string& landmarkId,
                   PersistedStore& persisted) {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    const auto it =
        std::find(pinned_.begin(), pinned_.end(), id);
    if (it == pinned_.end() || it == pinned_.begin())
      return false;
    return move(id,
                static_cast<int>(it - pinned_.begin()) -
                    1,
                persisted);
  }
  /* Alt+Down / Alt+Right in the drawer. */
  bool moveLater(const std::string& landmarkId,
                 PersistedStore& persisted) {
    const std::string id =
        normalizedLandmarkId(landmarkId);
    const auto it =
        std::find(pinned_.begin(), pinned_.end(), id);
    if (it == pinned_.end() ||
        it + 1 == pinned_.end())
      return false;
    return move(id,
                static_cast<int>(it - pinned_.begin()) +
                    1,
                persisted);
  }
  /* Multi-offset reorder with SwiftUI IndexSet
   * move semantics (Apple reorder): sources are
   * filtered to valid indices, destination is
   * clamped, and items removed before the
   * destination shift the insert point. A
   * reorder that changes nothing persists
   * nothing. Qt drag-and-drop feeds this. */
  bool reorder(const std::vector<int>& sourceOffsets,
               int destination,
               PersistedStore& persisted) {
    if (!bound_) {
      ++refused_;
      return false;
    }
    std::vector<int> valid;
    for (int i : sourceOffsets)
      if (i >= 0 &&
          i < static_cast<int>(pinned_.size()) &&
          std::find(valid.begin(), valid.end(), i) ==
              valid.end())
        valid.push_back(i);
    if (valid.empty()) return false;
    std::sort(valid.begin(), valid.end());
    std::vector<std::string> moving;
    for (int i : valid) moving.push_back(pinned_[i]);
    const int clampedDest = std::max(
        0, std::min(destination,
                    static_cast<int>(pinned_.size())));
    int removedBefore = 0;
    for (int i : valid)
      if (i < clampedDest) ++removedBefore;
    std::vector<std::string> updated = pinned_;
    for (auto rit = valid.rbegin();
         rit != valid.rend(); ++rit)
      updated.erase(updated.begin() + *rit);
    const int insertAt = std::max(
        0, std::min(clampedDest - removedBefore,
                    static_cast<int>(updated.size())));
    updated.insert(updated.begin() + insertAt,
                   moving.begin(), moving.end());
    if (updated == pinned_) return false;
    pinned_ = updated;
    persist(persisted);
    ++moves_;
    return true;
  }
  /* Drop pins whose landmark no longer exists.
   * Case-insensitive; persists only on change. */
  bool pruneOrphans(
      const std::vector<std::string>& validIds,
      PersistedStore& persisted) {
    if (!bound_) {
      ++refused_;
      return false;
    }
    std::set<std::string> valid;
    for (const std::string& raw : validIds) {
      const std::string id = normalizedLandmarkId(raw);
      if (!id.empty()) valid.insert(id);
    }
    std::vector<std::string> kept;
    for (const std::string& id : pinned_)
      if (valid.count(id)) kept.push_back(id);
    if (kept == pinned_) return false;
    pruned_ += static_cast<long long>(pinned_.size() -
                                      kept.size());
    pinned_ = kept;
    persist(persisted);
    return true;
  }
  /* Resolve available landmarks in pinned order;
   * stale pins are omitted, and when the feed
   * repeats an ID the first occurrence wins
   * (Apple orderedPinnedLandmarks). */
  std::vector<LandmarkRef> orderedPinned(
      const std::vector<LandmarkRef>& landmarks)
      const {
    std::vector<LandmarkRef> out;
    if (pinned_.empty() || landmarks.empty())
      return out;
    std::map<std::string, LandmarkRef> byId;
    for (const LandmarkRef& lm : landmarks) {
      const std::string id = normalizedLandmarkId(lm.id);
      if (!id.empty() && !byId.count(id))
        byId[id] = lm;
    }
    for (const std::string& id : pinned_) {
      const auto it = byId.find(id);
      if (it != byId.end()) out.push_back(it->second);
    }
    return out;
  }

  /* ---- D-C714-4: consumer ---- */
  long long binds() const { return binds_; }
  long long unbinds() const { return unbinds_; }
  long long clears() const { return clears_; }
  long long pins() const { return pins_; }
  long long unpins() const { return unpins_; }
  long long moves() const { return moves_; }
  long long pruned() const { return pruned_; }
  long long refused() const { return refused_; }
  long long persists() const { return persists_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " bound=" + (bound_ ? "1" : "0") +
           " pinned=" +
           std::to_string(pinned_.size()) +
           " persists=" + std::to_string(persists_);
  }
  void teardown() {
    bound_ = false;
    activeGridKey_.clear();
    pinned_.clear();
    binds_ = unbinds_ = clears_ = 0;
    pins_ = unpins_ = moves_ = 0;
    pruned_ = refused_ = persists_ = 0;
    tornDown_ = true;
  }

 private:
  void persist(PersistedStore& persisted) {
    if (!bound_) return;
    persisted[storageKey(activeGridKey_)] = pinned_;
    ++persists_;
  }
  bool bound_ = false;
  std::string activeGridKey_;
  std::vector<std::string> pinned_;
  long long binds_ = 0, unbinds_ = 0, clears_ = 0;
  long long pins_ = 0, unpins_ = 0, moves_ = 0;
  long long pruned_ = 0, refused_ = 0, persists_ = 0;
  bool tornDown_ = false;
};

inline bool landmarkFavoritesOk714() {
  // Apple LandmarkFavoritesStoreTests vectors:
  // pin/unpin per grid, reorder/move, ordered
  // resolution ignoring stale IDs, prune/unbind/
  // clear.
  const std::string a =
      "11111111-1111-1111-1111-111111111111";
  const std::string b =
      "22222222-2222-2222-2222-222222222222";
  const std::string c =
      "cccccccc-cccc-cccc-cccc-cccccccccccc";
  PersistedStore persisted;
  Store s;
  if (s.pin(a, persisted)) return false;  // unbound
  s.bindGrid("agni", persisted);
  if (!s.pin("11111111-1111-1111-1111-111111111111",
             persisted))
    return false;
  s.pin(b, persisted);
  s.pin(a, persisted);  // duplicate: no reorder
  if (s.pinned() != std::vector<std::string>({a, b}))
    return false;
  s.bindGrid("opensim.local", persisted);
  if (!s.pinned().empty() || s.isPinned(a))
    return false;
  Store reloaded;
  reloaded.bindGrid("agni", persisted);
  if (reloaded.pinned() !=
      std::vector<std::string>({a, b}))
    return false;
  if (reloaded.togglePin(a, persisted)) return false;
  if (reloaded.pinned() !=
      std::vector<std::string>({b}))
    return false;
  Store r;
  PersistedStore p2;
  r.bindGrid("agni", p2);
  r.pin(a, p2);
  r.pin(b, p2);
  r.pin(c, p2);
  r.moveEarlier(c, p2);
  if (r.pinned() != std::vector<std::string>({a, c, b}))
    return false;
  r.moveLater(a, p2);
  if (r.pinned() != std::vector<std::string>({c, a, b}))
    return false;
  r.move(b, 0, p2);
  if (r.pinned() != std::vector<std::string>({b, c, a}))
    return false;
  r.reorder({0}, 3, p2);
  if (r.pinned() != std::vector<std::string>({c, a, b}))
    return false;
  const auto resolved = r.orderedPinned(
      {{a, "Alpha"}, {b, "Beta"}});
  if (resolved.size() != 2 ||
      resolved[0].name != "Alpha" ||
      resolved[1].name != "Beta")
    return false;
  r.pruneOrphans({a, b}, p2);
  if (r.pinned() != std::vector<std::string>({a, b}))
    return false;
  r.unbindGrid();
  r.bindGrid("agni", p2);
  if (r.pinned() != std::vector<std::string>({a, b}))
    return false;
  r.clearGridData("agni", p2);
  return r.pinned().empty() &&
         normalizedGridKey("  ") == "default" &&
         normalizedLandmarkId(kZeroUuid).empty();
}

}  // namespace linkpoint::landmarkfavorites
