/* Mirror cycle 464 (Linux): Android PR #118.
 * Feature 2c0aea4cd85c9b740b06e7dcfaaa337c1ebf2e4c
 * (5 files +262/-38): parcel/event/group search actions
 * wired through host-scope teleports, ViewerSession
 * teleportToParcel (RLVa-gated, ParcelInfo resolve),
 * awaitGroupProfile alias, group modal alignment
 * (insignia/member-title/roles header, CHARTER section,
 * fee banner, Founder Profile, join label), search
 * result action buttons 40 -> 48 dp minimum.
 * Credits cycle-433 (docs/C433-*): ParcelInfo/EventInfo/
 * JoinGroup wire, directory models, 8 s awaited
 * parcel/event/join/group-profile, group cache, search
 * inspectors -- NOT duplicated here; this header is the
 * delta only. Qt-free exact policy; no grid-search Qt
 * surface exists in src/ yet, wiring pending. Linux
 * translation: resizable QDialog/QDockWidget, mouse +
 * keyboard, wrapping button row -- never a touch sheet. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::searchact {

inline constexpr int kParcelInfoTimeoutMs = 8000; /* c433 waiter */
inline constexpr int kMinTargetDp = 48;  /* was 40 on result cards */
inline constexpr int kInsigniaDp = 56;
inline constexpr int kGroupScrollMaxDp = 360; /* was 320 */
inline constexpr int kGroupSpacingDp = 12;    /* was 8 */
inline constexpr int kHeaderPaddingDp = 12;
inline constexpr int kHeaderSpacingDp = 12;
inline constexpr int kTitleSpacingDp = 2;
inline constexpr int kCharterSpacingDp = 4;
inline constexpr int kFeePaddingHDp = 12;
inline constexpr int kFeePaddingVDp = 8;
inline constexpr int kFeeIconDp = 18;
inline constexpr int kFeeSpacingDp = 8;
inline constexpr int kBorderDp = 1;
inline constexpr double kFeeBorderAlpha = 0.7;
inline constexpr int kActionSpacingDp = 8; /* FlowRow h + v */
/* Wire ids credited to cycle-433, asserted by PR #118 tests. */
inline constexpr int kMsgParcelInfoRequest = 54;
inline constexpr int kMsgEventInfoRequest = 179;
inline constexpr int kMsgJoinGroupRequest = 343;

inline bool isBlank(const std::string& s) {
    for (char c : s) if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
        return false;
    return true;
}

/* ---- ViewerHost host-scope teleports (new) ----
 * Both launch on the host scope, NOT the dialog/screen
 * scope: closing the search dialog after tapping
 * Teleport must not cancel the teleport. Failures are
 * swallowed by runCatching in the host (no status line;
 * the pre-PR inline place/event path set an error status
 * -- that behaviour is gone, mirrored as-is). */
struct HostTeleportPlan {
    bool launch;          /* coroutine started at all */
    bool hostScope;       /* survives dialog close */
    bool failureSwallowed;/* runCatching, no status */
};
inline HostTeleportPlan hostTeleportByRegionHandlePlan(int64_t handle) {
    if (handle == 0) return {false, true, true}; /* early return */
    return {true, true, true};
}
inline const char* hostTeleportDefaultLabel() { return "Map Destination"; }
inline HostTeleportPlan hostTeleportToParcelPlan() {
    return {true, true, true}; /* no handle pre-check */
}

/* ---- Place/event teleport dispatch (rewired) ----
 * Dialog closes first (selectedPlace/Event = null), then:
 * handle != 0 -> host.teleportByRegionHandle(label);
 * else non-blank simName -> host.teleportToLocation;
 * else nothing happens (no error status anymore). */
enum class TeleportRoute { ByHandle, BySimName, Unavailable };
struct SearchTeleportPlan {
    TeleportRoute route;
    bool closesDialogFirst;
    bool hostScope;
    bool errorStatusOnFailure;
};
inline SearchTeleportPlan placeEventTeleport(int64_t handle,
                                             const std::string& simName) {
    if (handle != 0)
        return {TeleportRoute::ByHandle, true, true, false};
    if (!isBlank(simName))
        return {TeleportRoute::BySimName, true, true, false};
    return {TeleportRoute::Unavailable, true, true, false};
}

/* ---- ViewerSession.teleportToParcel (new) ----
 * requireConnected() first (throws when disconnected --
 * precondition, not a false return). RLVa location gate
 * is checked BEFORE any ParcelInfoRequest is sent.
 * ParcelInfo resolve uses the c433 8 s waiter. */
inline std::string parcelDestinationLabel(const std::string& name,
                                          const std::string& simName,
                                          float x, float y, float z) {
    std::string base = isBlank(name) ? simName : name;
    return base + " (" + std::to_string(int(x)) + ", " +
           std::to_string(int(y)) + ", " + std::to_string(int(z)) + ")";
}
enum class ParcelTeleportOutcome {
    RlvaRestricted, ParcelUnavailable, ByHandle, BySimName,
    CoordinatesUnavailable
};
struct ParcelTeleportDecision {
    ParcelTeleportOutcome outcome;
    bool sendsParcelInfoRequest;
    bool result;           /* Boolean return */
    std::string notice;    /* ViewerNotice.Error text, "" if none */
    std::string label;     /* destination label when resolved */
};
inline ParcelTeleportDecision teleportToParcelDecision(
        bool rlvaCanTeleportLocation, bool hasInfo,
        const std::string& name, const std::string& simName,
        float x, float y, float z, int64_t regionHandle) {
    if (!rlvaCanTeleportLocation)
        return {ParcelTeleportOutcome::RlvaRestricted, false, false,
                "Teleporting by location is restricted by RLVa", ""};
    if (!hasInfo)
        return {ParcelTeleportOutcome::ParcelUnavailable, true, false,
                "Parcel details unavailable for teleport", ""};
    std::string label = parcelDestinationLabel(name, simName, x, y, z);
    if (regionHandle != 0)
        return {ParcelTeleportOutcome::ByHandle, true, true, "", label};
    if (!isBlank(simName))
        return {ParcelTeleportOutcome::BySimName, true, true, "", label};
    return {ParcelTeleportOutcome::CoordinatesUnavailable, true, false,
            "Destination coordinates unavailable for " + name, label};
}

