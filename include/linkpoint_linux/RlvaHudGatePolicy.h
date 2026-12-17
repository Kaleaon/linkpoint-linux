/* RlvaHudGatePolicy.h -- mirror cycle 723
 * (Linux). Android e1ec2cc6..9992110a is a
 * 67-commit Stitch burst; genuine contract
 * mirrored: 5232f7ab / PR #1662 "Enforce
 * RLVa HUD visibility (@showhud) and touch
 * (@touchhud/@touchall) gates" (+ 52c742e7
 * durable-revision test, 7e6dbafe slot
 * restore). Apple aba67c7e..b0212fb2 is the
 * c722 palette sync, already mirrored.
 * Linux had no showhud/touchhud/touchall
 * anywhere (grep-verified).
 *
 * Android contract: RlvaEngine.canShowHud()
 * false iff enabled and any object holds
 * bare "showhud"; canTouchHud(uuid) false
 * when !canShowHud, or touchhud/touchall
 * restricted without a touchhud:<uuid>
 * exception (null id never excepted).
 * Effective visible ids are empty while
 * hidden but durable MultiHudState (visible
 * set + revision) is NOT mutated, so slots
 * restore on release. Sync cancels layout
 * edit + active grab when hidden, cancels
 * grab when its HUD becomes untouchable.
 * Panel: show/hide-all, toggles, adjust
 * disabled + refused while hidden; media
 * needs canShow && canTouch; shown badge
 * is canShow && durable; notice hidden
 * outranks touch-locked.
 *
 * Linux translation (Qt6 desktop): mouse
 * click/drag grab + keyboard activation of
 * the focused HUD prim are the touch
 * surfaces; the worn-HUD dock (QWidget,
 * U-66 mount) reads enablement + notice
 * from this policy, AT-SPI polite status
 * carries the notice. Counted refusals in
 * the status object, never silent.
 *
 * Defects not copied: D1 silent refusal
 * returns (Linux counts by gate); D2 notice
 * only inside the sheet (Linux status
 * object exposes it shell-wide); D3 generic
 * canTouchHud(null) probe conflated with a
 * per-HUD decision (Linux separates
 * touchRestricted() from canTouchHud(id)).
 *
 * D-C723-1 gates + notice precedence,
 * D-C723-2 effective-vs-durable visibility,
 *          sync cancels edit/grab, mutations
 *          refused while hidden,
 * D-C723-3 dock enablement + shown badge,
 * D-C723-4 consumer (counters, status,
 *          teardown; torn-down refuses).
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/RlvaEngine.h"

namespace linkpoint::rlvahudgate {

inline constexpr int kCycle = 723;
inline constexpr int kDecisions = 4;
inline constexpr int kGateBehaviours = 3;
inline constexpr const char* kStatusObjectName =
    "rlva_hud_gate_status";
inline constexpr const char* kStatusKey =
    "shell.rlva.rlva_hud_gate_status";
inline constexpr const char* kHiddenNoticeKey =
    "world_hud_rlva_hidden_notice";
inline constexpr const char* kTouchNoticeKey =
    "world_hud_rlva_touch_locked_notice";

/* D-C723-1. */
inline bool canShowHud(const rlva::Engine& e) {
  return !e.enabled || !e.isRestricted("showhud");
}
inline bool touchRestricted(const rlva::Engine& e) {
  return e.enabled && (e.isRestricted("touchhud") ||
                       e.isRestricted("touchall"));
}
inline bool canTouchHud(const rlva::Engine& e,
                        const std::string& hudId) {
  if (!e.enabled) return true;
  if (!canShowHud(e)) return false;
  if (!touchRestricted(e)) return true;
  return !hudId.empty() &&
         e.hasException("touchhud", hudId);
}
enum class Notice { None, Hidden, TouchLocked };
inline Notice notice(const rlva::Engine& e) {
  if (!canShowHud(e)) return Notice::Hidden;
  if (touchRestricted(e)) return Notice::TouchLocked;
  return Notice::None;
}
inline const char* noticeKey(Notice n) {
  switch (n) {
    case Notice::Hidden: return kHiddenNoticeKey;
    case Notice::TouchLocked: return kTouchNoticeKey;
    case Notice::None: return "";
  }
  return "";
}

/* D-C723-2. Durable state is never mutated by
 * gating; only edit/grab transient state is. */
