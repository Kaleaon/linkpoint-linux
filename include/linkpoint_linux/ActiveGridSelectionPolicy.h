/* ActiveGridSelectionPolicy.h -- mirror cycle 715
 * (Linux). Newest Android 91aba3f4..66458bda is
 * 20 commits / 24 files (exact via PAT compare);
 * the newest genuine user-facing contract is
 * 413e312b "Centralize active grid selection and
 * cache switching in ViewerHost" (PR #1572):
 * every login-screen / saved-account / SLURL /
 * backup-restore grid change now routes through
 * selectActiveGrid(), which persists the selected
 * key, resolves the EFFECTIVE grid (an active
 * local world session wins, then a retained
 * Linden session while active/reconnecting, then
 * the persisted selection), refreshes the active
 * grid + label + grid-scoped preferences, and
 * switches disk/in-memory/WebView/sound caches
 * under a mutex -- so changing the picker while
 * connected never yanks the live session's cache
 * namespace, and disconnect/logout/leave-world
 * re-syncs to the persisted selection. PC
 * 7150e879..f4878ce1 (localization/Collada/
 * audio/JRE) and Apple 3948d0a1..28aa26da
 * (51 commits) queue behind it. Linux had no
 * selectActiveGrid/retainedGrid/activeGridCache
 * at all (grep-verified): grid choice was a
 * login-dialog field with no cache-isolation
 * contract.
 *
 * Linux translation (Qt6 desktop, mouse+
 * keyboard, resizable multi-window, AT-SPI,
 * freedesktop): the grid picker is a combo box
 * in the login dialog and Preferences; every
 * route (picker, saved account, SLURL, settings
 * restore/reset/rollback) calls the one
 * coordinator here, never QSettings directly.
 * The effective grid's label is the window-title
 * / status-bar text and its AT-SPI name; cache
 * roots live under the XDG cache home keyed by
 * the sanitized cache key, WebEngine profile
 * likewise. The async cache switch is modelled
 * as a generation-stamped pending switch the Qt
 * mount completes on its worker; a stale
 * completion is dropped, never applied.
 * Qt6/moc mount + base .so grid feed pending
 * U-66 -- contract only, not claimed; no
 * protocol behaviour invented (grid directory
 * and login itself are owned elsewhere).
 *
 * Defects not copied: Android persists any
 * string as the selected key and silently falls
 * back at resolve time; Linux refuses blank or
 * unregistered keys at select time (counted),
 * leaving the persisted selection untouched.
 * Android's async cache switch relies on mutex
 * FIFO order alone; Linux stamps generations so
 * an out-of-order completion cannot resurrect a
 * superseded namespace.
 *
 * D-C715-1 resolution (world > retained-Linden
 *          > persisted selection > default;
 *          key normalization, cache key),
 * D-C715-2 centralized select (persist +
 *          in-memory sync + scoped-prefs reload
 *          + until-relog clear rule; blank/
 *          unknown refused),
 * D-C715-3 cache switch (generation-stamped
 *          pending switch, stale dropped,
 *          world never updates Linden session,
 *          disconnect/logout/leave re-sync),
 * D-C715-4 consumer (counters, status,
 *          teardown).
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace linkpoint::activegrid {

inline constexpr int kCycle = 715;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "active_grid_selection_status";
inline constexpr const char* kStatusKey =
    "shell.login.active_grid_selection_status";
inline constexpr const char* kDefaultGridKey = "agni";
inline constexpr int kMaxRegisteredGrids = 256;

enum class Kind { Linden, World };

struct Grid {
  std::string key;
  std::string label;
  Kind kind = Kind::Linden;
};

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(
                      static_cast<unsigned char>(s[b])))
    ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(
                      s[e - 1])))
    --e;
  return s.substr(b, e - b);
}
inline std::string lower(const std::string& s) {
  std::string out = s;
  for (char& c : out)
    c = static_cast<char>(
        std::tolower(static_cast<unsigned char>(c)));
  return out;
}
/* Grid keys are identifiers (host-ish); trim +
 * lowercase, anything outside [a-z0-9._-] is
 * invalid rather than silently rewritten, so two
 * distinct keys can never collide in a cache
 * namespace. Empty is invalid here -- the
 * default is a resolution fallback, not a key. */
inline std::string normalizedKey(const std::string& key) {
  const std::string t = lower(trim(key));
  if (t.empty()) return "";
  for (char c : t) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '.' ||
                    c == '_' || c == '-';
    if (!ok) return "";
  }
  return t;
}
/* Cache namespace for a grid: the normalized key
 * itself (already path-safe by construction). */
inline std::string cacheKeyFor(const Grid& grid) {
  return normalizedKey(grid.key);
}

