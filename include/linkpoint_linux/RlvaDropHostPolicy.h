/* RlvaDropHostPolicy.h -- mirror cycle 705.
 * Target: newest Android dc4cfe77..b3fb4308 is one
 * renderer-guardrail commit keeping source-scraping
 * test ceilings in bounds (2 test files, no
 * production change -- nothing to mirror). Apple
 * 4768984d..2ffeeeb0 is session 1439 G-702-1: live
 * RLVa state into the chat drop host --
 * restrictions(fromRlvaStore:) mapping, the IM
 * thread host routing against the live store
 * instead of an empty restriction set, and a
 * confirm-time re-check so a share restriction
 * arriving while the alert is up stops the send.
 * Linux c703 CockpitDragDropPolicy already routes
 * world/chat drops against a Restrictions struct,
 * but nothing fed it: no RlvaEngine mapping, no
 * live host, and confirmPending cleared blind.
 * This chunk is that host feed, in Linux
 * parameters.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): the chat dock /
 * detached IM window drop target and the world
 * viewport drop target read the session's
 * rlva::Engine at drop time -- never a cached
 * snapshot taken at window-open -- and the share
 * confirmation dialog re-reads it at confirm time.
 * A disabled engine is allow-all: every engine
 * query already guards on `enabled`, so hosts pass
 * the engine unconditionally and never branch on
 * it. Qt6/moc drop mount + base .so inventory/RLVa
 * feed pending U-66 -- contract only, not claimed.
 *
 * D-C705-1 engine -> Restrictions mapping
 *          (rez/edit/share/addattach via
 *          isRestricted, outfit via !canAddOutfit;
 *          disabled engine maps allow-all),
 * D-C705-2 chat host routing against live state
 *          (@share=n rejects before any
 *          confirmation; landmark link unaffected;
 *          pending share held only on ConfirmShare),
 * D-C705-3 confirm-time live re-check (restriction
 *          arriving while the dialog is up refuses
 *          the send and clears pending; no-pending
 *          confirm is a no-op; cancel and session
 *          boundary clear pending),
 * D-C705-4 world verb host on the same mapping +
 *          consumer counters/status/teardown.
 * Defects not copied: the empty-restrictions host
 * (c703 contract had no feed); a confirm that
 * trusts drop-time state. The give verb's own
 * permission guards still run at send -- this
 * policy only refuses earlier, never permits more.
 */
#pragma once
#include <string>

#include "linkpoint_linux/CockpitDragDropPolicy.h"
#include "linkpoint_linux/RlvaEngine.h"

namespace linkpoint::rlvadrophost {

inline constexpr int kCycle = 705;
inline constexpr int kDecisions = 4;
inline constexpr int kGateCount = 5;
inline constexpr const char* kStatusObjectName =
    "rlva_drop_host_status";
inline constexpr const char* kStatusKey =
    "shell.cockpit.rlva_drop_host_status";

using Restrictions = cockpitdrag::Restrictions;
using Payload = cockpitdrag::Payload;
using ChatAction = cockpitdrag::ChatAction;
using WorldAction = cockpitdrag::WorldAction;

/* D-C705-1: live RLVa state as drop restrictions.
 * addattach reads the generic restriction record
 * (no canAddAttach gate exists yet, same as iOS);
 * outfit goes through the bare canAddOutfit gate --
 * layer-scoped addoutfit records stay a per-layer
 * wear-time check, not a blanket drop block. */
inline Restrictions restrictionsFromEngine(
    const rlva::Engine& engine) {
  Restrictions r;
  r.rezBlocked = engine.isRestricted("rez");
  r.editBlocked = engine.isRestricted("edit");
  r.addOutfitBlocked = !engine.canAddOutfit();
  r.addAttachBlocked = engine.isRestricted("addattach");
  r.shareBlocked = engine.isRestricted("share");
  return r;
}
inline int blockedCount(const Restrictions& r) {
  return (r.rezBlocked ? 1 : 0) +
         (r.editBlocked ? 1 : 0) +
         (r.addOutfitBlocked ? 1 : 0) +
         (r.addAttachBlocked ? 1 : 0) +
         (r.shareBlocked ? 1 : 0);
}
inline bool anyBlocked(const Restrictions& r) {
  return blockedCount(r) > 0;
}
inline bool restrictionsEqual(const Restrictions& a,
                              const Restrictions& b) {
  return a.rezBlocked == b.rezBlocked &&
         a.editBlocked == b.editBlocked &&
         a.addOutfitBlocked == b.addOutfitBlocked &&
         a.addAttachBlocked == b.addAttachBlocked &&
         a.shareBlocked == b.shareBlocked;
}
inline const char* gateKey(int index) {
  switch (index) {
    case 0: return "drag.rlva.rez";
    case 1: return "drag.rlva.edit";
    case 2: return "drag.rlva.add_outfit";
    case 3: return "drag.rlva.add_attach";
    case 4: return "drag.rlva.share";
    default: return "drag.rlva.none";
  }
}

enum class ConfirmOutcome {
  Send,               // live state still allows share
  RefusedRestricted,  // @share=n arrived mid-dialog
  NoPending           // nothing to confirm
};
inline const char* confirmKey(ConfirmOutcome o) {
  switch (o) {
    case ConfirmOutcome::Send:
      return "drag.share.send";
    case ConfirmOutcome::RefusedRestricted:
      return "drag.share.refused_restricted";
    case ConfirmOutcome::NoPending:
      return "drag.share.no_pending";
  }
  return "drag.share.no_pending";
}

/* D-C705-2/3/4: one host per session; chat dock,
 * detached IM windows and the world viewport all
 * route through it so every surface reads the same
 * live engine. */
class Host {
 public:
  /* Chat drop: restrictions are read from the
   * engine NOW, so @share=n rejects before any
   * confirmation dialog exists. */
  ChatAction onChatDrop(const Payload& p,
                        const rlva::Engine& engine,
                        bool hasActiveThread,
                        bool canTransfer,
                        bool isCopyable) {
    ChatAction a = cockpitdrag::chatDropAction(
        p, restrictionsFromEngine(engine),
        hasActiveThread, canTransfer, isCopyable);
    if (a == ChatAction::ConfirmShare) {
      pendingItemId_ = p.itemId;
      ++confirmShown_;
    } else if (a == ChatAction::InsertLandmarkLink) {
      ++landmarkLinks_;
    } else {
      ++rejected_;
    }
    lastKey_ = cockpitdrag::chatActionKey(a);
    return a;
  }
  /* Confirm: re-read live state. Pending clears on
   * every outcome -- a refused share is not left
   * armed for a later click. */
  ConfirmOutcome confirmShare(
      const rlva::Engine& engine) {
    if (pendingItemId_.empty()) {
      lastKey_ = confirmKey(ConfirmOutcome::NoPending);
      return ConfirmOutcome::NoPending;
    }
    pendingItemId_.clear();
    if (restrictionsFromEngine(engine).shareBlocked) {
      ++refusedAtConfirm_;
      lastKey_ =
          confirmKey(ConfirmOutcome::RefusedRestricted);
      return ConfirmOutcome::RefusedRestricted;
    }
    ++sent_;
    lastKey_ = confirmKey(ConfirmOutcome::Send);
    return ConfirmOutcome::Send;
  }
  void cancelShare() { pendingItemId_.clear(); }
  void onSessionBoundary(bool disconnected,
                         bool loggedOut,
                         bool accountSwitched) {
    if (!cockpitdrag::pendingDropSurvives(
            disconnected, loggedOut, accountSwitched))
      pendingItemId_.clear();
  }
  bool pending() const { return !pendingItemId_.empty(); }
  const std::string& pendingItemId() const {
    return pendingItemId_;
  }

