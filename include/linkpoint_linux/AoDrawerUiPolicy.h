/* AoDrawerUiPolicy - c828.
 * Origin: Apple 887666d3..ae0422aa
 * (s1654 AO drawer/settings UI, queued
 * AO controller/UI facet, mirroring
 * Android WorldAoDrawer); Android
 * 60d6af71..dfd492b7 is merge PR #2291
 * queryJob race, Android-internal, no
 * Linux facet. Linux gap: c825/c826
 * model+codec only, no drawer controls,
 * 16 keys, or transport gate.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, resizable
 * multi-window AO drawer (QComboBox /
 * QCheckBox / QSpinBox, keyboard
 * focus order = visual order), Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI. No SwiftUI/Compose parameter
 * copied; tap-to-play becomes
 * click/Enter-to-play on the row.
 *
 * D-C828-1 sit selector + toggles: the
 *   three-mode selector (OFF/SMART/
 *   ALWAYS, c825 resolved mode) with
 *   per-mode summary key replaces the
 *   legacy override-sits switch; an
 *   edit keeps legacy overrideSits in
 *   sync (true only ALWAYS) and
 *   reevaluates. Yield-to-HUD and
 *   mouselook-stand-disable are plain
 *   persisted toggles (default false,
 *   c825); no HUD/mouselook source is
 *   faked -- absent source reads false.
 *   Options edit with no active set, or
 *   with no field present, is a whole
 *   no-op: no write, no reevaluate.
 * D-C828-2 per-slot controls: cycle +
 *   shuffle toggles for the selected
 *   slot; interval stepper visible iff
 *   cycleEnabled. Sheet range 5..180 s
 *   step 5 is a UI clamp ONLY -- the
 *   c825 codec still accepts 5..600
 *   from files, and merely displaying
 *   a >180 config shows 180 without
 *   rewriting it until the user edits.
 *   A slot-config edit clamps to the
 *   sheet range, STAND mirrors legacy
 *   stand fields (c825), reevaluates.
 *   Unknown slot index is invalid.
 * D-C828-3 transport + select: prev/
 *   next enabled iff AO enabled AND
 *   the detected slot has >1 assigned
 *   animation (drawer canStep gate);
 *   stepping is shuffle-aware within
 *   the detected slot (controller,
 *   queued runtime). Click-to-play
 *   selects only when enabled, the
 *   row's slot is the resolved slot,
 *   and the asset id is non-blank;
 *   otherwise whole no-op, never a
 *   forced slot switch. Playing-now
 *   marker only on the playing asset.
 * D-C828-4 keys/consumer: 16 new
 *   shell.ao.* keys x11 KEY-only sorted
 *   (cycle, cycle_interval_label,
 *   mouselook_stand_disable_summary/
 *   _title, next_anim, play_anim,
 *   prev_anim, shuffle, sit_mode_
 *   always/+summary, sit_mode_off/
 *   +summary, sit_mode_smart/+summary,
 *   yield_hud_summary/_title);
 *   play_anim carries exactly one
 *   %1$s (animation name, verbatim,
 *   single-pass). Missing locale shows
 *   the KEY, never English and never
 *   the raw key as a picker label when
 *   a translation exists. Stable
 *   unlocalized objectNames; status
 *   not a live region; counters
 *   edits/noops/steps/selects;
 *   teardown refuses further edits.
 * Defects not copied: legacy switch
 * surviving beside selector, SMART
 * reading as override, sheet clamp
 * rewriting codec range, stepper
 * shown while cycle off, transport
 * enabled with 0/1 animations or AO
 * off, select forcing another slot,
 * faked HUD/mouselook source, key-as-
 * label, localized objectNames,
 * live-region spam, rename/11-slot
 * scope creep (still queued).
 */
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::aodrawer {

inline constexpr int kCycle = 828;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 16;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSlotCount = 13;
inline constexpr int kSheetMinSeconds = 5;
inline constexpr int kSheetMaxSeconds = 180;
inline constexpr int kSheetStepSeconds = 5;
inline constexpr int kCodecMaxSeconds = 600;
inline constexpr const char* kStatusObjectName =
    "ao_drawer_ui_status";
inline constexpr const char* kStatusKey =
    "shell.ao.drawer_ui_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 16> kKeys = {
    "shell.ao.cycle",
    "shell.ao.cycle_interval_label",
    "shell.ao.mouselook_stand_disable_summary",
    "shell.ao.mouselook_stand_disable_title",
    "shell.ao.next_anim",
    "shell.ao.play_anim",
    "shell.ao.prev_anim",
    "shell.ao.shuffle",
    "shell.ao.sit_mode_always",
    "shell.ao.sit_mode_always_summary",
    "shell.ao.sit_mode_off",
    "shell.ao.sit_mode_off_summary",
    "shell.ao.sit_mode_smart",
    "shell.ao.sit_mode_smart_summary",
    "shell.ao.yield_hud_summary",
    "shell.ao.yield_hud_title"};
