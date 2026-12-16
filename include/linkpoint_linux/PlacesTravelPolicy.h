/* PlacesTravelPolicy.h — mirror cycle 675.
 * Origin: Linkpoint-Android burst contract 2
 * (3fa6e129, PR #1047, in d70978d5..1038eb43;
 * extracted in mirror-c674-android.md):
 * Places unified travel — tabs Favorites /
 * Landmarks / History / Destinations in that
 * order with the selected tab hosted/persisted;
 * a quick-teleport bar parsing an SLURL or
 * Region/x/y/z, defaulting coords to 128/128/25
 * when missing or unparsable and rejecting an
 * empty region; teleport back/forward from the
 * session teleportHistory gated by
 * canExecuteLocationTeleport (RLVA-aware);
 * Destinations expands to full width
 * (reduced-motion aware) with a slim in-drawer
 * browser top bar. Extends c673 Places switch
 * rows. Find Original (#1086) is the next
 * queued chunk, not this one.
 * Linux gap was real: no Places travel policy
 * existed — no tab set/order owner, no lenient
 * quick-teleport parser (ChatLinks.h is the
 * STRICT chat SLURL parser: it rejects
 * unparsable coords and defaults z=30, both
 * wrong for this bar — not reused, not
 * duplicated), and no teleport-history
 * back/forward owner with an RLVA gate.
 * Linux parameters: desktop keyboard/mouse
 * shell, Qt 6 + Vulkan over the base
 * linuxX64/linuxArm64 C ABI. History index
 * moves only on confirmed arrival, never on
 * request, so a failed teleport cannot drift
 * back/forward state (defect not copied).
 * Qt6/moc compile, the Qt Places panel, and
 * the base .so session teleport feed are U-66
 * pending, labelled; arm64 CI pending.
 * Never invent protocol behaviour. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::placestravel {

inline constexpr int kCycle = 675;
inline constexpr int kDecisions = 4;
inline constexpr int kTabCount = 4;
/* Android quick-bar defaults, verbatim. Note
 * z=25 here, not ChatLinks' strict-parse 30. */
inline constexpr int kDefaultX = 128;
inline constexpr int kDefaultY = 128;
inline constexpr int kDefaultZ = 25;
inline constexpr int kMaxCoordXY = 255;
inline constexpr int kMaxCoordZ = 4095;
/* Linux bound so a long session cannot grow
 * history without limit; oldest evicted. */
inline constexpr std::size_t kHistoryCapacity = 100;
inline constexpr const char* kStatusTextKey =
    "world.places.travel_status";
inline constexpr const char* kQuickTeleportLabelKey =
    "world.places.quick_teleport";
inline constexpr const char* kBackLabelKey =
    "world.places.teleport_back";
inline constexpr const char* kForwardLabelKey =
    "world.places.teleport_forward";
inline constexpr const char* kPersistedTabKey =
    "places.selected_tab";

inline std::string trim(std::string_view s) {
  std::size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) b++;
  while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
  return std::string(s.substr(b, e - b));
}
inline std::string lowerOf(std::string_view s) {
  std::string r(s);
  for (auto& c : r) c = (char)std::tolower((unsigned char)c);
  return r;
}

/* D-C675-1 tab set. Order is Android's:
 * Favorites, Landmarks, History, Destinations.
 * Selection is host-owned and persisted by
 * stable value string; an unrecognised
 * persisted value falls back to Favorites and
 * says so, never to a phantom tab. Only
 * Destinations expands full-width with the
 * slim browser top bar; expansion animates
 * unless reduced motion is on. */
enum class Tab { Favorites, Landmarks, History, Destinations, Unknown };

struct TabDescriptor {
  Tab tab = Tab::Unknown;
  const char* objectName = "";
  const char* labelKey = "";
  const char* persistedValue = "";
  bool valid = false;
};

inline TabDescriptor descriptorFor(Tab tab) {
  switch (tab) {
    case Tab::Favorites:
      return {tab, "places_tab_favorites",
              "world.places.tab_favorites", "favorites", true};
    case Tab::Landmarks:
      return {tab, "places_tab_landmarks",
              "world.places.tab_landmarks", "landmarks", true};
    case Tab::History:
      return {tab, "places_tab_history",
              "world.places.tab_history", "history", true};
    case Tab::Destinations:
      return {tab, "places_tab_destinations",
              "world.places.tab_destinations", "destinations", true};
    case Tab::Unknown:
      return {};
  }
  return {};
}

