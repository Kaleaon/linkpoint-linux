/* SettingsPanels.h — mirror cycle 545 (Linux leg).
 * Target: Android PR #383 "Split Notifications and Connection
 * panels with drawer shortcut", merge
 * e618520522f54fd1f6d88e243a1f62f449d9ebac, head
 * 412b42fdf20c953df24658787abdfc150f3a0ed6, base
 * 28352ca33f9d7920df752dbf8eb8920a63d156ed, 3 commits, 10 files
 * +538/-249, read exact via PAT gh.py pulls/383+files
 * (GH_LIMIT=100000/10000000, uppercase) plus
 * SettingsThemeStyle.kt at the merge for accent branches.
 *
 * Android semantics (exact): the seven non-graphics controls move
 * out of GraphicsSettingsPanel (which keeps only "Keep 3D World
 * Ready in Background", settings_keep_world_background_toggle)
 * into two top-level SettingsScreen panels inserted, in order,
 * before the graphics panel: NotificationsSettingsPanel
 * (settings_notifications_panel, role NOTIFICATIONS) with the
 * four category rows Private IM / Group Chat / Local Chat /
 * World Alerts, each a themed switch row plus a text button
 * opening that Android channel's system settings (channels
 * ensured registered first, launch failure swallowed), live
 * subtitle "%1$d of %2$d channel(s) active"; and
 * ConnectionSettingsPanel (settings_connection_panel, role
 * CONNECTIVITY) with Auto-Reconnect After Network Change
 * (settings_auto_reconnect_toggle), Keep Wi-Fi Awake While
 * Connected (settings_keep_wifi_on_toggle) and the battery
 * optimisation row (settings_battery_optimization_row, badge
 * Unrestricted/Optimized, opens the general
 * ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS list — never the
 * Play-restricted request action — state re-read on ON_RESUME,
 * read failure defaults restricted), live subtitle
 * "%1$s · %2$s" (reconnect on/off, battery state). All prior
 * testTags preserved. NotificationCenterDrawer gains an optional
 * 48dp header gear (notification_drawer_settings, CD
 * "Notification settings") left of Close; tapping it closes the
 * drawer, sets the one-shot openSettingsTargetKey to
 * settings_notifications_panel, sets openSettingsRequested and
 * switches destination to MORE; SettingsScreen scrolls its
 * LazyColumn to the target (hardcoded index 3 notifications /
 * 4 connection, unknown key = no scroll) and always clears the
 * target afterwards.
 *
 * Credits: c512/c536 BackgroundNotifications (the four channels),
 * c507 DisconnectOrdering (auto-reconnect), c539 overlay/drawer
 * live regions, c544 LookPrimitives (themed panel/column),
 * c510 focus ring. Not duplicated: no prior Linux panel-split,
 * drawer-shortcut or scroll-target contract.
 * Linux translation: Qt-free value structs; Qt6 settings window
 * (QScrollArea + panel widgets, ensureVisible on the target
 * panel), QToolButton gear >=48 logical px, mouse + keyboard
 * (Tab order gear-before-close, Enter/Space, menu/keyboard path
 * to notification settings always available), AT-SPI roles and
 * announcements, freedesktop notification categories in place of
 * Android channels (ensure categories registered, then open the
 * desktop notification settings; failure is a typed no-op),
 * UPower/logind power state in place of battery optimisation
 * (re-read on window activation), keep-wifi as a NetworkManager
 * wakefulness request, panel order/keys persisted only as the
 * one-shot target in memory (never XDG). Contract-only:
 * Qt6/.so/live pending U-66.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::settingspanels {

inline constexpr int32_t kPrNumber = 383;
inline constexpr int32_t kPrFiles = 10;
inline constexpr int32_t kPrAdd = 538;
inline constexpr int32_t kPrDel = 249;
inline constexpr int32_t kPrCommits = 3;
inline constexpr int32_t kDefectCount = 8;
inline constexpr int32_t kTotalChannels = 4;
inline constexpr int32_t kMovedControls = 7;
inline constexpr double kMinTarget = 48.0;
inline constexpr const char* kMergeSha =
    "e618520522f54fd1f6d88e243a1f62f449d9ebac";
inline constexpr const char* kHeadSha =
    "412b42fdf20c953df24658787abdfc150f3a0ed6";
inline constexpr const char* kBaseSha =
    "28352ca33f9d7920df752dbf8eb8920a63d156ed";
inline constexpr const char* kNotificationsKey =
    "settings_notifications_panel";
inline constexpr const char* kConnectionKey =
    "settings_connection_panel";
inline constexpr const char* kGraphicsKey = "settings_graphics_panel";

/* D-C545-1 panel split + ownership. Exactly the seven moved
 * controls leave Graphics; keep-world-background stays there. */
