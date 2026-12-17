/* CockpitDragDropPolicy.h -- mirror cycle 703.
 * Target: newest Android 879a2f03..3139bdc7 is three
 * guardrail commits (themed dropdown/shape tokens,
 * themed checkbox/tab-row wrappers, LSL field + Buy
 * chip accessibility labels -- Linux ThemedGuardrails
 * c553 already carries that contract) and Apple
 * 4bbb7848..bd9ba42a is the IM thread switcher strip
 * G-698-1 (Linux BoundedSwitcherOverflowPolicy c698
 * already) plus SwiftFormat fixes. Both duplicate/
 * trivial for Linux, so this leg advances the queued
 * #1252 remainder: cross-pane cockpit drag-and-drop
 * (Android PR #1252; iOS CockpitDragDropPolicy
 * @bd9ba42a semantics read via PAT API). Linux had
 * no drag-drop policy (grep-verified); c702 landed
 * the stylus half.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): QDrag with a typed
 * QMimeData payload between inventory, world viewport
 * and chat panes, docked or detached windows of the
 * same session. A drag never moves the inventory
 * item (Qt Copy/Link proposed actions only, never
 * Move), Escape cancels, and every drop verb has a
 * keyboard/menu equivalent so AT-SPI and keyboard
 * users are never drag-only. External drags (files,
 * text/uri-list from other apps) are refused, never
 * guessed into an inventory action. Qt6/moc drag
 * mount + base .so inventory feed pending U-66 --
 * contract only, not claimed.
 *
 * D-C703-1 drag source enablement + typed payload
 *          (co-visible panes only, no multi-select,
 *          not busy, valid id/name, drag threshold,
 *          mime type, never-Move proposed action),
 * D-C703-2 world drop routing (object rez, texture
 *          apply only to modifiable prim, wearable
 *          wear; RLVa blocks each verb; landmark/
 *          other rejected),
 * D-C703-3 chat drop routing + pending session
 *          (landmark inserts link, transferable +
 *          copyable confirms share, no-copy/RLVa/no
 *          active thread rejected; pending cleared
 *          on disconnect/logout/account switch),
 * D-C703-4 consumer counters/status/teardown +
 *          keyboard alternative plan.
 * Defects not copied: a blank/whitespace name or
 * empty id never starts a drag (origin guard kept);
 * Linux additionally refuses external mime payloads
 * and Move proposed actions, which the touch origin
 * had no analogue for.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::cockpitdrag {

inline constexpr int kCycle = 703;
inline constexpr int kDecisions = 4;
inline constexpr int kDragThresholdPx = 4;
inline constexpr const char* kMimeType =
    "application/x-linkpoint-inventory-item";
inline constexpr const char* kStatusObjectName =
    "cockpit_drag_drop_status";
inline constexpr const char* kStatusKey =
    "shell.cockpit.drag_drop_status";

enum class AssetKind { Object, Texture, Wearable,
                       Landmark, Other };
enum class WorldAction { Rez, ApplyTexture, Wear,
                         Rejected };
enum class ChatAction { InsertLandmarkLink,
                        ConfirmShare, Rejected };
enum class ProposedAction { Copy, Link, Move, Ignore };

struct Payload {
  std::string itemId;
  AssetKind kind = AssetKind::Other;
  std::string name;
  bool external = false;  // drag from another app
  bool valid() const {
    if (external || itemId.empty()) return false;
    for (char c : name)
      if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
        return true;
    return false;
  }
};

struct Restrictions {
  bool rezBlocked = false;
  bool editBlocked = false;
  bool addOutfitBlocked = false;
  bool addAttachBlocked = false;
  bool shareBlocked = false;
};

/* D-C703-1: co-visible panes (docked split or a
 * detached window of the same session), outside
 * multi-select, no inventory operation busy. */
inline bool dragEnabled(bool panesCoVisible,
                        bool multiSelect, bool busy) {
  return panesCoVisible && !multiSelect && !busy;
}
inline bool dragThresholdMet(int dxPx, int dyPx) {
  int ax = dxPx < 0 ? -dxPx : dxPx;
  int ay = dyPx < 0 ? -dyPx : dyPx;
  return ax + ay >= kDragThresholdPx;
}
/* Inventory items are never consumed by a drop:
 * rez/wear/share copy, landmark links. Move and
 * external payloads are refused outright. */
inline ProposedAction proposedAction(const Payload& p,
                                     bool toChat) {
  if (!p.valid()) return ProposedAction::Ignore;
  if (toChat && p.kind == AssetKind::Landmark)
    return ProposedAction::Link;
  return ProposedAction::Copy;
}
inline bool proposedActionAccepted(ProposedAction a) {
  return a == ProposedAction::Copy ||
         a == ProposedAction::Link;
}
inline const char* kindKey(AssetKind k) {
  switch (k) {
    case AssetKind::Object: return "drag.kind.object";
    case AssetKind::Texture: return "drag.kind.texture";
    case AssetKind::Wearable: return "drag.kind.wearable";
    case AssetKind::Landmark: return "drag.kind.landmark";
    case AssetKind::Other: return "drag.kind.other";
  }
  return "drag.kind.other";
}

