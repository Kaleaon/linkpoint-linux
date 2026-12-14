/* Mirror cycle 579 (Linux): Android PR #609 merge
 * 99cec99f6b63dc2602e3c359fc4e720cc41d3bd1 head
 * 912f1198cd74f08b4e45390f8359dcaa641c91fb (8f +658/-28):
 * Guard Current Outfit (typeDefault 46) and Trash (14)
 * in core and UI inventory flows. Linux prior art:
 * InventoryTabs share caps + FT constants, AisBatchCof
 * COF sync, OutfitActions wear paths -- but no
 * isCurrentOutfitFolder subtree guard, no COF caps, no
 * resolved-target-in-Trash use gate, AT_LINK_FOLDER
 * appended for any base outfit folder. Genuine gap.
 * Qt-free contract, Linux desktop parameters (C++ +
 * Qt6, keyboard-first, context menus + shortcuts,
 * AT-SPI, XDG). Qt6 wiring + base linux .so U-66
 * pending, contract-only, labelled; live wiring owed.
 *
 * D-C579-1 identity: a folder is Current-Outfit-guarded
 * iff it IS the COF root (typeDefault 46 / cofId) or
 * lies in its subtree; an item is guarded iff its
 * parent folder is. Unknown/missing COF guards nothing
 * by subtree (never guess a root). Trash identity is
 * typeDefault 14 / trashId / in-trash-subtree, kept
 * distinct from COF: the two guards never merge.
 * D-C579-2 folder caps: in COF subtree ->
 * canCreateSubfolder/canRename/canMove/canRestore/
 * canMoveToTrash/canDeletePermanently/canShare all
 * false (share descendant scan skipped, not run-and-
 * discarded); canCopy/canCreateLink stay false for
 * folders; canEmptyTrash only on Trash root;
 * Properties stays available. Trash rules unchanged.
 * D-C579-3 item caps: in COF -> create-subfolder/
 * rename/move/copy/create-link/restore/move-to-trash/
 * delete-permanently/share all false, Properties and
 * Take Off/Detach stay available (worn state is
 * managed via outfit actions, never raw mutation).
 * canUseItemActions (Rez/Attach/Wear/Add Layer/Unpack)
 * is false when the item OR its resolved link target
 * is in Trash -- a link outside Trash to a trashed
 * target exposes no use actions; Restore/Delete/
 * Properties remain for trashed items.
 * D-C579-4 bulk + toolbar: bulk-delete protection
 * includes COF-subtree folders (with protected/root/
 * Trash/Lost-and-Found); bulk caps inherit per-target
 * caps (any guarded target disables the bulk action,
 * never silently skips it). Toolbar creation (New
 * Notecard/Upload/New Folder) hidden in COF subtree
 * as in Trash subtree and in global-search/recent
 * views; outfit Replace/Add banner hidden in COF or
 * Trash subtree even with wearables present.
 * D-C579-5 COF sync: syncAddItems drops the base
 * outfit folder when it is cofId or inside COF --
 * no AT_LINK_FOLDER(25) self-reference is created and
 * existing AT_LINK_FOLDER entries are NOT stale-swept
 * on that account; internal COF link sync (wearable/
 * attachment links) proceeds intact. A genuine outfit
 * folder outside COF keeps prior behaviour exactly.
 * D-C579-6 session guards (defence in depth, UI caps
 * are not the only gate): raw mutations targeting COF
 * subtree -- create folder inside, rename/move/copy/
 * trash/delete/share item, create link from item,
 * requireMutableFolder -- reject BEFORE any repository
 * or UDP call, with an error notice + failure result
 * (never silent no-op, never partial apply). Move/
 * copy/link destinations in COF or Trash subtree are
 * ineligible move targets. wearOutfitFolder rejects
 * cofId, COF-subtree, Trash root and Trash-subtree
 * folders up front with distinct reasons.
 * D-C579-7 Linux/Qt6 expression: guarded actions are
 * present-but-disabled in context menu/toolbar (not
 * vanished, so keyboard users can discover why),
 * QAction enabled=false with tooltip + AT-SPI
 * aria-disabled and reason text; Delete/F2/Ctrl+X
 * shortcuts no-op with status-line reason in COF,
 * never fall through to another target; disabled
 * actions are skipped in tab order but reachable via
 * menu; XDG trash (gio) is never conflated with
 * in-world Trash (FT14). ObjectNames pinned below.
 * D-C579-8 defects not copied: guarding only the UI
 * while session calls stay open; hiding actions with
 * no reason; treating a link's own location as its
 * target's; sweeping AT_LINK_FOLDER when base==COF;
 * collapsing COF and Trash into one "protected" flag
 * (Restore/Empty-Trash semantics differ); rejecting
 * Take Off/Detach/Properties along with raw mutation.
 */
