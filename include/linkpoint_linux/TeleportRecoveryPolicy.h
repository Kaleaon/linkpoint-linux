/* TeleportRecoveryPolicy.h -- mirror cycle 692 (Linux).
 * Target: teleport region-health pre-check + error
 * recovery sheet (design 819fb6ad, Windows c691 spec
 * T953-T962). Linux had TeleportFailurePolicy c612
 * (classification/localization) but no pre-check
 * verdict, recovery-sheet model, or retry/home/dismiss
 * routing. Android burst remainder stays queued.
 *
 * Honesty guard: design REGION_META is mock data.
 * Verdicts come only from real held grid data fed by
 * the shell/base; missing or stale data is UNKNOWN and
 * the teleport proceeds to the real transfer, whose
 * genuine TeleportFailed raises the sheet with the
 * simulator reason verbatim. Never fabricate offline/
 * full, never block on a guess, no new protocol.
 *
 * Linux translation (Qt6 desktop): non-modal docked
 * panel (never covers chat composer), Alt+R retry /
 * Alt+H home / Esc dismiss (this sheet only), AT-SPI
 * assertive announcement once, badges icon+text never
 * colour alone, focus to Retry only for direct-action
 * failures (no composer focus theft). Qt6/moc + base
 * .so region feed pending U-66 -- contract only.
 *
 * D-C692-1 health verdict, D-C692-2 sheet taxonomy,
 * D-C692-3 action routing, D-C692-4 consumer.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::teleportrecovery {

inline constexpr int kCycle = 692;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kStaleAfterMs = 120000;
inline constexpr const char* kDockObjectName =
    "teleport_recovery_dock";
inline constexpr const char* kLabelKey =
    "teleport.recovery.title";
inline constexpr const char* kStatusKey =
    "shell.teleport.recovery_status";
inline constexpr const char* kRetryShortcut = "Alt+R";
inline constexpr const char* kHomeShortcut = "Alt+H";

enum class Verdict {
  Unknown, Online, Full, Offline, Unreachable,
  ClientOffline
};
enum class Code {
  RegionOffline, RegionFull, TransferTimeout,
  RegionUnreachable, ClientOffline
};
enum class Refusal {
  None, NoSheet, InFlight, HomeUnset, ClientOffline,
  TornDown
};

/* D-C692-1: verdict from held data only. Coordinate-
 * only jumps stay in the active simulator (Online).
 * Missing/stale presence data -> Unknown (proceeds).
 * Full only when fresh agent count >= known capacity. */
struct HeldData {
  bool clientOnline = true;
  bool destinationSpecified = true;
  bool coordinateOnly = false;
  bool presenceKnown = false;
  bool regionOnline = false;
  int64_t ageMs = 0;
  int agentCount = -1;   // -1 unknown
  int capacity = -1;     // -1/0 unknown
};
inline bool fresh(const HeldData& d) {
  return d.ageMs >= 0 && d.ageMs <= kStaleAfterMs;
}
inline Verdict verdict(const HeldData& d) {
  if (!d.clientOnline) return Verdict::ClientOffline;
  if (!d.destinationSpecified)
    return Verdict::Unreachable;
  if (d.coordinateOnly) return Verdict::Online;
  if (!d.presenceKnown || !fresh(d))
    return Verdict::Unknown;
  if (!d.regionOnline) return Verdict::Offline;
  if (d.capacity > 0 && d.agentCount >= d.capacity)
    return Verdict::Full;
  return Verdict::Online;
}
inline bool proceeds(Verdict v) {
  return v == Verdict::Unknown || v == Verdict::Online;
}
inline const char* badgeText(Verdict v) {
  switch (v) {
    case Verdict::Online: return "ONLINE";
    case Verdict::Full: return "FULL";
    case Verdict::Offline: return "OFFLINE";
    default: return "UNKNOWN";
  }
}
inline const char* badgeIcon(Verdict v) {
  switch (v) {
    case Verdict::Online: return "check-circle";
    case Verdict::Full: return "users";
    case Verdict::Offline: return "alert-triangle";
    default: return "help-circle";
  }
}
inline bool badgeShown(Verdict v) {
  return v != Verdict::Unknown &&
         v != Verdict::ClientOffline &&
         v != Verdict::Unreachable;
}

/* D-C692-2: sheet taxonomy. Title/reason are catalogue
 * keys (no invented copy); simulator reason, when
 * present, is carried verbatim plain text. Target
 * coords are optional -- never silently defaulted. */
