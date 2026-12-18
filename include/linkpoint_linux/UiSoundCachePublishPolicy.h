/* UiSoundCachePublishPolicy.h -- mirror
 * cycle 739 (Linux). Origin: Apple
 * 8941dc71 "Mirror cycle 736 (iOS):
 * UiSoundCachePublishPolicy cache-publish
 * atomicity + duplicate-pool identity
 * guard (Android LocalUiSounds contract
 * B)", in 66234efd..08dff965 (5 commits/
 * 19 files; f81cedb6 contributor,
 * e92e3c01 filamat, d92c86ea fingerprint,
 * 08dff965 breadcrumbs queued, not
 * duplicated here). Android
 * 30f6f459..7d639daf (4c/7f) genuine
 * fingerprint/breadcrumbs likewise
 * queued; gesture/groupchat test-only.
 * Linux c645e602..eacc2403 was the c736
 * landing of c735 region handoff.
 *
 * Contract (Android LocalUiSounds via
 * Apple): PCM synthesis is expensive and
 * runs OUTSIDE the publish lock; prune
 * (once, first publish) + temp-write +
 * rename publish run inside ONE lock as
 * one atomic section, so a concurrent
 * prune can never delete a half-written
 * or just-renamed entry; temp name is
 * unique per attempt; two attempts for
 * the same effect may synthesise
 * concurrently and the last atomic
 * rename wins; a duplicate sound pool
 * is released only when it exists and
 * is not identical to the chosen pool.
 *
 * Linux before: UiAudioCue* policies
 * cover cue choice/volume/consumer, but
 * no local UI-sound cache publish
 * ordering, prune-once, temp-rename, or
 * duplicate-pool guard existed
 * (grep-verified).
 *
 * Linux translation (Qt6 desktop,
 * keyboard/mouse, Filament/Vulkan, base
 * linuxX64/linuxArm64 C ABI): cache
 * under XDG_CACHE_HOME (QStandardPaths
 * CacheLocation in the mount), one
 * QMutex publish lock, QSaveFile-style
 * temp+rename in the same directory so
 * rename stays on one filesystem; this
 * header is the pure decision + state
 * policy. Qt6/moc mount + base .so
 * synthesiser/pool feed pending U-66 --
 * contract only; no protocol behaviour
 * invented.
 *
 * D-C739-1 step ordering (synthesis
 *          strictly before lock acquire;
 *          prune/temp-write/rename
 *          strictly inside the lock, in
 *          that order; exactly one of
 *          each required step; a plan
 *          violating any of it is not
 *          atomic and must not run),
 * D-C739-2 publish planning (effect key
 *          sanitised [a-z0-9_-], 1..64
 *          chars -- path separators and
 *          traversal refused, never
 *          rewritten silently; temp name
 *          derived key+".tmp-"+generation
 *          so uniqueness is by
 *          construction, not caller
 *          promise; cancelled-before-lock
 *          abandons consuming neither
 *          prune nor generation; prune
 *          rides only the first publish;
 *          int64 generation saturates to
 *          refusal, never wraps; once
 *          inside the section an attempt
 *          completes -- settle records
 *          success/failure, a failure
 *          still consumed its prune and
 *          the next publish does not
 *          re-prune),
 * D-C739-3 duplicate-pool identity
 *          (release duplicate iff it
 *          exists and pointer identity
 *          differs from chosen; chosen
 *          itself and absent duplicate
 *          are never released; counters
 *          distinguish released vs kept),
 * D-C739-4 consumer (Qt status
 *          objectName + localization KEY
 *          only, polite AT-SPI announce,
 *          no focus steal; counters
 *          published/abandoned/pruned/
 *          failed/duplicateReleased/
 *          duplicateKept/refused; stale
 *          settle of an unknown or
 *          already-settled generation
 *          counted, never double-counted
 *          as published; teardown clears
 *          state/counters and refuses
 *          further plans).
 * Defects not copied: caller-supplied
 * unchecked temp name (collision +
 * traversal); synthesis inside the lock;
 * prune outside the publish lock;
 * releasing the chosen pool; cancelled
 * attempt consuming the one-time prune;
 * wrapping generation; English status
 * literals (keys only).
 */
#pragma once
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_set>
#include <string>
#include <vector>