/* awaitGroupProfile is a pure alias of the c433
 * requestGroupProfileAsync (cache hit sends nothing,
 * 8 s timeout) -- no new wire behaviour. */
inline bool awaitGroupProfileIsAlias() { return true; }

/* ---- Group modal alignment ---- */
inline std::string groupTitle(const std::string& name) {
    return isBlank(name) ? std::string("Group") : name;
}
/* Role count REMOVED from subtitle (moved to header card). */
inline std::string groupSubtitle(int64_t memberCount, bool openEnrollment,
                                 int64_t membershipFee) {
    std::string s = std::to_string(memberCount) + " members \xC2\xB7 ";
    s += openEnrollment ? "Open enrollment" : "Invite only";
    if (membershipFee > 0)
        s += " \xC2\xB7 Fee: L$" + std::to_string(membershipFee);
    else
        s += " \xC2\xB7 Free";
    return s;
}
inline std::string insigniaContentDescription(const std::string& name) {
    return groupTitle(name) + " insignia";
}
inline std::string memberTitleLine(const std::string& memberTitle) {
    return "Member title: " +
           (isBlank(memberTitle) ? std::string("\xE2\x80\x94") : memberTitle);
}
inline std::string rolesLine(int64_t roleCount, bool openEnrollment) {
    return std::to_string(roleCount) + " roles \xC2\xB7 " +
           (openEnrollment ? "Open enrollment" : "Invite only");
}
inline const char* charterHeading() { return "CHARTER"; }
inline std::string charterBody(const std::string& charter) {
    return isBlank(charter) ? std::string("No group charter provided.")
                            : charter;
}
/* Fee banner: only for non-members of open, fee-charging
 * groups (previously a bare text line shown whenever fee
 * confirmation was pending). */
inline bool feeBannerVisible(bool isMember, bool openEnrollment,
                             int64_t membershipFee) {
    return !isMember && openEnrollment && membershipFee > 0;
}
inline std::string feeBannerText(bool needsFeeConfirmation,
                                 const std::string& name,
                                 int64_t membershipFee) {
    if (needsFeeConfirmation)
        return "Confirm joining " + name + " for L$" +
               std::to_string(membershipFee) +
               ". Tap Confirm Join to proceed.";
    return "Joining this group charges a L$" +
           std::to_string(membershipFee) + " enrollment fee.";
}
enum class FeeTone { Tertiary, Primary }; /* icon tint */
inline FeeTone feeIconTone(bool needsFeeConfirmation) {
    return needsFeeConfirmation ? FeeTone::Tertiary : FeeTone::Primary;
}
/* Founder Profile: hidden while fee confirmation pends
 * and for a null founder; opens founder profile, closes
 * the group dialog, clears pending fee confirmation. */
inline bool founderButtonVisible(bool needsFeeConfirmation,
                                 bool founderIsNullUuid) {
    return !needsFeeConfirmation && !founderIsNullUuid;
}
inline std::string founderDisplayName(const std::string& knownName) {
    return isBlank(knownName) ? std::string("Founder") : knownName;
}
inline const char* founderButtonLabel() { return "Founder Profile"; }
/* Join label now always reads "Join Group" (+ fee). */
inline std::string joinLabel(int64_t membershipFee) {
    if (membershipFee > 0)
        return "Join Group (L$" + std::to_string(membershipFee) + ")";
    return "Join Group";
}
/* Action row is a wrapping FlowRow (was a plain Row):
 * Founder/member/join buttons wrap instead of squeezing
 * on narrow widths; every button keeps the 48 minimum. */
inline bool actionRowWraps() { return true; }
inline int searchResultActionMinHeightDp() { return kMinTargetDp; }

/* Qt objectName/testTag contract for the pending wiring
 * (tags asserted by PR #118 ProfileIntegrationTest). */
inline const std::vector<std::string>& testTags() {
    static const std::vector<std::string> tags = {
        "grid_search_place_dialog", "grid_search_place_teleport",
        "grid_search_place_owner_profile",
        "grid_search_event_dialog", "grid_search_event_teleport",
        "grid_search_event_host_profile",
        "grid_search_group_dialog", "grid_search_group_founder_profile",
        "grid_search_group_join", "grid_search_group_join_confirm",
        "grid_search_group_invite_only"};
    return tags;
}
/* Source-call contract asserted by the same test. */
inline const std::vector<std::string>& sourceCalls() {
    static const std::vector<std::string> calls = {
        "requestParcelInfo(", "requestEventInfo(",
        "requestGroupProfileAsync("};
    return calls;
}

inline bool planOk(int hostScope, int parcelTeleport, int dispatch,
                   int groupModal, int feeBanner, int founder,
                   int minTarget, int qtPending) {
    return hostScope && parcelTeleport && dispatch && groupModal &&
           feeBanner && founder && minTarget && qtPending;
}
} // namespace linkpoint::searchact
