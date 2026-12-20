/* ChatComposerAssistPolicy — c798.
 * Origin: Android 31748b7a "Add shared
 * chat input history recall and @mention
 * autocomplete" (10f exact via PAT):
 * core ChatComposerAssist (history buffer
 * + mention matcher), ChatSentHistoryStore
 * per-thread/account binding, 6 new
 * social_chat_history / social_chat_
 * mention keys (values only in that
 * commit; no x11 claim made here).
 * Linux gap grep-verified: no
 * ComposerAssist / social_chat_history /
 * social_chat_mention contract in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window
 * chat composers (QPlainTextEdit-class,
 * Up/Down + Ctrl+Up/Down, QListWidget-
 * class mention popup), Filament Vulkan
 * over base linuxX64/linuxArm64 C ABI;
 * buffer/matcher/key contract is shared,
 * rendering is shell. Resident ids are
 * opaque strings here (UUID in base).
 *
 * D-C798-1 history buffer: max 50 lines
 *   default (positive required); blank
 *   lines ignored; consecutive duplicates
 *   suppressed (non-consecutive kept);
 *   oldest evicted past the cap; recall
 *   previous saves the active draft on
 *   entry and steps older, recall next
 *   steps newer and past-newest restores
 *   the saved draft and exits recall;
 *   record/cancel/clear exit recall;
 *   canPrevious/canNext mirror cursor.
 * D-C798-2 per-thread store: max 64
 *   threads default; recording re-orders
 *   the thread newest and evicts the
 *   oldest thread past the cap; blank
 *   record is a no-op (no reorder);
 *   bindAccount trims, blank ignored,
 *   same account preserves, different
 *   account clears all; clear(key) and
 *   clearAll (also unbinds).
 * D-C798-3 mention matcher: query only
 *   for a collapsed selection, '@' at a
 *   whitespace/start boundary on the
 *   current line, query <=48 chars, no
 *   leading space / double space (email-
 *   embedded '@' never triggers); match
 *   dedupes by id keeping the closest,
 *   trims names, drops blank/placeholder
 *   names, sanitizes distance to finite
 *   >=0 else unknown; rank = full-name
 *   prefix 0, word-boundary prefix 1
 *   (separators space . _ -), else no
 *   match; sort distance asc (unknown
 *   last), then rank, then lowercase
 *   name; cap 8 default; apply replaces
 *   with "@<name>" plus one trailing
 *   space unless one already follows,
 *   cursor lands after that space.
 * D-C798-4 keys/consumer: exactly 6
 *   keys, KEY-only, arg counts pinned
 *   (mention chip 1, chip-distance 2,
 *   distance-short 1, history 0);
 *   missing locale shows KEY itself,
 *   never English; history keys handle
 *   plain Up/Down only single-line,
 *   Ctrl+Up/Down always; Qt objectName
 *   + KEY only, polite AT-SPI, no focus
 *   steal, draft/mention text never in
 *   announcement; counters; teardown
 *   clears/refuses.
 * Defects not copied: unbounded history,
 * consecutive duplicates, draft lost on
 * recall, history leaking across
 * accounts, email '@' triggering, stale
 * farther duplicate winning, unknown
 * distance sorting first, substring
 * (non-prefix) matches, double trailing
 * space, plain Up hijacked in multiline,
 * hardcoded English, English masking.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::composerassist {

inline constexpr int kCycle = 798;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 6;
inline constexpr int kMaxEntries = 50;
inline constexpr int kMaxThreads = 64;
inline constexpr int kMaxResults = 8;
inline constexpr int kMaxQueryLength = 48;
inline constexpr const char* kStatusObjectName =
    "chat_composer_assist_status";
inline constexpr const char* kStatusKey =
    "shell.chat.composer_assist_status";
inline constexpr const char* kOkKey =
    "chat_composer_assist_ok";
inline constexpr const char* kInvalidKey =
    "chat_composer_assist_invalid";

enum class Reason : int { kOk = 0, kInvalid = 1 };
inline const char* reasonKey(Reason r) {
  return r == Reason::kOk ? kOkKey : kInvalidKey;
}

struct KeyRow {
  const char* key;
  const char* stableId; /* never localizes */
  int argCount;
};
inline constexpr KeyRow kKeys[kKeyCount] = {
  {"social_chat_history_next_cd",
   "chat_history_next", 0},
  {"social_chat_history_prev_cd",
   "chat_history_prev", 0},
  {"social_chat_history_recalling",
   "chat_history_recalling", 0},
  {"social_chat_mention_chip_cd",
   "chat_mention_chip", 1},
  {"social_chat_mention_chip_distance_cd",
   "chat_mention_chip_distance", 2},
  {"social_chat_mention_distance_short",
   "chat_mention_distance_short", 1},
};

