/* TypingPeerExpiryPolicy — mirror
 * cycle 758. Origin: Android 55f6db85
 * "Expire inbound IM typing indicators
 * whose stop never arrives" (in
 * 157b9324..21d097e0, 3c/9f exact via
 * PAT compare; e37d1790 test-only,
 * 21d097e0 toast coalescing queued).
 * A peer stayed "typing" from
 * ImDialog.TYPING_START until stop or
 * a delivered message; neither is
 * guaranteed (peer crash/disconnect,
 * lost stop), and an offline-replayed
 * or group start could add a peer who
 * was never typing in a 1-to-1 IM.
 * Linux had the typingPeers contract
 * only, no expiry tracker
 * (grep-verified). Translated, not
 * copied: Qt6 desktop keyboard/mouse,
 * multi-window IM panes over base
 * linuxX64/linuxArm64 C ABI; peer ids
 * are opaque strings, the clock is
 * caller-supplied monotonic ms, the
 * shell arms one QTimer to the next
 * deadline. No protocol behaviour
 * invented: dialog kinds are inputs.
 *
 * D-C758-1 deadline: a 1-to-1 start
 *   sets deadline = now + 20000 ms
 *   (saturating, never wraps); a
 *   repeated start refreshes it.
 *   expireDue drops every peer whose
 *   deadline is at or before now,
 *   peers expire independently, and
 *   an already-expired peer never
 *   re-expires. Delay to arm is
 *   max(1, deadline - now).
 * D-C758-2 signal gating, exact:
 *   start counts only when not group
 *   and not offline; stop and a
 *   delivered message clear only when
 *   not group (an offline stop still
 *   clears, as Android); null-UUID,
 *   blank and self senders are always
 *   ignored. Ignored/unknown signals
 *   are identity, never a clamp or a
 *   resurrection.
 * D-C758-3 reset safety: clear()
 *   (session reset / disconnect)
 *   empties the set and bumps a
 *   generation; an expiry carrying a
 *   stale generation is refused, so a
 *   timer armed before the reset can
 *   never drop or resurrect a peer
 *   from the new session. Results
 *   report outcome + membership
 *   changed + refreshed + deadline +
 *   sorted peer snapshot, so the Qt
 *   model announces only real deltas.
 * D-C758-4 consumer: Qt objectName +
 *   localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   started/refreshed/stopped/
 *   expired/ignored/cleared/
 *   unchanged; teardown clears the
 *   tracker and refuses more.
 * Defects not copied: typing stuck
 * for the session on a lost stop,
 * group/offline start admitted,
 * self/null shown typing, stale
 * timer acting after reset, deadline
 * wrap on overflow, English literal
 * labels.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::typingpeer {

inline constexpr int kCycle = 758;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kTimeoutMs = 20000;
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kStatusObjectName =
    "typing_peer_status";
inline constexpr const char* kStatusKey =
    "shell.chat.typing_peer_status";

enum class Signal { kStart, kStop, kMessage };
enum class Outcome {
  kStarted,
  kRefreshed,
  kStopped,
  kExpired,
  kCleared,
  kIgnored,
  kUnchanged,
};

struct Result {
  Outcome outcome = Outcome::kUnchanged;
  bool changed = false;    /* membership delta */
  bool refreshed = false;  /* deadline moved */
  int64_t deadlineMs = -1;
  int64_t delayMs = 0;
  int64_t generation = 0;
  std::vector<std::string> peers;   /* sorted */
  std::vector<std::string> expired; /* sorted */
  int64_t clearedCount = 0;
};

inline std::string trimId(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e && (s[b] == ' ' || s[b] == '\t' ||
                   s[b] == '\n' || s[b] == '\r'))
    ++b;
  while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' ||
                   s[e - 1] == '\n' || s[e - 1] == '\r'))
    --e;
  return s.substr(b, e - b);
}

inline int64_t saturatingAdd(int64_t a, int64_t b) {
  if (b > 0 && a > INT64_MAX - b) return INT64_MAX;
  if (b < 0 && a < INT64_MIN - b) return INT64_MIN;
  return a + b;
}

class Tracker {
 public:
  explicit Tracker(int64_t timeoutMs = kTimeoutMs)
      : timeoutMs_(timeoutMs >= 1 ? timeoutMs : 1) {}

  Result noteSignal(const std::string& peerRaw,
                    const std::string& selfRaw,
                    Signal signal, bool fromGroup,
                    bool offline, int64_t nowMs) {
    Result r;
    r.generation = generation_;
    const std::string peer = trimId(peerRaw);
    const std::string self = trimId(selfRaw);
    const bool badSender = peer.empty() ||
                           peer == kNullUuid ||
                           (!self.empty() && peer == self);
    const bool gated =
        fromGroup || (signal == Signal::kStart && offline);
    if (badSender || gated) {
      r.outcome = Outcome::kIgnored;
      r.peers = peers();
      auto it = deadlines_.find(peer);
      if (it != deadlines_.end()) r.deadlineMs = it->second;
      return r;
    }
    if (signal == Signal::kStart) {
      const bool was = deadlines_.count(peer) != 0;
      const int64_t deadline =
          saturatingAdd(nowMs, timeoutMs_);
      deadlines_[peer] = deadline;
      r.outcome = was ? Outcome::kRefreshed
                      : Outcome::kStarted;
      r.changed = !was;
      r.refreshed = was;
      r.deadlineMs = deadline;
      r.delayMs = std::max<int64_t>(1, deadline - nowMs);
      r.peers = peers();
      return r;
    }
    /* stop or delivered message */
    auto it = deadlines_.find(peer);
    if (it == deadlines_.end()) {
      r.outcome = Outcome::kUnchanged;
      r.peers = peers();
      return r;
    }
    deadlines_.erase(it);
    r.outcome = Outcome::kStopped;
    r.changed = true;
    r.peers = peers();
    return r;
  }

