/* DockedPaneReopenPolicy.h — mirror cycle 659.
 * Target: Apple 780fb054..9634949a (2 commits/2 files,
 * exact via PAT compare). s1371 fixed the reopen-pane
 * call site: SplitCockpitHeaderPolicy.reopenPlan is the
 * split-cockpit EXPAND chip (isZen/availableWidth/
 * cockpitEnabled — Linux c548 reopenShown), NOT the
 * collapsed docked-pane reopen. The docked-pane button
 * gates on the host's own props: !zen && cockpitDocked
 * && reopenPane != nil && handler present; label is the
 * pane's own label, accessibility label "Reopen <label>
 * pane", min target 48pt, identifier
 * world_cockpit_reopen_button, and activation passes
 * the collapsed pane itself — the old `reopenPane ??
 * .chat` default (reopening Chat when nothing was
 * collapsed) is gone. s1372 (!SWIFT_PACKAGE gate on
 * language/lod store members) is Apple build-system
 * only, nothing to mirror.
 *
 * Linux gap: c548 landed only the expand chip; no
 * collapsed-docked-pane reopen contract exists, so a
 * QDockWidget pane collapsed while the cockpit stays
 * docked has no typed way back except the View menu.
 * Linux parameters (desktop mouse/keyboard, not a
 * copy): a QAction + toolbar button in the main
 * window, 48px min target, keyboard-focusable in tab
 * order, AT-SPI name = accessibility label, activation
 * shows/raises the dock and moves focus into it.
 * Pure header, no Qt/socket. Qt6/moc + base .so U-66
 * pending, labelled; arm64 CI pending. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/CockpitSplit.h"

namespace linkpoint::dockedpanereopen {

using Pane = cockpitsplit::Pane;

inline constexpr int kCycle = 659;
inline constexpr int kDecisions = 4;
inline constexpr int32_t kMinTargetPx = 48;
inline constexpr const char* kIdentifier =
    "world_cockpit_reopen_button";

/* D-C659-1 pane labels + catalogue source text. The
 * button label is the pane's own label (never a
 * generic "Reopen"); the accessibility label wraps it
 * via the catalogue format. Unknown keys render
 * empty, never a fallback string. */
inline const char* paneLabel(Pane p) {
  switch (p) {
    case Pane::Chat: return "Chat";
    case Pane::People: return "People";
    case Pane::Inventory: return "Inventory";
    case Pane::Map: return "Map";
    case Pane::Search: return "Search";
    case Pane::Outfits: return "Outfits";
    case Pane::Voice: return "Voice";
    case Pane::Objects: return "Objects";
    case Pane::Parcel: return "Parcel";
    case Pane::Sound: return "Sound";
  }
  return "";
}
inline const char* accessibilityFormatKey() {
  return "cockpit.reopen.accessibility_format";
}
inline std::string sourceText(const std::string& key) {
  if (key == accessibilityFormatKey())
    return "Reopen %1 pane";
  return "";
}
inline std::string accessibilityLabel(Pane p) {
  std::string fmt = sourceText(accessibilityFormatKey());
  std::string label = paneLabel(p);
  if (fmt.empty() || label.empty()) return "";
  std::size_t pos = fmt.find("%1");
  if (pos == std::string::npos) return "";
  return fmt.replace(pos, 2, label);
}

/* D-C659-2 gating verdict, Apple && order: zen first,
 * then not-docked, then no collapsed pane, then no
 * handler. Each hidden reason is typed so the shell
 * never guesses; a missing collapsed pane is NEVER
 * defaulted to Chat (the s1371 defect). */
