/* Mirror cycle 562: Android PR #508 "Consolidate inventory
 * sheet actions and ViewerSession give paths". Qt-free exact
 * contract, Linux desktop (C++ + Qt6, Filament/Vulkan).
 * Android origin: merge e00c5c5b5cd744d1fb92a841f964a781e8c071d5,
 * head 30318f5f112a59fbe44f0ed680b73592e9b7945f, base
 * 4d6b86a5ef6d717b5b34014e34e2fb1596a3f75e, 21 files +163/-122,
 * read exact via PAT gh.py pulls/508 + files?per_page=100,
 * GH_LIMIT=1000000, uppercase. Net diff is the consolidation
 * tail (properties/share-sheet surfaces already landed on
 * Android earlier); only the net delta is mirrored here.
 * Credits c499 RecentGive (Give flow, picker order, no-copy
 * confirm -- its session=item-id offer is SUPERSEDED below),
 * c473 InventoryTabs (share guards, owner-mask bits), c547
 * multi-select, c493 typed results. Qt6 wiring + base linux
 * .so U-66 pending, contract-only labelled. Camera-bookmark
 * and Linux #549 (c557) still owed separately.
 *
 * D-C562-1: ONE canonical give path. shareInventoryItem(
 * itemId, recipientId, recipientName="") is the sole sender;
 * giveInventoryItem(item, toAgentId) is a thin delegate to it
 * (item.id, toAgentId); giveInventory(item, toResidentId,
 * recipientName) is REMOVED -- no third path, no notice-and-
 * return-false variant. Linux: one InventoryGiveService::
 * share() in the session layer; QMenu/context/sheet actions
 * all route through it, typed result (c493), never a second
 * ImprovedInstantMessage construction site.
 * D-C562-2: guard order + unified messages exact (delegate
 * now surfaces the share messages, not its old ones):
 * connected -> recipient non-null/non-self -> item resolved
 * -> !isLink "Inventory links cannot be shared directly."
 * -> canOwnerTransfer "This item is not transferable."
 * -> !inTrash "Move this item out of Trash before sharing
 * it." -> circuit present else IllegalState "Not connected
 * to a simulator." Circuit is captured BEFORE the offer is
 * built (no circuit!! / login!! force-unwrap). Linux: same
 * order, status-bar + AT-SPI polite announcement of the
 * reason, action disabled with reason tooltip where the
 * guard is statically knowable (c499), never silent.
 * D-C562-3: fresh transaction UUID per offer. Offer session
 * id = UUID.randomUUID(), never the item id (old
 * giveInventoryItem reused item.id -- removed), never
 * NULL_UUID, distinct across offers; tests locate offers by
 * dialog + bucket objectId, not by session id. Linux:
 * QUuid::createUuid() injected for testability; a generated
 * id equal to item/recipient/null is rejected and
 * regenerated (bounded), defect not copied.
 * D-C562-4: offer fields exact. ImprovedInstantMessage,
 * dialog INVENTORY_OFFERED, toId=recipient, text=item name,
 * sessionIdForIm=fresh txn UUID, binaryBucket=
 * encodeInventoryOfferBucket(assetType, itemId) (c473),
 * fromName = login.fullName ?: selfName ?: "" (fallback
 * chain, empty last resort, no crash on missing login).
 * share returns the txn UUID to the caller.
 * D-C562-5: no-copy local removal, owner mask. After send,
 * iff !canOwnerCopy (owner PERM_COPY 0x8000 absent -- NOT
 * the old canCopy check) the item is removed from the index
 * and every folder list immediately; copyable items stay.
 * Linux: removal only after a successful send (send failure
 * keeps the item -- hardening), model rows removed via
 * beginRemoveRows, pending-offer marking per c499 so a
 * declined offer is recoverable by refetch, announced once.
 * D-C562-6: attach-picker tag ownership. InfoScreens (the
 * inventory sheet) must NOT contain attach_picker_mode_add
 * or attach_picker_mode_wear (inline attach chips removed);
 * AttachmentPointPickerDialog solely owns attach_picker_
 * mode_add (+ attach_picker_mode_replace). Sheet retains
 * inventory_sheet_attach_slot, inventory_sheet_add_
 * attachment, inventory_sheet_wear_attachment, and the
 * attachInventoryItemResult(item, attachmentPt=0, add=true)
 * call. Linux: objectName uniqueness is a registry rule --
 * one owner per objectName across QDialog/QMenu surfaces,
 * asserted in harness; picker QDialog owns mode names.
 * D-C562-7: localized copied-UUID notice. New string
 * inventory_properties_copied_uuid = "Copied %1$s to
 * clipboard." (en + ar/de/es/fr/ja/ko/pt-rBR/zh-rCN);
 * sheet formats template.replace("%s", label) instead of
 * hardcoded "Copied $label to clipboard." Linux: tr() with
 * %1 placeholder, QClipboard::setText, notice in status bar
 * + AT-SPI polite live region, label is the UUID kind
 * (Creator/Item/Asset), never the UUID value in the notice.
 * D-C562-8: not mirrored / defects not copied. Unrelated
 * churn excluded: PrefsKeyRegistry reorder (bounce_light_
 * level/adaptive_exposure), ShellChromePrimitives composed
 * refactor, test-only changes. Defects: (a) delegate
 * discards the returned txn UUID (.let {}) -- Linux returns
 * it for offer tracking; (b) recipientName parameter unused
 * by share -- Linux uses it only for the confirmation/
 * notice label, never on the wire; (c) no-copy removal
 * before accept/decline (c499 pending-offer rule stands);
 * (d) no collision check on random txn UUID (D-C562-3);
 * (e) template %s replace would also rewrite a label
 * containing %s -- Linux uses positional %1 substitution.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::giveconsolidation {

inline constexpr int kPr = 508;
inline constexpr int kCycle = 562;
inline constexpr int kFiles = 21;
inline constexpr int kAdditions = 163;
inline constexpr int kDeletions = 122;
inline constexpr int kCommits = 11;
inline constexpr int kDialogInventoryOffered = 4;
inline constexpr std::uint32_t kPermCopy = 0x8000u;
inline constexpr std::uint32_t kPermTransfer = 0x2000u;
inline constexpr const char* kCopiedUuidKey =
    "inventory_properties_copied_uuid";
inline constexpr const char* kCopiedUuidEn =
    "Copied %1$s to clipboard.";
inline constexpr int kCopiedUuidLocales = 9; /* en + 8 */

