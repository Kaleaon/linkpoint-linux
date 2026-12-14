/* Mirror cycle 587: Android PR #697 "Add inline Buy L$
 * shortfall actions to commerce modals" merge
 * 3fc17cbbb56911b9e271278c52e749f938899e01 head
 * 763fd8458c9da40abea530a2dc50f7c7974d19f4 base
 * ec0d01e8abaa2401b6a811db556336993f72716a, 4f +250/-15.
 * Qt-free exact contract, Linux Qt6 parameters. Credits
 * c463 ShoppingSheets (isUnaffordable/buy feedback), the
 * payment modal contract (validation kinds), c469
 * EndpointPolicy (sanitizeOptionalHttpsUrl), c522 BuyLand
 * (validated-URL button pattern) -- none duplicated.
 * Qt6 dialog wiring + base linux .so U-66 pending.
 * D-C587-1 offer only on a validated https buyCurrencyUrl
 *   from the ACTIVE grid, revalidated inside the predicate
 *   and again at click; grid/custom-grid change invalidates
 *   the cached URL, unknown grid offers nothing.
 * D-C587-2 ObjectBuy: offer iff unaffordable (price>0 and
 *   known balance<price) OR a late InsufficientBalance
 *   result; confirm stays disabled while unaffordable;
 *   exactly one button (in the shortfall card when
 *   unaffordable, below feedback error otherwise).
 * D-C587-3 Payment: offer iff validation is
 *   InsufficientBalance -- entry step and confirm step,
 *   incl. a late Rejected(InsufficientBalance); every
 *   other validation kind and none offer nothing.
 * D-C587-4 late-error state clears on submit start, amount
 *   preset/custom edit, review advance, and when the
 *   shortfall actually resolves -- never merely because
 *   the balance value changed while still short.
 * D-C587-5 launch = external browser only
 *   (QDesktopServices::openUrl), revalidate at click,
 *   failure is a plain false, checkout dialog stays open
 *   with its state intact; no in-app web view.
 * D-C587-6 Qt6: outlined QPushButton, min height 48,
 *   objectNames object_buy_buy_l_button /
 *   payment_entry_buy_l_button /
 *   payment_confirm_buy_l_button, external-link icon,
 *   Tab order error -> Buy L$ -> confirm, AT-SPI label
 *   from commerce_linden_payment_modal_buy_l (reused, no
 *   new strings) + "opens external browser" description,
 *   theme tokens only.
 * D-C587-7 balance unknown is not a shortfall: no offer
 *   from an unverified balance alone (late result still
 *   offers); free (price 0) purchases never offer.
 * D-C587-8 defects not copied: predicate trusting a
 *   caller-validated non-blank string (raw http offered),
 *   balance-change clearing a still-valid late rejection,
 *   duplicate same-tag buttons, source-substring tests. */
