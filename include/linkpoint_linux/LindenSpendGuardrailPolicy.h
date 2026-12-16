/* LindenSpendGuardrailPolicy — mirror cycle 682 (Linux).
 *
 * Origin: Android PR #1245 per-account local L$ ledger with
 * daily / single-payment / rapid-duplicate spend guardrails
 * (landed in the 19c87d5a..ba6ec021 burst), mirrored c681
 * on iOS (b918bb62) and macOS (6812f51c); Linux took Empty
 * Lost and Found that cycle, so the guardrails queued here.
 * Semantics below are the trunk's, verbatim: zero disables
 * a check, daily cap is strict-greater, single threshold
 * is greater-or-equal, duplicate window defaults 60 s and
 * clamps 0..3600, limits clamp to L$ 10,000,000, today
 * outflow is outgoing-only with failed excluded on the
 * local day boundary, duplicate = same UUID or
 * case-insensitive trimmed name plus amount inside the
 * window (most recent wins, future-dated never counts).
 *
 * Defects NOT copied: enforcement is not a UI-only gate —
 * planSend() re-evaluates at dispatch and the send seam is
 * never invoked for a hard block or an unacknowledged soft
 * warning, whatever any window shows; and a duplicate
 * alone never hard-blocks, even in HARD_BLOCK mode.
 *
 * D-C682-1 config + persistence: mode wire names
 *          SOFT_WARNING/HARD_BLOCK, unknown/corrupt falls
 *          back to soft (never a surprise hard block);
 *          trunk JSON keys so a config reads identically
 *          across shells; per-account XDG persistence
 *          ($XDG_CONFIG_HOME/linkpoint/spend-guardrails/
 *          linden_spend_guardrails_v1_<scope>.json, via
 *          QSettings in the Qt shell) with sanitized
 *          scope — one account's caps never read for
 *          another.
 * D-C682-2 evaluator: pure, deterministic; local day via
 *          an explicit UTC-offset parameter (Qt shell
 *          passes QDateTime local offset); saturating
 *          totals; alert lines daily/single/duplicate.
 * D-C682-3 caller/dispatch guard: hard block rejected
 *          before the connected check, send seam never
 *          invoked; soft warning sends only after
 *          acknowledgement of that exact alert signature
 *          (editing amount/target re-arms it); duplicate
 *          detection on by default even with no caps.
 * D-C682-4 consumer: Qt projection (banner, acknowledge
 *          checkbox, Confirm enablement), counters,
 *          status line, teardown refuses work.
 *
 * Qt parameters: desktop multi-window — each payment
 * window owns its draft + acknowledgement signature, the
 * per-account config is shared and re-read at dispatch so
 * a cap tightened in another window applies; keyboard
 * accelerators Alt+A (acknowledge toggle mnemonic) and
 * Ctrl+Return (confirm, still gated by planSend), Esc
 * cancels; AT-SPI label "L$ spend guardrail warning".
 * Qt-free header; Qt6/moc + real base .so ledger feed
 * U-66 pending, labelled. Persisted ledger store + CSV
 * export and a Settings pane for the caps stay queued
 * (evaluation reads session notices; daily totals reset
 * with the session until the ledger store lands). */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::spendguardrail {

inline constexpr int kCycle = 682;
inline constexpr int kDecisions = 4;
inline constexpr int kDefaultDuplicateWindowSeconds = 60;
inline constexpr int kMaxDuplicateWindowSeconds = 3600;
inline constexpr int kMaxLindenLimit = 10000000;
inline const char* kBannerObjectName =
    "payment_spend_guardrail_banner";
inline const char* kAcknowledgeObjectName =
    "payment_spend_guardrail_acknowledge";
inline const char* kStatusKey =
    "shell.payment.spend_guardrail_status";
inline const char* kAcknowledgeAccelerator = "Alt+A";
inline const char* kConfirmAccelerator = "Ctrl+Return";
inline const char* kXdgSubdir = "linkpoint/spend-guardrails";

/* ---- D-C682-1: config + persistence ---- */
enum class Mode { SoftWarning, HardBlock };
inline const char* modeWireName(Mode m) {
  return m == Mode::HardBlock ? "HARD_BLOCK" : "SOFT_WARNING";
}
inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) b++;
  while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
  return s.substr(b, e - b);
}
inline std::string lower(const std::string& s) {
  std::string r = s;
  for (auto& c : r) c = (char)std::tolower((unsigned char)c);
  return r;
}
inline std::string upper(const std::string& s) {
  std::string r = s;
  for (auto& c : r) c = (char)std::toupper((unsigned char)c);
  return r;
}
inline Mode modeFromWireName(const std::string& raw) {
  return upper(trim(raw)) == "HARD_BLOCK" ? Mode::HardBlock
                                          : Mode::SoftWarning;
}

