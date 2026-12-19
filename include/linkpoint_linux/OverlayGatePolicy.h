/* OverlayGatePolicy — mirror cycle 768.
 * Origin: Android 1597a3f7eaa256f737fc7f7daa6ae4654a9f6cbb
 * "Fix WorldScreen.anyOverlayOpen regression" in range
 * 9a2572b6..d413aeb6 (30c/130f, mostly test-viewport,
 * merges, plural-form and voice/capability race fixes;
 * Apple 6d4f54a8..6370ba86 is 2c/4f test-alignment only).
 * Translated to Linux: Qt6 desktop world window,
 * mouse+keyboard, resizable multi-window over base
 * linuxX64/linuxArm64 C ABI. Overlay state arrives from
 * the Qt shell; this governs only whether world
 * locomotion input is gated. Supersedes the term list
 * in ModalOverlayGating.h (c582, credited): that list
 * lacked the three target terms below, so keyboard/
 * gamepad locomotion stayed live behind them.
 *
 * D-C768-1 blocking terms (17): selectedPick,
 *   radialProfileTarget, sharedMediaTarget,
 *   visualLensTarget, quickBuyTarget, modal-sheet
 *   tool (presentationMode == MODAL_SHEET only),
 *   hudMenuOpen, hudEditLayoutMode,
 *   chatMiniFeedExpanded, showSnapshotPreview,
 *   capturing360, pendingTeleportPrompt,
 *   pendingChatCommandPrompt, groupInspector,
 *   parcelInspector, activeTeleport, activeError.
 *   The three target terms (radial profile, visual
 *   lens, quick buy) are new to Linux; each alone
 *   gates input. Linux hosts: radial profile = modal
 *   QDialog, visual lens / quick buy = modal QDialog
 *   over the world window, never a phone sheet.
 * D-C768-2 excluded by design (never gate alone):
 *   docked-viewport tool, camControlsExpanded,
 *   buildStudioTarget, diagnosticPickMode. The
 *   regressed Android rule (any tool != NONE ||
 *   camControlsExpanded || buildStudioTarget) froze
 *   locomotion behind docked panels; it is retired
 *   here too and kept only as legacyAnyOverlayOpen
 *   to prove the delta. Docked QDockWidget/QSplitter
 *   panes and Camera Controls stay non-modal: W/A/S/D,
 *   F fly and gamepad axes stay live beside them.
 * D-C768-3 gate composition: locomotion is live iff
 *   worldActive && viewportFocused &&
 *   !textInputFocused && !anyOverlayOpen. Inactive
 *   world never holds the gate and never moves;
 *   reactivation recomputes from live terms, never a
 *   stale latched value. Unknown tool index fails
 *   CLOSED (modal, gate held), per c582 D-C582-8.
 * D-C768-4 Qt consumer: KEY-only status, objectName +
 *   polite AT-SPI, no focus steal on gate change,
 *   Esc dismissal order unchanged (non-gating is not
 *   non-dismissible); counters gated/ungated;
 *   teardown clears counters and refuses counting
 *   (the pure predicate stays safe). No XDG
 *   persistence of overlay state (session-only).
 * Defects not copied: source-substring test
 *   assertions (brittle to formatting/renaming) —
 *   Linux pins the semantic term table instead;
 *   buildStudioTarget double-counted beside the
 *   docked Build Studio tool; camControlsExpanded
 *   gating locomotion.
 */
#pragma once
#include <cstdint>
#include <string>

#include "linkpoint_linux/ModalOverlayGating.h"