  Result expireDue(int64_t nowMs) {
    return expireDue(nowMs, generation_);
  }

  Result expireDue(int64_t nowMs, int64_t generation) {
    Result r;
    r.generation = generation_;
    if (generation != generation_) {
      r.outcome = Outcome::kIgnored;
      r.peers = peers();
      return r;
    }
    for (auto it = deadlines_.begin();
         it != deadlines_.end();) {
      if (it->second <= nowMs) {
        r.expired.push_back(it->first);
        it = deadlines_.erase(it);
      } else {
        ++it;
      }
    }
    std::sort(r.expired.begin(), r.expired.end());
    r.outcome = r.expired.empty() ? Outcome::kUnchanged
                                  : Outcome::kExpired;
    r.changed = !r.expired.empty();
    r.peers = peers();
    if (auto next = nextDeadline())
      r.delayMs = std::max<int64_t>(1, *next - nowMs);
    return r;
  }

  Result clear() {
    Result r;
    r.clearedCount = (int64_t)deadlines_.size();
    deadlines_.clear();
    ++generation_;
    r.generation = generation_;
    r.outcome = Outcome::kCleared;
    r.changed = r.clearedCount > 0;
    return r;
  }

  bool isTyping(const std::string& peerRaw) const {
    return deadlines_.count(trimId(peerRaw)) != 0;
  }
  std::vector<std::string> peers() const {
    std::vector<std::string> out;
    for (const auto& kv : deadlines_) out.push_back(kv.first);
    return out; /* map order is sorted */
  }
  std::optional<int64_t> deadlineFor(
      const std::string& peerRaw) const {
    auto it = deadlines_.find(trimId(peerRaw));
    if (it == deadlines_.end()) return std::nullopt;
    return it->second;
  }
  std::optional<int64_t> nextDeadline() const {
    std::optional<int64_t> best;
    for (const auto& kv : deadlines_)
      if (!best || kv.second < *best) best = kv.second;
    return best;
  }
  std::size_t size() const { return deadlines_.size(); }
  int64_t generation() const { return generation_; }
  int64_t timeoutMs() const { return timeoutMs_; }

 private:
  int64_t timeoutMs_;
  int64_t generation_ = 0;
  std::map<std::string, int64_t> deadlines_;
};

inline bool typingPeerOk758() {
  return kCycle == 758 && kDecisions == 4 &&
         kTimeoutMs == 20000;
}

class Policy {
 public:
  bool onSignal(const std::string& peer,
                const std::string& self, Signal signal,
                bool fromGroup, bool offline,
                int64_t nowMs, Result* out) {
    if (tornDown_ || !out) return false;
    *out = tracker_.noteSignal(peer, self, signal,
                               fromGroup, offline, nowMs);
    return count(*out);
  }
  bool onExpire(int64_t nowMs, int64_t generation,
                Result* out) {
    if (tornDown_ || !out) return false;
    *out = tracker_.expireDue(nowMs, generation);
    return count(*out);
  }
  bool onClear(Result* out) {
    if (tornDown_ || !out) return false;
    *out = tracker_.clear();
    cleared_ += out->clearedCount;
    if (!out->changed) ++unchanged_;
    return true;
  }
  const Tracker& tracker() const { return tracker_; }
  int64_t started() const { return started_; }
  int64_t refreshed() const { return refreshed_; }
  int64_t stopped() const { return stopped_; }
  int64_t expired() const { return expired_; }
  int64_t ignored() const { return ignored_; }
  int64_t cleared() const { return cleared_; }
  int64_t unchanged() const { return unchanged_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    tracker_.clear();
    started_ = refreshed_ = stopped_ = expired_ =
        ignored_ = cleared_ = unchanged_ = 0;
    tornDown_ = true;
  }

 private:
  bool count(const Result& r) {
    switch (r.outcome) {
      case Outcome::kStarted: ++started_; break;
      case Outcome::kRefreshed: ++refreshed_; break;
      case Outcome::kStopped: ++stopped_; break;
      case Outcome::kExpired:
        expired_ += (int64_t)r.expired.size();
        break;
      case Outcome::kIgnored: ++ignored_; break;
      case Outcome::kCleared:
      case Outcome::kUnchanged: break;
    }
    if (!r.changed && r.outcome != Outcome::kRefreshed)
      ++unchanged_;
    return true;
  }
  Tracker tracker_;
  bool tornDown_ = false;
  int64_t started_ = 0, refreshed_ = 0, stopped_ = 0;
  int64_t expired_ = 0, ignored_ = 0, cleared_ = 0;
  int64_t unchanged_ = 0;
};

}  // namespace linkpoint::typingpeer
