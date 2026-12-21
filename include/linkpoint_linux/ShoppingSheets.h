/* Mirror cycle 463 (Linux): Android PR #117B shell half.
 * Feature c99b1162bce17093b26f8553a67c8a32b4bda3db:
 * dedicated ObjectBuySheet, WorldActionSheet/ObjectDetails
 * buy+pay entry, safe-unpack verification (ViewerHost +
 * banner), BuildStudio contents copy/copy&wear/remove
 * confirm, InventoryScreen refresh + Rez in World.
 * Credits cycle-461 core (InventoryStreaming.h, remote
 * b83cb9ec): buyObjectAsync/inventoryDeliveries/CRC are
 * NOT duplicated here. Qt-free exact policy; the Qt
 * dialog/window wiring is pending (no shopping, inventory
 * or object-contents surface exists in src/ yet). Linux
 * translation: resizable QDialog/QDockWidget, mouse +
 * keyboard, Esc/Enter defaults -- never a touch sheet. */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::shopping {

inline constexpr int64_t kPermTransfer = 0x00002000;
inline constexpr int64_t kPermModify = 0x00004000;
inline constexpr int64_t kPermCopy = 0x00008000;
inline constexpr int kMinTargetDp = 48;      /* all new buttons */
inline constexpr int kContentsRowMinDp = 56;
inline constexpr int kContentsMaxHeightDp = 260;
inline constexpr int kUnpackCopyDelayMs = 60;
inline constexpr int kUnpackVerifyDeadlineMs = 8000;
inline constexpr int kUnpackVerifyPollMs = 250;
inline constexpr int kUnpackStableTicks = 3;
inline constexpr int kContentsCopyDelayMs = 50;
inline constexpr int kCopyWearWaitMs = 3000;
inline constexpr int kCopyWearPollMs = 200;
inline constexpr int kRezInWorldFrontMetres = 2;

/* ---- ObjectBuySheetLogic (exact) ---- */
inline std::string formatLinden(int64_t amount) {
    bool neg = amount < 0;
    uint64_t v = neg ? uint64_t(-(amount + 1)) + 1 : uint64_t(amount);
    std::string digits = std::to_string(v), out;
    int n = 0;
    for (int i = int(digits.size()) - 1; i >= 0; --i) {
        out.push_back(digits[size_t(i)]);
        if (++n % 3 == 0 && i > 0) out.push_back(',');
    }
    if (neg) out.push_back('-');
    return std::string(out.rbegin(), out.rend());
}
inline std::optional<int64_t> remainingBalance(
        std::optional<int64_t> balance, int64_t price) {
    if (!balance) return std::nullopt;
    return *balance - price;
}
inline bool isUnaffordable(std::optional<int64_t> balance, int64_t price) {
    return price > 0 && balance.has_value() && *balance < price;
}
/* c843 (Android e3e2b16a): labels are caller-resolved
 * (upload_perm_copy/modify/transfer +
 * commerce_object_buy_perm_no_transfer, x11); the
 * English defaults are the test/log seam only, never
 * the consumer default. See NextOwnerPermL10nPolicy.h
 * D-C843-1..4 for catalogue/missing-label rules. */
inline std::string formatNextOwnerPerms(
        int64_t mask,
        const std::string& copyLabel = "Copy",
        const std::string& modifyLabel = "Modify",
        const std::string& transferLabel = "Transfer",
        const std::string& noTransferLabel = "No transfer") {
    std::vector<std::string> parts;
    if (mask & kPermCopy) parts.push_back(copyLabel);
    if (mask & kPermModify) parts.push_back(modifyLabel);
    if (mask & kPermTransfer) parts.push_back(transferLabel);
    if (parts.empty()) return noTransferLabel;
    std::string out = parts[0];
    for (size_t i = 1; i < parts.size(); ++i) out += " \xC2\xB7 " + parts[i];
    return out;
}
inline bool isBlank(const std::string& s) {
    for (char c : s) if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
        return false;
    return true;
}
inline std::string deliverySummary(int saleType, const std::string& objectName) {
    if (saleType == 1) return "Transfers original object in-world";
    if (saleType == 3)
        return "Delivers live to \"" +
               (isBlank(objectName) ? std::string("Purchased Contents")
                                    : objectName) + "\" folder";
    return "Delivers live to Received Items folder";
}

/* taskItemIcon assetType -> icon kind (Qt: QIcon theme name) */
enum class TaskIcon { Image, Audio, Landmark, Clothing, Object,
                      Notecard, Script, Tune };
inline TaskIcon taskItemIcon(int assetType) {
    switch (assetType) {
        case 0: return TaskIcon::Image;
        case 1: return TaskIcon::Audio;
        case 3: return TaskIcon::Landmark;
        case 5: case 13: return TaskIcon::Clothing;
        case 6: case 49: return TaskIcon::Object;
        case 7: return TaskIcon::Notecard;
        case 10: return TaskIcon::Script;
        default: return TaskIcon::Tune;
    }
}

/* ---- Buy dialog presentation (ObjectBuySheet body) ---- */
struct BuyPresentation {
    std::string title;          /* props.name blank -> displayName */
    int64_t price = 0;          /* salePrice coerced >= 0 */
    std::string priceFormatted, balanceFormatted, remainingFormatted;
    bool unaffordable = false;
    bool confirmEnabled = false, cancelEnabled = false;
    std::string confirmLabel;
    std::string deliveryLine;
    std::string insufficientLine; /* empty when affordable */
    bool requestTaskInventoryOnOpen = true;
    bool refreshBalanceOnOpen = true;
};
inline BuyPresentation buyPresentation(
        const std::string& propsName, const std::string& displayName,
        int saleType, int64_t salePrice,
        std::optional<int64_t> balance, bool submitting) {
    BuyPresentation p;
    p.title = isBlank(propsName) ? displayName : propsName;
    p.price = salePrice < 0 ? 0 : salePrice;
    p.priceFormatted = "L$" + formatLinden(p.price);
    p.balanceFormatted = balance ? "L$" + formatLinden(*balance)
                                 : "\xE2\x80\x94"; /* em dash */
    auto rem = remainingBalance(balance, p.price);
    p.remainingFormatted = !rem ? "\xE2\x80\x94"
        : *rem < 0 ? "-L$" + formatLinden(-*rem)
                   : "L$" + formatLinden(*rem);
    p.unaffordable = isUnaffordable(balance, p.price);
    p.confirmEnabled = !p.unaffordable && !submitting;
    p.cancelEnabled = !submitting;
    p.confirmLabel = submitting ? "Processing\xE2\x80\xA6"
                                : "Confirm Buy " + p.priceFormatted;
    p.deliveryLine = deliverySummary(saleType, p.title);
    if (p.unaffordable)
        p.insufficientLine = "Insufficient balance: you need " +
            p.priceFormatted + " but have " + p.balanceFormatted + ".";
    return p;
}
inline std::string contentsCountLabel(std::optional<size_t> count) {
    if (!count) return "Contents (loading\xE2\x80\xA6)";
    if (*count == 1) return "Contents (1 item)";
    return "Contents (" + std::to_string(*count) + " items)";
}
inline std::string contentsEmptyText(int saleType) {
    return saleType == 3
        ? "No contained items reported for this object."
        : "No extra items inside; purchases the object itself.";
}
enum class BuyResultKind { Sent, InsufficientBalance, InvalidSale,
                           Disconnected, Exception };
struct BuyFeedback { bool purchased = false, dismiss = false;
                     std::string message; };
inline BuyFeedback buyFeedback(BuyResultKind kind,
        const std::string& title, const std::string& priceFormatted,
        int64_t balance, int64_t price, const std::string& reason) {
    switch (kind) {
        case BuyResultKind::Sent:
            return {true, true, "Purchased " + title + " (" +
                    priceFormatted + ")"};
        case BuyResultKind::InsufficientBalance:
            return {false, false, "Insufficient balance (have L$" +
                    std::to_string(balance) + ", need L$" +
                    std::to_string(price) + ")."};
        case BuyResultKind::InvalidSale: return {false, false, reason};
        case BuyResultKind::Disconnected:
            return {false, false, "Not connected to simulator."};
        case BuyResultKind::Exception:
            return {false, false,
                    reason.empty() ? "Purchase failed." : reason};
    }
    return {};
}

/* ---- Entry gates (WorldActionSheet / ObjectDetailsDialog) ---- */
/* Buy button opens the dialog (showBuyConfirm=true, not a toggle),
 * clears details/edit; sheet shows only for-sale non-avatar. */
inline bool worldBuySheetVisible(bool showBuy, bool isForSale,
                                 bool isAvatar) {
    return showBuy && isForSale && !isAvatar;
}
inline bool detailsBuyVisible(bool isForSale) { return isForSale; }
inline bool detailsPayVisible(bool hasTargetId) { return hasTargetId; }
/* Pay owner: known owner unless null UUID, else object owner. */
inline bool payUsesKnownOwner(bool knownOwnerIsNull) {
    return !knownOwnerIsNull;
}

/* ---- Safe unpacking (ViewerHost.unpackBoxItem + banner) ---- */
enum class UnpackKind { Idle, Working, Done, Unconfirmed, Error };
struct UnpackState {
    UnpackKind kind = UnpackKind::Idle;
    std::string itemName, detail; /* stepLabel / summary / reason */
    int64_t boxLocalId = 0;       /* Unconfirmed only */
};
/* A delivery confirms only into the destination folder and only
 * for ids that were not already there before copying. */
inline bool isConfirmedDelivery(bool parentIsDestFolder,
                                bool preExisting) {
    return parentIsDestFolder && !preExisting;
}
struct VerifyState { int lastArrivalCount = 0, stableTicks = 0; };
enum class VerifyStep { Continue, Complete, StablePartial, Deadline };
/* One poll of the Android loop: deadline is the while-condition
 * (checked first), then completion, then 3 stable ticks at a
 * partial count break early; poll delay is kUnpackVerifyPollMs. */
inline VerifyStep verifyStep(int arrived, int expected,
                             int64_t nowMs, int64_t deadlineMs,
                             VerifyState& st) {
    if (nowMs >= deadlineMs) return VerifyStep::Deadline;
    if (arrived >= expected) return VerifyStep::Complete;
    if (arrived > 0) {
        if (arrived == st.lastArrivalCount) {
            if (++st.stableTicks >= kUnpackStableTicks)
                return VerifyStep::StablePartial;
        } else { st.lastArrivalCount = arrived; st.stableTicks = 0; }
    }
    return VerifyStep::Continue;
}
/* Mirror cycle 624 (D-C624-1): the timing config is the SINGLE
 * owner of the verify deadline. Apple 2883ba3e: the tracker
 * hardcoded 8000 and ignored UnpackTimingConfig, so a configured
 * deadline never took effect and unpack stayed Working past the
 * wait. Here the tracker is built FROM the config and snapshots
 * the deadline at construction: a mid-flight config change does
 * not move an in-flight deadline (next unpack picks it up).
 * A non-positive configured deadline is refused, never honoured
 * as an immediate stop: it falls back to the 8000 default and
 * says so (deadlineWasRefused), so the misconfiguration is
 * visible instead of silently unconfirming every unpack. */
struct UnpackTimingConfig {
    int verifyDeadlineMs = kUnpackVerifyDeadlineMs;
    int verifyPollMs = kUnpackVerifyPollMs;
    int stableTicks = kUnpackStableTicks;
    bool deadlineValid() const { return verifyDeadlineMs > 0; }
    int effectiveDeadlineMs() const {
        return deadlineValid() ? verifyDeadlineMs
                               : kUnpackVerifyDeadlineMs;
    }
};
struct UnpackVerificationTracker {
    int expectedCount = 0;
    int deadlineMs = kUnpackVerifyDeadlineMs; /* snapshot */
    bool deadlineWasRefused = false;
    VerifyState state;
    UnpackVerificationTracker() = default;
    UnpackVerificationTracker(int expected,
                              const UnpackTimingConfig& cfg)
        : expectedCount(expected),
          deadlineMs(cfg.effectiveDeadlineMs()),
          deadlineWasRefused(!cfg.deadlineValid()) {}
    /* elapsedMs is time since verify start (Apple tick shape),
     * NOT a wall clock: the deadline compare is elapsed>=deadline.
     * Negative elapsed (clock skew) clamps to 0, never a deadline.
     * Order stays the Linux/Android while-condition: deadline
     * first, then completion, then stable-partial. */
    VerifyStep tick(int64_t elapsedMs, int arrived) {
        if (elapsedMs < 0) elapsedMs = 0;
        return verifyStep(arrived, expectedCount, elapsedMs,
                          deadlineMs, state);
    }
};
inline bool unpackDeadlineOk() {
    UnpackTimingConfig def;
    UnpackVerificationTracker t0(3, def);
    UnpackTimingConfig fast; fast.verifyDeadlineMs = 1000;
    UnpackVerificationTracker t1(3, fast);
    UnpackTimingConfig bad; bad.verifyDeadlineMs = 0;
    UnpackVerificationTracker t2(3, bad);
    return t0.deadlineMs == 8000 && !t0.deadlineWasRefused &&
           t1.deadlineMs == 1000 &&
           t1.tick(999, 0) == VerifyStep::Continue &&
           t1.tick(1000, 0) == VerifyStep::Deadline &&
           t2.deadlineMs == 8000 && t2.deadlineWasRefused &&
           t2.tick(0, 0) == VerifyStep::Continue;
}
inline std::string verifyingLabel(int copied) {
    return "Verifying " + std::to_string(copied) + " copied item" +
           (copied == 1 ? "" : "s") + " from simulator\xE2\x80\xA6";
}
struct UnpackOutcome {
    UnpackState state;
    bool deleteBox = false, fetchDestFolder = false, keepBoxInWorld = false;
};
/* Mirror cycle 619: canonical Done carries exactly two strings
 * (itemName, summary); the counts live ONLY in this summary
 * builder (SafeUnpackPolicy.verifiedSummary equivalent), never
 * as a third Done field a caller can destructure stale. */
inline std::string verifiedSummary(int confirmed, int copied,
                                   const std::string& boxName) {
    return "Verified " + std::to_string(confirmed) + " of " +
        std::to_string(copied) + " item" + (copied == 1 ? "" : "s") +
        " in \"" + boxName + "\".";
}
/* Counts are consistent only as 0 < confirmed <= copied.
 * Anything else (zero/negative confirmed, non-positive copied,
 * confirmed exceeding copied) is unproven delivery. */
inline bool unpackCountsConsistent(int confirmed, int copied) {
    return confirmed > 0 && copied > 0 && confirmed <= copied;
}
/* THE safety rule: unproven/inconsistent counts -> Unconfirmed,
 * box kept in-world, NO delete/fetch. Proven confirmation ->
 * cleanup (delete + fetch) then Done(itemName, summary). */
inline UnpackOutcome unpackOutcome(int confirmed, int copied,
        const std::string& boxName, int64_t boxLocalId) {
    UnpackOutcome o;
    if (!unpackCountsConsistent(confirmed, copied)) {
        o.state = {UnpackKind::Unconfirmed, boxName,
            "Simulator did not confirm delivery into \"" + boxName +
            "\" yet. Kept the box in-world so no-copy items are safe.",
            boxLocalId};
        o.keepBoxInWorld = true;
        return o;
    }
    o.deleteBox = true; o.fetchDestFolder = true;
    o.state = {UnpackKind::Done, boxName,
        verifiedSummary(confirmed, copied, boxName), 0};
    return o;
}
/* Mirror cycle 619: rez distance is an explicit required
 * parameter (canonical onRezInventoryItem UUID, Float distance,
 * completion) — never omitted, never bound to the completion.
 * Linux default placement is kRezInWorldFrontMetres in front;
 * a caller-supplied distance must be finite and positive, and
 * invalid values are rejected, not silently defaulted. No
 * upper cap is invented here (none pinned upstream). */
inline bool rezDistanceValid(float distanceMetres) {
    return std::isfinite(distanceMetres) && distanceMetres > 0.0f;
}
struct RezRequest {
    std::string itemId;
    float distanceMetres = float(kRezInWorldFrontMetres);
};
inline bool rezRequestValid(const RezRequest& r) {
    return !r.itemId.empty() && rezDistanceValid(r.distanceMetres);
}
inline bool rezUnpackOk() {
    auto bad = unpackOutcome(-1, 1, "Box", 9);
    auto over = unpackOutcome(2, 1, "Box", 9);
    auto good = unpackOutcome(1, 1, "Verified Outfit Box", 9);
    return bad.state.kind == UnpackKind::Unconfirmed &&
        bad.keepBoxInWorld && !bad.deleteBox &&
        over.state.kind == UnpackKind::Unconfirmed && !over.deleteBox &&
        good.state.kind == UnpackKind::Done && good.deleteBox &&
        good.state.detail == verifiedSummary(1, 1, "Verified Outfit Box") &&
        rezDistanceValid(2.0f) && !rezDistanceValid(0.0f) &&
        !rezDistanceValid(-1.0f) &&
        rezRequestValid(RezRequest{"item", 2.0f}) &&
        !rezRequestValid(RezRequest{"", 2.0f});
}
struct DeleteBoxPlan { bool deleteObject; UnpackKind next; };
inline DeleteBoxPlan deleteUnpackedBoxPlan(bool connected) {
    return {connected, UnpackKind::Idle}; /* always back to Idle */
}
struct BannerPlan {
    bool visible = false;
    std::string title, detail, containerRole, iconKind;
    bool deleteBoxVisible = false, dismissVisible = false;
};
inline BannerPlan unpackBanner(const UnpackState& s) {
    BannerPlan b;
    if (s.kind == UnpackKind::Idle) return b;
    b.visible = true; b.detail = s.detail;
    b.dismissVisible = s.kind != UnpackKind::Working;
    switch (s.kind) {
        case UnpackKind::Working:
            b.title = "Unpacking " + s.itemName;
            b.containerRole = "secondaryContainer"; break;
        case UnpackKind::Done:
            b.title = "Unpacked " + s.itemName;
            b.containerRole = "primaryContainer"; break;
        case UnpackKind::Unconfirmed:
            b.title = "Copy unconfirmed \xE2\x80\x94 box kept in-world";
            b.containerRole = "tertiaryContainer";
            b.iconKind = "ErrorOutline"; b.deleteBoxVisible = true; break;
        case UnpackKind::Error:
            b.title = "Could not unpack " + s.itemName;
            b.containerRole = "errorContainer";
            b.iconKind = "Inventory2"; break;
        case UnpackKind::Idle: break;
    }
    return b;
}

/* ---- BuildStudio contents tab ---- */
inline std::string containerName(const std::string& inspectName,
                                 int64_t localId) {
    return isBlank(inspectName)
        ? "Prim #" + std::to_string(localId) : inspectName;
}
inline bool contentsActionsVisible(std::optional<size_t> count) {
    return count.has_value() && *count > 0;
}
inline std::string copyingStatus(size_t n) {
    return "Copying " + std::to_string(n) + " item" +
           (n == 1 ? "" : "s") + " to inventory\xE2\x80\xA6";
}
inline std::string copiedStatus(size_t n, const std::string& name) {
    return "Copied " + std::to_string(n) + " item" +
           (n == 1 ? "" : "s") + " into \"" + name + "\"";
}
inline std::string copyWearStatus(int worn, const std::string& name) {
    if (worn > 0)
        return "Copied into \"" + name + "\" and wearing " +
               std::to_string(worn) + " item" + (worn == 1 ? "" : "s");
    return "Copied into \"" + name + "\" (no wearable items ready yet)";
}
/* Copy&Wear wait: poll until folder holds all items or 3 s;
 * fetch only if still empty afterwards. */
inline bool copyWearShouldWait(int64_t nowMs, int64_t deadlineMs,
                               size_t arrived, size_t expected) {
    return nowMs < deadlineMs && arrived < expected;
}
inline bool copyWearShouldFetch(size_t arrived) { return arrived == 0; }
inline std::string copyItemStatus(const std::string& itemName) {
    return "Copied " + itemName + " to inventory";
}
inline std::string removeConfirmTitle() { return "Remove from Object?"; }
inline std::string removeConfirmText(const std::string& itemName) {
    return "Remove \"" + itemName + "\" from this object's contents? "
           "This cannot be undone for no-copy items.";
}
inline std::string removedStatus(const std::string& itemName) {
    return "Removed " + itemName;
}

/* ---- InventoryScreen refresh / Rez in World ---- */
struct RefreshDecision { bool fetch, forced; int lastHandledNonce; };
/* Forced refresh (nonce changed) bypasses the loaded guard and
 * is consumed exactly once; unforced already-loaded skips. */
inline RefreshDecision inventoryRefresh(int forceNonce, int lastHandled,
                                        bool currentLoaded) {
    bool forced = forceNonce != lastHandled;
    return {!(!forced && currentLoaded), forced,
            forced ? forceNonce : lastHandled};
}
inline bool refreshButtonVisible(bool isGlobalSearch) {
    return !isGlobalSearch;
}
inline bool refreshButtonEnabled(bool loading, bool mutationBusy) {
    return !loading && !mutationBusy;
}
inline const char* rezInWorldLabel() { return "Rez in World"; }
inline const char* rezInWorldSupport() {
    return "Places this object 2 m in front of your avatar";
}
inline const char* unpackSupport() {
    return "Rezzes box, copies contents into a folder, then "
           "verifies arrival before cleanup";
}

/* Qt objectName/testTag contract for the pending wiring. */
inline const std::vector<std::string>& testTags() {
    static const std::vector<std::string> tags = {
        "object_buy_sheet", "object_buy_close",
        "object_buy_balance_strip", "object_buy_insufficient_balance",
        "object_buy_cancel", "object_buy_confirm",
        "object_dialog_buy", "object_dialog_pay",
        "inventory_refresh", "inventory_sheet_rez_in_world",
        "inventory_unpack_banner_delete_box",
        "contents_copy_to_inventory", "contents_copy_and_wear",
        "contents_copy_item", "contents_delete_item",
        "contents_delete_confirm", "contents_delete_cancel",
        "contents_edit_script", "contents_read_notecard"};
    return tags;
}

inline bool planOk(int buyLogic, int buyDialog, int entryGates,
                   int safeUnpack, int banner, int contentsTab,
                   int inventoryRefreshRez, int qtPending) {
    return buyLogic && buyDialog && entryGates && safeUnpack &&
           banner && contentsTab && inventoryRefreshRez && qtPending;
}
} // namespace linkpoint::shopping
