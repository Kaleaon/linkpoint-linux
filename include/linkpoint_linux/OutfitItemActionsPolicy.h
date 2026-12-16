/* OutfitItemActionsPolicy — mirror cycle 678 (Linux).
 *
 * Origin: Linkpoint-Android 400e4663..9319d16e (75 commits /
 * 176 files, exact via PAT compare), genuine user-facing
 * delta aaa7cce2 "Add inline per-item actions and overflow
 * menu to expanded outfits" (InventoryActionLogic
 * resolveSavedOutfitItemActions + SavedOutfitContentsList,
 * shared by OutfitsAppearanceScreen and OutfitLookbookSheet).
 * The rest of that burst (calendar reminders, cellular data
 * saver, mesh/animesh size-cull exemption, PBR terrain, ...)
 * stays queued for later cycles; Find Original (#1086) too.
 *
 * Linux gap was real: OutfitActions.h owns whole-outfit
 * wear/take-off results, but no per-item state inside an
 * expanded saved outfit existed — no primary Add/Wear/
 * Take Off/Detach toggle, no overflow menu, no mandatory
 * body-part guard on the row.
 *
 * D-C678-1  resolve(): Android semantics verbatim.
 * D-C678-2  row projection: primary button + worn badge +
 *           overflow entries, mutations gate.
 * D-C678-3  contents list: link-folder filter, loading /
 *           empty / rows states, shared by both surfaces.
 * D-C678-4  consumer: single-flight dispatch through the
 *           existing outfit seams; remove uses the link's
 *           own id, never the resolved target.
 *
 * Qt parameters: expanded outfit = QTreeWidget/QListWidget
 * child rows in the outfits panel (object names below),
 * primary = QPushButton, overflow = QToolButton + QMenu,
 * keyboard-first (Tab to primary, Menu key / Shift+F10
 * opens overflow, Esc closes), AT-SPI action labels
 * "<action> <item>", mandatory rows announce the required
 * body-part state. Qt-free header; Qt6/moc + base .so
 * inventory feed are U-66 pending, labelled. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::outfititem {

inline constexpr int kCycle = 678;
inline constexpr int kDecisions = 4;
inline constexpr int kPrimaryActionCount = 5;
inline constexpr int kOverflowEntryMax = 4;
inline constexpr int kAssetBodyPart = 13;
inline constexpr int kAssetLink = 24; /* c680 */
inline constexpr int kAssetLinkFolder = 25;
inline constexpr int kMinTargetPx = 36; /* Linux desktop */
inline const char* kListObjectName = "outfit_contents_list";
inline const char* kPrimaryObjectName = "outfit_item_primary";
inline const char* kOverflowObjectName = "outfit_item_overflow";
inline const char* kWornBadgeObjectName = "outfit_item_worn_badge";
inline const char* kStatusKey = "shell.outfits.item_status";

/* ---- D-C678-1: per-item action resolution ---- */
enum class PrimaryAction { Add, Wear, TakeOff, Detach, None };

inline const char* primaryActionKey(PrimaryAction a) {
  switch (a) {
    case PrimaryAction::Add: return "add";
    case PrimaryAction::Wear: return "wear";
    case PrimaryAction::TakeOff: return "take_off";
    case PrimaryAction::Detach: return "detach";
    case PrimaryAction::None: return "none";
  }
  return "none";
}

/* Pre-resolved inputs: the base .so / inventory feed owns
 * AT_LINK resolution, findWornWearable and isItemAttached;
 * this policy owns only the decision table Android added. */
struct ItemInputs {
  std::string linkId;          /* outfit link entry's own id */
  std::string resolvedTargetId;
  std::string resolvedName;    /* may be blank */
  std::string itemName;
  std::string typeLabel;
  bool isWearable = false;     /* incl. worn-wearable match */
  bool attachableObject = false;
  bool wornWearableFound = false;
  bool itemAttached = false;
  std::optional<bool> wearableMandatory;    /* WearableType */
  std::optional<bool> wearableLayering;     /* allowsMultiple */
  int effectiveAssetType = -1;
  int entryAssetType = kAssetLink; /* c680: outfit entry type */
};

struct ItemActionState {
  std::string resolvedName;
  std::string typeLabel;
  bool isWorn = false;
  bool isAttachment = false;
  bool isWearable = false;
  bool isMandatoryBodyPart = false;
  bool supportsLayering = false;
  PrimaryAction primaryAction = PrimaryAction::None;
  bool canAdd = false;
  bool canWearReplace = false;
  bool canTakeOffOrDetach = false;
  bool canRemoveFromOutfit = true;
  bool hasOverflowActions() const { /* c680 Android verbatim */
    return canAdd || canWearReplace || isWorn ||
           canRemoveFromOutfit;
  }
};

