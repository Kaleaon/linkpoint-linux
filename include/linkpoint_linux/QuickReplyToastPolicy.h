/* QuickReplyToastPolicy — mirror
 * cycle 759. Origin: Android
 * ba92e5d2 "Add quick-reply toast
 * policy for foreground IM/group
 * messages" (fab5d174..ba92e5d2,
 * 1c/2f exact via PAT compare;
 * Apple 113df7ea..e5c9e55c RLVa
 * always-run notice queued).
 * Foreground IM/group arrivals
 * were sound/spoken only; the
 * background notification path
 * suppresses under DND, while
 * foregrounded, and for open
 * conversations, so a foreground
 * toast needs the mirror-image
 * decision or one message
 * double-alerts. Linux had no
 * quick-reply policy (grep-
 * verified); this also lands the
 * queued toast-coalesce parity.
 * Translated, not copied: Qt6
 * desktop keyboard/mouse,
 * multi-window — Android's open
 * bubble becomes a conversation
 * open in a detached window, the
 * toast is a non-focus-stealing
 * popup (Esc dismisses, reply
 * field takes keys only on
 * click/activation, expiry pauses
 * while hovered/focused) over
 * base linuxX64/linuxArm64 C ABI.
 * No protocol behaviour invented:
 * kinds/keys are inputs.
 *
 * D-C759-1 suppression, exact
 *   order: blank/invalid key,
 *   from-self, do-not-disturb,
 *   app not foreground (that is
 *   the notification path's),
 *   notifications disabled,
 *   conversation muted, open in
 *   the focused window, open in
 *   a detached window, stale
 *   (age > 30000 ms; a future
 *   timestamp is clock skew, not
 *   staleness). Keys normalise
 *   trim + ASCII lowercase, so
 *   open/muted matching is case-
 *   insensitive; embedded
 *   whitespace/control refuses.
 * D-C759-2 coalesce: identity is
 *   kind + normalised key, never
 *   display text. A repeat inside
 *   3000 ms folds into the
 *   matching visible toast and
 *   extends expiry to now +
 *   10000 ms; a repeat whose
 *   toast is gone (dismissed/
 *   evicted/expired) presents
 *   again, never swallowed. A
 *   visible match with no
 *   last-shown stamp still
 *   coalesces (visible is proof).
 * D-C759-3 presentation: SHOW
 *   expires now + 10000 ms
 *   (saturating); visible cap 2,
 *   a full cap requests evicting
 *   the oldest first. The cap
 *   counts max(host count,
 *   distinct visible keys), so
 *   an under-reporting host
 *   cannot exceed it. Age maths
 *   saturates — no wrap at
 *   int64 extremes.
 * D-C759-4 consumer: Qt
 *   objectName + localization
 *   KEY only, polite AT-SPI, no
 *   focus steal; counters shown/
 *   coalesced/suppressed/
 *   evictions; teardown refuses
 *   more. Sender id equal to the
 *   self id suppresses even if
 *   the from-self flag was lost.
 * Defects not copied: expiry/
 * age wrap on overflow, visible
 * toast duplicated when its
 * stamp was missing, cap
 * trusting an under-reported
 * count, control characters in
 * a key forging identity, self
 * message toasting on a lost
 * flag, English literal labels.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::quickreply {

inline constexpr int kCycle = 759;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kMaxVisibleToasts = 2;
inline constexpr int64_t kCoalesceWindowMs = 3000;
inline constexpr int64_t kToastTtlMs = 10000;
inline constexpr int64_t kStaleMessageMs = 30000;
inline constexpr const char* kStatusObjectName =
    "quick_reply_toast_status";
inline constexpr const char* kStatusKey =
    "shell.chat.quick_reply_toast_status";

enum class Kind { kPrivateIm, kGroupIm, kConferenceIm };
enum class Action { kShow, kCoalesceIntoVisible, kSuppress };
enum class Suppression {
  kNone,
  kBlankConversationKey,
  kInvalidConversationKey,
  kFromSelf,
  kDoNotDisturb,
  kAppInBackground,
  kNotificationsDisabled,
  kConversationMuted,
  kConversationOpen,
  kConversationOpenInDetachedWindow,
  kStaleMessage,
};

struct Candidate {
  Kind kind = Kind::kPrivateIm;
  std::string conversationKey;
  std::string senderId;
  std::string selfId;
  int64_t messageTimestampMs = 0;
  bool fromSelf = false;
};

struct Context {
  int64_t nowMs = 0;
  bool appInForeground = true;
  bool doNotDisturb = false;
  bool notificationsEnabled = true;
  std::string openConversationKey; /* focused window */
  std::set<std::string> detachedWindowKeys;
  std::set<std::string> mutedConversationKeys;
  std::set<std::string> visibleCoalesceKeys;
  std::map<std::string, int64_t> lastShownAtByKey;
  int64_t visibleToastCount = 0;
};

struct Decision {
  Action action = Action::kSuppress;
  Suppression suppression = Suppression::kNone;
  std::string coalesceKey;
  int64_t expiresAtMs = 0;
  bool evictOldestVisible = false;
};

inline std::string normalizeKey(const std::string& s) {
  std::size_t b = 0, e = s.size();
  auto ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  };
  while (b < e && ws(s[b])) ++b;
  while (e > b && ws(s[e - 1])) --e;
  std::string out;
  for (std::size_t i = b; i < e; ++i) {
    char c = s[i];
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    out.push_back(c);
  }
  return out;
}

