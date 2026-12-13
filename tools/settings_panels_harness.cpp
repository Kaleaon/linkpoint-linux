/* Mirror cycle 545 harness: PR #383 split Notifications /
 * Connection panels + drawer shortcut. Behavioural, no
 * source-string checks, no sockets. */
#include "linkpoint_linux/SettingsPanels.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace linkpoint::settingspanels;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr shape", kPrNumber == 383 && kPrFiles == 10 &&
                     kPrAdd == 538 && kPrDel == 249 &&
                     kPrCommits == 3);
  ck("merge sha", std::strcmp(kMergeSha,
      "e618520522f54fd1f6d88e243a1f62f449d9ebac") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "412b42fdf20c953df24658787abdfc150f3a0ed6") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "28352ca33f9d7920df752dbf8eb8920a63d156ed") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("channels 4 moved 7", kTotalChannels == 4 && kMovedControls == 7);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 ownership */
  ck("notify rows owned by notifications",
     ownerOf(Control::NotifyPrivateIm) == Panel::Notifications &&
     ownerOf(Control::NotifyGroupChat) == Panel::Notifications &&
     ownerOf(Control::NotifyLocalChat) == Panel::Notifications &&
     ownerOf(Control::NotifyWorldAlerts) == Panel::Notifications);
  ck("connection rows owned by connection",
     ownerOf(Control::AutoReconnect) == Panel::Connection &&
     ownerOf(Control::KeepWifiOn) == Panel::Connection &&
     ownerOf(Control::BatteryRow) == Panel::Connection);
  ck("keep-world stays graphics",
     ownerOf(Control::KeepWorldBackground) == Panel::Graphics);
  ck("unknown control other", ownerOf(Control::Unknown) == Panel::Other);
  ck("tags preserved",
     std::string(controlTag(Control::NotifyPrivateIm)) ==
         "settings_notify_private_im_toggle" &&
     std::string(controlTag(Control::AutoReconnect)) ==
         "settings_auto_reconnect_toggle" &&
     std::string(controlTag(Control::KeepWifiOn)) ==
         "settings_keep_wifi_on_toggle" &&
     std::string(controlTag(Control::BatteryRow)) ==
         "settings_battery_optimization_row" &&
     std::string(controlTag(Control::KeepWorldBackground)) ==
         "settings_keep_world_background_toggle");
  ck("channel button tags",
     std::string(channelButtonTag(Control::NotifyGroupChat)) ==
         "settings_notify_group_chat_channel_button" &&
     std::string(channelButtonTag(Control::NotifyWorldAlerts)) ==
         "settings_notify_world_alerts_channel_button");
  ck("non-category no channel button",
     channelButtonTag(Control::AutoReconnect)[0] == '\0' &&
     channelButtonTag(Control::BatteryRow)[0] == '\0');
  auto order = panelOrder();
  ck("panel order notif/conn/graphics", order.size() == 3 &&
     order[0] == kNotificationsKey && order[1] == kConnectionKey &&
     order[2] == kGraphicsKey);
  /* D2 notifications subtitle */
  ck("active 0", activeChannels({0,0,0,0}) == 0 &&
     notificationsSubtitle({0,0,0,0}) == "0 of 4 channels active");
  ck("active 1 singular", activeChannels({1,0,0,0}) == 1 &&
     notificationsSubtitle({1,0,0,0}) == "1 of 4 channel active");
  ck("active 2", notificationsSubtitle({1,1,0,0}) ==
     "2 of 4 channels active");
  ck("active 4", activeChannels({1,1,1,1}) == 4 &&
     notificationsSubtitle({1,1,1,1}) == "4 of 4 channels active");
  auto cp = channelOpenPlan(false);
  ck("channel open ensure-first failure-safe",
     cp.ensureRegisteredFirst && cp.openSystemSettings &&
     !cp.stateChangedOnFailure && cp.announceFailure);
  ck("channel open same when on",
     channelOpenPlan(true).ensureRegisteredFirst);
  /* D3 connection subtitle / battery */
  ck("subtitle on/unrestricted",
     connectionSubtitle(true, Battery::Unrestricted) ==
         "Auto-reconnect on \xC2\xB7 Battery Unrestricted");
  ck("subtitle off/optimized",
     connectionSubtitle(false, Battery::Optimized) ==
         "Auto-reconnect off \xC2\xB7 Battery Optimized");
  ck("subtitle unknown distinct",
     connectionSubtitle(true, Battery::Unknown) ==
         "Auto-reconnect on \xC2\xB7 Battery Unknown");
  ck("badges", std::string(batteryBadge(Battery::Unrestricted)) ==
         "Unrestricted" &&
     std::string(batteryBadge(Battery::Optimized)) == "Optimized" &&
     std::string(batteryBadge(Battery::Unknown)) == "Unknown");
  ck("reconnect summary on", std::string(autoReconnectSummary(true))
         .find("logs back in at your last location") !=
         std::string::npos);
  ck("reconnect summary off", std::string(autoReconnectSummary(false))
         .find("stays logged out until you sign in again") !=
         std::string::npos);
  auto bp = batteryOpenPlan();
  ck("battery opens general never requests",
     bp.opensGeneralSettings && !bp.requestsExemptionDirectly &&
     !bp.stateChangedOnFailure && bp.announceFailure);
  /* D4 refresh lifecycle */
  Battery b = Battery::Optimized;
  auto r1 = batteryRefresh(Lifecycle::Created, true,
                           Battery::Unrestricted, &b);
  ck("created reads+subscribes", r1.readNow && r1.subscribed &&
     b == Battery::Unrestricted);
  auto r2 = batteryRefresh(Lifecycle::Resumed, true,
                           Battery::Optimized, &b);
  ck("resume re-reads", r2.readNow && b == Battery::Optimized);
  auto r3 = batteryRefresh(Lifecycle::Resumed, false,
                           Battery::Unrestricted, &b);
  ck("read failure unknown not restricted", r3.readNow &&
     b == Battery::Unknown);
  auto r4 = batteryRefresh(Lifecycle::Paused, true,
                           Battery::Unrestricted, &b);
  ck("paused no read still subscribed", !r4.readNow && r4.subscribed &&
     b == Battery::Unknown);
  auto r5 = batteryRefresh(Lifecycle::Disposed, true,
                           Battery::Unrestricted, &b);
  ck("disposed unsubscribes", !r5.readNow && !r5.subscribed);
  /* D5 accents exact */
  ck("notif accent info x3",
     sectionAccent(Role::Notifications, Family::TerminalNeon) ==
         Accent::Info &&
     sectionAccent(Role::Notifications, Family::ConsoleAmber) ==
         Accent::Info &&
     sectionAccent(Role::Notifications, Family::MetalJewel) ==
         Accent::Info);
  ck("notif accent daylight/all tertiary",
     sectionAccent(Role::Notifications, Family::Daylight) ==
         Accent::Tertiary &&
     sectionAccent(Role::Notifications, Family::All) ==
         Accent::Tertiary);
  ck("connectivity accents",
     sectionAccent(Role::Connectivity, Family::TerminalNeon) ==
         Accent::Secondary &&
     sectionAccent(Role::Connectivity, Family::ConsoleAmber) ==
         Accent::Ok &&
     sectionAccent(Role::Connectivity, Family::MetalJewel) ==
         Accent::Secondary &&
     sectionAccent(Role::Connectivity, Family::Daylight) ==
         Accent::Info &&
     sectionAccent(Role::Connectivity, Family::All) == Accent::Info);
  ck("accent never sole cue", !accentIsSoleCue());
  ck("role order", static_cast<int>(Role::Appearance) <
         static_cast<int>(Role::Notifications) &&
     static_cast<int>(Role::Notifications) <
         static_cast<int>(Role::Connectivity) &&
     static_cast<int>(Role::Connectivity) <
         static_cast<int>(Role::Graphics));
  /* D6 shortcut */
  auto sp = shortcutPlan(true);
  ck("gear visible 48 before close", sp.gearVisible &&
     sp.minTarget == 48.0 && sp.gearBeforeClose &&
     std::string(sp.tag) == "notification_drawer_settings" &&
     std::string(sp.contentDesc) == "Notification settings");
  auto sp2 = shortcutPlan(false);
  ck("no handler gear hidden menu kept", !sp2.gearVisible &&
     sp2.menuPathAvailable && sp.menuPathAvailable);
  auto sa = shortcutActions();
  ck("shortcut action order fields", sa.closeDrawer &&
     sa.targetKey == kNotificationsKey && sa.openSettingsRequested &&
     sa.switchToMore);
  /* D7 scroll target */
  std::vector<std::string> keys = {"settings_overview_panel",
      "settings_appearance_panel", "settings_look_panel",
      kNotificationsKey, kConnectionKey, kGraphicsKey};
  ck("resolve notif index from keys",
     resolveScrollIndex(keys, kNotificationsKey) == 3);
  ck("resolve connection index", resolveScrollIndex(keys, kConnectionKey) == 4);
  ck("resolve unknown -1", resolveScrollIndex(keys, "nope") == -1);
  std::vector<std::string> shifted = {"extra", "settings_overview_panel",
      kNotificationsKey};
  ck("resolve survives inserted item",
     resolveScrollIndex(shifted, kNotificationsKey) == 2);
  ScrollTarget t{kNotificationsKey, 7, true};
  auto o1 = consumeScrollTarget(t, keys, 7);
  ck("consume honoured scrolls once", o1.scroll && o1.index == 3 &&
     o1.consumed && !t.pending);
  auto o2 = consumeScrollTarget(t, keys, 7);
  ck("second consume no-op", !o2.scroll && !o2.consumed);
  ScrollTarget stale{kNotificationsKey, 7, true};
  auto o3 = consumeScrollTarget(stale, keys, 8);
  ck("stale generation consumed no scroll", !o3.scroll && o3.consumed &&
     !stale.pending);
  ScrollTarget unk{"settings_nope_panel", 3, true};
  auto o4 = consumeScrollTarget(unk, keys, 3);
  ck("unknown key consumed no scroll", !o4.scroll && o4.index == -1 &&
     o4.consumed);
  ScrollTarget none{"", 0, false};
  ck("no target no-op", !consumeScrollTarget(none, keys, 0).consumed);
  /* ABI */
  int64_t v = 0; const char* s = nullptr; int32_t d = -1;
  ck("abi constant pr", lp_c545_panels_constant(0, &v) == LP_OK && v == 383);
  ck("abi constant cycle", lp_c545_panels_constant(5, &v) == LP_OK && v == 545);
  ck("abi constant bad", lp_c545_panels_constant(99, &v) != LP_OK &&
     lp_c545_panels_constant(0, nullptr) != LP_OK);
  ck("abi string header", lp_c545_panels_string(0, &s) == LP_OK &&
     std::string(s).find("SettingsPanels.h") != std::string::npos);
  ck("abi string bad", lp_c545_panels_string(99, &s) != LP_OK);
  ck("abi decision notif owner", lp_c545_panels_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision graphics clean", lp_c545_panels_decision(1, &d) == LP_OK && d == 1);
  ck("abi decision subtitle", lp_c545_panels_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision shortcut", lp_c545_panels_decision(3, &d) == LP_OK && d == 1);
  ck("abi decision bad", lp_c545_panels_decision(99, &d) != LP_OK);
  ck("abi plan", lp_c545_panels_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1 &&
     lp_c545_panels_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK && d == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