inline bool isBlank(const std::string& s) {
  for (unsigned char c : s)
    if (!std::isspace(c)) return false;
  return true;
}
inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e &&
         std::isspace((unsigned char)s[b])) ++b;
  while (e > b &&
         std::isspace((unsigned char)s[e - 1])) --e;
  return s.substr(b, e - b);
}
inline std::string lower(const std::string& s) {
  std::string r = s;
  for (char& c : r)
    c = (char)std::tolower((unsigned char)c);
  return r;
}

/* D-C798-1 */
class HistoryBuffer {
 public:
  explicit HistoryBuffer(int maxEntries = kMaxEntries)
      : maxEntries_(maxEntries > 0 ? maxEntries : 0) {}
  bool valid() const { return maxEntries_ > 0; }
  std::size_t size() const { return lines_.size(); }
  bool isRecalling() const { return cursor_ >= 0; }
  bool canRecallPrevious() const {
    return !lines_.empty() &&
           (cursor_ < 0 || cursor_ > 0);
  }
  bool canRecallNext() const { return cursor_ >= 0; }
  const std::vector<std::string>& entries() const {
    return lines_;
  }
  void record(const std::string& line) {
    if (!valid() || isBlank(line)) return;
    if (lines_.empty() || lines_.back() != line) {
      lines_.push_back(line);
      while ((int)lines_.size() > maxEntries_)
        lines_.erase(lines_.begin());
    }
    cancelRecall();
  }
  /* Returns false when nothing to recall. */
  bool recallPrevious(const std::string& draft,
                      std::string* out) {
    if (!out || lines_.empty()) return false;
    if (cursor_ < 0) {
      savedDraft_ = draft;
      cursor_ = (int)lines_.size() - 1;
    } else if (cursor_ > 0) {
      --cursor_;
    } else {
      return false;
    }
    *out = lines_[(std::size_t)cursor_];
    return true;
  }
  bool recallNext(std::string* out) {
    if (!out || cursor_ < 0) return false;
    if (cursor_ < (int)lines_.size() - 1) {
      ++cursor_;
      *out = lines_[(std::size_t)cursor_];
    } else {
      *out = savedDraft_;
      cancelRecall();
    }
    return true;
  }
  void cancelRecall() {
    cursor_ = -1;
    savedDraft_.clear();
  }
  void clear() {
    lines_.clear();
    cancelRecall();
  }
  /* Pure append for immutable stores. */
  static std::vector<std::string> appendLine(
      const std::vector<std::string>& existing,
      const std::string& line,
      int maxEntries = kMaxEntries) {
    if (maxEntries <= 0 || isBlank(line) ||
        (!existing.empty() &&
         existing.back() == line))
      return existing;
    std::vector<std::string> r = existing;
    r.push_back(line);
    while ((int)r.size() > maxEntries)
      r.erase(r.begin());
    return r;
  }

 private:
  int maxEntries_;
  std::vector<std::string> lines_;
  int cursor_ = -1;
  std::string savedDraft_;
};

/* D-C798-2 */
class SentHistoryStore {
 public:
  explicit SentHistoryStore(
      int maxThreads = kMaxThreads,
      int maxLines = kMaxEntries)
      : maxThreads_(maxThreads > 0 ? maxThreads : 0),
        maxLines_(maxLines > 0 ? maxLines : 0) {}
  bool valid() const {
    return maxThreads_ > 0 && maxLines_ > 0;
  }
  std::size_t threadCount() const {
    return order_.size();
  }
  std::vector<std::string> historyFor(
      const std::string& key) const {
    for (const auto& kv : order_)
      if (kv.first == key) return kv.second;
    return {};
  }
  void record(const std::string& key,
              const std::string& line) {
    if (!valid() || isBlank(line)) return;
    std::vector<std::string> lines = historyFor(key);
    lines = HistoryBuffer::appendLine(
        lines, line, maxLines_);
    order_.erase(
        std::remove_if(
            order_.begin(), order_.end(),
            [&](const auto& kv) {
              return kv.first == key;
            }),
        order_.end());
    order_.push_back({key, lines});
    while ((int)order_.size() > maxThreads_)
      order_.erase(order_.begin());
  }
  void clear(const std::string& key) {
    order_.erase(
        std::remove_if(
            order_.begin(), order_.end(),
            [&](const auto& kv) {
              return kv.first == key;
            }),
        order_.end());
  }
  void clearAll() {
    order_.clear();
    boundAccount_.clear();
    hasBound_ = false;
  }
  void bindAccount(const std::string& accountKey) {
    const std::string n = trim(accountKey);
    if (n.empty()) return;
    if (hasBound_ && boundAccount_ != n)
      order_.clear();
    boundAccount_ = n;
    hasBound_ = true;
  }

