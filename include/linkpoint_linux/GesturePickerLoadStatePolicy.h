/* GesturePickerLoadStatePolicy.h -- mirror
 * cycle 741 (Linux). Origin: Android
 * f7871455 "Gesture picker: loading until
 * first filter lands" (in 28ecb508..
 * 0eeddf93, 2 commits/6 files; 0eeddf93
 * group-chat flush level-trigger, bug-
 * reporter deferred IO and Telecom mic
 * hold are queued / Android-specific, not
 * duplicated here). Apple 0e5d1b39..
 * 05f59f38 (UI-sound host entry +
 * RegionHandoff host wiring) rests on
 * Linux c735/c739/c740 policies; the Qt
 * mount stays U-66 pending.
 *
 * Android defect fixed: gesture step
 * candidates start empty and only fill
 * when the first off-main-thread filter
 * lands, but the picker showed its empty
 * state (with Reload) in that window,
 * telling residents their inventory was
 * empty before projection/filtering had
 * even run. The fix ORs
 * !hasFilteredCandidates into the picker
 * loading flag for both the animation
 * and the sound picker.
 *
 * Linux before: no gesture-picker load-
 * state policy existed (grep-verified);
 * a Qt gesture editor would have had no
 * contract separating "not filtered yet"
 * from "filtered, genuinely empty".
 *
 * Linux translation (Qt6 desktop, base
 * linuxX64/linuxArm64 C ABI, Filament/
 * Vulkan): a pure decision + per-kind
 * state policy the Qt gesture editor and
 * the base .so inventory feed consume.
 * Qt6/moc mount + base .so feed pending
 * U-66 -- contract only; no protocol
 * behaviour invented.
 *
 * D-C741-1 effective loading (loading =
 *          upstreamLoading OR the first
 *          filter for this picker kind
 *          has not landed yet; empty
 *          candidates before that first
 *          filter are LOADING, never the
 *          empty state and never a
 *          Reload offer),
 * D-C741-2 presentation truth table
 *          (candidates > 0 -> list, even
 *          while upstream reloads or an
 *          error banner stands; zero
 *          candidates + effective loading
 *          -> loading; zero + filtered +
 *          search query -> no-matches;
 *          zero + filtered + no query ->
 *          genuinely empty; Reload only
 *          on empty/no-matches without an
 *          error, or as the error
 *          banner's retry; negative
 *          candidate counts clamp to 0),
 * D-C741-3 per-kind generation lifecycle
 *          (animation and sound pickers
 *          track first-filter state
 *          SEPARATELY -- landing one
 *          kind's filter never marks the
 *          other filtered; a new request
 *          resets only its own kind and
 *          bumps its int64 generation,
 *          saturating to refusal, never
 *          wrapping; stale-generation
 *          filter/upstream reports are
 *          ignored whole and counted; a
 *          query change after the first
 *          filter does NOT re-enter the
 *          pre-filter loading state),
 * D-C741-4 consumer (Qt status objectName
 *          + localization KEY only, polite
 *          AT-SPI announce, no focus
 *          steal; counters requests/
 *          landed/stale; teardown clears
 *          state and counters and refuses
 *          further requests).
 * Defects not copied: Android's single
 * hasFilteredCandidates flag shared by
 * both pickers (switching kind inside one
 * step could flash the empty state before
 * the new kind's first filter); showing
 * Reload before the first filter lands;
 * a stale filter landing over a newer
 * request; wrapping generation counter.
 */
#pragma once
#include <cstdint>
#include <limits>
#include <string>

namespace linkpoint::gesturepicker {

inline constexpr int kCycle = 741;
inline constexpr int kDecisions = 4;
inline constexpr int kPickerKinds = 2;
inline constexpr const char* kStatusObjectName =
    "gesture_picker_status";
inline constexpr const char* kStatusKey =
    "shell.gesture.picker_status";
inline constexpr const char* kSummaryKey =
    "shell.gesture.picker_summary";
inline constexpr const char* kLoadingKey =
    "shell.gesture.picker_loading";
inline constexpr const char* kEmptyKey =
    "shell.gesture.picker_empty";
inline constexpr const char* kNoMatchesKey =
    "shell.gesture.picker_no_matches";

enum class Kind : int { Animation = 0, Sound = 1 };
enum class Phase : int {
  Loading = 0,
  Empty = 1,
  NoMatches = 2,
  List = 3,
};

/* D-C741-1/2 pure presentation decision. */
struct Snapshot {
  bool hasFiltered = false;
  bool upstreamLoading = false;
  bool hasError = false;
  int64_t candidateCount = 0;
  bool hasSearchQuery = false;
  bool reloadAvailable = false;
};

struct Presentation {
  Phase phase = Phase::Loading;
  bool effectiveLoading = true;
  bool showErrorBanner = false;
  bool showReload = false;
  const char* messageKey = kLoadingKey;
};

inline Presentation present(const Snapshot& s) {
  Presentation p;
  p.effectiveLoading =
      s.upstreamLoading || !s.hasFiltered;
  p.showErrorBanner = s.hasError;
  const int64_t count =
      s.candidateCount < 0 ? 0 : s.candidateCount;
  if (count > 0) {
    p.phase = Phase::List;
    p.messageKey = kSummaryKey;
    /* Reload only as the error banner retry. */
    p.showReload = s.reloadAvailable && s.hasError;
    return p;
  }
  if (p.effectiveLoading) {
    p.phase = Phase::Loading;
    p.messageKey = kLoadingKey;
    /* No empty-state Reload pre-filter; the
     * error banner retry may still stand. */
    p.showReload = s.reloadAvailable && s.hasError;
    return p;
  }
  p.phase = s.hasSearchQuery ? Phase::NoMatches
                             : Phase::Empty;
  p.messageKey =
      s.hasSearchQuery ? kNoMatchesKey : kEmptyKey;
  p.showReload = s.reloadAvailable && !s.hasError;
  return p;
}

/* D-C741-3 per-kind generation lifecycle. */
class Policy {
 public:
  /* Starts a request for one kind; returns
   * its generation, or -1 when torn down or
   * the generation would saturate. Resets
   * only that kind's first-filter state. */
  int64_t beginRequest(Kind kind) {
    if (tornDown_) return -1;
    Slot& slot = slotFor(kind);
    if (slot.generation ==
        std::numeric_limits<int64_t>::max())
      return -1;
    slot.generation += 1;
    slot.hasFiltered = false;
    slot.upstreamLoading = false;
    slot.hasError = false;
    slot.candidateCount = 0;
    slot.hasSearchQuery = false;
    slot.reloadAvailable = false;
    requests_ += 1;
    return slot.generation;
  }

