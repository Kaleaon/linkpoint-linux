/* OutfitCopyRollbackPolicy — c795.
 * Origin: Android 1aa7509a "Fix Library
 * outfit folder type and roll back failed
 * copies" (exact commit read via PAT,
 * 2f: ViewerSession + LibraryAutoCopy-
 * BeforeWearTest; c794 queue head).
 * Android exact: Library outfit auto-copy
 * before wear created the personal folder
 * under My Outfits with the default folder
 * type; now createInventoryFolderAsync(
 * personalParentId, sourceFolderName,
 * folderType = 47) — FT_OUTFIT — and the
 * created folder's typeDefault is 47. When
 * materialization reports failureMessage
 * and a fixed destination folder was
 * created for the copy, it best-effort
 * purgeInventoryFolderAsync(dest) then
 * removeInventoryFolderAsync(dest), each
 * swallowing Throwable but rethrowing
 * CancellationException, and returns the
 * ORIGINAL failure. Partial copy success
 * (some items copied) is Success and keeps
 * the folder; total success never purges.
 * Linux gap grep-verified: no outfit-copy
 * rollback contract (InventoryTabs only
 * mentions FT_OUTFIT exemption).
 * Translated to Linux parameters: Qt6
 * desktop inventory/outfits window,
 * mouse+keyboard, multi-window, Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI; AIS folder create/purge/remove
 * are base-session effects, the shell
 * owns this plan contract only.
 *
 * D-C795-1 create: Library->personal
 *   outfit copy creates exactly one folder
 *   under the personal My Outfits parent,
 *   source folder name verbatim, folder
 *   type FT_OUTFIT=47 (never the default
 *   type); stored typeDefault is 47.
 *   Blank parent/name is invalid, no
 *   create is planned.
 * D-C795-2 rollback gate: purge+remove
 *   iff materialization totally failed
 *   (failure present, zero items copied)
 *   AND the destination folder was newly
 *   created fixed for this copy. Success
 *   and partial success keep the folder;
 *   a pre-existing / non-fixed destination
 *   is never purged or removed.
 * D-C795-3 best-effort order: purge
 *   strictly before remove, each exactly
 *   once on exactly the created folder;
 *   a purge failure still attempts remove;
 *   a remove failure is swallowed; the
 *   original copy failure is always the
 *   reported result. Cancellation at
 *   either step propagates (never
 *   swallowed, never converted to the
 *   copy failure) and stops later steps.
 * D-C795-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement of
 *   the reason key, no focus steal, folder
 *   id/name and failure text never in the
 *   announcement; reasons ok/kept/
 *   rollback/invalid/cancelled; counters
 *   per reason; teardown clears/refuses.
 * Defects not copied: default-typed outfit
 * folder; empty FT folder left behind on
 * total failure; purging on partial
 * success; purging a pre-existing folder;
 * remove before purge; purge failure
 * skipping remove; rollback error masking
 * the original failure; swallowing
 * cancellation; English literals.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::outfitcopy {

inline constexpr int kCycle = 795;
inline constexpr int kDecisions = 4;
inline constexpr int kFolderTypeOutfit = 47; /* FT_OUTFIT */
inline constexpr int kStepCount = 2; /* purge, remove */
inline constexpr const char* kStatusObjectName =
    "outfit_copy_rollback_status";
inline constexpr const char* kStatusKey =
    "shell.outfit_copy.rollback_status";
inline constexpr const char* kOkKey =
    "outfit_copy_rollback_ok";
inline constexpr const char* kKeptKey =
    "outfit_copy_rollback_kept";
inline constexpr const char* kRollbackKey =
    "outfit_copy_rollback_rolled_back";
inline constexpr const char* kInvalidKey =
    "outfit_copy_rollback_invalid";
inline constexpr const char* kCancelledKey =
    "outfit_copy_rollback_cancelled";

enum class Reason : int {
  kOk = 0, kKept = 1, kRollback = 2,
  kInvalid = 3, kCancelled = 4
};
enum class StepOutcome : int {
  kNotRun = 0, kSucceeded = 1,
  kFailed = 2, kCancelled = 3
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kKept: return kKeptKey;
    case Reason::kRollback: return kRollbackKey;
    case Reason::kInvalid: return kInvalidKey;
    case Reason::kCancelled: return kCancelledKey;
  }
  return kInvalidKey;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

