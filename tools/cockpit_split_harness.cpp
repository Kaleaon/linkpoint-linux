/* Mirror cycle 548 harness: PR #353 cockpit split.
 * Behavioural, no source-string checks, no sockets. */
#include "linkpoint_linux/CockpitSplit.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::cockpitsplit;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr shape", kPrNumber == 353 && kPrFiles == 9 &&
                     kPrAdd == 280 && kPrDel == 15);
  ck("merge sha", std::strcmp(kMergeSha,
      "685a4ab47d96b89d561a1e47a53b53b75c1a153f") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "bc7d1fff83d5f8816c5c3271c8dace9bbab373bd") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("breakpoint 840", kWideBreakpointDp == 840);
  ck("reopen geometry", kReopenMinDp == 48 &&
      kReopenPaddingDp == 8);
  ck("badge geometry", kBadgeMinDp == 16 &&
      kBadgePadHDp == 4 && kBadgePadVDp == 1 &&
      kBadgeFontSp == 9 && kBadgeLineSp == 11);
  ck("pane padding 10", kPanePaddingDp == 10);
  ck("voice geometry", kVoiceButtonMinDp == 48 &&
      kVoiceIconDp == 22 && kVoiceBorderDp == 1 &&
      kVoiceEndPadDp == 2);
  ck("sheet padding", kVoiceSheetPadHDp == 12 &&
      kVoiceSheetPadBottomDp == 24);
  ck("tags exact", std::string(kReopenTag) ==
      "split_cockpit_expand" && std::string(kVoiceButtonTag) ==
      "topbar_voice_status_button" &&
      std::string(kVoiceMenuTag) ==
      "topbar_voice_status_menu_item" &&
      std::string(kVoiceSheetTag) ==
      "topbar_voice_controls_sheet");
  ck("strings exact", std::string(kCockpitLabel) == "Cockpit" &&
      std::string(kOpenCockpitA11y) ==
      "Open split-screen cockpit" &&
      std::string(kVoiceCd) == "Voice controls" &&
      std::string(kVoiceMenuFormat) == "Voice (%1$s)");
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D2 routing */
  ck("search grid", routeFor(Pane::Search) ==
      Surface::GridSearch);
  ck("objects area", routeFor(Pane::Objects) ==
      Surface::AreaSearch);
  ck("search != objects", routeFor(Pane::Search) !=
      routeFor(Pane::Objects));
  ck("people hub", routeFor(Pane::People) ==
      Surface::PeopleHub);
  ck("inventory map outfits", routeFor(Pane::Inventory) ==
      Surface::Inventory && routeFor(Pane::Map) ==
      Surface::Map && routeFor(Pane::Outfits) ==
      Surface::Outfits);
  ck("voice parcel sound", routeFor(Pane::Voice) ==
      Surface::VoiceControls && routeFor(Pane::Parcel) ==
      Surface::ParcelAdmin && routeFor(Pane::Sound) ==
      Surface::Sound);
  ck("padded panes", panePadded(Pane::Objects) &&
      panePadded(Pane::Voice) && !panePadded(Pane::Search));
  auto docked = worldAreaSearchChip(true, true);
  ck("area chip docked objects", docked.docked &&
      docked.pane == Pane::Objects);
  auto undocked = worldAreaSearchChip(false, true);
  ck("area chip undocked dest", !undocked.docked &&
      std::string(undocked.destination) == "AREA_SEARCH");
  ck("area chip no callback", !worldAreaSearchChip(true,
      false).docked);
  /* D3 badges */
  std::map<Tab, int32_t> b{{Tab::Chat, 3}, {Tab::People, 1}};
  ck("badge chat 3", badgeCount(Pane::Chat, b) == 3);
  ck("badge people 1", badgeCount(Pane::People, b) == 1);
  ck("badge search 0", badgeCount(Pane::Search, b) == 0);
  ck("badge objects 0", badgeCount(Pane::Objects, b) == 0);
  ck("badge missing 0", badgeCount(Pane::Chat, {}) == 0);
  ck("badge negative clamped", badgeCount(Pane::Chat,
      {{Tab::Chat, -5}}) == 0);
  ck("badge label hidden", badgeLabel(0).empty() &&
      badgeLabel(-1).empty() && !badgeShown(0));
  ck("badge label count", badgeLabel(3) == "3" &&
      badgeShown(3));
  ck("badge label cap", badgeLabel(99) == "99" &&
      badgeLabel(100) == "99+");
  ck("badge state desc", badgeStateDescription(0).empty() &&
      badgeStateDescription(1) == "1 unread" &&
      badgeStateDescription(3) == "3 unread");
  ck("badge tone", badgeTone(true) ==
      BadgeTone::SelectedPrimary && badgeTone(false) ==
      BadgeTone::PrimaryContainer);
  ck("badge tags", badgeTag(Pane::Chat) ==
      "split_pane_tab_badge_chat" && badgeTag(Pane::People) ==
      "split_pane_tab_badge_people");
  /* D4 reopen */
  ck("reopen wide", reopenShown(false, 840, false));
  ck("reopen narrow hidden", !reopenShown(false, 839, false));
  ck("reopen zen hidden", !reopenShown(true, 1200, false));
  ck("reopen enabled hidden", !reopenShown(false, 1200, true));
  /* D5 voice label/icon */
  VoiceFacts v;
  ck("voice idle", voiceLabelKind(v) == VoiceLabel::Idle &&
      voiceIcon(v) == VoiceIcon::RecordVoiceOver);
  v.state = VoiceState::Closed;
  ck("voice closed idle", voiceLabelKind(v) ==
      VoiceLabel::Idle);
  v.state = VoiceState::Connecting;
  ck("voice joining", voiceLabelKind(v) ==
      VoiceLabel::Joining && voiceIcon(v) ==
      VoiceIcon::GraphicEq);
  v.state = VoiceState::Closing;
  ck("voice leaving", voiceLabelKind(v) ==
      VoiceLabel::Leaving);
  v.state = VoiceState::Failed;
  ck("voice error tone", voiceLabelKind(v) ==
      VoiceLabel::Error && voiceTone(v) == VoiceTone::Failed);
  v = VoiceFacts{}; v.state = VoiceState::Connected;
  ck("voice live", voiceLabelKind(v) == VoiceLabel::Live &&
      voiceIcon(v) == VoiceIcon::Mic && voiceIsLive(v) &&
      voiceTone(v) == VoiceTone::Live);
  v.micMuted = true;
  ck("voice muted", voiceLabelKind(v) == VoiceLabel::Muted &&
      voiceIcon(v) == VoiceIcon::MicOff && !voiceIsLive(v));
  v.activeSpeakers = 2;
  ck("speakers beat muted label", voiceLabelKind(v) ==
      VoiceLabel::LiveCount);
  v.pttEnabled = true;
  ck("ptt beats speakers", voiceLabelKind(v) ==
      VoiceLabel::Ptt);
  v.pttActive = true; v.activeSpeakers = 0; v.micMuted = false;
  ck("ptt active live", voiceLabelKind(v) ==
      VoiceLabel::Live && voiceIsLive(v));
  v.listenOnly = true;
  ck("listen only", voiceLabelKind(v) ==
      VoiceLabel::ListenOnly && voiceIcon(v) ==
      VoiceIcon::MicOff);
  v.moderatorMuted = true;
  ck("mod muted beats listen", voiceLabelKind(v) ==
      VoiceLabel::ModMuted);
  v.activeCallLabel = "  ";
  ck("blank call label ignored", voiceLabelKind(v) ==
      VoiceLabel::ModMuted);
  v.activeCallLabel = "Stage";
  ck("call label precedence", voiceLabelKind(v) ==
      VoiceLabel::CallLabel);
  ck("mute not masked by call label", voiceIcon(v) ==
      VoiceIcon::MicOff && voiceMutedFactsVisible(v));
  v.moderatorMuted = v.listenOnly = v.pttEnabled = false;
  ck("call icon unmuted", voiceIcon(v) == VoiceIcon::Call);
  /* D6 header placement */
  auto h0 = headerVoice(false, false);
  ck("no host no voice", !h0.inlineButton &&
      !h0.overflowEntry && !h0.sheetOpenable);
  auto h1 = headerVoice(true, false);
  ck("inline only expanded", h1.inlineButton &&
      !h1.overflowEntry && h1.sheetOpenable);
  auto h2 = headerVoice(true, true);
  ck("overflow only collapsed", !h2.inlineButton &&
      h2.overflowEntry && h2.sheetOpenable);
  ck("voice menu label", voiceMenuLabel("Live") ==
      "Voice (Live)");
  SheetState s; s.hasHost = true;
  ck("sheet opens", openSheet(s).open);
  ck("sheet dismiss", !dismissSheet(openSheet(s)).open);
  ck("sheet no host", !openSheet(SheetState{}).open);
  ck("host lost closes sheet", !hostLost(openSheet(s)).open);
  /* D7 chrome */
  ck("telemetry wide shown", telemetryShown(true, false,
      false));
  ck("telemetry narrow shown", telemetryShown(false, false,
      false));
  ck("telemetry input overlay hides", !telemetryShown(true,
      true, false));
  ck("telemetry zen hides", !telemetryShown(true, false,
      true));
  auto m1 = win95MenuLayout(800, 200, 300);
  ck("menu fits", m1.menuTextWidth == 300 &&
      !m1.ellipsized && m1.actionsWidth == 200);
  auto m2 = win95MenuLayout(500, 200, 400);
  ck("menu ellipsizes", m2.menuTextWidth == 300 &&
      m2.ellipsized && m2.actionsWidth == 200);
  auto m3 = win95MenuLayout(150, 200, 400);
  ck("menu zero floor", m3.menuTextWidth == 0 &&
      m3.ellipsized);
  /* ABI */
  int64_t c = 0; const char* str = nullptr; int32_t d = 0;
  ck("abi constant", lp_c548_cockpit_constant(0, &c) == LP_OK
      && c == 353);
  ck("abi constant range", lp_c548_cockpit_constant(99, &c)
      != LP_OK && lp_c548_cockpit_constant(0, nullptr) != LP_OK);
  ck("abi string", lp_c548_cockpit_string(1, &str) == LP_OK &&
      std::string(str) == "cockpit_split_harness");
  ck("abi string range", lp_c548_cockpit_string(99, &str)
      != LP_OK);
  ck("abi decision search", lp_c548_cockpit_decision(0, &d)
      == LP_OK && d == 1);
  ck("abi decision badge", lp_c548_cockpit_decision(1, &d)
      == LP_OK && d == 1);
  ck("abi decision reopen", lp_c548_cockpit_decision(2, &d)
      == LP_OK && d == 1);
  ck("abi decision voice", lp_c548_cockpit_decision(3, &d)
      == LP_OK && d == 1);
  ck("abi decision range", lp_c548_cockpit_decision(99, &d)
      != LP_OK);
  ck("abi plan", lp_c548_cockpit_plan(1,1,1,1,1,1,1,1,1,1,
      &d) == LP_OK && d == 1);
  ck("abi plan false", lp_c548_cockpit_plan(1,1,1,1,1,1,1,1,1,
      0, &d) == LP_OK && d == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
