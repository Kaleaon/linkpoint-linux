/* LindenLedgerStorePolicy — mirror cycle 684 (Linux).
 *
 * Queued parity following c682/c683 spend guardrails
 * (debef740 + 83457db6): the guardrail evaluator read
 * session notices only, so daily totals reset with the
 * session and the caps had no Settings consumer. This
 * slice lands the persisted per-account ledger store,
 * CSV export, and the Settings pane consumer in Linux
 * parameters, feeding c682 evaluate()/planSend()
 * unchanged.
 *
 * Defects NOT copied: applying caps in Settings is not
 * enforcement — planSend() still re-evaluates at
 * dispatch against a config re-read then (not a UI-only
 * spend gate); a duplicate alone still never
 * hard-blocks (c682 rule, untouched here); one
 * account's ledger/caps never read for another (scope
 * sanitized exactly as c682).
 *
 * D-C684-1 store format + path: JSON-lines, one Notice
 *          per line, trunk field names; per-account XDG
 *          data path ($XDG_DATA_HOME/linkpoint/
 *          linden-ledger/linden_ledger_v1_<scope>.jsonl,
 *          ~/.local/share fallback); tolerant load —
 *          corrupt lines skipped and counted, never a
 *          wholesale failure; retention 90 days and a
 *          5000-entry cap, oldest dropped first.
 * D-C684-2 store consumer: bind(scope) resets; append
 *          bound-only, exact-replay dedupe, pending ->
 *          sent/failed outcome transition on the most
 *          recent matching pending entry; atomic persist
 *          plan (temp same-dir + fsync + rename),
 *          generation-guarded, failure retained for
 *          retry, superseded generations ignored;
 *          notices() is the c682 ledger input; clear
 *          needs an explicit confirm token.
 * D-C684-3 CSV export: RFC 4180 quoting, ascending
 *          time, header always (empty ledger exports
 *          header only), spreadsheet formula-injection
 *          guard on names, sanitized filename.
 * D-C684-4 Settings consumer: draft seeded from the
 *          saved config, text-field validation (blank =
 *          0 = disabled, commas tolerated, junk/negative
 *          refused, over-max clamped and reported),
 *          enabling HARD_BLOCK needs explicit confirm,
 *          apply persists via the c682 config path/JSON
 *          only when valid + dirty, revert restores,
 *          summary projection (today outflow / entries)
 *          for the pane, counters, status line, teardown
 *          refuses work.
 *
 * Qt parameters: desktop Settings pane (QSpinBox/
 * QComboBox in the Qt shell), object names below,
 * Ctrl+S applies (still not enforcement), Esc reverts,
 * AT-SPI label "L$ spend guardrails". Qt-free header;
 * Qt6/moc + real base .so ledger feed U-66 pending,
 * labelled — nothing here claims a live feed. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include "linkpoint_linux/LindenSpendGuardrailPolicy.h"

namespace linkpoint::ledgerstore {

namespace sg = linkpoint::spendguardrail;

inline constexpr int kCycle = 684;
inline constexpr int kDecisions = 4;
inline constexpr int kRetentionDays = 90;
inline constexpr size_t kMaxEntries = 5000;
inline const char* kStatusKey = "shell.payment.ledger_store_status";
inline const char* kSettingsPaneObjectName =
    "settings_spend_guardrail_pane";
inline const char* kDailyCapObjectName =
    "settings_spend_daily_cap";
inline const char* kSingleThresholdObjectName =
    "settings_spend_single_threshold";
inline const char* kModeObjectName = "settings_spend_mode";
inline const char* kDuplicateWindowObjectName =
    "settings_spend_duplicate_window";
inline const char* kApplyObjectName = "settings_spend_apply";
inline const char* kApplyAccelerator = "Ctrl+S";
inline const char* kXdgDataSubdir = "linkpoint/linden-ledger";
inline const char* kCsvHeader =
    "timestamp_ms,direction,status,amount_linden,target_id,"
    "target_name";

/* ---- D-C684-1: format + path ---- */
inline const char* directionWire(sg::Direction d) {
  return d == sg::Direction::Incoming ? "incoming" : "outgoing";
}
inline const char* statusWire(sg::NoticeStatus s) {
  switch (s) {
    case sg::NoticeStatus::Pending: return "pending";
    case sg::NoticeStatus::Failed: return "failed";
    case sg::NoticeStatus::Sent: return "sent";
  }
  return "sent";
}
inline std::string jsonEscape(const std::string& s) {
  std::string r;
  for (char c : s) {
    switch (c) {
      case '"': r += "\\\""; break;
      case '\\': r += "\\\\"; break;
      case '\n': r += "\\n"; break;
      case '\r': r += "\\r"; break;
      case '\t': r += "\\t"; break;
      default:
        if ((unsigned char)c < 0x20) {
          const char* hex = "0123456789abcdef";
          r += "\\u00";
          r += hex[((unsigned char)c >> 4) & 0xF];
          r += hex[(unsigned char)c & 0xF];
        } else r += c;
    }
  }
  return r;
}
inline std::string entryToJsonLine(const sg::Notice& n) {
  return "{\"amount\":" + std::to_string(std::max(n.amount, 0)) +
         ",\"direction\":\"" + directionWire(n.direction) +
         "\",\"status\":\"" + statusWire(n.status) +
         "\",\"target_id\":\"" + jsonEscape(n.targetId) +
         "\",\"target_name\":\"" + jsonEscape(n.targetName) +
         "\",\"timestamp_ms\":" +
         std::to_string(n.timestampMs) + "}";
}
inline bool jsonString(const std::string& s, const char* key,
                       std::string& out) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = s.find(pat);
  if (p == std::string::npos) return false;
  p = s.find(':', p + pat.size());
  if (p == std::string::npos) return false;
  size_t q = s.find('"', p + 1);
  if (q == std::string::npos) return false;
  std::string r;
  for (size_t i = q + 1; i < s.size(); i++) {
    char c = s[i];
    if (c == '"') { out = r; return true; }
    if (c == '\\' && i + 1 < s.size()) {
      char e = s[++i];
      switch (e) {
        case 'n': r += '\n'; break;
        case 'r': r += '\r'; break;
        case 't': r += '\t'; break;
        case '"': r += '"'; break;
        case '\\': r += '\\'; break;
        case '/': r += '/'; break;
        case 'u':
          if (i + 4 < s.size()) {
            int v = 0; bool ok = true;
            for (int k = 1; k <= 4; k++) {
              char h = s[i + k]; v <<= 4;
              if (h >= '0' && h <= '9') v += h - '0';
              else if (h >= 'a' && h <= 'f') v += h - 'a' + 10;
              else if (h >= 'A' && h <= 'F') v += h - 'A' + 10;
              else ok = false;
            }
            if (ok && v < 0x80) r += (char)v;
            i += 4;
          }
          break;
        default: r += e; break;
      }
    } else r += c;
  }
  return false;
}
inline bool jsonInt64(const std::string& s, const char* key,
                      std::int64_t& out) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = s.find(pat);
  if (p == std::string::npos) return false;
  p = s.find(':', p + pat.size());
  if (p == std::string::npos) return false;
  p++;
  while (p < s.size() && std::isspace((unsigned char)s[p])) p++;
  bool neg = false;
  if (p < s.size() && (s[p] == '-' || s[p] == '+')) neg = s[p++] == '-';
  bool digits = false;
  std::int64_t v = 0;
  while (p < s.size() && std::isdigit((unsigned char)s[p])) {
    digits = true;
    if (v < (std::int64_t)400000000000000000LL)
      v = v * 10 + (s[p] - '0');
    p++;
  }
  if (!digits) return false;
  out = neg ? -v : v;
  return true;
}
/* One line; false = corrupt (caller skips + counts).
 * Amount must be positive, timestamp present; unknown
 * direction/status words are corrupt, never guessed. */
