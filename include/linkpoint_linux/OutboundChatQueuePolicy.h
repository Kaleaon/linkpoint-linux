/* OutboundChatQueuePolicy — mirror cycle 745.
 * Origin: Android 33059635 "Queued chat: only
 * current session may remove entries; toast test
 * clock" (Android d2f6a13b..33059635 = 1c/4f;
 * Apple 24bfdda7..a11b8a61 alert event cue
 * queued next), translated to Linux parameters:
 * Qt6 desktop, mouse+keyboard, multi-window
 * panes over the base linuxX64/linuxArm64 C ABI.
 * No protocol behaviour invented: entries and
 * session identity arrive from base; this only
 * governs which queued entries a flush may send,
 * defer or discard.
 *
 * D-C745-1 unknown scope defers, never discards:
 *   only a KNOWN current grid/account can
 *   mismatch an entry. A scoped entry flushed
 *   while current scope is still unknown (flush
 *   racing teardown/reconnect, identity cleared)
 *   stays PENDING and is counted deferred; once
 *   the reconnected identity is known the same
 *   entry flushes. An unscoped entry flushed
 *   into a known scope IS discarded — it cannot
 *   be proven to belong to that session.
 * D-C745-2 flush only on a connected session:
 *   a flush triggered by a stale collector
 *   emission when no longer CONNECTED defers
 *   every pending entry and removes nothing;
 *   the next CONNECTED flush re-triggers. Local
 *   chat carrying a region defers while the
 *   current region is unknown (handshake not
 *   done) and is discarded only on a known
 *   different region. Strict FIFO; a failed
 *   send stops the flush, remainder deferred.
 * D-C745-3 superseded disconnect: a DISCONNECTED
 *   emission arriving after a new session is
 *   already connecting/connected is superseded
 *   — it must not drain the queue the new
 *   session will flush nor start a competing
 *   auto-reconnect, and counts as will-reconnect
 *   for power/wifi lock purposes. Genuine
 *   disconnects keep the existing gates (was
 *   connected, user wants connected, auto-
 *   reconnect on, not logout, not kick).
 * D-C745-4 consumer: bounded queue, duplicate
 *   ids refused, expiry only under a caller-
 *   supplied TTL; Qt objectName + localization
 *   KEY only, polite AT-SPI pending-count
 *   announce, no focus steal, Enter/Esc stay
 *   with the composer; counters sent/deferred/
 *   discarded; teardown clears and refuses.
 * Defects not copied: unknown-scope-as-mismatch
 * discarding scoped entries; stale-collector
 * flush draining on a dead session; superseded
 * disconnect draining the queue or starting a
 * competing reconnect; unscoped entry sent into
 * a known session; region-unknown local chat
 * sent or discarded instead of deferred.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace linkpoint::outboundchat {

inline constexpr int kCycle = 745;
inline constexpr int kDecisions = 4;
inline constexpr int kQueueMax = 256;
inline constexpr const char* kStatusObjectName =
    "outbound_chat_queue_status";
inline constexpr const char* kStatusKey =
    "shell.chat.outbound_queue_status";

inline std::string normalizeGridKey(std::string s) {
  std::string out;
  for (char c : s)
    if (!std::isspace(static_cast<unsigned char>(c)))
      out += static_cast<char>(
          std::tolower(static_cast<unsigned char>(c)));
  return out;
}

struct Entry {
  std::string id;
  std::string text;
  std::string gridKey;    /* empty = unscoped */
  std::string accountId;  /* empty = unscoped */
  std::string regionName; /* local chat only */
  bool localChat = false;
  int64_t enqueuedMs = 0;
};

struct Report {
  std::vector<std::string> sentIds;
  std::vector<std::string> discardedScopeIds;
  std::vector<std::string> discardedRegionIds;
  std::vector<std::string> expiredIds;
  int deferred = 0;
};

struct DisconnectPlan {
  bool superseded = false;
  bool willAutoReconnect = false;
  bool startReconnect = false;
  bool drainQueue = false;
};

/* D-C745-3: pure decision for a DISCONNECTED
 * emission, mirroring Android ViewerHost. */
