/* SystemDialog.h — mirror cycle 470 (Linux).
 *
 * Android PR #236 (merge 5fd69719, head 083a8e6f)
 * unified the system-dialog sheet host and the shared
 * CSUB sub-view registry: one bottom-aligned overlay
 * queue for caution script permissions, region-restart
 * alerts, teleport offers, L$ payments, inventory /
 * social offers, standard script permissions,
 * simulator alerts and llDialog/llTextBox prompts
 * (priorities 0..7, DND/zen suppression with caution +
 * restart + payment bypass), an Auto-Pilot floating
 * chip, a ThemedSegmentedSubViewBar shared by the
 * 16 non-LCARS NavChrome packs (LCARS renders indented
 * spine sub-segments from the same registry), and the
 * 7-screen / 20-entry CSUB table in ViewerHost.
 *
 * Linux has no dialog / tab / shell surface in src/
 * yet (main / LoginDialog / SessionController only),
 * so the exact logic lands here Qt-free for the future
 * Qt6 wiring (D-C470-1..6 in
 * docs/C470-SYSTEM-DIALOG-PARAMETERS.md): a non-modal
 * bottom dock panel that never shrinks the Filament
 * viewport, QTabBar-style segmented sub-views with
 * mouse + keyboard, AT-SPI live regions. Never a copy
 * of Android touch sheets. Credits cycle-468
 * ShellChrome Chrome ids, notification_center /
 * script_dialogs harnesses (record models unchanged). */
#ifndef LINKPOINT_LINUX_SYSTEM_DIALOG_H
#define LINKPOINT_LINUX_SYSTEM_DIALOG_H

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "linkpoint_linux/ShellChrome.h"