struct Target {
  std::string region;
  std::optional<std::string> coords;  // as dispatched
  bool operator==(const Target& o) const {
    return region == o.region && coords == o.coords;
  }
};
struct Sheet {
  Code code = Code::RegionOffline;
  Target target;
  int attempt = 1;
  std::string simulatorReason;  // verbatim, may be empty
  bool directAction = true;
};
inline const char* codeName(Code c) {
  switch (c) {
    case Code::RegionOffline: return "REGION_OFFLINE";
    case Code::RegionFull: return "REGION_FULL";
    case Code::TransferTimeout:
      return "TRANSFER_TIMEOUT";
    case Code::RegionUnreachable:
      return "REGION_UNREACHABLE";
    case Code::ClientOffline: return "CLIENT_OFFLINE";
  }
  return "REGION_OFFLINE";
}
inline std::string titleKey(Code c) {
  return std::string("teleport.recovery.") +
         (c == Code::RegionOffline ? "region_offline"
          : c == Code::RegionFull ? "region_full"
          : c == Code::TransferTimeout ? "timeout"
          : c == Code::RegionUnreachable ? "unreachable"
                                         : "client_offline") +
         ".title";
}
inline std::string reasonKey(Code c) {
  std::string k = titleKey(c);
  k.replace(k.size() - 5, 5, "reason");
  return k;
}
inline const char* iconName(Code c) {
  switch (c) {
    case Code::TransferTimeout: return "wifi-off";
    case Code::RegionFull: return "users";
    case Code::ClientOffline: return "wifi-off";
    default: return "alert-triangle";
  }
}
inline const char* severity(Code c) {
  return (c == Code::TransferTimeout ||
          c == Code::RegionFull)
             ? "warn"
             : "err";
}
inline bool showAttempt(const Sheet& s) {
  return s.attempt > 1;
}
inline std::optional<Code> codeForVerdict(Verdict v) {
  switch (v) {
    case Verdict::Offline: return Code::RegionOffline;
    case Verdict::Full: return Code::RegionFull;
    case Verdict::Unreachable:
      return Code::RegionUnreachable;
    case Verdict::ClientOffline:
      return Code::ClientOffline;
    default: return std::nullopt;
  }
}

/* D-C692-3: action routing. Retry re-runs pre-check
 * then dispatches the same target, attempt+1, exactly
 * once per click (in-flight clicks never stack, no
 * auto-retry timer). Home clears then dispatches the
 * named home once; unset home = action absent/refused,
 * never guessed. Dismiss/Esc is shell-local: no base
 * call, landmark/history untouched. Window close
 * dismisses nothing; a newer attempt supersedes. */
enum class Step {
  RecheckHealth, DispatchTarget, ClearSheet,
  DispatchHome, OfferReconnect, ReportStatus
};
struct ActionPlan {
  bool ok = false;
  Refusal refusal = Refusal::NoSheet;
  std::vector<Step> steps;
  Target target;
  int attempt = 0;
  bool baseCall = false;
};

/* D-C692-4: consumer. One error state per session
 * across windows; announcement once per sheet;
 * focus plan honours direct-action vs background. */
class Consumer {
 public:
  /* Pre-check gate: returns true if dispatch may
   * proceed; unhealthy raises the sheet instead and
   * no doomed transfer is sent. */
  bool preCheck(const HeldData& d, const Target& t,
                int attempt = 1) {
    if (tornDown_) return false;
    Verdict v = verdict(d);
    if (proceeds(v)) {
      inFlight_ = true;
      currentTarget_ = t;
      currentAttempt_ = attempt;
      sheet_.reset();  // newer attempt supersedes
      return true;
    }
    raise({*codeForVerdict(v), t, attempt, "", true});
    blocked_++;
    return false;
  }
  void genuineFailure(Code c, const Target& t,
                      const std::string& simReason,
                      bool directAction = true) {
    if (tornDown_) return;
    inFlight_ = false;
    raise({c, t, currentAttempt_ > 0 ? currentAttempt_ : 1,
           simReason, directAction});
    failed_++;
  }
  void transferSettled() { inFlight_ = false; }
  bool hasSheet() const { return sheet_.has_value(); }
  const std::optional<Sheet>& sheet() const {
    return sheet_;
  }
  bool inFlight() const { return inFlight_; }
  bool focusRetry() const {
    return sheet_ && sheet_->directAction &&
           sheet_->code != Code::ClientOffline;
  }
  bool homeAvailable(const std::string& home) const {
    return sheet_ && !home.empty() &&
           sheet_->code != Code::ClientOffline;
  }
  bool reconnectOffered() const {
    return sheet_ &&
           sheet_->code == Code::ClientOffline;
  }