enum class Verdict : int {
  Shown = 0,
  HiddenZen = 1,
  HiddenNotDocked = 2,
  HiddenNoCollapsedPane = 3,
  HiddenNoHandler = 4,
};
struct Facts {
  bool zen = false;
  bool cockpitDocked = false;
  std::optional<Pane> collapsedPane;
  bool hasHandler = false;
};
inline Verdict verdict(const Facts& f) {
  if (f.zen) return Verdict::HiddenZen;
  if (!f.cockpitDocked) return Verdict::HiddenNotDocked;
  if (!f.collapsedPane.has_value())
    return Verdict::HiddenNoCollapsedPane;
  if (!f.hasHandler) return Verdict::HiddenNoHandler;
  return Verdict::Shown;
}
inline bool shown(const Facts& f) {
  return verdict(f) == Verdict::Shown;
}
/* The expand chip (c548) and this reopen are distinct
 * controls: expand needs the cockpit NOT enabled,
 * reopen needs it docked with a collapsed pane. Both
 * shown at once is a shell defect. */
inline bool mutuallyExclusive(bool zen, int32_t widthDp,
                              bool cockpitEnabled,
                              const Facts& f) {
  bool expand =
      cockpitsplit::reopenShown(zen, widthDp, cockpitEnabled);
  return !(expand && shown(f));
}

/* D-C659-3 retained state + activation. Collapsing a
 * pane retains it across zen/dock/handler loss (the
 * button hides, the pane is not forgotten); only a
 * Shown activation consumes it, exactly once, and
 * returns the pane itself. Re-collapsing replaces. */
struct State {
  Facts facts;
  Verdict current() const { return verdict(facts); }
  void collapse(Pane p) { facts.collapsedPane = p; }
  void setZen(bool z) { facts.zen = z; }
  void setDocked(bool d) { facts.cockpitDocked = d; }
  void setHandler(bool h) { facts.hasHandler = h; }
  std::optional<Pane> activate() {
    if (!shown(facts)) return std::nullopt;
    std::optional<Pane> p = facts.collapsedPane;
    facts.collapsedPane.reset();
    return p;
  }
};

/* D-C659-4 presentation + notify plan. Label/a11y are
 * empty unless Shown (a hidden button carries no
 * stale pane name into AT-SPI); notify fires per
 * changed field only. */
struct Presentation {
  bool visible = false;
  std::string label;
  std::string accessibility;
  int32_t minTargetPx = 0;
  const char* identifier = "";
};
inline Presentation present(const Facts& f) {
  Presentation p;
  if (!shown(f)) return p;
  p.visible = true;
  p.label = paneLabel(*f.collapsedPane);
  p.accessibility = accessibilityLabel(*f.collapsedPane);
  p.minTargetPx = kMinTargetPx;
  p.identifier = kIdentifier;
  return p;
}
struct NotifyPlan {
  bool visibility = false;
  bool label = false;
  bool accessibility = false;
};
inline NotifyPlan notifyPlan(const Presentation& a,
                             const Presentation& b) {
  return {a.visible != b.visible, a.label != b.label,
          a.accessibility != b.accessibility};
}

inline bool dockedPaneReopenOk659() {
  Facts f{false, true, Pane::Chat, true};
  State s;
  s.facts = f;
  auto once = s.activate();
  return shown(f) && present(f).label == "Chat" &&
         present(f).accessibility == "Reopen Chat pane" &&
         once.has_value() && *once == Pane::Chat &&
         !s.activate().has_value() &&
         verdict(Facts{true, true, Pane::Chat, true}) ==
             Verdict::HiddenZen &&
         verdict(Facts{false, false, Pane::Chat, true}) ==
             Verdict::HiddenNotDocked &&
         verdict(Facts{false, true, std::nullopt, true}) ==
             Verdict::HiddenNoCollapsedPane &&
         verdict(Facts{false, true, Pane::Chat, false}) ==
             Verdict::HiddenNoHandler &&
         mutuallyExclusive(false, 1024, true, f) &&
         !mutuallyExclusive(false, 1024, false, f) &&
         !sourceText(accessibilityFormatKey()).empty() &&
         sourceText("nope").empty();
}

}  // namespace linkpoint::dockedpanereopen