struct Config {
  int dailyCapLinden = 0;
  int singlePaymentThresholdLinden = 0;
  Mode mode = Mode::SoftWarning;
  int duplicateWindowSeconds = kDefaultDuplicateWindowSeconds;
  Config clamped() const {
    Config c;
    c.dailyCapLinden =
        std::min(std::max(dailyCapLinden, 0), kMaxLindenLimit);
    c.singlePaymentThresholdLinden = std::min(
        std::max(singlePaymentThresholdLinden, 0),
        kMaxLindenLimit);
    c.mode = mode;
    c.duplicateWindowSeconds =
        std::min(std::max(duplicateWindowSeconds, 0),
                 kMaxDuplicateWindowSeconds);
    return c;
  }
  bool operator==(const Config& o) const {
    return dailyCapLinden == o.dailyCapLinden &&
           singlePaymentThresholdLinden ==
               o.singlePaymentThresholdLinden &&
           mode == o.mode &&
           duplicateWindowSeconds == o.duplicateWindowSeconds;
  }
};

/* Trunk JSON keys, sorted, clamped before writing. */
inline std::string configToJson(const Config& in) {
  Config c = in.clamped();
  return "{\"daily_cap_linden\":" +
         std::to_string(c.dailyCapLinden) +
         ",\"duplicate_window_seconds\":" +
         std::to_string(c.duplicateWindowSeconds) +
         ",\"mode\":\"" + modeWireName(c.mode) +
         "\",\"single_payment_threshold_linden\":" +
         std::to_string(c.singlePaymentThresholdLinden) + "}";
}
/* Minimal tolerant reader: blank/unparseable -> default;
 * missing duplicate window defaults 60 (trunk optInt),
 * other missing numbers zero (check disabled). */
inline bool jsonInt(const std::string& s, const char* key,
                    int& out) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = s.find(pat);
  if (p == std::string::npos) return false;
  p = s.find(':', p + pat.size());
  if (p == std::string::npos) return false;
  p++;
  while (p < s.size() && std::isspace((unsigned char)s[p])) p++;
  size_t start = p;
  if (p < s.size() && (s[p] == '-' || s[p] == '+')) p++;
  bool digits = false;
  long long v = 0;
  while (p < s.size() && std::isdigit((unsigned char)s[p])) {
    digits = true;
    v = v * 10 + (s[p] - '0');
    if (v > 2000000000LL) v = 2000000000LL;
    p++;
  }
  if (!digits) return false;
  out = (int)(s[start] == '-' ? -v : v);
  return true;
}
inline Config configFromJson(const std::string& raw) {
  Config c;
  if (trim(raw).empty() || raw.find('{') == std::string::npos)
    return c;
  int v;
  if (jsonInt(raw, "daily_cap_linden", v)) c.dailyCapLinden = v;
  if (jsonInt(raw, "single_payment_threshold_linden", v))
    c.singlePaymentThresholdLinden = v;
  if (jsonInt(raw, "duplicate_window_seconds", v))
    c.duplicateWindowSeconds = v;
  size_t p = raw.find("\"mode\"");
  if (p != std::string::npos) {
    size_t q1 = raw.find('"', raw.find(':', p) + 1);
    size_t q2 =
        q1 == std::string::npos ? q1 : raw.find('"', q1 + 1);
    if (q1 != std::string::npos && q2 != std::string::npos)
      c.mode = modeFromWireName(raw.substr(q1 + 1, q2 - q1 - 1));
  }
  return c.clamped();
}

