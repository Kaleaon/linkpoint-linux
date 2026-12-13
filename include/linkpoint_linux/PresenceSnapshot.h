/* Mirror cycle 518: Android PR #393 presence widget /
 * Quick Settings tiles, bounded slice only:
 * SessionPresenceSnapshot normalization +
 * SessionPresenceThrottler + widget/tile presentation
 * and toggle mapping. Qt-free exact contract, Linux
 * desktop (C++ Qt6, keyboard-first, XDG config,
 * Filament Vulkan over linkpoint-base linuxX64/
 * linuxArm64 .so C ABI) -- translation, never copy.
 * Android origin: PR #393 merge
 * bf74eede33fc67e52c71c43c6c538b018f28ccb3, head
 * f481572131b16ed7849972574f2f39954a478627, base
 * 671b9b4e3f4ee569fa9275c1f80d8d2ff0a301a4, 19 files
 * +4908/-3290 (exact via PAT gh.py pulls/393+files;
 * the bulk is gradle verification-keyring churn for
 * the Glance dependency, not behaviour). Credits
 * c343 presence status/config (PresenceStatus
 * ONLINE/AWAY/BUSY, fromKey name case-insensitive
 * default ONLINE, setPresence), c512 background
 * notifications (unread/deep-link guards) -- distinct,
 * no duplicate. Camera-bookmark Linux leg still owed.
 *
 * D-C518-1: snapshot + normalization. Fields:
 * connected, regionName (nullable), onlineFriends-
 * Count, unreadImCount, voiceActive, voiceMuted,
 * presenceStatus (default ONLINE). normalized():
 * disconnected collapses to OFFLINE wholesale (every
 * other field zeroed, status ONLINE -- a stale region
 * or count never survives disconnect); connected:
 * region trimmed, blank -> null, counts clamped
 * >= 0, voiceMuted forced false when voice inactive.
 * isAway = connected && (AWAY || BUSY) -- Android's
 * name conflates Busy into "away" for accent purposes;
 * pinned exact, presentation keeps Busy distinct.
 * Hardened: region control characters stripped and
 * capped at 128 bytes (Android trims only -- an
 * unbounded region string reaches a tray tooltip /
 * D-Bus property verbatim there).
 * D-C518-2: throttler. Default min interval 750 ms.
 * Duplicate of last published -> suppressed (and any
 * pending snapshot cleared). Immediate bypass:
 * first publish, forceImmediate, connected / region /
 * voiceActive / voiceMuted / presenceStatus change,
 * unread IM INCREASE (arrival); or cooldown elapsed.
 * Otherwise (friend-count churn, unread decrease)
 * the latest candidate is retained as pending and
 * flushIfDue publishes it once the interval elapsed
 * (or forced); flush of a duplicate is a no-op.
 * reset() clears published/pending/clock. Hardened:
 * minIntervalMs <= 0 falls back to 750 (Android
 * accepts it and silently disables throttling);
 * timestamps are monotonic milliseconds supplied by
 * the caller (Android store defaults to wall-clock
 * System.currentTimeMillis -- a clock step there
 * stalls or bursts the throttle; Linux steady_clock).
 * D-C518-3: presentation (widget -> tray tooltip /
 * status item). Offline: regionTitle "Offline",
 * statusBadge "Offline", friends 0, no unread badge.
 * Connected: regionTitle = region or em-dash when
 * unknown, badge Online/Away/Busy, unread badge
 * absent at 0, decimal 1..99, "99+" above 99.
 * Accent class: offline / away (AWAY and BUSY) /
 * online. Quick-launch destinations world/chat/
 * people (wire value, tab name WORLD/CHAT/PEOPLE,
 * label World/Chat/People); unknown wire -> none.
 * D-C518-4: toggle tiles (-> tray menu actions).
 * Voice: disconnected -> unavailable/"Offline";
 * connected, no voice -> unavailable/"Voice off";
 * live+muted -> inactive/"Muted"; live+unmuted ->
 * active/"Mic live"; label "Linkpoint Voice".
 * Away: disconnected -> unavailable/"Offline",
 * label "Linkpoint Away"; ONLINE -> inactive/
 * "Online"; AWAY -> active/"Away"; BUSY -> active/
 * "Busy" with label "Linkpoint Busy". Toggle:
 * ONLINE -> AWAY, AWAY/BUSY -> ONLINE (Busy is not
 * reachable from the tile). Click guards: voice
 * toggle only when connected && voiceActive; away
 * toggle only when connected; otherwise no-op.
 * D-C518-5: store + persistence. Push-only: no
 * polling, no periodic refresh (Android widget
 * updatePeriodMillis=0; Linux: no poll timer, only
 * a single-shot flush timer at the throttle
 * deadline -- Android never schedules flushPending,
 * so a trailing friend-count state can sit unpublished
 * indefinitely; not copied). Persisted keys under
 * "linkpoint_session_presence": connected,
 * region_name, online_friends, unread_im,
 * voice_active, voice_muted, presence_status (enum
 * NAME). Hardened: a persisted connected snapshot is
 * NEVER trusted at startup -- Android hydrates it
 * verbatim, so after a crash the widget shows a live
 * region/friends for a dead session until the service
 * next publishes; Linux shows OFFLINE until a live
 * session confirms (sanitizePersisted). Dispatch is
 * single-threaded in publish order (Android sets its
 * StateFlow and dispatches outside the lock, so two
 * publishers can land out of order; refresh errors
 * are swallowed by runCatching -- Linux logs them).
 * D-C518-6: remainder of PR #393, recorded exact,
 * unmirrored on Linux: Jetpack Glance widget +
 * presence_widget_info (xml + xml-v31), QS
 * TileServices + manifest entries + 4 drawable
 * icons + strings, ViewerService/ViewerHost observer
 * wiring (session state/region/friends/chatUnread/
 * voice/presenceConfig flows), MainActivity deep-
 * link handling, glance-appwidget 1.1.1 dependency +
 * verification metadata/keyring. Linux equivalents
 * (QSystemTrayIcon, D-Bus StatusNotifierItem, KDE
 * plasmoid / GNOME extension) are shell work behind
 * the Qt6/.so gate, not this contract slice.
 * D-C518-7: Linux translation. One session, one
 * store; every window observes the same snapshot
 * (multi-window never publishes per-window). Tray
 * icon + tooltip from D-3, keyboard-accessible tray
 * menu actions from D-4 (Voice mute, Away toggle,
 * World/Chat/People raise-window), XDG state file
 * for D-5 keys, monotonic clock for D-2. Where no
 * tray/StatusNotifier host exists (bare Wayland),
 * the contract still drives the in-window status
 * strip -- absence of a tray never blocks presence.
 * No Filament/Vulkan surface in this slice.
 *
 * Defects not copied: (a) persisted connected
 * snapshot hydrated as live after process death;
 * (b) trailing pending snapshot never scheduled for
 * flush; (c) wall-clock throttle timestamps;
 * (d) minIntervalMs <= 0 silently disables throttle;
 * (e) publish dispatch outside the lock (out-of-order
 * landing) + refresh errors swallowed; (f) unread
 * decrease throttled, badge can sit stale up to the
 * interval (pinned exact in D-2, flagged); (g) region
 * string unbounded/unsanitised into UI surfaces;
 * (h) isAway naming conflates BUSY; (i) OFFLINE
 * resets presenceStatus to ONLINE, losing the away
 * preference from the snapshot (display-only; the
 * c343 config remains the preference owner).
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::presence {

inline constexpr int kPr = 393;
inline constexpr const char* kMergeSha =
    "bf74eede33fc67e52c71c43c6c538b018f28ccb3";
inline constexpr const char* kHeadSha =
    "f481572131b16ed7849972574f2f39954a478627";
inline constexpr int64_t kDefaultMinIntervalMs = 750;
inline constexpr int kUnreadBadgeCap = 99;
inline constexpr std::size_t kRegionMaxBytes = 128;
inline constexpr const char* kStoreName =
    "linkpoint_session_presence";

enum class Status : int { Online = 0, Away = 1, Busy = 2 };
inline const char* statusKey(Status s) {
  switch (s) {
    case Status::Away: return "AWAY";
    case Status::Busy: return "BUSY";
    case Status::Online: return "ONLINE";
  }
  return "ONLINE";
}
inline const char* statusShortLabel(Status s) {
  switch (s) {
    case Status::Away: return "Away";
    case Status::Busy: return "Busy";
    case Status::Online: return "Online";
  }
  return "Online";
}
/* c343 fromKey: enum NAME, case-insensitive, default
 * ONLINE; surrounding whitespace trimmed (hardened). */