inline bool entryFromJsonLine(const std::string& line,
                              sg::Notice& out) {
  if (sg::trim(line).empty() ||
      line.find('{') == std::string::npos) return false;
  std::int64_t amount = 0, ts = 0;
  std::string dir, status;
  if (!jsonInt64(line, "amount", amount) || amount <= 0 ||
      amount > sg::kMaxLindenLimit) return false;
  if (!jsonInt64(line, "timestamp_ms", ts)) return false;
  if (!jsonString(line, "direction", dir) ||
      !jsonString(line, "status", status)) return false;
  sg::Notice n;
  if (dir == "outgoing") n.direction = sg::Direction::Outgoing;
  else if (dir == "incoming") n.direction = sg::Direction::Incoming;
  else return false;
  if (status == "sent") n.status = sg::NoticeStatus::Sent;
  else if (status == "pending") n.status = sg::NoticeStatus::Pending;
  else if (status == "failed") n.status = sg::NoticeStatus::Failed;
  else return false;
  n.amount = (int)amount;
  n.timestampMs = ts;
  jsonString(line, "target_id", n.targetId);
  jsonString(line, "target_name", n.targetName);
  out = n;
  return true;
}
inline std::string ledgerKey(const std::string& scope) {
  return "linden_ledger_v1_" + sg::sanitizeScope(scope);
}
inline std::string ledgerPath(const std::string& xdgDataHome,
                              const std::string& home,
                              const std::string& scope) {
  std::string base = !sg::trim(xdgDataHome).empty()
                         ? sg::trim(xdgDataHome)
                         : sg::trim(home) + "/.local/share";
  while (!base.empty() && base.back() == '/') base.pop_back();
  return base + "/" + kXdgDataSubdir + "/" + ledgerKey(scope) +
         ".jsonl";
}

