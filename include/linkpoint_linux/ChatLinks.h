/* Mirror cycle 485 (Linux): Android PR #276 merge
 * 657a6a795310dd338934bfc2f67d0953744fc1b6 (head
 * 938f199d, base d92d55df, 10f +806/-43): inline
 * clickable SLURLs + web links in chat, and session
 * read-cursor unread badges. Read exact via PAT
 * gh.py (pulls/276 + files, GH_LIMIT large) and
 * gh_fetch.py blobs (ChatLinkParser.kt 116 lines,
 * ChatLinkParserTest 97, ChatReadCursorTest 203,
 * ChatLinkText.kt 102; ViewerSession/Models/
 * ViewerHost/Root/ChatScreen patches). Genuine
 * feature — no fall-through to PR #223 (localization
 * restore; Linux already carries that surface from
 * c457 LocalizationCatalog + c458 call sites).
 * Credits cycle 74 SLURL C ABI (lp_slurl_parse_url,
 * strict schemes, ASCII region, clamp/defaults —
 * reused, not re-invented), c434 LoadURL caution
 * (LoadUrlValidator + mandatory confirm modal),
 * c457/c458 localization. Qt-free exact contract;
 * Qt wiring pending (no chat surface in src/).
 *
 * D-C485-1 LINK DETECTION: candidates are explicit
 *   secondlife:// sl:// hop:// http:// https://
 *   (case-insensitive) plus bare maps.secondlife.com/
 *   secondlife/... and (www.)slurl.com/secondlife/...
 *   at a boundary (start or [\s(\[<"']); a candidate
 *   runs to the next whitespace. Bare web-SLURL hosts
 *   normalise to https://<raw>; rawText keeps the
 *   as-typed form, url the normalised form. Spans
 *   carry byte start/endExclusive into the original
 *   text (Android indices are UTF-16 code units;
 *   QString is also UTF-16, so the Qt shell converts
 *   byte offsets once at the boundary — D-C485-6).
 * D-C485-2 CLASSIFICATION: SLURL candidates go
 *   through the cycle-74 strict parser semantics
 *   (schemes above; app/teleport|worldmap only;
 *   hop requires host; grid-qualified
 *   secondlife://<host>/secondlife/... carries
 *   gridHost; percent-decode strict UTF-8; region
 *   [\w .'-]{1,64} ASCII; 1..4 segments; coords
 *   round-then-clamp x/y 0..255 z 0..4095, defaults
 *   128/128/30; query/fragment stripped before the
 *   scheme match). Remaining http(s) candidates are
 *   WEB only if LoadUrlValidator-clean (c434: trim,
 *   no whitespace/control, http/https scheme, host
 *   non-blank). javascript:/mailto:/plain
 *   Region/x/y/z never linkify.
 * D-C485-3 TRAILING PUNCTUATION: always trim
 *   . , ! ? ; : > " ' from the candidate tail;
 *   trim ) or ] only while closers outnumber openers
 *   in the remaining candidate (balanced parens in
 *   Wikipedia-style URLs survive). Trimmed bytes
 *   stay plain text; span text always equals
 *   text.substr(start, endExclusive-start).
 * D-C485-4 READ CURSORS: per-channel message-id
 *   cursors (local, per-IM-session, per-group),
 *   monotonic (mark-read advances to the latest id
 *   present in that channel, never backwards, no-op
 *   when the channel is empty). ChatUnreadState =
 *   {localCount, imCounts, groupCounts} with
 *   imTotal/groupTotal/totalCount derived; zero
 *   channels are absent from the maps. Recompute on
 *   every append, group append and mute-list change
 *   (muting retroactively drops that sender's
 *   unread; unmuting restores it). Excluded always:
 *   outgoing, self-echo (fromId == self), muted
 *   sender (except the null UUID, which is never
 *   mute-excluded). Object IMs count as local;
 *   system lines are non-unread (trackUnread=false,
 *   pruned when they leave the retained window).
 *   IM entries without a session id are skipped.
 *   Legacy counters stay in sync with the state.
 *   Reset (logout) zeroes cursors + state. Chat
 *   retention cap is 1000 entries (Android
 *   takeLast(1000)); group cap is per-session.
 * D-C485-5 ROUTING + BADGES: a SLURL span routes to
 *   the teleport-confirm dialog (cycle-74 flow:
 *   never teleport without explicit confirm), a WEB
 *   span to the c434 caution modal (never auto-open,
 *   even https). Chat tab badge = totalCount;
 *   sub-tab/row badges = localCount / per-session /
 *   per-group counts; group sub-tab adds group
 *   notices on top (Android ChatScreen), People tab
 *   notices+offers are a separate surface (c434).
 * D-C485-6 LINUX/QT TRANSLATION (desktop mouse +
 *   keyboard, multi-window): chat transcript is a
 *   QTextBrowser/QListView rich-text delegate;
 *   spans render as underlined anchors in the
 *   palette link colour, hover tooltip = full
 *   normalised URL (never the truncated display),
 *   right-click context menu Copy Link / Copy
 *   Message, Tab-focusable anchors with Enter to
 *   activate and AT-SPI link role + accessible name
 *   = rawText + kind. Unread badges are QToolBar/
 *   dock-tab badges + window-title/taskbar count
 *   (Unity launcher count where available), updated
 *   from the same ChatUnreadState; marking read
 *   happens when the channel view is actually shown
 *   (visible + focused window), not on append.
 *   All strings via lpTr (c458); no hardcoded
 *   English. No Qt build claimed: no Qt6 on VM.
 *
 * Defects-not-to-copy (recorded, not mirrored):
 *  a) Android candidate regex has NO boundary before
 *     a scheme, so "xhttps://a.b" / "asecondlife://"
 *     linkify mid-word. Linux requires a non-word
 *     boundary before every scheme (pinned below).
 *  b) An http(s) maps/slurl URL whose SLURL parse
 *     fails falls through and linkifies as WEB,
 *     opening the browser caution for what the
 *     sender meant as a teleport. Linux drops it.
 *  c) Trailing trim misses } * _ ~ ` | so markdown
 *     emphasis/code spans leak into URLs. Linux
 *     trims those too (balanced } like ) ]).
 *  d) ViewerHost.openWebLinkCaution falls back to
 *     the raw unvalidated URL when validation fails
 *     and hardcodes English "Web link in chat".
 *     Linux: invalid => blocked, no openable record;
 *     title localised (c457/c458).
 *  e) Root badge = max(chatUnread.totalCount,
 *     rememberChatUnreadCount) — two sources of
 *     truth can resurrect cleared counts. Linux:
 *     ChatUnreadState is the only source.
 *  f) Recompute is O(retained) on every append and
 *     unread silently evaporates past the 1000 cap.
 *     Linux keeps the semantics but the shell must
 *     not claim counts beyond the retained window;
 *     incremental counting is a base-side follow-up.
 *  g) ChatLinkText remember() keys on click lambdas
 *     (unstable identity => reparse per recompose)
 *     and offers no copy/focus/visited affordance.
 *     Linux: parse once per message id (D-C485-6).
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::chatlinks {

inline constexpr int kPrFiles = 10;
inline constexpr int kPrAdditions = 806;
inline constexpr int kPrDeletions = 43;
inline constexpr int kChatRetentionCap = 1000;
inline constexpr int kCoordDefaultX = 128;
inline constexpr int kCoordDefaultY = 128;
inline constexpr int kCoordDefaultZ = 30;

inline std::string lower(std::string_view s) {
  std::string r(s);
  for (auto& c : r) c = (char)std::tolower((unsigned char)c);
  return r;
}
inline bool startsWithCI(std::string_view s, std::string_view p) {
  return s.size() >= p.size() && lower(s.substr(0, p.size())) == lower(p);
}

struct SlurlDestination {
  std::string region;
  int x = kCoordDefaultX, y = kCoordDefaultY, z = kCoordDefaultZ;
  std::string gridHost; /* empty when none */
};

