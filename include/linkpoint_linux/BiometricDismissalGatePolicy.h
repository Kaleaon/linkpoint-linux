/* BiometricDismissalGatePolicy.h -- mirror cycle
 * 709 (Linux). Target: queued Android 10b9dccd
 * "Gate Linden payment dismissal during biometric
 * authentication" (c708 catch-up; newest ranges
 * Android 10b9dccd..1d748ee8 stylus-hover TalkBack
 * and Apple 32f10124..09a704a1 teleport health
 * badge queue next, not folded in). Android found
 * the biometric prompt an in-flight window with
 * dismissal still enabled: Back/Escape/close
 * dismissed the payment modal while the prompt was
 * up, yet the authenticate callback still
 * transmitted on success because dismissal did not
 * cancel it; blocked dismissal was also silent
 * (Escape never reached the dismiss handler, so
 * onDismissBlocked never fired). Fix: canDismiss =
 * !authenticatingBiometric with blocked feedback
 * via the existing biometric notice in the polite
 * confirm-error live region, Back/Cancel disabled
 * while authenticating, generation guard
 * invalidated on dismissal and disposal; themed
 * dialog routes Escape to its handler whenever
 * dismissal is locked (pure predicate
 * shouldRouteOverlayEscapeToDismissHandler);
 * ObjectBuySheet surfaces its existing Processing
 * string on blocked dismissal while submitting.
 * Linux c701 shared commerce shell had canDismiss
 * = !submitting && caller and blocked reasons, but
 * no biometric in-flight gate, no generation
 * guard, no Escape-routing predicate, and no
 * blocked-feedback keys (grep-verified).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): the modal
 * QDialog's closeEvent is ignored while locked and
 * Escape (QKeyEvent, key-press only) is routed to
 * the dismiss handler so blocked feedback fires
 * instead of being swallowed; Back/Cancel buttons
 * are disabled while authenticating (mirroring
 * Android), while the window close button and
 * Escape stay routed gestures that report blocked.
 * Feedback rides the existing polite AT-SPI
 * confirm-error live region, never focus theft.
 * No new strings: localization keys only. The
 * platform authenticator itself (polkit/fprintd)
 * and Qt6/moc mount + base .so payment feed are
 * pending U-66 -- contract only, not claimed; no
 * protocol behaviour invented (transmit decision
 * only, the c701/base feed owns the wire).
 *
 * D-C709-1 generation guard (begin supersedes,
 *          invalidate permanent, stale dropped),
 * D-C709-2 Linden modal gate (canDismiss, disabled
 *          Back/Cancel, blocked feedback, callback
 *          transmit/cancel/fail only when current),
 * D-C709-3 Escape routing predicate + locked
 *          dialog properties + ObjectBuy blocked
 *          Processing feedback,
 * D-C709-4 consumer state/counters/status/teardown.
 * Defect not copied: Android's Int generation
 * wraps; Linux uses int64 and saturates into
 * permanent invalidation rather than reusing an
 * attempt id.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/CommerceConfirmationPolicy.h"

namespace linkpoint::biometricgate {

inline constexpr int kCycle = 709;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "biometric_dismissal_gate_status";
inline constexpr const char* kStatusKey =
    "shell.commerce.biometric_dismissal_gate_status";
inline constexpr const char* kModalObjectName =
    "linden_payment_modal";
inline constexpr const char* kCancelObjectName =
    "payment_cancel_button";
inline constexpr const char* kBackObjectName =
    "payment_back_button";
inline constexpr const char* kConfirmErrorObjectName =
    "commerce_confirm_error_live_region";
inline constexpr const char* kBlockedNoticeKey =
    "commerce_linden_payment_biometric_required_notice";
inline constexpr const char* kCancelledKey =
    "commerce_linden_payment_biometric_cancelled";
inline constexpr const char* kFailedKey =
    "commerce_linden_payment_biometric_failed";
inline constexpr const char* kObjectBuyProcessingKey =
    "commerce_object_buy_processing";

/* ---- D-C709-1: generation guard ---- */
class AttemptGuard {
 public:
  int64_t begin() {
    if (generation_ == INT64_MAX) {
      invalidated_ = true;  // never wrap/reuse an id
      return generation_;
    }
    return ++generation_;
  }
  void invalidate() {
    invalidated_ = true;
    if (generation_ < INT64_MAX) ++generation_;
  }
  bool isCurrent(int64_t attempt) const {
    return !invalidated_ && attempt > 0 &&
           attempt == generation_;
  }
  bool invalidated() const { return invalidated_; }
  int64_t generation() const { return generation_; }

