/* VideoRecorderErrorL10nPolicy — c799.
 * Origin: Android 52f3fe7e "i18n(video):
 * localize recorder error messages" exact
 * via PAT commit read (12f: recorder +
 * strings_world x11 locales).
 * Android exact: ViewportVideoRecorder
 * surfaced fourteen hardcoded English
 * messages through state errorMessage
 * (storage blocks for record and
 * replay-save, encoder init/drain/failure,
 * finalize, worker unavailable, clip save
 * failures). Thirteen new
 * world_video_error_ keys x11 locales
 * (sorted; storage messages carry the
 * required-MB %1$d placeholder; encoder
 * failed key serves both the worker-fault
 * and fault-fallback surfaces); exception
 * messages still preferred where they
 * were before.
 * Linux gap grep-verified: none of the
 * 13 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window
 * viewport + recorder status surface,
 * Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI; KEY +
 * stable-id + selection contract is
 * shared, rendering is shell. Clip
 * destination is the XDG Videos folder
 * class, not Android Movies/Linkpoint;
 * the resolved catalogue text owns that
 * label, this policy never hardcodes it.
 *
 * D-C799-1 catalogue: exactly 13 keys,
 *   11 locales each, unique, KEY-only;
 *   only the two storage keys take one
 *   %1$d argument, all others zero;
 *   14 surfaces (encoder_failed reused);
 *   stable objectNames
 *   video_recorder_error_* never
 *   localize.
 * D-C799-2 selection: each surface maps
 *   to exactly its own key; record vs
 *   replay-save storage, encoder vs
 *   replay-encoder init, save vs
 *   save-replay, and Movies/Videos-folder
 *   vs generic save failure never borrow
 *   each other's key; unknown surface
 *   invalid.
 * D-C799-3 formatting: non-blank
 *   exception/fault text is preferred
 *   verbatim (outer-trimmed) exactly
 *   where Android preferred it (encoder
 *   init, replay init, save-replay,
 *   finalize, encoder worker, drain,
 *   encoder failed + fault fallback,
 *   save) and ignored elsewhere (storage
 *   blocks, replay-save worker, folder
 *   save failures); caller-resolved text
 *   trimmed; missing locale shows KEY
 *   itself, never English; storage
 *   template must carry %1$d exactly
 *   once and required MB is
 *   ceil(minFreeBytes / MiB) at least 1,
 *   only when a positive floor is set
 *   and available bytes are below it.
 * D-C799-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement, no
 *   focus steal; reasons ok/invalid;
 *   counters per reason; teardown
 *   clears/refuses.
 * Defects not copied: hardcoded English;
 * English masking missing locale; record
 * key for replay-save (or vice versa);
 * exception text leaking into surfaces
 * that never showed it; required-MB 0 /
 * floor division understating the floor;
 * MB dropped or duplicated by a template
 * without/with repeated %1$d; localized
 * objectNames; Android Movies path
 * hardcoded on Linux.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::recordererr {

inline constexpr int kCycle = 799;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 13;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 14;
inline constexpr int64_t kBytesPerMiB = 1024 * 1024;
inline constexpr const char* kStatusObjectName =
    "video_recorder_error_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.video_recorder.error_l10n_status";
inline constexpr const char* kOkKey =
    "video_recorder_error_l10n_ok";
inline constexpr const char* kInvalidKey =
    "video_recorder_error_l10n_invalid";

enum class Surface : int {
  kStorageRecord = 0,
  kEncoderInitFailed = 1,
  kReplayEncoderInitFailed = 2,
  kStorageSaveReplay = 3,
  kReplaySaveWorkerUnavailable = 4,
  kSaveReplayFailedFolder = 5,
  kSaveReplayFailed = 6,
  kFinalizeFailed = 7,
  kEncoderWorkerUnavailable = 8,
  kEncoderDrainFailed = 9,
  kEncoderFailed = 10,
  kEncoderFaultFallback = 11,
  kSaveFailedFolder = 12,
  kSaveFailed = 13
};
enum class Reason : int { kOk = 0, kInvalid = 1 };

struct Row {
  Surface surface;
  const char* key;
  const char* stableId; /* never localizes */
  int argCount;
  bool preferredText; /* exception/fault wins */
};
inline constexpr Row kRows[kSurfaceCount] = {
  {Surface::kStorageRecord,
   "world_video_error_storage_record",
   "video_recorder_error_storage_record", 1, false},
  {Surface::kEncoderInitFailed,
   "world_video_error_encoder_init_failed",
   "video_recorder_error_encoder_init", 0, true},
  {Surface::kReplayEncoderInitFailed,
   "world_video_error_replay_encoder_init_failed",
   "video_recorder_error_replay_encoder_init",
   0, true},
  {Surface::kStorageSaveReplay,
   "world_video_error_storage_save_replay",
   "video_recorder_error_storage_save_replay",
   1, false},
  {Surface::kReplaySaveWorkerUnavailable,
   "world_video_error_replay_save_worker_unavailable",
   "video_recorder_error_replay_save_worker",
   0, false},
  {Surface::kSaveReplayFailedFolder,
   "world_video_error_save_replay_failed_movies",
   "video_recorder_error_save_replay_folder",
   0, false},
  {Surface::kSaveReplayFailed,
   "world_video_error_save_replay_failed",
   "video_recorder_error_save_replay", 0, true},
  {Surface::kFinalizeFailed,
   "world_video_error_finalize_failed",
   "video_recorder_error_finalize", 0, true},
  {Surface::kEncoderWorkerUnavailable,
   "world_video_error_encoder_worker_unavailable",
   "video_recorder_error_encoder_worker", 0, true},
  {Surface::kEncoderDrainFailed,
   "world_video_error_encoder_drain_failed",
   "video_recorder_error_encoder_drain", 0, true},
  {Surface::kEncoderFailed,
   "world_video_error_encoder_failed",
   "video_recorder_error_encoder_failed", 0, true},
  {Surface::kEncoderFaultFallback,
   "world_video_error_encoder_failed",
   "video_recorder_error_encoder_fault", 0, true},
  {Surface::kSaveFailedFolder,
   "world_video_error_save_failed_movies",
   "video_recorder_error_save_folder", 0, false},
  {Surface::kSaveFailed,
   "world_video_error_save_failed",
   "video_recorder_error_save", 0, true},
};