/* ---- D-C684-2: store consumer ---- */
struct LoadResult {
  size_t loaded = 0, corruptSkipped = 0, pruned = 0;
};
struct PersistPlan {
  bool write = false;
  std::uint64_t generation = 0;
  std::string path, tempPath, contents;
  bool fsyncBeforeRename = true;
};
struct Store {
  std::string scope;
  bool bound = false, tornDown = false, dirty = false;
  std::vector<sg::Notice> entries; /* ascending timestamp */
  std::uint64_t generation = 0, persistedGeneration = 0;
  std::uint64_t appended = 0, deduped = 0, transitions = 0,
                corruptSkipped = 0, pruned = 0, clears = 0;
  void bind(const std::string& rawScope) {
    scope = sg::sanitizeScope(rawScope);
    bound = true;
    entries.clear();
    dirty = false;
  }
  void prune(std::int64_t nowMs) {
    std::int64_t cutoff =
        nowMs - (std::int64_t)kRetentionDays * 86400000LL;
    size_t before = entries.size();
    entries.erase(
        std::remove_if(entries.begin(), entries.end(),
                       [&](const sg::Notice& n) {
                         return n.timestampMs < cutoff;
                       }),
        entries.end());
    while (entries.size() > kMaxEntries)
      entries.erase(entries.begin());
    if (entries.size() != before) {
      pruned += before - entries.size();
      dirty = true;
    }
  }
  LoadResult load(const std::string& text, std::int64_t nowMs) {
    LoadResult r;
    if (!bound || tornDown) return r;
    entries.clear();
    size_t pos = 0;
    while (pos <= text.size()) {
      size_t nl = text.find('\n', pos);
      std::string line = text.substr(
          pos, nl == std::string::npos ? std::string::npos
                                       : nl - pos);
      if (!sg::trim(line).empty()) {
        sg::Notice n;
        if (entryFromJsonLine(line, n)) entries.push_back(n);
        else { r.corruptSkipped++; corruptSkipped++; }
      }
      if (nl == std::string::npos) break;
      pos = nl + 1;
    }
    std::stable_sort(entries.begin(), entries.end(),
                     [](const sg::Notice& a, const sg::Notice& b) {
                       return a.timestampMs < b.timestampMs;
                     });
    size_t before = entries.size();
    prune(nowMs);
    r.pruned = before - entries.size();
    r.loaded = entries.size();
    dirty = r.pruned > 0;
    return r;
  }
  static bool sameEntry(const sg::Notice& a, const sg::Notice& b) {
    return a.direction == b.direction && a.status == b.status &&
           a.amount == b.amount &&
           a.timestampMs == b.timestampMs &&
           sg::lower(sg::trim(a.targetId)) ==
               sg::lower(sg::trim(b.targetId)) &&
           sg::lower(sg::trim(a.targetName)) ==
               sg::lower(sg::trim(b.targetName));
  }
  /* False when unbound/torn down/invalid/exact replay. */
  bool append(const sg::Notice& n, std::int64_t nowMs) {
    if (!bound || tornDown || n.amount <= 0 ||
        n.amount > sg::kMaxLindenLimit) return false;
    for (const auto& e : entries)
      if (sameEntry(e, n)) { deduped++; return false; }
    auto it = std::upper_bound(
        entries.begin(), entries.end(), n.timestampMs,
        [](std::int64_t v, const sg::Notice& e) {
          return v < e.timestampMs;
        });
    entries.insert(it, n);
    appended++;
    dirty = true;
    prune(nowMs);
    return true;
  }
  /* Pending -> sent/failed on most recent matching
   * pending outgoing entry (amount + target). */
  bool recordOutcome(int amount, const std::string& targetId,
                     const std::string& targetName,
                     sg::NoticeStatus outcome) {
    if (!bound || tornDown ||
        outcome == sg::NoticeStatus::Pending) return false;
    for (size_t i = entries.size(); i-- > 0;) {
      auto& e = entries[i];
      if (e.direction != sg::Direction::Outgoing ||
          e.status != sg::NoticeStatus::Pending ||
          e.amount != amount) continue;
      bool same = (!targetId.empty() && !e.targetId.empty())
          ? sg::lower(sg::trim(e.targetId)) ==
                sg::lower(sg::trim(targetId))
          : sg::lower(sg::trim(e.targetName)) ==
                sg::lower(sg::trim(targetName));
      if (!same) continue;
      e.status = outcome;
      transitions++;
      dirty = true;
      return true;
    }
    return false;
  }
  const std::vector<sg::Notice>& notices() const {
    return entries;
  }
  std::string serialize() const {
    std::string r;
    for (const auto& e : entries) r += entryToJsonLine(e) + "\n";
    return r;
  }
  PersistPlan persistPlan(const std::string& xdgDataHome,
                          const std::string& home) {
    PersistPlan p;
    if (!bound || tornDown || !dirty) return p;
    p.write = true;
    p.generation = ++generation;
    p.path = ledgerPath(xdgDataHome, home, scope);
    p.tempPath = p.path + ".tmp";
    p.contents = serialize();
    return p;
  }
  /* Stale generations ignored; failure keeps dirty so
   * the next plan retries the same contents. */
  bool persistDone(std::uint64_t gen, bool ok) {
    if (gen == 0 || gen != generation) return false;
    if (ok) { dirty = false; persistedGeneration = gen; }
    return true;
  }
  bool clear(const std::string& confirmToken) {
    if (!bound || tornDown || confirmToken != "CLEAR") return false;
    entries.clear();
    clears++;
    dirty = true;
    return true;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) + " scope=" + scope +
           " entries=" + std::to_string(entries.size()) +
           " appended=" + std::to_string(appended) +
           " deduped=" + std::to_string(deduped) +
           " corrupt=" + std::to_string(corruptSkipped) +
           " dirty=" + (dirty ? "1" : "0");
  }
  void teardown() { tornDown = true; }
};