enum class Panel { Notifications, Connection, Graphics, Other };
enum class Control {
  NotifyPrivateIm, NotifyGroupChat, NotifyLocalChat,
  NotifyWorldAlerts, AutoReconnect, KeepWifiOn, BatteryRow,
  KeepWorldBackground, Unknown
};
inline Panel ownerOf(Control c) {
  switch (c) {
    case Control::NotifyPrivateIm: case Control::NotifyGroupChat:
    case Control::NotifyLocalChat: case Control::NotifyWorldAlerts:
      return Panel::Notifications;
    case Control::AutoReconnect: case Control::KeepWifiOn:
    case Control::BatteryRow:
      return Panel::Connection;
    case Control::KeepWorldBackground: return Panel::Graphics;
    default: return Panel::Other;
  }
}
inline const char* controlTag(Control c) {
  switch (c) {
    case Control::NotifyPrivateIm:
      return "settings_notify_private_im_toggle";
    case Control::NotifyGroupChat:
      return "settings_notify_group_chat_toggle";
    case Control::NotifyLocalChat:
      return "settings_notify_local_chat_toggle";
    case Control::NotifyWorldAlerts:
      return "settings_notify_world_alerts_toggle";
    case Control::AutoReconnect: return "settings_auto_reconnect_toggle";
    case Control::KeepWifiOn: return "settings_keep_wifi_on_toggle";
    case Control::BatteryRow: return "settings_battery_optimization_row";
    case Control::KeepWorldBackground:
      return "settings_keep_world_background_toggle";
    default: return "";
  }
}
inline const char* channelButtonTag(Control c) {
  switch (c) {
    case Control::NotifyPrivateIm:
      return "settings_notify_private_im_channel_button";
    case Control::NotifyGroupChat:
      return "settings_notify_group_chat_channel_button";
    case Control::NotifyLocalChat:
      return "settings_notify_local_chat_channel_button";
    case Control::NotifyWorldAlerts:
      return "settings_notify_world_alerts_channel_button";
    default: return "";  /* only the four category rows have one */
  }
}
/* Settings list order around the split: notifications, then
 * connection, then graphics (Android indices 3/4/<graphics>). */
inline std::vector<std::string> panelOrder() {
  return {kNotificationsKey, kConnectionKey, kGraphicsKey};
}

/* D-C545-2 notifications panel: live active count + subtitle.
 * Hardened: plural quantity is the ACTIVE count (Android passes
 * the total 4, so the singular form is unreachable). */
struct NotifyState { bool privateIm, groupChat, localChat, worldAlerts; };
inline int32_t activeChannels(const NotifyState& s) {
  return (s.privateIm ? 1 : 0) + (s.groupChat ? 1 : 0) +
         (s.localChat ? 1 : 0) + (s.worldAlerts ? 1 : 0);
}
inline std::string notificationsSubtitle(const NotifyState& s) {
  int32_t n = activeChannels(s);
  return std::to_string(n) + " of " + std::to_string(kTotalChannels) +
         (n == 1 ? " channel active" : " channels active");
}
/* Category row: switch + channel shortcut; shortcut ensures the
 * channels/categories are registered BEFORE opening system
 * settings, and a launch failure changes no state. */
struct ChannelOpenPlan {
  bool ensureRegisteredFirst; bool openSystemSettings;
  bool stateChangedOnFailure; bool announceFailure;  /* hardened */
};
inline ChannelOpenPlan channelOpenPlan(bool categoryOn) {
  (void)categoryOn;  /* shortcut offered on or off, as Android */
  return {true, true, false, true};
}

/* D-C545-3 connection panel subtitle + rows. Battery is a
 * tri-state here: Android conflates read failure with
 * restricted; Linux keeps Unknown distinct (defect not copied). */
enum class Battery { Unrestricted, Optimized, Unknown };
inline const char* batteryBadge(Battery b) {
  switch (b) {
    case Battery::Unrestricted: return "Unrestricted";
    case Battery::Optimized: return "Optimized";
    default: return "Unknown";
  }
}
inline std::string connectionSubtitle(bool autoReconnect, Battery b) {
  return std::string(autoReconnect ? "Auto-reconnect on"
                                   : "Auto-reconnect off") +
         " \xC2\xB7 " +  /* " · " separator, exact */
         (b == Battery::Unrestricted ? "Battery Unrestricted"
          : b == Battery::Optimized ? "Battery Optimized"
                                     : "Battery Unknown");
}
inline const char* autoReconnectSummary(bool on) {
  return on ? "Active \xE2\x80\x94 if the connection drops or you "
              "switch networks, Linkpoint logs back in at your last "
              "location automatically"
            : "Off \xE2\x80\x94 a dropped connection stays logged "
              "out until you sign in again";
}
/* Battery row opens the general settings list, never a direct
 * exemption request (Play policy on Android; desktop analogue:
 * open power settings, never silently change the profile). */