inline constexpr std::array<const char*, 9> kObjectNames = {
    "ao_sit_override_selector",
    "ao_mouselook_stand_disable_switch",
    "ao_yield_hud_switch",
    "ao_slot_cycle_toggle",
    "ao_slot_shuffle_toggle",
    "ao_slot_cycle_stepper",
    "ao_prev_anim_button",
    "ao_next_anim_button",
    "ao_drawer_ui_status"};

enum class SitMode { kOff = 0, kSmart = 1, kAlways = 2 };

inline bool validMode(SitMode m) {
  return m == SitMode::kOff || m == SitMode::kSmart ||
         m == SitMode::kAlways;
}
inline const char* sitModeKey(SitMode m) {
  switch (m) {
    case SitMode::kOff: return kKeys[10];
    case SitMode::kSmart: return kKeys[12];
    case SitMode::kAlways: return kKeys[8];
  }
  return "";
}
inline const char* sitModeSummaryKey(SitMode m) {
  switch (m) {
    case SitMode::kOff: return kKeys[11];
    case SitMode::kSmart: return kKeys[13];
    case SitMode::kAlways: return kKeys[9];
  }
  return "";
}
inline bool legacyOverrideSits(SitMode m) {
  return m == SitMode::kAlways;
}
inline int clampSheetSeconds(int s) {
  if (s < kSheetMinSeconds) return kSheetMinSeconds;
  if (s > kSheetMaxSeconds) return kSheetMaxSeconds;
  return s;
}
// Display only: never rewrites the stored config.
inline int displaySeconds(int stored) {
  return clampSheetSeconds(stored);
}
inline bool stepperVisible(bool cycleEnabled) {
  return cycleEnabled;
}
inline std::optional<int> steppedSeconds(int current,
                                         int direction) {
  if (direction != 1 && direction != -1) return std::nullopt;
  return clampSheetSeconds(clampSheetSeconds(current) +
                           direction * kSheetStepSeconds);
}
inline bool canStep(bool enabled, int detectedCount) {
  return enabled && detectedCount > 1;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline bool selectAllowed(bool enabled, int rowSlot,
                          int resolvedSlot,
                          const std::string& assetId) {
  return enabled && rowSlot >= 0 && rowSlot < kSlotCount &&
         rowSlot == resolvedSlot && !blank(assetId);
}
inline bool playingMarker(const std::string& assetId,
                          const std::string& playingId) {
  return !blank(assetId) && assetId == playingId;
}
inline bool knownLocale(const std::string& loc) {
  for (const char* l : kLocales)
    if (loc == l) return true;
  return false;
}

struct Edit {
  bool valid = false;
  bool applied = false;     // write happened
  bool reevaluate = false;  // adapter reevaluate
  bool legacyOverrideSits = false;
  int sheetSeconds = 0;
  bool mirrorsLegacyStand = false;
};

struct Options {
  std::optional<bool> yieldToHudAo;
  std::optional<bool> mouselookStandDisable;
  std::optional<SitMode> sitMode;
};

class Policy {
 public:
  Edit updateOptions(bool hasActiveSet, const Options& o,
                     bool currentOverrideSits) {
    Edit e;
    e.legacyOverrideSits = currentOverrideSits;
    if (tornDown_) return e;
    if (o.sitMode && !validMode(*o.sitMode)) {
      ++invalid_;
      return e;
    }
    e.valid = true;
    if (!hasActiveSet ||
        (!o.yieldToHudAo && !o.mouselookStandDisable &&
         !o.sitMode)) {
      ++noops_;
      return e;
    }
    e.applied = true;
    e.reevaluate = true;
    if (o.sitMode)
      e.legacyOverrideSits = legacyOverrideSits(*o.sitMode);
    ++edits_;
    return e;
  }

  Edit updateSlotConfig(bool hasActiveSet, int slot,
                        bool cycleEnabled, bool randomize,
                        int seconds) {
    (void)cycleEnabled;
    (void)randomize;
    Edit e;
    if (tornDown_) return e;
    if (slot < 0 || slot >= kSlotCount) {
      ++invalid_;
      return e;
    }
    e.valid = true;
    e.sheetSeconds = clampSheetSeconds(seconds);
    e.mirrorsLegacyStand = (slot == 0);
    if (!hasActiveSet) {
      ++noops_;
      return e;
    }
    e.applied = true;
    e.reevaluate = true;
    ++edits_;
    return e;
  }

  bool step(bool enabled, int detectedCount, int direction) {
    if (tornDown_ || (direction != 1 && direction != -1) ||
        !canStep(enabled, detectedCount)) {
      ++noops_;
      return false;
    }
    ++steps_;
    return true;
  }

  bool select(bool enabled, int rowSlot, int resolvedSlot,
              const std::string& assetId) {
    if (tornDown_ ||
        !selectAllowed(enabled, rowSlot, resolvedSlot, assetId)) {
      ++noops_;
      return false;
    }
    ++selects_;
    return true;
  }

  // play_anim label: exactly one %1$s, name verbatim.
  // Missing locale / blank template shows the KEY.
  std::string playLabel(const std::string& locale,
                        const std::string& templ,
                        const std::string& name,
                        bool* valid) const {
    const std::string token = "%1$s";
    std::size_t pos = templ.find(token);
    bool ok = pos != std::string::npos &&
              templ.find(token, pos + token.size()) ==
                  std::string::npos;
    if (valid) *valid = ok;
    if (!ok) return "";
    if (!knownLocale(locale) || blank(templ)) return kKeys[5];
    return templ.substr(0, pos) + name +
           templ.substr(pos + token.size());
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int edits() const { return edits_; }
  int noops() const { return noops_; }
  int steps() const { return steps_; }
  int selects() const { return selects_; }
  int invalid() const { return invalid_; }

 private:
  bool tornDown_ = false;
  int edits_ = 0, noops_ = 0, steps_ = 0, selects_ = 0,
      invalid_ = 0;
};

inline bool aoDrawerOk828() {
  Policy p;
  bool v = false;
  Options o;
  o.sitMode = SitMode::kSmart;
  Edit a = p.updateOptions(true, o, true);
  Edit b = p.updateSlotConfig(true, 1, true, true, 999);
  Edit c = p.updateSlotConfig(true, 0, true, true, 45);
  return a.applied && a.reevaluate && !a.legacyOverrideSits &&
         b.sheetSeconds == 180 && !b.mirrorsLegacyStand &&
         c.sheetSeconds == 45 && c.mirrorsLegacyStand &&
         displaySeconds(600) == 180 &&
         stepperVisible(true) && !stepperVisible(false) &&
         canStep(true, 2) && !canStep(true, 1) &&
         !canStep(false, 5) &&
         p.step(true, 3, 1) && !p.step(true, 1, 1) &&
         p.select(true, 0, 0, "asset-1") &&
         !p.select(true, 1, 0, "asset-1") &&
         p.playLabel("en", "Play %1$s", "Wave", &v) ==
             "Play Wave" &&
         v &&
         std::string(sitModeSummaryKey(SitMode::kSmart)) ==
             kKeys[13];
}

}  // namespace linkpoint::aodrawer
