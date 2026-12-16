/* EmptyLostAndFoundPolicy — mirror cycle 681 (Linux).
 *
 * Origin: Linkpoint-Android 19c87d5a..ba6ec021 (68 commits /
 * 184 files) + Apple 514dde99..dc303ceb (14/109), exact via
 * PAT compare. Genuine bounded delta mirrored here:
 * Android 61cf359f "Add Empty Lost and Found to inventory
 * toolbar and action sheet" (lostAndFoundFolderId FT16,
 * InventoryActionLogic caps/tab context, confirm dialog,
 * purgeInventoryFolderAsync). Rest of both bursts stays
 * queued (inventory creator/UUID search, haptics, offline
 * hub, L$ ledger, Apple spatial audio/write verbs/Revyl...).
 *
 * Linux gap was real: CofTrashGuards (c579) knows
 * canEmptyTrash only; Lost And Found was bulk-delete
 * protected with no way to empty it, and no FT16 identity
 * resolution excluding Library folders.
 *
 * D-C681-1 identity + caps: lostAndFoundId = first folder
 *          typeDefault 16 that is NOT a Library folder;
 *          root iff non-library and (type 16 or id matches
 *          resolved id). Subfolders, Trash, custom and
 *          Library type-16 folders never qualify. Root
 *          stays protected (no rename/move/trash/permanent
 *          delete, bulk-delete protected) yet may create
 *          subfolders and empty itself with confirm.
 * D-C681-2 tab context: toolbar Empty action iff direct
 *          personal folder view (All tab, not global
 *          search, not recent) on the root; search keeps
 *          root identity but hides the action, recent and
 *          Library contexts expose neither.
 * D-C681-3 execution guard: non-root/library rejected
 *          before the connected check, purge seam never
 *          invoked; unconfirmed request only opens the
 *          confirm dialog; purge uses the Lost And Found
 *          folder's own id, never Trash's; stale dispatch
 *          re-resolves identity before purging.
 * D-C681-4 consumer: toolbar/action-sheet/dialog
 *          projection, counters, status line, teardown.
 *
 * Qt parameters: inventory panel QToolBar action
 * (inventory_empty_lost_and_found) + context-menu entry,
 * destructive QMessageBox confirm, keyboard-first
 * (Tab/Menu key/Esc cancels), AT-SPI label "Empty Lost
 * and Found". Desktop mouse+keyboard, multi-window; no
 * touch targets. Qt-free header; Qt6/moc + base .so
 * purge feed U-66 pending, labelled. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::emptylostfound {

inline constexpr int kCycle = 681;
inline constexpr int kDecisions = 4;
inline constexpr int kFtTrash = 14;
inline constexpr int kFtLostAndFound = 16;
inline const char* kToolbarObjectName =
    "inventory_empty_lost_and_found";
inline const char* kDialogObjectName =
    "inventory_empty_lost_and_found_dialog";
inline const char* kStatusKey =
    "shell.inventory.empty_lost_and_found_status";
inline const char* kTitleKey =
    "shell.inventory.empty_lost_and_found";
inline const char* kConfirmKey =
    "shell.inventory.empty_lost_and_found_confirm";

/* ---- D-C681-1: identity + caps ---- */
struct Folder {
  std::string id;
  std::string parentId;
  int typeDefault = -1;
  bool isLibrary = false;
  bool isProtected = false;
};

/* Android verbatim: first FT16 folder outside Library. */
inline std::string lostAndFoundFolderId(
    const std::vector<Folder>& folders) {
  for (const auto& f : folders)
    if (f.typeDefault == kFtLostAndFound && !f.isLibrary)
      return f.id;
  return "";
}
inline std::string trashFolderId(
    const std::vector<Folder>& folders) {
  for (const auto& f : folders)
    if (f.typeDefault == kFtTrash && !f.isLibrary)
      return f.id;
  return "";
}
inline bool isLostAndFoundRoot(
    const Folder& f, const std::string& resolvedId) {
  return !f.isLibrary &&
         (f.typeDefault == kFtLostAndFound ||
          (!resolvedId.empty() && f.id == resolvedId));
}
inline bool isTrashRoot(const Folder& f,
                        const std::string& resolvedId) {
  return !f.isLibrary &&
         (f.typeDefault == kFtTrash ||
          (!resolvedId.empty() && f.id == resolvedId));
}