inline Tab tabAt(int index) {
  switch (index) {
    case 0: return Tab::Favorites;
    case 1: return Tab::Landmarks;
    case 2: return Tab::History;
    case 3: return Tab::Destinations;
    default: return Tab::Unknown;
  }
}

struct RestoredTab {
  Tab tab = Tab::Favorites;
  bool recognized = false;
};

inline RestoredTab tabFromPersisted(std::string_view value) {
  std::string v = lowerOf(trim(value));
  for (int i = 0; i < kTabCount; i++) {
    Tab t = tabAt(i);
    if (v == descriptorFor(t).persistedValue) return {t, true};
  }
  return {Tab::Favorites, false};
}

struct PlacesLayout {
  bool destinationsFullWidth = false;
  bool slimBrowserTopBar = false;
  bool expansionAnimated = false;
};

inline PlacesLayout layoutFor(Tab tab, bool reducedMotion) {
  PlacesLayout l;
  if (tab == Tab::Destinations) {
    l.destinationsFullWidth = true;
    l.slimBrowserTopBar = true;
    l.expansionAnimated = !reducedMotion;
  }
  return l;
}

/* D-C675-2 lenient quick-teleport parser.
 * Accepts an SLURL (secondlife://, sl://,
 * hop://host/, maps/slurl web forms,
 * app/teleport|worldmap) or a bare
 * Region[/x[/y[/z]]]. Missing OR unparsable
 * coords default per-axis to 128/128/25 and
 * are flagged; parsed coords round and clamp
 * to region bounds. Empty region is rejected
 * by name; extra path segments are malformed,
 * never silently dropped. */
struct Destination {
  std::string region;
  int x = kDefaultX;
  int y = kDefaultY;
  int z = kDefaultZ;
  bool operator==(const Destination& o) const {
    return region == o.region && x == o.x && y == o.y && z == o.z;
  }
  bool operator!=(const Destination& o) const { return !(*this == o); }
};

enum class ParseVerdict {
  Accepted,
  AcceptedWithDefaults,
  RejectedEmpty,
  RejectedEmptyRegion,
  RejectedMalformed
};

struct ParseResult {
  ParseVerdict verdict = ParseVerdict::RejectedMalformed;
  Destination destination;
  bool defaultedX = false;
  bool defaultedY = false;
  bool defaultedZ = false;
  bool fromSlurl = false;
  bool accepted() const {
    return verdict == ParseVerdict::Accepted ||
           verdict == ParseVerdict::AcceptedWithDefaults;
  }
};

inline std::string percentDecodeLenient(std::string_view in) {
  std::string out;
  auto hex = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  };
  for (std::size_t i = 0; i < in.size(); i++) {
    if (in[i] == '%' && i + 2 < in.size() && hex(in[i + 1]) >= 0 &&
        hex(in[i + 2]) >= 0) {
      out += (char)(hex(in[i + 1]) * 16 + hex(in[i + 2]));
      i += 2;
    } else {
      out += in[i];
    }
  }
  return out;
}

inline bool parseCoordLenient(const std::string& s, int fallback,
                              int hi, int& out) {
  std::string t = trim(s);
  if (t.empty()) { out = fallback; return false; }
  try {
    std::size_t used = 0;
    double d = std::stod(t, &used);
    if (used != t.size() || !std::isfinite(d)) {
      out = fallback;
      return false;
    }
    long v = std::lround(d);
    out = (int)std::clamp<long>(v, 0, hi);
    return true;
  } catch (...) {
    out = fallback;
    return false;
  }
}