namespace linkpoint::overlaygate {

inline constexpr int kCycle = 768;
inline constexpr int kDecisions = 4;
inline constexpr int kBlockingTermCount = 17;
inline constexpr int kBoolTermCount = 16;
inline constexpr int kNewTermCount = 3;
inline constexpr int kExcludedCount = 4;
inline constexpr const char* kStatusObjectName =
    "overlay_gate_status";
inline constexpr const char* kStatusKey =
    "shell.world.overlay_gate_status";
inline constexpr const char* kOriginSha =
    "1597a3f7eaa256f737fc7f7daa6ae4654a9f6cbb";

/* D-C768-1: exact blocking term names, Android order. */
inline constexpr const char* kBlockingTerms[kBlockingTermCount] = {
  "selectedPick", "radialProfileTarget",
  "sharedMediaTarget", "visualLensTarget",
  "quickBuyTarget", "modalSheetTool", "hudMenuOpen",
  "hudEditLayoutMode", "chatMiniFeedExpanded",
  "showSnapshotPreview", "capturing360",
  "pendingTeleportPrompt", "pendingChatCommandPrompt",
  "groupInspector", "parcelInspector",
  "activeTeleport", "activeError",
};
/* D-C768-2: never gate alone. */
inline constexpr const char* kExcludedTerms[kExcludedCount] = {
  "dockedViewportTool", "camControlsExpanded",
  "buildStudioTarget", "diagnosticPickMode",
};

struct Terms {
  bool selectedPick = false;
  bool radialProfileTarget = false;
  bool sharedMediaTarget = false;
  bool visualLensTarget = false;
  bool quickBuyTarget = false;
  modalgating::Tool activeTool = modalgating::Tool::None;
  bool hudMenuOpen = false;
  bool hudEditLayoutMode = false;
  bool chatMiniFeedExpanded = false;
  bool showSnapshotPreview = false;
  bool capturing360 = false;
  bool pendingTeleportPrompt = false;
  bool pendingChatCommandPrompt = false;
  bool groupInspector = false;
  bool parcelInspector = false;
  bool activeTeleport = false;
  bool activeError = false;
  /* Excluded state, carried so the delta is testable. */
  bool camControlsExpanded = false;
  bool buildStudioTarget = false;
  bool diagnosticPickMode = false;
};

inline bool modalTool(const Terms& t) {
  return modalgating::toolGatesInput(t.activeTool);
}

/* Bool terms in kBlockingTerms order minus modal tool
 * (index 5); nullptr-safe by construction. */
inline bool boolTerm(const Terms& t, int i) {
  switch (i) {
    case 0: return t.selectedPick;
    case 1: return t.radialProfileTarget;
    case 2: return t.sharedMediaTarget;
    case 3: return t.visualLensTarget;
    case 4: return t.quickBuyTarget;
    case 5: return t.hudMenuOpen;
    case 6: return t.hudEditLayoutMode;
    case 7: return t.chatMiniFeedExpanded;
    case 8: return t.showSnapshotPreview;
    case 9: return t.capturing360;
    case 10: return t.pendingTeleportPrompt;
    case 11: return t.pendingChatCommandPrompt;
    case 12: return t.groupInspector;
    case 13: return t.parcelInspector;
    case 14: return t.activeTeleport;
    case 15: return t.activeError;
    default: return false;
  }
}
inline void setBoolTerm(Terms& t, int i, bool v) {
  switch (i) {
    case 0: t.selectedPick = v; break;
    case 1: t.radialProfileTarget = v; break;
    case 2: t.sharedMediaTarget = v; break;
    case 3: t.visualLensTarget = v; break;
    case 4: t.quickBuyTarget = v; break;
    case 5: t.hudMenuOpen = v; break;
    case 6: t.hudEditLayoutMode = v; break;
    case 7: t.chatMiniFeedExpanded = v; break;
    case 8: t.showSnapshotPreview = v; break;
    case 9: t.capturing360 = v; break;
    case 10: t.pendingTeleportPrompt = v; break;
    case 11: t.pendingChatCommandPrompt = v; break;
    case 12: t.groupInspector = v; break;
    case 13: t.parcelInspector = v; break;
    case 14: t.activeTeleport = v; break;
    case 15: t.activeError = v; break;
    default: break;
  }
}

inline bool anyOverlayOpen(const Terms& t) {
  if (modalTool(t)) return true;
  for (int i = 0; i < kBoolTermCount; ++i)
    if (boolTerm(t, i)) return true;
  return false;
}
inline int blockingTermCount(const Terms& t) {
  int n = modalTool(t) ? 1 : 0;
  for (int i = 0; i < kBoolTermCount; ++i)
    if (boolTerm(t, i)) ++n;
  return n;
}
/* Retired regressed rule, only to prove the delta. */
inline bool legacyAnyOverlayOpen(const Terms& t) {
  return anyOverlayOpen(t) ||
         t.activeTool != modalgating::Tool::None ||
         t.camControlsExpanded || t.buildStudioTarget;
}

/* D-C768-3 */
inline bool propagatedOverlayOpen(bool worldActive,
                                  const Terms& t) {
  return worldActive ? anyOverlayOpen(t) : false;
}
inline bool locomotionLive(bool worldActive,
                           bool viewportFocused,
                           bool textInputFocused,
                           const Terms& t) {
  return worldActive && viewportFocused &&
         !textInputFocused && !anyOverlayOpen(t);
}
inline bool toolIndexGates(int v) {
  return modalgating::modeForIndex(v) ==
         modalgating::Mode::ModalSheet;
}

inline bool overlayGateOk768() {
  if (kCycle != 768 || kDecisions != 4) return false;
  Terms empty;
  if (anyOverlayOpen(empty) || blockingTermCount(empty))
    return false;
  for (int i = 0; i < kBoolTermCount; ++i) {
    Terms t; setBoolTerm(t, i, true);
    if (!anyOverlayOpen(t) || blockingTermCount(t) != 1)
      return false;
  }
  Terms docked;
  docked.activeTool = modalgating::Tool::BuildStudio;
  docked.camControlsExpanded = true;
  docked.buildStudioTarget = true;
  docked.diagnosticPickMode = true;
  if (anyOverlayOpen(docked) ||
      !legacyAnyOverlayOpen(docked)) return false;
  Terms modal;
  modal.activeTool = modalgating::Tool::ToolsMenu;
  return anyOverlayOpen(modal) &&
         blockingTermCount(modal) == 1 &&
         toolIndexGates(999) && toolIndexGates(-1);
}

/* D-C768-4 */
class Policy {
 public:
  bool gate(const Terms& t) {
    bool g = anyOverlayOpen(t);
    if (!tornDown_) { if (g) ++gated_; else ++ungated_; }
    return g;
  }
  int64_t gated() const { return gated_; }
  int64_t ungated() const { return ungated_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    gated_ = ungated_ = 0; tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t gated_ = 0, ungated_ = 0;
};

}  // namespace linkpoint::overlaygate