inline std::string sanitizeScope(const std::string& raw) {
  std::string s = lower(trim(raw)), r;
  for (char ch : s) {
    bool ok = (ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '.' ||
              ch == '_' || ch == '-';
    r += ok ? ch : '_';
  }
  return r.empty() ? "default" : r;
}
inline std::string configKey(const std::string& scope) {
  return "linden_spend_guardrails_v1_" + sanitizeScope(scope);
}
/* XDG path the Qt shell resolves via QStandardPaths /
 * QSettings; empty config home falls back to ~/.config. */
inline std::string configPath(const std::string& xdgConfigHome,
                              const std::string& home,
                              const std::string& scope) {
  std::string base = !trim(xdgConfigHome).empty()
                         ? trim(xdgConfigHome)
                         : trim(home) + "/.config";
  while (!base.empty() && base.back() == '/') base.pop_back();
  return base + "/" + kXdgSubdir + "/" + configKey(scope) +
         ".json";
}

/* ---- D-C682-2: evaluator ---- */
enum class Direction { Outgoing, Incoming };
enum class NoticeStatus { Sent, Pending, Failed };
struct Notice {
  Direction direction = Direction::Outgoing;
  NoticeStatus status = NoticeStatus::Sent;
  int amount = 0;
  std::string targetId;   /* UUID text, may be empty */
  std::string targetName;
  std::int64_t timestampMs = 0;
};

inline std::int64_t floorDiv(std::int64_t a, std::int64_t b) {
  std::int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}
inline std::int64_t localDayIndex(std::int64_t ms,
                                  int utcOffsetMinutes) {
  return floorDiv(ms + (std::int64_t)utcOffsetMinutes * 60000,
                  86400000);
}
inline std::int64_t computeTodayOutflow(
    const std::vector<Notice>& notices, std::int64_t nowMs,
    int utcOffsetMinutes) {
  std::int64_t today = localDayIndex(nowMs, utcOffsetMinutes);
  std::int64_t total = 0;
  for (const auto& n : notices) {
    if (n.direction != Direction::Outgoing) continue;
    if (n.status == NoticeStatus::Failed) continue;
    if (localDayIndex(n.timestampMs, utcOffsetMinutes) == today)
      total += std::max(n.amount, 0);
  }
  return total;
}
/* Index of most recent matching duplicate, or -1. */
inline int findRecentDuplicate(
    const std::vector<Notice>& notices,
    const std::string& targetId, const std::string& targetName,
    int amount, int windowSeconds, std::int64_t nowMs) {
  if (windowSeconds <= 0 || amount <= 0) return -1;
  std::int64_t windowMs = (std::int64_t)windowSeconds * 1000;
  std::string cleanName = lower(trim(targetName));
  int best = -1;
  for (size_t i = 0; i < notices.size(); i++) {
    const auto& n = notices[i];
    if (n.direction != Direction::Outgoing) continue;
    if (n.status == NoticeStatus::Failed) continue;
    if (n.amount != amount) continue;
    std::int64_t age = nowMs - n.timestampMs;
    if (age < 0 || age > windowMs) continue;
    bool same = false;
    if (!targetId.empty() && !n.targetId.empty()) {
      same = lower(trim(n.targetId)) == lower(trim(targetId));
    } else if (!cleanName.empty() &&
               !trim(n.targetName).empty()) {
      same = lower(trim(n.targetName)) == cleanName;
    }
    if (!same) continue;
    if (best < 0 ||
        n.timestampMs > notices[(size_t)best].timestampMs)
      best = (int)i;
  }
  return best;
}

struct Evaluation {
  std::int64_t todayOutflowLinden = 0;
  std::int64_t projectedDailyOutflowLinden = 0;
  int dailyCapLinden = 0;
  int singlePaymentThresholdLinden = 0;
  bool exceedsDailyCap = false;
  bool exceedsSinglePaymentThreshold = false;
  int duplicateIndex = -1;
  Mode mode = Mode::SoftWarning;
  /* A duplicate alone never hard-blocks. */
  bool isHardBlocked() const {
    return mode == Mode::HardBlock &&
           (exceedsDailyCap || exceedsSinglePaymentThreshold);
  }
  bool requiresExplicitConfirmation() const {
    return !isHardBlocked() &&
           (exceedsDailyCap || exceedsSinglePaymentThreshold ||
            duplicateIndex >= 0);
  }
  bool hasAnyAlert() const {
    return isHardBlocked() || requiresExplicitConfirmation();
  }
  std::vector<std::string> alertLines(
      const std::vector<Notice>& notices) const {
    std::vector<std::string> lines;
    if (exceedsDailyCap)
      lines.push_back(
          "Daily spend cap: L$ " +
          std::to_string(projectedDailyOutflowLinden) +
          " today would pass your L$ " +
          std::to_string(dailyCapLinden) + " cap (L$ " +
          std::to_string(todayOutflowLinden) +
          " already sent today).");
    if (exceedsSinglePaymentThreshold)
      lines.push_back(
          "Large payment: this reaches your L$ " +
          std::to_string(singlePaymentThresholdLinden) +
          " single-payment threshold.");
    if (duplicateIndex >= 0 &&
        duplicateIndex < (int)notices.size()) {
      const auto& d = notices[(size_t)duplicateIndex];
      lines.push_back("Possible duplicate: L$ " +
                      std::to_string(d.amount) + " to " +
                      d.targetName +
                      " was already sent moments ago.");
    }
    return lines;
  }
};

inline Evaluation evaluate(int amount,
                           const std::string& targetId,
                           const std::string& targetName,
                           const std::vector<Notice>& ledger,
                           const Config& config, bool checkDuplicate,
                           std::int64_t nowMs,
                           int utcOffsetMinutes) {
  Config safe = config.clamped();
  int safeAmount = std::max(amount, 0);
  Evaluation e;
  e.todayOutflowLinden =
      computeTodayOutflow(ledger, nowMs, utcOffsetMinutes);
  e.projectedDailyOutflowLinden =
      e.todayOutflowLinden + safeAmount;
  e.dailyCapLinden = safe.dailyCapLinden;
  e.singlePaymentThresholdLinden =
      safe.singlePaymentThresholdLinden;
  e.exceedsDailyCap = safe.dailyCapLinden > 0 && safeAmount > 0 &&
                      e.projectedDailyOutflowLinden >
                          safe.dailyCapLinden;
  e.exceedsSinglePaymentThreshold =
      safe.singlePaymentThresholdLinden > 0 &&
      safeAmount >= safe.singlePaymentThresholdLinden;
  e.duplicateIndex =
      checkDuplicate
          ? findRecentDuplicate(ledger, targetId, targetName,
                                safeAmount,
                                safe.duplicateWindowSeconds, nowMs)
          : -1;
  e.mode = safe.mode;
  return e;
}

/* ---- D-C682-3: caller / dispatch guard ---- */
/* Acknowledgement binds to this exact alert; editing the
 * amount or target changes it and re-arms the warning. */
inline std::string alertSignature(int amount,
                                  const std::string& targetId,
                                  const std::string& targetName,
                                  const Evaluation& e) {
  return std::to_string(std::max(amount, 0)) + "|" +
         lower(trim(targetId)) + "|" + lower(trim(targetName)) +
         "|" + (e.exceedsDailyCap ? "D" : "-") +
         (e.exceedsSinglePaymentThreshold ? "S" : "-") +
         (e.duplicateIndex >= 0 ? "U" : "-");
}
enum class Outcome {
  Allowed, NeedsAcknowledgement, HardBlocked, NotConnected
};
inline const char* outcomeKey(Outcome o) {
  switch (o) {
    case Outcome::Allowed: return "allowed";
    case Outcome::NeedsAcknowledgement:
      return "needs_acknowledgement";
    case Outcome::HardBlocked: return "hard_blocked";
    case Outcome::NotConnected: return "not_connected";
  }
  return "hard_blocked";
}
struct Plan {
  Outcome outcome = Outcome::HardBlocked;
  bool invokeSend = false; /* send seam may run */
  bool showBanner = false;
  bool isError = true;
  Evaluation evaluation;
  std::string signature;
  std::vector<std::string> alertLines;
};
/* Order: re-evaluate at dispatch (never UI-only), hard
 * block first (even disconnected), then acknowledgement,
 * then connected, then send. Seam never invoked unless
 * Allowed. */
inline Plan planSend(int amount, const std::string& targetId,
                     const std::string& targetName,
                     const std::vector<Notice>& ledger,
                     const Config& config,
                     const std::string& acknowledgedSignature,
                     bool connected, std::int64_t nowMs,
                     int utcOffsetMinutes) {
  Plan p;
  p.evaluation = evaluate(amount, targetId, targetName, ledger,
                          config, true, nowMs, utcOffsetMinutes);
  p.signature =
      alertSignature(amount, targetId, targetName, p.evaluation);
  p.alertLines = p.evaluation.alertLines(ledger);
  p.showBanner = p.evaluation.hasAnyAlert();
  if (p.evaluation.isHardBlocked()) {
    p.outcome = Outcome::HardBlocked;
    return p;
  }
  if (p.evaluation.requiresExplicitConfirmation() &&
      acknowledgedSignature != p.signature) {
    p.outcome = Outcome::NeedsAcknowledgement;
    p.isError = false;
    return p;
  }
  if (!connected) {
    p.outcome = Outcome::NotConnected;
    return p;
  }
  p.outcome = Outcome::Allowed;
  p.invokeSend = true;
  p.isError = false;
  return p;
}

/* ---- D-C682-4: consumer ---- */
struct Projection {
  bool bannerVisible = false;
  bool acknowledgeVisible = false;
  bool confirmEnabled = false;
};
inline Projection project(const Evaluation& e,
                          const std::string& signature,
                          const std::string& acknowledgedSignature,
                          bool draftValid) {
  Projection pr;
  pr.bannerVisible = e.hasAnyAlert();
  pr.acknowledgeVisible = e.requiresExplicitConfirmation();
  pr.confirmEnabled =
      draftValid && !e.isHardBlocked() &&
      (!e.requiresExplicitConfirmation() ||
       acknowledgedSignature == signature);
  return pr;
}
struct Consumer {
  std::uint64_t evaluations = 0, allowed = 0, needsAck = 0,
                hardBlocked = 0, duplicates = 0;
  bool tornDown = false;
  Plan send(int amount, const std::string& targetId,
            const std::string& targetName,
            const std::vector<Notice>& ledger,
            const Config& config,
            const std::string& acknowledgedSignature,
            bool connected, std::int64_t nowMs,
            int utcOffsetMinutes) {
    if (tornDown) return Plan{};
    Plan p = planSend(amount, targetId, targetName, ledger,
                      config, acknowledgedSignature, connected,
                      nowMs, utcOffsetMinutes);
    evaluations++;
    if (p.invokeSend) allowed++;
    if (p.outcome == Outcome::NeedsAcknowledgement) needsAck++;
    if (p.outcome == Outcome::HardBlocked) hardBlocked++;
    if (p.evaluation.duplicateIndex >= 0) duplicates++;
    return p;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) + " evaluations=" +
           std::to_string(evaluations) +
           " allowed=" + std::to_string(allowed) +
           " needs_ack=" + std::to_string(needsAck) +
           " hard_blocked=" + std::to_string(hardBlocked) +
           " duplicates=" + std::to_string(duplicates);
  }
  void teardown() { tornDown = true; }
};