struct HudGateState {
  std::vector<long> durableVisible;
  long revision = 0;
  bool editLayout = false;
  std::optional<long> grabRoot;
  std::string grabUuid;
  std::vector<long> effectiveVisible(
      const rlva::Engine& e) const {
    return canShowHud(e) ? durableVisible
                         : std::vector<long>{};
  }
  bool isShown(const rlva::Engine& e, long id) const {
    if (!canShowHud(e)) return false;
    for (long v : durableVisible)
      if (v == id) return true;
    return false;
  }
  /* Returns true when transient state changed. */
  bool sync(const rlva::Engine& e) {
    bool changed = false;
    if (!canShowHud(e)) {
      if (editLayout) { editLayout = false; changed = true; }
      if (grabRoot) { grabRoot.reset(); changed = true; }
    } else if (grabRoot && !canTouchHud(e, grabUuid)) {
      grabRoot.reset();
      changed = true;
    }
    return changed;
  }
};
enum class Mutation {
  ShowAll, HideAll, Toggle, SetVisible, StartEdit,
  OpenMedia, Activate
};
inline bool mutationAllowed(const rlva::Engine& e,
                            Mutation m,
                            const std::string& hudId) {
  if (!canShowHud(e)) return false;
  if (m == Mutation::OpenMedia ||
      m == Mutation::Activate)
    return canTouchHud(e, hudId);
  return true;
}

/* D-C723-3. Dock enablement (Qt mount, U-66). */
struct DockEnablement {
  bool showAll = false, hideAll = false;
  bool toggle = false, adjust = false;
  bool media = false;
  Notice noticeKind = Notice::None;
};
inline DockEnablement dockEnablement(
    const rlva::Engine& e, int wornCount,
    const std::string& hudId, bool hasMedia) {
  DockEnablement d;
  const bool show = canShowHud(e);
  d.showAll = d.hideAll = show && wornCount > 0;
  d.toggle = d.adjust = show;
  d.media = show && hasMedia && canTouchHud(e, hudId);
  d.noticeKind = notice(e);
  return d;
}

inline bool rlvaHudGateOk723() {
  rlva::Engine e(true);
  if (!canShowHud(e) || !canTouchHud(e, "h1"))
    return false;
  e.processCommand("obj1", "Collar", "@showhud=n");
  if (canShowHud(e) || canTouchHud(e, "h1"))
    return false;
  if (notice(e) != Notice::Hidden) return false;
  HudGateState s{{7, 9}, 42, true, 7, "h1"};
  if (!s.effectiveVisible(e).empty()) return false;
  if (!s.sync(e) || s.editLayout || s.grabRoot)
    return false;
  if (s.durableVisible.size() != 2 ||
      s.revision != 42)
    return false;
  e.processCommand("obj1", "Collar", "@showhud=y");
  if (s.effectiveVisible(e).size() != 2) return false;
  e.processCommand("obj1", "Collar",
                   "@touchhud=n,touchhud:h1=add");
  if (!canTouchHud(e, "h1") || canTouchHud(e, "h2") ||
      canTouchHud(e, ""))
    return false;
  if (notice(e) != Notice::TouchLocked) return false;
  return true;
}

/* D-C723-4. */
class RlvaHudGateConsumer {
 public:
  bool mutate(const rlva::Engine& e, Mutation m,
              const std::string& hudId = "") {
    if (tornDown_) return false;
    if (!mutationAllowed(e, m, hudId)) {
      if (!canShowHud(e)) ++refusedHidden_;
      else ++refusedTouch_;
      return false;
    }
    ++allowed_;
    return true;
  }
  bool sync(const rlva::Engine& e, HudGateState& s) {
    if (tornDown_) return false;
    const bool changed = s.sync(e);
    if (changed) ++syncCancels_;
    return changed;
  }
  int allowed() const { return allowed_; }
  int refusedHidden() const { return refusedHidden_; }
  int refusedTouch() const { return refusedTouch_; }
  int syncCancels() const { return syncCancels_; }
  bool tornDown() const { return tornDown_; }
  const char* status() const {
    return tornDown_ ? "torn_down" : "ready";
  }
  void teardown() {
    tornDown_ = true;
    allowed_ = refusedHidden_ = refusedTouch_ =
        syncCancels_ = 0;
  }
 private:
  bool tornDown_ = false;
  int allowed_ = 0, refusedHidden_ = 0;
  int refusedTouch_ = 0, syncCancels_ = 0;
};

inline bool planOk723(bool showGate, bool touchGate,
                      bool exception, bool durableKept,
                      bool syncCancels, bool mutationsRefused,
                      bool dockEnablement, bool noticeFirst,
                      bool qtMount, bool teardownRefuses) {
  return showGate && touchGate && exception &&
         durableKept && syncCancels &&
         mutationsRefused && dockEnablement &&
         noticeFirst && qtMount && teardownRefuses;
}

}  // namespace linkpoint::rlvahudgate
