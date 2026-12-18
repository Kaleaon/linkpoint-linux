/* SavedAccountUnlockPolicy.h -- mirror cycle 727
 * (Linux). Newest Android e4d53fec..e0eab023: three
 * commits are CI/compile/format only (Publish jq
 * pipe, SharedMediaSheet compile+Spotless, redundant
 * val); the genuine contract is e0eab023 "Fail
 * closed on unavailable biometric saved-account
 * unlock". Before it, LoginScreen pre-filled the
 * saved password whenever the gate decision was not
 * RequirePrompt, so FallbackUnavailable (gate on,
 * nothing enrolled / no hardware) silently released
 * the credential -- removing every fingerprint and
 * the screen lock downgraded the unlock gate to
 * nothing. Fix: GateDecision.blocksCredentialRelease
 * (true unless AllowDirectly); payment callers keep
 * the clean fallback, saved-credential callers fail
 * closed. Same commit adds BiometricUnlockAttempt-
 * Guard: one prompt in flight (double-tap cannot
 * launch a second), completion accepted only for
 * the current generation while the form still shows
 * the attempt's account key ("grid|name"), so a
 * stale prompt can never write another account's
 * password or feedback. Apple 3940ed13..8a0db652
 * (@recvim/@sendim host consumption, sessions
 * 1475/1476) is queued next: Linux RlvaEngine
 * already has canReceiveIm/canSendIm predicates,
 * host consumption is the remaining gap, not folded
 * into this bounded chunk. Linux c709 (dismissal
 * gate) and c712 (payment preference, fallback-
 * clean) do not cover saved-account release or the
 * account-keyed attempt guard (grep-verified).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI, XDG): capability
 * is polkit/fprintd-shaped (available / none-
 * enrolled / no-hardware / security-update /
 * unavailable), never Face ID copy. The login
 * QDialog pre-fills the saved password only on
 * AllowDirectly; RequirePrompt and FallbackUnavail-
 * able both leave the field empty, the latter with
 * a polite AT-SPI notice and manual password entry
 * still available (fail closed on the saved
 * credential, never a login dead-end, and the
 * stored credential + opt-in toggle are untouched
 * so re-enrolling restores unlock). One unlock
 * attempt at a time across windows: a second
 * window's request is refused while a prompt is in
 * flight, and a callback landing after the form
 * switched grid/account is dropped whole (no
 * password write, no feedback write). Qt6/moc
 * mount, the real polkit/fprintd authenticator,
 * Secret Service credential store, and base .so
 * session feed are pending U-66 -- contract only,
 * not claimed; no protocol behaviour invented
 * (release decision only, base owns login wire).
 *
 * D-C727-1 saved-account evaluate + fail-closed
 *          release (blocksCredentialRelease vs
 *          payment shouldProceedWithoutPrompt),
 * D-C727-2 account-keyed attempt guard (one in
 *          flight, generation + account match,
 *          exactly-once completion),
 * D-C727-3 login form release plan (pre-fill only
 *          on AllowDirectly, unavailable notice +
 *          manual entry, stale callback drops),
 * D-C727-4 consumer/counters/status/teardown.
 * Defects not copied: Android's Int generation
 * wraps (Linux int64 saturates into refusal);
 * begin("") is accepted upstream (Linux refuses an
 * empty account key); upstream wires complete()
 * into both onOutcome and onUnlocked so a second
 * callback silently fails (Linux completion is
 * explicitly exactly-once and counted).
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::savedunlock {

inline constexpr int kCycle = 727;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "saved_account_unlock_status";
inline constexpr const char* kStatusKey =
    "shell.login.saved_account_unlock_status";
inline constexpr const char* kPasswordObjectName =
    "login_password_field";
inline constexpr const char* kUnlockObjectName =
    "saved_account_unlock_button";
inline constexpr const char* kNoticeObjectName =
    "saved_account_unlock_notice";
inline constexpr const char* kUnavailableNoticeKey =
    "login_saved_unlock_unavailable_notice";
inline constexpr const char* kPromptNoticeKey =
    "login_saved_unlock_prompt_notice";
inline constexpr const char* kManualEntryKey =
    "login_saved_unlock_manual_entry";

/* ---- D-C727-1: evaluate + fail-closed release ---- */
/* Android BiometricCapability verbatim, polkit/
 * fprintd-shaped on Linux. Only Available prompts. */
