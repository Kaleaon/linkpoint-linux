/* NotecardEmbeddedMarkerPolicy —
 * mirror cycle 757. Origin: Android
 * 157b9324 "Keep notecard embedded
 * markers from claiming the wrong
 * item" (head of 00925920..157b9324,
 * 52c/82f exact via PAT compare).
 * appendEmbeddedItem chose the next
 * ext char index from the embedded
 * entry list alone: a body carrying
 * a marker whose entry is missing
 * (partially parsed or hand-edited
 * notecard) had that orphan marker's
 * index claimed by the append, so
 * the orphan position silently
 * resolved to the new item.
 * removeEmbeddedItem deleted every
 * marker carrying the removed
 * entry's ext index before checking
 * survivors: with two entries
 * sharing one ext index (malformed
 * block), removing the first deleted
 * the shared marker and orphaned
 * the survivor, and the survivor
 * map was last-wins. Linux had
 * c593 parse/encode only — no
 * append/remove marker policy
 * (grep-verified). Translated, not
 * copied: Qt6 desktop mouse+
 * keyboard, multi-window editor
 * panes over base linuxX64/
 * linuxArm64 C ABI; body is UTF-8
 * bytes, markers are the SL
 * private-use code points
 * U+100000+extCharIndex. Item
 * id/name are inventory data, never
 * shell literals. No protocol
 * behaviour invented.
 *
 * D-C757-1 append never claims an
 *   orphan: nextIndex = max(entry
 *   count, max entry extCharIndex+1,
 *   max body marker index+1). The
 *   new entry takes nextIndex and
 *   its marker is appended to the
 *   body; existing body bytes and
 *   entries are untouched. A marker
 *   is a strictly valid UTF-8 code
 *   point in [U+100000, U+10FFFF];
 *   invalid bytes are body data,
 *   never markers. nextIndex past
 *   U+10FFFF (index 0xFFFF) is
 *   refused unchanged rather than
 *   emitting an unencodable marker;
 *   a blank item id is refused too
 *   (the Android caller guarantees
 *   an item; the desktop shell never
 *   appends an anonymous entry).
 * D-C757-2 remove keeps the shared
 *   marker for the survivor:
 *   survivors re-index sequentially
 *   0..n-1 in order; the old->new
 *   marker map is first-survivor-
 *   wins for duplicate ext indices.
 *   Body rewrite priority: a marker
 *   whose index maps to a survivor
 *   is rewritten to the survivor's
 *   new index (even when it equals
 *   the removed index); only a
 *   marker with no survivor and
 *   equal to the removed index is
 *   deleted; orphan markers and all
 *   non-marker bytes pass through
 *   byte-exact. Empty body still
 *   re-indexes the entries.
 * D-C757-3 classify + identity:
 *   every call reports outcome +
 *   changed + markerIndex, plus
 *   orphanSkipped (the body-marker
 *   term decided nextIndex) and
 *   sharedMarkerKept (a survivor
 *   shared the removed index), so
 *   the Qt editor model resets and
 *   announces only what happened.
 *   Out-of-range remove is identity
 *   changed=false, never a clamp.
 * D-C757-4 consumer: Qt objectName
 *   + localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   appended/orphanSkipped/removed/
 *   sharedKept/invalid/unchanged;
 *   teardown clears and refuses
 *   more.
 * Defects not copied: orphan marker
 * index claimed by append, shared
 * marker deleted out from under a
 * survivor, duplicate survivor map
 * last-wins, unencodable marker
 * past U+10FFFF, anonymous entry
 * appended, remove index clamped,
 * English literal labels.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::notecardmarker {

inline constexpr int kCycle = 757;
inline constexpr int kDecisions = 4;
inline constexpr int32_t kMarkerBase = 0x100000;
inline constexpr int32_t kMaxMarkerIndex = 0xFFFF;
inline constexpr const char* kStatusObjectName =
    "notecard_embedded_marker_status";
inline constexpr const char* kStatusKey =
    "shell.notecard.embedded_marker_status";

struct Entry {
  int extCharIndex = -1;
  std::string itemId;
  std::string name;
  bool operator==(const Entry& o) const {
    return extCharIndex == o.extCharIndex &&
           itemId == o.itemId && name == o.name;
  }
  bool operator!=(const Entry& o) const {
    return !(*this == o);
  }
};

/* Strict UTF-8 decode of one code point
 * at pos; returns byte length, or 0 when
 * the bytes are not a valid scalar
 * (overlong, surrogate, > U+10FFFF,
 * truncated, stray continuation). */
