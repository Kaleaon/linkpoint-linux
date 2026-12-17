/* LocalizedMessageBannerPolicy — mirror cycle 690 (Linux).
 *
 * Genuine delta: iOS 214f6f2f (c689, G-688-1)
 * LocalizedMessage banner action controls +
 * explicit acknowledge-to-login. Linux had no
 * LocalizedMessage presentation at all, so this
 * lands the controls slice self-contained in
 * Linux parameters: catalogue key -> action ->
 * banner controls -> host-hook render/activation
 * plan. No protocol behaviour invented; keys and
 * label keys are exactly the iOS table's.
 *
 * D-C690-1 key map: session.caps.unreachable and
 *          session.circuit.no_answer retry;
 *          session.disconnected.by_simulator and
 *          session.disconnected.no_response
 *          acknowledge-to-login (explicit, never
 *          a plain dismiss); inventory.
 *          offer_received views; chat.session.
 *          closed_reason / chat.invite.failed
 *          and every unknown or raw (keyless)
 *          notice carry no primary action.
 * D-C690-2 controls: retry labelled common.retry,
 *          dismiss also shown, primary does NOT
 *          dismiss (notice stays until reconnect
 *          clears it); view has NO catalogue label
 *          key yet (nil — the banner must not
 *          invent copy), dismiss shown, primary
 *          dismisses while the offer stays
 *          actionable in inventory; acknowledge-
 *          to-login labelled common.dismiss,
 *          exactly one explicit control (no
 *          duplicate dismiss), primary dismisses;
 *          no-action / unmapped is dismiss-only.
 * D-C690-3 host gating: retry renders only when
 *          the host supplies a retry handler;
 *          view never renders until a label key
 *          exists; acknowledgement fires the
 *          host return-to-login hook BEFORE the
 *          notice is dismissed (step order is
 *          part of the plan); Esc dismisses only
 *          dismiss-showing banners — a session-
 *          ended alert refuses Esc, explicit
 *          acknowledgement only.
 * D-C690-4 consumer: notice registry keyed by id,
 *          duplicate id refused, activation and
 *          dismiss plans, refusal counters,
 *          status projection for the Qt banner,
 *          teardown refuses work.
 *
 * Qt parameters: non-modal banner dock object
 * name below, keyboard-first (Alt+N focus banner,
 * Enter primary, Esc dismiss where allowed),
 * AT-SPI label via catalogue key. Qt-free header;
 * Qt6/moc + base .so notice feed U-66 pending,
 * labelled. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::localizedbanner {

inline constexpr int kCycle = 690;
inline constexpr int kDecisions = 4;
inline const char* kStatusKey =
    "shell.notices.localized_banner_status";
inline const char* kDockObjectName =
    "localized_message_banner_dock";
inline const char* kLabelKey = "notices.banner";

enum class Action : int {
  None = 0, Retry, View, AcknowledgeToLogin
};

inline Action actionForKey(const std::string& key) {
  if (key == "session.caps.unreachable" ||
      key == "session.circuit.no_answer")
    return Action::Retry;
  if (key == "session.disconnected.by_simulator" ||
      key == "session.disconnected.no_response")
    return Action::AcknowledgeToLogin;
  if (key == "inventory.offer_received")
    return Action::View;
  return Action::None;
}
inline bool isMappedKey(const std::string& key) {
  return actionForKey(key) != Action::None ||
         key == "chat.session.closed_reason" ||
         key == "chat.invite.failed";
}

struct Controls {
  Action primary = Action::None;
  const char* primaryLabelKey = nullptr;
  bool showsDismiss = true;
  bool dismissesOnPrimary = false;
  bool operator==(const Controls& o) const {
    const std::string a =
        primaryLabelKey ? primaryLabelKey : "";
    const std::string b =
        o.primaryLabelKey ? o.primaryLabelKey : "";
    return primary == o.primary && a == b &&
           (primaryLabelKey == nullptr) ==
               (o.primaryLabelKey == nullptr) &&
           showsDismiss == o.showsDismiss &&
           dismissesOnPrimary == o.dismissesOnPrimary;
  }
};
inline Controls dismissOnly() { return Controls{}; }

inline Controls controlsFor(Action action) {
  switch (action) {
    case Action::Retry:
      return {Action::Retry, "common.retry",
              true, false};
    case Action::View:
      return {Action::View, nullptr, true, true};
    case Action::AcknowledgeToLogin:
      return {Action::AcknowledgeToLogin,
              "common.dismiss", false, true};
    case Action::None:
      return dismissOnly();
  }
  return dismissOnly();
}
inline Controls controlsForKey(const std::string& key) {
  return controlsFor(actionForKey(key));
}

/* What the mounted banner actually renders, given
 * which host hooks exist (D-C690-3). */