 private:
  int64_t generation_ = 0;
  bool invalidated_ = false;
};

/* ---- D-C709-3: Escape routing + dialog props ---- */
enum class Key { Escape, Other };
enum class KeyType { Down, Up };
/* Android shouldRouteOverlayEscapeToDismissHandler,
 * verbatim truth table: key-down Escape routes when
 * Back dismissal is enabled (handler dismisses or
 * reports blocked) and also whenever dismissal is
 * locked (handler surfaces blocked feedback); a
 * no-Back-dismiss dialog that may dismiss keeps
 * Escape unrouted (no cross-gate leakage). */
inline bool shouldRouteEscapeToDismissHandler(
    Key key, KeyType type, bool dismissOnBackPress,
    bool canDismiss) {
  return type == KeyType::Down && key == Key::Escape &&
         (dismissOnBackPress || !canDismiss);
}
struct DialogProperties {
  bool dismissOnClickOutside = false;
  bool dismissOnBackPress = false;
};
/* Locked (canDismiss=false): outside taps and Back
 * never dismiss; backdrop never dismisses either
 * way (c701). Unlocked: Back dismisses, outside
 * still never. */
inline DialogProperties dialogProperties(bool canDismiss) {
  DialogProperties p;
  p.dismissOnClickOutside = false;
  p.dismissOnBackPress = canDismiss;
  return p;
}

/* ---- D-C709-2/3: blocked-feedback plans ---- */
struct BlockedFeedback {
  bool present = false;
  std::string messageKey;
  int64_t amountArg = 0;
  bool hasAmountArg = false;
  bool politeLiveRegion = true;
  bool focusTheft = false;
  std::string liveRegionObjectName =
      kConfirmErrorObjectName;
};
/* Linden modal: blocked dismissal while
 * authenticating surfaces the existing biometric
 * notice with effectiveAmount ?: 0. */
inline BlockedFeedback lindenBlockedFeedback(
    bool authenticating,
    std::optional<int64_t> effectiveAmount) {
  BlockedFeedback f;
  if (!authenticating) return f;
  f.present = true;
  f.messageKey = kBlockedNoticeKey;
  f.amountArg = effectiveAmount.value_or(0);
  f.hasAmountArg = true;
  return f;
}
/* ObjectBuy: blocked dismissal while submitting
 * surfaces the existing Processing string. */
inline BlockedFeedback objectBuyBlockedFeedback(
    bool submitting) {
  BlockedFeedback f;
  if (!submitting) return f;
  f.present = true;
  f.messageKey = kObjectBuyProcessingKey;
  return f;
}

/* ---- D-C709-2/4: modal gate consumer ---- */
enum class AuthResult {
  Succeeded,
  NotAvailable,
  Cancelled,
  Failed
};
enum class DismissSource {
  Backdrop,
  Escape,
  CloseButton,
  BackButton,
  CancelButton
};
struct DismissOutcome {
  bool dismissed = false;
  bool blocked = false;
  bool routedToHandler = false;
  BlockedFeedback feedback;
  std::string reason;
};
struct CallbackOutcome {
  bool current = false;
  bool transmit = false;
  bool droppedStale = false;
  std::string errorKey;
  std::string errorDetail;
};

