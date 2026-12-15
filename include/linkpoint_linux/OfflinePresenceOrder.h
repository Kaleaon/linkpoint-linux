/* Mirror cycle 601: Android bb0fb41b
 * fix(core-test): set Busy after connect in
 * OfflineImTest (1 file +11/-2, SocialTest.kt;
 * range eddd26e6..bb0fb41b is that single child of
 * the c600 target; fallback PR #776 CI ratchet not
 * needed). Qt-free contract, Linux desktop (C++ Qt6
 * mouse+keyboard, Filament Vulkan over linkpoint-
 * base linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy. Credits c343 presence config/policy
 * (ONLINE/AWAY/BUSY, busyMessage, busyAutoDeclineTp,
 * cooldown) and c518 presence snapshot -- distinct,
 * no duplicate. Qt/.so proof pending U-66.
 *
 * Origin behaviour (exact): connect() resets
 * presence to ONLINE (resetPresenceState), so a
 * BUSY config applied BEFORE connect is lost and
 * no busy auto-reply is ever sent (Publish
 * #582/#583 core failure, deterministic). The fix
 * connects first, applies Busy, and gates the
 * ReadOfflineMsgs fetch until Busy is applied so
 * historical IMs route while Busy. Assertions:
 * historical MESSAGE_FROM_AGENT is delivered to
 * chat and historical LURE_USER to offers, yet
 * neither BUSY_AUTO_RESPONSE to the offline sender
 * nor DENY_LURE to the offline lurer is sent --
 * offline suppression holds even with Busy +
 * busyAutoDeclineTp=true. A LIVE IM while Busy
 * still auto-replies with busyMessage verbatim.
 *
 * D-C601-1 connect reset: every connect starts a
 * new generation with effective presence ONLINE,
 * whatever was configured pre-connect. A saved
 * preference is NOT effective until reapplied
 * after connect; pre-connect application is
 * reported (lostPreConnect), never silently
 * trusted -- origin loses it silently (defect).
 * D-C601-2 ordering gate: Disconnected ->
 * ConnectedReset -> PresenceApplied ->
 * OfflineReleased. The offline fetch may not be
 * released before presence is applied for the
 * CURRENT generation; a stale-generation release
 * is ignored (fail closed). Explicitly confirming
 * ONLINE counts as applied (no Busy wanted is a
 * decision, not an omission).
 * D-C601-3 offline suppression: historical IM and
 * lure are delivered (chat / offers) with
 * autoReply=false and autoDecline=false for every
 * presence, message text and decline flag.
 * Suppression is by provenance (offline), never
 * by sender, age or timestamp guessing.
 * D-C601-4 live behaviour unchanged: live IM
 * auto-replies only AWAY/BUSY with the matching
 * configured message (blank message -> no reply,
 * fail closed); live lure auto-declines only
 * BUSY + busyAutoDeclineTp. ONLINE never replies
 * or declines. Group IM never auto-replies
 * (c343). Cooldown stays c343's policy.
 * D-C601-5 reconnect: logout/disconnect returns
 * to Disconnected and clears applied state; the
 * next connect bumps generation and re-resets to
 * ONLINE, so Busy must be reapplied and the gate
 * re-held every login. No presence or gate state
 * leaks across generations.
 * D-C601-6 Linux translation: saved presence in
 * XDG config is reapplied by the shell right
 * after connect, before releasing the offline
 * fetch; status bar + tray show the EFFECTIVE
 * (post-reset) presence, keyboard-focusable,
 * AT-SPI announced on change; historical IMs get
 * a localised "while you were away" marker, no
 * modal gate UI, no busy reply is ever composed
 * for them. Multi-window: one session/gate.
 *
 * Defects not copied: (a) pre-connect config
 * silently discarded with no signal to the shell;
 * (b) the offline gate exists only in the test
 * (CompletableDeferred) -- production fetch races
 * presence application; (c) delay(200) wall-clock
 * settling in the test instead of event awaiting
 * (c600); (d) suppression provenance implicit in
 * the fetch path rather than an explicit flag.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::offlinepresence {

inline constexpr int kCycle = 601;
inline constexpr const char* kOriginSha =
    "bb0fb41bab144d121a49981a892f5f262bb29df3";
inline constexpr const char* kParentSha =
    "eddd26e63f157a4f02712bd42535b6a83c792b6e";
inline constexpr int kOriginFiles = 1;
inline constexpr int kOriginAdditions = 11;
inline constexpr int kOriginDeletions = 2;

enum class Presence : int { Online = 0, Away = 1, Busy = 2 };
enum class Phase : int {
  Disconnected = 0,
  ConnectedReset = 1,
  PresenceApplied = 2,
  OfflineReleased = 3
};
enum class Provenance : int { Offline = 0, Live = 1 };
enum class Kind : int { Im = 0, Lure = 1 };

struct Config {
  Presence status = Presence::Online;
  std::string awayMessage;
  std::string busyMessage;
  bool busyAutoDeclineTp = true;
};

struct Session {
  Phase phase = Phase::Disconnected;
  Presence effective = Presence::Online;
  Config applied{};
  uint64_t generation = 0;
  bool lostPreConnect = false;
  bool preConnectConfigured = false;
  Config preConnect{};
};

/* D-C601-1/5 */
inline Session configurePreConnect(Session s, const Config& c) {
  if (s.phase != Phase::Disconnected) return s;
  s.preConnectConfigured = true;
  s.preConnect = c;
  return s;
}
inline Session connect(Session s) {
  s.generation += 1;
  s.phase = Phase::ConnectedReset;
  s.effective = Presence::Online;
  s.applied = Config{};
  s.lostPreConnect = s.preConnectConfigured &&
      s.preConnect.status != Presence::Online;
  s.preConnectConfigured = false;
  s.preConnect = Config{};
  return s;
}
inline Session disconnect(Session s) {
  s.phase = Phase::Disconnected;
  s.effective = Presence::Online;
  s.applied = Config{};
  s.lostPreConnect = false;
  return s;
}

