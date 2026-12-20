/* BomPickerGenerationPolicy - c821.
 * Origin: queued Android b6db794e
 * "fix(core,ui): skirt bake drain, mic
 * progress deadlock, BoM picker races,
 * timeout plurals" (WardrobeLayerPicker
 * Sheet facet only; mic facet was Linux
 * c820, skirt drain still queued, timeout
 * plurals already Linux c817). Newest
 * Apple aaed2adf..8bc0c57e is visionOS
 * vtool platform names (xros/xrsimulator)
 * only -- no Linux facet, not mirrored.
 * Android: the wardrobe/BoM layer picker
 * re-filters candidates off the main
 * thread whenever inventory, worn or
 * attached ids, slot, category, query or
 * locale changes. Previously a restart
 * cancelled the in-flight filter and an
 * older result could publish after a
 * newer effect started. Now the effect
 * claims a generation up front
 * (incrementAndGet, before the query
 * debounce), runs the filter to
 * completion NonCancellable even if a
 * fresh emission restarts the effect
 * (cancel-and-requeue on every emission
 * can starve the first result under a
 * busy inventory crawl), and publishes
 * candidates + hasLoadedCandidates only
 * if its generation is still current.
 * Linux gap grep-verified: no
 * WardrobeLayerPicker/filterGeneration/
 * collectWardrobeCandidates/
 * bom_wardrobe_picker contract in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, resizable
 * multi-window, Filament Vulkan over
 * base linuxX64/linuxArm64 C ABI; the
 * candidate filter runs on a worker
 * (QThreadPool) and delivers queued to
 * the GUI thread; a restart never
 * cancels a running filter, it only
 * supersedes its generation. No Android/
 * Compose parameter is copied.
 *
 * D-C821-1 claim up front: every filter
 *   request (inventory/worn/attached/
 *   slot/category/query/locale change)
 *   claims the next monotonic generation
 *   BEFORE any debounce wait, so an older
 *   in-flight filter can never publish
 *   after a newer request has started,
 *   even while the newer one still waits
 *   out its query-coalescing debounce.
 *   Generations are never reused; at the
 *   int64 ceiling a new request is
 *   refused rather than wrapping onto a
 *   live generation.
 * D-C821-2 run to completion: once the
 *   debounce elapses the filter itself
 *   is non-cancellable -- a fresh
 *   emission during the run supersedes
 *   the generation but does not cancel,
 *   restart or re-queue the running
 *   filter, so a busy inventory crawl
 *   cannot starve the first result
 *   indefinitely. Cancellation is only
 *   possible during the debounce wait,
 *   before the filter starts.
 * D-C821-3 publish guard: a finished
 *   filter publishes its candidate list
 *   and flips hasLoaded true together,
 *   atomically, only if its generation
 *   is still the current one at delivery
 *   on the GUI thread. A superseded
 *   result is dropped whole: it neither
 *   overwrites candidates nor flips
 *   hasLoaded, and the last published
 *   list stays visible meanwhile.
 * D-C821-4 consumer: stable unlocalized
 *   objectNames (bom_open_wardrobe_
 *   button, bom_wardrobe_picker_dialog,
 *   bom_wardrobe_candidate_list); the
 *   picker opens only when the open
 *   button is enabled at click delivery
 *   (never on a still-disabled button
 *   during an outfit mutation); a result
 *   for an unknown/never-claimed
 *   generation is invalid; counters
 *   begun/published/droppedStale/
 *   debounceCancelled/invalid/opened/
 *   openRefused; teardown invalidates
 *   the current generation, clears
 *   candidates/hasLoaded/counters and
 *   refuses further begins, publishes
 *   and opens.
 * Defects not copied: cancel-and-requeue
 * on every emission (starvation), older
 * result publishing over a newer one,
 * generation claimed after the debounce,
 * stale result flipping hasLoaded,
 * candidates cleared while refiltering,
 * opening from a disabled button,
 * generation wrap/reuse, localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::bompickergen {

inline constexpr int kCycle = 821;
inline constexpr int kDecisions = 4;
inline constexpr int kInputCount = 7;
inline constexpr const char* kStatusObjectName =
    "bom_wardrobe_picker_status";
inline constexpr const char* kStatusKey =
    "shell.bom_picker.generation_status";
inline constexpr const char* kOpenButtonName =
    "bom_open_wardrobe_button";
inline constexpr const char* kDialogName =
    "bom_wardrobe_picker_dialog";
inline constexpr const char* kCandidateListName =
    "bom_wardrobe_candidate_list";

struct Begin {
  int64_t generation = 0;
  bool claimed = false;
  bool debouncePending = false;
  bool filterCancellable = false;
};

struct Publish {
  int64_t generation = 0;
  bool published = false;
  bool droppedStale = false;
  bool invalid = false;
  bool hasLoaded = false;
  std::size_t candidateCount = 0;
};

class Policy {
 public:
  // GUI-thread side, on any input change:
  // claim the next generation up front,
  // before the debounce wait (D-C821-1).
  Begin begin(int64_t debounceMs) {
    Begin out;
    if (tornDown_) return out;
    if (generation_ ==
        std::numeric_limits<int64_t>::max()) {
      ++invalid_;
      return out;
    }
    generation_ = generation_ + 1;
    out.generation = generation_;
    out.claimed = true;
    out.debouncePending = debounceMs > 0;
    // Only the debounce wait is cancellable;
    // the filter, once started, is not.
    out.filterCancellable = false;
    ++begun_;
    return out;
  }

  // Debounce elapsed: the filter for this
  // generation may start and then runs to
  // completion even if superseded. A
  // generation superseded during its
  // debounce never starts a filter.
  bool startFilter(int64_t generation) {
    if (tornDown_ || generation <= 0 ||
        generation > generation_) {
      ++invalid_;
      return false;
    }
    if (generation != generation_) {
      ++debounceCancelled_;
      return false;
    }
    return true;
  }

  // Worker result delivered queued to the
  // GUI thread: publish candidates and
  // hasLoaded together only if still
  // current (D-C821-3).
  Publish publish(
      int64_t generation,
      std::vector<std::string> candidates) {
    Publish out;
    out.generation = generation;
    out.hasLoaded = hasLoaded_;
    out.candidateCount = candidates_.size();
    if (tornDown_) return out;
    if (generation <= 0 ||
        generation > generation_) {
      out.invalid = true;
      ++invalid_;
      return out;
    }
    if (generation != generation_) {
      out.droppedStale = true;
      ++droppedStale_;
      return out;
    }
    candidates_ = std::move(candidates);
    hasLoaded_ = true;
    out.published = true;
    out.hasLoaded = true;
    out.candidateCount = candidates_.size();
    ++published_;
    return out;
  }

  // The picker opens only from an enabled
  // button at click delivery (D-C821-4).
  bool tryOpen(bool buttonEnabled) {
    if (tornDown_ || !buttonEnabled) {
      if (!tornDown_) ++openRefused_;
      return false;
    }
    ++opened_;
    return true;
  }

  int64_t generation() const {
    return generation_;
  }
  bool hasLoaded() const { return hasLoaded_; }
  const std::vector<std::string>& candidates()
      const {
    return candidates_;
  }
  int64_t begunCount() const { return begun_; }
  int64_t publishedCount() const {
    return published_;
  }
  int64_t droppedStaleCount() const {
    return droppedStale_;
  }
  int64_t debounceCancelledCount() const {
    return debounceCancelled_;
  }
  int64_t invalidCount() const { return invalid_; }
  int64_t openedCount() const { return opened_; }
  int64_t openRefusedCount() const {
    return openRefused_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    // Invalidate any in-flight generation so
    // a late worker result can never publish.
    if (generation_ <
        std::numeric_limits<int64_t>::max()) {
      generation_ = generation_ + 1;
    }
    candidates_.clear();
    hasLoaded_ = false;
    begun_ = published_ = droppedStale_ =
        debounceCancelled_ = invalid_ =
            opened_ = openRefused_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t generation_ = 0;
  bool hasLoaded_ = false;
  std::vector<std::string> candidates_;
  int64_t begun_ = 0, published_ = 0;
  int64_t droppedStale_ = 0;
  int64_t debounceCancelled_ = 0;
  int64_t invalid_ = 0;
  int64_t opened_ = 0, openRefused_ = 0;
};

inline bool bomPickerGenOk821() {
  Policy p;
  // First request claims generation 1 up
  // front, before its debounce.
  auto a = p.begin(150);
  bool claimOk = a.claimed &&
                 a.generation == 1 &&
                 a.debouncePending &&
                 !a.filterCancellable &&
                 !p.hasLoaded();
  // A fresh emission during the debounce
  // claims generation 2; generation 1's
  // filter then never starts.
  auto b = p.begin(0);
  bool debounceOk = b.claimed &&
                    b.generation == 2 &&
                    !p.startFilter(a.generation) &&
                    p.debounceCancelledCount() == 1 &&
                    p.startFilter(b.generation);
  // Generation 2 publishes candidates and
  // hasLoaded together.
  auto pub = p.publish(b.generation,
                       {"jacket", "skirt"});
  bool publishOk = pub.published &&
                   pub.hasLoaded &&
                   pub.candidateCount == 2 &&
                   p.hasLoaded() &&
                   p.candidates().size() == 2 &&
                   p.candidates()[0] == "jacket";
  // A newer request supersedes a running
  // filter without cancelling it; the old
  // result is dropped whole and the last
  // published list stays visible.
  auto c = p.begin(0);
  auto d = p.begin(0);
  bool runOk = p.startFilter(d.generation);
  auto stale = p.publish(c.generation,
                         {"stale-only"});
  bool staleOk = stale.droppedStale &&
                 !stale.published &&
                 p.candidates().size() == 2 &&
                 p.candidates()[0] == "jacket" &&
                 p.hasLoaded() &&
                 p.droppedStaleCount() == 1;
  auto fresh = p.publish(d.generation, {});
  bool freshOk = fresh.published &&
                 fresh.candidateCount == 0 &&
                 p.candidates().empty() &&
                 p.hasLoaded();
  // Unknown generations are invalid; the
  // picker refuses a disabled button.
  auto unk = p.publish(999, {"x"});
  bool openOk = !p.tryOpen(false) &&
                p.tryOpen(true) &&
                p.openRefusedCount() == 1 &&
                p.openedCount() == 1;
  int64_t begun = p.begunCount();
  int64_t published = p.publishedCount();
  p.teardown();
  auto afterBegin = p.begin(0);
  auto afterPub = p.publish(d.generation,
                            {"late"});
  return kCycle == 821 && kDecisions == 4 &&
         kInputCount == 7 && claimOk &&
         debounceOk && publishOk && runOk &&
         staleOk && freshOk && unk.invalid &&
         openOk && begun == 4 &&
         published == 2 &&
         std::strcmp(kOpenButtonName,
                     "bom_open_wardrobe_"
                     "button") == 0 &&
         std::strcmp(kDialogName,
                     "bom_wardrobe_picker_"
                     "dialog") == 0 &&
         p.begunCount() == 0 &&
         p.candidates().empty() &&
         !p.hasLoaded() && !afterBegin.claimed &&
         !afterPub.published && !p.tryOpen(true);
}

}  // namespace linkpoint::bompickergen
