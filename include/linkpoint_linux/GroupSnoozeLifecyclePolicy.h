/* GroupSnoozeLifecyclePolicy.h — mirror cycle 670.
 * Origin: queued parity, next cue-site/snooze
 * consumer slice after c669
 * GroupSnoozeConsumerPolicy (b93bb83a+1f99674c).
 * Audit gaps in c669: pruneExpired returns a bare
 * count — which groups expired is unknown, no
 * persist plan follows a prune (stale entries stay
 * in the XDG file until the next snooze verb), no
 * next-expiry wake is scheduled for a QTimer, and
 * raw unread hidden by a snooze resurfaces
 * silently with no cue decision. There is also no
 * snooze-menu projection (enabled/checked/
 * remaining) and no atomic-write consumer for the
 * persist plan (failure retention, retry, and a
 * newer plan superseding an in-flight write are
 * undefined). This is that lifecycle layer in
 * Linux desktop parameters: Qt-free policy over
 * the c669 consumer, QTimer/QMenu/QSaveFile are
 * the intended Qt call sites. Base .so group-chat
 * feed + Qt group panel are U-66 pending —
 * constructed in main, not faked as live. Qt6/moc
 * compile pending, labelled; arm64 CI pending.
 * Never invent protocol behaviour. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "linkpoint_linux/GroupSnoozeConsumerPolicy.h"
#include "linkpoint_linux/UiAudioCuePolicy.h"

namespace linkpoint::groupsnoozelifecycle {

namespace gsc = linkpoint::groupsnoozeconsumer;
namespace ua = linkpoint::uiaudiocue;

inline constexpr int kCycle = 670;
inline constexpr int kDecisions = 4;
/* A wake is re-armed at most hourly so a wall
 * clock change (NTP step, suspend/resume, DST is
 * irrelevant to epoch ms) is noticed within the
 * hour instead of sleeping past an expiry; the
 * delay also stays far inside QTimer's int range. */
inline constexpr int64_t kMaxWakeDelayMs =
    gsc::kOneHourMs;
inline constexpr int64_t kRetryBaseDelayMs = 1000;
inline constexpr int64_t kRetryMaxDelayMs = 60000;
inline constexpr const char* kMenuObjectName =
    "group_snooze_menu";
inline constexpr const char* kUnsnoozeObjectName =
    "group_snooze_unsnooze_action";

/* D-C670-1 expiry tick. One tick at `nowMs`
 * prunes every expired timed snooze exactly once
 * and reports WHICH groups expired (earliest
 * expiry first, id tie-break), how much raw
 * unread each resurfaces (raw kept while snoozed
 * becomes visible again), and a persist plan when
 * the map changed AND an account is bound — the
 * pruned state reaches disk without waiting for
 * the next snooze verb. The next wake is the
 * earliest live timed expiry; indefinite-only or
 * empty means no timer at all. A resurfaced
 * unread raises exactly one ToggleOn cue (the
 * rising direction, c667); a silent expiry with
 * nothing resurfaced cues nothing — expiry alone
 * never nags. A second tick at the same instant
 * expires nothing and cues nothing. */
enum class TickVerdict {
  Expired,
  NothingExpired,
  ClockWentBackwards,
};

struct TickPlan {
  TickVerdict verdict = TickVerdict::NothingExpired;
  std::vector<std::string> expiredGroups;
  int64_t resurfacedUnread = 0;
  int64_t groupsWithResurfaced = 0;
  bool persist = false;
  std::string persistText;
  bool hasWake = false;
  int64_t nextWakeMs = 0;
  int64_t wakeDelayMs = 0;
  ua::Cue cue = ua::Cue::None;
};

/* Entries of the consumer, via its own serialised
 * form — the c669 map stays encapsulated. */
inline std::vector<std::pair<std::string, int64_t>>
entriesOf(const gsc::Consumer& consumer) {
  return gsc::parseSnoozes(consumer.serialize());
}

inline void fillWake(TickPlan& plan,
                     const gsc::Consumer& consumer,
                     int64_t nowMs) {
  bool found = false;
  int64_t earliest = 0;
  for (const auto& entry : entriesOf(consumer)) {
    if (entry.second == gsc::kIndefiniteMs) continue;
    if (!gsc::isLive(entry.second, nowMs)) continue;
    if (!found || entry.second < earliest) {
      earliest = entry.second;
      found = true;
    }
  }
  plan.hasWake = found;
  if (found) {
    plan.nextWakeMs = earliest;
    const int64_t delay = earliest - nowMs;
    plan.wakeDelayMs =
        delay > kMaxWakeDelayMs ? kMaxWakeDelayMs
                                : delay;
  }
}