struct SyncResult {
  Grid effective;
  std::string cacheKey;
  bool reloadScopedPrefs = false;
  bool clearUntilRelogSnoozes = false;
  bool cacheSwitchPending = false;
  long long generation = 0;
};

class Coordinator {
 public:
  /* Register a known grid (built-in or custom).
   * Blank/invalid keys and overflow are refused. */
  bool registerGrid(const Grid& grid) {
    const std::string key = normalizedKey(grid.key);
    if (key.empty() || tornDown_) return false;
    if (grids_.count(key) == 0 &&
        static_cast<int>(grids_.size()) >=
            kMaxRegisteredGrids)
      return false;
    Grid g = grid;
    g.key = key;
    if (trim(g.label).empty()) g.label = key;
    grids_[key] = g;
    return true;
  }
  bool known(const std::string& key) const {
    return grids_.count(normalizedKey(key)) != 0;
  }
  size_t registered() const { return grids_.size(); }

  /* ---- session state feeds ---- */
  void setRetainedGrid(const std::string& key,
                       bool lindenActiveOrReconnecting) {
    retainedKey_ = normalizedKey(key);
    lindenActive_ = lindenActiveOrReconnecting &&
                    !retainedKey_.empty() &&
                    known(retainedKey_);
  }
  void enterWorld(const std::string& key) {
    const std::string k = normalizedKey(key);
    if (!known(k) || grids_.at(k).kind != Kind::World)
      return;
    worldKey_ = k;
    worldActive_ = true;
    retainedKey_.clear();
    lindenActive_ = false;
    persistedKey_ = k;
    syncInMemory(false);
  }
  SyncResult leaveWorld() {
    worldActive_ = false;
    worldKey_.clear();
    return syncInMemory(false);
  }
  /* Disconnect (not auto-reconnecting) and logout
   * both re-sync: the retained pin drops and the
   * persisted selection takes over. */
  SyncResult onSessionEnded() {
    retainedKey_.clear();
    lindenActive_ = false;
    return syncInMemory(false);
  }

  /* ---- D-C715-1: resolution ---- */
  Grid effectiveGrid() const {
    if (worldActive_ && known(worldKey_))
      return grids_.at(worldKey_);
    if (lindenActive_ && known(retainedKey_))
      return grids_.at(retainedKey_);
    if (known(persistedKey_))
      return grids_.at(persistedKey_);
    if (known(kDefaultGridKey))
      return grids_.at(kDefaultGridKey);
    return Grid{kDefaultGridKey, kDefaultGridKey,
                Kind::Linden};
  }
  const std::string& persistedKey() const {
    return persistedKey_;
  }
  const std::string& activeCacheKey() const {
    return activeCacheKey_;
  }
  const std::string& displayLabel() const {
    return displayLabel_;
  }

  /* ---- D-C715-2: centralized select ---- */
  /* The ONLY route a picker / saved account /
   * SLURL / restore may take. Blank or
   * unregistered keys are refused and counted;
   * the persisted selection is left untouched. */
  bool selectActiveGrid(const std::string& key,
                        bool clearUntilRelog = false,
                        SyncResult* out = nullptr) {
    const std::string k = normalizedKey(key);
    if (tornDown_ || k.empty() || !known(k)) {
      ++refused_;
      return false;
    }
    persistedKey_ = k;
    ++selects_;
    SyncResult r = syncInMemory(clearUntilRelog);
    if (out) *out = r;
    return true;
  }
  /* Re-sync without changing the selection
   * (restore/reset/rollback, disconnect). */
  SyncResult syncSelection(bool clearUntilRelog = false) {
    return syncInMemory(clearUntilRelog);
  }

  /* ---- D-C715-3: cache switch completion ---- */
  /* The Qt mount runs the pending switch on a
   * worker and reports back with its generation.
   * Returns true iff the namespace changed. */
  bool completeCacheSwitch(long long generation) {
    if (generation != pendingGeneration_ ||
        pendingCacheKey_.empty()) {
      ++staleSwitches_;
      return false;
    }
    const bool changed =
        pendingCacheKey_ != activeCacheKey_;
    activeCacheKey_ = pendingCacheKey_;
    lastSwitchUpdatedLinden_ =
        pendingKind_ != Kind::World;
    pendingCacheKey_.clear();
    if (changed) ++cacheSwitches_;
    return changed;
  }
  bool cacheSwitchPending() const {
    return !pendingCacheKey_.empty();
  }
  long long pendingGeneration() const {
    return pendingGeneration_;
  }
  bool lastSwitchUpdatedLindenSession() const {
    return lastSwitchUpdatedLinden_;
  }