inline bool isBlank(const std::string& s) {
  for (char c : s) if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
    return false;
  return true;
}

inline ItemActionState resolve(const ItemInputs& in) {
  ItemActionState s;
  s.resolvedName = isBlank(in.resolvedName) ? in.itemName
                                            : in.resolvedName;
  s.typeLabel = in.typeLabel;
  s.isWearable = in.isWearable || in.wornWearableFound;
  s.isAttachment = !s.isWearable && in.attachableObject;
  s.isWorn = s.isWearable ? in.wornWearableFound
             : s.isAttachment ? in.itemAttached : false;
  s.isMandatoryBodyPart =
      (in.wearableMandatory && *in.wearableMandatory) ||
      (s.isWearable && !in.wearableMandatory &&
       in.effectiveAssetType == kAssetBodyPart);
  s.supportsLayering =
      s.isAttachment ? true
      : s.isWearable
          ? (in.wearableLayering
                 ? *in.wearableLayering
                 : in.effectiveAssetType != kAssetBodyPart)
          : false;
  s.canTakeOffOrDetach = s.isWorn && !s.isMandatoryBodyPart &&
                         (s.isWearable || s.isAttachment);
  s.canAdd = (s.isWearable || s.isAttachment) && s.supportsLayering;
  s.canWearReplace = (s.isWearable || s.isAttachment) &&
                     (!s.isWorn || s.supportsLayering);
  s.primaryAction =
      (!s.isWearable && !s.isAttachment) ? PrimaryAction::None
      : (s.isWorn && s.isAttachment) ? PrimaryAction::Detach
      : s.isWorn ? PrimaryAction::TakeOff
      : s.supportsLayering ? PrimaryAction::Add
                           : PrimaryAction::Wear;
  s.canRemoveFromOutfit = in.entryAssetType == kAssetLink;
  return s;
}

/* ---- D-C678-2: row projection ---- */
inline bool mutationsEnabled(bool connected, bool outfitSwapBusy) {
  return connected && !outfitSwapBusy;
}

struct RowProjection {
  bool wornBadgeVisible = false;
  bool primaryVisible = false;
  bool primaryEnabled = false;
  bool primaryActive = false;
  bool mandatoryStateAnnounced = false;
  bool overflowVisible = false; /* c680 */
  bool overflowEnabled = false;
};

inline RowProjection projectRow(const ItemActionState& s,
                                bool mutations) {
  RowProjection r;
  r.wornBadgeVisible = s.isWorn;
  r.primaryVisible = s.primaryAction != PrimaryAction::None;
  const bool unequip = s.primaryAction == PrimaryAction::TakeOff ||
                       s.primaryAction == PrimaryAction::Detach;
  r.primaryEnabled = mutations &&
                     (!unequip || s.canTakeOffOrDetach);
  r.primaryActive = s.primaryAction == PrimaryAction::Wear ||
                    s.primaryAction == PrimaryAction::Detach ||
                    (s.primaryAction == PrimaryAction::TakeOff &&
                     s.canTakeOffOrDetach);
  r.mandatoryStateAnnounced =
      s.primaryAction == PrimaryAction::TakeOff &&
      s.isMandatoryBodyPart;
  r.overflowVisible = s.hasOverflowActions();
  r.overflowEnabled = r.overflowVisible && mutations;
  return r;
}

enum class OverflowEntry { Add, WearReplace, Unequip, Remove };
struct OverflowItem {
  OverflowEntry entry;
  bool enabled = false;
  bool destructive = false;
  bool replaceLabel = false; /* Wear (Replace) vs Wear */
  bool detachLabel = false;  /* Detach vs Take Off */
};

/* Android order: Add, Wear/Wear(Replace), Take Off/Detach
 * (only while worn), Remove from outfit (ASSET_LINK only, c680). */
inline std::vector<OverflowItem> overflowMenu(
    const ItemActionState& s, bool mutations) {
  std::vector<OverflowItem> out;
  if (s.canAdd)
    out.push_back({OverflowEntry::Add, mutations, false, false,
                   false});
  if (s.canWearReplace)
    out.push_back({OverflowEntry::WearReplace, mutations, false,
                   s.supportsLayering, false});
  if (s.isWorn)
    out.push_back({OverflowEntry::Unequip,
                   mutations && s.canTakeOffOrDetach, false,
                   false, s.isAttachment});
  if (s.canRemoveFromOutfit)
    out.push_back({OverflowEntry::Remove, mutations, true,
                   false, false});
  return out;
}