 private:
  int maxThreads_;
  int maxLines_;
  /* oldest .. newest */
  std::vector<std::pair<
      std::string, std::vector<std::string>>> order_;
  std::string boundAccount_;
  bool hasBound_ = false;
};

/* D-C798-3 */
struct MentionCandidate {
  std::string id;
  std::string displayName;
  bool hasDistance = false;
  double distanceMeters = 0.0;
};
struct MentionQuery {
  bool valid = false;
  int startIndex = -1;
  int endIndex = -1;
  std::string query;
};
struct MentionReplacement {
  std::string text;
  int cursorPosition = 0;
};

inline MentionQuery extractMentionQuery(
    const std::string& text, int cursorPosition,
    int selectionStart) {
  MentionQuery none;
  if (selectionStart != cursorPosition) return none;
  int cursor = std::max(
      0, std::min(cursorPosition, (int)text.size()));
  if (cursor == 0) return none;
  for (int i = cursor - 1; i >= 0; --i) {
    const char ch = text[(std::size_t)i];
    if (ch == '\n' || ch == '\r') return none;
    if (ch == '@') {
      const bool boundary =
          i == 0 ||
          std::isspace((unsigned char)text[i - 1]);
      if (!boundary) return none;
      std::string q =
          text.substr(i + 1, cursor - i - 1);
      if ((int)q.size() > kMaxQueryLength)
        return none;
      if (!q.empty() && q[0] == ' ') return none;
      if (q.find("  ") != std::string::npos)
        return none;
      MentionQuery r;
      r.valid = true;
      r.startIndex = i;
      r.endIndex = cursor;
      r.query = q;
      return r;
    }
    if (cursor - i > kMaxQueryLength + 1)
      return none;
  }
  return none;
}
inline MentionQuery extractMentionQuery(
    const std::string& text, int cursorPosition) {
  return extractMentionQuery(
      text, cursorPosition, cursorPosition);
}

inline int matchRank(const std::string& name,
                     const std::string& needleLower) {
  if (needleLower.empty()) return 0;
  const std::string ln = lower(name);
  if (ln.rfind(needleLower, 0) == 0) return 0;
  std::size_t i = 0;
  while (i < ln.size()) {
    while (i < ln.size() &&
           (std::isspace((unsigned char)ln[i]) ||
            ln[i] == '.' || ln[i] == '_' ||
            ln[i] == '-'))
      ++i;
    std::size_t j = i;
    while (j < ln.size() &&
           !std::isspace((unsigned char)ln[j]) &&
           ln[j] != '.' && ln[j] != '_' &&
           ln[j] != '-')
      ++j;
    if (j > i &&
        ln.compare(i, needleLower.size(),
                   needleLower) == 0 &&
        needleLower.size() <= j - i)
      return 1;
    i = j;
  }
  return -1;
}

inline std::vector<MentionCandidate> matchCandidates(
    const std::string& query,
    const std::vector<MentionCandidate>& candidates,
    int maxResults = kMaxResults) {
  std::vector<MentionCandidate> out;
  if (maxResults <= 0 || candidates.empty())
    return out;
  std::vector<MentionCandidate> dedup;
  for (const auto& raw : candidates) {
    MentionCandidate c = raw;
    c.displayName = trim(raw.displayName);
    if (c.displayName.empty() ||
        c.displayName == "\xE2\x80\x94")
      continue;
    if (!(c.hasDistance &&
          std::isfinite(c.distanceMeters) &&
          c.distanceMeters >= 0.0)) {
      c.hasDistance = false;
      c.distanceMeters = 0.0;
    }
    bool replaced = false;
    for (auto& e : dedup) {
      if (e.id != c.id) continue;
      const bool closer =
          c.hasDistance &&
          (!e.hasDistance ||
           c.distanceMeters < e.distanceMeters);
      if (closer) e = c;
      replaced = true;
      break;
    }
    if (!replaced) dedup.push_back(c);
  }
  struct Ranked {
    MentionCandidate c;
    int rank;
    double dist;
    std::string sortName;
  };
  std::vector<Ranked> ranked;
  const std::string needle = lower(query);
  for (const auto& c : dedup) {
    const int rank = matchRank(c.displayName, needle);
    if (rank < 0) continue;
    ranked.push_back(
        {c, rank,
         c.hasDistance
             ? c.distanceMeters
             : std::numeric_limits<double>::infinity(),
         lower(c.displayName)});
  }
  std::sort(ranked.begin(), ranked.end(),
            [](const Ranked& a, const Ranked& b) {
              if (a.dist != b.dist)
                return a.dist < b.dist;
              if (a.rank != b.rank)
                return a.rank < b.rank;
              return a.sortName < b.sortName;
            });
  for (const auto& r : ranked) {
    if ((int)out.size() >= maxResults) break;
    out.push_back(r.c);
  }
  return out;
}