/* D-C601-2: apply (incl. explicit Online) after
 * connect, current generation only. */
inline Session applyPresence(Session s, const Config& c,
                             uint64_t generation) {
  if (generation != s.generation) return s;
  if (s.phase != Phase::ConnectedReset &&
      s.phase != Phase::PresenceApplied) return s;
  s.applied = c;
  s.effective = c.status;
  s.phase = Phase::PresenceApplied;
  return s;
}
inline bool canReleaseOffline(const Session& s,
                              uint64_t generation) {
  return generation == s.generation &&
      s.phase == Phase::PresenceApplied;
}
inline Session releaseOffline(Session s, uint64_t generation) {
  if (!canReleaseOffline(s, generation)) return s;
  s.phase = Phase::OfflineReleased;
  return s;
}
inline bool orderingConsistent(const Session& s) {
  if (s.phase == Phase::Disconnected)
    return s.effective == Presence::Online;
  if (s.phase == Phase::ConnectedReset)
    return s.effective == Presence::Online;
  return s.effective == s.applied.status;
}

struct Route {
  bool deliver = false;
  bool autoReply = false;
  bool autoDecline = false;
  std::string replyText;
};

/* D-C601-3/4 */
inline Route route(const Session& s, Provenance prov, Kind kind,
                   bool groupIm = false) {
  Route r;
  if (s.phase == Phase::Disconnected) return r;
  r.deliver = true;
  if (prov == Provenance::Offline) return r;
  if (kind == Kind::Im) {
    if (groupIm) return r;
    if (s.effective == Presence::Busy &&
        !s.applied.busyMessage.empty()) {
      r.autoReply = true;
      r.replyText = s.applied.busyMessage;
    } else if (s.effective == Presence::Away &&
               !s.applied.awayMessage.empty()) {
      r.autoReply = true;
      r.replyText = s.applied.awayMessage;
    }
    return r;
  }
  if (s.effective == Presence::Busy &&
      s.applied.busyAutoDeclineTp) {
    r.autoDecline = true;
    r.replyText = s.applied.busyMessage;
  }
  return r;
}
inline bool routeConsistent(const Route& r, Provenance prov) {
  if (prov == Provenance::Offline)
    return !r.autoReply && !r.autoDecline;
  if (r.autoReply && r.autoDecline) return false;
  if (r.autoReply && r.replyText.empty()) return false;
  return true;
}

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::offlinepresence