inline Status statusFromKey(const std::string& key) {
  std::string k;
  for (char c : key)
    if (!std::isspace((unsigned char)c))
      k += (char)std::toupper((unsigned char)c);
  if (k == "AWAY") return Status::Away;
  if (k == "BUSY") return Status::Busy;
  return Status::Online;
}

inline std::string sanitizeRegion(const std::string& in) {
  std::string out;
  for (char c : in) {
    unsigned char u = (unsigned char)c;
    if (u < 0x20 || u == 0x7f) continue;
    out += c;
    if (out.size() >= kRegionMaxBytes) break;
  }
  std::size_t b = out.find_first_not_of(" \t");
  if (b == std::string::npos) return "";
  std::size_t e = out.find_last_not_of(" \t");
  return out.substr(b, e - b + 1);
}

struct Snapshot {
  bool connected = false;
  std::optional<std::string> regionName;
  int onlineFriendsCount = 0;
  int unreadImCount = 0;
  bool voiceActive = false;
  bool voiceMuted = false;
  Status presenceStatus = Status::Online;
  bool isAway() const {
    return connected && (presenceStatus == Status::Away ||
                         presenceStatus == Status::Busy);
  }
  Snapshot normalized() const {
    if (!connected) return Snapshot{};
    Snapshot s = *this;
    if (s.regionName) {
      std::string r = sanitizeRegion(*s.regionName);
      s.regionName = r.empty()
          ? std::nullopt
          : std::optional<std::string>(r);
    }
    s.onlineFriendsCount = std::max(0, s.onlineFriendsCount);
    s.unreadImCount = std::max(0, s.unreadImCount);
    if (!s.voiceActive) s.voiceMuted = false;
    return s;
  }
  bool operator==(const Snapshot& o) const {
    return connected == o.connected &&
           regionName == o.regionName &&
           onlineFriendsCount == o.onlineFriendsCount &&
           unreadImCount == o.unreadImCount &&
           voiceActive == o.voiceActive &&
           voiceMuted == o.voiceMuted &&
           presenceStatus == o.presenceStatus;
  }
  bool operator!=(const Snapshot& o) const {
    return !(*this == o);
  }
};
inline Snapshot offlineSnapshot() { return Snapshot{}; }