inline const char* reasonKey(Reason r) {
  return r == Reason::kOk ? kOkKey : kInvalidKey;
}
inline const Row* rowFor(Surface s) {
  for (const Row& r : kRows)
    if (r.surface == s) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  int keys = 0, args = 0;
  for (int i = 0; i < kSurfaceCount; ++i) {
    args += kRows[i].argCount;
    bool seen = false;
    for (int j = 0; j < i; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0)
        seen = true;
    if (!seen) ++keys;
    for (int j = i + 1; j < kSurfaceCount; ++j)
      if (std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return keys == kKeyCount && args == 2;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

/* D-C799-3 storage floor: blocked only under a
 * positive floor; required MB rounds up. */
inline bool storageBlocked(int64_t minFreeBytes,
                           int64_t availableBytes,
                           int64_t* requiredMb) {
  if (minFreeBytes <= 0 ||
      availableBytes >= minFreeBytes)
    return false;
  if (requiredMb) {
    const int64_t mb =
        (minFreeBytes + kBytesPerMiB - 1) /
        kBytesPerMiB;
    *requiredMb = mb < 1 ? 1 : mb;
  }
  return true;
}

struct Error {
  std::string text;
  const char* key = nullptr;
  const char* stableId = nullptr;
  int64_t requiredMb = 0;
  bool keyShown = false;
  bool preferredUsed = false;
  bool shown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C799-2/3 selection + formatting. */
inline Error formatError(
    Surface s, const std::string& resolved,
    const std::string& preferred = "",
    int64_t requiredMb = 0) {
  Error out;
  const Row* r = rowFor(s);
  if (!r) return out;
  out.key = r->key;
  out.stableId = r->stableId;
  if (r->preferredText) {
    const std::string p = trim(preferred);
    if (!p.empty()) {
      out.text = p;
      out.preferredUsed = true;
      out.shown = true;
      out.valid = true;
      out.reason = Reason::kOk;
      return out;
    }
  }
  const std::string t = trim(resolved);
  if (r->argCount == 1) {
    if (requiredMb < 1) return out;
    out.requiredMb = requiredMb;
    if (t.empty()) {
      out.text = r->key;
      out.keyShown = true;
    } else {
      const std::string ph = "%1$d";
      const size_t at = t.find(ph);
      if (at == std::string::npos ||
          t.find(ph, at + ph.size()) !=
              std::string::npos)
        return out;
      out.text = t.substr(0, at) +
                 std::to_string(requiredMb) +
                 t.substr(at + ph.size());
    }
  } else if (t.empty()) {
    out.text = r->key;
    out.keyShown = true;
  } else {
    out.text = t;
  }
  out.shown = true;
  out.valid = true;
  out.reason = Reason::kOk;
  return out;
}

class Policy {
 public:
  Error errorFor(Surface s,
                 const std::string& resolved,
                 const std::string& preferred = "",
                 int64_t requiredMb = 0) {
    if (tornDown_) return Error{};
    Error e = formatError(s, resolved, preferred,
                          requiredMb);
    finish(e.reason);
    return e;
  }
  /* Storage block split: record vs replay-save
   * keep their own keys; unblocked is invalid
   * here, never a borrowed storage message. */
  Error storageErrorFor(
      bool replaySave, int64_t minFreeBytes,
      int64_t availableBytes,
      const std::string& resolved) {
    int64_t mb = 0;
    if (!storageBlocked(minFreeBytes,
                        availableBytes, &mb)) {
      if (!tornDown_) finish(Reason::kInvalid);
      return Error{};
    }
    return errorFor(
        replaySave ? Surface::kStorageSaveReplay
                   : Surface::kStorageRecord,
        resolved, "", mb);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kInvalid);
      return key ? key : kInvalidKey;
    }
    finish(Reason::kOk);
    return key;
  }
  int64_t ok() const { return ok_; }
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else ++invalid_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0;
};

inline bool recorderErrOk799() {
  Policy p;
  auto store = p.storageErrorFor(
      false, 3 * kBytesPerMiB + 1, 10,
      "Mindestens %1$d MB frei");
  auto init = p.errorFor(
      Surface::kEncoderInitFailed, " ",
      "  codec missing  ");
  auto folder = p.errorFor(
      Surface::kSaveFailedFolder,
      "Konnte nicht speichern", "leak");
  auto bad = p.errorFor(
      Surface::kStorageSaveReplay,
      "mindestens %1$d MB", "", 0);
  return kCycle == 799 && kDecisions == 4 &&
         kKeyCount == 13 && kSurfaceCount == 14 &&
         kLocaleCount == 11 && catalogueValid() &&
         store.text == "Mindestens 4 MB frei" &&
         store.requiredMb == 4 &&
         init.preferredUsed &&
         init.text == "codec missing" &&
         !folder.preferredUsed &&
         folder.text == "Konnte nicht speichern" &&
         !bad.valid && p.ok() == 3 &&
         p.invalid() == 1;
}

}  // namespace linkpoint::recordererr