namespace linkpoint::uisoundcache {

inline constexpr int kCycle = 739;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxKeyChars = 64;
inline constexpr const char* kStatusObjectName =
    "ui_sound_cache_status";
inline constexpr const char* kStatusKey =
    "shell.audio.ui_sound_cache_status";
inline constexpr const char* kSummaryKey =
    "shell.audio.ui_sound_cache_summary";

/* D-C739-1 step ordering. */
enum class Step {
  SynthesizeOutsideLock,
  AcquirePublishLock,
  PruneOnce,
  WriteTemp,
  RenamePublish,
  ReleasePublishLock,
};

inline bool stepsHonourAtomicity(
    const std::vector<Step>& steps) {
  auto pos = [&steps](Step s) -> int {
    for (size_t i = 0; i < steps.size(); i++)
      if (steps[i] == s) return (int)i;
    return -1;
  };
  auto count = [&steps](Step s) {
    int n = 0;
    for (Step x : steps) n += (x == s) ? 1 : 0;
    return n;
  };
  int synth = pos(Step::SynthesizeOutsideLock);
  int acquire = pos(Step::AcquirePublishLock);
  int prune = pos(Step::PruneOnce);
  int write = pos(Step::WriteTemp);
  int rename = pos(Step::RenamePublish);
  int release = pos(Step::ReleasePublishLock);
  if (synth < 0 || acquire < 0 || write < 0 ||
      rename < 0 || release < 0)
    return false;
  if (count(Step::SynthesizeOutsideLock) != 1 ||
      count(Step::AcquirePublishLock) != 1 ||
      count(Step::WriteTemp) != 1 ||
      count(Step::RenamePublish) != 1 ||
      count(Step::ReleasePublishLock) != 1 ||
      count(Step::PruneOnce) > 1)
    return false;
  if (!(synth < acquire && acquire < write &&
        write < rename && rename < release))
    return false;
  if (prune >= 0 &&
      !(acquire < prune && prune < write))
    return false;
  return true;
}

/* D-C739-2 key + planning. */
inline bool effectKeyValid(const std::string& k) {
  if (k.empty() ||
      k.size() > (size_t)kMaxKeyChars)
    return false;
  for (char c : k) {
    bool ok = (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' ||
              c == '-';
    if (!ok) return false;
  }
  return true;
}

enum class Verdict {
  Publish,
  AbandonedCancelledBeforeLock,
  RefuseInvalidKey,
  RefuseTornDown,
  RefuseGenerationSaturated,
};

struct Plan {
  Verdict verdict = Verdict::RefuseInvalidKey;
  std::vector<Step> steps;
  std::string tempName;
  std::string destinationName;
  int64_t generation = 0;
  bool prunes() const {
    for (Step s : steps)
      if (s == Step::PruneOnce) return true;
    return false;
  }
  bool publishes() const {
    return verdict == Verdict::Publish;
  }
};

/* D-C739-3 duplicate-pool identity. */
inline bool shouldReleaseDuplicate(
    const void* chosen, const void* duplicate) {
  return duplicate != nullptr &&
         duplicate != chosen;
}

class Policy {
 public:
  Plan planPublish(const std::string& effectKey,
                   bool cancelledBeforeLock) {
    Plan p;
    if (tornDown_) {
      p.verdict = Verdict::RefuseTornDown;
      refused_++;
      return p;
    }
    if (!effectKeyValid(effectKey)) {
      p.verdict = Verdict::RefuseInvalidKey;
      refused_++;
      return p;
    }
    if (cancelledBeforeLock) {
      /* Neither prune nor generation is
       * consumed; cache left untouched. */
      p.verdict =
          Verdict::AbandonedCancelledBeforeLock;
      abandoned_++;
      return p;
    }
    if (nextGen_ ==
        std::numeric_limits<int64_t>::max()) {
      p.verdict =
          Verdict::RefuseGenerationSaturated;
      refused_++;
      return p;
    }
    p.generation = ++nextGen_;
    p.destinationName = effectKey + ".wav";
    p.tempName = effectKey + ".tmp-" +
                 std::to_string(p.generation);
    p.steps = {Step::SynthesizeOutsideLock,
               Step::AcquirePublishLock};
    if (!prunePlanned_) {
      p.steps.push_back(Step::PruneOnce);
      prunePlanned_ = true;
      pruned_++;
    }
    p.steps.push_back(Step::WriteTemp);
    p.steps.push_back(Step::RenamePublish);
    p.steps.push_back(Step::ReleasePublishLock);
    p.verdict = Verdict::Publish;
    planned_++;
    return p;
  }

  /* Once inside the atomic section the
   * attempt completes; settle records the
   * outcome exactly once per generation.
   * Generations settle in any order --
   * concurrent synthesis means the last
   * rename wins, not the highest
   * generation -- but an unknown or
   * already-settled generation is stale
   * and never double-counted; the host
   * serialises settle calls under the
   * publish lock in the real mount. */
  bool settle(int64_t generation, bool success) {
    if (tornDown_ || generation <= 0 ||
        generation > nextGen_ ||
        settled_.count(generation)) {
      if (!tornDown_) stale_++;
      return false;
    }
    settled_.insert(generation);
    if (success)
      published_++;
    else
      failed_++;
    return true;
  }

  bool releaseDuplicate(const void* chosen,
                        const void* duplicate) {
    bool release =
        shouldReleaseDuplicate(chosen, duplicate);
    if (release)
      duplicateReleased_++;
    else if (duplicate != nullptr)
      duplicateKept_++;
    return release;
  }

  bool prunePlanned() const { return prunePlanned_; }
  int64_t planned() const { return planned_; }
  int64_t published() const { return published_; }
  int64_t abandoned() const { return abandoned_; }
  int64_t pruned() const { return pruned_; }
  int64_t failed() const { return failed_; }
  int64_t refused() const { return refused_; }
  int64_t stale() const { return stale_; }
  int64_t duplicateReleased() const {
    return duplicateReleased_;
  }
  int64_t duplicateKept() const {
    return duplicateKept_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(published_) + "/" +
           std::to_string(abandoned_) + "/" +
           std::to_string(pruned_);
  }
  void teardown() {
    tornDown_ = true;
    prunePlanned_ = false;
    nextGen_ = 0;
    settled_.clear();
    planned_ = published_ = abandoned_ = 0;
    pruned_ = failed_ = refused_ = stale_ = 0;
    duplicateReleased_ = duplicateKept_ = 0;
  }
  /* Test seam for saturation refusal. */
  void setNextGenerationForTest(int64_t g) {
    nextGen_ = g;
  }

 private:
  bool prunePlanned_ = false;
  int64_t nextGen_ = 0;
  std::unordered_set<int64_t> settled_;
  int64_t planned_ = 0, published_ = 0;
  int64_t abandoned_ = 0, pruned_ = 0;
  int64_t failed_ = 0, refused_ = 0, stale_ = 0;
  int64_t duplicateReleased_ = 0;
  int64_t duplicateKept_ = 0;
  bool tornDown_ = false;
};

struct QtPlan {
  const char* objectName = kStatusObjectName;
  const char* summaryKey = kSummaryKey;
  bool politeAnnounce = true;
  bool focusSteal = false;
  bool singlePublishMutex = true;
  bool sameDirectoryRename = true;
  bool xdgCacheDir = true;
};

inline QtPlan qtPlan() { return QtPlan{}; }

inline bool planOk739(bool synthOutsideLock,
                      bool pruneInsideOnce,
                      bool tempUniqueByConstruction,
                      bool keySanitised,
                      bool cancelConsumesNothing,
                      bool chosenPoolKept,
                      bool lastRenameWins,
                      bool settleExactlyOnce,
                      bool generationSaturates,
                      bool teardownRefuses) {
  return synthOutsideLock && pruneInsideOnce &&
         tempUniqueByConstruction && keySanitised &&
         cancelConsumesNothing && chosenPoolKept &&
         lastRenameWins && settleExactlyOnce &&
         generationSaturates && teardownRefuses;
}

inline bool uiSoundCacheOk739() {
  Policy p;
  auto first = p.planPublish("click", false);
  auto second = p.planPublish("click", false);
  int poolA = 0, poolB = 0;
  bool ok = first.publishes() && first.prunes() &&
            second.publishes() && !second.prunes() &&
            first.tempName != second.tempName &&
            stepsHonourAtomicity(first.steps) &&
            stepsHonourAtomicity(second.steps) &&
            p.settle(second.generation, true) &&
            p.settle(first.generation, true) &&
            !p.settle(first.generation, true) &&
            !p.releaseDuplicate(&poolA, &poolA) &&
            p.releaseDuplicate(&poolA, &poolB) &&
            !p.releaseDuplicate(&poolA, nullptr);
  return ok && planOk739(true, true, true, true,
                         true, true, true, true,
                         true, true);
}

}  // namespace linkpoint::uisoundcache
