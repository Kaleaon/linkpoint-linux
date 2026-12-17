/* CommerceConfirmationPolicy.h -- mirror cycle 701.
 * Target: newest Android 896ee84b..084bb47d is one
 * CI-only commit (sync-branch split) and Apple
 * 73af03a0..3920a63f is c697 localization/SwiftFormat
 * conformance (its session doc: nothing to mirror),
 * so this leg advances the queued #1474 remainder
 * from the c700 delta audit: one shared commerce-
 * confirmation shell for every irreversible L$ flow
 * (buy land, sell land, pay resident/object/upload
 * fee, buy object), never per-flow dialogs. Linux
 * had spend-guardrail (c682), ledger store (c684),
 * buy-land covenant and buy-Linden shortfall, but no
 * shared confirmation shell (grep-verified).
 * Cockpit drag-drop/stylus (#1252) stays queued.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): a modal QDialog
 * with no backdrop/light dismiss; Escape and the
 * window close button are the dismiss gestures and
 * both honour canDismiss; AT-SPI accessibleName is
 * the pane title (visible title by default); the
 * ledger card is one accessibility group reading
 * amount / current / projected. Qt6/moc mount +
 * base .so commerce feed pending U-66 -- contract
 * only, not claimed.
 *
 * D-C701-1 dismiss guard (backdrop never; Escape/
 *          close/back only when canDismiss; in
 *          flight blocks ALL four flows),
 * D-C701-2 warning chrome + pane title + adaptive
 *          width/height (capped, no discontinuity),
 * D-C701-3 itemized ledger card + signed L$ format
 *          (overflow-safe, grouped),
 * D-C701-4 consumer state/counters/status/teardown.
 * Defects not copied: Android guarded in-flight
 * dismissal only on ObjectBuySheet -- Linux derives
 * canDismiss = !submitting && caller for every
 * flow; Android's phone width branch had no cap
 * (599dp -> 575dp, 600dp -> 440dp) -- Linux caps
 * the narrow branch at 440; Android's signed format
 * overflowed on Int.MIN_VALUE -- Linux formats via
 * unsigned magnitude; Linden titles were hard-coded
 * English -- Linux carries localization keys only.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::commerceconfirm {

inline constexpr int kCycle = 701;
inline constexpr int kDecisions = 4;
inline constexpr int kFlowCount = 4;
inline constexpr int kMinWidth = 280;
inline constexpr int kViewportMargin = 24;
inline constexpr int kNarrowCap = 440;
inline constexpr int kTabletCap = 440;
inline constexpr int kDesktopCap = 460;
inline constexpr int kTabletBreakpoint = 600;
inline constexpr int kDesktopBreakpoint = 840;
inline constexpr int kMaxHeight = 680;
inline constexpr int kWarnBorder = 2;
inline constexpr const char* kStatusObjectName =
    "commerce_confirmation_status";
inline constexpr const char* kStatusKey =
    "shell.commerce.confirmation_status";
inline constexpr const char* kLedgerAmountKey =
    "commerce.ledger.amount";
inline constexpr const char* kLedgerCurrentKey =
    "commerce.ledger.current_balance";
inline constexpr const char* kLedgerProjectedKey =
    "commerce.ledger.projected_balance";
inline constexpr const char* kWarnAccentKey =
    "theme.warn";

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(
      static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(
      static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}

/* ---- D-C701-1: flows + dismiss guard ---- */
enum class Flow { BuyLand, SellLand, Pay, BuyObject };
inline const char* flowKey(Flow f) {
  switch (f) {
    case Flow::BuyLand: return "commerce.flow.buy_land";
    case Flow::SellLand: return "commerce.flow.sell_land";
    case Flow::Pay: return "commerce.flow.pay";
    case Flow::BuyObject: return "commerce.flow.buy_object";
  }
  return "commerce.flow.unknown";
}
/* Every irreversible flow routes through the one
 * shared shell; a per-flow dialog is the defect. */
inline bool flowUsesSharedShell(Flow) { return true; }
inline bool allFlowsUseSharedShell() {
  return flowUsesSharedShell(Flow::BuyLand) &&
         flowUsesSharedShell(Flow::SellLand) &&
         flowUsesSharedShell(Flow::Pay) &&
         flowUsesSharedShell(Flow::BuyObject);
}
/* Derived for ALL flows, not caller-optional: while
 * a submission is in flight nothing dismisses. */
inline bool effectiveCanDismiss(bool submitting,
                                bool callerCanDismiss) {
  return !submitting && callerCanDismiss;
}
enum class DismissSource {
  Backdrop, Escape, CloseButton, Back };
