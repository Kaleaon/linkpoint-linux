/* SnapshotRendererConsumerPolicy.h — mirror cycle 663.
 * Consumer follow-up to c662 SnapshotRendererPolicy,
 * which landed contract-only: no Qt call site, no job
 * lifecycle. This policy is the Qt-free state owner
 * the Inventory-menu wiring in src/main.cpp drives:
 * QFileDialog picks a file, content (never the file
 * name/extension) decides the route, QImageReader
 * decodes, QPainter frames, QImageWriter "jp2"
 * encodes at c662 quality, and the SIZ gate decides
 * whether a payload may be retained as ready.
 * Linux parameters: desktop mouse+keyboard menu
 * action, non-modal status-bar projection (c630
 * single owner), no sheet/Photos fake, and the base
 * upload/quote verb is NOT faked — a ready payload is
 * retained locally until the real base .so verb is
 * probed (U-66). Qt6/moc compile pending, labelled;
 * arm64 CI pending. Never invent protocol behaviour. */
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/SnapshotRendererPolicy.h"

namespace linkpoint::snapshotrendererconsumer {

namespace sr = linkpoint::snapshotrenderer;
namespace snap = linkpoint::snap;

inline constexpr int kCycle = 663;
inline constexpr int kDecisions = 4;
/* Desktop file-picker guard: an asset-upload source
 * larger than this is refused before decode, so a
 * multi-GB file cannot be slurped into RAM by the
 * picker path. 64 MiB is far above any <=1024px
 * upload source a grid texture needs. */
inline constexpr std::size_t kMaxInputBytes =
    64u * 1024u * 1024u;
inline constexpr const char* kActionObjectName =
    "inventory_prepare_image_upload";
inline constexpr const char* kShortcut = "Ctrl+Shift+U";
inline constexpr const char* kPreparingKey =
    "snapshot.renderer.consumer.preparing";
inline constexpr const char* kReadyKey =
    "snapshot.renderer.consumer.ready";
inline constexpr const char* kCancelledKey =
    "snapshot.renderer.consumer.cancelled";
inline constexpr const char* kTooLargeKey =
    "snapshot.renderer.consumer.too_large";
inline constexpr const char* kBusyKey =
    "snapshot.renderer.consumer.busy";

/* D-C663-1 single-flight job + generation token.
 * Exactly one preparation runs at a time: a second
 * begin while a job is active is Busy and never
 * overwrites the running job (double-click / double
 * shortcut cannot queue a duplicate encode). Every
 * accepted begin mints a fresh monotonic token;
 * completions and cancels carrying any other token
 * are Stale and mutate nothing, so a late worker
 * result for a cancelled/superseded job can never
 * clobber the current state. Token 0 is never valid. */
enum class Stage {
  Idle,
  Encoding,    // platform decode done, encode pending
  Validating,  // existing codestream, SIZ gate pending
  Ready,
  Failed,
  Cancelled
};
enum class BeginVerdict {
  Started,
  Busy,
  FailedImmediately
};
enum class CompleteVerdict {
  Accepted,
  RejectedInvalidJ2k,
  Stale,
  WrongStage
};

struct Job {
  uint64_t token = 0;
  Stage stage = Stage::Idle;
  bool existingCodestream = false;
  snap::Dims source{0, 0};
  sr::EncodePlan plan{};
  std::string errorKey;
  std::vector<uint8_t> payload;  // retained only Ready
};

class Consumer {
 public:
  bool busy() const { return active_.has_value(); }
  Stage stage() const {
    if (active_) return active_->stage;
    if (terminal_) return terminal_->stage;
    return Stage::Idle;
  }
  uint64_t activeToken() const {
    return active_ ? active_->token : 0;
  }
  std::optional<sr::EncodePlan> activePlan() const {
    if (!active_) return std::nullopt;
    return active_->plan;
  }
  const Job* terminal() const {
    return terminal_ ? &*terminal_ : nullptr;
  }
  bool ready() const {
    return terminal_ && terminal_->stage == Stage::Ready;
  }