namespace linkpoint {
namespace sysdialog {

inline constexpr const char* kMergeSha =
    "5fd69719fed396514aae5faebf14b782e68410cf";
inline constexpr const char* kHeadSha =
    "083a8e6f91df8ed906036fd533dda643af3e9c52";
inline constexpr const char* kParentSha =
    "12da24078d287e784c330c917ec89c7eb607b2d7";
inline constexpr int32_t kFiles = 13;
inline constexpr int32_t kAdditions = 1957;
inline constexpr int32_t kDeletions = 153;

inline std::string lowerAscii(std::string s) {
  for (char& c : s)
    c = static_cast<char>(
        std::tolower(static_cast<unsigned char>(c)));
  return s;
}
inline std::string upperAscii(std::string s) {
  for (char& c : s)
    c = static_cast<char>(
        std::toupper(static_cast<unsigned char>(c)));
  return s;
}
inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (!std::isspace(static_cast<unsigned char>(c)))
      return false;
  return true;
}
inline std::string ifBlank(const std::string& s,
                           const char* fallback) {
  return isBlank(s) ? std::string(fallback) : s;
}

/* ---- RegionRestartAlertDetector (exact) ---- */
inline constexpr std::array<const char*, 12>
    kRestartPatterns{
        "region restart", "region is restarting",
        "region will restart", "simulator is restarting",
        "simulator will restart", "will restart in",
        "restarting in", "restart for maintenance",
        "shutting down", "shut down in", "going down for",
        "rolling restart"};
enum class NotifKind : int32_t {
  SimulatorAlert, ScriptDialog, Other
};
enum class NotifStatus : int32_t { Unread, Dismissed, Read };
inline bool isRegionRestartMessage(
    const std::string& title, const std::string& body) {
  std::string combined =
      lowerAscii(title) + " " + lowerAscii(body);
  for (const char* p : kRestartPatterns)
    if (combined.find(p) != std::string::npos) return true;
  return false;
}
inline bool isRegionRestartAlert(NotifKind kind,
                                 const std::string& title,
                                 const std::string& body) {
  if (kind != NotifKind::SimulatorAlert) return false;
  return isRegionRestartMessage(title, body);
}

/* ---- SystemDialogMoment / queue builder (exact) ---- */
enum class MomentKind : int32_t {
  CautionScriptPermission = 0,
  RegionRestartAlert = 1,
  TeleportOffer = 2,
  PaymentPrompt = 3,
  InventoryOrSocialOffer = 4,
  ScriptPermission = 5,
  SimulatorAlert = 6,
  ScriptDialogPrompt = 7
};
inline constexpr int32_t priorityOf(MomentKind k) {
  return static_cast<int32_t>(k);
}
enum class OfferKind : int32_t {
  Lure, TeleportRequest, Friend, InventoryOffer,
  GroupInvitation
};
struct PermInput { std::string id; bool requiresCaution; };
struct AlertInput {
  std::string id; NotifKind kind; NotifStatus status;
  std::string title; std::string body;
};
struct OfferInput { std::string id; OfferKind kind; };
struct Moment { MomentKind kind; std::string id; };

/* Caution + restart + payment always surface (bypass
 * DND and zen); the rest only when !dnd && !zen.
 * Only UNREAD simulator alerts enter. Stable sort by
 * priority (Kotlin sortedBy), insertion order kept
 * inside one priority. */
inline std::vector<Moment> buildQueue(
    const std::vector<PermInput>& perms,
    const std::vector<AlertInput>& notifications,
    const std::vector<OfferInput>& offers,
    const std::optional<std::string>& paymentTarget,
    const std::vector<std::string>& dialogs,
    bool doNotDisturb, bool isZen = false) {
  std::vector<Moment> out;
  for (const auto& p : perms)
    if (p.requiresCaution)
      out.push_back(
          {MomentKind::CautionScriptPermission, p.id});
  std::vector<AlertInput> general;
  for (const auto& n : notifications) {
    if (n.kind != NotifKind::SimulatorAlert ||
        n.status != NotifStatus::Unread)
      continue;
    if (isRegionRestartAlert(n.kind, n.title, n.body))
      out.push_back({MomentKind::RegionRestartAlert, n.id});
    else
      general.push_back(n);
  }
  if (paymentTarget)
    out.push_back({MomentKind::PaymentPrompt, *paymentTarget});
  if (!doNotDisturb && !isZen) {
    for (const auto& o : offers)
      if (o.kind == OfferKind::Lure ||
          o.kind == OfferKind::TeleportRequest)
        out.push_back({MomentKind::TeleportOffer, o.id});
    for (const auto& o : offers)
      if (o.kind != OfferKind::Lure &&
          o.kind != OfferKind::TeleportRequest)
        out.push_back(
            {MomentKind::InventoryOrSocialOffer, o.id});
    for (const auto& p : perms)
      if (!p.requiresCaution)
        out.push_back({MomentKind::ScriptPermission, p.id});
    for (const auto& n : general)
      out.push_back({MomentKind::SimulatorAlert, n.id});
    for (const auto& d : dialogs)
      out.push_back({MomentKind::ScriptDialogPrompt, d});
  }
  std::stable_sort(out.begin(), out.end(),
                   [](const Moment& a, const Moment& b) {
                     return priorityOf(a.kind) <
                            priorityOf(b.kind);
                   });
  return out;
}
/* Host renders queue.firstOrNull() only; empty = no
 * sheet, viewport untouched. Caution renders the
 * pre-existing ScriptCautionModal, payment the
 * LindenPaymentModal (renderPaymentModal seam). */
enum class HostRender : int32_t {
  None, CautionModal, PaymentModal, Sheet
};
inline HostRender hostRender(
    const std::vector<Moment>& queue) {
  if (queue.empty()) return HostRender::None;
  if (queue.front().kind ==
      MomentKind::CautionScriptPermission)
    return HostRender::CautionModal;
  if (queue.front().kind == MomentKind::PaymentPrompt)
    return HostRender::PaymentModal;
  return HostRender::Sheet;
}

/* ---- Sheet container geometry (exact dp) ---- */
struct SheetPlan {
  int32_t maxWidthDp = 560, maxHeightDp = 420;
  int32_t padH = 16, padV = 14, spacingDp = 10;
  int32_t cornerDp; /* max(16, layout.cornerLarge) */
  int32_t borderMilliDp = 1500;
  bool urgentAccentPrimary; /* else secondary */
  int32_t tonalDp = 8, shadowDp = 12;
  int32_t iconDp = 20, headerSpacingDp = 8;
  bool queueBadge; /* queueSize > 1 */
  std::string queueCounter; /* "1 OF %1$d" */
  int32_t closeMinHeightDp = 48;
  const char* hostTag = "system_dialog_sheet_host";
  const char* badgeTag = "system_dialog_queue_badge";
  const char* closeTag = "system_dialog_close";
  const char* closeLabel = "CLOSE";
};
inline SheetPlan sheetPlan(int32_t cornerLargeDp,
                           int32_t queueSize, bool urgent) {
  SheetPlan p;
  p.cornerDp = std::max(16, cornerLargeDp);
  p.urgentAccentPrimary = urgent;
  p.queueBadge = queueSize > 1;
  if (p.queueBadge)
    p.queueCounter =
        "1 OF " + std::to_string(queueSize);
  return p;
}
inline std::string categoryHeader(
    const std::string& label) {
  return upperAscii(label); /* 0.8sp, Bold, 1 line */
}

/* ---- Per-moment sheet content plans ---- */
enum class LiveRegion : int32_t { None, Polite, Assertive };
enum class CloseAction : int32_t {
  DismissNotification, DeclineOffer, DenyPermission,
  DismissDialog
};
struct ContentPlan {
  const char* category;
  const char* icon;
  const char* sheetTag;
  bool urgent;
  LiveRegion live;
  CloseAction close;
};
inline ContentPlan restartPlan() {
  return {"ESTATE MESSAGE", "Warning", "region_restart_sheet",
          true, LiveRegion::Assertive,
          CloseAction::DismissNotification};
}
inline ContentPlan simulatorPlan(bool senderIsObject,
                                 bool modal) {
  return {senderIsObject ? "OBJECT ALERT"
                          : "SIMULATOR ALERT",
          "NotificationsActive", "simulator_alert_sheet",
          modal, LiveRegion::Polite,
          CloseAction::DismissNotification};
}
inline ContentPlan offerPlan(OfferKind k, bool isTaskOffer) {
  const char* cat = "INVENTORY OFFER";
  const char* icon = "Inventory2";
  bool urgent = false;
  switch (k) {
    case OfferKind::Lure:
      cat = "TELEPORT LURE"; icon = "Place"; urgent = true;
      break;
    case OfferKind::TeleportRequest:
      cat = "TELEPORT REQUEST"; icon = "Place";
      urgent = true; break;
    case OfferKind::Friend:
      cat = "FRIENDSHIP OFFER"; icon = "Groups"; break;
    case OfferKind::InventoryOffer:
      cat = isTaskOffer ? "OBJECT INVENTORY OFFER"
                        : "INVENTORY OFFER";
      break;
    case OfferKind::GroupInvitation:
      cat = "GROUP INVITATION"; icon = "Groups"; break;
  }
  return {cat, icon, "pending_offers_banner", urgent,
          LiveRegion::Polite, CloseAction::DeclineOffer};
}
inline ContentPlan scriptPermPlan() {
  return {"SCRIPT PERMISSION", "Security",
          "script_permission_banner", false,
          LiveRegion::Assertive,
          CloseAction::DenyPermission};
}
inline ContentPlan scriptDialogPlan(bool isTextBox) {
  return {isTextBox ? "SCRIPT TEXT BOX" : "SCRIPT DIALOG",
          "Terminal", "script_dialog_card", false,
          LiveRegion::None, CloseAction::DismissDialog};
}

/* Restart sheet text/actions. Teleport-home also
 * dismisses the notification; stay/dismiss only
 * dismiss. Notification-center card mirrors the same
 * three actions (notif_region_restart_* tags). */
inline std::string restartHeadline(
    const std::string& title) {
  return ifBlank(title, "Region restart warning");
}
inline std::string restartAnnouncement(
    const std::string& title, const std::string& body) {
  return "Estate message: " + restartHeadline(title) +
         ". " + body;
}
inline constexpr std::array<const char*, 3>
    kRestartActions{"TELEPORT HOME", "STAY", "DISMISS"};
inline constexpr std::array<const char*, 3>
    kRestartTags{"region_restart_teleport_home",
                 "region_restart_stay",
                 "region_restart_dismiss"};
inline constexpr std::array<const char*, 3>
    kRestartNotifTags{"notif_region_restart_teleport_home",
                      "notif_region_restart_stay",
                      "notif_region_restart_dismiss"};

/* Offer sheet logic. */
inline std::string displaySender(bool hideNames,
                                 OfferKind k,
                                 const std::string& fromName) {
  if (hideNames && k != OfferKind::InventoryOffer)
    return "A resident";
  return ifBlank(fromName, "\xE2\x80\x94"); /* em dash */
}
inline bool hideNamesPlan(bool rlvaEnabled,
                          bool canShowNames) {
  return rlvaEnabled && !canShowNames;
}
inline bool lureBlockedPlan(bool rlvaEnabled, OfferKind k,
                            bool canAcceptLure) {
  return rlvaEnabled && k == OfferKind::Lure &&
         !canAcceptLure;
}
inline bool blockableSender(OfferKind k, bool senderIsZero,
                            bool senderIsSelf) {
  if (k == OfferKind::GroupInvitation) return false;
  return !senderIsZero && !senderIsSelf;
}
inline std::string offerAcceptLabel(OfferKind k,
                                    int64_t membershipFee) {
  switch (k) {
    case OfferKind::GroupInvitation:
      return membershipFee > 0
                 ? "Pay L$" +
                       std::to_string(membershipFee) +
                       " & Join"
                 : "Join Group";
    case OfferKind::TeleportRequest: return "Send Teleport";
    case OfferKind::Lure: return "Teleport";
    default: return "Accept";
  }
}
inline const char* offerWhat(OfferKind k) {
  switch (k) {
    case OfferKind::Lure: return "offered a teleport";
    case OfferKind::TeleportRequest:
      return "requested a teleport";
    default: return "sent a friend request";
  }
}
inline std::string groupFeeBadge(int64_t fee) {
  return fee > 0 ? "Enrollment fee: L$" +
                       std::to_string(fee) +
                       " (charged upon joining)"
                 : "Enrollment fee: L$0 (Free to join)";
}
inline constexpr const char* kLureRlvaBlocked =
    "Blocked by active RLVa @tplure restriction.";
inline constexpr std::array<const char*, 3> kOfferTags{
    "offer_accept_button", "offer_decline_button",
    "offer_block_button"};
/* Block = decline + muteEntity(isObject=isTaskOffer). */

/* Script permission / dialog sheet logic. */
inline std::string permObjectLabel(
    const std::string& objectName) {
  return ifBlank(objectName, "Scripted Object");
}
inline std::string permOwnerLabel(
    const std::string& objectOwner) {
  return ifBlank(objectOwner, "Unknown");
}
inline std::string permAnnouncement(
    const std::string& objectName,
    const std::string& objectOwner,
    const std::string& permsLabel) {
  return "Script permission request from " +
         permObjectLabel(objectName) + ", owner " +
         permOwnerLabel(objectOwner) + ". Requests: " +
         permsLabel;
}
inline std::string dialogObjectLabel(
    const std::string& objectName) {
  return ifBlank(objectName, "Object");
}
inline bool objectMutedPlan(bool idMuted, bool nameMuted) {
  return idMuted || nameMuted; /* BY_NAME ignore-case */
}
inline bool ownerBlockable(bool ownerIsZero,
                           bool ownerIsSelf,
                           bool hasOwnerId) {
  return hasOwnerId && !ownerIsZero && !ownerIsSelf;
}
inline bool textboxSubmitEnabled(
    const std::string& typed) {
  return !typed.empty();
}
/* Typed text clears only when answerDialogText
 * returns true (both IME Send and Submit). */
inline std::string textboxAfterAnswer(
    const std::string& typed, bool answered) {
  return answered ? std::string() : typed;
}
inline constexpr std::array<const char*, 4>
    kScriptDialogTags{"script_dialog_textbox_input",
                      "script_dialog_textbox_submit",
                      "script_dialog_block_object",
                      "script_dialog_block_owner"};
inline constexpr const char* kScriptDialogIgnoreTag =
    "script_dialog_ignore";

/* ---- AutoPilotFloatingChip (exact) ---- */
enum class AutoPilotKind : int32_t {
  Idle, Following, WalkingTo
};
inline bool chipVisible(AutoPilotKind k) {
  return k != AutoPilotKind::Idle;
}
inline std::string chipLabel(AutoPilotKind k,
                             const std::string& name,
                             double distanceMeters) {
  if (k == AutoPilotKind::Idle) return "";
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.1f", distanceMeters);
  return std::string(k == AutoPilotKind::Following
                         ? "Following "
                         : "Walking to ") +
         name + " \xC2\xB7 " + buf + " m";
}
struct ChipPlan {
  int32_t padH = 12, padV = 8, maxWidthDp = 420;
  int32_t containerAlphaMilli = 940;
  int32_t borderMilliDp = 1000, borderAlphaMilli = 550;
  int32_t tonalDp = 6, shadowDp = 6, iconDp = 18;
  int32_t rowPadStart = 14, rowPadEnd = 6;
  int32_t rowPadV = 4, spacingDp = 8;
  int32_t stopMinHeightDp = 48, stopIconDp = 16;
  const char* tag = "autopilot_status_banner";
  const char* stopTag = "autopilot_stop_button";
};
/* Root mounts chip TopCenter only when !zen and tab
 * != PEOPLE; sheet host BottomCenter always (isZen
 * passed through); inline OffersBanner /
 * ScriptPermissionBanner / ScriptDialogCard removed
 * from activeContent; movableContentOf kept. */
inline bool rootChipMounted(bool isZen, bool tabIsPeople) {
  return !isZen && !tabIsPeople;
}

/* ---- CSUB registry (exact table) ---- */
struct SubViewEntry {
  const char* id; const char* label;
  const char* shortLabel; const char* code;
};
struct ScreenDef {
  const char* screen;
  std::vector<SubViewEntry> entries;
};
inline const std::vector<ScreenDef>& csubTable() {
  static const std::vector<ScreenDef> t = {
      {"CHAT",
       {{"local", "Local", "LOC", "01"},
        {"im", "Messages", "IM", "02"},
        {"group", "Groups", "GRP", "03"}}},
      {"PEOPLE",
       {{"all", "All Friends", "ALL", "01"},
        {"online", "Online", "ONL", "02"},
        {"offline", "Offline", "OFF", "03"}}},
      {"RADAR",
       {{"nearby", "Nearby", "NBY", "01"},
        {"friends", "Friends", "FRD", "02"}}},
      {"MAP",
       {{"region", "Region", "REG", "01"},
        {"landmarks", "Landmarks", "LMK", "02"}}},
      {"WORLD",
       {{"cam", "Camera", "CAM", "01"},
        {"gfx", "Graphics", "GFX", "02"}}},
      {"OUTFITS",
       {{"outfits", "Outfits", "WORN", "01"},
        {"shape", "Body Shape", "SHP", "02"}}},
      {"BUILD",
       {{"create", "Create", "NEW", "01"},
        {"object", "Object", "OBJ", "02"},
        {"permissions", "Perms", "PRM", "03"},
        {"shape", "Shape", "SHP", "04"},
        {"texture", "Texture", "TEX", "05"},
        {"contents", "Contents", "CNT", "06"}}}};
  return t;
}
inline constexpr int32_t kCsubScreens = 7;
inline constexpr int32_t kCsubEntries = 20;

/* ScreenSubViewRegistry semantics exact: keys
 * uppercased; unknown screen entries empty; unknown
 * id for a known screen ignored; unknown SCREEN
 * select is stored (definitions[key] == null passes
 * the guard); same-value select is a no-op; active
 * falls back to first entry / empty; reset restores
 * first-entry defaults. ViewerHost owns one instance
 * (host.subViews) and resets it at 3 teardown sites
 * (disconnect / logout / session reset). */
class SubViewRegistry {
 public:
  SubViewRegistry() { reset(); }
  std::vector<SubViewEntry> entriesFor(
      const std::string& screenKey) const {
    std::string key = upperAscii(screenKey);
    for (const auto& s : csubTable())
      if (key == s.screen) return s.entries;
    return {};
  }
  std::string activeSubView(
      const std::string& screenKey) const {
    std::string key = upperAscii(screenKey);
    auto entries = entriesFor(key);
    auto it = active_.find(key);
    if (it != active_.end() &&
        (entries.empty() ||
         std::any_of(entries.begin(), entries.end(),
                     [&](const SubViewEntry& e) {
                       return it->second == e.id;
                     })))
      return it->second;
    return entries.empty() ? std::string()
                           : entries.front().id;
  }
  /* Returns true when state changed (StateFlow
   * conflation observable). */
  bool select(const std::string& screenKey,
              const std::string& subViewId) {
    std::string key = upperAscii(screenKey);
    bool known = false;
    for (const auto& s : csubTable())
      if (key == s.screen) {
        known = true;
        bool ok = false;
        for (const auto& e : s.entries)
          if (subViewId == e.id) ok = true;
        if (!ok) return false;
      }
    (void)known;
    auto it = active_.find(key);
    if (it != active_.end() && it->second == subViewId)
      return false;
    active_[key] = subViewId;
    return true;
  }
  void reset() {
    active_.clear();
    for (const auto& s : csubTable())
      if (!s.entries.empty())
        active_[s.screen] = s.entries.front().id;
  }
  const std::map<std::string, std::string>& active()
      const {
    return active_;
  }