class ModalGate {
 public:
  /* One gate per modal instance/target; a new
   * target gets a fresh gate (Android remember). */
  bool canDismiss() const {
    return commerceconfirm::effectiveCanDismiss(
        submitting_, !authenticating_);
  }
  bool authenticating() const { return authenticating_; }
  bool submitting() const { return submitting_; }
  bool dismissed() const { return dismissed_; }
  bool backEnabled() const { return !authenticating_; }
  bool cancelEnabled() const { return !authenticating_; }
  /* Confirm also disabled while authenticating
   * (Android confirm enabled && !authenticating). */
  bool confirmEnabled() const { return !authenticating_; }
  DialogProperties properties() const {
    return dialogProperties(canDismiss());
  }
  void setSubmitting(bool s) { submitting_ = s; }
  void setEffectiveAmount(
      std::optional<int64_t> amount) {
    effectiveAmount_ = amount;
  }

  /* Begin a prompt: supersedes any earlier attempt. */
  int64_t beginAuth() {
    errorKey_.clear();
    errorDetail_.clear();
    const int64_t attempt = guard_.begin();
    authenticating_ = true;
    return attempt;
  }

  /* Escape key plan (Qt keyPressEvent): routed to
   * the handler per D-C709-3; unrouted Escape is
   * left for the next handler, never swallowed. */
  bool routeEscape(Key key, KeyType type,
                   bool dismissOnBackPress) const {
    return shouldRouteEscapeToDismissHandler(
        key, type, dismissOnBackPress, canDismiss());
  }

  DismissOutcome attemptDismiss(DismissSource src) {
    DismissOutcome o;
    o.routedToHandler = src != DismissSource::Backdrop;
    if (src == DismissSource::Backdrop) {
      o.reason = "backdrop-never-dismisses";
      return o;
    }
    if ((src == DismissSource::BackButton ||
         src == DismissSource::CancelButton) &&
        authenticating_) {
      /* Buttons are disabled while authenticating;
       * a programmatic attempt is still blocked
       * with feedback, never a dismissal. */
      o.blocked = true;
      o.reason = "biometric-authenticating";
      o.feedback = lindenBlockedFeedback(
          true, effectiveAmount_);
      ++blocked_;
      return o;
    }
    if (!canDismiss()) {
      o.blocked = true;
      o.reason = authenticating_
          ? "biometric-authenticating"
          : "submission-in-flight";
      o.feedback = authenticating_
          ? lindenBlockedFeedback(true, effectiveAmount_)
          : objectBuyBlockedFeedback(submitting_);
      ++blocked_;
      return o;
    }
    dismiss();
    o.dismissed = true;
    o.reason = "dismissed";
    return o;
  }

  /* Prompt callback: only the current attempt may
   * clear the authenticating flag or transmit; a
   * stale success (superseded, post-dismissal,
   * post-disposal) is dropped and counted. */
  CallbackOutcome onAuthResult(int64_t attempt,
                               AuthResult result,
                               const std::string& detail = "") {
    CallbackOutcome o;
    if (!guard_.isCurrent(attempt)) {
      o.droppedStale = true;
      ++staleDropped_;
      return o;
    }
    o.current = true;
    authenticating_ = false;
    switch (result) {
      case AuthResult::Succeeded:
      case AuthResult::NotAvailable:
        o.transmit = true;
        ++transmitted_;
        break;
      case AuthResult::Cancelled:
        o.errorKey = kCancelledKey;
        ++cancelled_;
        break;
      case AuthResult::Failed:
        o.errorKey = kFailedKey;
        o.errorDetail = detail;
        ++failed_;
        break;
    }
    errorKey_ = o.errorKey;
    errorDetail_ = o.errorDetail;
    return o;
  }