struct RenderPlan {
  bool renderPrimary = false;
  bool renderDismiss = false;
  const char* primaryLabelKey = nullptr;
};
inline RenderPlan renderPlan(const Controls& c,
                             bool hasRetryHandler,
                             bool hasAckHandler) {
  RenderPlan p;
  p.renderDismiss = c.showsDismiss;
  if (c.primary == Action::Retry)
    p.renderPrimary = hasRetryHandler;
  else if (c.primary == Action::AcknowledgeToLogin)
    p.renderPrimary = true;  // hook optional, control not
  else if (c.primary == Action::View)
    p.renderPrimary = c.primaryLabelKey != nullptr;
  if (p.renderPrimary)
    p.primaryLabelKey = c.primaryLabelKey;
  (void)hasAckHandler;
  return p;
}
inline bool escDismisses(const Controls& c) {
  return c.showsDismiss;
}

enum class Step : int {
  None = 0, FireRetryHook, FireViewHook,
  FireAcknowledgeHook, DismissNotice
};
enum class Refusal : int {
  None = 0, Duplicate, NotPresent, NoPrimary,
  PrimaryNotRendered, EscRefused, TornDown
};

struct ActivationPlan {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::vector<Step> steps;
};

struct Notice {
  std::string id;
  std::string key;  // empty = raw/unmapped
};

class Consumer {
 public:
  Refusal present(const Notice& n) {
    if (tornDown_) return refuse(Refusal::TornDown);
    for (const auto& e : notices_)
      if (e.id == n.id) return refuse(Refusal::Duplicate);
    notices_.push_back(n);
    ++presented_;
    return Refusal::None;
  }
  ActivationPlan activatePrimary(
      const std::string& id, bool hasRetryHandler,
      bool hasAckHandler) {
    ActivationPlan plan;
    if (tornDown_) {
      plan.refusal = refuse(Refusal::TornDown);
      return plan;
    }
    const Notice* n = find(id);
    if (!n) {
      plan.refusal = refuse(Refusal::NotPresent);
      return plan;
    }
    Controls c = controlsForKey(n->key);
    if (c.primary == Action::None) {
      plan.refusal = refuse(Refusal::NoPrimary);
      return plan;
    }
    if (!renderPlan(c, hasRetryHandler, hasAckHandler)
             .renderPrimary) {
      plan.refusal =
          refuse(Refusal::PrimaryNotRendered);
      return plan;
    }
    plan.ok = true;
    if (c.primary == Action::Retry)
      plan.steps.push_back(Step::FireRetryHook);
    else if (c.primary == Action::View)
      plan.steps.push_back(Step::FireViewHook);
    else
      plan.steps.push_back(Step::FireAcknowledgeHook);
    if (c.dismissesOnPrimary) {
      plan.steps.push_back(Step::DismissNotice);
      erase(id);
    }
    ++activated_;
    return plan;
  }
  ActivationPlan dismiss(const std::string& id,
                         bool viaEsc) {
    ActivationPlan plan;
    if (tornDown_) {
      plan.refusal = refuse(Refusal::TornDown);
      return plan;
    }
    const Notice* n = find(id);
    if (!n) {
      plan.refusal = refuse(Refusal::NotPresent);
      return plan;
    }
    if (viaEsc && !escDismisses(controlsForKey(n->key))) {
      plan.refusal = refuse(Refusal::EscRefused);
      return plan;
    }
    plan.ok = true;
    plan.steps.push_back(Step::DismissNotice);
    erase(id);
    ++dismissed_;
    return plan;
  }
  std::size_t pendingCount() const {
    return notices_.size();
  }
  long long presented() const { return presented_; }
  long long activated() const { return activated_; }
  long long dismissed() const { return dismissed_; }
  long long refused() const { return refused_; }
  const char* statusKey() const { return kStatusKey; }
  void teardown() {
    tornDown_ = true;
    notices_.clear();
  }

 private:
  const Notice* find(const std::string& id) const {
    for (const auto& e : notices_)
      if (e.id == id) return &e;
    return nullptr;
  }
  void erase(const std::string& id) {
    for (auto it = notices_.begin();
         it != notices_.end(); ++it)
      if (it->id == id) {
        notices_.erase(it);
        return;
      }
  }
  Refusal refuse(Refusal r) {
    ++refused_;
    return r;
  }
  std::vector<Notice> notices_;
  long long presented_ = 0, activated_ = 0;
  long long dismissed_ = 0, refused_ = 0;
  bool tornDown_ = false;
};

inline bool localizedBannerOk690() {
  Controls retry =
      controlsForKey("session.caps.unreachable");
  Controls ack = controlsForKey(
      "session.disconnected.no_response");
  Controls view =
      controlsForKey("inventory.offer_received");
  return retry.primary == Action::Retry &&
         !retry.dismissesOnPrimary &&
         ack.primary == Action::AcknowledgeToLogin &&
         !ack.showsDismiss && ack.dismissesOnPrimary &&
         view.primaryLabelKey == nullptr &&
         controlsForKey("unknown.key") == dismissOnly() &&
         controlsForKey("") == dismissOnly();
}

}  // namespace linkpoint::localizedbanner