inline bool spendGuardrailOk682() {
  const std::int64_t now = 1700000000000LL;
  std::vector<Notice> ledger = {
      {Direction::Outgoing, NoticeStatus::Sent, 400, "u1",
       "Alice", now - 30000},
      {Direction::Incoming, NoticeStatus::Sent, 9999, "u2",
       "Bob", now - 1000},
      {Direction::Outgoing, NoticeStatus::Failed, 9999, "u1",
       "Alice", now - 1000}};
  Config hard;
  hard.dailyCapLinden = 500;
  hard.mode = Mode::HardBlock;
  auto blocked = planSend(200, "u9", "Carol", ledger, hard, "",
                          false, now, 0);
  Config dupOnly;
  dupOnly.mode = Mode::HardBlock;
  auto dup = planSend(400, "u1", "Alice", ledger, dupOnly, "",
                      true, now, 0);
  auto dupAck = planSend(400, "u1", "Alice", ledger, dupOnly,
                         dup.signature, true, now, 0);
  return blocked.outcome == Outcome::HardBlocked &&
         !blocked.invokeSend &&
         dup.outcome == Outcome::NeedsAcknowledgement &&
         !dup.evaluation.isHardBlocked() && dupAck.invokeSend &&
         configFromJson(configToJson(hard)) == hard.clamped() &&
         sanitizeScope(" Alice Resident! ") == "alice_resident_";
}

}  // namespace linkpoint::spendguardrail