enum class Capability {
  Available,
  NoneEnrolled,
  NoHardware,
  SecurityUpdateRequired,
  Unavailable
};
inline bool capabilityAvailable(Capability c) {
  return c == Capability::Available;
}
enum class Decision {
  AllowDirectly,
  RequirePrompt,
  FallbackUnavailable
};
struct Evaluation {
  Decision decision = Decision::AllowDirectly;
  Capability capability = Capability::Unavailable;
  /* Payment callers: proceed without a prompt on
   * AllowDirectly AND FallbackUnavailable (c712). */
  bool shouldProceedWithoutPrompt = true;
  /* Saved-credential callers: only AllowDirectly
   * releases. RequirePrompt and FallbackUnavailable
   * both block -- the e0eab023 fix. */
  bool blocksCredentialRelease = false;
};
/* Android evaluateSavedAccountGate verbatim: gate
 * disabled or nothing stored allows directly; gate
 * on + stored + capable prompts; gate on + stored
 * + incapable falls back carrying the capability,
 * which for credential release fails closed. */
inline Evaluation evaluate(bool enabled,
                           bool hasSavedCredential,
                           Capability capability) {
  Evaluation e;
  e.capability = capability;
  if (enabled && hasSavedCredential) {
    e.decision = capabilityAvailable(capability)
        ? Decision::RequirePrompt
        : Decision::FallbackUnavailable;
  }
  e.shouldProceedWithoutPrompt =
      e.decision != Decision::RequirePrompt;
  e.blocksCredentialRelease =
      e.decision != Decision::AllowDirectly;
  return e;
}

/* ---- D-C727-2: account-keyed attempt guard ---- */
/* Account key is "grid|name" (Android verbatim);
 * both halves required, never an empty key. */
inline std::string accountKey(const std::string& grid,
                              const std::string& name) {
  if (grid.empty() || name.empty()) return "";
  return grid + "|" + name;
}
class AttemptGuard {
 public:
  /* Nullopt while a prompt is in flight (double
   * click / second window cannot launch another),
   * on an empty key, or once the generation space
   * is exhausted (saturate, never wrap/reuse). */
  std::optional<int64_t> begin(const std::string& key) {
    if (inFlightKey_ || key.empty()) return std::nullopt;
    if (generation_ == INT64_MAX) return std::nullopt;
    inFlightKey_ = key;
    return ++generation_;
  }
  /* Exactly-once completion. A superseded/unknown
   * generation is refused WITHOUT clearing the
   * current attempt (Android test verbatim); the
   * current generation always clears in-flight,
   * accepted only while the form still shows the
   * attempt's account. A second callback for the
   * same attempt (outcome + unlocked) is refused. */
  bool complete(int64_t attempt,
                const std::string& currentKey) {
    if (attempt != generation_ || !inFlightKey_)
      return false;
    const bool accepted = *inFlightKey_ == currentKey;
    inFlightKey_.reset();
    return accepted;
  }
  /* Form teardown / account switch hard-cancel:
   * in-flight dropped, its callback then refused
   * by generation mismatch after the next begin,
   * or by no-in-flight before it. */
  void cancel() { inFlightKey_.reset(); }
  bool inFlight() const { return inFlightKey_.has_value(); }
  std::string inFlightKey() const {
    return inFlightKey_.value_or("");
  }
  int64_t generation() const { return generation_; }

 private:
  int64_t generation_ = 0;
  std::optional<std::string> inFlightKey_;
};

/* ---- D-C727-3: login form release plan ---- */
struct FormPlan {
  /* Pre-fill the saved password into the field. */
  bool prefillSavedPassword = false;
  /* Offer the unlock button/prompt. */
  bool offerUnlockPrompt = false;
  /* Polite notice key, "" when none. */
  std::string noticeKey;
  /* Manual password entry always stays available:
   * fail-closed blocks the saved credential, it
   * never dead-ends login. */
  bool manualEntryAvailable = true;
  /* Stored credential and opt-in toggle survive a
   * FallbackUnavailable untouched, so re-enrolling
   * an authenticator restores unlock. */
  bool keepStoredCredential = true;
  bool keepGateEnabled = true;
};
inline FormPlan formPlan(const Evaluation& e) {
  FormPlan p;
  switch (e.decision) {
    case Decision::AllowDirectly:
      p.prefillSavedPassword = true;
      break;
    case Decision::RequirePrompt:
      p.offerUnlockPrompt = true;
      p.noticeKey = kPromptNoticeKey;
      break;
    case Decision::FallbackUnavailable:
      p.noticeKey = kUnavailableNoticeKey;
      break;
  }
  return p;
}
/* A prompt callback may write the password (and
 * feedback) only when the guard accepts it for
 * the account the form currently shows. */