struct BatteryOpenPlan {
  bool opensGeneralSettings; bool requestsExemptionDirectly;
  bool stateChangedOnFailure; bool announceFailure;
};
inline BatteryOpenPlan batteryOpenPlan() {
  return {true, false, false, true};
}

/* D-C545-4 battery/power state refresh: read at panel creation,
 * re-read on resume/activation, unsubscribe on dispose/close. */
enum class Lifecycle { Created, Resumed, Paused, Disposed };
struct BatteryRefresh {
  bool readNow; bool subscribed;
};
inline BatteryRefresh batteryRefresh(Lifecycle e, bool readOk,
                                     Battery readValue, Battery* out) {
  switch (e) {
    case Lifecycle::Created:
      if (out) *out = readOk ? readValue : Battery::Unknown;
      return {true, true};
    case Lifecycle::Resumed:
      if (out) *out = readOk ? readValue : Battery::Unknown;
      return {true, true};
    case Lifecycle::Paused: return {false, true};
    case Lifecycle::Disposed: return {false, false};
  }
  return {false, false};
}

/* D-C545-5 section roles + accents. Roles insert between
 * APPEARANCE and GRAPHICS; accent tokens exact per palette
 * family (verified at the merge). NOTIFICATIONS shares extra.info
 * with CONTROLS in three families — not distinct, so panels also
 * carry icon + title, never colour alone. */
enum class Role {
  Overview, Appearance, Notifications, Connectivity, Graphics,
  Controls, Advanced, Storage, Diagnostics
};
enum class Family { TerminalNeon, ConsoleAmber, MetalJewel, Daylight, All };
enum class Accent { Primary, Secondary, Tertiary, Info, Ok, Warn, Badge };
inline Accent sectionAccent(Role r, Family f) {
  bool daylight = (f == Family::Daylight || f == Family::All);
  switch (r) {
    case Role::Notifications:
      return daylight ? Accent::Tertiary : Accent::Info;
    case Role::Connectivity:
      if (f == Family::ConsoleAmber) return Accent::Ok;
      if (daylight) return Accent::Info;
      return Accent::Secondary;  /* terminal neon + metal jewel */
    default: return Accent::Primary;  /* other roles: prior cycles */
  }
}
inline bool accentIsSoleCue() { return false; }  /* icon+title too */

/* D-C545-6 drawer shortcut: gear left of Close, >=48, CD
 * "Notification settings", shown only with a handler on Android;
 * Linux keeps a menu/keyboard path regardless (defect hardened).
 * Tap order: close drawer -> set target -> request settings ->
 * switch destination. */
struct ShortcutPlan {
  bool gearVisible; bool menuPathAvailable; double minTarget;
  bool gearBeforeClose; const char* tag; const char* contentDesc;
};
inline ShortcutPlan shortcutPlan(bool hasHandler) {
  return {hasHandler, true, kMinTarget, true,
          "notification_drawer_settings", "Notification settings"};
}
struct ShortcutActions {
  bool closeDrawer; std::string targetKey;
  bool openSettingsRequested; bool switchToMore;
};
inline ShortcutActions shortcutActions() {
  return {true, kNotificationsKey, true, true};
}

/* D-C545-7 one-shot scroll target: resolved from the ordered key
 * list (never a hardcoded index — Android's 3/4 break if items
 * above change), unknown key = no scroll, target always consumed
 * exactly once, and only honoured with its own open request
 * (generation-bound, so a stale target cannot scroll a later
 * manual Settings open). */
struct ScrollTarget {
  std::string key; int64_t generation = 0; bool pending = false;
};
inline int32_t resolveScrollIndex(
    const std::vector<std::string>& orderedKeys,
    const std::string& key) {
  for (size_t i = 0; i < orderedKeys.size(); ++i)
    if (orderedKeys[i] == key) return static_cast<int32_t>(i);
  return -1;
}
struct ScrollOutcome { bool scroll; int32_t index; bool consumed; };
inline ScrollOutcome consumeScrollTarget(
    ScrollTarget& t, const std::vector<std::string>& orderedKeys,
    int64_t openGeneration) {
  if (!t.pending) return {false, -1, false};
  std::string key = t.key;
  bool honoured = (t.generation == openGeneration);
  t.pending = false; t.key.clear();  /* always consumed once */
  if (!honoured) return {false, -1, true};
  int32_t idx = resolveScrollIndex(orderedKeys, key);
  return {idx >= 0, idx, true};
}

/* D-C545-8 plan gate + defects not copied (8): plural quantity =
 * total so singular unreachable; hardcoded scroll indices 3/4;
 * ungenerationed one-shot target can scroll a later manual open;
 * gear silently absent with no fallback path; channel/battery
 * launch failures swallowed with no feedback; battery read
 * failure conflated with restricted; source-string contract
 * tests; "distinct" accents actually shared with CONTROLS plus
 * hardcoded English close CD. */
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::settingspanels
