/* WearableSaveSnapshotPolicy.h -- mirror cycle 696 (Linux).
 * Target: newest Android 59cccf90..30631c3d (71 commits,
 * mostly merge/compile-fix churn), genuine slice 06d55518
 * "Fix wearable slot switch during save corrupting drafts"
 * (OutfitsAppearanceScreen AppearanceEditorTab): slot chips
 * and stacked layer chips disable while savingWearable or
 * appearance sync is active; save-in-place and save-as-copy
 * snapshot slot/itemId/displayName/params.copyOf() at click
 * time and every async completion (session call,
 * onWearableSaved, layer selection, status text) uses the
 * snapshot, never the live selection. Linux had the c531
 * shape-editor state but no switch-lock / save-snapshot
 * policy, so a mid-save slot switch could mark the wrong
 * slot's draft saved.
 *
 * Linux translation (Qt6 desktop, keyboard/mouse, resizable
 * multi-window, XDG): slot selector = QTabBar, stacked
 * layers = QListWidget, both setEnabled(false) during save
 * or sync (greyed, keyboard focus retained on the dock, not
 * stolen); Ctrl+S save-in-place, Ctrl+Shift+S save-as-copy,
 * Esc closes the copy dialog only when not saving; status
 * via AT-SPI polite live region. Qt6/moc + base .so feed
 * pending U-66 -- contract only, not claimed.
 *
 * D-C696-1 switch lock (slot + layer, saving or sync),
 * D-C696-2 save-in-place snapshot at click,
 * D-C696-3 save-as-copy snapshot + chosen-name rule,
 * D-C696-4 completion routing + consumer counters/teardown.
 * Defects not copied: Android shares the wearable object by
 * reference into the async call (only params are copied) --
 * here the snapshot owns its params copy and ids/name by
 * value; Android has no re-entrancy guard inside the click
 * handler beyond button enablement -- begin* refuses while
 * a save is already pending; the copy default name is built
 * from the snapshot display name, not the live one.
 */
#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::wearsave {

inline constexpr int kCycle = 696;
inline constexpr int kDecisions = 4;
inline constexpr const char* kDockObjectName =
    "wearable_save_dock";
inline constexpr const char* kLabelKey =
    "appearance.save.title";
inline constexpr const char* kStatusKey =
    "shell.appearance.wearable_save_status";
inline constexpr const char* kSaveShortcut = "Ctrl+S";
inline constexpr const char* kCopyShortcut = "Ctrl+Shift+S";

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

/* D-C696-1: Android `enabled = !savingWearable &&
 * !isSyncActive` on both slot chips and layer chips. */
inline bool switchEnabled(bool saving, bool syncActive) {
  return !saving && !syncActive;
}

/* D-C696-3 name rule: trimmed draft, blank falls back to
 * "<displayName> (Copy)" from the snapshot name. */
inline std::string chosenCopyName(const std::string& draft,
                                  const std::string& display) {
  std::string t = trim(draft);
  return t.empty() ? display + " (Copy)" : t;
}

struct Snapshot {
  int slot = 0;
  std::string itemId;
  std::string displayName;
  std::vector<std::uint8_t> params; /* owned copy */
  std::string chosenName;           /* copy saves only */
  bool copy = false;
  std::uint64_t generation = 0;
};

struct Completion {
  bool routed = false;
  bool saved = false;
  int slot = -1;
  std::string itemId;
  std::string newItemId;
  bool draftMarked = false;
  bool layerUpdated = false;
  std::string status;
};

class Editor {
 public:
  /* Live editor state (host-fed). */
  void setLive(int slot, std::string itemId,
               std::string displayName,
               std::vector<std::uint8_t> params) {
    selectedSlot_ = slot;
    wornItemId_ = std::move(itemId);
    displayName_ = std::move(displayName);
    params_ = std::move(params);
  }
  void setSyncActive(bool active) { syncActive_ = active; }
  void mutateLiveParams(std::vector<std::uint8_t> p) {
    params_ = std::move(p);
  }
  void renameLive(std::string name) {
    displayName_ = std::move(name);
  }

  bool saving() const { return saving_; }
  bool syncActive() const { return syncActive_; }
  int selectedSlot() const { return selectedSlot_; }
  bool slotChipsEnabled() const {
    return switchEnabled(saving_, syncActive_);
  }
  bool layerChipsEnabled() const {
    return switchEnabled(saving_, syncActive_);
  }
  std::string selectedLayer(int slot) const {
    auto it = selectedLayer_.find(slot);
    return it == selectedLayer_.end() ? "" : it->second;
  }
  const std::optional<Snapshot>& pending() const {
    return pending_;
  }