/* D-C518-2 */
inline bool isImmediatePriorityChange(const Snapshot& prev,
                                      const Snapshot& cur) {
  return prev.connected != cur.connected ||
         prev.regionName != cur.regionName ||
         prev.voiceActive != cur.voiceActive ||
         prev.voiceMuted != cur.voiceMuted ||
         prev.presenceStatus != cur.presenceStatus ||
         cur.unreadImCount > prev.unreadImCount;
}
struct Throttler {
  int64_t minIntervalMs = kDefaultMinIntervalMs;
  std::optional<Snapshot> lastPublished;
  int64_t lastPublishedAtMs = INT64_MIN;
  std::optional<Snapshot> pending;
  int64_t interval() const {
    return minIntervalMs > 0 ? minIntervalMs
                             : kDefaultMinIntervalMs;
  }
  bool hasPending() const { return pending.has_value(); }
  /* Deadline for the single-shot flush timer (D-5);
   * -1 when nothing pending. */
  int64_t pendingDeadlineMs() const {
    if (!pending) return -1;
    return lastPublishedAtMs + interval();
  }
  std::optional<Snapshot> submit(const Snapshot& candidate,
                                 int64_t nowMs,
                                 bool forceImmediate = false) {
    Snapshot n = candidate.normalized();
    if (lastPublished && *lastPublished == n) {
      pending.reset();
      return std::nullopt;
    }
    bool immediate = forceImmediate || !lastPublished ||
        isImmediatePriorityChange(*lastPublished, n) ||
        (nowMs - lastPublishedAtMs) >= interval();
    if (immediate) {
      lastPublished = n;
      lastPublishedAtMs = nowMs;
      pending.reset();
      return n;
    }
    pending = n;
    return std::nullopt;
  }
  std::optional<Snapshot> flushIfDue(int64_t nowMs,
                                     bool force = false) {
    if (!pending) return std::nullopt;
    if (!force && (nowMs - lastPublishedAtMs) < interval())
      return std::nullopt;
    Snapshot p = *pending;
    pending.reset();
    if (lastPublished && p == *lastPublished)
      return std::nullopt;
    lastPublished = p;
    lastPublishedAtMs = nowMs;
    return p;
  }
  void reset() {
    lastPublished.reset();
    lastPublishedAtMs = INT64_MIN;
    pending.reset();
  }
};