/* ---- D-C678-3: contents list states ---- */
enum class ContentsState { Loading, Empty, Rows };
struct ContentEntry {
  std::string linkId;
  int assetType = -1;
};
/* Link folders are structure, not outfit contents. */
inline std::vector<ContentEntry> visibleContents(
    const std::vector<ContentEntry>& entries) {
  std::vector<ContentEntry> out;
  for (const auto& e : entries)
    if (e.assetType != kAssetLinkFolder) out.push_back(e);
  return out;
}
inline ContentsState contentsState(bool loading,
                                   std::size_t visibleCount) {
  if (loading) return ContentsState::Loading;
  return visibleCount == 0 ? ContentsState::Empty
                           : ContentsState::Rows;
}

/* ---- D-C678-4: consumer dispatch ---- */
enum class Dispatch { WearAdd, WearReplace, Unequip, Remove,
                      Refused };
struct DispatchPlan {
  Dispatch dispatch = Dispatch::Refused;
  std::string targetId;   /* remove: link id, never target */
  bool replace = false;
};

/* Single-flight is the caller's seam; this plan refuses
 * while mutations are gated or the action is unavailable,
 * so a stale row can never dispatch past the swap busy /
 * disconnect gate. */
inline DispatchPlan planDispatch(const ItemInputs& in,
                                 const ItemActionState& s,
                                 OverflowEntry entry,
                                 bool mutations) {
  if (!mutations) return {};
  switch (entry) {
    case OverflowEntry::Add:
      if (!s.canAdd) return {};
      return {Dispatch::WearAdd, in.linkId, false};
    case OverflowEntry::WearReplace:
      if (!s.canWearReplace) return {};
      return {Dispatch::WearReplace, in.linkId, true};
    case OverflowEntry::Unequip:
      if (!s.canTakeOffOrDetach) return {};
      return {Dispatch::Unequip, in.linkId, false};
    case OverflowEntry::Remove:
      if (!s.canRemoveFromOutfit ||
          in.entryAssetType != kAssetLink) return {};
      return {Dispatch::Remove, in.linkId, false};
  }
  return {};
}
inline DispatchPlan planPrimary(const ItemInputs& in,
                                const ItemActionState& s,
                                bool mutations) {
  if (!mutations) return {};
  switch (s.primaryAction) {
    case PrimaryAction::Add:
      return planDispatch(in, s, OverflowEntry::Add, mutations);
    case PrimaryAction::Wear:
      return planDispatch(in, s, OverflowEntry::WearReplace,
                          mutations);
    case PrimaryAction::TakeOff:
    case PrimaryAction::Detach:
      return planDispatch(in, s, OverflowEntry::Unequip,
                          mutations);
    case PrimaryAction::None:
      return {};
  }
  return {};
}

/* Outcome banner text: detail wins when non-blank, else
 * the Android fallback ("Wearing X" / "Added X" /
 * "Detached X" / "Took off X"). */
inline std::string outcomeText(const std::string& detail,
                               Dispatch d,
                               const std::string& itemName) {
  if (!isBlank(detail)) return detail;
  switch (d) {
    case Dispatch::WearReplace: return "Wearing " + itemName;
    case Dispatch::WearAdd: return "Added " + itemName;
    case Dispatch::Unequip: return "Took off " + itemName;
    case Dispatch::Remove:
      return "Removed " + itemName + " from outfit";
    case Dispatch::Refused: return "";
  }
  return "";
}
inline std::string unequipOutcomeText(const std::string& detail,
                                      bool isAttachment,
                                      const std::string& name) {
  if (!isBlank(detail)) return detail;
  return (isAttachment ? "Detached " : "Took off ") + name;
}

inline bool outfitItemOk678() {
  ItemInputs shirt; shirt.linkId = "l1"; shirt.itemName = "Shirt";
  shirt.isWearable = true; shirt.wearableLayering = true;
  auto a = resolve(shirt);
  ItemInputs body; body.linkId = "l2"; body.itemName = "Shape";
  body.isWearable = true; body.wornWearableFound = true;
  body.effectiveAssetType = kAssetBodyPart;
  auto b = resolve(body);
  ItemInputs hud; hud.linkId = "l3"; hud.itemName = "HUD";
  hud.attachableObject = true; hud.itemAttached = true;
  auto c = resolve(hud);
  return a.primaryAction == PrimaryAction::Add && a.canAdd &&
         b.isMandatoryBodyPart && !b.canTakeOffOrDetach &&
         c.primaryAction == PrimaryAction::Detach &&
         overflowMenu(c, true).size() == 4 &&
         planDispatch(hud, c, OverflowEntry::Remove, true)
                 .targetId == "l3" &&
         !mutationsEnabled(true, true) &&
         contentsState(false, 0) == ContentsState::Empty;
}

}  // namespace linkpoint::outfititem