struct Caps {
  bool isProtectedSystemFolder = false;
  bool isTrashRootFolder = false;
  bool isLostAndFoundRootFolder = false;
  bool canCreateSubfolder = false;
  bool canRename = false;
  bool canMove = false;
  bool canMoveToTrash = false;
  bool canDeletePermanentlyWithConfirm = false;
  bool canEmptyTrashWithConfirm = false;
  bool canEmptyLostAndFoundWithConfirm = false;
  bool protectedForBulkDelete = false;
};

inline Caps capabilitiesFor(
    const Folder& f, const std::vector<Folder>& folders,
    bool inTrashSubtree, bool inCurrentOutfitSubtree) {
  Caps c;
  if (f.isLibrary) {
    c.isProtectedSystemFolder = true;
    c.protectedForBulkDelete = true;
    return c;
  }
  const bool trashRoot = isTrashRoot(f, trashFolderId(folders));
  const bool lostRoot =
      isLostAndFoundRoot(f, lostAndFoundFolderId(folders));
  c.isProtectedSystemFolder = f.isProtected || lostRoot;
  c.isTrashRootFolder = trashRoot;
  c.isLostAndFoundRootFolder = lostRoot;
  c.canCreateSubfolder =
      !inTrashSubtree && !trashRoot && !inCurrentOutfitSubtree;
  c.canRename = !c.isProtectedSystemFolder &&
                !inCurrentOutfitSubtree;
  c.canMove = c.canRename;
  c.canMoveToTrash = !c.isProtectedSystemFolder &&
                     !inCurrentOutfitSubtree && !inTrashSubtree &&
                     !trashRoot &&
                     !trashFolderId(folders).empty();
  c.canDeletePermanentlyWithConfirm =
      !c.isProtectedSystemFolder && !inCurrentOutfitSubtree &&
      (inTrashSubtree || trashFolderId(folders).empty());
  c.canEmptyTrashWithConfirm = trashRoot;
  c.canEmptyLostAndFoundWithConfirm = lostRoot;
  c.protectedForBulkDelete =
      c.isProtectedSystemFolder || trashRoot || lostRoot;
  return c;
}

/* ---- D-C681-2: tab context ---- */
enum class Tab { All, Recent, Library };
struct TabContext {
  bool isLostAndFoundRoot = false;
  bool isTrashRoot = false;
  bool canEmptyLostAndFound = false;
  bool canEmptyTrash = false;
  bool canCreateInFolder = false;
};
inline TabContext resolveTabContext(
    Tab tab, const Folder& actionFolder,
    const std::vector<Folder>& folders, bool globalSearch,
    bool recentView, bool inTrashSubtree,
    bool inCurrentOutfitSubtree) {
  TabContext t;
  const bool libraryContext =
      tab == Tab::Library || actionFolder.isLibrary;
  const bool recentContext = tab == Tab::Recent || recentView;
  const bool direct = tab == Tab::All && !globalSearch &&
                      !recentView && !actionFolder.id.empty();
  if (!libraryContext && !recentContext) {
    t.isLostAndFoundRoot = isLostAndFoundRoot(
        actionFolder, lostAndFoundFolderId(folders));
    t.isTrashRoot =
        isTrashRoot(actionFolder, trashFolderId(folders));
  }
  t.canEmptyLostAndFound =
      !libraryContext && direct && t.isLostAndFoundRoot;
  t.canEmptyTrash = !libraryContext && direct && t.isTrashRoot;
  t.canCreateInFolder = !libraryContext && direct &&
                        !inTrashSubtree &&
                        !inCurrentOutfitSubtree;
  return t;
}

/* ---- D-C681-3: execution guard ---- */
enum class Outcome {
  Purged, RejectedNotRoot, NeedsConfirm, NotConnected,
  RefusedStale
};
inline const char* outcomeKey(Outcome o) {
  switch (o) {
    case Outcome::Purged: return "purged";
    case Outcome::RejectedNotRoot: return "rejected_not_root";
    case Outcome::NeedsConfirm: return "needs_confirm";
    case Outcome::NotConnected: return "not_connected";
    case Outcome::RefusedStale: return "refused_stale";
  }
  return "refused_stale";
}
struct Plan {
  Outcome outcome = Outcome::RefusedStale;
  bool invokePurge = false;   /* purge seam may run */
  bool openConfirm = false;
  std::string purgeFolderId;  /* L&F id only, never Trash */
  bool isError = true;
  std::string statusText;
};
/* Order: identity rejection first (even disconnected),
 * then confirm gate, then connected, then purge by id. */