#pragma once
#include <cstdint>
#include <string>
namespace linkpoint::coftrash {
inline constexpr int kCycle = 579, kPr = 609, kDecisions = 8;
inline constexpr int kFtTrash = 14, kFtCurrentOutfit = 46;
inline constexpr int kAtLinkFolder = 25, kLinuxMinPx = 36;

inline bool isCurrentOutfitFolder(int typeDefault, bool isCofId,
                                  bool inCofSubtree) {
  return typeDefault == kFtCurrentOutfit || isCofId || inCofSubtree;
}
inline bool isItemInCurrentOutfit(bool parentGuarded) {
  return parentGuarded;
}
inline bool isTrashFolder(int typeDefault, bool isTrashId,
                          bool inTrashSubtree) {
  return typeDefault == kFtTrash || isTrashId || inTrashSubtree;
}

struct FolderCaps {
  bool canCreateSubfolder, canRename, canMove, canCopy, canCreateLink,
      canRestoreFromTrash, canMoveToTrash,
      canDeletePermanentlyWithConfirm, canEmptyTrashWithConfirm,
      canShare, requiresNoCopyTransferConfirm, canViewProperties;
};
inline FolderCaps folderCaps(bool protectedFolder, bool trashRoot,
                             bool inTrash, bool inCof, bool trashExists,
                             bool hasUnshareableDescendant,
                             bool hasNoCopyDescendant) {
  const bool inTrashSubtree = trashRoot || inTrash;
  const bool share = !protectedFolder && !inTrash && !trashRoot && !inCof &&
                     !hasUnshareableDescendant;
  return {!inTrashSubtree && !inCof,
          !protectedFolder && !inCof,
          !protectedFolder && !inCof,
          false,
          false,
          !protectedFolder && !inCof && inTrash,
          !protectedFolder && !inCof && trashExists && !inTrash &&
              !trashRoot,
          !protectedFolder && !inCof && (inTrash || !trashExists),
          trashRoot,
          share,
          share && hasNoCopyDescendant,
          true};
}
/* Descendant share scan runs only when share is possible. */
inline bool shareScanRuns(bool protectedFolder, bool inTrash,
                          bool trashRoot, bool inCof) {
  return !protectedFolder && !inTrash && !trashRoot && !inCof;
}

struct ItemCaps {
  bool canCreateSubfolder, canRename, canMove, canCopy, canCreateLink,
      canRestoreFromTrash, canMoveToTrash,
      canDeletePermanentlyWithConfirm, canShare,
      requiresNoCopyTransferConfirm, canViewProperties,
      canUseItemActions, canTakeOffOrDetach;
};
inline ItemCaps itemCaps(bool inTrash, bool resolvedInTrash, bool inCof,
                         bool isLink, bool canOwnerCopy,
                         bool canOwnerTransfer, bool trashExists,
                         bool parentInTrash) {
  const bool transferable =
      !inCof && !inTrash && !isLink && canOwnerTransfer;
  return {!inCof && (!trashExists || !parentInTrash),
          !inCof,
          !inCof,
          !inCof && !inTrash && !isLink && canOwnerCopy,
          !inCof && !inTrash && !isLink,
          !inCof && inTrash,
          !inCof && trashExists && !inTrash,
          !inCof && (inTrash || !trashExists),
          transferable,
          transferable && !canOwnerCopy,
          true,
          !inTrash && !resolvedInTrash,
          true};
}

inline bool protectedForBulkDelete(bool protectedFolder, bool inCof,
                                   bool isRoot, bool isTrashId,
                                   int typeDefault, bool lostAndFound) {
  return protectedFolder || inCof || isRoot || isTrashId ||
         typeDefault == kFtTrash || lostAndFound;
}
/* Bulk action enabled only if every target allows it. */
inline bool bulkEnabled(int targetCount, int allowedCount) {
  return targetCount > 0 && allowedCount == targetCount;
}
inline bool toolbarCreationVisible(bool globalSearch, bool recentView,
                                   bool inTrashSubtree, bool inCof) {
  return !globalSearch && !recentView && !inTrashSubtree && !inCof;
}
inline bool outfitBannerVisible(int wearableCount, bool inTrashSubtree,
                                bool inCof) {
  return wearableCount > 0 && !inTrashSubtree && !inCof;
}

/* D5: effective base outfit folder (false = dropped). */
inline bool effectiveBaseOutfitFolder(bool hasBase, bool baseIsCofId,
                                      bool baseInCof) {
  return hasBase && !baseIsCofId && !baseInCof;
}
inline bool staleLinkFolderSweep(bool hasBase, bool baseIsCofId,
                                 bool baseInCof) {
  return effectiveBaseOutfitFolder(hasBase, baseIsCofId, baseInCof);
}
inline bool createLinkFolderEntry(bool hasBase, bool baseIsCofId,
                                  bool baseInCof) {
  return effectiveBaseOutfitFolder(hasBase, baseIsCofId, baseInCof);
}

enum class RawAction : int {
  CreateFolderInside = 0, RenameItem, MoveItem, CopyItem, TrashItem,
  DeleteItem, ShareItem, CreateLinkFromItem, RequireMutableFolder,
  RenameFolder, MoveFolder, DeleteFolder, TakeOff, Detach, Properties
};
inline bool rawActionRejected(RawAction a, bool targetInCof) {
  if (!targetInCof) return false;
  return a != RawAction::TakeOff && a != RawAction::Detach &&
         a != RawAction::Properties;
}
inline std::string rawRejectKey(RawAction a) {
  switch (a) {
    case RawAction::CreateFolderInside:
      return "cof_cannot_create_folders_inside";
    case RawAction::RenameItem: return "cof_item_cannot_rename";
    case RawAction::MoveItem: return "cof_item_cannot_move";
    case RawAction::CopyItem: return "cof_item_cannot_copy";
    case RawAction::TrashItem: return "cof_item_cannot_trash";
    case RawAction::DeleteItem: return "cof_item_cannot_delete";
    case RawAction::ShareItem: return "cof_item_cannot_share";
    case RawAction::CreateLinkFromItem:
      return "cof_cannot_link_from_item";
    case RawAction::RequireMutableFolder:
    case RawAction::RenameFolder:
    case RawAction::MoveFolder:
    case RawAction::DeleteFolder:
      return "cof_folder_cannot_mutate";
    default: return "";
  }
}
/* Rejection happens before any repository/UDP call. */
inline bool rejectBeforeWire(RawAction a, bool targetInCof) {
  return rawActionRejected(a, targetInCof);
}
inline bool eligibleMoveTarget(bool destInCof, bool destInTrashSubtree) {
  return !destInCof && !destInTrashSubtree;
}

enum class WearReject : int { None = 0, CurrentOutfit, Trash };
inline WearReject wearOutfitReject(bool isCofId, bool inCof,
                                   int typeDefault, bool inTrash) {
  if (isCofId || inCof || typeDefault == kFtCurrentOutfit)
    return WearReject::CurrentOutfit;
  if (typeDefault == kFtTrash || inTrash) return WearReject::Trash;
  return WearReject::None;
}
inline std::string wearRejectKey(WearReject r) {
  if (r == WearReject::CurrentOutfit)
    return "cof_cannot_wear_as_outfit";
  if (r == WearReject::Trash) return "trash_cannot_wear_as_outfit";
  return "";
}

/* D7 Linux/Qt6 expression. */
inline std::string actionObjectName(const std::string& action) {
  return "inventory_action_" + action;
}
inline bool actionPresentButDisabled(bool guarded) { return guarded; }
inline bool shortcutNoOpsWithReason(bool guarded) { return guarded; }
inline bool disabledInTabOrder(bool guarded) { return !guarded; }
inline bool xdgTrashIsWorldTrash() { return false; }

inline bool defectsNotCopied() {
  return rawActionRejected(RawAction::DeleteItem, true) &&
         !rawActionRejected(RawAction::TakeOff, true) &&
         !createLinkFolderEntry(true, true, false) &&
         !itemCaps(false, true, false, true, true, true, true, false)
              .canUseItemActions &&
         !xdgTrashIsWorldTrash();
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f, bool g,
                   bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::coftrash
