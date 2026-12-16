/* DockedPaneReopenLifecyclePolicy.h — mirror cycle 661.
 * Lifecycle follow-up to c660's consumer wiring. Audit
 * gaps in the c660 shell, all real:
 *  - single retained pane: collapsing BOTH docks
 *    overwrites the first collapse; that pane is lost
 *    except via the View menu, and reopening the chip
 *    reveals nothing for it.
 *  - the reopen QToolBar is always present: an empty
 *    toolbar row eats vertical space (and a Tab stop
 *    region) whenever the chip is hidden.
 *  - no keyboard shortcut: Linux parameters are
 *    keyboard-first, yet reopening a collapsed pane
 *    requires hunting the chip with the mouse or
 *    tabbing to it.
 *  - collapsed state is not persisted: restart forgets
 *    it, both docks reappear, layout intent lost.
 *    XDG config via QSettings is the Linux parameter.
 * Pure header, no Qt/socket. Qt6/moc compile + base
 * .so U-66 pending, labelled; arm64 CI pending. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/DockedPaneReopenConsumerPolicy.h"

namespace linkpoint::dockedpanereopenlifecycle {

using Pane = dockedpanereopen::Pane;
namespace drc = dockedpanereopenconsumer;

inline constexpr int kCycle = 661;
inline constexpr int kDecisions = 4;
inline constexpr const char* kShortcut = "Ctrl+Shift+O";
inline constexpr const char* kSettingsKey =
    "cockpit/reopen_collapsed_stack";
inline constexpr int kMaxStack = drc::kDockCount;

/* D-C661-1 MRU collapse stack. Only panes with a Linux
 * dock descriptor may enter (never a default/guessed
 * pane). Re-collapsing a stacked pane moves it to the
 * top (most recent first = the chip). Reopening or
 * clearing the top reveals the next collapsed pane
 * instead of forgetting it. Clearing a non-top pane
 * (View-menu reopen of the older collapse) removes
 * just it. Size is bounded by the dock count. */
struct Stack {
  std::vector<Pane> panes;  // front = top (chip)
  std::optional<Pane> top() const {
    if (panes.empty()) return std::nullopt;
    return panes.front();
  }
  bool contains(Pane p) const {
    for (Pane q : panes)
      if (q == p) return true;
    return false;
  }
  bool collapse(Pane p) {
    if (!drc::descriptorForPane(p)) return false;
    std::vector<Pane> next;
    next.push_back(p);
    for (Pane q : panes)
      if (q != p && (int)next.size() < kMaxStack)
        next.push_back(q);
    panes = next;
    return true;
  }
  bool clear(Pane p) {
    std::vector<Pane> next;
    for (Pane q : panes)
      if (q != p) next.push_back(q);
    bool changed = next.size() != panes.size();
    panes = next;
    return changed;
  }
  std::optional<Pane> popTop() {
    auto t = top();
    if (t) panes.erase(panes.begin());
    return t;
  }
  bool empty() const { return panes.empty(); }
  int size() const { return (int)panes.size(); }
};

/* D-C661-2 toolbar + shortcut gating. The toolbar row
 * exists only while the chip is shown — no empty row.
 * The shortcut is enabled exactly while the chip is
 * shown, so a hidden chip can never be triggered
 * stale from the keyboard; the sequence itself is
 * never embedded in a translated string (c613 rule),
 * it binds via QAction::setShortcut. */
struct ChromePlan {
  bool toolbarVisible = false;
  bool actionVisible = false;
  bool actionEnabled = false;
  const char* shortcut = kShortcut;
};
inline ChromePlan chromePlan(bool chipVisible) {
  ChromePlan p;
  p.toolbarVisible = chipVisible;
  p.actionVisible = chipVisible;
  p.actionEnabled = chipVisible;
  return p;
}
struct ChromeNotify {
  bool toolbar = false;
  bool enabled = false;
};
inline ChromeNotify chromeNotify(const ChromePlan& a,
                                 const ChromePlan& b) {
  return {a.toolbarVisible != b.toolbarVisible,
          a.actionEnabled != b.actionEnabled};
}

/* D-C661-3 persistence (XDG/QSettings). Versioned,
 * strict: "v1:people,objects" in stack order (top
 * first). Unknown tokens, duplicates, empty tokens,
 * wrong version, or oversize decode to an empty stack
 * with ok=false — a corrupt/foreign value never
 * invents a collapse. Empty stack encodes "v1:". */
