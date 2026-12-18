/* KeywordAlertCuePolicy — mirror cycle 750.
 * Origin: Apple ae4a32f8 session-1512
 * keyword-alert chat-router cue wiring +
 * 081e91d8 session-1513 preview segmentation
 * (queued c747; matcher/persistence are
 * earlier Apple slices, the keyword_alert
 * effect itself is Linux c740), translated
 * to Linux parameters: Qt6 desktop, mouse+
 * keyboard, multi-window chat panes over
 * the base linuxX64/linuxArm64 C ABI. No
 * protocol behaviour invented: chat entries
 * and matcher results arrive from base;
 * this governs only scope, cue choice and
 * preview segmentation in the shell.
 *
 * D-C750-1 scope mapping: nearby chat is
 *   localChat; an IM is groupChat when its
 *   session is a group session, privateIm
 *   otherwise. Object IMs and system lines
 *   are unwatched — a scripted object must
 *   not trigger a user's keyword alert, and
 *   system text is not a sender's message.
 *   An out-of-range event kind is refused
 *   as unwatched, never guessed.
 * D-C750-2 entry decision: only a matched,
 *   incoming, non-history, unsuppressed
 *   entry in a watched scope cues
 *   keywordAlert — the same exclusions as
 *   the plain chat cue, so a blocked sender
 *   or owner-say/@recvim-suppressed entry
 *   stays silent. The keyword cue REPLACES
 *   the plain chat/IM cue for that entry
 *   (one cue per message; the keyword sound
 *   is the more specific signal); an
 *   unmatched entry keeps its plain cue.
 *   The matcher owns enabled/scope-watch/
 *   whole-word; this layer never re-decides
 *   a match.
 * D-C750-3 preview segmentation: spans are
 *   sorted, clamped to the text and
 *   overlap-trimmed to the first span, so a
 *   stale or hand-built span list can never
 *   slice out of bounds or double-render a
 *   character. Empty text yields no
 *   segments; no spans yields one plain
 *   segment. Segmentation is ungated (the
 *   settings preview works while alerts are
 *   off). Offsets here are UTF-8 bytes; the
 *   Qt consumer converts QString UTF-16
 *   offsets at the seam, never inside.
 * D-C750-4 consumer/cache: the compiled
 *   matcher is cached per (config
 *   fingerprint, avatar name) and recompiled
 *   only when either changes; logout clears
 *   the cache with the other cue state. Qt
 *   objectName + localization KEY only,
 *   polite AT-SPI, no focus steal; counters
 *   cued/plain/unwatched/suppressed;
 *   teardown clears all and refuses more.
 * Defects not copied: object IMs or system
 * lines triggering alerts; keyword + plain
 * cue both sounding; history/outgoing/
 * suppressed entries cueing; unclamped or
 * overlapping preview spans slicing out of
 * bounds; recompiling the matcher per
 * message; English literal labels.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::keywordcue {

inline constexpr int kCycle = 750;
inline constexpr int kDecisions = 4;
inline constexpr const char* kEffectName =
    "keyword_alert";
inline constexpr const char* kStatusObjectName =
    "keyword_alert_cue_status";
inline constexpr const char* kStatusKey =
    "shell.sound.keyword_alert_cue_status";

enum class ChatEvent : int {
  kLocal = 0,
  kIm = 1,
  kObjectIm = 2,
  kSystem = 3,
};

enum class Scope : int {
  kUnwatched = -1,
  kLocalChat = 0,
  kPrivateIm = 1,
  kGroupChat = 2,
};

/* D-C750-1: scope for one chat entry. */
inline Scope scopeFor(ChatEvent event,
                      bool isGroupSession) {
  switch (event) {
    case ChatEvent::kLocal:
      return Scope::kLocalChat;
    case ChatEvent::kIm:
      return isGroupSession ? Scope::kGroupChat
                            : Scope::kPrivateIm;
    case ChatEvent::kObjectIm:
    case ChatEvent::kSystem:
      return Scope::kUnwatched;
  }
  return Scope::kUnwatched; /* refused, not guessed */
}