inline ParseResult parseQuickTeleport(std::string_view input) {
  ParseResult r;
  std::string text = trim(input);
  if (text.empty()) {
    r.verdict = ParseVerdict::RejectedEmpty;
    return r;
  }
  std::string rest = text;
  std::string low = lowerOf(text);
  auto stripPrefix = [&](const char* prefix) {
    std::size_t n = std::string_view(prefix).size();
    if (low.rfind(prefix, 0) == 0) {
      rest = text.substr(n);
      low = lowerOf(rest);
      r.fromSlurl = true;
      return true;
    }
    return false;
  };
  if (!stripPrefix("secondlife://") && !stripPrefix("sl://")) {
    if (stripPrefix("hop://")) {
      std::size_t slash = rest.find('/');
      if (slash == std::string::npos) {
        r.verdict = ParseVerdict::RejectedEmptyRegion;
        return r;
      }
      rest = rest.substr(slash + 1);
      low = lowerOf(rest);
    } else {
      stripPrefix("https://maps.secondlife.com/secondlife/");
      stripPrefix("http://maps.secondlife.com/secondlife/");
      stripPrefix("https://slurl.com/secondlife/");
      stripPrefix("http://slurl.com/secondlife/");
      stripPrefix("https://www.slurl.com/secondlife/");
      stripPrefix("http://www.slurl.com/secondlife/");
    }
  }
  /* leading slashes only after a scheme — a bare
   * "/1/2" has an empty region, not region "1" */
  if (r.fromSlurl)
    while (!rest.empty() && rest.front() == '/') rest.erase(rest.begin());
  /* query/fragment never carry destination data */
  std::size_t cut = rest.find_first_of("?#");
  if (cut != std::string::npos) rest.erase(cut);
  std::vector<std::string> seg;
  for (std::size_t i = 0;;) {
    std::size_t j = rest.find('/', i);
    if (j == std::string::npos) { seg.push_back(rest.substr(i)); break; }
    seg.push_back(rest.substr(i, j - i));
    i = j + 1;
  }
  while (!seg.empty() && trim(seg.back()).empty()) seg.pop_back();
  if (seg.size() >= 2 && lowerOf(trim(seg[0])) == "app") {
    std::string action = lowerOf(trim(seg[1]));
    if (action != "teleport" && action != "worldmap") {
      r.verdict = ParseVerdict::RejectedMalformed;
      return r;
    }
    seg.erase(seg.begin(), seg.begin() + 2);
    r.fromSlurl = true;
  } else if (seg.size() >= 3 &&
             lowerOf(trim(seg[1])) == "secondlife") {
    /* grid-qualified host/secondlife/Region/... */
    seg.erase(seg.begin(), seg.begin() + 2);
    r.fromSlurl = true;
  }
  if (seg.empty() || trim(percentDecodeLenient(seg[0])).empty()) {
    r.verdict = ParseVerdict::RejectedEmptyRegion;
    return r;
  }
  if (seg.size() > 4) {
    r.verdict = ParseVerdict::RejectedMalformed;
    return r;
  }
  r.destination.region = trim(percentDecodeLenient(seg[0]));
  for (unsigned char c : r.destination.region) {
    if (c < 0x20 || c == 0x7f) {
      r.verdict = ParseVerdict::RejectedMalformed;
      return r;
    }
  }
  const int defaults[3] = {kDefaultX, kDefaultY, kDefaultZ};
  const int his[3] = {kMaxCoordXY, kMaxCoordXY, kMaxCoordZ};
  int* coords[3] = {&r.destination.x, &r.destination.y,
                    &r.destination.z};
  bool* defaulted[3] = {&r.defaultedX, &r.defaultedY, &r.defaultedZ};
  for (int i = 0; i < 3; i++) {
    if ((std::size_t)(i + 1) < seg.size()) {
      *defaulted[i] = !parseCoordLenient(
          percentDecodeLenient(seg[i + 1]), defaults[i], his[i],
          *coords[i]);
    } else {
      *coords[i] = defaults[i];
      *defaulted[i] = true;
    }
  }
  r.verdict = (r.defaultedX || r.defaultedY || r.defaultedZ)
                  ? ParseVerdict::AcceptedWithDefaults
                  : ParseVerdict::Accepted;
  return r;
}

/* D-C675-3 teleport history + RLVA gate.
 * Back/forward read the session history;
 * execution is gated exactly like a location
 * teleport: logged in, and RLVA must permit
 * teleporting. The index moves only when the
 * consumer confirms arrival — a refused or
 * failed teleport leaves history untouched.
 * Recording a new arrival truncates the
 * forward branch and suppresses a consecutive
 * duplicate of the current entry. */
