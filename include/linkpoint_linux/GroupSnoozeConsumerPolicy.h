/* GroupSnoozeConsumerPolicy.h — mirror cycle 669.
 * Origin: Apple ffed02da..d03a3008, one commit
 * (d03a3008 "ungate group snooze, gate UIKit key
 * capture, SwiftFormat wrap"). Genuine contract:
 * the group-snooze cluster is not platform-gated
 * — per-account load + pruneExpired on account
 * bind, isGroupSnoozed consulted by BOTH unread
 * paths (new-entry increment and visible count),
 * snooze/unsnooze persist per account. The UIKit
 * key-capture gate and the SwiftFormat wrap are
 * Apple-internal, nothing to mirror.
 * Linux audit: the lp_chat_snooze_* ABI contract
 * existed, but no consumer in src/ at all — no
 * account bind, no unread suppression, nothing
 * persisted. This is that consumer in Linux
 * desktop parameters: Qt-free policy, XDG
 * per-account v1 properties text (the existing
 * contract format), transcript always delivered
 * (snooze silences unread/notification surfaces,
 * never the chat itself). Base .so group-chat
 * feed + Qt group panel are U-66 pending —
 * constructed in main, not faked as live; no
 * live traffic yet. Qt6/moc compile pending,
 * labelled; arm64 CI pending. Never invent
 * protocol behaviour. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::groupsnoozeconsumer {

inline constexpr int kCycle = 669;
inline constexpr int kDecisions = 4;
/* Catznip durations, pinned by the existing ABI
 * contract (LP_CHAT_SNOOZE_*): 1h, 8h, indefinite. */
inline constexpr int64_t kOneHourMs = 3600000LL;
inline constexpr int64_t kEightHoursMs = 28800000LL;
inline constexpr int64_t kIndefiniteMs =
    std::numeric_limits<int64_t>::max();
inline constexpr const char* kHeader =
    "# linkpoint-group-snooze v1";

/* A group id is a canonical UUID string; anything
 * else never enters the map (parse skips it, the
 * verbs refuse it — never a default group). */
inline bool isGroupId(const std::string& id) {
  if (id.size() != 36) return false;
  for (std::size_t i = 0; i < id.size(); ++i) {
    const char c = id[i];
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (c != '-') return false;
    } else {
      const bool hex = (c >= '0' && c <= '9') ||
                       (c >= 'a' && c <= 'f') ||
                       (c >= 'A' && c <= 'F');
      if (!hex) return false;
    }
  }
  return true;
}

/* D-C669-1 account bind + load/prune. Binding an
 * account resets unread counts and the entry
 * cursor, loads the persisted v1 text fail-open
 * (corrupt lines skipped, never a partial guess
 * at a value) and prunes expired timed snoozes;
 * indefinite entries survive. Rebinding the same
 * account is a fresh load, not a merge. An empty
 * grid key or name refuses the bind and changes
 * nothing. Serialisation is sorted by group id;
 * a duplicate id keeps its first position in
 * parse order and takes the LAST value. */
inline std::vector<std::pair<std::string, int64_t>>
parseSnoozes(const std::string& text) {
  std::vector<std::pair<std::string, int64_t>> out;
  std::size_t pos = 0;
  while (pos <= text.size()) {
    const std::size_t nl = text.find('\n', pos);
    const std::string line = text.substr(
        pos, nl == std::string::npos ? std::string::npos
                                     : nl - pos);
    pos = nl == std::string::npos ? text.size() + 1
                                  : nl + 1;
    if (line.empty() || line[0] == '#') continue;
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string id = line.substr(0, eq);
    const std::string val = line.substr(eq + 1);
    if (!isGroupId(id) || val.empty()) continue;
    int64_t until = 0;
    bool ok = true;
    std::size_t i = 0;
    const bool neg = val[0] == '-';
    if (neg) i = 1;
    if (i >= val.size()) ok = false;
    for (; ok && i < val.size(); ++i) {
      if (val[i] < '0' || val[i] > '9') { ok = false; break; }
      const int digit = val[i] - '0';
      if (until > (std::numeric_limits<int64_t>::max() -
                   digit) / 10) { ok = false; break; }
      until = until * 10 + digit;
    }
    if (!ok) continue;
    if (neg) until = -until;
    bool found = false;
    for (auto& entry : out) {
      if (entry.first == id) {
        entry.second = until; /* last value wins */
        found = true;
        break;
      }
    }
    if (!found) out.emplace_back(id, until);
  }
  return out;
}