  /* Dismissal and disposal both invalidate: a late
   * success can never transmit behind the user. */
  void dismiss() {
    guard_.invalidate();
    dismissed_ = true;
  }
  void dispose() {
    guard_.invalidate();
    authenticating_ = false;
  }
  void teardown() {
    dispose();
    dismissed_ = submitting_ = false;
    effectiveAmount_.reset();
    errorKey_.clear();
    errorDetail_.clear();
    blocked_ = staleDropped_ = transmitted_ =
        cancelled_ = failed_ = 0;
  }

  const std::string& errorKey() const { return errorKey_; }
  int blocked() const { return blocked_; }
  int staleDropped() const { return staleDropped_; }
  int transmitted() const { return transmitted_; }
  int cancelled() const { return cancelled_; }
  int failed() const { return failed_; }
  std::string status() const {
    return std::string(kStatusKey) + ":" +
           std::to_string(blocked_) + "/" +
           std::to_string(staleDropped_) + "/" +
           std::to_string(transmitted_);
  }

 private:
  AttemptGuard guard_;
  bool authenticating_ = false;
  bool submitting_ = false;
  bool dismissed_ = false;
  std::optional<int64_t> effectiveAmount_;
  std::string errorKey_, errorDetail_;
  int blocked_ = 0, staleDropped_ = 0, transmitted_ = 0;
  int cancelled_ = 0, failed_ = 0;
};

/* D-C709-4: consumer -- one gate per payment
 * modal; teardown disposes first so no prompt
 * callback outlives the window. */
class Consumer {
 public:
  ModalGate& gate() { return gate_; }
  std::string status() const { return gate_.status(); }
  void teardown() { gate_.teardown(); }

 private:
  ModalGate gate_;
};

inline bool biometricGateOk709() {
  // Android guard + Escape truth-table vectors.
  AttemptGuard g;
  const int64_t first = g.begin();
  if (!g.isCurrent(first)) return false;
  const int64_t second = g.begin();
  if (g.isCurrent(first) || !g.isCurrent(second))
    return false;
  g.invalidate();
  if (g.isCurrent(second) || g.isCurrent(g.begin()))
    return false;
  if (!shouldRouteEscapeToDismissHandler(
          Key::Escape, KeyType::Down, true, true))
    return false;
  if (!shouldRouteEscapeToDismissHandler(
          Key::Escape, KeyType::Down, false, false))
    return false;
  if (shouldRouteEscapeToDismissHandler(
          Key::Escape, KeyType::Down, false, true))
    return false;
  if (shouldRouteEscapeToDismissHandler(
          Key::Escape, KeyType::Up, false, false))
    return false;
  const DialogProperties locked = dialogProperties(false);
  if (locked.dismissOnClickOutside ||
      locked.dismissOnBackPress)
    return false;
  // Modal: locked while authenticating, blocked
  // feedback, stale success never transmits.
  ModalGate m;
  m.setEffectiveAmount(500);
  const int64_t attempt = m.beginAuth();
  if (m.canDismiss() || m.backEnabled() ||
      m.cancelEnabled())
    return false;
  const DismissOutcome blocked =
      m.attemptDismiss(DismissSource::Escape);
  if (!blocked.blocked || blocked.dismissed ||
      !blocked.feedback.present ||
      blocked.feedback.messageKey != kBlockedNoticeKey ||
      blocked.feedback.amountArg != 500)
    return false;
  const CallbackOutcome ok =
      m.onAuthResult(attempt, AuthResult::Succeeded);
  if (!ok.transmit || m.authenticating()) return false;
  ModalGate late;
  const int64_t lateAttempt = late.beginAuth();
  late.dispose();
  const CallbackOutcome dropped = late.onAuthResult(
      lateAttempt, AuthResult::Succeeded);
  if (dropped.transmit || !dropped.droppedStale)
    return false;
  return objectBuyBlockedFeedback(true).messageKey ==
         std::string(kObjectBuyProcessingKey);
}

}  // namespace linkpoint::biometricgate
