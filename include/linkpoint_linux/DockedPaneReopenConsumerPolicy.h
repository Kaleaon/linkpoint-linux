/* DockedPaneReopenConsumerPolicy.h — mirror cycle 660.
 * Consumer follow-up to c659: DockedPaneReopenPolicy
 * was contract-only; no Qt call site consumed it, so a
 * collapsed dock still had no way back except the View
 * menu. This header is the pure consumer plan main.cpp
 * wires: which existing QDockWidgets are reopenable
 * panes, when a visibility change is a real collapse
 * (not tab-hidden, not window-hidden), how facts are
 * derived from live dock state, and what activation
 * does. Typed profile notice was already landed c631,
 * so the reopen consumer is the next queued item.
 *
 * Audit defects this consumer must not introduce:
 *  - c659 pane labels ("People"/"Objects") do not match
 *    the Linux dock titles ("Friends"/"World tools");
 *    showing the canonical label would name a pane the
 *    user never saw. The consumer label is the dock's
 *    own title source key in its own catalogue domain.
 *  - QDockWidget::visibilityChanged(false) also fires
 *    when a tabified sibling is selected and when the
 *    main window hides; neither is a collapse.
 *  - Reopening via the View menu (toggleViewAction)
 *    must clear the retained pane, or the chip stays
 *    shown for an already-open pane and activation
 *    would consume against a visible dock.
 *  - No zen-mode owner exists in the Linux shell yet;
 *    zen is fed false explicitly, never invented from
 *    fullscreen/minimized state. When a zen owner
 *    lands it calls State::setZen.
 * Pure header, no Qt/socket. Qt6/moc compile + base
 * .so U-66 pending, labelled; arm64 CI pending. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/DockedPaneReopenPolicy.h"

namespace linkpoint::dockedpanereopenconsumer {

using Pane = dockedpanereopen::Pane;
namespace dr = dockedpanereopen;

inline constexpr int kCycle = 660;
inline constexpr int kDecisions = 4;
inline constexpr const char* kToolbarObjectName =
    "world_cockpit_reopen_toolbar";

/* D-C660-1 dock descriptors: the only reopenable
 * docks are the two main.cpp actually creates.
 * objectName is the QDockWidget identity, pane is the
 * c659 identity, labelKey/domain are the dock title's
 * catalogue source (the label the user saw). Unknown
 * object names / panes resolve to nothing — never a
 * default pane (the s1371 defect, consumer side). */
struct DockDescriptor {
  const char* objectName;
  Pane pane;
  const char* labelKey;
  const char* domain;
};
inline constexpr DockDescriptor kDocks[] = {
    {"world_tools_dock", Pane::Objects, "World tools",
     "world"},
    {"friends_dock", Pane::People, "Friends", "social"},
};
inline constexpr int kDockCount = 2;
inline const DockDescriptor* descriptorForObjectName(
    const std::string& name) {
  for (const auto& d : kDocks)
    if (name == d.objectName) return &d;
  return nullptr;
}
inline const DockDescriptor* descriptorForPane(Pane p) {
  for (const auto& d : kDocks)
    if (d.pane == p) return &d;
  return nullptr;
}

/* D-C660-2 collapse classification. A visibility loss
 * retains the pane only when the main window is
 * visible and no tabified sibling is showing in its
 * place (tab-hidden is not collapsed). A visibility
 * gain clears the retained pane only when it is the
 * same pane (reopened by View menu / toggle action);
 * another pane opening does not forget the collapse. */
enum class VisibilityEffect : int {
  Ignore = 0,
  RetainCollapsed = 1,
  ClearRetained = 2,
};
inline VisibilityEffect classifyVisibility(
    bool nowVisible, bool windowVisible,
    bool tabSiblingVisible, bool isRetainedPane) {
  if (nowVisible)
    return isRetainedPane
               ? VisibilityEffect::ClearRetained
               : VisibilityEffect::Ignore;
  if (!windowVisible || tabSiblingVisible)
    return VisibilityEffect::Ignore;
  return VisibilityEffect::RetainCollapsed;
}

/* D-C660-3 facts derivation from live dock state.
 * cockpitDocked means the collapsed dock itself is
 * docked (not floating); with nothing collapsed it
 * means at least one reopenable dock is docked, so
 * the verdict stays HiddenNoCollapsedPane rather than
 * flapping to HiddenNotDocked. Handler is the reopen
 * action's existence. Zen is an explicit input. */
inline dr::Facts deriveFacts(
    bool zen, std::optional<Pane> collapsed,
    bool collapsedDockFloating, bool anyDockDocked,
    bool hasHandler) {
  dr::Facts f;
  f.zen = zen;
  f.collapsedPane = collapsed;
  f.cockpitDocked =
      collapsed.has_value() ? !collapsedDockFloating
                            : anyDockDocked;
  f.hasHandler = hasHandler;
  return f;
}