  /* World verb host on the same live mapping:
   * rez/edit/wear gates consume restrictionsFrom
   * Engine exactly as the chat host does. */
  WorldAction onWorldDrop(const Payload& p,
                          const rlva::Engine& engine,
                          bool targetCanModify) {
    WorldAction a = cockpitdrag::worldDropAction(
        p, restrictionsFromEngine(engine),
        targetCanModify);
    if (a == WorldAction::Rejected) ++rejected_;
    else ++worldDrops_;
    lastKey_ = cockpitdrag::worldActionKey(a);
    return a;
  }

  int confirmShown() const { return confirmShown_; }
  int sent() const { return sent_; }
  int refusedAtConfirm() const {
    return refusedAtConfirm_;
  }
  int landmarkLinks() const { return landmarkLinks_; }
  int worldDrops() const { return worldDrops_; }
  int rejected() const { return rejected_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " confirm=" + std::to_string(confirmShown_) +
           " sent=" + std::to_string(sent_) +
           " refused=" +
           std::to_string(refusedAtConfirm_) +
           " landmark=" +
           std::to_string(landmarkLinks_) +
           " world=" + std::to_string(worldDrops_) +
           " rejected=" + std::to_string(rejected_) +
           " pending=" + (pending() ? "1" : "0") +
           " last=" + lastKey_;
  }
  void teardown() {
    confirmShown_ = sent_ = refusedAtConfirm_ = 0;
    landmarkLinks_ = worldDrops_ = rejected_ = 0;
    pendingItemId_.clear();
    lastKey_ = "drag.rejected";
  }

 private:
  std::string pendingItemId_;
  int confirmShown_ = 0, sent_ = 0;
  int refusedAtConfirm_ = 0, landmarkLinks_ = 0;
  int worldDrops_ = 0, rejected_ = 0;
  std::string lastKey_ = "drag.rejected";
};

inline bool rlvaDropHostOk705() {
  rlva::Engine engine(true);
  engine.processCommand("collar", "Collar",
                        "@share=n,rez=n");
  Restrictions r = restrictionsFromEngine(engine);
  Payload obj{"id-1", cockpitdrag::AssetKind::Object,
              "Chair"};
  Host host;
  bool rejected = host.onChatDrop(obj, engine, true,
                                  true, true) ==
                  ChatAction::Rejected;
  rlva::Engine open(true);
  bool shown = host.onChatDrop(obj, open, true, true,
                               true) ==
               ChatAction::ConfirmShare;
  bool refused = host.confirmShare(engine) ==
                 ConfirmOutcome::RefusedRestricted;
  rlva::Engine disabled(false);
  return r.shareBlocked && r.rezBlocked &&
         !r.editBlocked && rejected && shown &&
         refused && !host.pending() &&
         !anyBlocked(restrictionsFromEngine(disabled));
}

}  // namespace linkpoint::rlvadrophost