/* D-C562-1: entry points after consolidation. */
enum class Entry { ShareCanonical, GiveDelegate, GiveRemoved };
inline Entry route(Entry e) {
  return e == Entry::GiveRemoved ? Entry::GiveRemoved
                                 : Entry::ShareCanonical;
}
inline bool sendsDirectly(Entry e) {
  return e == Entry::ShareCanonical;
}

/* D-C562-2: guards, in exact evaluation order. */
enum class Guard {
  Ok, NotConnected, BadRecipient, ItemMissing, IsLink,
  NotTransferable, InTrash, NoCircuit
};
struct GiveInput {
  bool connected = true;
  bool recipientNull = false;
  bool recipientSelf = false;
  bool itemFound = true;
  bool isLink = false;
  std::uint32_t ownerMask = kPermCopy | kPermTransfer;
  bool inTrash = false;
  bool circuitPresent = true;
};
inline bool canOwnerCopy(std::uint32_t m) {
  return (m & kPermCopy) != 0;
}
inline bool canOwnerTransfer(std::uint32_t m) {
  return (m & kPermTransfer) != 0;
}
inline Guard check(const GiveInput& in) {
  if (!in.connected) return Guard::NotConnected;
  if (in.recipientNull || in.recipientSelf)
    return Guard::BadRecipient;
  if (!in.itemFound) return Guard::ItemMissing;
  if (in.isLink) return Guard::IsLink;
  if (!canOwnerTransfer(in.ownerMask))
    return Guard::NotTransferable;
  if (in.inTrash) return Guard::InTrash;
  if (!in.circuitPresent) return Guard::NoCircuit;
  return Guard::Ok;
}
inline const char* guardMessage(Guard g) {
  switch (g) {
    case Guard::IsLink:
      return "Inventory links cannot be shared directly.";
    case Guard::NotTransferable:
      return "This item is not transferable.";
    case Guard::InTrash:
      return "Move this item out of Trash before sharing it.";
    case Guard::NoCircuit:
      return "Not connected to a simulator.";
    default: return "";
  }
}

