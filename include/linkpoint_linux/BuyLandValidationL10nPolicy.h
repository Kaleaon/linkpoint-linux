/* BuyLandValidationL10nPolicy - c808.
 * Origin: Android a9d51b36 "i18n(commerce):
 * localize buy-land validation reasons"
 * (452874dd..a9d51b36 1c/13f; Apple
 * c3a609af..ba46bc63 conditional-import +
 * encapsulation only, no Linux contract).
 * Eleven validation reasons moved from
 * hardcoded English to new keys x11 locales;
 * production callers in BuyLandModal and
 * EstateTools (buy + BUY_PASS) now use the
 * localized overload, English seam kept for
 * host tests only. Linux gap grep-verified:
 * no commerce_buy_land_validation_* nor
 * commerce_buy_land_rejected key existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; buy-land and estate
 * tools are Qt dialogs, KEY contract shared,
 * no Compose parameter copied.
 *
 * D-C808-1 catalogue: 12 keys sorted,
 *   KEY-only: commerce_buy_land_rejected
 *   (pre-existing upstream wrapper, %1$s
 *   exactly once) + 11 new x11
 *   commerce_buy_land_validation_* keys;
 *   insufficient_balance and
 *   missing_group_power take %1$s exactly
 *   once, the other nine take zero args.
 * D-C808-2 reason mapping: Valid resolves
 *   to empty text with no key and is never
 *   wrapped/announced; each of the eleven
 *   failure reasons maps to exactly its own
 *   key (no-parcel, not-for-sale, invalid
 *   price, restricted buyer, balance
 *   unavailable, insufficient balance,
 *   covenant not loaded, covenant not
 *   accepted, no eligible group, missing
 *   group power, pass not enabled);
 *   unknown reason code is invalid, never
 *   defaulted to another reason.
 * D-C808-3 arguments: insufficient-balance
 *   arg is the locale-formatted L$ shortfall
 *   supplied verbatim (formatting upstream,
 *   never re-parsed/localized here; blank
 *   formatted amount is invalid); group
 *   name inserted verbatim (never localized,
 *   padded/blank preserved); a template
 *   missing/duplicating %1$s or carrying
 *   another conversion is invalid; rejected
 *   wrapper embeds the resolved validation
 *   text exactly once, same text inline
 *   (BUY_PASS) and wrapped (buy/estate).
 * D-C808-4 consumer: missing locale shows
 *   the KEY itself; stable Qt objectNames
 *   never localized; polite AT-SPI
 *   announcement is the message alone;
 *   counters per surface plus unknown-key;
 *   teardown clears and refuses.
 * Defects not copied: hardcoded English
 * reasons, English masking a missing
 * locale, reason/key swap, Valid wrapped
 * as rejection, shortfall/group arg
 * dropped, duplicated or localized,
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::buylandvalidation {

inline constexpr int kCycle = 808;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 12;
inline constexpr int kNewKeyCount = 11;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kRejectedKey =
    "commerce_buy_land_rejected";
inline constexpr const char* kBalanceUnavailableKey =
    "commerce_buy_land_validation_balance_unavailable";
inline constexpr const char* kCovenantNotAcceptedKey =
    "commerce_buy_land_validation_covenant_not_accepted";
inline constexpr const char* kCovenantNotLoadedKey =
    "commerce_buy_land_validation_covenant_not_loaded";
inline constexpr const char* kInsufficientBalanceKey =
    "commerce_buy_land_validation_insufficient_balance";
inline constexpr const char* kInvalidPriceKey =
    "commerce_buy_land_validation_invalid_price";
inline constexpr const char* kMissingGroupPowerKey =
    "commerce_buy_land_validation_missing_group_power";
inline constexpr const char* kNoEligibleGroupKey =
    "commerce_buy_land_validation_no_eligible_group";
inline constexpr const char* kNoParcelKey =
    "commerce_buy_land_validation_no_parcel";
inline constexpr const char* kNotForSaleKey =
    "commerce_buy_land_validation_not_for_sale";
inline constexpr const char* kPassNotEnabledKey =
    "commerce_buy_land_validation_pass_not_enabled";
inline constexpr const char* kRestrictedBuyerKey =
    "commerce_buy_land_validation_restricted_buyer";
inline constexpr const char* kStatusObjectName =
    "buy_land_validation_l10n_status";
inline constexpr const char* kStatusKey =
    "commerce.buy_land_validation.l10n_status";
inline constexpr const char* kUnknownKey =
    "buy_land_validation_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kRejectedKey, kBalanceUnavailableKey,
      kCovenantNotAcceptedKey, kCovenantNotLoadedKey,
      kInsufficientBalanceKey, kInvalidPriceKey,
      kMissingGroupPowerKey, kNoEligibleGroupKey,
      kNoParcelKey, kNotForSaleKey, kPassNotEnabledKey,
      kRestrictedBuyerKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

enum class Reason : int {
  Valid = 0,
  NoParcelSelected,
  NotForSale,
  InvalidPrice,
  RestrictedToAnotherBuyer,
  BalanceUnavailable,
  InsufficientBalance,
  CovenantNotLoaded,
  CovenantNotAccepted,
  NoEligibleGroupSelected,
  MissingGroupLandDeedPower,
  PassNotEnabled,
};

inline const char* keyFor(Reason r) {
  switch (r) {
    case Reason::Valid: return nullptr;
    case Reason::NoParcelSelected: return kNoParcelKey;
    case Reason::NotForSale: return kNotForSaleKey;
    case Reason::InvalidPrice: return kInvalidPriceKey;
    case Reason::RestrictedToAnotherBuyer:
      return kRestrictedBuyerKey;
    case Reason::BalanceUnavailable:
      return kBalanceUnavailableKey;
    case Reason::InsufficientBalance:
      return kInsufficientBalanceKey;
    case Reason::CovenantNotLoaded:
      return kCovenantNotLoadedKey;
    case Reason::CovenantNotAccepted:
      return kCovenantNotAcceptedKey;
    case Reason::NoEligibleGroupSelected:
      return kNoEligibleGroupKey;
    case Reason::MissingGroupLandDeedPower:
      return kMissingGroupPowerKey;
    case Reason::PassNotEnabled:
      return kPassNotEnabledKey;
  }
  return nullptr;
}
inline bool takesArg(Reason r) {
  return r == Reason::InsufficientBalance ||
         r == Reason::MissingGroupLandDeedPower;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool isValidReason = false;
  std::string announcement() const {
    return isValidReason ? std::string() : text;
  }
};

/* Substitute the single %1$s; reject missing,
 * duplicated, or other conversions. */