inline bool percentDecodeStrict(std::string_view in, std::string& out) {
  out.clear();
  for (size_t i = 0; i < in.size(); i++) {
    if (in[i] != '%') { out += in[i]; continue; }
    if (i + 2 >= in.size()) return false;
    auto hex = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    int hi = hex(in[i + 1]), lo = hex(in[i + 2]);
    if (hi < 0 || lo < 0) return false;
    out += (char)(hi * 16 + lo);
    i += 2;
  }
  /* strict UTF-8 validation of the decoded bytes */
  for (size_t i = 0; i < out.size();) {
    unsigned char c = (unsigned char)out[i];
    if (c < 0x80) { i++; continue; }
    int need = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2
               : (c & 0xF8) == 0xF0 ? 3 : -1;
    if (need < 0 || i + (size_t)need >= out.size()) return false;
    for (int k = 1; k <= need; k++)
      if (((unsigned char)out[i + k] & 0xC0) != 0x80) return false;
    i += (size_t)need + 1;
  }
  return true;
}

inline bool validRegion(const std::string& r) {
  if (r.empty() || r.size() > 64) return false;
  for (unsigned char c : r)
    if (!(std::isalnum(c) || c == '_' || c == ' ' || c == '.' ||
          c == '\'' || c == '-'))
      return false;
  return true;
}

