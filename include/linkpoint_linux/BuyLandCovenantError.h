/* Mirror cycle 522: Android PR #366 "Add covenant
 * timeout, reachable retry, and inline purchase
 * error banner in BuyLandModal". Qt-free contract,
 * Linux desktop (C++ Qt6, resizable, keyboard-first,
 * XDG, Filament Vulkan over base linux .so C ABI) --
 * translation, never copy. Origin: merge
 * 1b188f0068d1c536332b76c0c0b6f2d30a7efe79, head
 * 705bb7a5456b58ac93de466dc0cce737665ed965, base
 * fea8865c9b9f31272fa3ee10196a6c05cac631ca, 3 files
 * +128/-29 (BuyLandModal.kt +85/-27,
 * strings_commerce.xml +3, BuyLandAndCommerceUiTest
 * +40/-2; exact PAT gh.py pulls/366+files
 * GH_LIMIT=1000000). Shipped: direct tag v2.0.0.433
 * (target aaf71c41, compare merge...target ahead 63,
 * merge is ancestor). No prior Linux BuyLand /
 * estate-covenant contract; credits c18 payment/
 * group, U63 i18n, c510 focus/a11y. Camera-bookmark
 * Linux leg still owed, not displacing this target.
 *
 * D-C522-1: covenant request is effect-scoped.
 * When no covenant is loaded, opening/retrying the
 * dialog issues exactly one requestEstateCovenant
 * per generation (keyed covenantId+retryNonce on
 * Android; generation token here). It is NOT issued
 * from composition/render, and NOT when a covenant
 * id is already present. Cancellation (dialog close
 * / generation superseded) is never an error state.
 * D-C522-2: 8 s reply timeout. If covenantId stays
 * null for COVENANT_REPLY_TIMEOUT_MS=8000 after the
 * request, state Loading -> Failed(timeout string).
 * A reply arriving before the deadline cancels the
 * pending timeout (generation/state check). A late
 * reply after Failed still recovers to Ready --
 * the user is not forced to retry a covenant that
 * did arrive. Request throwing synchronously ->
 * Failed immediately, no timeout wait: non-blank
 * message shown (sanitised, see defects), blank ->
 * localized request-failed string. Fetch failure
 * after an id arrives uses the same fallback
 * (replacing the old hardcoded "Unable to fetch
 * covenant." literal with the localized string).
 * D-C522-3: reachable Retry. Full-width outlined
 * button, min height 48 (dp->px at 1x; Qt6
 * minimumHeight 48, expanding horizontal policy),
 * objectName buy_land_covenant_retry_btn, keyboard
 * focusable (Tab reaches it, Enter/Space activate,
 * visible focus ring), AT-SPI accessible name from
 * the localized Retry string. Retry clears any
 * submission error, bumps the nonce/generation and
 * re-issues the request through the same effect
 * path -- it does NOT fire a discarded runCatching
 * request inline (the pre-#366 defect: failure
 * swallowed, state never moved). Hardened: retry
 * while Loading or Ready is refused (no duplicate
 * in-flight requests); Android shows the button
 * only in Failed, same net effect, kept explicit.
 * D-C522-4: inline submission error banner. On
 * purchase result Rejected(reason) or Disconnected,
 * the message is BOTH forwarded to the status
 * callback (existing behaviour, kept) AND stored
 * as submissionError rendered inline directly above
 * the bottom divider/action bar -- the modal no
 * longer relies on a transient status line the user
 * may never see. Disconnected message is the
 * localized disconnected string nested in the
 * localized rejected format ("Land purchase
 * blocked: Not connected to a simulator.").
 * D-C522-5: banner clearing. Cleared when the user
 * edits ownership mode (myself/group), picks a
 * group, toggles covenant acceptance, retries the
 * covenant, or a submission succeeds (Sent).
 * Hardened additions (Android gaps, not copied):
 * also cleared on submit start (no stale banner
 * during in-flight submit), on parcel change and
 * on dialog reopen (remember{} state is unkeyed on
 * Android, so a stale error can greet a different
 * parcel). Banner is polite live-region
 * (linkpointPoliteStatus / Qt6 accessible
 * announcement, AT-SPI polite), never steals focus.
 * D-C522-6: banner + strings. Theme tokens only,
 * no hardcoded colours: errorContainer at 0.35
 * alpha surface, 1px error border at 0.6 alpha,
 * small shape, 12x10 padding, 8 spacing, 18px
 * error icon (decorative, no a11y name), bodySmall
 * error-coloured text, objectName
 * buy_land_submission_error. Three new localized
 * strings, exact English: covenant_timeout
 * "Timed out waiting for simulator reply.",
 * covenant_request_failed "Unable to fetch
 * covenant.", disconnected "Not connected to a
 * simulator." -- Qt6 .ts catalogue keys under
 * commerce.buy_land.* (U63 pattern), XDG config
 * untouched (no new persisted state; error/timeout
 * are session-only, never written to disk).
 * Defects not copied: (1) raw exception message
 * surfaced verbatim (unlocalized, unbounded --
 * sanitised here: control chars stripped, capped);
 * (2) stale submissionError across parcel/reopen
 * and during in-flight resubmit; (3) source-text
 * contract tests only (regex on .kt) with no
 * behavioural timeout/retry test -- this harness
 * tests the state machine behaviourally; (4) retry
 * nonce bump also clears submissionError even when
 * covenant failure is unrelated (kept as specified
 * behaviour, D-5, but recorded); (5) timeout is a
 * fixed 8 s with no distinction between slow grid
 * and dead session (kept -- matches ViewerSession
 * 8 s pattern -- recorded, not silently changed).
 * Pending honestly: Qt6 QDialog banner/retry wiring
 * (no BuyLand surface in src/ yet), base linux .so
 * covenant/purchase session calls, live grid leg.
 * Contract + harness proof only. */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::buyland {

inline constexpr int kPr = 366;
inline constexpr const char* kMergeSha =
    "1b188f0068d1c536332b76c0c0b6f2d30a7efe79";
inline constexpr const char* kHeadSha =
    "705bb7a5456b58ac93de466dc0c0b6f2d30a7efe79";
inline constexpr const char* kBaseSha =
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr int kFiles = 3;
inline constexpr int kAdditions = 128;
inline constexpr int kDeletions = 29;
inline constexpr int64_t kCovenantReplyTimeoutMs = 8000;
inline constexpr int kRetryMinHeightPx = 48;
inline constexpr int kBannerBorderPx = 1;
inline constexpr int kBannerPadXPx = 12;
inline constexpr int kBannerPadYPx = 10;
inline constexpr int kBannerSpacingPx = 8;
inline constexpr int kBannerIconPx = 18;
inline constexpr int kErrorMessageCap = 200;

inline constexpr const char* kTimeoutString =
    "Timed out waiting for simulator reply.";
inline constexpr const char* kRequestFailedString =
    "Unable to fetch covenant.";
inline constexpr const char* kDisconnectedString =
    "Not connected to a simulator.";
inline constexpr const char* kRejectedFormat =
    "Land purchase blocked: %1$s";
inline constexpr const char* kRetryObjectName =
    "buy_land_covenant_retry_btn";
inline constexpr const char* kBannerObjectName =
    "buy_land_submission_error";

enum class CovenantState : int {
  Loading = 0, Failed = 1, Ready = 2
};
enum class EditKind : int {
  OwnershipMode = 0, GroupPick = 1,
  CovenantAcceptance = 2, CovenantRetry = 3,
  SubmitStart = 4, SubmitSent = 5,
  ParcelChange = 6, DialogReopen = 7
};

/* Sanitise a raw exception message for display:
 * strip control chars, trim, cap. Empty -> "". */
inline std::string sanitiseMessage(const std::string& in) {
  std::string out;
  for (char c : in) {
    unsigned char u = static_cast<unsigned char>(c);
    if (u < 0x20 || u == 0x7f) continue;
    out += c;
    if ((int)out.size() >= kErrorMessageCap) break;
  }
  size_t b = out.find_first_not_of(' ');
  if (b == std::string::npos) return "";
  size_t e = out.find_last_not_of(' ');
  return out.substr(b, e - b + 1);
}

class BuyLandErrorPolicy {
 public:
  /* D-1: open dialog. covenantPresent -> Ready, no
   * request. Else Loading + one request issued for
   * this generation; returns generation token.
   * Reopen clears submission error (D-5 hardened). */
  int open(bool covenantPresent, int64_t nowMs) {
    submissionError_.clear();
    return begin(covenantPresent, nowMs);
  }
  int begin(bool covenantPresent, int64_t nowMs) {
    generation_++;
    if (covenantPresent) {
      state_ = CovenantState::Ready;
      requestIssued_ = false;
    } else {
      state_ = CovenantState::Loading;
      requestIssued_ = true;
      deadlineMs_ = nowMs + kCovenantReplyTimeoutMs;
    }
    failureMessage_.clear();
    return generation_;
  }
  /* D-2: synchronous request/fetch failure. Stale
   * generation (superseded/cancelled) is ignored --
   * cancellation is never an error state. */
  bool onRequestThrew(int generation,
                      const std::string& message) {
    if (generation != generation_) return false;
    if (state_ == CovenantState::Ready) return false;
    state_ = CovenantState::Failed;
    std::string clean = sanitiseMessage(message);
    failureMessage_ = clean.empty()
        ? kRequestFailedString : clean;
    return true;
  }
  /* D-2: clock tick; timeout only from Loading. */
  bool onTick(int64_t nowMs) {
    if (state_ != CovenantState::Loading) return false;
    if (nowMs < deadlineMs_) return false;
    state_ = CovenantState::Failed;
    failureMessage_ = kTimeoutString;
    return true;
  }
  /* D-2: covenant reply. Present id -> Ready from
   * Loading (cancels timeout) or Failed (late
   * recovery). Null id reply changes nothing. */
  bool onCovenantReply(bool covenantPresent) {
    if (!covenantPresent) return false;
    if (state_ == CovenantState::Ready) return false;
    state_ = CovenantState::Ready;
    failureMessage_.clear();
    return true;
  }
  /* D-3: retry only from Failed. Clears submission
   * error, new generation, re-issues request.
   * Returns new generation, or 0 if refused. */
  int retry(int64_t nowMs) {
    if (state_ != CovenantState::Failed) return 0;
    submissionError_.clear();
    retryNonce_++;
    return begin(false, nowMs);
  }
  /* D-4: submission outcomes. Rejected/Disconnected
   * set inline error AND return the same message
   * for the status callback (dual delivery). */
  std::string onRejected(const std::string& reason) {
    std::string msg = "Land purchase blocked: " +
        sanitiseMessage(reason);
    submissionError_ = msg;
    return msg;
  }
  std::string onDisconnected() {
    std::string msg = std::string("Land purchase "
        "blocked: ") + kDisconnectedString;
    submissionError_ = msg;
    return msg;
  }
  void onSent() { submissionError_.clear(); }
  /* D-5: every edit kind clears the banner. */
  void onEdit(EditKind) { submissionError_.clear(); }

  CovenantState state() const { return state_; }
  const std::string& failureMessage() const {
    return failureMessage_; }
  const std::string& submissionError() const {
    return submissionError_; }
  bool bannerVisible() const {
    return !submissionError_.empty(); }
  bool requestIssued() const { return requestIssued_; }
  int generation() const { return generation_; }
  int retryNonce() const { return retryNonce_; }
  int64_t deadlineMs() const { return deadlineMs_; }

 private:
  CovenantState state_ = CovenantState::Loading;
  std::string failureMessage_;
  std::string submissionError_;
  bool requestIssued_ = false;
  int generation_ = 0;
  int retryNonce_ = 0;
  int64_t deadlineMs_ = 0;
};

inline bool planOk(bool effectScopedRequest,
                   bool timeout8s,
                   bool replyCancelsTimeout,
                   bool reachableRetry48,
                   bool retryNoDiscardedRequest,
                   bool inlineBannerDualDelivery,
                   bool bannerClearingEdits,
                   bool politeNoFocusSteal,
                   bool themeTokensNoHardcodedColour,
                   bool localizedStrings) {
  return effectScopedRequest && timeout8s &&
         replyCancelsTimeout && reachableRetry48 &&
         retryNoDiscardedRequest &&
         inlineBannerDualDelivery &&
         bannerClearingEdits && politeNoFocusSteal &&
         themeTokensNoHardcodedColour &&
         localizedStrings;
}

}  // namespace linkpoint::buyland