/* ---- D-C684-3: CSV export ---- */
inline std::string csvField(const std::string& raw) {
  std::string s = raw;
  /* Formula-injection guard for spreadsheet opens. */
  if (!s.empty() && (s[0] == '=' || s[0] == '+' || s[0] == '-' ||
                     s[0] == '@' || s[0] == '\t' || s[0] == '\r'))
    s = "'" + s;
  bool quote = s.find_first_of(",\"\n\r") != std::string::npos;
  if (!quote) return s;
  std::string r = "\"";
  for (char c : s) r += (c == '"' ? "\"\"" : std::string(1, c));
  return r + "\"";
}
inline std::string toCsv(const std::vector<sg::Notice>& in) {
  std::vector<sg::Notice> rows = in;
  std::stable_sort(rows.begin(), rows.end(),
                   [](const sg::Notice& a, const sg::Notice& b) {
                     return a.timestampMs < b.timestampMs;
                   });
  std::string r = std::string(kCsvHeader) + "\r\n";
  for (const auto& n : rows) {
    r += std::to_string(n.timestampMs) + "," +
         directionWire(n.direction) + "," + statusWire(n.status) +
         "," + std::to_string(std::max(n.amount, 0)) + "," +
         csvField(n.targetId) + "," + csvField(n.targetName) +
         "\r\n";
  }
  return r;
}
inline std::string csvFilename(const std::string& scope,
                               const std::string& dateStamp) {
  std::string d;
  for (char c : dateStamp)
    if (std::isalnum((unsigned char)c) || c == '-') d += c;
  return ledgerKey(scope) + "_" + (d.empty() ? "export" : d) +
         ".csv";
}