/* D-C670-2 snooze-menu projection. For one group
 * at one instant: whether the 1h/8h/indefinite
 * items and the unsnooze item are enabled, which
 * remaining bucket the status line shows, and the
 * catalogue keys — never a hard-coded label.
 * Snooze items need a bound account and a valid
 * group id (an unbound verb would never persist,
 * c669 D3, so the menu must not offer it);
 * unsnooze is enabled exactly while snoozed.
 * Remaining buckets are honest about elapsed
 * time: a 1h snooze 30 minutes in is UnderHour,
 * never still labelled "1 hour". An expired-but-
 * unpruned entry projects as not snoozed. */
enum class RemainingBucket {
  NotSnoozed,
  UnderHour,
  UnderEightHours,
  OverEightHours,
  Indefinite,
};

struct MenuPlan {
  bool validGroup = false;
  bool snoozeItemsEnabled = false;
  bool unsnoozeEnabled = false;
  bool snoozed = false;
  RemainingBucket bucket = RemainingBucket::NotSnoozed;
  int64_t remainingMs = 0;
  const char* statusKey = "group.snooze.status.none";
};

inline MenuPlan menuPlan(const gsc::Consumer& consumer,
                         const std::string& groupId,
                         int64_t nowMs) {
  MenuPlan plan;
  plan.validGroup = gsc::isGroupId(groupId);
  if (!plan.validGroup) return plan;
  plan.snoozeItemsEnabled = consumer.bound();
  for (const auto& entry : entriesOf(consumer)) {
    if (entry.first != groupId) continue;
    if (!gsc::isLive(entry.second, nowMs)) break;
    plan.snoozed = true;
    plan.unsnoozeEnabled = true;
    if (entry.second == gsc::kIndefiniteMs) {
      plan.bucket = RemainingBucket::Indefinite;
      plan.statusKey = "group.snooze.status.indefinite";
    } else {
      plan.remainingMs = entry.second - nowMs;
      if (plan.remainingMs <= gsc::kOneHourMs) {
        plan.bucket = RemainingBucket::UnderHour;
        plan.statusKey = "group.snooze.status.under_hour";
      } else if (plan.remainingMs <=
                 gsc::kEightHoursMs) {
        plan.bucket = RemainingBucket::UnderEightHours;
        plan.statusKey =
            "group.snooze.status.under_eight_hours";
      } else {
        plan.bucket = RemainingBucket::OverEightHours;
        plan.statusKey =
            "group.snooze.status.over_eight_hours";
      }
    }
    break;
  }
  return plan;
}

/* D-C670-3 atomic persist writer. The per-account
 * file follows the existing lp_chat_snooze_*
 * contract path ($XDG_CONFIG_HOME/linkpoint/
 * linkpoint-group-snooze-<safe>.properties, safe
 * = gridKey + "-" + username with bytes outside
 * [A-Za-z0-9_.-] replaced by '_'); an empty grid
 * key or name refuses, never a default account
 * file. Writes are temp-file-in-same-directory +
 * fsync + rename (QSaveFile in Qt parameters), so
 * a crash mid-write never tears the file. A newer
 * queued text supersedes an older pending one —
 * only the latest state is ever written — and a
 * completion for a superseded generation mutates
 * nothing. Failure retains the pending text with
 * capped exponential retry backoff; success
 * clears it and resets the retry count. */
inline std::string snoozeFileName(
    const std::string& gridKey,
    const std::string& name) {
  if (gridKey.empty() || name.empty()) return "";
  std::string safe = gridKey + "-" + name;
  for (char& c : safe) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '.' || c == '-';
    if (!ok) c = '_';
  }
  return "linkpoint-group-snooze-" + safe +
         ".properties";
}

struct WritePlan {
  bool write = false;
  uint64_t generation = 0;
  std::string text;
  bool tempInSameDirectory = true;
  bool fsyncBeforeRename = true;
};

class PersistWriter {
 public:
  uint64_t queued = 0;
  uint64_t superseded = 0;
  uint64_t failures = 0;
  uint64_t written = 0;

  /* Queue the latest persist text; returns its
   * generation. Empty text is refused (a persist
   * plan always carries at least the v1 header). */
  uint64_t queue(const std::string& text) {
    if (text.empty()) return 0;
    if (pending_) ++superseded;
    pending_ = true;
    text_ = text;
    ++queued;
    return ++generation_;
  }

  bool pending() const { return pending_; }
  uint64_t generation() const { return generation_; }
  int retryCount() const { return retries_; }

  int64_t retryDelayMs() const {
    int64_t delay = kRetryBaseDelayMs;
    for (int i = 0; i < retries_; ++i) {
      delay *= 2;
      if (delay >= kRetryMaxDelayMs)
        return kRetryMaxDelayMs;
    }
    return delay;
  }

  WritePlan beginWrite() const {
    WritePlan plan;
    if (!pending_) return plan;
    plan.write = true;
    plan.generation = generation_;
    plan.text = text_;
    return plan;
  }