inline std::vector<std::string> splitPath(std::string_view p) {
  std::vector<std::string> v;
  size_t i = 0;
  while (i <= p.size()) {
    size_t j = p.find('/', i);
    if (j == std::string_view::npos) j = p.size();
    v.emplace_back(p.substr(i, j - i));
    if (j == p.size()) break;
    i = j + 1;
  }
  while (!v.empty() && v.back().empty()) v.pop_back();
  return v;
}

inline bool parseCoord(const std::string& s, int hi, int& out) {
  if (s.empty()) return false;
  try {
    size_t used = 0;
    double d = std::stod(s, &used);
    if (used != s.size() || !std::isfinite(d)) return false;
    long v = std::lround(d); /* ties away; pre-clamp only vs Kotlin */
    if (d > 0 && std::fabs(d - std::floor(d) - 0.5) < 1e-9)
      v = (long)std::floor(d) + 1; /* Kotlin tie toward +inf */
    out = (int)std::clamp<long>(v, 0, hi);
    return true;
  } catch (...) { return false; }
}

/* region[/x[/y[/z]]] segments -> destination (cycle-74 rules). */
inline std::optional<SlurlDestination> destFromSegments(
    const std::vector<std::string>& seg, const std::string& gridHost) {
  if (seg.empty() || seg.size() > 4) return std::nullopt;
  for (auto& s : seg) if (s.empty()) return std::nullopt;
  SlurlDestination d;
  d.gridHost = gridHost;
  if (!percentDecodeStrict(seg[0], d.region) || !validRegion(d.region))
    return std::nullopt;
  int* coords[3] = {&d.x, &d.y, &d.z};
  const int his[3] = {255, 255, 4095};
  for (size_t i = 1; i < seg.size(); i++) {
    std::string dec;
    if (!percentDecodeStrict(seg[i], dec) ||
        !parseCoord(dec, his[i - 1], *coords[i - 1]))
      return std::nullopt;
  }
  return d;
}

/* Strict SLURL parse (SlurlParser.parseUrl / cycle-74). */
inline std::optional<SlurlDestination> parseSlurlUrl(std::string_view urlIn) {
  std::string url(urlIn);
  /* strip query/fragment before scheme match (c74) */
  size_t cut = url.find_first_of("?#");
  if (cut != std::string::npos) url.erase(cut);
  std::string low = lower(url);
  auto rest = [&](std::string_view scheme) {
    return std::string_view(url).substr(scheme.size());
  };
  if (startsWithCI(url, "secondlife://") || startsWithCI(url, "sl://")) {
    std::string_view r = startsWithCI(url, "secondlife://")
                             ? rest("secondlife://") : rest("sl://");
    while (!r.empty() && r.front() == '/') r.remove_prefix(1);
    auto seg = splitPath(r);
    if (!seg.empty() && lower(seg[0]) == "app") {
      if (seg.size() < 2 || (lower(seg[1]) != "teleport" &&
                             lower(seg[1]) != "worldmap"))
        return std::nullopt;
      return destFromSegments(
          std::vector<std::string>(seg.begin() + 2, seg.end()), "");
    }
    /* grid-qualified: <host>/secondlife/Region/... */
    if (seg.size() >= 3 && lower(seg[1]) == "secondlife" &&
        seg[0].find('.') != std::string::npos)
      return destFromSegments(
          std::vector<std::string>(seg.begin() + 2, seg.end()), seg[0]);
    return destFromSegments(seg, "");
  }
  if (startsWithCI(url, "hop://")) {
    auto seg = splitPath(rest("hop://"));
    if (seg.size() < 2 || seg[0].empty()) return std::nullopt;
    std::string host = seg[0];
    std::vector<std::string> tail(seg.begin() + 1, seg.end());
    if (!tail.empty() && lower(tail[0]) == "app") {
      if (tail.size() < 2 || (lower(tail[1]) != "teleport" &&
                              lower(tail[1]) != "worldmap"))
        return std::nullopt;
      tail.erase(tail.begin(), tail.begin() + 2);
    }
    return destFromSegments(tail, host);
  }
  if (startsWithCI(url, "http://") || startsWithCI(url, "https://")) {
    std::string_view r = std::string_view(url).substr(url.find("://") + 3);
    size_t slash = r.find('/');
    if (slash == std::string_view::npos) return std::nullopt;
    std::string host = lower(r.substr(0, slash));
    if (host != "maps.secondlife.com" && host != "slurl.com" &&
        host != "www.slurl.com")
      return std::nullopt;
    auto seg = splitPath(r.substr(slash + 1));
    if (seg.empty() || lower(seg[0]) != "secondlife")
      return std::nullopt;
    return destFromSegments(
        std::vector<std::string>(seg.begin() + 1, seg.end()), "");
  }
  (void)low;
  return std::nullopt;
}