struct CallbackPlan {
  bool writePassword = false;
  bool writeFeedback = false;
  bool clearFeedback = false;
};
inline CallbackPlan callbackPlan(bool guardAccepted,
                                 bool unlocked) {
  CallbackPlan p;
  if (!guardAccepted) return p;  // stale: drop whole
  p.writeFeedback = true;
  if (unlocked) {
    p.writePassword = true;
    p.clearFeedback = true;
  }
  return p;
}

/* ---- D-C727-4: consumer ---- */
class Consumer {
 public:
  Evaluation evaluateGate(bool enabled,
                          bool hasSavedCredential,
                          Capability capability) {
    Evaluation e = evaluate(enabled, hasSavedCredential,
                            capability);
    switch (e.decision) {
      case Decision::AllowDirectly: ++allowed_; break;
      case Decision::RequirePrompt: ++prompted_; break;
      case Decision::FallbackUnavailable:
        ++failedClosed_;
        break;
    }
    return e;
  }
  std::optional<int64_t> beginUnlock(
      const std::string& grid, const std::string& name) {
    auto attempt = guard_.begin(accountKey(grid, name));
    if (attempt) ++begun_; else ++refusedLaunch_;
    return attempt;
  }
  CallbackPlan completeUnlock(int64_t attempt,
                              const std::string& grid,
                              const std::string& name,
                              bool unlocked) {
    const bool accepted =
        guard_.complete(attempt, accountKey(grid, name));
    if (accepted) {
      if (unlocked) ++released_; else ++feedbackOnly_;
    } else {
      ++staleDropped_;
    }
    return callbackPlan(accepted, unlocked);
  }
  void cancelUnlock() {
    if (guard_.inFlight()) ++cancelled_;
    guard_.cancel();
  }
  bool inFlight() const { return guard_.inFlight(); }
  int allowed() const { return allowed_; }
  int prompted() const { return prompted_; }
  int failedClosed() const { return failedClosed_; }
  int begun() const { return begun_; }
  int refusedLaunch() const { return refusedLaunch_; }
  int released() const { return released_; }
  int feedbackOnly() const { return feedbackOnly_; }
  int staleDropped() const { return staleDropped_; }
  int cancelled() const { return cancelled_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(released_) + "/" +
           std::to_string(failedClosed_) + "/" +
           std::to_string(staleDropped_);
  }
  void teardown() {
    guard_.cancel();
    allowed_ = prompted_ = failedClosed_ = 0;
    begun_ = refusedLaunch_ = released_ = 0;
    feedbackOnly_ = staleDropped_ = cancelled_ = 0;
    tornDown_ = true;
  }

 private:
  AttemptGuard guard_;
  int allowed_ = 0, prompted_ = 0, failedClosed_ = 0;
  int begun_ = 0, refusedLaunch_ = 0, released_ = 0;
  int feedbackOnly_ = 0, staleDropped_ = 0, cancelled_ = 0;
  bool tornDown_ = false;
};

inline bool planOk727(bool failClosed, bool paymentFallback,
                      bool oneInFlight, bool staleDropped,
                      bool prefillGate, bool manualEntry,
                      bool keepStored, bool exactlyOnce,
                      bool qtMount, bool counters) {
  return failClosed && paymentFallback && oneInFlight &&
         staleDropped && prefillGate && manualEntry &&
         keepStored && exactlyOnce && qtMount && counters;
}

inline bool savedUnlockOk727() {
  // Android e0eab023 vectors: unavailable fails
  // closed for release, payment still proceeds.
  const Evaluation fb = evaluate(
      true, true, Capability::NoneEnrolled);
  if (fb.decision != Decision::FallbackUnavailable ||
      !fb.blocksCredentialRelease ||
      !fb.shouldProceedWithoutPrompt)
    return false;
  if (!evaluate(true, true, Capability::NoHardware)
           .blocksCredentialRelease)
    return false;
  if (!evaluate(true, true, Capability::Available)
           .blocksCredentialRelease)
    return false;
  if (evaluate(false, true, Capability::Available)
          .blocksCredentialRelease)
    return false;
  if (evaluate(true, false, Capability::Available)
          .blocksCredentialRelease)
    return false;
  // Attempt guard: double-launch refused, stale
  // account dropped, superseded generation refused
  // without clearing the current attempt.
  AttemptGuard g;
  auto first = g.begin("agni|Alice Resident");
  if (!first || g.begin("agni|Alice Resident"))
    return false;
  if (g.complete(*first, "agni|Bob Resident"))
    return false;
  auto second = g.begin("agni|Bob Resident");
  if (!second || *second == *first) return false;
  if (g.complete(*first, "agni|Bob Resident"))
    return false;
  return g.complete(*second, "agni|Bob Resident");
}

}  // namespace linkpoint::savedunlock