inline std::size_t decodeUtf8(const std::string& s,
                              std::size_t pos,
                              int32_t* cp) {
  if (pos >= s.size() || !cp) return 0;
  auto b = [&](std::size_t i) {
    return (unsigned char)s[pos + i];
  };
  unsigned char c = b(0);
  if (c < 0x80) {
    *cp = c;
    return 1;
  }
  auto cont = [&](std::size_t i) {
    return pos + i < s.size() &&
           (b(i) & 0xC0) == 0x80;
  };
  if (c >= 0xC2 && c <= 0xDF && cont(1)) {
    *cp = ((c & 0x1F) << 6) | (b(1) & 0x3F);
    return 2;
  }
  if (c >= 0xE0 && c <= 0xEF && cont(1) && cont(2)) {
    int32_t v = ((c & 0x0F) << 12) |
                ((b(1) & 0x3F) << 6) | (b(2) & 0x3F);
    if (v < 0x800 || (v >= 0xD800 && v <= 0xDFFF))
      return 0;
    *cp = v;
    return 3;
  }
  if (c >= 0xF0 && c <= 0xF4 && cont(1) && cont(2) &&
      cont(3)) {
    int32_t v = ((c & 0x07) << 18) |
                ((b(1) & 0x3F) << 12) |
                ((b(2) & 0x3F) << 6) | (b(3) & 0x3F);
    if (v < 0x10000 || v > 0x10FFFF) return 0;
    *cp = v;
    return 4;
  }
  return 0;
}

inline std::optional<std::string> markerForIndex(
    int index) {
  if (index < 0 || index > kMaxMarkerIndex)
    return std::nullopt;
  int32_t cp = kMarkerBase + index;
  std::string out;
  out += (char)(0xF0 | (cp >> 18));
  out += (char)(0x80 | ((cp >> 12) & 0x3F));
  out += (char)(0x80 | ((cp >> 6) & 0x3F));
  out += (char)(0x80 | (cp & 0x3F));
  return out;
}

/* Every body marker index, in body
 * order; invalid bytes are skipped as
 * data, never read as markers. */
inline std::vector<int> collectMarkerIndices(
    const std::string& body) {
  std::vector<int> out;
  std::size_t i = 0;
  while (i < body.size()) {
    int32_t cp = 0;
    std::size_t n = decodeUtf8(body, i, &cp);
    if (n == 0) {
      ++i;
      continue;
    }
    if (cp >= kMarkerBase)
      out.push_back((int)(cp - kMarkerBase));
    i += n;
  }
  return out;
}

enum class Outcome {
  kAppended,
  kRemoved,
  kInvalidRemoveIndex,
  kInvalidEntry,
  kIndexExhausted,
};

struct Result {
  std::string body;
  std::vector<Entry> items;
  Outcome outcome = Outcome::kAppended;
  bool changed = false;
  int markerIndex = -1;
  bool orphanSkipped = false;
  bool sharedMarkerKept = false;
};

/* D-C757-1/3: append proto as a new
 * embedded entry; its extCharIndex is
 * assigned here, never by the caller. */
inline Result appendEmbedded(
    const std::string& body,
    const std::vector<Entry>& items,
    const Entry& proto) {
  Result r;
  r.body = body;
  r.items = items;
  if (proto.itemId.empty()) {
    r.outcome = Outcome::kInvalidEntry;
    return r;
  }
  int64_t entriesCandidate = (int64_t)items.size();
  for (const Entry& e : items) {
    int64_t cand = (int64_t)e.extCharIndex + 1;
    if (cand > entriesCandidate)
      entriesCandidate = cand;
  }
  int64_t bodyCandidate = 0;
  for (int idx : collectMarkerIndices(body)) {
    int64_t cand = (int64_t)idx + 1;
    if (cand > bodyCandidate) bodyCandidate = cand;
  }
  int64_t next = entriesCandidate > bodyCandidate
                     ? entriesCandidate
                     : bodyCandidate;
  if (next > kMaxMarkerIndex) {
    r.outcome = Outcome::kIndexExhausted;
    return r;
  }
  Entry entry = proto;
  entry.extCharIndex = (int)next;
  r.body = body + *markerForIndex((int)next);
  r.items.push_back(entry);
  r.outcome = Outcome::kAppended;
  r.changed = true;
  r.markerIndex = (int)next;
  r.orphanSkipped = bodyCandidate > entriesCandidate;
  return r;
}

