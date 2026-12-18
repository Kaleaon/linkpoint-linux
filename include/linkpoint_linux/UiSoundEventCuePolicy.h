/* UiSoundEventCuePolicy — mirror cycle 743.
 * Origin: Apple 80b05631 session-1505 payment
 * event cue (Apple 8913d969..80b05631 = 1c/4f;
 * Android 59ac8a84..17b7da91 = 1c/2f region-
 * restart same-region handshake gate, already
 * held by Linux c729 onHandshake), translated
 * to Linux parameters: Qt6 desktop, mouse+
 * keyboard, multi-window panes over the base
 * linuxX64/linuxArm64 C ABI. The Payment
 * effect itself is c740; this governs only
 * when a ledger emission sounds it. Settings
 * gate + per-effect cooldown stay in the
 * c740 player. No protocol behaviour
 * invented: ledger rows arrive from base.
 *
 * D-C743-1 silent seed: the first emission
 *   after login/reset seeds the seen set and
 *   never cues — the login ledger backlog is
 *   not news, however large or successful.
 * D-C743-2 cue rule: after the seed, an
 *   emission cues Payment iff it contains a
 *   successful, non-zero-amount row whose
 *   content key was not already seen.
 *   Failed transfers stay silent (failure
 *   wording belongs to the alert seam),
 *   zero-amount rows moved no money, and
 *   direction does not gate: confirmed
 *   outgoing and incoming both cue. At most
 *   one cue per emission, however many new
 *   rows it carries.
 * D-C743-3 content keys, bounded seen: a
 *   row's identity is its content
 *   (timestamp/amount/type/direction/
 *   counterpart/balance-after/success),
 *   never a positional id that shifts as
 *   rows prepend. Seen set bounded at
 *   kSeenMax; past it, intersect with the
 *   keys still in the current ledger so
 *   memory cannot grow unbounded.
 * D-C743-4 consumer: reset on logout clears
 *   seed + seen (next login reseeds
 *   silently); Qt objectName + localization
 *   KEY only, polite AT-SPI, no focus steal;
 *   counters seeded/cued/suppressed;
 *   teardown clears all and refuses more.
 * Defects not copied: cueing the login
 * backlog; positional-id identity; failed/
 * zero rows sounding payment; one cue per
 * row in a burst; unbounded seen set;
 * status-blind key suppressing a later
 * success with identical content.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::eventcue {

inline constexpr int kCycle = 743;
inline constexpr int kDecisions = 4;
inline constexpr int kSeenMax = 1024;
inline constexpr const char* kEffectName = "payment";
inline constexpr const char* kStatusObjectName =
    "ui_sound_event_cue_status";
inline constexpr const char* kStatusKey =
    "shell.sound.event_cue_status";

struct Row {
  int64_t timestamp = 0;
  int64_t amount = 0; /* signed, direction in sign */
  std::string type;
  std::string counterpart;
  int64_t balanceAfter = 0;
  bool success = false;
};

/* Content identity — never positional. */
inline std::string contentKey(const Row& r) {
  return std::to_string(r.timestamp) + "|" +
         std::to_string(r.amount) + "|" + r.type +
         "|" + r.counterpart + "|" +
         std::to_string(r.balanceAfter) + "|" +
         (r.success ? "1" : "0");
}

inline bool eventCueOk743() {
  return kCycle == 743 && kDecisions == 4 &&
         kSeenMax > 0;
}

class Policy {
 public:
  /* Feed one ledger emission; returns true
   * iff the Payment cue should sound (the
   * c740 gate/cooldown still applies). */
  bool onEmission(const std::vector<Row>& rows) {
    if (tornDown_) return false;
    if (!seeded_) {
      for (const auto& r : rows) addSeen(contentKey(r));
      seeded_ = true;
      ++seededCount_;
      prune(rows);
      return false;
    }
    bool cue = false;
    for (const auto& r : rows) {
      const std::string key = contentKey(r);
      if (seen(key)) continue;
      addSeen(key);
      if (r.success && r.amount != 0) cue = true;
      else ++suppressed_;
    }
    prune(rows);
    if (cue) ++cued_;
    return cue;
  }

  /* Logout: next login reseeds silently. */
  void reset() {
    seen_.clear();
    seeded_ = false;
  }

  bool seeded() const { return seeded_; }
  int seenCount() const {
    return static_cast<int>(seen_.size());
  }
  int64_t seededCount() const { return seededCount_; }
  int64_t cued() const { return cued_; }
  int64_t suppressed() const { return suppressed_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    seen_.clear();
    seeded_ = false;
    seededCount_ = cued_ = suppressed_ = 0;
    tornDown_ = true;
  }

 private:
  bool seen(const std::string& key) const {
    for (const auto& s : seen_)
      if (s == key) return true;
    return false;
  }
  void addSeen(const std::string& key) {
    if (!seen(key)) seen_.push_back(key);
  }
  /* Past kSeenMax, keep only keys still in
   * the current ledger emission. */
  void prune(const std::vector<Row>& rows) {
    if (static_cast<int>(seen_.size()) <= kSeenMax)
      return;
    std::vector<std::string> keep;
    for (const auto& s : seen_)
      for (const auto& r : rows)
        if (contentKey(r) == s) {
          keep.push_back(s);
          break;
        }
    seen_ = keep;
  }

  std::vector<std::string> seen_;
  bool seeded_ = false;
  bool tornDown_ = false;
  int64_t seededCount_ = 0, cued_ = 0, suppressed_ = 0;
};

}  // namespace linkpoint::eventcue