  /* Upstream (folder load) report for the
   * current generation; stale is ignored. */
  bool noteUpstream(Kind kind, int64_t generation,
                    bool loading, bool hasError,
                    bool reloadAvailable) {
    if (tornDown_) return false;
    Slot& slot = slotFor(kind);
    if (generation != slot.generation ||
        generation <= 0) {
      stale_ += 1;
      return false;
    }
    slot.upstreamLoading = loading;
    slot.hasError = hasError;
    slot.reloadAvailable = reloadAvailable;
    return true;
  }

  /* A filter result lands. The first one
   * for the current generation ends the
   * pre-filter loading state for this kind
   * only; later query filters just update
   * the candidate snapshot. */
  bool noteFilterLanded(Kind kind,
                        int64_t generation,
                        int64_t candidateCount,
                        bool hasSearchQuery) {
    if (tornDown_) return false;
    Slot& slot = slotFor(kind);
    if (generation != slot.generation ||
        generation <= 0) {
      stale_ += 1;
      return false;
    }
    slot.hasFiltered = true;
    slot.candidateCount =
        candidateCount < 0 ? 0 : candidateCount;
    slot.hasSearchQuery = hasSearchQuery;
    landed_ += 1;
    return true;
  }

  Presentation presentation(Kind kind) const {
    const Slot& slot = slotFor(kind);
    Snapshot s;
    s.hasFiltered = slot.hasFiltered;
    s.upstreamLoading = slot.upstreamLoading;
    s.hasError = slot.hasError;
    s.candidateCount = slot.candidateCount;
    s.hasSearchQuery = slot.hasSearchQuery;
    s.reloadAvailable = slot.reloadAvailable;
    return present(s);
  }

  bool hasFiltered(Kind kind) const {
    return slotFor(kind).hasFiltered;
  }
  int64_t generation(Kind kind) const {
    return slotFor(kind).generation;
  }
  int64_t requests() const { return requests_; }
  int64_t landed() const { return landed_; }
  int64_t stale() const { return stale_; }
  bool tornDown() const { return tornDown_; }

  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey);
  }

  /* D-C741-4 teardown. */
  void teardown() {
    tornDown_ = true;
    slots_[0] = Slot{};
    slots_[1] = Slot{};
    requests_ = 0;
    landed_ = 0;
    stale_ = 0;
  }

 private:
  struct Slot {
    int64_t generation = 0;
    bool hasFiltered = false;
    bool upstreamLoading = false;
    bool hasError = false;
    int64_t candidateCount = 0;
    bool hasSearchQuery = false;
    bool reloadAvailable = false;
  };
  Slot& slotFor(Kind kind) {
    return slots_[kind == Kind::Sound ? 1 : 0];
  }
  const Slot& slotFor(Kind kind) const {
    return slots_[kind == Kind::Sound ? 1 : 0];
  }
  Slot slots_[2];
  int64_t requests_ = 0;
  int64_t landed_ = 0;
  int64_t stale_ = 0;
  bool tornDown_ = false;
};

inline bool gesturePickerOk741() {
  Policy p;
  const int64_t ga = p.beginRequest(Kind::Animation);
  if (ga != 1) return false;
  /* Pre-filter: loading, no reload offer. */
  Presentation pre = p.presentation(Kind::Animation);
  if (pre.phase != Phase::Loading || pre.showReload)
    return false;
  if (!p.noteFilterLanded(Kind::Animation, ga, 0,
                          false))
    return false;
  if (p.presentation(Kind::Animation).phase !=
      Phase::Empty)
    return false;
  /* Sound kind is untouched by animation. */
  const int64_t gs = p.beginRequest(Kind::Sound);
  if (p.presentation(Kind::Sound).phase !=
      Phase::Loading)
    return false;
  if (p.noteFilterLanded(Kind::Sound, gs - 1, 5,
                         false))
    return false; /* stale */
  if (!p.noteFilterLanded(Kind::Sound, gs, 5, false))
    return false;
  return p.presentation(Kind::Sound).phase ==
         Phase::List;
}

}  // namespace linkpoint::gesturepicker