/* LoadUrlValidator shape (c434): http/https + real host. */
inline bool validWebUrl(std::string_view url, std::string* hostOut = nullptr) {
  size_t p = url.find("://");
  if (p == std::string_view::npos) return false;
  std::string scheme = lower(url.substr(0, p));
  if (scheme != "http" && scheme != "https") return false;
  for (unsigned char c : url)
    if (c <= 0x20 || c == 0x7f) return false;
  std::string_view rest = url.substr(p + 3);
  size_t end = rest.find_first_of("/?#");
  std::string_view authority = rest.substr(0, end);
  size_t at = authority.rfind('@');
  if (at != std::string_view::npos) authority = authority.substr(at + 1);
  std::string host(authority);
  size_t colon = host.rfind(':');
  if (colon != std::string::npos) {
    std::string port = host.substr(colon + 1);
    if (port.empty() ||
        !std::all_of(port.begin(), port.end(),
                     [](unsigned char c) { return std::isdigit(c); }))
      return false;
    host.erase(colon);
  }
  if (host.empty()) return false;
  for (unsigned char c : host)
    if (!(std::isalnum(c) || c == '.' || c == '-' || c == '_'))
      return false;
  if (host.front() == '.' || host.back() == '.' ||
      host.find("..") != std::string::npos)
    return false;
  if (hostOut) *hostOut = lower(host);
  return true;
}

enum class ChatLinkKind { Slurl, Web };
enum class LinkAction { TeleportConfirm, WebCaution, None };

struct ChatLinkSpan {
  size_t start = 0, endExclusive = 0;
  std::string rawText, url;
  ChatLinkKind kind = ChatLinkKind::Web;
  std::optional<SlurlDestination> slurl;
};

inline LinkAction actionFor(ChatLinkKind k) {
  return k == ChatLinkKind::Slurl ? LinkAction::TeleportConfirm
                                  : LinkAction::WebCaution;
}

inline std::string trimTrailing(std::string_view cand) {
  static const std::string always = ".,!?;:>\"'*_~`|";
  size_t end = cand.size();
  auto count = [&](char t) {
    int n = 0;
    for (size_t i = 0; i < end; i++) if (cand[i] == t) n++;
    return n;
  };
  while (end > 0) {
    char last = cand[end - 1];
    bool trim = always.find(last) != std::string::npos ||
                (last == ')' && count(')') > count('(')) ||
                (last == ']' && count(']') > count('[')) ||
                (last == '}' && count('}') > count('{'));
    if (!trim) break;
    end--;
  }
  return std::string(cand.substr(0, end));
}

inline bool isBoundaryBefore(std::string_view text, size_t i) {
  if (i == 0) return true;
  unsigned char c = (unsigned char)text[i - 1];
  return !(std::isalnum(c) || c == '_' || c == '-');
}