 private:
  std::map<std::string, std::string> active_;
};

/* Screen wiring (exact ids/tags). */
inline constexpr std::array<const char*, 3> kChatTags{
    "chat_tab_local", "chat_tab_messages",
    "chat_tab_groups"};
inline constexpr std::array<const char*, 3> kChatBadgeTags{
    "chat_tab_local_badge", "chat_tab_messages_badge",
    "chat_tab_groups_badge"};
inline std::string peopleTag(const std::string& id) {
  return "people_tab_" + id;
}
inline std::string radarTag(const std::string& id) {
  return "radar_tab_" + id;
}
inline std::string buildTag(const std::string& id) {
  return "build_tab_" + id;
}
inline std::string outfitsTag(const std::string& id) {
  return id == "outfits" ? "outfits_tab_outfits"
                         : "outfits_tab_shape";
}
/* People filter: online -> online==true, offline ->
 * online!=true, else all. Radar friends filter by
 * friend-id set. Chat: target -> im, groupTarget ->
 * group, requestedMode coerce 0..2 (1 im, 2 group,
 * else local); selecting local marks local read.
 * World: gfx -> QUICK_PREFS tool, cam clears it;
 * tool NONE while gfx reselects cam. Build: entries
 * rebuilt from availableTabs (id lowercase name,
 * shortLabel label.take(3).upper, code 0<idx+1>),
 * scrollable=true, initialTab fallback first. */
inline const char* chatModeId(int32_t requestedMode) {
  int32_t m = std::max(0, std::min(2, requestedMode));
  return m == 1 ? "im" : (m == 2 ? "group" : "local");
}
inline const char* peopleEmptyText(
    const std::string& active) {
  if (active == "online")
    return "No friends online right now.";
  if (active == "offline")
    return "No offline friends.";
  return "The grid sent no friends list.";
}

/* ---- ThemedSegmentedSubViewBar (exact) ---- */
using Chrome = shellchrome::Chrome;
enum class BarShape : int32_t {
  Rectangle, ExtraSmall, Circle, RoundedMedium,
  RoundedSmall
};
enum class BarColor : int32_t {
  Background, SurfaceContainerHighest,
  SurfaceContainerLow80, Surface, SurfaceContainerLow,
  Primary, PrimaryContainer, SecondaryContainer
};
enum class BarBorder : int32_t {
  Primary65, Primary50, Specular28, Outline15,
  OutlineVariant
};
inline bool barVisible(int32_t entryCount, Chrome chrome,
                       bool hideOnLcars = true) {
  if (entryCount == 0) return false;
  if (hideOnLcars && chrome == Chrome::LcarsSplitFrame)
    return false;
  return true;
}
inline bool barScrollableDefault(int32_t entryCount) {
  return entryCount > 3;
}
inline BarShape containerShape(Chrome c) {
  switch (c) {
    case Chrome::BottomTerminal: case Chrome::PipBoy:
    case Chrome::Win95Classic: case Chrome::WinampClassic:
    case Chrome::TopPivot: case Chrome::BottomEditorial:
      return BarShape::Rectangle;
    case Chrome::StargateCommand: case Chrome::LeftRail:
      return BarShape::ExtraSmall;
    case Chrome::LiquidGlass: case Chrome::M3Expressive:
    case Chrome::OrbitalHud: case Chrome::FrutigerAero:
    case Chrome::MacAqua:
      return BarShape::Circle;
    default: return BarShape::RoundedMedium;
  }
}
inline BarShape segmentShape(Chrome c) {
  BarShape s = containerShape(c);
  return s == BarShape::RoundedMedium
             ? BarShape::RoundedSmall
             : s;
}
inline BarColor containerColor(Chrome c) {
  switch (c) {
    case Chrome::PipBoy: case Chrome::BottomTerminal:
      return BarColor::Background;
    case Chrome::WinampClassic: case Chrome::Win95Classic:
      return BarColor::SurfaceContainerHighest;
    case Chrome::LiquidGlass: case Chrome::FrutigerAero:
    case Chrome::PspXmb:
      return BarColor::SurfaceContainerLow80;
    case Chrome::TopPivot: case Chrome::BottomEditorial:
      return BarColor::Surface;
    default: return BarColor::SurfaceContainerLow;
  }
}
inline BarBorder containerBorder(Chrome c) {
  switch (c) {
    case Chrome::PipBoy: case Chrome::BottomTerminal:
      return BarBorder::Primary65;
    case Chrome::StargateCommand:
      return BarBorder::Primary50;
    case Chrome::LiquidGlass: case Chrome::FrutigerAero:
      return BarBorder::Specular28;
    case Chrome::Win95Classic: case Chrome::WinampClassic:
      return BarBorder::Outline15;
    default: return BarBorder::OutlineVariant;
  }
}
inline BarColor activeBg(Chrome c) {
  switch (c) {
    case Chrome::PipBoy: case Chrome::BottomTerminal:
    case Chrome::Win95Classic:
      return BarColor::Primary;
    case Chrome::M3Expressive: case Chrome::LiquidGlass:
    case Chrome::OrbitalHud: case Chrome::FrutigerAero:
    case Chrome::MacAqua:
      return BarColor::PrimaryContainer;
    default: return BarColor::SecondaryContainer;
  }
}
/* Selected segment extra 1dp primary border only on
 * TOP_PIVOT / BOTTOM_EDITORIAL. Inactive fg is
 * onSurfaceVariant contrast-ensured to WCAG AA;
 * active fg via activeAccentForeground. */
inline bool selectedExtraBorder(Chrome c, bool selected) {
  return selected && (c == Chrome::TopPivot ||
                      c == Chrome::BottomEditorial);
}
struct BarPlan {
  int32_t padH = 8, padV = 4, rowPad = 4, spacing = 4;
  int32_t itemPadH = 10, itemPadV = 6, itemSpacing = 6;
  int32_t minHeightDp = 48, scrollMinWidthDp = 64;
  const char* tag = "themed_segmented_subview_bar";
};
inline std::string defaultSubViewTag(
    const std::string& id) {
  return "subview_tab_" + id;
}
inline std::string displayLabel(const std::string& label,
                                bool uppercaseHeaders) {
  return uppercaseHeaders ? upperAscii(label) : label;
}
inline int32_t labelLetterSpacingMilliSp(
    bool uppercaseHeaders) {
  return uppercaseHeaders ? 800 : 0;
}
inline bool badgeShown(int32_t badgeCount) {
  return badgeCount > 0;
}

/* LCARS indented spine sub-segments (Root): key is
 * OUTFITS for MORE+OUTFITS subscreen, BUILD for
 * WORLD+BUILD_STUDIO tool, else the tab name. */
inline std::string lcarsSubViewKey(
    const std::string& tabName, bool moreOutfits,
    bool worldBuildStudio) {
  if (moreOutfits) return "OUTFITS";
  if (worldBuildStudio) return "BUILD";
  return tabName;
}
struct LcarsSegPlan {
  int32_t indentStartDp = 10, spacingDp = 3;
  int32_t minWidthDp = 48, minHeightDp = 48;
  int32_t cornerStartDp = 2, cornerEndDp = 14;
  int32_t padH = 6, padV = 4, labelSp = 9;
};
inline std::string lcarsGroupTag(
    const std::string& key) {
  return "lcars_subview_group_" + lowerAscii(key);
}
inline std::string lcarsSegTag(const std::string& key,
                               const std::string& id) {
  return "lcars_subview_" + lowerAscii(key) + "_" + id;
}

/* New strings (13, exact). */
inline constexpr std::array<std::pair<const char*,
                                      const char*>, 13>
    kNewStrings{{
        {"system_dialog_queue_counter", "1 OF %1$d"},
        {"system_dialog_close", "CLOSE"},
        {"region_restart_teleport_home", "TELEPORT HOME"},
        {"region_restart_stay", "STAY"},
        {"region_restart_dismiss", "DISMISS"},
        {"system_dialog_offer_from", "From: %1$s"},
        {"system_dialog_offer_from_task",
         "From: %1$s (scripted object)"},
        {"system_dialog_group_invited_by",
         "Invited by %1$s"},
        {"system_dialog_offer_sender_action", "%1$s %2$s"},
        {"system_dialog_lure_rlva_blocked",
         "Blocked by active RLVa @tplure restriction."},
        {"system_dialog_offer_decline", "Decline"},
        {"system_dialog_offer_block", "Block"},
        {"system_dialog_script_owner", "Owner: %1$s"},
    }};

/* C ABI plan gate (D-C470-1..6 all required). */
inline bool planOk(int32_t queue, int32_t detector,
                   int32_t sheet, int32_t csub,
                   int32_t bar, int32_t wiring,
                   int32_t desktop,
                   int32_t noAndroidCopy) {
  return queue && detector && sheet && csub && bar &&
         wiring && desktop && noAndroidCopy;
}

}  // namespace sysdialog
}  // namespace linkpoint

#endif