inline DisconnectPlan disconnectPlan(
    bool currentStateDisconnected, bool wasConnected,
    bool userWantsConnected, bool autoReconnect,
    bool userInitiatedLogout, bool lastDisconnectKick,
    bool reconnectAlreadyScheduled, bool canStart) {
  DisconnectPlan p;
  p.superseded = !currentStateDisconnected;
  const bool gates = userWantsConnected && autoReconnect &&
                     !userInitiatedLogout &&
                     !lastDisconnectKick;
  const bool scheduled =
      !p.superseded && reconnectAlreadyScheduled && gates;
  p.startReconnect = !p.superseded && wasConnected &&
                     gates && canStart;
  p.willAutoReconnect =
      p.superseded || scheduled || p.startReconnect;
  p.drainQueue = !p.superseded && !p.willAutoReconnect;
  return p;
}

inline bool outboundChatOk745() {
  return kCycle == 745 && kDecisions == 4 &&
         kQueueMax > 0;
}

class Policy {
 public:
  explicit Policy(int64_t ttlMs = 0) : ttlMs_(ttlMs) {}

  bool enqueue(const Entry& e) {
    if (tornDown_ || e.id.empty() || e.text.empty())
      return false;
    if (static_cast<int>(entries_.size()) >= kQueueMax)
      return false;
    for (const auto& x : entries_)
      if (x.id == e.id) return false;
    entries_.push_back(e);
    return true;
  }

  /* D-C745-1/2. sender returns true iff sent. */
  Report flush(bool connected,
               const std::string& currentGridKey,
               const std::string& currentAccountId,
               const std::string& currentRegion,
               int64_t nowMs,
               const std::function<bool(const Entry&)>&
                   sender) {
    Report r;
    if (tornDown_) return r;
    if (!connected) {
      r.deferred = pending();
      deferred_ += r.deferred;
      ++deferredFlushes_;
      return r;
    }
    const std::string grid =
        normalizeGridKey(currentGridKey);
    std::vector<Entry> keep;
    bool stopped = false;
    for (const auto& e : entries_) {
      if (stopped) { keep.push_back(e); ++r.deferred; continue; }
      if (ttlMs_ > 0 && nowMs - e.enqueuedMs > ttlMs_) {
        r.expiredIds.push_back(e.id);
        continue;
      }
      if (scopeUnknownFor(e, grid, currentAccountId)) {
        keep.push_back(e); ++r.deferred; continue;
      }
      if (scopeMismatch(e, grid, currentAccountId)) {
        r.discardedScopeIds.push_back(e.id);
        continue;
      }
      if (e.localChat && !e.regionName.empty()) {
        if (currentRegion.empty()) {
          keep.push_back(e); ++r.deferred; continue;
        }
        if (e.regionName != currentRegion) {
          r.discardedRegionIds.push_back(e.id);
          continue;
        }
      }
      if (sender && sender(e)) {
        r.sentIds.push_back(e.id);
      } else {
        keep.push_back(e); ++r.deferred;
        stopped = true; /* strict FIFO */
      }
    }
    entries_ = keep;
    sent_ += static_cast<int64_t>(r.sentIds.size());
    deferred_ += r.deferred;
    discarded_ += static_cast<int64_t>(
        r.discardedScopeIds.size() +
        r.discardedRegionIds.size() +
        r.expiredIds.size());
    return r;
  }

  int pending() const {
    return static_cast<int>(entries_.size());
  }
  int64_t sent() const { return sent_; }
  int64_t deferred() const { return deferred_; }
  int64_t discarded() const { return discarded_; }
  int64_t deferredFlushes() const {
    return deferredFlushes_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    entries_.clear();
    sent_ = deferred_ = discarded_ = deferredFlushes_ = 0;
    tornDown_ = true;
  }

 private:
  static bool scopeUnknownFor(const Entry& e,
                              const std::string& grid,
                              const std::string& account) {
    return (!normalizeGridKey(e.gridKey).empty() &&
            grid.empty()) ||
           (!e.accountId.empty() && account.empty());
  }
  static bool scopeMismatch(const Entry& e,
                            const std::string& grid,
                            const std::string& account) {
    if (!grid.empty() &&
        normalizeGridKey(e.gridKey) != grid)
      return true;
    if (!account.empty() && e.accountId != account)
      return true;
    return false;
  }

  std::vector<Entry> entries_;
  int64_t ttlMs_;
  bool tornDown_ = false;
  int64_t sent_ = 0, deferred_ = 0, discarded_ = 0;
  int64_t deferredFlushes_ = 0;
};

}  // namespace linkpoint::outboundchat