/* ---- D-C684-4: Settings consumer ---- */
struct FieldParse {
  bool valid = false;
  int value = 0;
  bool clamped = false;
};
/* Blank = 0 (disabled). Commas tolerated as grouping.
 * Junk, sign, or decimals refused — never guessed. */
inline FieldParse parseLimitField(const std::string& raw,
                                  int maxValue) {
  FieldParse f;
  std::string s;
  for (char c : sg::trim(raw)) if (c != ',') s += c;
  if (s.empty()) { f.valid = true; return f; }
  std::int64_t v = 0;
  for (char c : s) {
    if (!std::isdigit((unsigned char)c)) return f;
    v = v * 10 + (c - '0');
    if (v > (std::int64_t)maxValue * 10) v = (std::int64_t)maxValue * 10;
  }
  f.valid = true;
  f.clamped = v > maxValue;
  f.value = (int)std::min<std::int64_t>(v, maxValue);
  return f;
}
enum class ApplyOutcome {
  Applied, NoChange, Invalid, NeedsHardBlockConfirm, TornDown
};
struct ApplyPlan {
  ApplyOutcome outcome = ApplyOutcome::Invalid;
  bool writeConfig = false;
  /* Enforcement stays at dispatch: planSend re-reads
   * the persisted config then. Apply never sends. */
  bool rereadAtDispatch = true;
  std::string path, contents;
  sg::Config config;
};
struct SettingsConsumer {
  sg::Config saved, draft;
  bool tornDown = false;
  std::uint64_t applies = 0, reverts = 0, invalidApplies = 0;
  void seed(const sg::Config& c) {
    saved = c.clamped();
    draft = saved;
  }
  bool dirty() const { return !(draft == saved); }
  bool setDailyCapText(const std::string& t, bool& clamped) {
    auto f = parseLimitField(t, sg::kMaxLindenLimit);
    clamped = f.clamped;
    if (!f.valid || tornDown) return false;
    draft.dailyCapLinden = f.value;
    return true;
  }
  bool setSingleThresholdText(const std::string& t,
                              bool& clamped) {
    auto f = parseLimitField(t, sg::kMaxLindenLimit);
    clamped = f.clamped;
    if (!f.valid || tornDown) return false;
    draft.singlePaymentThresholdLinden = f.value;
    return true;
  }
  bool setDuplicateWindowText(const std::string& t,
                              bool& clamped) {
    auto f = parseLimitField(t, sg::kMaxDuplicateWindowSeconds);
    clamped = f.clamped;
    if (!f.valid || tornDown) return false;
    draft.duplicateWindowSeconds = f.value;
    return true;
  }
  void setMode(sg::Mode m) { if (!tornDown) draft.mode = m; }
  ApplyPlan apply(const std::string& xdgConfigHome,
                  const std::string& home,
                  const std::string& scope,
                  bool hardBlockConfirmed) {
    ApplyPlan p;
    p.config = draft.clamped();
    if (tornDown) { p.outcome = ApplyOutcome::TornDown; return p; }
    if (!dirty()) { p.outcome = ApplyOutcome::NoChange; return p; }
    if (draft.mode == sg::Mode::HardBlock &&
        saved.mode != sg::Mode::HardBlock && !hardBlockConfirmed) {
      p.outcome = ApplyOutcome::NeedsHardBlockConfirm;
      return p;
    }
    p.outcome = ApplyOutcome::Applied;
    p.writeConfig = true;
    p.path = sg::configPath(xdgConfigHome, home, scope);
    p.contents = sg::configToJson(draft);
    saved = draft.clamped();
    draft = saved;
    applies++;
    return p;
  }
  void revert() {
    if (tornDown) return;
    draft = saved;
    reverts++;
  }
  /* Pane summary from the persisted ledger. */
  std::string summaryLine(const Store& store, std::int64_t nowMs,
                          int utcOffsetMinutes) const {
    return "entries=" + std::to_string(store.entries.size()) +
           " today_outflow_linden=" +
           std::to_string(sg::computeTodayOutflow(
               store.notices(), nowMs, utcOffsetMinutes));
  }
  std::string statusLine() const {
    return std::string(kStatusKey) +
           " applies=" + std::to_string(applies) +
           " reverts=" + std::to_string(reverts) +
           " dirty=" + (dirty() ? "1" : "0");
  }
  void teardown() { tornDown = true; }
};