struct CreatePlan {
  std::string parentId;
  std::string folderName; /* verbatim source name */
  int folderType = -1;
  int typeDefault = -1;
  bool create = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C795-1 create plan. */
inline CreatePlan createPlan(
    const std::string& personalParentId,
    const std::string& sourceFolderName) {
  CreatePlan p;
  if (trim(personalParentId).empty() ||
      trim(sourceFolderName).empty())
    return p;
  p.parentId = personalParentId;
  p.folderName = sourceFolderName;
  p.folderType = kFolderTypeOutfit;
  p.typeDefault = kFolderTypeOutfit;
  p.create = true;
  p.valid = true;
  p.reason = Reason::kOk;
  return p;
}

struct CopyOutcome {
  bool failurePresent = false;
  int copiedCount = 0;
  int failedCount = 0;
  bool destinationNewlyCreated = false;
  std::string destinationFolderId;
  std::string failureMessage; /* original, verbatim */
};

struct RollbackPlan {
  bool purge = false;
  bool remove = false;
  std::string folderId;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C795-2 rollback gate. */
inline RollbackPlan rollbackPlan(
    const CopyOutcome& o) {
  RollbackPlan p;
  if (o.copiedCount < 0 || o.failedCount < 0)
    return p;
  p.valid = true;
  const bool totalFailure =
      o.failurePresent && o.copiedCount == 0;
  if (!totalFailure) {
    p.reason = o.failurePresent || o.failedCount > 0
        ? Reason::kKept : Reason::kOk;
    return p;
  }
  if (!o.destinationNewlyCreated ||
      trim(o.destinationFolderId).empty()) {
    p.reason = Reason::kKept;
    return p;
  }
  p.purge = true;
  p.remove = true;
  p.folderId = o.destinationFolderId;
  p.reason = Reason::kRollback;
  return p;
}

struct RollbackResult {
  bool purgeAttempted = false;
  bool removeAttempted = false;
  bool folderGone = false;
  bool cancelled = false;
  std::string reportedFailure; /* always original */
  Reason reason = Reason::kInvalid;
};

/* D-C795-3 best-effort execution order. */
inline RollbackResult executeRollback(
    const CopyOutcome& o,
    StepOutcome purgeOutcome,
    StepOutcome removeOutcome) {
  RollbackResult r;
  r.reportedFailure = o.failureMessage;
  const RollbackPlan p = rollbackPlan(o);
  if (!p.valid) return r;
  r.reason = p.reason;
  if (!p.purge) return r;
  r.purgeAttempted = true;
  if (purgeOutcome == StepOutcome::kCancelled) {
    r.cancelled = true;
    r.reason = Reason::kCancelled;
    return r; /* remove never attempted */
  }
  /* Purge success OR failure: remove still runs. */
  r.removeAttempted = true;
  if (removeOutcome == StepOutcome::kCancelled) {
    r.cancelled = true;
    r.reason = Reason::kCancelled;
    return r;
  }
  r.folderGone =
      removeOutcome == StepOutcome::kSucceeded;
  r.reason = Reason::kRollback;
  return r;
}

class Policy {
 public:
  CreatePlan create(
      const std::string& parentId,
      const std::string& sourceName) {
    if (tornDown_) return CreatePlan{};
    CreatePlan p = createPlan(parentId, sourceName);
    finish(p.reason);
    return p;
  }
  RollbackResult settle(
      const CopyOutcome& o,
      StepOutcome purgeOutcome,
      StepOutcome removeOutcome) {
    if (tornDown_) return RollbackResult{};
    RollbackResult r =
        executeRollback(o, purgeOutcome, removeOutcome);
    finish(r.reason);
    return r;
  }
  int64_t ok() const { return ok_; }
  int64_t kept() const { return kept_; }
  int64_t rollback() const { return rollback_; }
  int64_t invalid() const { return invalid_; }
  int64_t cancelled() const { return cancelled_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = kept_ = rollback_ = invalid_ =
        cancelled_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    switch (r) {
      case Reason::kOk: ++ok_; break;
      case Reason::kKept: ++kept_; break;
      case Reason::kRollback: ++rollback_; break;
      case Reason::kInvalid: ++invalid_; break;
      case Reason::kCancelled: ++cancelled_; break;
    }
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, kept_ = 0, rollback_ = 0;
  int64_t invalid_ = 0, cancelled_ = 0;
};

inline bool outfitCopyOk795() {
  Policy p;
  auto c = p.create("my-outfits", "Starter Outfit");
  CopyOutcome total{true, 0, 1, true, "dest-1",
                    "Inventory copy rejected"};
  auto rb = p.settle(total, StepOutcome::kFailed,
                     StepOutcome::kFailed);
  CopyOutcome partial{false, 1, 1, true, "dest-2", ""};
  auto kept = p.settle(partial, StepOutcome::kSucceeded,
                       StepOutcome::kSucceeded);
  auto cx = p.settle(total, StepOutcome::kCancelled,
                     StepOutcome::kSucceeded);
  return kCycle == 795 && kDecisions == 4 &&
         kFolderTypeOutfit == 47 && c.create &&
         c.folderType == 47 && c.typeDefault == 47 &&
         rb.purgeAttempted && rb.removeAttempted &&
         rb.reportedFailure ==
             "Inventory copy rejected" &&
         !kept.purgeAttempted && !kept.removeAttempted &&
         cx.cancelled && !cx.removeAttempted &&
         p.ok() == 1 && p.rollback() == 1 &&
         p.kept() == 1 && p.cancelled() == 1;
}

}  // namespace linkpoint::outfitcopy