inline std::vector<ChatLinkSpan> parseChatLinks(std::string_view text) {
  std::vector<ChatLinkSpan> spans;
  static const char* schemes[] = {"secondlife://", "sl://", "hop://",
                                  "https://", "http://"};
  static const char* bareHosts[] = {"maps.secondlife.com/secondlife/",
                                    "www.slurl.com/secondlife/",
                                    "slurl.com/secondlife/"};
  size_t i = 0;
  while (i < text.size()) {
    size_t candStart = std::string_view::npos;
    bool bare = false;
    for (size_t j = i; j < text.size() && candStart == std::string_view::npos;
         j++) {
      if (!isBoundaryBefore(text, j)) continue;
      for (auto s : schemes)
        if (startsWithCI(text.substr(j), s)) { candStart = j; break; }
      if (candStart != std::string_view::npos) break;
      /* bare host: stricter Android lookbehind set */
      bool bareBoundary = j == 0 || std::string(" \t\r\n([<\"'")
                                        .find(text[j - 1]) !=
                                        std::string::npos;
      if (!bareBoundary) continue;
      for (auto h : bareHosts)
        if (startsWithCI(text.substr(j), h)) {
          candStart = j; bare = true; break;
        }
    }
    if (candStart == std::string_view::npos) break;
    size_t candEnd = candStart;
    while (candEnd < text.size() &&
           !std::isspace((unsigned char)text[candEnd]))
      candEnd++;
    std::string trimmed =
        trimTrailing(text.substr(candStart, candEnd - candStart));
    i = candEnd; /* never rescan inside a candidate */
    if (trimmed.empty()) continue;
    std::string normalized =
        trimmed.find("://") != std::string::npos ? trimmed
                                                 : "https://" + trimmed;
    ChatLinkSpan span;
    span.start = candStart;
    span.endExclusive = candStart + trimmed.size();
    span.rawText = trimmed;
    span.url = normalized;
    if (auto dest = parseSlurlUrl(normalized)) {
      span.kind = ChatLinkKind::Slurl;
      span.slurl = dest;
      spans.push_back(span);
      continue;
    }
    /* defect (b): SLURL-shaped but unparsable => drop, not WEB */
    std::string lowNorm = lower(normalized);
    bool slurlShaped = bare ||
        lowNorm.rfind("secondlife://", 0) == 0 ||
        lowNorm.rfind("sl://", 0) == 0 ||
        lowNorm.rfind("hop://", 0) == 0 ||
        lowNorm.find("://maps.secondlife.com/secondlife/") !=
            std::string::npos ||
        lowNorm.find("://slurl.com/secondlife/") != std::string::npos ||
        lowNorm.find("://www.slurl.com/secondlife/") != std::string::npos;
    if (slurlShaped) continue;
    if (validWebUrl(trimmed)) {
      span.kind = ChatLinkKind::Web;
      span.url = trimmed;
      spans.push_back(span);
    }
  }
  return spans;
}

/* ---- read-cursor unread (D-C485-4) ---- */
enum class ChatChannelKind { Local, Im, ObjectIm, System, Other };

struct ChatEntryLite {
  int64_t id = 0;
  ChatChannelKind kind = ChatChannelKind::Local;
  std::optional<std::string> fromId, sessionId;
  bool outgoing = false;
  bool trackUnread = true; /* system lines: false */
};
struct GroupEntryLite {
  int64_t id = 0;
  std::optional<std::string> fromId;
  bool outgoing = false;
};

struct ChatUnreadState {
  int localCount = 0;
  std::map<std::string, int> imCounts, groupCounts;
  int imTotal() const {
    int n = 0; for (auto& kv : imCounts) n += kv.second; return n;
  }
  int groupTotal() const {
    int n = 0; for (auto& kv : groupCounts) n += kv.second; return n;
  }
  int totalCount() const { return localCount + imTotal() + groupTotal(); }
  bool operator==(const ChatUnreadState& o) const {
    return localCount == o.localCount && imCounts == o.imCounts &&
           groupCounts == o.groupCounts;
  }
};

inline const char* kNullUuid = "00000000-0000-0000-0000-000000000000";

class ChatUnreadTracker {
 public:
  void setSelf(std::optional<std::string> id) { self_ = id; }
  void setMuted(std::set<std::string> ids) { muted_ = std::move(ids); }

