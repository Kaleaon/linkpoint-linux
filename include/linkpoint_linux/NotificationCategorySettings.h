/* Mirror cycle 622: per-category notification preferences.
 * Qt-free exact contract, Linux desktop (mouse+keyboard,
 * resizable multi-window, XDG config via QSettings ini,
 * freedesktop Notifications / StatusNotifier tray / AT-SPI,
 * Filament Vulkan over linkpoint-base linuxX64/linuxArm64
 * .so C ABI) -- translation, never copy.
 * Origin: Apple 9f61b26b..75c04208 (62 commits, PRs #194
 * More-Hub docked hosts, #213 settings hub/social, #209
 * localization; head 75c04208 test-only audit fix), read
 * exact via PAT gh.py compare GH_LIMIT=10000000. Newest
 * substantive bounded semantics: SessionLifecycleStore
 * splits notify_private_im / notify_group_chat out of the
 * legacy combined notifyImGroup (each falls back to the
 * legacy value when its own key is absent), adds
 * notify_world_alerts (default on), delegates local chat
 * to the existing notify_local_chat, and OR-syncs the
 * legacy key on every private/group toggle.
 * Credits BackgroundNotifications.h (c512 four channels +
 * guards), SettingsPanels.h (c545 category rows/tags),
 * ObservableMigration.h (c615-621 equality-guarded notify).
 * Linux gap was real: category rows existed, persistence
 * owner was still the combined notify_im_group only.
 *
 * D-C622-1: keys + defaults. Exactly four category keys
 * notify_private_im / notify_group_chat /
 * notify_local_chat / notify_world_alerts, plus legacy
 * notify_im_group kept readable/writable for downgrade.
 * Defaults: private/group/world ON, local OFF (c512).
 * D-C622-2: resolution + provenance. Explicit split key
 * wins; else private/group inherit legacy; else default.
 * Local/world never inherit legacy. Every resolved value
 * carries provenance (Explicit/Legacy/Default) so the
 * settings panel and audits can tell a migrated value
 * from a chosen one. Corrupt (non-bool) stored values are
 * absent, never coerced truthy.
 * D-C622-3: toggle. Equality-guarded: setting the current
 * value changes nothing -- no persist, no legacy write,
 * no notify (Apple rewrites defaults and re-fires
 * setNotifyImGroup on unchanged sets; defect not copied).
 * A real change persists exactly its own key, marks
 * provenance Explicit, and notifies once. Legacy
 * notify_im_group is rewritten only when the derived
 * private||group value actually moves, and a legacy
 * write never touches split keys (downgrade reader sees
 * OR; upgrade reader keeps the split).
 * D-C622-4: consumption. prefEnabledFor maps each c512
 * EventKind to its category (object IM -> private,
 * group notice -> group); the c512 guard stays the
 * single posting decision. Active count derives from
 * state, never stored.
 *
 * Defects not copied: (a) no equality guard in Apple
 * setNotificationCategory; (b) defaults read inline in
 * property initializers, BackgroundSessionSettingsStore
 * loaded twice, untestable; (c) world-alerts default
 * true is a magic literal beside keyed fallbacks;
 * (d) no provenance -- migrated vs chosen indistinguishable;
 * (e) legacy OR-sync fires even when OR unchanged.
 */
#pragma once
#include "linkpoint_linux/BackgroundNotifications.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::notifycat {

inline constexpr int kCycle = 622;
inline constexpr int kCategoryCount = 4;
inline constexpr const char* kOriginBase =
    "9f61b26b2734747f30070a931b47a91f0c6c3b4f";
inline constexpr const char* kOriginHead =
    "75c04208210cc86737caa5a4b987a5108bb50c34";
inline constexpr const char* kLegacyKey = "notify_im_group";

enum class Category { PrivateIm, GroupChat, LocalChat, WorldAlerts };
inline const char* keyFor(Category c) {
  switch (c) {
    case Category::PrivateIm: return "notify_private_im";
    case Category::GroupChat: return "notify_group_chat";
    case Category::LocalChat: return "notify_local_chat";
    case Category::WorldAlerts: return "notify_world_alerts";
  }
  return "";
}
inline bool defaultFor(Category c) {
  return c != Category::LocalChat; /* local chat opt-in */
}
inline std::vector<std::string> categoryKeys() {
  return {"notify_private_im", "notify_group_chat",
          "notify_local_chat", "notify_world_alerts"};
}

/* Stored snapshot as read from QSettings: nullopt = absent
 * or corrupt (caller maps non-bool variants to nullopt). */