inline bool keyValid(const std::string& normalized) {
  if (normalized.empty()) return false;
  for (unsigned char c : normalized)
    if (c <= ' ' || c == 0x7f) return false;
  return true;
}

inline const char* kindName(Kind k) {
  switch (k) {
    case Kind::kPrivateIm: return "PRIVATE_IM";
    case Kind::kGroupIm: return "GROUP_IM";
    case Kind::kConferenceIm: return "CONFERENCE_IM";
  }
  return "PRIVATE_IM";
}

inline std::string coalesceKeyFor(Kind kind,
                                  const std::string& keyRaw) {
  std::string out = kindName(kind);
  out.push_back('\0');
  out += normalizeKey(keyRaw);
  return out;
}

inline int64_t saturatingAdd(int64_t a, int64_t b) {
  if (b > 0 && a > INT64_MAX - b) return INT64_MAX;
  if (b < 0 && a < INT64_MIN - b) return INT64_MIN;
  return a + b;
}
/* now - then, saturated; negative means then is future. */
inline int64_t saturatingAge(int64_t now, int64_t then) {
  if (then < 0 && now > INT64_MAX + then) return INT64_MAX;
  if (then > 0 && now < INT64_MIN + then) return INT64_MIN;
  return now - then;
}

inline bool containsNormalized(
    const std::set<std::string>& set,
    const std::string& normalized) {
  for (const auto& s : set)
    if (normalizeKey(s) == normalized) return true;
  return false;
}

inline Decision decide(const Candidate& cand,
                       const Context& ctx) {
  Decision d;
  auto suppress = [&](Suppression why) {
    d.action = Action::kSuppress;
    d.suppression = why;
    d.coalesceKey.clear();
    d.expiresAtMs = 0;
    d.evictOldestVisible = false;
    return d;
  };
  const std::string key = normalizeKey(cand.conversationKey);
  if (key.empty())
    return suppress(Suppression::kBlankConversationKey);
  if (!keyValid(key))
    return suppress(Suppression::kInvalidConversationKey);
  const std::string sender = normalizeKey(cand.senderId);
  const std::string self = normalizeKey(cand.selfId);
  if (cand.fromSelf || (!sender.empty() && sender == self))
    return suppress(Suppression::kFromSelf);
  if (ctx.doNotDisturb)
    return suppress(Suppression::kDoNotDisturb);
  if (!ctx.appInForeground)
    return suppress(Suppression::kAppInBackground);
  if (!ctx.notificationsEnabled)
    return suppress(Suppression::kNotificationsDisabled);
  if (containsNormalized(ctx.mutedConversationKeys, key))
    return suppress(Suppression::kConversationMuted);
  if (!ctx.openConversationKey.empty() &&
      normalizeKey(ctx.openConversationKey) == key)
    return suppress(Suppression::kConversationOpen);
  if (containsNormalized(ctx.detachedWindowKeys, key))
    return suppress(
        Suppression::kConversationOpenInDetachedWindow);
  if (saturatingAge(ctx.nowMs, cand.messageTimestampMs) >
      kStaleMessageMs)
    return suppress(Suppression::kStaleMessage);

  d.coalesceKey = coalesceKeyFor(cand.kind, key);
  d.expiresAtMs = saturatingAdd(ctx.nowMs, kToastTtlMs);
  const bool visible =
      ctx.visibleCoalesceKeys.count(d.coalesceKey) != 0;
  auto shown = ctx.lastShownAtByKey.find(d.coalesceKey);
  if (visible &&
      (shown == ctx.lastShownAtByKey.end() ||
       saturatingAge(ctx.nowMs, shown->second) <
           kCoalesceWindowMs)) {
    d.action = Action::kCoalesceIntoVisible;
    return d;
  }
  d.action = Action::kShow;
  const int64_t visibleCount = std::max<int64_t>(
      std::max<int64_t>(0, ctx.visibleToastCount),
      (int64_t)ctx.visibleCoalesceKeys.size());
  d.evictOldestVisible = visibleCount >= kMaxVisibleToasts;
  return d;
}

inline bool quickReplyOk759() {
  return kCycle == 759 && kDecisions == 4 &&
         kMaxVisibleToasts == 2 &&
         kCoalesceWindowMs == 3000 && kToastTtlMs == 10000 &&
         kStaleMessageMs == 30000;
}

class Policy {
 public:
  bool onCandidate(const Candidate& cand, const Context& ctx,
                   Decision* out) {
    if (tornDown_ || !out) return false;
    *out = decide(cand, ctx);
    switch (out->action) {
      case Action::kShow:
        ++shown_;
        if (out->evictOldestVisible) ++evictions_;
        break;
      case Action::kCoalesceIntoVisible: ++coalesced_; break;
      case Action::kSuppress: ++suppressed_; break;
    }
    return true;
  }
  int64_t shown() const { return shown_; }
  int64_t coalesced() const { return coalesced_; }
  int64_t suppressed() const { return suppressed_; }
  int64_t evictions() const { return evictions_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    shown_ = coalesced_ = suppressed_ = evictions_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t shown_ = 0, coalesced_ = 0, suppressed_ = 0;
  int64_t evictions_ = 0;
};

}  // namespace linkpoint::quickreply