  /* Complete the write of `generation`. A stale
   * generation (superseded while writing) is
   * ignored entirely: its success must not clear
   * the newer pending text, its failure must not
   * count against it. */
  bool complete(uint64_t generation, bool success) {
    if (!pending_ || generation != generation_)
      return false;
    if (success) {
      pending_ = false;
      text_.clear();
      retries_ = 0;
      ++written;
    } else {
      ++retries_;
      ++failures;
    }
    return true;
  }

  void teardown() {
    pending_ = false;
    text_.clear();
    retries_ = 0;
  }

 private:
  bool pending_ = false;
  std::string text_;
  uint64_t generation_ = 0;
  int retries_ = 0;
};

/* D-C670-4 lifecycle aggregate. Owns the c669
 * consumer and the persist writer; snooze/
 * unsnooze verbs forward to c669 and queue their
 * persist plan, tick() prunes + queues + cues as
 * D1. A tick whose clock went backwards since
 * the last tick prunes nothing and cues nothing
 * (a stepped-back clock must not resurrect or
 * mass-expire); it only re-arms the wake. The
 * first tick is never backwards. Teardown clears
 * consumer and writer, persisting nothing. */
class Lifecycle {
 public:
  gsc::Consumer consumer;
  PersistWriter writer;
  uint64_t ticks = 0;
  uint64_t expiredTotal = 0;
  uint64_t cuesRaised = 0;

  gsc::SnoozePlan snooze(const std::string& groupId,
                         int64_t durationMs,
                         int64_t nowMs) {
    auto plan = consumer.snooze(groupId, durationMs,
                                nowMs);
    if (plan.persist) writer.queue(plan.persistText);
    return plan;
  }

  gsc::SnoozePlan unsnooze(const std::string& groupId) {
    auto plan = consumer.unsnooze(groupId);
    if (plan.persist) writer.queue(plan.persistText);
    return plan;
  }

  TickPlan tick(int64_t nowMs) {
    ++ticks;
    TickPlan plan;
    if (hasTicked_ && nowMs < lastTickMs_) {
      plan.verdict = TickVerdict::ClockWentBackwards;
      fillWake(plan, consumer, nowMs);
      return plan;
    }
    hasTicked_ = true;
    lastTickMs_ = nowMs;
    std::vector<std::pair<std::string, int64_t>> expired;
    for (const auto& entry : entriesOf(consumer)) {
      if (entry.second != gsc::kIndefiniteMs &&
          !gsc::isLive(entry.second, nowMs))
        expired.push_back(entry);
    }
    std::sort(expired.begin(), expired.end(),
              [](const auto& a, const auto& b) {
                if (a.second != b.second)
                  return a.second < b.second;
                return a.first < b.first;
              });
    for (const auto& entry : expired) {
      plan.expiredGroups.push_back(entry.first);
      const int64_t raw = consumer.rawUnread(entry.first);
      if (raw > 0) {
        plan.resurfacedUnread += raw;
        ++plan.groupsWithResurfaced;
      }
    }
    if (!expired.empty()) {
      consumer.pruneExpired(nowMs);
      expiredTotal += expired.size();
      plan.verdict = TickVerdict::Expired;
      plan.persist = consumer.bound();
      if (plan.persist) {
        plan.persistText = consumer.serialize();
        writer.queue(plan.persistText);
      }
      if (plan.resurfacedUnread > 0) {
        plan.cue = ua::Cue::ToggleOn;
        ++cuesRaised;
      }
    }
    fillWake(plan, consumer, nowMs);
    return plan;
  }

  void teardown() {
    consumer.teardown();
    writer.teardown();
    hasTicked_ = false;
    lastTickMs_ = 0;
  }

 private:
  bool hasTicked_ = false;
  int64_t lastTickMs_ = 0;
};

inline bool groupSnoozeLifecycleOk670() {
  const std::string group =
      "11111111-2222-3333-4444-555555555555";
  Lifecycle life;
  if (!life.consumer.bindAccount(
          "grid", "Avatar",
          std::string(gsc::kHeader) + "\n", 1000))
    return false;
  life.consumer.ingest(1, group, false, false, 1000);
  const auto snoozed =
      life.snooze(group, gsc::kOneHourMs, 1000);
  const auto before =
      life.tick(1000 + gsc::kOneHourMs - 1);
  const auto at = life.tick(1000 + gsc::kOneHourMs);
  const auto again = life.tick(1000 + gsc::kOneHourMs);
  return snoozed.persist && life.writer.pending() &&
         before.verdict ==
             TickVerdict::NothingExpired &&
         before.hasWake && before.wakeDelayMs == 1 &&
         at.verdict == TickVerdict::Expired &&
         at.expiredGroups.size() == 1 &&
         at.resurfacedUnread == 1 &&
         at.cue == ua::Cue::ToggleOn && at.persist &&
         !at.hasWake &&
         again.verdict ==
             TickVerdict::NothingExpired &&
         again.cue == ua::Cue::None &&
         life.consumer.snoozeCount() == 0;
}

}  // namespace linkpoint::groupsnoozelifecycle