/* D-C703-2: world viewport drop routing. */
inline WorldAction worldDropAction(
    const Payload& p, const Restrictions& r,
    bool targetCanModify) {
  if (!p.valid()) return WorldAction::Rejected;
  switch (p.kind) {
    case AssetKind::Object:
      return r.rezBlocked ? WorldAction::Rejected
                          : WorldAction::Rez;
    case AssetKind::Texture:
      if (!targetCanModify || r.editBlocked)
        return WorldAction::Rejected;
      return WorldAction::ApplyTexture;
    case AssetKind::Wearable:
      if (r.addOutfitBlocked || r.addAttachBlocked)
        return WorldAction::Rejected;
      return WorldAction::Wear;
    case AssetKind::Landmark:
    case AssetKind::Other:
      return WorldAction::Rejected;
  }
  return WorldAction::Rejected;
}
inline const char* worldActionKey(WorldAction a) {
  switch (a) {
    case WorldAction::Rez: return "drag.world.rez";
    case WorldAction::ApplyTexture:
      return "drag.world.apply_texture";
    case WorldAction::Wear: return "drag.world.wear";
    case WorldAction::Rejected: return "drag.rejected";
  }
  return "drag.rejected";
}

/* D-C703-3: chat drop routing + pending session. */
inline ChatAction chatDropAction(
    const Payload& p, const Restrictions& r,
    bool hasActiveThread, bool canTransfer,
    bool isCopyable) {
  if (!p.valid() || !hasActiveThread)
    return ChatAction::Rejected;
  if (p.kind == AssetKind::Landmark)
    return ChatAction::InsertLandmarkLink;
  if (!canTransfer || !isCopyable || r.shareBlocked)
    return ChatAction::Rejected;
  return ChatAction::ConfirmShare;
}
inline const char* chatActionKey(ChatAction a) {
  switch (a) {
    case ChatAction::InsertLandmarkLink:
      return "drag.chat.insert_landmark";
    case ChatAction::ConfirmShare:
      return "drag.chat.confirm_share";
    case ChatAction::Rejected: return "drag.rejected";
  }
  return "drag.rejected";
}
inline bool pendingDropSurvives(bool disconnected,
                                bool loggedOut,
                                bool accountSwitched) {
  return !disconnected && !loggedOut &&
         !accountSwitched;
}

/* D-C703-4: keyboard/menu equivalent for every verb,
 * so no action is drag-only on desktop. */
struct KeyboardPlan {
  bool available = false;
  const char* menuKey = "drag.keyboard.none";
};
inline KeyboardPlan keyboardAlternative(
    WorldAction a) {
  if (a == WorldAction::Rejected) return {};
  return {true, worldActionKey(a)};
}
inline KeyboardPlan keyboardAlternative(ChatAction a) {
  if (a == ChatAction::Rejected) return {};
  return {true, chatActionKey(a)};
}

class Consumer {
 public:
  WorldAction onWorldDrop(const Payload& p,
                          const Restrictions& r,
                          bool targetCanModify) {
    WorldAction a = worldDropAction(p, r,
                                    targetCanModify);
    if (a == WorldAction::Rejected) ++rejected_;
    else ++worldDrops_;
    lastKey_ = worldActionKey(a);
    return a;
  }
  ChatAction onChatDrop(const Payload& p,
                        const Restrictions& r,
                        bool hasActiveThread,
                        bool canTransfer,
                        bool isCopyable) {
    ChatAction a = chatDropAction(p, r, hasActiveThread,
                                  canTransfer, isCopyable);
    if (a == ChatAction::Rejected) ++rejected_;
    else if (a == ChatAction::ConfirmShare) {
      ++chatDrops_;
      pending_ = true;
    } else ++chatDrops_;
    lastKey_ = chatActionKey(a);
    return a;
  }
  void onSessionBoundary(bool disconnected,
                         bool loggedOut,
                         bool accountSwitched) {
    if (!pendingDropSurvives(disconnected, loggedOut,
                             accountSwitched))
      pending_ = false;
  }
  void confirmPending() { pending_ = false; }
  bool pending() const { return pending_; }
  int worldDrops() const { return worldDrops_; }
  int chatDrops() const { return chatDrops_; }
  int rejected() const { return rejected_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " world=" + std::to_string(worldDrops_) +
           " chat=" + std::to_string(chatDrops_) +
           " rejected=" + std::to_string(rejected_) +
           " pending=" + (pending_ ? "1" : "0") +
           " last=" + lastKey_;
  }
  void teardown() {
    worldDrops_ = chatDrops_ = rejected_ = 0;
    pending_ = false;
    lastKey_ = "drag.rejected";
  }
 private:
  int worldDrops_ = 0, chatDrops_ = 0, rejected_ = 0;
  bool pending_ = false;
  std::string lastKey_ = "drag.rejected";
};

inline bool cockpitDragOk703() {
  Payload obj{"id-1", AssetKind::Object, "Box"};
  Payload lm{"id-2", AssetKind::Landmark, "Home"};
  Restrictions none;
  Consumer c;
  return dragEnabled(true, false, false) &&
         !dragEnabled(false, false, false) &&
         c.onWorldDrop(obj, none, false) ==
             WorldAction::Rez &&
         c.onChatDrop(lm, none, true, false, false) ==
             ChatAction::InsertLandmarkLink &&
         proposedAction(obj, false) ==
             ProposedAction::Copy;
}

}  // namespace linkpoint::cockpitdrag