inline const char* paneToken(Pane p) {
  if (p == Pane::People) return "people";
  if (p == Pane::Objects) return "objects";
  return "";
}
inline std::optional<Pane> paneFromToken(
    const std::string& t) {
  if (t == "people") return Pane::People;
  if (t == "objects") return Pane::Objects;
  return std::nullopt;
}
inline std::string encodeStack(const Stack& s) {
  std::string out = "v1:";
  bool first = true;
  for (Pane p : s.panes) {
    if (!first) out += ",";
    first = false;
    out += paneToken(p);
  }
  return out;
}
struct DecodeResult {
  bool ok = false;
  Stack stack;
};
inline DecodeResult decodeStack(const std::string& v) {
  DecodeResult r;
  if (v.rfind("v1:", 0) != 0) return r;
  std::string rest = v.substr(3);
  if (rest.empty()) {
    r.ok = true;
    return r;
  }
  std::vector<Pane> panes;
  std::size_t pos = 0;
  while (pos <= rest.size()) {
    std::size_t comma = rest.find(',', pos);
    std::string tok = rest.substr(
        pos, comma == std::string::npos
                 ? std::string::npos
                 : comma - pos);
    auto p = paneFromToken(tok);
    if (!p || !drc::descriptorForPane(*p)) return r;
    for (Pane q : panes)
      if (q == *p) return r;  // duplicate
    panes.push_back(*p);
    if ((int)panes.size() > kMaxStack) return r;
    if (comma == std::string::npos) break;
    pos = comma + 1;
    if (pos > rest.size()) return r;
  }
  r.ok = true;
  r.stack.panes = panes;
  return r;
}

/* D-C661-4 restore plan. At startup both docks exist
 * visible+docked; a persisted collapse is honoured by
 * hiding that dock and retaining it on the stack. A
 * pane whose dock is missing or floating is dropped
 * (never retained against a dock that cannot show
 * the chip honestly); order of survivors preserved.
 * Restoring must not re-enter collapse classification
 * (the hide is the restore, not a fresh collapse) —
 * the caller guards visibilityChanged while applying.
 * After reopening the top, focus stays in the
 * reopened dock even when the next chip appears:
 * revealing the next collapse never steals focus. */
struct RestorePlan {
  Stack stack;
  std::vector<Pane> hideDocks;
  int dropped = 0;
};
inline RestorePlan planRestore(const Stack& persisted,
                               bool peopleDocked,
                               bool objectsDocked) {
  RestorePlan plan;
  for (Pane p : persisted.panes) {
    bool docked = (p == Pane::People && peopleDocked) ||
                  (p == Pane::Objects && objectsDocked);
    if (!docked || !drc::descriptorForPane(p)) {
      plan.dropped++;
      continue;
    }
    plan.stack.panes.push_back(p);
    plan.hideDocks.push_back(p);
  }
  return plan;
}
inline bool focusStaysInReopenedDock(
    bool reopened, bool nextChipShown) {
  return reopened;  // next chip never steals focus
  (void)nextChipShown;
}

inline bool dockedPaneReopenLifecycleOk661() {
  Stack s;
  bool a = s.collapse(Pane::People);
  bool b = s.collapse(Pane::Objects);
  bool topObjects = s.top() && *s.top() == Pane::Objects;
  bool recollapse = s.collapse(Pane::People) &&
                    s.top() && *s.top() == Pane::People &&
                    s.size() == 2;
  bool refused = !s.collapse(Pane::Chat) && s.size() == 2;
  auto popped = s.popTop();
  bool reveals = popped && *popped == Pane::People &&
                 s.top() && *s.top() == Pane::Objects;
  std::string enc = encodeStack(s);
  auto dec = decodeStack(enc);
  bool roundTrip = dec.ok && dec.stack.size() == 1 &&
                   dec.stack.top() &&
                   *dec.stack.top() == Pane::Objects;
  bool strict = !decodeStack("v2:people").ok &&
                !decodeStack("v1:chat").ok &&
                !decodeStack("v1:people,people").ok &&
                !decodeStack("v1:people,").ok &&
                decodeStack("v1:").ok &&
                decodeStack("v1:").stack.empty();
  ChromePlan shown = chromePlan(true);
  ChromePlan hidden = chromePlan(false);
  bool chrome = shown.toolbarVisible &&
                shown.actionEnabled &&
                !hidden.toolbarVisible &&
                !hidden.actionEnabled &&
                std::string(shown.shortcut) ==
                    "Ctrl+Shift+O";
  Stack both;
  both.collapse(Pane::People);
  both.collapse(Pane::Objects);
  auto restore = planRestore(both, true, false);
  bool restoreOk = restore.dropped == 1 &&
                   restore.stack.size() == 1 &&
                   restore.hideDocks.size() == 1 &&
                   restore.hideDocks[0] == Pane::People;
  return a && b && topObjects && recollapse && refused &&
         reveals && roundTrip && strict && chrome &&
         restoreOk &&
         focusStaysInReopenedDock(true, true) &&
         !focusStaysInReopenedDock(false, true);
}

}  // namespace linkpoint::dockedpanereopenlifecycle