inline Plan planEmpty(const Folder& f,
                      const std::vector<Folder>& folders,
                      bool confirmed, bool connected,
                      const std::string& okText,
                      const std::string& failText) {
  Plan p;
  if (!isLostAndFoundRoot(f, lostAndFoundFolderId(folders))) {
    p.outcome = Outcome::RejectedNotRoot;
    p.statusText = failText;
    return p;
  }
  if (f.id.empty()) {
    p.outcome = Outcome::RefusedStale;
    p.statusText = failText;
    return p;
  }
  if (!confirmed) {
    p.outcome = Outcome::NeedsConfirm;
    p.openConfirm = true;
    p.isError = false;
    p.statusText = kTitleKey;
    return p;
  }
  if (!connected) {
    p.outcome = Outcome::NotConnected;
    p.statusText = "Not connected";
    return p;
  }
  p.outcome = Outcome::Purged;
  p.invokePurge = true;
  p.purgeFolderId = f.id;
  p.isError = false;
  p.statusText = okText;
  return p;
}
/* Stale re-check: folder resolved as root must still be
 * the personal FT16 root at dispatch time. */
inline bool dispatchStillValid(
    const std::string& resolvedId,
    const std::vector<Folder>& current) {
  return !resolvedId.empty() &&
         lostAndFoundFolderId(current) == resolvedId;
}

/* ---- D-C681-4: consumer ---- */
struct Projection {
  bool toolbarVisible = false;
  bool menuEntryVisible = false;
  bool dialogVisible = false;
  bool confirmDestructive = true;
};
inline Projection project(const TabContext& t, const Caps& c,
                          bool confirmOpen) {
  Projection pr;
  pr.toolbarVisible = t.canEmptyLostAndFound;
  pr.menuEntryVisible = c.canEmptyLostAndFoundWithConfirm;
  pr.dialogVisible = confirmOpen && pr.menuEntryVisible;
  return pr;
}
struct Consumer {
  std::uint64_t contexts = 0, emptyable = 0, confirms = 0,
                purges = 0, rejected = 0;
  bool tornDown = false;
  TabContext context(Tab tab, const Folder& f,
                     const std::vector<Folder>& folders,
                     bool search, bool recent) {
    auto t = resolveTabContext(tab, f, folders, search,
                               recent, false, false);
    if (!tornDown) {
      contexts++;
      if (t.canEmptyLostAndFound) emptyable++;
    }
    return t;
  }
  Plan empty(const Folder& f,
             const std::vector<Folder>& folders,
             bool confirmed, bool connected,
             const std::string& ok, const std::string& fail) {
    if (tornDown) { Plan p; p.statusText = fail; return p; }
    auto p = planEmpty(f, folders, confirmed, connected,
                       ok, fail);
    if (p.openConfirm) confirms++;
    if (p.invokePurge) purges++;
    if (p.outcome == Outcome::RejectedNotRoot) rejected++;
    return p;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) +
           " contexts=" + std::to_string(contexts) +
           " emptyable=" + std::to_string(emptyable) +
           " confirms=" + std::to_string(confirms) +
           " purged=" + std::to_string(purges) +
           " rejected=" + std::to_string(rejected);
  }
  void teardown() { tornDown = true; }
};

inline bool emptyLostFoundOk681() {
  std::vector<Folder> fs = {
      {"root", "", 8, false, true},
      {"trash", "root", kFtTrash, false, true},
      {"lost", "root", kFtLostAndFound, false, true},
      {"liblost", "lib", kFtLostAndFound, true, true}};
  auto caps = capabilitiesFor(fs[2], fs, false, false);
  auto lib = capabilitiesFor(fs[3], fs, false, false);
  auto ctx = resolveTabContext(Tab::All, fs[2], fs, false,
                               false, false, false);
  auto ask = planEmpty(fs[2], fs, false, true, "Done", "No");
  auto go = planEmpty(fs[2], fs, true, true, "Done", "No");
  auto rej = planEmpty(fs[3], fs, true, false, "Done", "No");
  return lostAndFoundFolderId(fs) == "lost" &&
         caps.canEmptyLostAndFoundWithConfirm &&
         !caps.canEmptyTrashWithConfirm &&
         !lib.canEmptyLostAndFoundWithConfirm &&
         ctx.canEmptyLostAndFound && ask.openConfirm &&
         !ask.invokePurge && go.invokePurge &&
         go.purgeFolderId == "lost" && !rej.invokePurge;
}

}  // namespace linkpoint::emptylostfound