inline bool ledgerStoreOk684() {
  const std::int64_t now = 1700000000000LL;
  Store st;
  st.bind("Alice Resident");
  sg::Notice n{sg::Direction::Outgoing, sg::NoticeStatus::Pending,
               400, "u1", "Alice, \"A\"", now - 30000};
  if (!st.append(n, now) || st.append(n, now)) return false;
  if (!st.recordOutcome(400, "u1", "", sg::NoticeStatus::Sent))
    return false;
  Store st2;
  st2.bind("Alice Resident");
  auto lr = st2.load(st.serialize() + "garbage\n", now);
  if (lr.loaded != 1 || lr.corruptSkipped != 1) return false;
  if (sg::computeTodayOutflow(st2.notices(), now, 0) != 400)
    return false;
  SettingsConsumer sc;
  sc.seed(sg::Config{});
  bool clamped = false;
  if (!sc.setDailyCapText("5,000", clamped) || clamped)
    return false;
  sc.setMode(sg::Mode::HardBlock);
  auto need = sc.apply("/c", "/h", "Alice Resident", false);
  auto ok = sc.apply("/c", "/h", "Alice Resident", true);
  return need.outcome == ApplyOutcome::NeedsHardBlockConfirm &&
         ok.outcome == ApplyOutcome::Applied && ok.writeConfig &&
         ok.rereadAtDispatch &&
         sg::configFromJson(ok.contents).dailyCapLinden == 5000 &&
         toCsv(st2.notices()).find("\"Alice, \"\"A\"\"\"") !=
             std::string::npos;
}

}  // namespace linkpoint::ledgerstore