/* D-C518-3 */
enum class Accent : int { Offline = 0, Away = 1, Online = 2 };
struct Presentation {
  bool isConnected = false;
  std::string regionTitle = "Offline";
  std::string statusBadge = "Offline";
  int onlineFriendsCount = 0;
  std::optional<std::string> unreadImBadge;
  bool isAway = false;
  bool isVoiceMuted = false;
  Accent accent = Accent::Offline;
};
inline Presentation present(const Snapshot& in) {
  Snapshot n = in.normalized();
  Presentation p;
  if (!n.connected) return p;
  p.isConnected = true;
  p.regionTitle = n.regionName ? *n.regionName : "\xE2\x80\x94";
  p.statusBadge = statusShortLabel(n.presenceStatus);
  p.onlineFriendsCount = n.onlineFriendsCount;
  if (n.unreadImCount > kUnreadBadgeCap)
    p.unreadImBadge = "99+";
  else if (n.unreadImCount > 0)
    p.unreadImBadge = std::to_string(n.unreadImCount);
  p.isAway = n.isAway();
  p.isVoiceMuted = n.voiceMuted;
  p.accent = p.isAway ? Accent::Away : Accent::Online;
  return p;
}
enum class Destination : int { World = 0, Chat = 1, People = 2 };
inline const char* destinationWire(Destination d) {
  switch (d) {
    case Destination::Chat: return "chat";
    case Destination::People: return "people";
    case Destination::World: return "world";
  }
  return "world";
}
inline const char* destinationTab(Destination d) {
  switch (d) {
    case Destination::Chat: return "CHAT";
    case Destination::People: return "PEOPLE";
    case Destination::World: return "WORLD";
  }
  return "WORLD";
}
inline const char* destinationLabel(Destination d) {
  switch (d) {
    case Destination::Chat: return "Chat";
    case Destination::People: return "People";
    case Destination::World: return "World";
  }
  return "World";
}
inline std::optional<Destination> parseDestination(
    const std::string& wire) {
  if (wire == "world") return Destination::World;
  if (wire == "chat") return Destination::Chat;
  if (wire == "people") return Destination::People;
  return std::nullopt;
}

/* D-C518-4 */
enum class TileState : int {
  Unavailable = 0, Inactive = 1, Active = 2 };
struct TileModel {
  TileState state = TileState::Unavailable;
  std::string label;
  std::string subtitle;
};
inline TileModel voiceTile(const Snapshot& in) {
  Snapshot n = in.normalized();
  if (!n.connected)
    return {TileState::Unavailable, "Linkpoint Voice",
            "Offline"};
  if (!n.voiceActive)
    return {TileState::Unavailable, "Linkpoint Voice",
            "Voice off"};
  if (n.voiceMuted)
    return {TileState::Inactive, "Linkpoint Voice", "Muted"};
  return {TileState::Active, "Linkpoint Voice", "Mic live"};
}
inline TileModel awayTile(const Snapshot& in) {
  Snapshot n = in.normalized();
  if (!n.connected)
    return {TileState::Unavailable, "Linkpoint Away",
            "Offline"};
  switch (n.presenceStatus) {
    case Status::Away:
      return {TileState::Active, "Linkpoint Away", "Away"};
    case Status::Busy:
      return {TileState::Active, "Linkpoint Busy", "Busy"};
    case Status::Online:
      return {TileState::Inactive, "Linkpoint Away",
              "Online"};
  }
  return {TileState::Inactive, "Linkpoint Away", "Online"};
}
inline Status nextAwayToggleStatus(Status cur) {
  return cur == Status::Online ? Status::Away
                               : Status::Online;
}
inline bool canToggleVoice(const Snapshot& in) {
  Snapshot n = in.normalized();
  return n.connected && n.voiceActive;
}
inline std::optional<Status> awayToggleTarget(
    const Snapshot& in) {
  Snapshot n = in.normalized();
  if (!n.connected) return std::nullopt;
  return nextAwayToggleStatus(n.presenceStatus);
}

/* D-C518-5 */
inline std::vector<std::string> persistenceKeys() {
  return {"connected", "region_name", "online_friends",
          "unread_im", "voice_active", "voice_muted",
          "presence_status"};
}
/* Persisted state is display cache, never proof of a
 * live session: unconfirmed -> OFFLINE. */
inline Snapshot sanitizePersisted(const Snapshot& loaded,
                                  bool liveConfirmed) {
  if (!liveConfirmed) return offlineSnapshot();
  return loaded.normalized();
}

inline bool planOk(bool normalizedOffline, bool throttled,
                   bool immediateBypass, bool flushScheduled,
                   bool presentationExact, bool togglesGuarded,
                   bool pushOnly, bool staleNotTrusted,
                   bool singleStore, bool trayOptional) {
  return normalizedOffline && throttled && immediateBypass &&
         flushScheduled && presentationExact &&
         togglesGuarded && pushOnly && staleNotTrusted &&
         singleStore && trayOptional;
}
}  // namespace linkpoint::presence