enum class Cue : int {
  kSilent = 0,       /* no cue at all */
  kPlain = 1,        /* plain chat/IM cue stands */
  kKeywordAlert = 2, /* replaces the plain cue */
};

struct Entry {
  ChatEvent event = ChatEvent::kLocal;
  bool isGroupSession = false;
  bool matched = false;
  bool outgoing = false;
  bool history = false;
  bool suppressed = false;
};

/* D-C750-2: cue for one first-seen entry. */
inline Cue cueFor(const Entry& e) {
  if (scopeFor(e.event, e.isGroupSession) ==
      Scope::kUnwatched)
    return Cue::kSilent;
  if (e.outgoing || e.history || e.suppressed)
    return Cue::kSilent;
  return e.matched ? Cue::kKeywordAlert
                   : Cue::kPlain;
}

struct Span {
  int64_t start = 0; /* UTF-8 byte offsets */
  int64_t end = 0;
};

struct Segment {
  std::string text;
  bool isMatch = false;
};

/* D-C750-3: plain/matched preview segments. */
inline std::vector<Segment> segments(
    const std::string& text,
    std::vector<Span> spans) {
  const int64_t length =
      static_cast<int64_t>(text.size());
  std::vector<Segment> result;
  if (length == 0) return result;
  std::sort(spans.begin(), spans.end(),
            [](const Span& a, const Span& b) {
              return a.start != b.start
                         ? a.start < b.start
                         : a.end < b.end;
            });
  int64_t cursor = 0;
  for (const Span& span : spans) {
    const int64_t start =
        std::max(cursor, std::min(span.start, length));
    const int64_t end =
        std::max(start, std::min(span.end, length));
    if (end <= start) continue;
    if (start > cursor)
      result.push_back({text.substr(
                            static_cast<size_t>(cursor),
                            static_cast<size_t>(start -
                                                cursor)),
                        false});
    result.push_back({text.substr(
                          static_cast<size_t>(start),
                          static_cast<size_t>(end - start)),
                      true});
    cursor = end;
  }
  if (cursor < length)
    result.push_back({text.substr(
                          static_cast<size_t>(cursor)),
                      false});
  return result;
}

inline bool keywordCueOk750() {
  return kCycle == 750 && kDecisions == 4;
}

class Policy {
 public:
  /* D-C750-2 with counters; teardown refuses. */
  Cue onEntry(const Entry& e) {
    if (tornDown_) return Cue::kSilent;
    const Cue cue = cueFor(e);
    if (scopeFor(e.event, e.isGroupSession) ==
        Scope::kUnwatched)
      ++unwatched_;
    else if (e.outgoing || e.history ||
             e.suppressed)
      ++suppressed_;
    else if (cue == Cue::kKeywordAlert)
      ++cued_;
    else
      ++plain_;
    return cue;
  }

  /* D-C750-4: true iff the matcher must be
   * recompiled for this config/avatar pair;
   * records the pair either way. */
  bool matcherNeedsRecompile(
      const std::string& configFingerprint,
      const std::string& avatarName) {
    if (tornDown_) return false;
    if (cacheValid_ &&
        fingerprint_ == configFingerprint &&
        avatar_ == avatarName)
      return false;
    fingerprint_ = configFingerprint;
    avatar_ = avatarName;
    cacheValid_ = true;
    ++recompiles_;
    return true;
  }

  /* Logout: cache clears with the cue state. */
  void reset() {
    cacheValid_ = false;
    fingerprint_.clear();
    avatar_.clear();
  }

  int64_t cued() const { return cued_; }
  int64_t plain() const { return plain_; }
  int64_t unwatched() const { return unwatched_; }
  int64_t suppressed() const { return suppressed_; }
  int64_t recompiles() const { return recompiles_; }
  bool cacheValid() const { return cacheValid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    reset();
    cued_ = plain_ = unwatched_ = suppressed_ =
        recompiles_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  bool cacheValid_ = false;
  std::string fingerprint_;
  std::string avatar_;
  int64_t cued_ = 0, plain_ = 0, unwatched_ = 0,
          suppressed_ = 0, recompiles_ = 0;
};

}  // namespace linkpoint::keywordcue
