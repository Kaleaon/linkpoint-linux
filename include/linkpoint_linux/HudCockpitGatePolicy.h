/* HudCockpitGatePolicy - c854.
 * Origin: Apple 86cf037f s1686 "live HUD
 * cockpit gate wiring + restore chip"
 * (gate policy landed iOS c853; settings
 * model c850 8bffcf9c; Android 2679861b
 * "Persist Zen mode and add per-cluster
 * 2D HUD visibility toggles" origin):
 * HudCockpitGatePolicy.plan(settings,
 * zenActive, pickActive) gates the live
 * mounts -- Essentials cockpit (top bar),
 * movement pad, bottom-end action
 * cluster, bottom chat bar (pick now
 * suppresses it per Android), and the
 * performance/stats overlay; restore
 * chip in the top row while any primary
 * is flag-hidden outside zen and not
 * snapshot-suppressed, localized
 * hud_visibility show-all label (c852
 * catalog, no new keys), identifier
 * world_hud_restore_chip; tap sets the
 * four primary flags true (Show All),
 * opt-in Mini-Map/Performance flags
 * preserved. Disclosed origin gaps kept:
 * no live Mini-Map mount exists yet
 * (plan value computed, nothing to
 * gate); drawers, Landmark bar, and the
 * seated Stand band stay zen-gated only
 * (not primary clusters). Newest Android
 * 96b394e3..eb3506e4 (source pins,
 * phototools/gestures density, skinning
 * benchmark sampling) has no bounded
 * Linux facet here; queued, not guessed.
 * Linux gap grep-verified: c852 labels
 * only, no HudCockpitGate/restore_chip/
 * hud_show_* settings in this tree.
 * Translated to Linux parameters: Qt6
 * desktop (mouse+keyboard) -- settings
 * persisted via QSettings under the
 * origin key names verbatim, gate plan
 * drives QWidget::setVisible on the
 * cluster mounts, restore chip is a
 * focusable QPushButton in the top row
 * (Tab-reachable, Enter/Space activates,
 * 32 logical-px height floor for a
 * pointer+keyboard target, not the iOS
 * 44 pt touch floor), stable unlocalized
 * objectName world_hud_restore_chip,
 * AT-SPI name = c852 show-all label,
 * base linuxX64/linuxArm64 C ABI. No
 * SwiftUI surface copied; widget mount
 * is the Qt shell's (U-66). Hidden
 * clusters never shrink the window
 * chrome/safe margins.
 *
 * D-C854-1 settings: 8 flags, defaults
 *   primaries (top/movement/action/
 *   bottom-chat) true, opt-ins (minimap,
 *   performance monitor, render stats,
 *   lag meter) false. Keys verbatim:
 *   hud_show_top_essentials_bar,
 *   hud_show_movement_pad,
 *   hud_show_action_cluster,
 *   hud_show_bottom_chat_bar (new) +
 *   legacy minimap_visible,
 *   performance_monitor_enabled,
 *   show_render_stats, show_lag_meter.
 *   decode: missing key -> default, a
 *   stored false for a primary is
 *   honoured. showPerformanceOverlays =
 *   monitor || stats || lag.
 *   withPerformanceOverlays(true) enables
 *   render stats only when no performance
 *   overlay is on; (false) clears all
 *   three (Android semantics verbatim).
 * D-C854-2 gate plan (zen-first): zen
 *   hides every cluster AND the chip,
 *   hiddenPrimaryCount still reported
 *   (zen has its own exit surface, never
 *   fought by a restore affordance).
 *   Outside zen each cluster follows its
 *   flag; a pick (object/avatar
 *   selection) suppresses ONLY the
 *   bottom chat bar and never counts as
 *   a hidden primary. MiniMap/perfor-
 *   mance plan values pass through (no
 *   live minimap mount to gate yet).
 * D-C854-3 restore chip: visible iff
 *   hiddenPrimaryCount > 0 outside zen
 *   and not snapshot-suppressed (s1686
 *   wiring). Label is the c852
 *   hud_visibility_show_all_button
 *   string, no new catalog keys.
 *   applyingRestore == Show All: four
 *   primaries true, opt-ins preserved.
 *   Drawers/Landmark/Stand stay zen-only
 *   and never raise the chip.
 * D-C854-4 consumer: Policy counts
 *   plans/restores/zen-plans/chip-shown;
 *   teardown refuses plan/restore.
 *   objectName world_hud_restore_chip.
 * Defects not copied: none in origin;
 *   chip-under-zen and pick-as-hidden
 *   classes excluded by D-C854-2/3.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>

namespace linkpoint::hudcockpitgate {

inline constexpr int kCycle = 854;
inline constexpr int kDecisions = 4;
inline constexpr int kFlagCount = 8;
inline constexpr int kPrimaryCount = 4;
// Qt desktop pointer+keyboard floor
// (logical px); iOS origin is 44 pt.
inline constexpr int kRestoreChipMinHeightPx = 32;
inline constexpr const char* kRestoreChipObjectName =
    "world_hud_restore_chip";
inline constexpr const char* kShowAllLabelKey =
    "hud_visibility_show_all_button";

// Flag order (struct order).
inline constexpr std::array<const char*, 8> kKeys = {
    "hud_show_top_essentials_bar",
    "hud_show_movement_pad",
    "hud_show_action_cluster",
    "hud_show_bottom_chat_bar",
    "minimap_visible",
    "performance_monitor_enabled",
    "show_render_stats",
    "show_lag_meter"};

struct Settings {
  bool showTopEssentialsBar = true;
  bool showMovementPad = true;
  bool showActionCluster = true;
  bool showBottomChatBar = true;
  bool showMiniMap = false;
  bool performanceMonitorEnabled = false;
  bool showRenderStats = false;
  bool showLagMeter = false;

  bool showPerformanceOverlays() const {
    return performanceMonitorEnabled ||
           showRenderStats || showLagMeter;
  }
  bool allPrimaryVisible() const {
    return showTopEssentialsBar &&
           showMovementPad && showActionCluster &&
           showBottomChatBar;
  }
  int hiddenPrimaryCount() const {
    return (showTopEssentialsBar ? 0 : 1) +
           (showMovementPad ? 0 : 1) +
           (showActionCluster ? 0 : 1) +
           (showBottomChatBar ? 0 : 1);
  }
  bool isDefault() const {
    return *this == Settings{};
  }
  bool operator==(const Settings& o) const {
    return showTopEssentialsBar ==
               o.showTopEssentialsBar &&
           showMovementPad == o.showMovementPad &&
           showActionCluster ==
               o.showActionCluster &&
           showBottomChatBar ==
               o.showBottomChatBar &&
           showMiniMap == o.showMiniMap &&
           performanceMonitorEnabled ==
               o.performanceMonitorEnabled &&
           showRenderStats == o.showRenderStats &&
           showLagMeter == o.showLagMeter;
  }
  // D-C854-3: Show All, opt-ins kept.
  Settings withAllPrimaryShown() const {
    Settings next = *this;
    next.showTopEssentialsBar = true;
    next.showMovementPad = true;
    next.showActionCluster = true;
    next.showBottomChatBar = true;
    return next;
  }
  // D-C854-1: Android toggle semantics.
  Settings withPerformanceOverlays(
      bool enabled) const {
    Settings next = *this;
    if (enabled) {
      if (!showPerformanceOverlays())
        next.showRenderStats = true;
    } else {
      next.performanceMonitorEnabled = false;
      next.showRenderStats = false;
      next.showLagMeter = false;
    }
    return next;
  }
};

// D-C854-1: missing -> default.
inline Settings decode(
    const std::function<std::optional<bool>(
        const char*)>& stored) {
  const Settings d;
  auto get = [&](int i, bool fallback) {
    auto v = stored(kKeys[i]);
    return v ? *v : fallback;
  };
  Settings s;
  s.showTopEssentialsBar =
      get(0, d.showTopEssentialsBar);
  s.showMovementPad = get(1, d.showMovementPad);
  s.showActionCluster =
      get(2, d.showActionCluster);
  s.showBottomChatBar =
      get(3, d.showBottomChatBar);
  s.showMiniMap = get(4, d.showMiniMap);
  s.performanceMonitorEnabled =
      get(5, d.performanceMonitorEnabled);
  s.showRenderStats = get(6, d.showRenderStats);
  s.showLagMeter = get(7, d.showLagMeter);
  return s;
}

struct Plan {
  bool showTopEssentialsBar = false;
  bool showMovementPad = false;
  bool showActionCluster = false;
  bool showBottomChatBar = false;
  bool showMiniMap = false;
  bool showPerformanceOverlays = false;
  bool restoreChipVisible = false;
  int hiddenPrimaryCount = 0;
};

// D-C854-2/3: zen-first gate plan.
inline Plan planFor(const Settings& s, bool zenActive,
                    bool pickActive,
                    bool snapshotSuppressed) {
  Plan p;
  p.hiddenPrimaryCount = s.hiddenPrimaryCount();
  if (zenActive) return p;  // all false, chip too
  p.showTopEssentialsBar = s.showTopEssentialsBar;
  p.showMovementPad = s.showMovementPad;
  p.showActionCluster = s.showActionCluster;
  p.showBottomChatBar =
      s.showBottomChatBar && !pickActive;
  p.showMiniMap = s.showMiniMap;
  p.showPerformanceOverlays =
      s.showPerformanceOverlays();
  p.restoreChipVisible =
      p.hiddenPrimaryCount > 0 &&
      !snapshotSuppressed;
  return p;
}

class Policy {
 public:
  std::optional<Plan> plan(const Settings& s,
                           bool zenActive,
                           bool pickActive,
                           bool snapshotSuppressed) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++plans_;
    if (zenActive) ++zenPlans_;
    Plan p = planFor(s, zenActive, pickActive,
                     snapshotSuppressed);
    if (p.restoreChipVisible) ++chipShown_;
    return p;
  }
  std::optional<Settings> applyingRestore(
      const Settings& s) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++restores_;
    return s.withAllPrimaryShown();
  }
  void teardown() { tornDown_ = true; }
  int plans() const { return plans_; }
  int zenPlans() const { return zenPlans_; }
  int chipShown() const { return chipShown_; }
  int restores() const { return restores_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int plans_ = 0, zenPlans_ = 0, chipShown_ = 0;
  int restores_ = 0, refusals_ = 0;
};

inline bool hudCockpitGateOk854() {
  // Decode: stored false honoured, rest default.
  Settings dec = decode(
      [](const char* k) -> std::optional<bool> {
        if (std::strcmp(k, kKeys[0]) == 0 ||
            std::strcmp(k, kKeys[3]) == 0)
          return false;
        return std::nullopt;
      });
  Policy p;
  auto gated = p.plan(dec, false, false, false);
  // Zen: all hidden, chip hidden, count kept.
  Settings one;
  one.showMovementPad = false;
  auto zen = p.plan(one, true, false, false);
  // Pick suppresses chat only, no chip.
  auto pick = p.plan(Settings{}, false, true,
                     false);
  // Snapshot suppresses chip only.
  auto snap = p.plan(one, false, false, true);
  // Restore preserves opt-ins.
  Settings opt = one;
  opt.showMiniMap = true;
  opt.showLagMeter = true;
  auto restored = p.applyingRestore(opt);
  // Performance toggle semantics.
  Settings perfOn =
      Settings{}.withPerformanceOverlays(true);
  Settings perfKept =
      opt.withPerformanceOverlays(true);
  Settings perfOff =
      opt.withPerformanceOverlays(false);
  const int pl = p.plans(), zp = p.zenPlans(),
            cs = p.chipShown(), rs = p.restores();
  p.teardown();
  auto after = p.plan(Settings{}, false, false,
                      false);
  return kCycle == 854 && kDecisions == 4 &&
         kFlagCount == 8 && kPrimaryCount == 4 &&
         kRestoreChipMinHeightPx == 32 &&
         std::strcmp(kRestoreChipObjectName,
                     "world_hud_restore_chip") == 0 &&
         Settings{}.isDefault() &&
         dec.hiddenPrimaryCount() == 2 &&
         dec.showMovementPad &&
         dec.showActionCluster && !dec.showMiniMap &&
         gated && !gated->showTopEssentialsBar &&
         gated->showMovementPad &&
         gated->showActionCluster &&
         !gated->showBottomChatBar &&
         gated->restoreChipVisible &&
         gated->hiddenPrimaryCount == 2 &&
         zen && !zen->showMovementPad &&
         !zen->showTopEssentialsBar &&
         !zen->restoreChipVisible &&
         zen->hiddenPrimaryCount == 1 &&
         pick && !pick->showBottomChatBar &&
         pick->showTopEssentialsBar &&
         !pick->restoreChipVisible &&
         pick->hiddenPrimaryCount == 0 &&
         snap && !snap->showMovementPad &&
         !snap->restoreChipVisible &&
         snap->hiddenPrimaryCount == 1 &&
         restored && restored->allPrimaryVisible() &&
         restored->showMiniMap &&
         restored->showLagMeter &&
         restored->showPerformanceOverlays() &&
         perfOn.showRenderStats &&
         !perfOn.performanceMonitorEnabled &&
         perfKept.showLagMeter &&
         !perfKept.showRenderStats &&
         !perfOff.showPerformanceOverlays() &&
         pl == 4 && zp == 1 && cs == 1 && rs == 1 &&
         !after && p.refusals() == 1;
}

}  // namespace linkpoint::hudcockpitgate