struct TravelGate {
  bool loggedIn = false;
  bool rlvaEnabled = false;
  bool rlvaCanTeleport = false;
};

inline bool canExecuteLocationTeleport(const TravelGate& gate) {
  return gate.loggedIn && (!gate.rlvaEnabled || gate.rlvaCanTeleport);
}

class TeleportHistory {
 public:
  bool recordArrival(const Destination& dest) {
    if (trim(dest.region).empty()) return false;
    if (hasCurrent() && entries_[index_] == dest) return false;
    if (hasCurrent()) entries_.resize(index_ + 1);
    entries_.push_back(dest);
    while (entries_.size() > kHistoryCapacity)
      entries_.erase(entries_.begin());
    index_ = entries_.size() - 1;
    return true;
  }
  bool hasCurrent() const { return !entries_.empty(); }
  std::optional<Destination> current() const {
    if (!hasCurrent()) return std::nullopt;
    return entries_[index_];
  }
  bool canBack() const { return hasCurrent() && index_ > 0; }
  bool canForward() const {
    return hasCurrent() && index_ + 1 < entries_.size();
  }
  std::optional<Destination> backTarget() const {
    if (!canBack()) return std::nullopt;
    return entries_[index_ - 1];
  }
  std::optional<Destination> forwardTarget() const {
    if (!canForward()) return std::nullopt;
    return entries_[index_ + 1];
  }
  std::optional<Destination> commitBack() {
    if (!canBack()) return std::nullopt;
    return entries_[--index_];
  }
  std::optional<Destination> commitForward() {
    if (!canForward()) return std::nullopt;
    return entries_[++index_];
  }
  std::size_t size() const { return entries_.size(); }
  std::size_t position() const { return hasCurrent() ? index_ : 0; }
  void clear() { entries_.clear(); index_ = 0; }

 private:
  std::vector<Destination> entries_;
  std::size_t index_ = 0;
};

enum class TravelVerdict {
  Execute,
  RefusedParse,
  RefusedNotLoggedIn,
  RefusedRlva,
  RefusedNoTarget,
  RefusedTeardown
};

struct TravelPlan {
  TravelVerdict verdict = TravelVerdict::RefusedNoTarget;
  std::optional<Destination> destination;
};

inline TravelPlan planGate(const TravelGate& gate) {
  if (!gate.loggedIn) return {TravelVerdict::RefusedNotLoggedIn, {}};
  if (gate.rlvaEnabled && !gate.rlvaCanTeleport)
    return {TravelVerdict::RefusedRlva, {}};
  return {TravelVerdict::Execute, {}};
}

inline TravelPlan planHistoryMove(bool back,
                                  const TeleportHistory& history,
                                  const TravelGate& gate) {
  TravelPlan gated = planGate(gate);
  if (gated.verdict != TravelVerdict::Execute) return gated;
  auto target = back ? history.backTarget() : history.forwardTarget();
  if (!target) return {TravelVerdict::RefusedNoTarget, {}};
  return {TravelVerdict::Execute, target};
}

/* D-C675-4 consumer aggregate. One owner for
 * tab selection, quick-bar submission, and
 * back/forward. A submitted/pending travel
 * mutates history only on confirmArrival();
 * failArrival() drops the pending move with
 * history untouched. Teardown silences all
 * travel and drops any pending move. */
class PlacesTravel {
 public:
  Tab selectedTab() const { return tab_; }
  std::string persistedTabValue() const {
    return descriptorFor(tab_).persistedValue;
  }
  bool selectTab(Tab tab) {
    if (tornDown_ || !descriptorFor(tab).valid) return false;
    if (tab != tab_) { tab_ = tab; tabChanges_++; }
    return true;
  }
  bool restorePersistedTab(std::string_view value) {
    if (tornDown_) return false;
    RestoredTab restored = tabFromPersisted(value);
    tab_ = restored.tab;
    return restored.recognized;
  }
  PlacesLayout layout(bool reducedMotion) const {
    return layoutFor(tab_, reducedMotion);
  }

  struct SubmitResult {
    TravelVerdict verdict = TravelVerdict::RefusedParse;
    ParseResult parse;
  };