inline bool substitute(const std::string& tmpl,
                       const std::string& arg,
                       std::string* out) {
  const std::string needle = "%1$s";
  std::size_t pos = tmpl.find(needle);
  if (pos == std::string::npos) return false;
  if (tmpl.find(needle, pos + needle.size()) !=
      std::string::npos)
    return false;
  for (std::size_t i = 0; i < tmpl.size(); ++i)
    if (tmpl[i] == '%' && i != pos) return false;
  *out = tmpl.substr(0, pos) + arg +
         tmpl.substr(pos + needle.size());
  return true;
}

inline Message validationSummary(Reason reason,
                                 const std::string& resolved,
                                 const std::string& arg) {
  Message out;
  out.objectName = "buy_land_validation_error";
  if (reason == Reason::Valid) {
    out.key = nullptr;
    out.valid = true;
    out.isValidReason = true;
    return out;
  }
  const char* key = keyFor(reason);
  if (!key) return out;  // unknown code: invalid
  out.key = key;
  if (blank(resolved)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  if (!takesArg(reason)) {
    if (resolved.find('%') != std::string::npos)
      return out;
    out.text = resolved;
    out.valid = true;
    return out;
  }
  if (reason == Reason::InsufficientBalance &&
      blank(arg))
    return out;
  out.valid = substitute(resolved, arg, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}
inline Message validationSummaryCode(
    int code, const std::string& resolved,
    const std::string& arg) {
  if (code < 0 ||
      code > static_cast<int>(Reason::PassNotEnabled)) {
    Message out;
    out.objectName = "buy_land_validation_error";
    return out;
  }
  return validationSummary(static_cast<Reason>(code),
                           resolved, arg);
}

/* Wrap a failure summary in the rejected key;
 * Valid is never wrapped. */
inline Message rejected(const Message& summary,
                        const std::string& resolvedWrapper) {
  Message out;
  out.key = kRejectedKey;
  out.objectName = "buy_land_submission_error";
  if (!summary.valid || summary.isValidReason)
    return out;
  if (blank(resolvedWrapper)) {
    out.text = kRejectedKey;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid =
      substitute(resolvedWrapper, summary.text, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}

class Policy {
 public:
  Message summary(Reason reason,
                  const std::string& resolved,
                  const std::string& arg) {
    if (tornDown_) return refused();
    ++summary_;
    return validationSummary(reason, resolved, arg);
  }
  Message wrap(const Message& s,
               const std::string& resolvedWrapper) {
    if (tornDown_) return refused();
    ++wrap_;
    return rejected(s, resolvedWrapper);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t summaryCount() const { return summary_; }
  int64_t wrapCount() const { return wrap_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    summary_ = wrap_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t summary_ = 0, wrap_ = 0, unknown_ = 0;
};

inline bool buyLandValidationOk808() {
  Policy p;
  auto valid = p.summary(Reason::Valid, "ignored", "");
  auto noParcel =
      validationSummary(Reason::NoParcelSelected, "NP-x", "");
  auto shortfall = validationSummary(
      Reason::InsufficientBalance, "Short %1$s.", "L$ 42");
  auto shortfallBlank = validationSummary(
      Reason::InsufficientBalance, "Short %1$s.", " ");
  auto group = validationSummary(
      Reason::MissingGroupLandDeedPower, "No power in %1$s.",
      "  Kal Group ");
  auto dup = validationSummary(
      Reason::MissingGroupLandDeedPower, "%1$s %1$s", "G");
  auto stray = validationSummary(Reason::NotForSale,
                                 "Sale %1$s", "");
  auto missing =
      validationSummary(Reason::PassNotEnabled, " ", "");
  auto unknown = validationSummaryCode(99, "X", "");
  auto wrapped = p.wrap(noParcel, "Rejected: %1$s");
  auto wrappedValid = rejected(valid, "Rejected: %1$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  /* Every failure reason has a distinct known key. */
  bool distinct = true;
  for (int i = 1; i <= 11; ++i) {
    const char* k = keyFor(static_cast<Reason>(i));
    distinct = distinct && k && isKnownKey(k);
    for (int j = 1; j < i; ++j)
      distinct = distinct &&
                 std::strcmp(k, keyFor(
                     static_cast<Reason>(j))) != 0;
  }
  return kCycle == 808 && kDecisions == 4 &&
         kKeyCount == 12 && kNewKeyCount == 11 &&
         kLocaleCount == 11 && ordered && distinct &&
         !isKnownKey("commerce_buy_land_validation_unknown") &&
         valid.valid && valid.isValidReason &&
         valid.text.empty() && valid.key == nullptr &&
         valid.announcement().empty() &&
         noParcel.text == "NP-x" &&
         noParcel.key == kNoParcelKey &&
         shortfall.valid &&
         shortfall.text == "Short L$ 42." &&
         !shortfallBlank.valid && group.valid &&
         group.text == "No power in   Kal Group ." &&
         !dup.valid && !stray.valid &&
         missing.keyShown &&
         missing.text == kPassNotEnabledKey &&
         !unknown.valid && wrapped.valid &&
         wrapped.text == "Rejected: NP-x" &&
         wrapped.key == kRejectedKey &&
         !wrappedValid.valid &&
         p.summaryCount() == 1 && p.wrapCount() == 1 &&
         p.unknown() == 0;
}

}  // namespace linkpoint::buylandvalidation
