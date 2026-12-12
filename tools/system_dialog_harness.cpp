/* Mirror cycle 470: PR #236 SystemDialog sheet host
 * + CSUB registry. Qt-free contract checks only. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/SystemDialog.h"
using namespace linkpoint::sysdialog;
static int ok = 0, fail = 0;
static void ck(const std::string& n, bool c) {
  if (c) { ++ok; printf("[ok] %s\n", n.c_str()); }
  else { ++fail; printf("[FAIL] %s\n", n.c_str()); }
}
static std::string readf(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& s, const std::string& n) {
  return s.find(n) != std::string::npos;
}

int main() {
  ck("files 13", kFiles == 13);
  ck("additions 1957", kAdditions == 1957);
  ck("deletions 153", kDeletions == 153);
  ck("merge sha", std::string(kMergeSha) ==
     "5fd69719fed396514aae5faebf14b782e68410cf");
  ck("head sha", std::string(kHeadSha) ==
     "083a8e6f91df8ed906036fd533dda643af3e9c52");
  ck("parent sha", std::string(kParentSha) ==
     "12da24078d287e784c330c917ec89c7eb607b2d7");

  /* detector: Android test vectors + patterns */
  ck("patterns 12", kRestartPatterns.size() == 12);
  ck("restart will restart in", isRegionRestartAlert(
     NotifKind::SimulatorAlert, "Simulator Alert",
     "Da Boom will restart in 2 minutes for maintenance."));
  ck("restart is restarting", isRegionRestartAlert(
     NotifKind::SimulatorAlert, "Simulator Alert",
     "This region is restarting in 5 minutes."));
  ck("restart shutting down", isRegionRestartAlert(
     NotifKind::SimulatorAlert, "Simulator Alert",
     "Simulator is shutting down for rolling restart."));
  ck("welcome not restart", !isRegionRestartAlert(
     NotifKind::SimulatorAlert, "Simulator Alert",
     "Welcome to Da Boom! Enjoy your stay."));
  ck("wrong kind not restart", !isRegionRestartAlert(
     NotifKind::ScriptDialog, "Simulator Alert",
     "Region restart in 2 minutes"));
  for (const char* p : kRestartPatterns)
    ck(std::string("pattern ") + p,
       isRegionRestartMessage("", std::string("x ") + p));
  ck("detector case-insensitive", isRegionRestartMessage(
     "REGION RESTART", ""));
  ck("detector title+body join",
     isRegionRestartMessage("Region", "restart soon"));

  /* queue: Android test vector (8 moments) */
  std::vector<PermInput> perms = {{"normal", false},
                                  {"caution", true}};
  std::vector<AlertInput> alerts = {
      {"general", NotifKind::SimulatorAlert,
       NotifStatus::Unread, "Simulator Alert",
       "Parcel music stream updated."},
      {"old", NotifKind::SimulatorAlert,
       NotifStatus::Dismissed, "Simulator Alert",
       "Region restart in 1 minute."},
      {"restart", NotifKind::SimulatorAlert,
       NotifStatus::Unread, "Simulator Alert",
       "Da Boom will restart in 2 minutes."}};
  std::vector<OfferInput> offers = {
      {"inv", OfferKind::InventoryOffer},
      {"lure", OfferKind::Lure}};
  auto q = buildQueue(perms, alerts, offers,
                      std::string("pay"), {"dlg"},
                      false, false);
  ck("queue size 8", q.size() == 8);
  const MomentKind want[8] = {
      MomentKind::CautionScriptPermission,
      MomentKind::RegionRestartAlert,
      MomentKind::TeleportOffer, MomentKind::PaymentPrompt,
      MomentKind::InventoryOrSocialOffer,
      MomentKind::ScriptPermission,
      MomentKind::SimulatorAlert,
      MomentKind::ScriptDialogPrompt};
  for (int i = 0; i < 8; ++i)
    ck("queue order " + std::to_string(i),
       q[i].kind == want[i] && priorityOf(q[i].kind) == i);
  ck("host caution modal",
     hostRender(q) == HostRender::CautionModal);

  /* DND + zen suppression (Android vector: 3 left) */
  auto qd = buildQueue(perms, alerts, offers,
                       std::string("pay"), {"dlg"},
                       true, false);
  ck("dnd size 3", qd.size() == 3);
  ck("dnd caution first",
     qd[0].kind == MomentKind::CautionScriptPermission);
  ck("dnd restart second",
     qd[1].kind == MomentKind::RegionRestartAlert);
  ck("dnd payment third",
     qd[2].kind == MomentKind::PaymentPrompt);
  auto qz = buildQueue(perms, alerts, offers,
                       std::string("pay"), {"dlg"},
                       false, true);
  ck("zen same as dnd", qz.size() == 3);
  ck("empty queue none",
     hostRender(buildQueue({}, {}, {}, std::nullopt, {},
                           false)) == HostRender::None);
  auto qp = buildQueue({}, {}, {}, std::string("pay"), {},
                       true, true);
  ck("payment bypass alone",
     qp.size() == 1 &&
     hostRender(qp) == HostRender::PaymentModal);
  /* stable order inside priority; read alerts excluded */
  std::vector<OfferInput> many = {
      {"a", OfferKind::Friend}, {"b", OfferKind::Lure},
      {"c", OfferKind::GroupInvitation},
      {"d", OfferKind::TeleportRequest}};
  auto qs = buildQueue({}, {}, many, std::nullopt, {},
                       false);
  ck("stable teleport order",
     qs[0].id == "b" && qs[1].id == "d" &&
     qs[2].id == "a" && qs[3].id == "c");
  ck("sheet render", hostRender(qs) == HostRender::Sheet);

  /* sheet container */
  auto sp = sheetPlan(12, 1, true);
  ck("sheet corner floor 16", sp.cornerDp == 16);
  ck("sheet corner large wins",
     sheetPlan(24, 1, false).cornerDp == 24);
  ck("sheet geometry", sp.maxWidthDp == 560 &&
     sp.maxHeightDp == 420 && sp.padH == 16 &&
     sp.padV == 14 && sp.spacingDp == 10 &&
     sp.borderMilliDp == 1500 && sp.tonalDp == 8 &&
     sp.shadowDp == 12 && sp.closeMinHeightDp == 48);
  ck("sheet urgent accent", sp.urgentAccentPrimary &&
     !sheetPlan(16, 1, false).urgentAccentPrimary);
  ck("queue badge hidden at 1", !sp.queueBadge);
  auto sp3 = sheetPlan(16, 3, false);
  ck("queue badge counter", sp3.queueBadge &&
     sp3.queueCounter == "1 OF 3");
  ck("category header upper",
     categoryHeader("Estate message") == "ESTATE MESSAGE");
  ck("sheet tags", std::string(sp.hostTag) ==
     "system_dialog_sheet_host" &&
     std::string(sp.closeLabel) == "CLOSE");

  /* content plans */
  auto rp = restartPlan();
  ck("restart plan", std::string(rp.category) ==
     "ESTATE MESSAGE" && rp.urgent &&
     rp.live == LiveRegion::Assertive &&
     rp.close == CloseAction::DismissNotification &&
     std::string(rp.sheetTag) == "region_restart_sheet");
  ck("restart headline fallback",
     restartHeadline("  ") == "Region restart warning" &&
     restartHeadline("Heads up") == "Heads up");
  ck("restart announcement", restartAnnouncement(
     "", "Body.") ==
     "Estate message: Region restart warning. Body.");
  ck("restart actions", std::string(kRestartActions[0]) ==
     "TELEPORT HOME" &&
     std::string(kRestartTags[2]) == "region_restart_dismiss" &&
     std::string(kRestartNotifTags[0]) ==
     "notif_region_restart_teleport_home");
  ck("sim object alert", std::string(
     simulatorPlan(true, false).category) == "OBJECT ALERT");
  ck("sim alert modal urgent",
     simulatorPlan(false, true).urgent &&
     !simulatorPlan(false, false).urgent &&
     simulatorPlan(false, false).live == LiveRegion::Polite);
  ck("offer lure plan", std::string(
     offerPlan(OfferKind::Lure, false).category) ==
     "TELEPORT LURE" && offerPlan(OfferKind::Lure, false).urgent);
  ck("offer task plan", std::string(
     offerPlan(OfferKind::InventoryOffer, true).category) ==
     "OBJECT INVENTORY OFFER");
  ck("offer close declines",
     offerPlan(OfferKind::Friend, false).close ==
     CloseAction::DeclineOffer);
  ck("perm plan deny close",
     scriptPermPlan().close == CloseAction::DenyPermission &&
     scriptPermPlan().live == LiveRegion::Assertive);
  ck("dialog plan textbox", std::string(
     scriptDialogPlan(true).category) == "SCRIPT TEXT BOX" &&
     std::string(scriptDialogPlan(false).category) ==
     "SCRIPT DIALOG");

  /* offer logic */
  ck("hide names resident",
     displaySender(true, OfferKind::Lure, "Alex") ==
     "A resident");
  ck("hide names inventory excepted",
     displaySender(true, OfferKind::InventoryOffer, "Shop") ==
     "Shop");
  ck("blank sender dash",
     displaySender(false, OfferKind::Friend, "") ==
     "\xE2\x80\x94");
  ck("hide plan", hideNamesPlan(true, false) &&
     !hideNamesPlan(true, true) && !hideNamesPlan(false, false));
  ck("lure blocked plan",
     lureBlockedPlan(true, OfferKind::Lure, false) &&
     !lureBlockedPlan(true, OfferKind::Friend, false) &&
     !lureBlockedPlan(false, OfferKind::Lure, false));
  ck("blockable", blockableSender(OfferKind::Lure, false,
     false) && !blockableSender(OfferKind::GroupInvitation,
     false, false) &&
     !blockableSender(OfferKind::Lure, true, false) &&
     !blockableSender(OfferKind::Lure, false, true));
  ck("accept labels",
     offerAcceptLabel(OfferKind::Lure, 0) == "Teleport" &&
     offerAcceptLabel(OfferKind::TeleportRequest, 0) ==
     "Send Teleport" &&
     offerAcceptLabel(OfferKind::Friend, 0) == "Accept" &&
     offerAcceptLabel(OfferKind::GroupInvitation, 0) ==
     "Join Group" &&
     offerAcceptLabel(OfferKind::GroupInvitation, 50) ==
     "Pay L$50 & Join");
  ck("offer what", std::string(offerWhat(OfferKind::Lure)) ==
     "offered a teleport" &&
     std::string(offerWhat(OfferKind::Friend)) ==
     "sent a friend request");
  ck("fee badge", groupFeeBadge(0) ==
     "Enrollment fee: L$0 (Free to join)" &&
     groupFeeBadge(25) ==
     "Enrollment fee: L$25 (charged upon joining)");
  ck("lure blocked string", std::string(kLureRlvaBlocked) ==
     "Blocked by active RLVa @tplure restriction.");

  /* script perm/dialog logic */
  ck("perm fallbacks", permObjectLabel("") ==
     "Scripted Object" && permOwnerLabel("") == "Unknown");
  ck("perm announcement", permAnnouncement("Vendor", "Owner",
     "Debit") == "Script permission request from Vendor, "
     "owner Owner. Requests: Debit");
  ck("dialog fallback", dialogObjectLabel("") == "Object");
  ck("object muted", objectMutedPlan(true, false) &&
     objectMutedPlan(false, true) &&
     !objectMutedPlan(false, false));
  ck("owner blockable", ownerBlockable(false, false, true) &&
     !ownerBlockable(true, false, true) &&
     !ownerBlockable(false, true, true) &&
     !ownerBlockable(false, false, false));
  ck("textbox enabled", !textboxSubmitEnabled("") &&
     textboxSubmitEnabled("x"));
  ck("textbox clears on answer",
     textboxAfterAnswer("hi", true).empty() &&
     textboxAfterAnswer("hi", false) == "hi");

  /* autopilot chip */
  ck("chip idle hidden", !chipVisible(AutoPilotKind::Idle) &&
     chipLabel(AutoPilotKind::Idle, "x", 1).empty());
  ck("chip following", chipLabel(AutoPilotKind::Following,
     "Alex", 3.26) == "Following Alex \xC2\xB7 3.3 m");
  ck("chip walking", chipLabel(AutoPilotKind::WalkingTo,
     "Plaza", 10.0) == "Walking to Plaza \xC2\xB7 10.0 m");
  ChipPlan cp;
  ck("chip geometry", cp.maxWidthDp == 420 &&
     cp.containerAlphaMilli == 940 && cp.iconDp == 18 &&
     cp.stopMinHeightDp == 48 &&
     std::string(cp.tag) == "autopilot_status_banner");
  ck("root chip mount", rootChipMounted(false, false) &&
     !rootChipMounted(true, false) &&
     !rootChipMounted(false, true));

  /* CSUB table exact */
  ck("csub screens 7", (int32_t)csubTable().size() ==
     kCsubScreens);
  int total = 0;
  for (const auto& s : csubTable()) total += (int)s.entries.size();
  ck("csub entries 20", total == kCsubEntries);
  const char* screens[7] = {"CHAT", "PEOPLE", "RADAR",
                            "MAP", "WORLD", "OUTFITS",
                            "BUILD"};
  const char* defaults[7] = {"local", "all", "nearby",
                             "region", "cam", "outfits",
                             "create"};
  SubViewRegistry reg;
  for (int i = 0; i < 7; ++i)
    ck(std::string("csub default ") + screens[i],
       reg.activeSubView(screens[i]) == defaults[i]);
  ck("csub build entries", reg.entriesFor("BUILD").size() == 6 &&
     std::string(reg.entriesFor("BUILD")[2].id) ==
     "permissions" &&
     std::string(reg.entriesFor("BUILD")[2].shortLabel) ==
     "PRM" &&
     std::string(reg.entriesFor("BUILD")[5].code) == "06");
  ck("csub chat entry", std::string(
     reg.entriesFor("chat")[1].label) == "Messages");
  /* Android registry vector */
  ck("select group", reg.select("CHAT", "group"));
  ck("select shape", reg.select("OUTFITS", "shape"));
  ck("select gfx", reg.select("WORLD", "gfx"));
  ck("active map", reg.active().at("CHAT") == "group" &&
     reg.active().at("OUTFITS") == "shape" &&
     reg.active().at("WORLD") == "gfx");
  ck("unknown id ignored", !reg.select("CHAT", "nonexistent") &&
     reg.activeSubView("CHAT") == "group");
  ck("same select noop", !reg.select("CHAT", "group"));
  ck("lowercase key", reg.select("chat", "im") &&
     reg.activeSubView("CHAT") == "im");
  ck("unknown screen entries empty",
     reg.entriesFor("NOPE").empty() &&
     reg.activeSubView("NOPE").empty());
  ck("unknown screen select stored",
     reg.select("NOPE", "x") &&
     reg.activeSubView("NOPE") == "x");
  reg.reset();
  ck("reset defaults", reg.activeSubView("CHAT") == "local" &&
     reg.activeSubView("OUTFITS") == "outfits" &&
     reg.activeSubView("WORLD") == "cam" &&
     reg.active().count("NOPE") == 0);

  /* wiring helpers */
  ck("chat tags", std::string(kChatTags[0]) == "chat_tab_local" &&
     std::string(kChatBadgeTags[2]) == "chat_tab_groups_badge");
  ck("screen tags", peopleTag("all") == "people_tab_all" &&
     radarTag("nearby") == "radar_tab_nearby" &&
     buildTag("create") == "build_tab_create" &&
     outfitsTag("shape") == "outfits_tab_shape");
  ck("chat mode coerce", std::string(chatModeId(-5)) ==
     "local" && std::string(chatModeId(1)) == "im" &&
     std::string(chatModeId(2)) == "group" &&
     std::string(chatModeId(99)) == "group");
  ck("people empty texts", std::string(
     peopleEmptyText("online")) ==
     "No friends online right now." &&
     std::string(peopleEmptyText("all")) ==
     "The grid sent no friends list.");

  /* segmented bar tables */
  ck("bar hidden empty", !barVisible(0, Chrome::BottomDock));
  ck("bar hidden lcars", !barVisible(3, Chrome::LcarsSplitFrame) &&
     barVisible(3, Chrome::LcarsSplitFrame, false));
  ck("bar scrollable default", !barScrollableDefault(3) &&
     barScrollableDefault(4));
  ck("shape rectangle", containerShape(Chrome::PipBoy) ==
     BarShape::Rectangle &&
     containerShape(Chrome::Win95Classic) ==
     BarShape::Rectangle);
  ck("shape extra small", containerShape(Chrome::LeftRail) ==
     BarShape::ExtraSmall);
  ck("shape circle", containerShape(Chrome::LiquidGlass) ==
     BarShape::Circle && containerShape(Chrome::MacAqua) ==
     BarShape::Circle);
  ck("shape rounded", containerShape(Chrome::BottomDock) ==
     BarShape::RoundedMedium &&
     segmentShape(Chrome::BottomDock) == BarShape::RoundedSmall &&
     segmentShape(Chrome::PspXmb) == BarShape::RoundedSmall);
  ck("container colors",
     containerColor(Chrome::PipBoy) == BarColor::Background &&
     containerColor(Chrome::WinampClassic) ==
     BarColor::SurfaceContainerHighest &&
     containerColor(Chrome::LiquidGlass) ==
     BarColor::SurfaceContainerLow80 &&
     containerColor(Chrome::TopPivot) == BarColor::Surface &&
     containerColor(Chrome::LeftRail) ==
     BarColor::SurfaceContainerLow);
  ck("container borders",
     containerBorder(Chrome::BottomTerminal) ==
     BarBorder::Primary65 &&
     containerBorder(Chrome::StargateCommand) ==
     BarBorder::Primary50 &&
     containerBorder(Chrome::FrutigerAero) ==
     BarBorder::Specular28 &&
     containerBorder(Chrome::Win95Classic) ==
     BarBorder::Outline15 &&
     containerBorder(Chrome::BottomDock) ==
     BarBorder::OutlineVariant);
  ck("active bg", activeBg(Chrome::Win95Classic) ==
     BarColor::Primary && activeBg(Chrome::M3Expressive) ==
     BarColor::PrimaryContainer &&
     activeBg(Chrome::BottomDock) ==
     BarColor::SecondaryContainer);
  ck("selected extra border",
     selectedExtraBorder(Chrome::TopPivot, true) &&
     selectedExtraBorder(Chrome::BottomEditorial, true) &&
     !selectedExtraBorder(Chrome::TopPivot, false) &&
     !selectedExtraBorder(Chrome::BottomDock, true));
  BarPlan bp;
  ck("bar geometry", bp.minHeightDp == 48 &&
     bp.scrollMinWidthDp == 64 && bp.padH == 8 &&
     bp.itemPadH == 10 &&
     std::string(bp.tag) == "themed_segmented_subview_bar");
  ck("bar label", displayLabel("Local", true) == "LOCAL" &&
     displayLabel("Local", false) == "Local" &&
     labelLetterSpacingMilliSp(true) == 800 &&
     labelLetterSpacingMilliSp(false) == 0);
  ck("badge shown", badgeShown(1) && !badgeShown(0));
  ck("default tag", defaultSubViewTag("im") == "subview_tab_im");

  /* LCARS spine */
  ck("lcars key", lcarsSubViewKey("MORE", true, false) ==
     "OUTFITS" && lcarsSubViewKey("WORLD", false, true) ==
     "BUILD" && lcarsSubViewKey("CHAT", false, false) ==
     "CHAT");
  LcarsSegPlan lp;
  ck("lcars geometry", lp.indentStartDp == 10 &&
     lp.minHeightDp == 48 && lp.cornerEndDp == 14 &&
     lp.labelSp == 9);
  ck("lcars tags", lcarsGroupTag("CHAT") ==
     "lcars_subview_group_chat" &&
     lcarsSegTag("BUILD", "create") ==
     "lcars_subview_build_create");

  /* strings */
  ck("new strings 13", kNewStrings.size() == 13);
  ck("string counter", std::string(kNewStrings[0].second) ==
     "1 OF %1$d");
  ck("string owner", std::string(kNewStrings[12].first) ==
     "system_dialog_script_owner");

  /* C ABI */
  int64_t v = 0; const char* s = nullptr; int32_t o = 0;
  ck("abi constant", lp_c470_sysdialog_constant(0, &v) ==
     LP_OK && v == 13);
  ck("abi constant entries",
     lp_c470_sysdialog_constant(3, &v) == LP_OK && v == 20);
  ck("abi constant bad",
     lp_c470_sysdialog_constant(99, &v) ==
     LP_INVALID_ARGUMENT);
  ck("abi string", lp_c470_sysdialog_string(1, &s) == LP_OK &&
     std::string(s) == "system_dialog_harness");
  ck("abi plan", lp_c470_sysdialog_plan(1,1,1,1,1,1,1,1,&o) ==
     LP_OK && o == 1);
  ck("abi plan gate", lp_c470_sysdialog_plan(1,1,1,0,1,1,1,1,&o) ==
     LP_OK && o == 0);
  ck("abi restart", lp_c470_sysdialog_restart(
     "Simulator Alert", "Region will restart in 2 minutes.",
     &o) == LP_OK && o == 1);
  ck("abi restart no", lp_c470_sysdialog_restart(
     "Hi", "Welcome", &o) == LP_OK && o == 0);
  ck("abi csub default", lp_c470_sysdialog_csub_default(
     "WORLD", &s) == LP_OK && std::string(s) == "cam");
  ck("abi csub bad", lp_c470_sysdialog_csub_default(
     "NOPE", &s) == LP_INVALID_ARGUMENT);
  ck("abi priority", lp_c470_sysdialog_priority(7, &o) ==
     LP_OK && o == 7);

  /* docs + wiring honesty */
  std::string doc = readf(
      "docs/C470-SYSTEM-DIALOG-PARAMETERS.md");
  ck("doc present", has(doc, "D-C470-1") &&
     has(doc, "D-C470-6") && has(doc, "QDockWidget"));
  std::string cmake = readf("CMakeLists.txt");
  ck("cmake target", has(cmake, "system_dialog_harness"));
  std::string src = readf("src/LoginDialog.cpp");
  ck("src no dialog surface yet",
     !has(src, "SystemDialog"));

  printf("system_dialog: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