  SubmitResult submitQuickTeleport(std::string_view text,
                                   const TravelGate& gate) {
    SubmitResult out;
    if (tornDown_) {
      out.verdict = TravelVerdict::RefusedTeardown;
      return out;
    }
    out.parse = parseQuickTeleport(text);
    if (!out.parse.accepted()) {
      out.verdict = TravelVerdict::RefusedParse;
      refusals_++;
      return out;
    }
    TravelPlan gated = planGate(gate);
    if (gated.verdict != TravelVerdict::Execute) {
      out.verdict = gated.verdict;
      refusals_++;
      return out;
    }
    pending_ = Pending::NewDestination;
    pendingDest_ = out.parse.destination;
    out.verdict = TravelVerdict::Execute;
    executions_++;
    return out;
  }

  TravelPlan requestBack(const TravelGate& gate) {
    return requestMove(true, gate);
  }
  TravelPlan requestForward(const TravelGate& gate) {
    return requestMove(false, gate);
  }

  bool confirmArrival() {
    if (tornDown_ || pending_ == Pending::None) return false;
    bool ok = false;
    switch (pending_) {
      case Pending::NewDestination:
        ok = history_.recordArrival(pendingDest_);
        if (!ok) ok = history_.hasCurrent(); /* duplicate arrival */
        break;
      case Pending::Back:
        ok = history_.commitBack().has_value();
        break;
      case Pending::Forward:
        ok = history_.commitForward().has_value();
        break;
      case Pending::None:
        break;
    }
    pending_ = Pending::None;
    if (ok) arrivals_++;
    return ok;
  }

  void failArrival() { pending_ = Pending::None; }
  bool hasPending() const { return pending_ != Pending::None; }
  const TeleportHistory& history() const { return history_; }
  int executionCount() const { return executions_; }
  int refusalCount() const { return refusals_; }
  int arrivalCount() const { return arrivals_; }
  int tabChangeCount() const { return tabChanges_; }

  std::string statusLine() const {
    return std::string(kStatusTextKey) + ": tab=" +
           persistedTabValue() +
           " history=" + std::to_string(history_.size()) +
           " back=" + (history_.canBack() ? "yes" : "no") +
           " forward=" + (history_.canForward() ? "yes" : "no");
  }

  void teardown() {
    tornDown_ = true;
    pending_ = Pending::None;
  }
  bool tornDown() const { return tornDown_; }

 private:
  enum class Pending { None, NewDestination, Back, Forward };
  TravelPlan requestMove(bool back, const TravelGate& gate) {
    if (tornDown_) return {TravelVerdict::RefusedTeardown, {}};
    TravelPlan plan = planHistoryMove(back, history_, gate);
    if (plan.verdict == TravelVerdict::Execute) {
      pending_ = back ? Pending::Back : Pending::Forward;
      pendingDest_ = *plan.destination;
      executions_++;
    } else {
      refusals_++;
    }
    return plan;
  }
  Tab tab_ = Tab::Favorites;
  TeleportHistory history_;
  Pending pending_ = Pending::None;
  Destination pendingDest_;
  bool tornDown_ = false;
  int executions_ = 0;
  int refusals_ = 0;
  int arrivals_ = 0;
  int tabChanges_ = 0;
};

inline bool placesTravelOk675() {
  auto bare = parseQuickTeleport("Da Boom");
  auto full = parseQuickTeleport("secondlife://Da%20Boom/10/20/30");
  PlacesTravel travel;
  TravelGate gate{true, false, false};
  bool submitted =
      travel.submitQuickTeleport("Da Boom/1/2/3", gate).verdict ==
      TravelVerdict::Execute;
  bool arrived = travel.confirmArrival();
  return descriptorFor(Tab::Destinations).valid &&
         tabAt(3) == Tab::Destinations &&
         bare.accepted() && bare.destination.x == kDefaultX &&
         bare.destination.z == kDefaultZ && full.accepted() &&
         full.destination.region == "Da Boom" &&
         full.destination.z == 30 && submitted && arrived &&
         travel.history().size() == 1 &&
         !canExecuteLocationTeleport(TravelGate{true, true, false}) &&
         canExecuteLocationTeleport(TravelGate{true, true, true});
}

}  // namespace linkpoint::placestravel