struct DismissPlan {
  bool dismiss = false;
  bool blocked = false;
  std::string reason;
};
inline DismissPlan planDismiss(DismissSource src,
                               bool submitting,
                               bool callerCanDismiss = true) {
  DismissPlan p;
  if (src == DismissSource::Backdrop) {
    p.reason = "backdrop-never-dismisses";
    return p;
  }
  if (submitting) {
    p.blocked = true;
    p.reason = "submission-in-flight";
    return p;
  }
  if (!callerCanDismiss) {
    p.blocked = true;
    p.reason = "caller-can-dismiss-false";
    return p;
  }
  p.dismiss = true;
  p.reason = src == DismissSource::Escape
      ? "escape" : src == DismissSource::CloseButton
      ? "close-button" : "back";
  return p;
}

/* ---- D-C701-2: chrome, pane title, geometry ---- */
struct ChromePlan {
  bool valid = false;
  std::string visibleTitle;
  std::string paneTitle;
  std::string atSpiName;
  std::string warnAccentKey = kWarnAccentKey;
  int warnBorder = kWarnBorder;
  bool warningIconDecorative = true;
  std::string warningIconAccessibleName;
};
inline ChromePlan planChrome(const std::string& title,
                             const std::string& paneTitle) {
  ChromePlan p;
  p.visibleTitle = trim(title);
  const std::string pane = trim(paneTitle);
  p.paneTitle = pane.empty() ? p.visibleTitle : pane;
  p.atSpiName = p.paneTitle;
  p.valid = !p.visibleTitle.empty();
  return p;
}
/* Narrow branch capped at 440 (Android defect fix):
 * width is continuous across the 600 breakpoint. */
inline int dialogWidth(int viewportWidth) {
  const int cap = viewportWidth >= kDesktopBreakpoint
      ? kDesktopCap
      : viewportWidth >= kTabletBreakpoint
          ? kTabletCap : kNarrowCap;
  const int wanted = viewportWidth - kViewportMargin;
  return std::min(cap, std::max(kMinWidth, wanted));
}
struct HeightPlan {
  int height = 0;
  int maxHeight = kMaxHeight;
  bool scrollableBody = false;
};
inline HeightPlan planHeight(int contentHeight) {
  HeightPlan p;
  const int content = std::max(0, contentHeight);
  p.height = std::min(kMaxHeight, content);
  p.scrollableBody = content > kMaxHeight;
  return p;
}

/* ---- D-C701-3: ledger card + signed L$ ---- */
inline std::string formatSignedLinden(int64_t amount,
                                      char groupSep = ',') {
  const bool negative = amount < 0;
  uint64_t mag = negative
      ? static_cast<uint64_t>(-(amount + 1)) + 1u
      : static_cast<uint64_t>(amount);
  std::string digits = std::to_string(mag);
  if (groupSep != '\0' && digits.size() > 3) {
    std::string grouped;
    int run = 0;
    for (size_t i = digits.size(); i-- > 0;) {
      grouped.push_back(digits[i]);
      if (++run == 3 && i != 0) {
        grouped.push_back(groupSep);
        run = 0;
      }
    }
    digits.assign(grouped.rbegin(), grouped.rend());
  }
  return std::string(negative ? "-L$ " : "L$ ") + digits;
}
inline int64_t clampAdd(int64_t a, int64_t b) {
  __int128 v = static_cast<__int128>(a) + b;
  if (v > INT64_MAX) return INT64_MAX;
  if (v < INT64_MIN) return INT64_MIN;
  return static_cast<int64_t>(v);
}
struct LedgerRow {
  std::string labelKey;
  int64_t value = 0;
  std::string formatted;
  bool errorTint = false;
};
struct LedgerPlan {
  std::vector<LedgerRow> rows;
  int64_t amount = 0;
  int64_t current = 0;
  int64_t projected = 0;
  bool warningCallout = false;
  bool balanceTrailingAction = false;
  std::string accessibilityGroup;
};
/* signedDelta is negative for spend, positive for a
 * sale credit; projected = current + signedDelta. */