struct Stored {
  std::optional<bool> privateIm, groupChat, localChat, worldAlerts;
  std::optional<bool> legacyImGroup;
};
enum class Provenance { Explicit, Legacy, Default };
struct Resolved {
  bool privateIm, groupChat, localChat, worldAlerts;
  Provenance privateProv, groupProv, localProv, worldProv;
  bool legacyDerived() const { return privateIm || groupChat; }
  bool get(Category c) const {
    switch (c) {
      case Category::PrivateIm: return privateIm;
      case Category::GroupChat: return groupChat;
      case Category::LocalChat: return localChat;
      case Category::WorldAlerts: return worldAlerts;
    }
    return false;
  }
  Provenance provenance(Category c) const {
    switch (c) {
      case Category::PrivateIm: return privateProv;
      case Category::GroupChat: return groupProv;
      case Category::LocalChat: return localProv;
      case Category::WorldAlerts: return worldProv;
    }
    return Provenance::Default;
  }
  int32_t activeCount() const {
    return (privateIm ? 1 : 0) + (groupChat ? 1 : 0) +
           (localChat ? 1 : 0) + (worldAlerts ? 1 : 0);
  }
};
inline Resolved resolve(const Stored& s) {
  Resolved r;
  auto split = [&](std::optional<bool> own, Category c, bool& v,
                   Provenance& p) {
    if (own) { v = *own; p = Provenance::Explicit; }
    else if (s.legacyImGroup) { v = *s.legacyImGroup; p = Provenance::Legacy; }
    else { v = defaultFor(c); p = Provenance::Default; }
  };
  split(s.privateIm, Category::PrivateIm, r.privateIm, r.privateProv);
  split(s.groupChat, Category::GroupChat, r.groupChat, r.groupProv);
  if (s.localChat) { r.localChat = *s.localChat; r.localProv = Provenance::Explicit; }
  else { r.localChat = defaultFor(Category::LocalChat); r.localProv = Provenance::Default; }
  if (s.worldAlerts) { r.worldAlerts = *s.worldAlerts; r.worldProv = Provenance::Explicit; }
  else { r.worldAlerts = defaultFor(Category::WorldAlerts); r.worldProv = Provenance::Default; }
  return r;
}

struct TogglePlan {
  bool changed = false;
  bool persistOwnKey = false;
  bool writeLegacy = false;
  bool legacyValue = false;
  bool notify = false;
  Resolved next{};
};
inline TogglePlan setCategory(const Resolved& cur, Category c, bool on) {
  TogglePlan p; p.next = cur;
  if (cur.get(c) == on) return p; /* D-C622-3 equality guard */
  p.changed = p.persistOwnKey = p.notify = true;
  switch (c) {
    case Category::PrivateIm:
      p.next.privateIm = on; p.next.privateProv = Provenance::Explicit; break;
    case Category::GroupChat:
      p.next.groupChat = on; p.next.groupProv = Provenance::Explicit; break;
    case Category::LocalChat:
      p.next.localChat = on; p.next.localProv = Provenance::Explicit; break;
    case Category::WorldAlerts:
      p.next.worldAlerts = on; p.next.worldProv = Provenance::Explicit; break;
  }
  p.legacyValue = p.next.legacyDerived();
  p.writeLegacy = p.legacyValue != cur.legacyDerived();
  return p;
}

/* D-C622-4: c512 guard input pref, per event kind. */
inline bool prefEnabledFor(bgnotify::EventKind k, const Resolved& r) {
  switch (bgnotify::channelFor(k)) {
    case bgnotify::Channel::PrivateIm: return r.privateIm;
    case bgnotify::Channel::GroupChat: return r.groupChat;
    case bgnotify::Channel::LocalChat: return r.localChat;
    case bgnotify::Channel::WorldAlerts: return r.worldAlerts;
  }
  return false;
}
inline bool categorySettingsOk() {
  Stored empty; auto d = resolve(empty);
  Stored legacyOff; legacyOff.legacyImGroup = false;
  auto l = resolve(legacyOff);
  auto noop = setCategory(d, Category::PrivateIm, true);
  auto off = setCategory(d, Category::PrivateIm, false);
  return d.privateIm && d.groupChat && !d.localChat && d.worldAlerts &&
         !l.privateIm && !l.groupChat && l.localProv == Provenance::Default &&
         !noop.changed && !noop.notify && off.changed && !off.writeLegacy &&
         off.legacyValue;
}
inline std::vector<std::string> stringKeys() {
  return {"include/linkpoint_linux/NotificationCategorySettings.h",
          "background_notifications_harness",
          "docs/C622-NOTIFICATION-CATEGORY-SETTINGS-PARAMETERS.md",
          "notify_private_im", "notify_group_chat",
          "notify_world_alerts", "notify_im_group"};
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f, bool g,
                   bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::notifycat