/* D-C562-3: transaction UUID validity (string form here;
 * QUuid in the Qt shell). */
inline bool isNullUuid(const std::string& u) {
  return u.empty() ||
      u == "00000000-0000-0000-0000-000000000000";
}
inline bool txnUuidOk(const std::string& txn,
                      const std::string& itemId,
                      const std::string& recipientId) {
  return !isNullUuid(txn) && txn != itemId &&
         txn != recipientId;
}
inline bool distinctTxns(const std::vector<std::string>& v) {
  for (std::size_t i = 0; i < v.size(); ++i)
    for (std::size_t j = i + 1; j < v.size(); ++j)
      if (v[i] == v[j]) return false;
  return true;
}

/* D-C562-4: offer construction. */
struct Offer {
  int dialog = kDialogInventoryOffered;
  std::string toId, text, sessionId, fromName;
  int bucketAssetType = 0;
  std::string bucketObjectId;
};
inline std::string fromName(const std::string& loginFull,
                            const std::string& selfName) {
  if (!loginFull.empty()) return loginFull;
  if (!selfName.empty()) return selfName;
  return "";
}
inline Offer makeOffer(const std::string& itemId,
                       const std::string& itemName,
                       int assetType,
                       const std::string& recipientId,
                       const std::string& txnUuid,
                       const std::string& loginFull,
                       const std::string& selfName) {
  Offer o;
  o.toId = recipientId;
  o.text = itemName;
  o.sessionId = txnUuid;
  o.fromName = fromName(loginFull, selfName);
  o.bucketAssetType = assetType;
  o.bucketObjectId = itemId;
  return o;
}

/* D-C562-5: post-send local state. */
inline bool removeLocallyAfterSend(std::uint32_t ownerMask,
                                   bool sendOk) {
  return sendOk && !canOwnerCopy(ownerMask);
}
inline std::vector<std::string> removeFromAll(
    std::vector<std::vector<std::string>> folders,
    const std::string& itemId, bool& removed) {
  removed = false;
  std::vector<std::string> flat;
  for (auto& f : folders) {
    std::vector<std::string> kept;
    for (auto& id : f) {
      if (id == itemId) removed = true;
      else kept.push_back(id);
    }
    flat.insert(flat.end(), kept.begin(), kept.end());
  }
  return flat;
}

/* D-C562-6: objectName/tag ownership registry. */
enum class Surface { InventorySheet, AttachPicker };
inline bool sheetOwns(const std::string& tag) {
  return tag == "inventory_sheet_attach_slot" ||
         tag == "inventory_sheet_add_attachment" ||
         tag == "inventory_sheet_wear_attachment";
}
inline bool pickerOwns(const std::string& tag) {
  return tag == "attach_picker_mode_add" ||
         tag == "attach_picker_mode_replace";
}
inline bool tagAllowed(Surface s, const std::string& tag) {
  if (s == Surface::InventorySheet)
    return sheetOwns(tag) &&
           tag != "attach_picker_mode_add" &&
           tag != "attach_picker_mode_wear";
  return pickerOwns(tag);
}

/* D-C562-7: localized copied-UUID notice, positional %1. */
inline std::string copiedNotice(const std::string& tmpl,
                                const std::string& label) {
  std::string out = tmpl;
  const std::string ph = "%1$s";
  std::size_t p = out.find(ph);
  if (p != std::string::npos) out.replace(p, ph.size(), label);
  return out;
}

/* Plan gate: all ten consolidation properties hold. */
inline bool planOk(bool onePath, bool guardOrder,
                   bool freshTxn, bool offerFields,
                   bool ownerMaskRemoval, bool tagOwnership,
                   bool localizedNotice, bool delegateReturns,
                   bool noForceUnwrap, bool qtPendingLabelled) {
  return onePath && guardOrder && freshTxn && offerFields &&
         ownerMaskRemoval && tagOwnership && localizedNotice &&
         delegateReturns && noForceUnwrap && qtPendingLabelled;
}

}  // namespace linkpoint::giveconsolidation