  /* D-C663-2 route by content, input guard first.
   * Empty/oversize input fails immediately with its
   * own key and mints no job. An existing codestream
   * (c662 decodePlan) goes straight to Validating —
   * encoder absence is irrelevant on that route and
   * must not block it. A platform image goes through
   * c662 encodePlan: InvalidSource and
   * EncoderUnavailable are immediate terminal
   * failures carrying the c662 keys, never a job
   * that hangs waiting for an encoder that is not
   * installed. Neither-route input is invalid. */
  BeginVerdict beginExisting(
      const std::vector<uint8_t>& bytes) {
    if (active_) return BeginVerdict::Busy;
    if (!inputSizeOk(bytes)) return failInput(bytes);
    auto extracted = sr::extractJ2kCodestream(bytes);
    auto dims = extracted
                    ? sr::sizDimensions(extracted->data(),
                                        extracted->size())
                    : std::nullopt;
    if (!extracted || !dims)
      return failWith(sr::kInvalidJ2kKey);
    Job job;
    job.token = mint();
    job.stage = Stage::Validating;
    job.existingCodestream = true;
    job.source = *dims;
    job.plan.verdict = sr::EncodeVerdict::Ready;
    job.plan.upload = *dims;
    job.plan.errorKey = "";
    pendingPayload_ = *extracted;
    active_ = job;
    terminal_.reset();
    return BeginVerdict::Started;
  }

  BeginVerdict beginPlatform(snap::Dims source,
                             snap::Resolution resolution,
                             snap::Framing framing,
                             bool encoderAvailable) {
    if (active_) return BeginVerdict::Busy;
    sr::EncodePlan plan = sr::encodePlan(
        source, resolution, framing, encoderAvailable);
    if (plan.verdict != sr::EncodeVerdict::Ready)
      return failWith(plan.errorKey);
    Job job;
    job.token = mint();
    job.stage = Stage::Encoding;
    job.existingCodestream = false;
    job.source = source;
    job.plan = plan;
    pendingPayload_.clear();
    active_ = job;
    terminal_.reset();
    return BeginVerdict::Started;
  }

  /* Picker-side size refusal without slurping the
   * file: same terminal state as an oversize begin. */
  BeginVerdict beginOversize() {
    if (active_) return BeginVerdict::Busy;
    return failWith(kTooLargeKey);
  }

  BeginVerdict beginInvalid(
      const std::vector<uint8_t>& bytes) {
    if (active_) return BeginVerdict::Busy;
    if (!inputSizeOk(bytes)) return failInput(bytes);
    return failWith(sr::kInvalidImageKey);
  }

  /* D-C663-3 completion gate. Only the active token
   * in the matching stage may complete. Encoded
   * bytes must pass c662 encodedPayloadAccepted
   * (SIZ dims == plan, POT, <=1024); an existing
   * codestream must validate at its own SIZ dims.
   * Rejection is terminal Failed/invalid_j2k with no
   * payload retained — bad bytes are never held as
   * "ready" hoping the grid rescales them. */
  CompleteVerdict completeEncode(
      uint64_t token, const std::vector<uint8_t>& bytes) {
    if (!active_ || token == 0 ||
        token != active_->token)
      return CompleteVerdict::Stale;
    if (active_->stage != Stage::Encoding)
      return CompleteVerdict::WrongStage;
    if (!sr::encodedPayloadAccepted(
            active_->plan, bytes.data(), bytes.size()))
      return rejectInvalidJ2k();
    return accept(bytes);
  }

  CompleteVerdict completeExisting(uint64_t token) {
    if (!active_ || token == 0 ||
        token != active_->token)
      return CompleteVerdict::Stale;
    if (active_->stage != Stage::Validating)
      return CompleteVerdict::WrongStage;
    if (!sr::isValidJ2kPayload(
            pendingPayload_.data(), pendingPayload_.size(),
            active_->plan.upload.w,
            active_->plan.upload.h))
      return rejectInvalidJ2k();
    return accept(pendingPayload_);
  }

  /* Cancel only the active job, only by its token.
   * The cancelled job is retained as terminal so the
   * status projection can say so; its late completion
   * is Stale (no active job). Reset clears terminal
   * state only — it can never kill a running job —
   * and is idempotent. */
  bool cancel(uint64_t token) {
    if (!active_ || token == 0 ||
        token != active_->token)
      return false;
    Job job = *active_;
    job.stage = Stage::Cancelled;
    job.errorKey = kCancelledKey;
    job.payload.clear();
    terminal_ = job;
    active_.reset();
    pendingPayload_.clear();
    return true;
  }
  void reset() {
    if (!active_) {
      terminal_.reset();
      pendingPayload_.clear();
    }
  }