inline std::string serializeSnoozes(
    std::vector<std::pair<std::string, int64_t>> entries) {
  std::sort(entries.begin(), entries.end(),
            [](const auto& a, const auto& b) {
              return a.first < b.first;
            });
  std::string out = kHeader;
  out += '\n';
  for (const auto& entry : entries) {
    out += entry.first;
    out += '=';
    out += std::to_string(entry.second);
    out += '\n';
  }
  return out;
}

/* Live while now < until, dead AT the expiry
 * instant; indefinite never expires. */
inline bool isLive(int64_t untilMs, int64_t nowMs) {
  return untilMs == kIndefiniteMs || nowMs < untilMs;
}

/* D-C669-2 unread suppression. A new group entry
 * raises unread only when it is incoming, not
 * history, and its group is not snoozed at that
 * instant; the transcript entry is ALWAYS
 * delivered. The entry cursor is monotonic:
 * duplicate or out-of-order ids are delivered
 * but never re-counted. The visible count is
 * the raw count, or zero while snoozed; a
 * negative raw count clamps to zero. */
enum class IngestVerdict {
  Counted,
  SuppressedSnoozed,
  SuppressedOutgoing,
  SuppressedHistory,
  DuplicateOrStale,
  InvalidGroup,
};

struct IngestPlan {
  IngestVerdict verdict = IngestVerdict::InvalidGroup;
  bool deliverToTranscript = true;
  bool raisedUnread = false;
};

/* D-C669-3 snooze/unsnooze verbs. Only the three
 * pinned durations are accepted; anything else
 * (zero, negative, arbitrary) is refused, never
 * rounded to a neighbour. Re-snoozing a group
 * replaces its expiry — one entry, never a
 * duplicate. Unsnoozing an unsnoozed group is a
 * no-op. A persist plan (the full v1 text) is
 * produced only when the map actually changed
 * AND an account is bound; unbound changes are
 * kept in memory and never written anywhere. */
enum class SnoozeVerdict {
  Snoozed,
  Unsnoozed,
  AlreadyUnsnoozed,
  InvalidGroup,
  InvalidDuration,
};

struct SnoozePlan {
  SnoozeVerdict verdict = SnoozeVerdict::InvalidGroup;
  bool changed = false;
  bool persist = false;
  std::string persistText;
  int64_t untilMs = 0;
};

/* D-C669-4 consumer aggregate. Owns the snooze
 * map, raw unread counts, entry cursor and the
 * bound account; counters distinguish counted,
 * snooze-suppressed and stale entries. Teardown
 * unbinds and clears everything, persisting
 * nothing. */
class Consumer {
 public:
  uint64_t counted = 0;
  uint64_t suppressedSnoozed = 0;
  uint64_t stale = 0;

  bool bindAccount(const std::string& gridKey,
                   const std::string& name,
                   const std::string& persistedText,
                   int64_t nowMs) {
    if (gridKey.empty() || name.empty()) return false;
    gridKey_ = gridKey;
    name_ = name;
    unread_.clear();
    cursor_ = 0;
    snoozes_.clear();
    for (const auto& entry : parseSnoozes(persistedText)) {
      if (isLive(entry.second, nowMs))
        snoozes_[entry.first] = entry.second;
    }
    return true;
  }

  bool bound() const { return !name_.empty(); }
  const std::string& accountName() const { return name_; }
  std::size_t snoozeCount() const { return snoozes_.size(); }

  bool isGroupSnoozed(const std::string& groupId,
                      int64_t nowMs) const {
    const auto it = snoozes_.find(groupId);
    return it != snoozes_.end() && isLive(it->second, nowMs);
  }

  IngestPlan ingest(int64_t entryId,
                    const std::string& groupId,
                    bool outgoing, bool history,
                    int64_t nowMs) {
    IngestPlan plan;
    if (!isGroupId(groupId)) {
      plan.verdict = IngestVerdict::InvalidGroup;
      return plan;
    }
    if (entryId <= cursor_) {
      plan.verdict = IngestVerdict::DuplicateOrStale;
      ++stale;
      return plan;
    }
    cursor_ = entryId;
    if (outgoing) {
      plan.verdict = IngestVerdict::SuppressedOutgoing;
      return plan;
    }
    if (history) {
      plan.verdict = IngestVerdict::SuppressedHistory;
      return plan;
    }
    if (isGroupSnoozed(groupId, nowMs)) {
      plan.verdict = IngestVerdict::SuppressedSnoozed;
      ++suppressedSnoozed;
      return plan;
    }
    plan.verdict = IngestVerdict::Counted;
    plan.raisedUnread = true;
    ++unread_[groupId];
    ++counted;
    return plan;
  }