/* Presentation with the consumer label: visible/label/
 * a11y/min-target/identifier follow c659 present(),
 * but label + a11y name the Linux dock title. Hidden
 * carries no stale name. A pane with no descriptor
 * (not a Linux dock) presents hidden, never guessed. */
struct ConsumerPresentation {
  bool visible = false;
  std::string labelKey;
  const char* domain = "";
  std::string accessibilityKey;
  int32_t minTargetPx = 0;
  const char* identifier = "";
};
inline ConsumerPresentation presentConsumer(
    const dr::Facts& f) {
  ConsumerPresentation p;
  if (!dr::shown(f)) return p;
  const DockDescriptor* d =
      descriptorForPane(*f.collapsedPane);
  if (!d) return p;
  p.visible = true;
  p.labelKey = d->labelKey;
  p.domain = d->domain;
  p.accessibilityKey =
      dr::sourceText(dr::accessibilityFormatKey());
  p.minTargetPx = dr::kMinTargetPx;
  p.identifier = dr::kIdentifier;
  return p;
}
struct ConsumerNotifyPlan {
  bool visibility = false;
  bool label = false;
  bool accessibility = false;
};
inline ConsumerNotifyPlan notifyPlanConsumer(
    const ConsumerPresentation& a,
    const ConsumerPresentation& b, bool forceRelocalize) {
  return {a.visible != b.visible,
          forceRelocalize || a.labelKey != b.labelKey ||
              std::string(a.domain) != b.domain,
          forceRelocalize ||
              a.accessibilityKey != b.accessibilityKey ||
              a.labelKey != b.labelKey};
}

/* D-C660-4 activation plan. Only a Shown verdict with
 * a descriptor and a currently-hidden dock activates:
 * consume exactly once (State::activate), then
 * show + raise + move keyboard focus into the dock.
 * A dock already visible (stale retained pane) clears
 * retention without consuming-as-reopen and without
 * stealing focus. Anything else is a no-op. */
enum class ActivationEffect : int {
  NoOp = 0,
  ReopenAndFocus = 1,
  ClearStale = 2,
};
struct ActivationPlan {
  ActivationEffect effect = ActivationEffect::NoOp;
  std::optional<Pane> pane;
  bool show = false;
  bool raise = false;
  bool focus = false;
};
inline ActivationPlan planActivation(
    dr::State& state, bool collapsedDockVisible) {
  ActivationPlan plan;
  if (!state.facts.collapsedPane.has_value()) return plan;
  if (collapsedDockVisible) {
    plan.effect = ActivationEffect::ClearStale;
    plan.pane = state.facts.collapsedPane;
    state.facts.collapsedPane.reset();
    return plan;
  }
  if (!dr::shown(state.facts)) return plan;
  if (!descriptorForPane(*state.facts.collapsedPane))
    return plan;
  plan.pane = state.activate();
  if (!plan.pane.has_value()) return ActivationPlan{};
  plan.effect = ActivationEffect::ReopenAndFocus;
  plan.show = plan.raise = plan.focus = true;
  return plan;
}

inline bool dockedPaneReopenConsumerOk660() {
  dr::State s;
  s.facts = deriveFacts(false, Pane::People, false,
                        true, true);
  auto pres = presentConsumer(s.facts);
  auto plan = planActivation(s, false);
  dr::State stale;
  stale.facts = deriveFacts(false, Pane::Objects, false,
                            true, true);
  auto stalePlan = planActivation(stale, true);
  return descriptorForObjectName("friends_dock") &&
         descriptorForObjectName("nope") == nullptr &&
         descriptorForPane(Pane::Chat) == nullptr &&
         classifyVisibility(false, true, false, false) ==
             VisibilityEffect::RetainCollapsed &&
         classifyVisibility(false, true, true, false) ==
             VisibilityEffect::Ignore &&
         classifyVisibility(false, false, false, false) ==
             VisibilityEffect::Ignore &&
         classifyVisibility(true, true, false, true) ==
             VisibilityEffect::ClearRetained &&
         classifyVisibility(true, true, false, false) ==
             VisibilityEffect::Ignore &&
         pres.visible && pres.labelKey == "Friends" &&
         pres.accessibilityKey == "Reopen %1 pane" &&
         pres.minTargetPx == 48 &&
         plan.effect ==
             ActivationEffect::ReopenAndFocus &&
         plan.pane.has_value() &&
         *plan.pane == Pane::People && plan.show &&
         plan.raise && plan.focus &&
         !s.facts.collapsedPane.has_value() &&
         stalePlan.effect ==
             ActivationEffect::ClearStale &&
         !stalePlan.focus &&
         !stale.facts.collapsedPane.has_value() &&
         deriveFacts(false, Pane::People, true, true,
                     true)
                 .cockpitDocked == false &&
         dr::verdict(deriveFacts(false, std::nullopt,
                                 false, true, true)) ==
             dr::Verdict::HiddenNoCollapsedPane;
}

}  // namespace linkpoint::dockedpanereopenconsumer