  /* D-C663-4 presentation + catalogue. The menu
   * action is enabled exactly when no job is active
   * (preparing a payload locally needs no session;
   * the upload verb itself stays U-66-gated and is
   * not offered). Status key derives from stage:
   * active -> preparing, Ready -> ready, Cancelled
   * -> cancelled, Failed -> the failure's own key,
   * Idle -> empty (no status claim). */
  bool actionEnabled() const { return !active_; }
  std::string statusKey() const {
    if (active_) return kPreparingKey;
    if (!terminal_) return "";
    switch (terminal_->stage) {
      case Stage::Ready: return kReadyKey;
      case Stage::Cancelled: return kCancelledKey;
      case Stage::Failed: return terminal_->errorKey;
      default: return "";
    }
  }

 private:
  static bool inputSizeOk(
      const std::vector<uint8_t>& bytes) {
    return !bytes.empty() &&
           bytes.size() <= kMaxInputBytes;
  }
  uint64_t mint() {
    uint64_t t = nextToken_++;
    if (nextToken_ == 0) nextToken_ = 1;  // never mint 0
    return t;
  }
  BeginVerdict failInput(
      const std::vector<uint8_t>& bytes) {
    return failWith(bytes.empty() ? sr::kInvalidImageKey
                                  : kTooLargeKey);
  }
  BeginVerdict failWith(const char* key) {
    Job job;
    job.stage = Stage::Failed;
    job.errorKey = key;
    terminal_ = job;
    pendingPayload_.clear();
    return BeginVerdict::FailedImmediately;
  }
  CompleteVerdict rejectInvalidJ2k() {
    Job job = *active_;
    job.stage = Stage::Failed;
    job.errorKey = sr::kInvalidJ2kKey;
    job.payload.clear();
    terminal_ = job;
    active_.reset();
    pendingPayload_.clear();
    return CompleteVerdict::RejectedInvalidJ2k;
  }
  CompleteVerdict accept(
      const std::vector<uint8_t>& bytes) {
    Job job = *active_;
    job.stage = Stage::Ready;
    job.errorKey = "";
    job.payload = bytes;
    terminal_ = job;
    active_.reset();
    pendingPayload_.clear();
    return CompleteVerdict::Accepted;
  }

  std::optional<Job> active_;
  std::optional<Job> terminal_;
  std::vector<uint8_t> pendingPayload_;
  uint64_t nextToken_ = 1;
};

/* Catalogue source text: consumer keys plus the c662
 * renderer keys the status projection may carry.
 * Unknown keys are empty, never echoed as prose. */
inline const char* sourceText(const std::string& key) {
  if (key == kPreparingKey)
    return "Preparing image for upload...";
  if (key == kReadyKey)
    return "Image ready for upload.";
  if (key == kCancelledKey)
    return "Image preparation cancelled.";
  if (key == kTooLargeKey)
    return "That image file is too large.";
  if (key == kBusyKey)
    return "An image is already being prepared.";
  return sr::errorSourceText(key);
}

inline bool snapshotRendererConsumerOk663() {
  Consumer c;
  if (!c.actionEnabled() || c.busy() ||
      c.stage() != Stage::Idle || !c.statusKey().empty())
    return false;
  if (c.beginPlatform({2048, 1024},
                      snap::Resolution::Native,
                      snap::Framing::Crop, true) !=
      BeginVerdict::Started)
    return false;
  uint64_t token = c.activeToken();
  if (token == 0 || c.actionEnabled() ||
      c.beginPlatform({512, 512},
                      snap::Resolution::Native,
                      snap::Framing::Crop, true) !=
          BeginVerdict::Busy ||
      c.activeToken() != token)
    return false;
  if (c.completeEncode(token + 1, {}) !=
      CompleteVerdict::Stale)
    return false;
  if (!c.cancel(token) || c.busy() ||
      c.statusKey() != kCancelledKey)
    return false;
  return c.completeEncode(token, {}) ==
         CompleteVerdict::Stale;
}

}  // namespace linkpoint::snapshotrendererconsumer
