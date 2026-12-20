/* MicProgressPostPolicy - c820.
 * Origin: queued Android b6db794e
 * "fix(core,ui): skirt bake drain, mic
 * progress deadlock, BoM picker races,
 * timeout plurals" (MicSoundRecorderDialog
 * facet only; skirt/BoM facets queued,
 * timeout plurals already Linux c817).
 * Newest Android c21e085e..31194639 and
 * Apple 88658392..3cbaabb1 are login
 * timeout quantity/plural call-site fixes,
 * already c817, duplicate. Android: mic
 * capture progress (injected captureRunner
 * and default capture onProgress) and
 * playback progress previously suspended
 * the capture/playback loop on
 * Dispatchers.Main (withContext), so a
 * stalled UI wedged recording past a
 * focus-loss stop. Now each progress
 * callback posts via the main executor
 * (execute, never suspends/blocks the
 * loop) and the posted body re-checks
 * recordingFlag/playingFlag at delivery
 * time, dropping stale progress after a
 * stop. Linux gap grep-verified: no
 * MicSound/MicRecorder/mic-progress
 * contract in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; capture thread
 * (PipeWire/Pulse) posts to the GUI
 * thread with a queued connection, never
 * BlockingQueuedConnection and never a
 * direct widget call off-thread. No
 * Android/Compose parameter is copied.
 *
 * D-C820-1 paths: three progress paths
 *   share one rule -- capture-runner and
 *   default-capture carry (level,
 *   elapsedSec, remainingSec), playback
 *   carries progress alone; no path may
 *   block/suspend its loop waiting for
 *   the UI thread, whatever the UI state.
 * D-C820-2 post: posting only enqueues
 *   (in order) and returns immediately;
 *   it neither applies state on the
 *   capture thread nor waits for
 *   delivery. A stalled GUI thread can
 *   delay display, never recording.
 * D-C820-3 stale guard: the active flag
 *   is re-checked at delivery on the GUI
 *   thread, not at post time; progress
 *   delivered after stop/focus-loss is
 *   dropped and never overwrites the
 *   last applied state. Capture and
 *   playback flags are independent.
 * D-C820-4 consumer: stable unlocalized
 *   objectNames (mic_recorder_dialog,
 *   mic_level_meter, mic_playback_
 *   progress); non-finite level/progress
 *   or negative elapsed/remaining is
 *   invalid and never enqueued; counters
 *   posted/applied/droppedStale/invalid/
 *   unknown; teardown clears queue,
 *   state and counters and refuses.
 * Defects not copied: suspending the
 * capture loop on the UI thread,
 * BlockingQueuedConnection, direct
 * off-thread widget writes, flag checked
 * only at post time, stale progress
 * applied after stop, capture/playback
 * flag conflation, localized objectNames.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace linkpoint::micprogress {

inline constexpr int kCycle = 820;
inline constexpr int kDecisions = 4;
inline constexpr int kPathCount = 3;
inline constexpr const char* kStatusObjectName =
    "mic_progress_post_status";
inline constexpr const char* kStatusKey =
    "shell.mic_progress.post_status";
inline constexpr const char* kUnknownKey =
    "mic_progress_post_unknown_path";

enum class Path {
  CaptureRunner,
  CaptureDefault,
  Playback,
  Unknown,
};

inline const char* objectNameFor(Path p) {
  switch (p) {
    case Path::CaptureRunner:
    case Path::CaptureDefault:
      return "mic_level_meter";
    case Path::Playback:
      return "mic_playback_progress";
    default: return kStatusObjectName;
  }
}
inline bool isCapture(Path p) {
  return p == Path::CaptureRunner ||
         p == Path::CaptureDefault;
}

struct Update {
  Path path = Path::Unknown;
  double level = 0.0;
  double elapsedSec = 0.0;
  double remainingSec = 0.0;
  double progress = 0.0;
  bool valid = false;
  bool posted = false;
  bool applied = false;
  bool droppedStale = false;
  bool blocksLoop = false;
  const char* objectName = kStatusObjectName;
};

class Policy {
 public:
  void setRecording(bool active) {
    if (!tornDown_) recording_ = active;
  }
  void setPlaying(bool active) {
    if (!tornDown_) playing_ = active;
  }
  bool recording() const { return recording_; }
  bool playing() const { return playing_; }

  // Capture/playback-thread side: enqueue
  // only, return immediately, never block.
  Update post(Path path, double level,
              double elapsedSec,
              double remainingSec,
              double progress) {
    Update out;
    out.path = path;
    out.level = level;
    out.elapsedSec = elapsedSec;
    out.remainingSec = remainingSec;
    out.progress = progress;
    out.objectName = objectNameFor(path);
    if (tornDown_) return out;
    if (path == Path::Unknown) {
      ++unknown_;
      return out;
    }
    bool valuesOk =
        isCapture(path)
            ? (std::isfinite(level) &&
               std::isfinite(elapsedSec) &&
               std::isfinite(remainingSec) &&
               elapsedSec >= 0.0 &&
               remainingSec >= 0.0)
            : std::isfinite(progress);
    if (!valuesOk) {
      ++invalid_;
      return out;
    }
    out.valid = true;
    out.posted = true;
    queue_.push_back(out);
    ++posted_;
    return out;
  }

  // GUI-thread side: deliver queued posts
  // in order, re-checking the active flag
  // at delivery time (Android verbatim).
  int deliverAll() {
    if (tornDown_) return 0;
    int appliedNow = 0;
    for (auto& u : queue_) {
      bool active = isCapture(u.path)
                        ? recording_
                        : playing_;
      if (!active) {
        u.droppedStale = true;
        ++droppedStale_;
        continue;
      }
      u.applied = true;
      ++applied_;
      ++appliedNow;
      if (isCapture(u.path)) {
        liveLevel_ = u.level;
        elapsedSec_ = u.elapsedSec;
        remainingSec_ = u.remainingSec;
      } else {
        playbackProgress_ = u.progress;
      }
    }
    queue_.clear();
    return appliedNow;
  }

  std::size_t queued() const { return queue_.size(); }
  double liveLevel() const { return liveLevel_; }
  double elapsedSec() const { return elapsedSec_; }
  double remainingSec() const {
    return remainingSec_;
  }
  double playbackProgress() const {
    return playbackProgress_;
  }
  int64_t postedCount() const { return posted_; }
  int64_t appliedCount() const { return applied_; }
  int64_t droppedStaleCount() const {
    return droppedStale_;
  }
  int64_t invalidCount() const { return invalid_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    queue_.clear();
    recording_ = playing_ = false;
    liveLevel_ = elapsedSec_ = remainingSec_ =
        playbackProgress_ = 0.0;
    posted_ = applied_ = droppedStale_ =
        invalid_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  bool recording_ = false;
  bool playing_ = false;
  double liveLevel_ = 0.0;
  double elapsedSec_ = 0.0;
  double remainingSec_ = 0.0;
  double playbackProgress_ = 0.0;
  std::vector<Update> queue_;
  int64_t posted_ = 0, applied_ = 0;
  int64_t droppedStale_ = 0, invalid_ = 0;
  int64_t unknown_ = 0;
};

inline bool micProgressOk820() {
  Policy p;
  p.setRecording(true);
  p.setPlaying(true);
  auto a = p.post(Path::CaptureRunner, 0.5, 1.0,
                  9.0, 0.0);
  auto b = p.post(Path::CaptureDefault, 0.75, 2.0,
                  8.0, 0.0);
  auto c = p.post(Path::Playback, 0.0, 0.0, 0.0,
                  0.25);
  bool queuedNotApplied =
      a.posted && b.posted && c.posted &&
      !a.applied && !b.applied && !c.applied &&
      !a.blocksLoop && !b.blocksLoop &&
      !c.blocksLoop && p.queued() == 3 &&
      p.liveLevel() == 0.0;
  int applied = p.deliverAll();
  bool appliedOk = applied == 3 &&
                   p.liveLevel() == 0.75 &&
                   p.elapsedSec() == 2.0 &&
                   p.remainingSec() == 8.0 &&
                   p.playbackProgress() == 0.25;
  // Stale: posted while recording, stopped
  // before delivery -> dropped, state kept.
  auto stale = p.post(Path::CaptureRunner, 0.99,
                      3.0, 7.0, 0.0);
  p.setRecording(false);
  int appliedStale = p.deliverAll();
  bool staleOk = stale.posted &&
                 appliedStale == 0 &&
                 p.liveLevel() == 0.75 &&
                 p.droppedStaleCount() == 1;
  // Playback flag independent of recording.
  auto pb = p.post(Path::Playback, 0.0, 0.0, 0.0,
                   0.5);
  int appliedPb = p.deliverAll();
  bool pbOk = pb.posted && appliedPb == 1 &&
              p.playbackProgress() == 0.5;
  auto bad = p.post(Path::CaptureDefault,
                    std::nan(""), 1.0, 1.0, 0.0);
  auto neg = p.post(Path::CaptureRunner, 0.1,
                    -1.0, 1.0, 0.0);
  auto unk = p.post(Path::Unknown, 0.1, 1.0, 1.0,
                    0.1);
  int64_t posted = p.postedCount();
  p.teardown();
  auto after = p.post(Path::Playback, 0.0, 0.0,
                      0.0, 0.9);
  return kCycle == 820 && kDecisions == 4 &&
         kPathCount == 3 && queuedNotApplied &&
         appliedOk && staleOk && pbOk &&
         !bad.posted && !neg.posted &&
         !unk.posted && posted == 5 &&
         std::strcmp(objectNameFor(
                         Path::CaptureRunner),
                     "mic_level_meter") == 0 &&
         std::strcmp(objectNameFor(Path::Playback),
                     "mic_playback_progress") == 0 &&
         p.postedCount() == 0 && p.queued() == 0 &&
         !after.posted;
}

}  // namespace linkpoint::micprogress