  /* D-C696-1: refused switches never move the selection. */
  bool selectSlot(int slot) {
    if (!slotChipsEnabled()) { refusedSwitches_++; return false; }
    selectedSlot_ = slot;
    return true;
  }
  bool selectLayer(int slot, std::string itemId) {
    if (!layerChipsEnabled()) { refusedSwitches_++; return false; }
    selectedLayer_[slot] = std::move(itemId);
    return true;
  }

  /* D-C696-2: snapshot slot/item/name/params at click;
   * re-entrant or sync-active begins are refused. */
  std::optional<Snapshot> beginSaveInPlace() {
    if (saving_ || syncActive_ || wornItemId_.empty()) {
      refusedBegins_++;
      return std::nullopt;
    }
    Snapshot s;
    s.slot = selectedSlot_;
    s.itemId = wornItemId_;
    s.displayName = displayName_;
    s.params = params_; /* copyOf() */
    s.copy = false;
    s.generation = ++generation_;
    pending_ = s;
    saving_ = true;
    savesStarted_++;
    return s;
  }

  /* D-C696-3: same snapshot discipline for save-as-copy. */
  std::optional<Snapshot> beginSaveAsCopy(
      const std::string& draftName) {
    if (saving_ || syncActive_ || wornItemId_.empty()) {
      refusedBegins_++;
      return std::nullopt;
    }
    Snapshot s;
    s.slot = selectedSlot_;
    s.itemId = wornItemId_;
    s.displayName = displayName_;
    s.params = params_;
    s.chosenName = chosenCopyName(draftName, displayName_);
    s.copy = true;
    s.generation = ++generation_;
    pending_ = s;
    saving_ = true;
    copiesStarted_++;
    return s;
  }

  /* D-C696-4: completion routes by snapshot even if the
   * live selection moved programmatically past the lock.
   * Failure marks no draft and updates no layer. The lock
   * always releases. */
  Completion complete(bool saved, std::string newName = "",
                      std::string newItemId = "",
                      std::string error = "") {
    Completion c;
    if (!pending_) return c;
    Snapshot s = *pending_;
    pending_.reset();
    saving_ = false;
    completions_++;
    c.routed = true;
    c.saved = saved;
    c.slot = s.slot;
    c.itemId = s.itemId;
    if (!saved) {
      failures_++;
      c.status = error.empty() ? "Could not save wearable"
                               : error;
      lastStatus_ = c.status;
      return c;
    }
    c.draftMarked = true;
    draftMarks_++;
    if (s.copy) {
      c.newItemId = newItemId;
      if (!newItemId.empty()) {
        selectedLayer_[s.slot] = newItemId;
        c.layerUpdated = true;
      }
      c.status = "Saved and wearing \"" +
                 (newName.empty() ? s.chosenName : newName) +
                 "\"";
    } else {
      c.status = "Saved " + s.displayName;
    }
    lastStatus_ = c.status;
    return c;
  }

  int savesStarted() const { return savesStarted_; }
  int copiesStarted() const { return copiesStarted_; }
  int refusedSwitches() const { return refusedSwitches_; }
  int refusedBegins() const { return refusedBegins_; }
  int completions() const { return completions_; }
  int failures() const { return failures_; }
  int draftMarks() const { return draftMarks_; }
  std::string status() const {
    return std::string(kStatusKey) + ": " + lastStatus_;
  }
  void teardown() {
    pending_.reset();
    saving_ = false;
    syncActive_ = false;
    savesStarted_ = copiesStarted_ = refusedSwitches_ = 0;
    refusedBegins_ = completions_ = failures_ = 0;
    draftMarks_ = 0;
    lastStatus_.clear();
  }

 private:
  bool saving_ = false;
  bool syncActive_ = false;
  int selectedSlot_ = 0;
  std::string wornItemId_;
  std::string displayName_;
  std::vector<std::uint8_t> params_;
  std::map<int, std::string> selectedLayer_;
  std::optional<Snapshot> pending_;
  std::uint64_t generation_ = 0;
  int savesStarted_ = 0, copiesStarted_ = 0;
  int refusedSwitches_ = 0, refusedBegins_ = 0;
  int completions_ = 0, failures_ = 0, draftMarks_ = 0;
  std::string lastStatus_;
};

inline bool wearableSaveOk696() {
  Editor e;
  e.setLive(0, "item-shape", "Test Shape", {1, 2, 3});
  auto s = e.beginSaveInPlace();
  if (!s || s->slot != 0) return false;
  if (e.selectSlot(1)) return false; /* locked */
  e.mutateLiveParams({9, 9, 9});
  if (e.pending()->params != std::vector<std::uint8_t>{1, 2, 3})
    return false;
  auto c = e.complete(true);
  return c.draftMarked && c.slot == 0 &&
         c.status == "Saved Test Shape" && e.slotChipsEnabled();
}

}  // namespace linkpoint::wearsave