  ActionPlan retry(const HeldData& now) {
    ActionPlan p;
    if (tornDown_) { p.refusal = Refusal::TornDown; return p; }
    if (!sheet_) return p;
    if (inFlight_) { p.refusal = Refusal::InFlight; return p; }
    if (sheet_->code == Code::ClientOffline ||
        !now.clientOnline) {
      p.refusal = Refusal::ClientOffline;
      p.steps = {Step::OfferReconnect};
      return p;
    }
    p.target = sheet_->target;
    p.attempt = sheet_->attempt + 1;
    p.steps = {Step::RecheckHealth};
    Verdict v = verdict(now);
    if (proceeds(v)) {
      p.ok = true;
      p.refusal = Refusal::None;
      p.steps.push_back(Step::DispatchTarget);
      p.baseCall = true;
      inFlight_ = true;
      currentTarget_ = p.target;
      currentAttempt_ = p.attempt;
      sheet_.reset();
      retried_++;
    } else {
      raise({*codeForVerdict(v), p.target, p.attempt,
             "", true});
      blocked_++;
    }
    return p;
  }
  ActionPlan teleportHome(const std::string& home) {
    ActionPlan p;
    if (tornDown_) { p.refusal = Refusal::TornDown; return p; }
    if (!sheet_) return p;
    if (sheet_->code == Code::ClientOffline) {
      p.refusal = Refusal::ClientOffline;
      p.steps = {Step::OfferReconnect};
      return p;
    }
    if (home.empty()) {
      p.refusal = Refusal::HomeUnset;
      return p;
    }
    p.ok = true;
    p.refusal = Refusal::None;
    p.target = {home, std::nullopt};
    p.attempt = 1;
    p.steps = {Step::ClearSheet, Step::DispatchHome};
    p.baseCall = true;
    sheet_.reset();
    inFlight_ = true;
    currentTarget_ = p.target;
    currentAttempt_ = 1;
    homed_++;
    return p;
  }
  ActionPlan dismiss() {  // X and Escape alike
    ActionPlan p;
    if (!sheet_) return p;
    p.ok = true;
    p.refusal = Refusal::None;
    p.steps = {Step::ClearSheet};
    p.baseCall = false;  // shell-local only
    sheet_.reset();
    dismissed_++;
    return p;
  }
  void windowClosed() { /* dismisses nothing */ }
  long long blocked() const { return blocked_; }
  long long failed() const { return failed_; }
  long long retried() const { return retried_; }
  long long homed() const { return homed_; }
  long long dismissed() const { return dismissed_; }
  long long announced() const { return announced_; }
  const char* statusKey() const { return kStatusKey; }
  void teardown() {
    tornDown_ = true;
    sheet_.reset();
    inFlight_ = false;
  }
  bool tornDown() const { return tornDown_; }

 private:
  void raise(const Sheet& s) {
    sheet_ = s;
    announced_++;  // assertive, once per sheet
  }
  std::optional<Sheet> sheet_;
  Target currentTarget_;
  int currentAttempt_ = 0;
  bool inFlight_ = false;
  long long blocked_ = 0, failed_ = 0, retried_ = 0,
            homed_ = 0, dismissed_ = 0, announced_ = 0;
  bool tornDown_ = false;
};

inline bool teleportRecoveryOk692() {
  Consumer c;
  HeldData unknown;
  if (!c.preCheck(unknown, {"Nowhere", std::nullopt}))
    return false;  // unknown proceeds, never blocked
  c.transferSettled();
  HeldData full;
  full.presenceKnown = true;
  full.regionOnline = true;
  full.agentCount = 40;
  full.capacity = 40;
  if (c.preCheck(full, {"Packed", std::string("<1,2,3>")}))
    return false;
  auto r = c.retry(HeldData{});
  return r.ok && r.attempt == 2 && r.baseCall &&
         badgeText(Verdict::Unknown) ==
             std::string("UNKNOWN");
}

}  // namespace linkpoint::teleportrecovery