  /* ---- D-C715-4: consumer ---- */
  long long selects() const { return selects_; }
  long long refused() const { return refused_; }
  long long syncs() const { return syncs_; }
  long long cacheSwitches() const {
    return cacheSwitches_;
  }
  long long staleSwitches() const {
    return staleSwitches_;
  }
  long long scopedReloads() const {
    return scopedReloads_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " effective=" + effectiveGrid().key +
           " persisted=" + persistedKey_ +
           " cache=" + activeCacheKey_ +
           " selects=" + std::to_string(selects_) +
           " refused=" + std::to_string(refused_) +
           " switches=" +
           std::to_string(cacheSwitches_);
  }
  void teardown() {
    grids_.clear();
    persistedKey_.clear();
    retainedKey_.clear();
    worldKey_.clear();
    activeCacheKey_.clear();
    pendingCacheKey_.clear();
    displayLabel_.clear();
    worldActive_ = lindenActive_ = false;
    selects_ = refused_ = syncs_ = 0;
    cacheSwitches_ = staleSwitches_ = 0;
    scopedReloads_ = 0;
    tornDown_ = true;
  }

 private:
  SyncResult syncInMemory(bool clearUntilRelog) {
    ++syncs_;
    SyncResult r;
    r.effective = effectiveGrid();
    r.cacheKey = cacheKeyFor(r.effective);
    displayLabel_ = r.effective.label;
    r.reloadScopedPrefs = true;
    ++scopedReloads_;
    /* Android rule: until-relog snoozes clear when
     * asked OR when the effective cache namespace
     * is actually changing. */
    r.clearUntilRelogSnoozes =
        clearUntilRelog ||
        r.cacheKey != activeCacheKey_;
    pendingCacheKey_ = r.cacheKey;
    pendingKind_ = r.effective.kind;
    pendingGeneration_ = ++generation_;
    r.cacheSwitchPending = true;
    r.generation = pendingGeneration_;
    return r;
  }

  std::map<std::string, Grid> grids_;
  std::string persistedKey_ = kDefaultGridKey;
  std::string retainedKey_;
  std::string worldKey_;
  std::string activeCacheKey_;
  std::string pendingCacheKey_;
  std::string displayLabel_;
  Kind pendingKind_ = Kind::Linden;
  bool worldActive_ = false;
  bool lindenActive_ = false;
  bool lastSwitchUpdatedLinden_ = false;
  bool tornDown_ = false;
  long long generation_ = 0;
  long long pendingGeneration_ = 0;
  long long selects_ = 0, refused_ = 0, syncs_ = 0;
  long long cacheSwitches_ = 0, staleSwitches_ = 0;
  long long scopedReloads_ = 0;
};

inline Coordinator seededCoordinator() {
  Coordinator c;
  c.registerGrid({"agni", "Second Life", Kind::Linden});
  c.registerGrid({"osgrid", "OSgrid", Kind::Linden});
  c.registerGrid({"kitely", "Kitely", Kind::Linden});
  c.registerGrid(
      {"local-world", "Local World", Kind::World});
  return c;
}

inline bool activeGridSelectionOk715() {
  Coordinator c = seededCoordinator();
  SyncResult r;
  if (!c.selectActiveGrid("osgrid", false, &r))
    return false;
  if (r.effective.key != "osgrid" ||
      !r.clearUntilRelogSnoozes)
    return false;
  if (!c.completeCacheSwitch(r.generation))
    return false;
  if (c.activeCacheKey() != "osgrid") return false;
  /* Connected to OSgrid; picker moves to Kitely:
   * persisted changes, effective/cache stay. */
  c.setRetainedGrid("osgrid", true);
  if (!c.selectActiveGrid("kitely", false, &r))
    return false;
  if (c.persistedKey() != "kitely" ||
      r.effective.key != "osgrid" ||
      r.clearUntilRelogSnoozes)
    return false;
  c.completeCacheSwitch(r.generation);
  if (c.activeCacheKey() != "osgrid") return false;
  /* Logout re-syncs to the persisted selection. */
  r = c.onSessionEnded();
  if (r.effective.key != "kitely" ||
      !r.clearUntilRelogSnoozes)
    return false;
  if (!c.completeCacheSwitch(r.generation))
    return false;
  if (c.activeCacheKey() != "kitely") return false;
  /* World wins over everything until left. */
  c.enterWorld("local-world");
  if (c.effectiveGrid().key != "local-world")
    return false;
  c.completeCacheSwitch(c.pendingGeneration());
  if (c.lastSwitchUpdatedLindenSession()) return false;
  r = c.leaveWorld();
  return r.effective.key == "local-world" &&
         !c.selectActiveGrid("nope") &&
         !c.selectActiveGrid("  ");
}

}  // namespace linkpoint::activegrid
