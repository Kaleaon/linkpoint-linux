/* IncomingOfferPolicy — mirror cycle 689 (Linux).
 *
 * Queued parity: incoming-offer policy (Windows
 * c688 T873-T882 / iOS c386ccaa class). Linux had
 * the offer QUEUE (c470 SystemDialog OfferKind +
 * priority/DND suppression) and the outgoing give
 * side (c499/c677 dialog 4) but nothing pinned the
 * receiving side: which ImprovedInstantMessage
 * dialog codes are offers, how their binary bucket
 * parses, which reply dialog an accept/decline
 * sends back, or how muted senders / duplicates /
 * stale accepts are handled. This slice lands that
 * in Linux parameters. LocalizedMessage banner is
 * NOT in any local tree and stays queued — no
 * protocol behaviour invented for it here.
 *
 * Dialog codes are the established
 * ImprovedInstantMessage dialog enum (official
 * viewer / libopenmetaverse InstantMessageDialog):
 * inventory offered 4 / accepted 5 / declined 6,
 * task inventory 9/10/11, group invitation
 * 3 / accept 30 / decline 31, friendship
 * 38/39/40, lure 22 / accepted 23 / declined 24,
 * godlike lure 25, teleport request 26, group
 * notice 27 / inventory accepted 28 / declined 29.
 *
 * D-C689-1 classify: only offer dialogs classify;
 *          plain IM (0), message box (1), typing
 *          (41/42) and unknown codes are not
 *          offers and never surface as one.
 * D-C689-2 bucket: inventory/task/group-notice
 *          bucket = 1 asset-type byte + 16-byte
 *          item UUID (17 bytes exactly); group
 *          invitation bucket = 16-byte group
 *          UUID; friendship bucket empty; lure /
 *          teleport bucket is opaque pass-through
 *          (never parsed, echoed verbatim on
 *          reply). Zero UUID / wrong length is
 *          malformed and refused, never guessed.
 * D-C689-3 gate: muted/blocked sender auto-
 *          declines (reply planned, never
 *          surfaced); DND queues without surfacing
 *          except godlike lure which bypasses;
 *          duplicate pending offer id dedupes;
 *          accept/decline re-checks the offer is
 *          still pending (stale refused).
 * D-C689-4 consumer: pending registry, accept /
 *          decline plans carrying reply dialog +
 *          bucket echo, refusal counters, status
 *          projection for the Qt offer dock,
 *          teardown refuses work.
 *
 * Qt parameters: non-modal offer dock object name
 * below, keyboard-first (Alt+O focus dock, Enter
 * accept focused, Esc decline focused), AT-SPI
 * label via catalogue key. Qt-free header; Qt6/moc
 * + base .so IM feed U-66 pending, labelled. */
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::incomingoffer {

inline constexpr int kCycle = 689;
inline constexpr int kDecisions = 4;
inline const char* kStatusKey =
    "shell.im.incoming_offer_status";
inline const char* kDockObjectName = "incoming_offer_dock";
inline const char* kLabelKey = "im.incoming_offer";

inline constexpr int kDialogGroupInvitation = 3;
inline constexpr int kDialogInventoryOffered = 4;
inline constexpr int kDialogInventoryAccepted = 5;
inline constexpr int kDialogInventoryDeclined = 6;
inline constexpr int kDialogTaskInventoryOffered = 9;
inline constexpr int kDialogTaskInventoryAccepted = 10;
inline constexpr int kDialogTaskInventoryDeclined = 11;
inline constexpr int kDialogLure = 22;
inline constexpr int kDialogLureAccepted = 23;
inline constexpr int kDialogLureDeclined = 24;
inline constexpr int kDialogGodlikeLure = 25;
inline constexpr int kDialogTeleportRequest = 26;
inline constexpr int kDialogGroupNotice = 27;
inline constexpr int kDialogGroupNoticeInvAccepted = 28;
inline constexpr int kDialogGroupNoticeInvDeclined = 29;
inline constexpr int kDialogGroupInvitationAccept = 30;
inline constexpr int kDialogGroupInvitationDecline = 31;
inline constexpr int kDialogFriendshipOffered = 38;
inline constexpr int kDialogFriendshipAccepted = 39;
inline constexpr int kDialogFriendshipDeclined = 40;

enum class Kind : int {
  NotOffer = 0, Inventory, TaskInventory,
  GroupInvitation, Friendship, Lure, GodlikeLure,
  TeleportRequest, GroupNotice
};

inline Kind classify(int dialog) {
  switch (dialog) {
    case kDialogInventoryOffered: return Kind::Inventory;
    case kDialogTaskInventoryOffered:
      return Kind::TaskInventory;
    case kDialogGroupInvitation:
      return Kind::GroupInvitation;
    case kDialogFriendshipOffered: return Kind::Friendship;
    case kDialogLure: return Kind::Lure;
    case kDialogGodlikeLure: return Kind::GodlikeLure;
    case kDialogTeleportRequest:
      return Kind::TeleportRequest;
    case kDialogGroupNotice: return Kind::GroupNotice;
    default: return Kind::NotOffer;
  }
}
inline bool isOfferDialog(int dialog) {
  return classify(dialog) != Kind::NotOffer;
}
/* Reply dialog for accept/decline; -1 = no reply
 * dialog exists (teleport request is answered by
 * the lure flow, godlike lure by accepting the
 * teleport itself — neither gets an IM reply). */
inline int replyDialog(Kind k, bool accept) {
  switch (k) {
    case Kind::Inventory:
      return accept ? kDialogInventoryAccepted
                    : kDialogInventoryDeclined;
    case Kind::TaskInventory:
      return accept ? kDialogTaskInventoryAccepted
                    : kDialogTaskInventoryDeclined;
    case Kind::GroupInvitation:
      return accept ? kDialogGroupInvitationAccept
                    : kDialogGroupInvitationDecline;
    case Kind::Friendship:
      return accept ? kDialogFriendshipAccepted
                    : kDialogFriendshipDeclined;
    case Kind::Lure:
      return accept ? kDialogLureAccepted
                    : kDialogLureDeclined;
    case Kind::GroupNotice:
      return accept ? kDialogGroupNoticeInvAccepted
                    : kDialogGroupNoticeInvDeclined;
    default: return -1;
  }
}
inline bool bypassesDnd(Kind k) {
  return k == Kind::GodlikeLure;
}

using Bucket = std::vector<uint8_t>;
struct ParsedBucket {
  bool ok = false;
  int assetType = -1;
  std::array<uint8_t, 16> id{};
  bool hasId = false;
};
inline bool isZeroId(const std::array<uint8_t, 16>& id) {
  for (uint8_t b : id) if (b) return false;
  return true;
}
inline ParsedBucket parseBucket(Kind k, const Bucket& b) {
  ParsedBucket p;
  switch (k) {
    case Kind::Inventory:
    case Kind::TaskInventory:
    case Kind::GroupNotice: {
      if (b.size() != 17) return p;
      p.assetType = b[0];
      std::copy(b.begin() + 1, b.end(), p.id.begin());
      if (isZeroId(p.id)) return ParsedBucket{};
      p.ok = true; p.hasId = true; return p;
    }
    case Kind::GroupInvitation: {
      if (b.size() != 16) return p;
      std::copy(b.begin(), b.end(), p.id.begin());
      if (isZeroId(p.id)) return ParsedBucket{};
      p.ok = true; p.hasId = true; return p;
    }
    case Kind::Friendship:
      p.ok = b.empty(); return p;
    case Kind::Lure:
    case Kind::GodlikeLure:
    case Kind::TeleportRequest:
      p.ok = true; return p; /* opaque pass-through */
    default: return p;
  }
}

enum class Refusal : int {
  None = 0, NotOffer, MalformedBucket, MutedSender,
  Duplicate, NotPending, TornDown, EmptySender
};
struct Offer {
  std::string id;       /* IM session/transaction id */
  std::string senderId;
  std::string senderName;
  int dialog = 0;
  Bucket bucket;
  std::string message;
};
struct IntakePlan {
  bool queued = false;
  bool surface = false;
  bool autoDecline = false;
  int replyDialogCode = -1;
  Bucket replyBucket;
  Refusal refusal = Refusal::None;
};
struct ReplyPlan {
  bool send = false;
  int dialog = -1;
  Bucket bucket;
  std::string toId;
  Refusal refusal = Refusal::None;
};

class Consumer {
 public:
  IntakePlan intake(const Offer& o, bool senderMuted,
                    bool dnd) {
    IntakePlan plan;
    if (tornDown_) {
      plan.refusal = Refusal::TornDown; ++refused_;
      return plan;
    }
    Kind k = classify(o.dialog);
    if (k == Kind::NotOffer) {
      plan.refusal = Refusal::NotOffer; ++refused_;
      return plan;
    }
    if (o.senderId.empty()) {
      plan.refusal = Refusal::EmptySender; ++refused_;
      return plan;
    }
    if (!parseBucket(k, o.bucket).ok) {
      plan.refusal = Refusal::MalformedBucket; ++refused_;
      return plan;
    }
    if (senderMuted) {
      plan.autoDecline = true;
      plan.replyDialogCode = replyDialog(k, false);
      plan.replyBucket = o.bucket;
      plan.refusal = Refusal::MutedSender;
      ++autoDeclined_;
      return plan;
    }
    for (const Offer& p : pending_)
      if (p.id == o.id) {
        plan.refusal = Refusal::Duplicate; ++refused_;
        return plan;
      }
    pending_.push_back(o);
    plan.queued = true;
    plan.surface = !dnd || bypassesDnd(k);
    ++queued_;
    return plan;
  }
  ReplyPlan respond(const std::string& offerId,
                    bool accept) {
    ReplyPlan plan;
    if (tornDown_) {
      plan.refusal = Refusal::TornDown; ++refused_;
      return plan;
    }
    auto it = std::find_if(
        pending_.begin(), pending_.end(),
        [&](const Offer& o) { return o.id == offerId; });
    if (it == pending_.end()) {
      plan.refusal = Refusal::NotPending; ++refused_;
      return plan;
    }
    Kind k = classify(it->dialog);
    plan.dialog = replyDialog(k, accept);
    plan.bucket = it->bucket;
    plan.toId = it->senderId;
    plan.send = plan.dialog >= 0;
    pending_.erase(it);
    if (accept) ++accepted_; else ++declined_;
    return plan;
  }
  size_t pendingCount() const { return pending_.size(); }
  long queued() const { return queued_; }
  long accepted() const { return accepted_; }
  long declined() const { return declined_; }
  long autoDeclined() const { return autoDeclined_; }
  long refused() const { return refused_; }
  std::string statusKey() const { return kStatusKey; }
  void teardown() {
    tornDown_ = true;
    pending_.clear();
  }

 private:
  std::vector<Offer> pending_;
  bool tornDown_ = false;
  long queued_ = 0, accepted_ = 0, declined_ = 0;
  long autoDeclined_ = 0, refused_ = 0;
};

inline bool incomingOfferOk689() {
  return kCycle == 689 && kDecisions == 4 &&
         isOfferDialog(kDialogInventoryOffered) &&
         !isOfferDialog(0) && !isOfferDialog(41) &&
         replyDialog(Kind::Inventory, true) == 5 &&
         replyDialog(Kind::Inventory, false) == 6 &&
         replyDialog(Kind::TeleportRequest, true) == -1;
}

}  // namespace linkpoint::incomingoffer