/* D-C757-2/3: remove items[removeIndex],
 * re-index survivors, rewrite markers
 * survivor-first. */
inline Result removeEmbedded(
    const std::string& body,
    const std::vector<Entry>& items,
    int removeIndex) {
  Result r;
  r.body = body;
  r.items = items;
  if (removeIndex < 0 ||
      removeIndex >= (int)items.size()) {
    r.outcome = Outcome::kInvalidRemoveIndex;
    return r;
  }
  const int removedExt = items[removeIndex].extCharIndex;
  std::vector<Entry> survivors;
  /* old ext index -> new index, first
   * survivor wins on duplicates. */
  std::vector<std::pair<int, int>> oldToNew;
  for (int i = 0; i < (int)items.size(); ++i) {
    if (i == removeIndex) continue;
    Entry e = items[i];
    int newIdx = (int)survivors.size();
    bool seen = false;
    for (const auto& p : oldToNew)
      if (p.first == e.extCharIndex) seen = true;
    if (!seen) oldToNew.emplace_back(e.extCharIndex,
                                     newIdx);
    if (e.extCharIndex == removedExt)
      r.sharedMarkerKept = true;
    e.extCharIndex = newIdx;
    survivors.push_back(e);
  }
  std::string out;
  out.reserve(body.size());
  std::size_t i = 0;
  while (i < body.size()) {
    int32_t cp = 0;
    std::size_t n = decodeUtf8(body, i, &cp);
    if (n == 0) {
      out += body[i];
      ++i;
      continue;
    }
    if (cp >= kMarkerBase) {
      int ext = (int)(cp - kMarkerBase);
      int mapped = -1;
      for (const auto& p : oldToNew)
        if (p.first == ext) mapped = p.second;
      if (mapped >= 0) {
        out += *markerForIndex(mapped);
      } else if (ext == removedExt) {
        /* deleted: no survivor claims it */
      } else {
        out.append(body, i, n);
      }
    } else {
      out.append(body, i, n);
    }
    i += n;
  }
  r.body = out;
  r.items = survivors;
  r.outcome = Outcome::kRemoved;
  r.changed = true;
  r.markerIndex = removedExt;
  return r;
}

inline bool notecardMarkerOk757() {
  return kCycle == 757 && kDecisions == 4;
}

class Policy {
 public:
  bool onAppend(const std::string& body,
                const std::vector<Entry>& items,
                const Entry& proto, Result* out) {
    if (tornDown_ || !out) return false;
    *out = appendEmbedded(body, items, proto);
    return count(*out);
  }
  bool onRemove(const std::string& body,
                const std::vector<Entry>& items,
                int removeIndex, Result* out) {
    if (tornDown_ || !out) return false;
    *out = removeEmbedded(body, items, removeIndex);
    return count(*out);
  }
  int64_t appended() const { return appended_; }
  int64_t orphanSkipped() const {
    return orphanSkipped_;
  }
  int64_t removed() const { return removed_; }
  int64_t sharedKept() const { return sharedKept_; }
  int64_t invalid() const { return invalid_; }
  int64_t unchanged() const { return unchanged_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    appended_ = orphanSkipped_ = removed_ =
        sharedKept_ = invalid_ = unchanged_ = 0;
    tornDown_ = true;
  }

 private:
  bool count(const Result& r) {
    switch (r.outcome) {
      case Outcome::kAppended:
        ++appended_;
        if (r.orphanSkipped) ++orphanSkipped_;
        break;
      case Outcome::kRemoved:
        ++removed_;
        if (r.sharedMarkerKept) ++sharedKept_;
        break;
      case Outcome::kInvalidRemoveIndex:
      case Outcome::kInvalidEntry:
      case Outcome::kIndexExhausted:
        ++invalid_;
        break;
    }
    if (!r.changed) ++unchanged_;
    return true;
  }
  bool tornDown_ = false;
  int64_t appended_ = 0, orphanSkipped_ = 0;
  int64_t removed_ = 0, sharedKept_ = 0;
  int64_t invalid_ = 0, unchanged_ = 0;
};

}  // namespace linkpoint::notecardmarker