  ChatUnreadState recompute(
      const std::vector<ChatEntryLite>& chat,
      const std::map<std::string, std::vector<GroupEntryLite>>& groups) {
    if (!nonUnreadLocalIds_.empty()) {
      std::set<int64_t> active;
      for (auto& e : chat) active.insert(e.id);
      std::set<int64_t> kept;
      for (auto id : nonUnreadLocalIds_)
        if (active.count(id)) kept.insert(id);
      nonUnreadLocalIds_ = kept;
    }
    ChatUnreadState st;
    for (auto& e : chat) {
      if (e.outgoing || excludedSender(e.fromId)) continue;
      if (e.kind == ChatChannelKind::Im) {
        if (!e.sessionId) continue;
        if (e.id > cursor(imCursors_, *e.sessionId))
          st.imCounts[*e.sessionId]++;
      } else {
        if (!e.trackUnread || nonUnreadLocalIds_.count(e.id)) continue;
        if (e.id > localCursor_) st.localCount++;
      }
    }
    for (auto& [gid, entries] : groups) {
      int n = 0;
      for (auto& e : entries) {
        if (e.outgoing || excludedSender(e.fromId)) continue;
        if (e.id > cursor(groupCursors_, gid)) n++;
      }
      if (n > 0) st.groupCounts[gid] = n;
    }
    state_ = st;
    return st;
  }

  void noteNonUnreadLocal(int64_t id) { nonUnreadLocalIds_.insert(id); }

  void markLocalRead(const std::vector<ChatEntryLite>& chat) {
    for (auto& e : chat)
      if (e.kind != ChatChannelKind::Im)
        localCursor_ = std::max(localCursor_, e.id);
  }
  void markImRead(const std::vector<ChatEntryLite>& chat,
                  const std::string& sessionId) {
    for (auto& e : chat)
      if (e.kind == ChatChannelKind::Im && e.sessionId &&
          *e.sessionId == sessionId)
        imCursors_[sessionId] =
            std::max(cursor(imCursors_, sessionId), e.id);
  }
  void markAllImsRead(const std::vector<ChatEntryLite>& chat) {
    for (auto& e : chat)
      if (e.kind == ChatChannelKind::Im && e.sessionId)
        imCursors_[*e.sessionId] =
            std::max(cursor(imCursors_, *e.sessionId), e.id);
  }
  void markGroupRead(
      const std::map<std::string, std::vector<GroupEntryLite>>& groups,
      const std::string& groupId) {
    auto it = groups.find(groupId);
    if (it == groups.end()) return;
    for (auto& e : it->second)
      groupCursors_[groupId] =
          std::max(cursor(groupCursors_, groupId), e.id);
  }
  void markAllGroupsRead(
      const std::map<std::string, std::vector<GroupEntryLite>>& groups) {
    for (auto& [gid, entries] : groups)
      for (auto& e : entries)
        groupCursors_[gid] = std::max(cursor(groupCursors_, gid), e.id);
  }
  void reset() {
    localCursor_ = 0;
    imCursors_.clear();
    groupCursors_.clear();
    nonUnreadLocalIds_.clear();
    state_ = ChatUnreadState{};
  }
  const ChatUnreadState& state() const { return state_; }
  int64_t localCursor() const { return localCursor_; }

 private:
  static int64_t cursor(const std::map<std::string, int64_t>& m,
                        const std::string& k) {
    auto it = m.find(k);
    return it == m.end() ? 0 : it->second;
  }
  bool excludedSender(const std::optional<std::string>& from) const {
    if (!from) return false;
    if (self_ && *from == *self_) return true;
    return *from != kNullUuid && muted_.count(*from) > 0;
  }
  std::optional<std::string> self_;
  std::set<std::string> muted_;
  int64_t localCursor_ = 0;
  std::map<std::string, int64_t> imCursors_, groupCursors_;
  std::set<int64_t> nonUnreadLocalIds_;
  ChatUnreadState state_;
};

/* Badge label: hidden at 0 (empty), else count (c434 shape). */
inline std::string badgeLabel(int count) {
  if (count <= 0) return "";
  if (count > 99) return "99+";
  return std::to_string(count);
}

inline bool planOk(int windows, bool singleSource, bool confirmFirst,
                   bool localised, bool coalesced) {
  return windows >= 1 && singleSource && confirmFirst && localised &&
         coalesced;
}

}  // namespace linkpoint::chatlinks
