/* Mirror cycle 512: Android PR #382 consolidate background
 * notifications into BackgroundNotificationManager. Qt-free
 * exact contract, Linux desktop (mouse+keyboard, resizable
 * multi-window, XDG config, freedesktop Notifications /
 * StatusNotifier tray / AT-SPI, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Android origin: PR #382 merge
 * fea8865c9b9f31272fa3ee10196a6c05cac631ca, head
 * 45702e846a94ec01b2c925e20e2f1cf883e6f9d7, base
 * 3bb6ed93c20416397c8834dbabe09b0ec6b39301, 7 files
 * +584/-71, read exact via PAT (gh.py GET pulls/382 +
 * pulls/382/files, GH_LIMIT=1000000, uppercase).
 * Credits LiveRegionsPanelFocus.h (c497 live regions /
 * panel focus), SystemDialog.h (DND/zen suppression),
 * WorldHudSlots.h (zen/DND slots), DisconnectOrdering.h
 * (c507 reconnect). No prior Linux background-notification
 * contract existed (grep: no private_im/group_chat owner).
 * Camera-bookmark Linux leg still owed; noted, not
 * claimed, no scope-creep this cycle.
 *
 * D-C512-1: canonical channels. Exactly four, in order:
 * private_im, group_chat, local_chat, world_alerts
 * (separate from the connection/foreground-service
 * channel). Registration plan: create the four canonical
 * first, then delete retired legacy ids localChat,
 * groupChat, privateIM. Linux: freedesktop categories
 * im.received / im.received / im.received / presence;
 * urgency normal except world_alerts critical; legacy
 * deletion maps to dropping stale .desktop notification
 * categories / tray ids on first registration only.
 * D-C512-2: group-chat tracking by entry id, not list
 * size. First emission baselines each non-empty group at
 * max(id) and notifies nothing. Later, fresh = entries
 * with id > lastId (list order preserved); a newly
 * active group's first message notifies; a sliding
 * window at MAX_GROUP_CHAT_PER_SESSION=500 still
 * notifies (size unchanged, ids advance). Hardened:
 * empty list / empty map / group removal RETAINS lastId
 * (Android clears/removes, so a refill re-notifies old
 * entries -- defect c); duplicate ids in one emission
 * notify once (defect d).
 * D-C512-3: group notices. Seen-id set; first non-empty
 * emission baselines silently; each unseen notice id
 * posts once on group_chat with showNotices=true.
 * Empty emission before any notice ends baselining
 * (first later notice posts). Hardened: empty emission
 * after notices retains the seen set (Android clears
 * it, replaying re-added notices -- defect c). Chat-log
 * persistence is a separate always-on path: it runs
 * regardless of foreground/DND and never posts; the
 * notification manager is the SINGLE posting owner
 * (Android keeps a forwarding logger beside the new
 * observer -- double-post risk, defect f).
 * D-C512-4: guards, all six event kinds (private IM,
 * object IM, local chat, group chat, group notice,
 * world alert): suppress when app in foreground, when
 * doNotDisturb, when outgoing (chat kinds), or when the
 * per-kind preference is off (defaults: private/group/
 * world on, local chat OFF). #382 adds the DND guard to
 * chat + group message; notice/world already had it.
 * Hardened: DND/foreground suppression still records
 * unread for the tray badge and advances trackers, so
 * nothing replays when DND lifts (Android drops the
 * entry from the card entirely -- defect h).
 * D-C512-5: deep-link parse. destination required;
 * targetId UUID-validated (malformed -> no target, link
 * still valid); displayName trimmed, blank -> none;
 * showNotices/reconnect true only for case-insensitive
 * "true" (string form) or boolean true (typed form,
 * #382 adds boolean showNotices); anything else false.
 * D-C512-6: deep-link routing. Private IM with target:
 * open thread (label = displayName, else known name,
 * else catalogue fallback), clear its unread. Group
 * chat with target: open group, set notice target iff
 * showNotices, clear group unread. Either without
 * target: open chat tab only. Local chat: select
 * sub-view mode 0 with a fresh nav sequence, open chat
 * tab, clear local unread. World alerts: open drawer.
 * reconnect=true retries recovery only while state is
 * RECONNECTING. Linux: notification default action /
 * tray activation raises the owning window (multi-
 * window: the window holding that chat), AT-SPI live
 * region announces via c497 coalescer, never steals
 * keyboard focus.
 * D-C512-7: keys + plan. Unread keys im:<id>,
 * group:<id>, notice:<id>; group key for messages and
 * notice key per notice are distinct (a notice does
 * not clear group-message unread and vice versa).
 *
 * Defects not copied: (a) PR body claims deletions
 * (notifications/ package, ChatScreen/MainActivity/
 * strings) absent from the actual 7-file diff -- body
 * not mirrored, diff is truth; (b) duplicate
 * LEGACY_CHANNEL_IDS + RETIRED_LEGACY_CHANNEL_IDS and
 * two register helpers -- one list, one plan here;
 * (c) tracker clear-on-empty replay (D-C512-2/3);
 * (d) non-monotonic/duplicate id handling unspecified;
 * (e) boolean-extra form added for showNotices only,
 * reconnect/target stay string-only -- typed parse
 * uniform here; (f) logger forwarding beside new
 * observer (double-post risk); (g) unrelated bake-mutex
 * + wearablesRequestSent CAS bundled in #382 -- not
 * mirrored in this slice (CAS never reset in diff:
 * could block re-request forever; separate queue);
 * (h) DND drop loses unread (D-C512-4); (i) hardcoded
 * English fallbacks Group/Member/Resident -- catalogue
 * keys here; (j) foreground check is a single boolean
 * -- Linux multi-window: suppress only if the owning
 * chat window is focused, other windows still notify
 * via tray (modelled as owningWindowFocused input).
 */
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace linkpoint::bgnotify {

inline constexpr int kPr = 382;
inline constexpr int kMaxGroupChatPerSession = 500;
inline constexpr int kChannelCount = 4;
inline constexpr int kLegacyCount = 3;
inline constexpr int kEventKindCount = 6;
inline constexpr const char* kMergeSha =
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr const char* kHeadSha =
    "45702e846a94ec01b2c925e20e2f1cf883e6f9d7";

enum class Channel { PrivateIm, GroupChat, LocalChat, WorldAlerts };
inline const char* channelId(Channel c) {
  switch (c) {
    case Channel::PrivateIm: return "private_im";
    case Channel::GroupChat: return "group_chat";
    case Channel::LocalChat: return "local_chat";
    case Channel::WorldAlerts: return "world_alerts";
  }
  return "";
}
inline const char* channelCategory(Channel c) {
  return c == Channel::WorldAlerts ? "presence" : "im.received";
}
inline int channelUrgency(Channel c) { /* freedesktop 0/1/2 */
  return c == Channel::WorldAlerts ? 2 : 1;
}
inline std::vector<std::string> canonicalChannelIds() {
  return {"private_im", "group_chat", "local_chat", "world_alerts"};
}
inline std::vector<std::string> retiredLegacyChannelIds() {
  return {"localChat", "groupChat", "privateIM"};
}
/* Registration plan: create canonical, then delete legacy. */
inline std::vector<std::pair<std::string, std::string>>
registrationPlan() {
  std::vector<std::pair<std::string, std::string>> p;
  for (auto& id : canonicalChannelIds()) p.emplace_back("create", id);
  for (auto& id : retiredLegacyChannelIds()) p.emplace_back("delete", id);
  return p;
}

enum class EventKind {
  PrivateIm, ObjectIm, LocalChat, GroupChat, GroupNotice, WorldAlert
};
inline Channel channelFor(EventKind k) {
  switch (k) {
    case EventKind::PrivateIm: case EventKind::ObjectIm:
      return Channel::PrivateIm;
    case EventKind::LocalChat: return Channel::LocalChat;
    case EventKind::GroupChat: case EventKind::GroupNotice:
      return Channel::GroupChat;
    case EventKind::WorldAlert: return Channel::WorldAlerts;
  }
  return Channel::WorldAlerts;
}
inline bool defaultEnabled(EventKind k) {
  return k != EventKind::LocalChat; /* local chat opt-in */
}
enum class Suppress { None, Foreground, DoNotDisturb, Outgoing, PrefOff };
struct GuardInput {
  bool owningWindowFocused = false;
  bool doNotDisturb = false;
  bool outgoing = false;
  bool prefEnabled = true;
};
struct GuardResult {
  bool post = false;
  bool recordUnread = true; /* hardened D-C512-4 */
  Suppress reason = Suppress::None;
};
inline GuardResult guard(EventKind k, const GuardInput& in) {
  GuardResult r;
  bool chatKind = k != EventKind::WorldAlert && k != EventKind::GroupNotice;
  if (in.owningWindowFocused) r.reason = Suppress::Foreground;
  else if (in.doNotDisturb) r.reason = Suppress::DoNotDisturb;
  else if (chatKind && in.outgoing) r.reason = Suppress::Outgoing;
  else if (!in.prefEnabled) r.reason = Suppress::PrefOff;
  r.post = r.reason == Suppress::None;
  r.recordUnread = r.reason != Suppress::Outgoing;
  return r;
}

/* D-C512-2 group-chat id tracker (hardened retention). */
struct GroupChatTracker {
  bool firstEmission = true;
  std::unordered_map<std::string, int64_t> lastId;
  /* Returns fresh entry ids per group, emission order. */
  std::vector<std::pair<std::string, int64_t>> onEmission(
      const std::vector<std::pair<std::string,
          std::vector<int64_t>>>& byGroup) {
    std::vector<std::pair<std::string, int64_t>> fresh;
    if (firstEmission) {
      firstEmission = false;
      for (auto& [gid, ids] : byGroup)
        for (int64_t id : ids)
          if (!lastId.count(gid) || id > lastId[gid]) lastId[gid] = id;
      return fresh;
    }
    for (auto& [gid, ids] : byGroup) {
      if (ids.empty()) continue; /* retain lastId: defect c */
      int64_t prev = lastId.count(gid) ? lastId[gid] : -1;
      int64_t mx = prev;
      std::unordered_set<int64_t> emitted;
      for (int64_t id : ids) {
        if (id > mx) mx = id;
        if (id > prev && emitted.insert(id).second)
          fresh.emplace_back(gid, id);
      }
      lastId[gid] = mx;
    }
    return fresh; /* empty map: retain all, defect c */
  }
};

/* D-C512-3 group-notice seen-id tracker. */
struct GroupNoticeTracker {
  bool firstEmission = true;
  std::unordered_set<std::string> seen;
  std::vector<std::string> onEmission(
      const std::vector<std::string>& noticeIds) {
    std::vector<std::string> fresh;
    if (noticeIds.empty()) { firstEmission = false; return fresh; }
    if (firstEmission) {
      firstEmission = false;
      for (auto& id : noticeIds) seen.insert(id);
      return fresh;
    }
    for (auto& id : noticeIds)
      if (seen.insert(id).second) fresh.push_back(id);
    return fresh; /* seen retained across empty: defect c */
  }
};

/* D-C512-5/6 deep link. */
enum class Destination { PrivateIm, GroupChat, LocalChat, WorldAlerts, Invalid };
struct DeepLink {
  Destination destination = Destination::Invalid;
  std::string targetId;    /* empty = none */
  std::string displayName; /* empty = none */
  bool showNotices = false;
  bool reconnect = false;
  bool valid = false;
};
inline bool isUuid(const std::string& s) {
  if (s.size() != 36) return false;
  for (size_t i = 0; i < s.size(); i++) {
    bool dash = i == 8 || i == 13 || i == 18 || i == 23;
    char c = s[i];
    if (dash) { if (c != '-') return false; }
    else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
               (c >= 'A' && c <= 'F'))) return false;
  }
  return true;
}
inline bool parseBoolTrue(const std::string& s) {
  std::string t;
  for (char c : s) t += (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
  return t == "true";
}
inline std::string trim(const std::string& s) {
  size_t a = s.find_first_not_of(" \t\r\n");
  if (a == std::string::npos) return "";
  size_t b = s.find_last_not_of(" \t\r\n");
  return s.substr(a, b - a + 1);
}
inline DeepLink parseDeepLink(const std::string& destination,
                              const std::string& targetId,
                              const std::string& displayName,
                              const std::string& showNotices,
                              bool showNoticesTyped, bool hasTyped,
                              const std::string& reconnect) {
  DeepLink d;
  if (destination == "PRIVATE_IM") d.destination = Destination::PrivateIm;
  else if (destination == "GROUP_CHAT") d.destination = Destination::GroupChat;
  else if (destination == "LOCAL_CHAT") d.destination = Destination::LocalChat;
  else if (destination == "WORLD_ALERTS") d.destination = Destination::WorldAlerts;
  else return d;
  d.valid = true;
  if (isUuid(targetId)) d.targetId = targetId;
  d.displayName = trim(displayName);
  d.showNotices = parseBoolTrue(showNotices) || (hasTyped && showNoticesTyped);
  d.reconnect = parseBoolTrue(reconnect);
  return d;
}
enum class Route { OpenPrivateIm, OpenGroup, OpenLocalChat,
                   OpenChatTab, OpenDrawer, None };
struct RouteResult {
  Route route = Route::None;
  std::string labelKey;   /* catalogue key or literal name */
  bool labelIsLiteral = false;
  bool setNoticeTarget = false;
  int localChatMode = -1;
  bool clearUnread = false;
  bool retryRecovery = false;
};
inline RouteResult route(const DeepLink& d, const std::string& knownName,
                         bool reconnecting) {
  RouteResult r;
  if (!d.valid) return r;
  r.retryRecovery = d.reconnect && reconnecting;
  auto label = [&](const char* fallbackKey) {
    if (!d.displayName.empty()) { r.labelKey = d.displayName; r.labelIsLiteral = true; }
    else if (!knownName.empty()) { r.labelKey = knownName; r.labelIsLiteral = true; }
    else r.labelKey = fallbackKey; /* catalogue, defect i */
  };
  switch (d.destination) {
    case Destination::PrivateIm:
      if (!d.targetId.empty()) {
        r.route = Route::OpenPrivateIm; r.clearUnread = true;
        label("notify.fallback_resident");
      } else r.route = Route::OpenChatTab;
      break;
    case Destination::GroupChat:
      if (!d.targetId.empty()) {
        r.route = Route::OpenGroup; r.clearUnread = true;
        r.setNoticeTarget = d.showNotices;
        label("notify.fallback_group");
      } else r.route = Route::OpenChatTab;
      break;
    case Destination::LocalChat:
      r.route = Route::OpenLocalChat; r.localChatMode = 0;
      r.clearUnread = true;
      break;
    case Destination::WorldAlerts:
      r.route = Route::OpenDrawer;
      break;
    case Destination::Invalid: break;
  }
  return r;
}

inline std::string privateImKey(const std::string& id) { return "im:" + id; }
inline std::string groupChatKey(const std::string& id) { return "group:" + id; }
inline std::string groupNoticeKey(const std::string& id) { return "notice:" + id; }
inline std::string senderFallbackKey() { return "notify.fallback_member"; }

/* Single-owner plan (D-C512-3/7): logger never posts,
 * manager posts once, trackers advance under suppression. */
inline bool planOk(bool loggerAlwaysOn, bool loggerPosts,
                   bool managerSingleOwner, bool trackerAdvancesSuppressed,
                   bool unreadRecordedSuppressed, bool canonicalOnly,
                   bool legacyDeletedAfterCreate, bool dndAllKinds,
                   bool focusIsOwningWindow, bool noFocusSteal) {
  return loggerAlwaysOn && !loggerPosts && managerSingleOwner &&
         trackerAdvancesSuppressed && unreadRecordedSuppressed &&
         canonicalOnly && legacyDeletedAfterCreate && dndAllKinds &&
         focusIsOwningWindow && noFocusSteal;
}
inline std::vector<std::string> stringKeys() {
  return {"notify.fallback_resident", "notify.fallback_group",
          "notify.fallback_member", "notify.channel.private_im",
          "notify.channel.group_chat", "notify.channel.local_chat",
          "notify.channel.world_alerts"};
}
}  // namespace linkpoint::bgnotify