inline MentionReplacement applyMention(
    const std::string& text,
    const MentionQuery& query,
    const MentionCandidate& candidate) {
  const int len = (int)text.size();
  const int start =
      std::max(0, std::min(query.startIndex, len));
  const int end =
      std::max(start, std::min(query.endIndex, len));
  const std::string prefix = text.substr(0, start);
  const std::string suffix = text.substr(end);
  const std::string token =
      "@" + trim(candidate.displayName);
  const bool followingSpace =
      !suffix.empty() && suffix[0] == ' ';
  MentionReplacement r;
  r.text = prefix + token +
           (followingSpace ? "" : " ") + suffix;
  r.cursorPosition = std::max(
      0, std::min((int)prefix.size() +
                      (int)token.size() + 1,
                  (int)r.text.size()));
  return r;
}

inline bool shouldHandleHistoryKey(
    const std::string& text, bool ctrlPressed) {
  return ctrlPressed ||
         text.find('\n') == std::string::npos;
}

/* D-C798-4 */
class Policy {
 public:
  /* Caller-resolved text, trimmed; missing
   * locale (empty) shows KEY itself. */
  std::string resolveKey(
      const std::string& key,
      const std::string& resolved = "") {
    if (tornDown_) { ++invalid_; return key; }
    for (const auto& row : kKeys) {
      if (key == row.key) {
        ++ok_;
        const std::string t = trim(resolved);
        return t.empty() ? key : t;
      }
    }
    ++invalid_;
    return key;
  }
  bool historyKey(const std::string& text,
                  bool ctrlPressed) {
    if (tornDown_) { ++invalid_; return false; }
    ++ok_;
    return shouldHandleHistoryKey(text, ctrlPressed);
  }
  std::string status() const { return kStatusKey; }
  long long ok() const { return ok_; }
  long long invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  void teardown() {
    tornDown_ = true;
    ok_ = 0;
    invalid_ = 0;
  }

 private:
  bool tornDown_ = false;
  long long ok_ = 0;
  long long invalid_ = 0;
};

inline bool composerAssistOk798() {
  HistoryBuffer h(3);
  h.record("one");
  h.record("one");
  h.record("  ");
  h.record("two");
  std::string out;
  if (h.size() != 2) return false;
  if (!h.recallPrevious("draft", &out) ||
      out != "two")
    return false;
  if (!h.recallPrevious("two", &out) ||
      out != "one")
    return false;
  if (h.recallPrevious("one", &out)) return false;
  if (!h.recallNext(&out) || out != "two")
    return false;
  if (!h.recallNext(&out) || out != "draft")
    return false;
  const MentionQuery q =
      extractMentionQuery("hi @al", 6);
  if (!q.valid || q.query != "al" ||
      q.startIndex != 3)
    return false;
  if (extractMentionQuery("a@b", 3).valid)
    return false;
  const auto m = matchCandidates(
      "al",
      {{"1", "Alice Liddell", true, 30.0},
       {"2", "Bob Alan", true, 5.0},
       {"3", "Al Near", false, 0.0}});
  if (m.size() != 3 || m[0].id != "2" ||
      m[2].id != "3")
    return false;
  const auto rep = applyMention(
      "hi @al", q, m[1]);
  if (rep.text != "hi @Alice Liddell " ||
      rep.cursorPosition != (int)rep.text.size())
    return false;
  return shouldHandleHistoryKey("one line", false) &&
         !shouldHandleHistoryKey("a\nb", false) &&
         shouldHandleHistoryKey("a\nb", true);
}

}  // namespace linkpoint::composerassist