  int64_t rawUnread(const std::string& groupId) const {
    const auto it = unread_.find(groupId);
    return it == unread_.end() ? 0 : it->second;
  }

  int64_t visibleUnread(const std::string& groupId,
                        int64_t nowMs) const {
    if (isGroupSnoozed(groupId, nowMs)) return 0;
    const int64_t raw = rawUnread(groupId);
    return raw < 0 ? 0 : raw;
  }

  void markRead(const std::string& groupId) {
    unread_.erase(groupId);
  }

  SnoozePlan snooze(const std::string& groupId,
                    int64_t durationMs, int64_t nowMs) {
    SnoozePlan plan;
    if (!isGroupId(groupId)) {
      plan.verdict = SnoozeVerdict::InvalidGroup;
      return plan;
    }
    int64_t until = 0;
    if (durationMs == kIndefiniteMs) {
      until = kIndefiniteMs;
    } else if (durationMs == kOneHourMs ||
               durationMs == kEightHoursMs) {
      /* Saturate, never overflow-wrap into the past. */
      until = nowMs > kIndefiniteMs - durationMs
                  ? kIndefiniteMs
                  : nowMs + durationMs;
    } else {
      plan.verdict = SnoozeVerdict::InvalidDuration;
      return plan;
    }
    plan.verdict = SnoozeVerdict::Snoozed;
    plan.untilMs = until;
    const auto it = snoozes_.find(groupId);
    plan.changed = it == snoozes_.end() ||
                   it->second != until;
    snoozes_[groupId] = until;
    fillPersist(plan);
    return plan;
  }

  SnoozePlan unsnooze(const std::string& groupId) {
    SnoozePlan plan;
    if (!isGroupId(groupId)) {
      plan.verdict = SnoozeVerdict::InvalidGroup;
      return plan;
    }
    if (snoozes_.erase(groupId) == 0) {
      plan.verdict = SnoozeVerdict::AlreadyUnsnoozed;
      return plan;
    }
    plan.verdict = SnoozeVerdict::Unsnoozed;
    plan.changed = true;
    fillPersist(plan);
    return plan;
  }

  /* Drop expired timed entries; returns how many
   * were pruned. Indefinite entries stay. */
  std::size_t pruneExpired(int64_t nowMs) {
    std::size_t dropped = 0;
    for (auto it = snoozes_.begin();
         it != snoozes_.end();) {
      if (!isLive(it->second, nowMs)) {
        it = snoozes_.erase(it);
        ++dropped;
      } else {
        ++it;
      }
    }
    return dropped;
  }

  std::string serialize() const {
    return serializeSnoozes(
        {snoozes_.begin(), snoozes_.end()});
  }

  void teardown() {
    gridKey_.clear();
    name_.clear();
    snoozes_.clear();
    unread_.clear();
    cursor_ = 0;
  }

 private:
  void fillPersist(SnoozePlan& plan) const {
    plan.persist = plan.changed && bound();
    if (plan.persist) plan.persistText = serialize();
  }

  std::string gridKey_;
  std::string name_;
  std::map<std::string, int64_t> snoozes_;
  std::map<std::string, int64_t> unread_;
  int64_t cursor_ = 0;
};

inline bool groupSnoozeConsumerOk669() {
  const std::string group =
      "11111111-2222-3333-4444-555555555555";
  Consumer consumer;
  if (!consumer.bindAccount("grid", "Avatar",
                            std::string(kHeader) + "\n",
                            1000))
    return false;
  const auto first =
      consumer.ingest(1, group, false, false, 1000);
  const auto plan =
      consumer.snooze(group, kOneHourMs, 1000);
  const auto second =
      consumer.ingest(2, group, false, false, 2000);
  const auto dup =
      consumer.ingest(2, group, false, false, 2000);
  return first.raisedUnread && plan.persist &&
         plan.untilMs == 1000 + kOneHourMs &&
         second.verdict ==
             IngestVerdict::SuppressedSnoozed &&
         second.deliverToTranscript &&
         dup.verdict ==
             IngestVerdict::DuplicateOrStale &&
         consumer.rawUnread(group) == 1 &&
         consumer.visibleUnread(group, 2000) == 0 &&
         consumer.visibleUnread(
             group, 1000 + kOneHourMs) == 1;
}

}  // namespace linkpoint::groupsnoozeconsumer
