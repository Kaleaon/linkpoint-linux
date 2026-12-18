/* GroupChatFlushPolicy — mirror cycle 742.
 * Origin: Android 0eeddf93 group-chat flush
 * level-trigger (queued c741; Android
 * 0eeddf93..59ac8a84 / Apple
 * 11f02dcb..242692cf carry no newer
 * Linux-absent contract that outranks it),
 * translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window
 * docked group-chat panes over the base
 * linuxX64/linuxArm64 C ABI. No protocol
 * behaviour invented: this governs only
 * when already-received group lines move
 * from the shell's pending buffer to the
 * pane, never wire/session semantics.
 *
 * D-C742-1 level, not edge: flush is due
 *   whenever (session ready && !suspended
 *   && pending>0), re-evaluated on every
 *   tick/enqueue/ready change. Lines that
 *   arrived before ready, and lines that
 *   arrive after ready with no further
 *   transition, both flush — a missed edge
 *   can never strand the buffer.
 * D-C742-2 bounded batches, FIFO: at most
 *   kBatchMax lines per flush, oldest
 *   first, remainder stays pending and is
 *   due again next tick (level persists);
 *   buffer capped at kPendingMax, overflow
 *   drops oldest and counts it, never
 *   grows unbounded, never blocks enqueue.
 * D-C742-3 epoch + dedup: each session
 *   epoch owns its buffer; a new epoch
 *   discards (counts) prior-epoch pending
 *   and stale-epoch enqueues are refused
 *   whole; duplicate (group,seq) within
 *   the epoch is suppressed and counted;
 *   epoch saturates, never wraps.
 * D-C742-4 consumer: Qt objectName +
 *   localization KEY only, polite AT-SPI
 *   announce, no focus steal (unfocused
 *   dock badges instead), counters
 *   enqueued/flushed/dropped/stale/dup;
 *   teardown clears all and refuses more.
 * Defects not copied: edge-only flush that
 * strands pre-ready lines; unbounded
 * pending growth; flushing stale-epoch
 * lines into a reconnected session;
 * wrapping epoch/sequence counters.
 */
#pragma once
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace linkpoint::groupflush {

inline constexpr int kCycle = 742;
inline constexpr int kDecisions = 4;
inline constexpr int kBatchMax = 64;
inline constexpr int kPendingMax = 512;
inline constexpr const char* kStatusObjectName =
    "group_chat_flush_status";
inline constexpr const char* kStatusKey =
    "shell.group.flush_status";
inline constexpr const char* kBadgeKey =
    "shell.group.flush_badge";

struct Line {
  std::string group;
  int64_t seq = 0;
};

struct Plan {
  bool flushDue = false;
  int count = 0;          /* lines to move now */
  bool badge = false;     /* unfocused dock */
  bool announce = false;  /* polite AT-SPI */
};

inline bool groupFlushOk742() {
  return kCycle == 742 && kDecisions == 4 &&
         kBatchMax > 0 && kPendingMax >= kBatchMax;
}

class Policy {
 public:
  /* Start (or restart) a session epoch.
   * Returns new epoch, or -1 after teardown
   * / on saturation. Prior pending is
   * discarded and counted as dropped. */
  int64_t beginEpoch() {
    if (tornDown_) return -1;
    if (epoch_ == std::numeric_limits<int64_t>::max())
      return -1;
    dropped_ += static_cast<int64_t>(pending_.size());
    pending_.clear();
    seen_.clear();
    ++epoch_;
    return epoch_;
  }

  void setReady(bool r) { ready_ = r; }
  void setSuspended(bool s) { suspended_ = s; }
  void setDockFocused(bool f) { focused_ = f; }
  bool ready() const { return ready_; }
  int64_t epoch() const { return epoch_; }
  int pending() const {
    return static_cast<int>(pending_.size());
  }

  /* Enqueue one received line. False when
   * torn down, stale epoch, empty group,
   * or duplicate (group,seq). */
  bool enqueue(int64_t epoch, const std::string& group,
               int64_t seq) {
    if (tornDown_ || epoch_ == 0 || group.empty())
      return false;
    if (epoch != epoch_) { ++stale_; return false; }
    for (const auto& s : seen_)
      if (s.group == group && s.seq == seq) {
        ++dup_; return false;
      }
    seen_.push_back({group, seq});
    if (static_cast<int>(pending_.size()) >= kPendingMax) {
      pending_.erase(pending_.begin());
      ++dropped_;
    }
    pending_.push_back({group, seq});
    ++enqueued_;
    return true;
  }

  /* Level-triggered evaluation: pure query,
   * same answer on repeated ticks until
   * the level changes. */
  Plan plan() const {
    Plan p;
    if (tornDown_ || !ready_ || suspended_ ||
        pending_.empty())
      return p;
    p.flushDue = true;
    p.count = pending() < kBatchMax ? pending()
                                    : kBatchMax;
    p.badge = !focused_;
    p.announce = true;
    return p;
  }

  /* Perform one flush batch if due; returns
   * lines moved (0 when not due). Remainder
   * stays due next tick — level persists. */
  int flush(std::vector<Line>* out) {
    Plan p = plan();
    if (!p.flushDue) return 0;
    if (out)
      out->assign(pending_.begin(),
                  pending_.begin() + p.count);
    pending_.erase(pending_.begin(),
                   pending_.begin() + p.count);
    flushed_ += p.count;
    return p.count;
  }

  int64_t enqueued() const { return enqueued_; }
  int64_t flushed() const { return flushed_; }
  int64_t dropped() const { return dropped_; }
  int64_t stale() const { return stale_; }
  int64_t duplicates() const { return dup_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    pending_.clear(); seen_.clear();
    enqueued_ = flushed_ = dropped_ = 0;
    stale_ = dup_ = 0;
    ready_ = suspended_ = false;
    tornDown_ = true;
  }

 private:
  std::vector<Line> pending_;
  std::vector<Line> seen_;
  int64_t epoch_ = 0;
  bool ready_ = false;
  bool suspended_ = false;
  bool focused_ = true;
  bool tornDown_ = false;
  int64_t enqueued_ = 0, flushed_ = 0, dropped_ = 0;
  int64_t stale_ = 0, dup_ = 0;
};

}  // namespace linkpoint::groupflush