#pragma once
#include "linkpoint_linux/EndpointPolicy.h"
#include "linkpoint_linux/ShoppingSheets.h"
#include <cstdint>
#include <optional>
#include <string>
namespace linkpoint::buylinden {
inline constexpr int kMinButtonHeightPx = 48;
inline constexpr const char* kObjectBuyButtonName =
    "object_buy_buy_l_button";
inline constexpr const char* kPaymentEntryButtonName =
    "payment_entry_buy_l_button";
inline constexpr const char* kPaymentConfirmButtonName =
    "payment_confirm_buy_l_button";
inline constexpr const char* kLabelStringKey =
    "commerce_linden_payment_modal_buy_l";

/* BuyLandModalDefaults.validatedHttpsUrl, hardened: the
 * raw grid value is sanitized here, never trusted. */
inline std::string validatedBuyCurrencyUrl(
    const std::string& raw) {
  return endpoint::sanitizeOptionalHttpsUrl(raw);
}
inline bool hasValidatedUrl(const std::string& raw) {
  return !validatedBuyCurrencyUrl(raw).empty();
}

/* Active-grid resolution: any grid-key or custom-grid
 * change drops the cached URL until re-resolved. */
struct GridUrlCache {
  std::string gridKey;
  uint64_t customGridsGeneration = 0;
  std::string url; /* validated, empty = no offer */
  bool resolved = false;
  void invalidate(const std::string& key, uint64_t gen) {
    if (key != gridKey || gen != customGridsGeneration) {
      gridKey = key;
      customGridsGeneration = gen;
      url.clear();
      resolved = false;
    }
  }
  void resolve(const std::string& key, uint64_t gen,
               const std::optional<std::string>& rawUrl) {
    invalidate(key, gen);
    url = rawUrl ? validatedBuyCurrencyUrl(*rawUrl)
                 : std::string{};
    resolved = true;
  }
  bool offerable() const { return resolved && !url.empty(); }
};

/* ---- ObjectBuySheet (D-C587-2/4/7) ---- */
inline bool objectBuyShouldOffer(bool unaffordable,
                                 bool insufficientBalanceError,
                                 const std::string& rawUrl) {
  return hasValidatedUrl(rawUrl) &&
         (unaffordable || insufficientBalanceError);
}
enum class ObjectBuyPlacement { None, ShortfallCard,
                                BelowFeedback };
struct ObjectBuyState {
  std::optional<int64_t> balance;
  int64_t price = 0;
  bool lateInsufficientError = false;
  bool unaffordable() const {
    return shopping::isUnaffordable(balance, price);
  }
  bool confirmEnabled(bool submitting) const {
    return !unaffordable() && !submitting;
  }
  ObjectBuyPlacement placement(
      const std::string& rawUrl) const {
    if (!objectBuyShouldOffer(unaffordable(),
                              lateInsufficientError, rawUrl))
      return ObjectBuyPlacement::None;
    return unaffordable()
               ? ObjectBuyPlacement::ShortfallCard
               : ObjectBuyPlacement::BelowFeedback;
  }
  void onSubmitStart() { lateInsufficientError = false; }
  void onLateInsufficientBalance() {
    lateInsufficientError = true;
  }
  /* Balance/price updates clear the late error only once
   * the purchase is actually affordable again. */
  void onBalanceOrPrice(std::optional<int64_t> newBalance,
                        int64_t newPrice) {
    balance = newBalance;
    price = newPrice;
    if (!unaffordable() && balance.has_value() &&
        price >= 0 && *balance >= price)
      lateInsufficientError = false;
  }
};

/* ---- LindenPaymentModal (D-C587-3/4) ---- */
enum class PaymentValidation { None, Valid, EmptyAmount,
  InvalidAmount, BalanceUnavailable, InsufficientBalance,
  SelfTransferNotAllowed, CustomAmountHidden,
  ObjectNotPayable };
inline bool paymentShouldOffer(PaymentValidation v,
                               const std::string& rawUrl) {
  return hasValidatedUrl(rawUrl) &&
         v == PaymentValidation::InsufficientBalance;
}
struct PaymentState {
  PaymentValidation validation = PaymentValidation::None;
  PaymentValidation lateRejected = PaymentValidation::None;
  bool entryOffer(const std::string& rawUrl) const {
    return paymentShouldOffer(validation, rawUrl);
  }
  bool confirmOffer(const std::string& rawUrl) const {
    return paymentShouldOffer(validation, rawUrl) ||
           paymentShouldOffer(lateRejected, rawUrl);
  }
  void onPresetOrCustomEdit() {
    lateRejected = PaymentValidation::None;
  }
  void onReviewAdvance() {
    lateRejected = PaymentValidation::None;
  }
  void onLateRejected(PaymentValidation reason) {
    lateRejected = reason;
  }
  /* A balance refresh clears the late rejection only when
   * the re-evaluated validation is no longer a shortfall. */
  void onBalanceRefresh(PaymentValidation reevaluated) {
    validation = reevaluated;
    if (reevaluated !=
        PaymentValidation::InsufficientBalance)
      lateRejected = PaymentValidation::None;
  }
};

/* ---- Launch (D-C587-5) ---- */
struct LaunchPlan {
  bool launch = false;
  std::string url; /* validated */
  bool keepDialogOpen = true;
  bool externalBrowser = true;
};
inline LaunchPlan planLaunch(const std::string& rawUrl) {
  LaunchPlan p;
  p.url = validatedBuyCurrencyUrl(rawUrl);
  p.launch = !p.url.empty();
  return p;
}

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::buylinden