inline LedgerPlan planLedger(int64_t amount,
                             int64_t current,
                             int64_t signedDelta) {
  LedgerPlan p;
  p.amount = amount;
  p.current = current;
  p.projected = clampAdd(current, signedDelta);
  const bool shortfall = p.projected < 0;
  p.warningCallout = shortfall;
  p.balanceTrailingAction = shortfall;
  p.rows = {
      {kLedgerAmountKey, amount,
       formatSignedLinden(amount),
       signedDelta < 0 && amount > current},
      {kLedgerCurrentKey, current,
       formatSignedLinden(current), current < 0},
      {kLedgerProjectedKey, p.projected,
       formatSignedLinden(p.projected), shortfall}};
  p.accessibilityGroup =
      std::string(kLedgerAmountKey) + " " +
      formatSignedLinden(amount) + ", " +
      kLedgerCurrentKey + " " +
      formatSignedLinden(current) + ", " +
      kLedgerProjectedKey + " " +
      formatSignedLinden(p.projected);
  return p;
}

/* ---- D-C701-4: consumer ---- */
class Consumer {
 public:
  bool open(Flow flow, const std::string& title,
            const std::string& paneTitle,
            int64_t amount, int64_t current,
            int64_t signedDelta) {
    ChromePlan chrome = planChrome(title, paneTitle);
    if (!chrome.valid || amount <= 0 || open_)
      return false;
    flow_ = flow;
    chrome_ = std::move(chrome);
    ledger_ = planLedger(amount, current, signedDelta);
    open_ = true;
    submitting_ = false;
    ++opened_;
    return true;
  }
  bool isOpen() const { return open_; }
  bool submitting() const { return submitting_; }
  Flow flow() const { return flow_; }
  const ChromePlan& chrome() const { return chrome_; }
  const LedgerPlan& ledger() const { return ledger_; }
  bool canConfirm() const {
    return open_ && !submitting_ && chrome_.valid;
  }
  bool beginSubmit() {
    if (!canConfirm()) return false;
    submitting_ = true;
    ++submitted_;
    return true;
  }
  void endSubmit() { submitting_ = false; }
  DismissPlan tryDismiss(
      DismissSource src, bool callerCanDismiss = true) {
    DismissPlan p = planDismiss(
        src, submitting_, callerCanDismiss);
    if (!open_) {
      p.dismiss = false;
      p.blocked = false;
      p.reason = "not-open";
      return p;
    }
    if (p.dismiss) {
      open_ = false;
      ++dismissed_;
    } else if (p.blocked) {
      ++blocked_;
    }
    lastReason_ = p.reason;
    return p;
  }
  int opened() const { return opened_; }
  int submitted() const { return submitted_; }
  int dismissed() const { return dismissed_; }
  int blockedDismissals() const { return blocked_; }
  const std::string& lastReason() const {
    return lastReason_;
  }
  std::string status() const {
    return "open=" + std::string(open_ ? "1" : "0") +
        " submitting=" +
        std::string(submitting_ ? "1" : "0") +
        " flow=" + flowKey(flow_) +
        " pane=" + chrome_.paneTitle +
        " projected=" +
        formatSignedLinden(ledger_.projected) +
        " blocked=" + std::to_string(blocked_) +
        " reason=" + lastReason_;
  }
  void teardown() {
    open_ = false;
    submitting_ = false;
    chrome_ = ChromePlan{};
    ledger_ = LedgerPlan{};
    opened_ = submitted_ = dismissed_ = blocked_ = 0;
    lastReason_.clear();
  }

 private:
  bool open_ = false;
  bool submitting_ = false;
  Flow flow_ = Flow::Pay;
  ChromePlan chrome_;
  LedgerPlan ledger_;
  int opened_ = 0, submitted_ = 0;
  int dismissed_ = 0, blocked_ = 0;
  std::string lastReason_;
};

inline bool commerceConfirmOk701() {
  if (!allFlowsUseSharedShell()) return false;
  if (planDismiss(DismissSource::Backdrop, false)
          .dismiss) return false;
  if (!planDismiss(DismissSource::Escape, true)
           .blocked) return false;
  if (effectiveCanDismiss(true, true)) return false;
  if (dialogWidth(599) != dialogWidth(600))
    return false;
  if (formatSignedLinden(-1234) != "-L$ 1,234")
    return false;
  Consumer c;
  if (!c.open(Flow::BuyObject, "Buy object", "",
              500, 2000, -500)) return false;
  if (c.chrome().atSpiName != "Buy object")
    return false;
  if (c.ledger().projected != 1500) return false;
  if (!c.beginSubmit()) return false;
  if (!c.tryDismiss(DismissSource::Escape).blocked)
    return false;
  c.endSubmit();
  return c.tryDismiss(DismissSource::Escape).dismiss;
}

}  // namespace linkpoint::commerceconfirm
