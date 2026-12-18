/* AlertCuePolicy — mirror cycle 751.
 * Origin: Apple a11b8a61 session-1509
 * alert cue (queued since c745, next
 * after the c750 keyword cue): a pure
 * effectForAlertFeedback decision —
 * the alert effect unless master-muted,
 * because the player UI gate ignores
 * master mute by design — wired so
 * playAlertFeedback replaces the OS
 * system sound with the effect cue
 * (replace, not layer; gated-off is
 * silent; haptic unchanged). The alert
 * effect itself is Linux c740. This
 * governs only the shell decision for
 * one alert-feedback request, in Linux
 * parameters: Qt6 desktop, mouse+
 * keyboard, multi-window panes over
 * the base linuxX64/linuxArm64 C ABI.
 * No protocol behaviour invented:
 * alert requests and mute/gate state
 * arrive from base/settings.
 *
 * D-C751-1 decision + master mute: an
 *   alert-feedback request cues the
 *   alert effect unless master-muted.
 *   The mute check lives in this
 *   decision, not the c740 player gate
 *   (which deliberately excludes master
 *   mute for interaction cues), so a
 *   master-muted user hears no alert
 *   cue — and no fallback either.
 * D-C751-2 replace, never layer: the
 *   plan is exactly one of silent or
 *   the alert effect. The desktop
 *   system bell / freedesktop alert
 *   sound is never played, alone or
 *   under the effect; a gated-off or
 *   muted alert is simply silent. The
 *   visual alert surface is unchanged
 *   by the cue decision either way
 *   (the desktop analogue of Apple's
 *   unchanged haptic).
 * D-C751-3 downstream gate intact: the
 *   decision does not bypass the c740
 *   player gate — UI sounds off, UI
 *   gain below the audible floor
 *   (0.001, NaN included), or the
 *   per-effect cooldown still running
 *   each keep the cue silent, and a
 *   refused cue stamps no cooldown
 *   (that stamp is the player's, on
 *   an actual play only).
 * D-C751-4 consumer: Qt objectName +
 *   localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   cued/muted/gated; teardown clears
 *   counters and refuses more.
 * Defects not copied: system bell
 * layered under (or substituted for)
 * the effect; master mute ignored
 * because the player gate excludes
 * it; decision bypassing UI-sounds/
 * gain/cooldown; visual alert coupled
 * to the cue; English literal labels.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::alertcue {

inline constexpr int kCycle = 751;
inline constexpr int kDecisions = 4;
inline constexpr double kAudibleGainFloor = 0.001;
inline constexpr const char* kEffectName = "alert";
inline constexpr const char* kStatusObjectName =
    "alert_cue_status";
inline constexpr const char* kStatusKey =
    "shell.sound.alert_cue_status";

enum class Cue : int {
  kSilent = 0,
  kAlert = 1, /* the c740 alert effect */
};

struct Plan {
  Cue cue = Cue::kSilent;
  /* D-C751-2: never the desktop bell. */
  bool playSystemBell = false;
  /* D-C751-2: visual surface untouched. */
  bool visualUnchanged = true;
};

/* D-C751-1: pure alert-feedback decision. */
inline Plan planFor(bool masterMuted) {
  Plan plan;
  plan.cue = masterMuted ? Cue::kSilent : Cue::kAlert;
  return plan;
}

/* D-C751-3: c740 player gate, composed —
 * true iff the planned cue may sound. */
inline bool audible(const Plan& plan, bool uiSoundsOn,
                    double uiGain,
                    bool cooldownElapsed) {
  if (plan.cue != Cue::kAlert) return false;
  if (!uiSoundsOn) return false;
  if (!(uiGain >= kAudibleGainFloor)) return false;
  return cooldownElapsed;
}

inline bool alertCueOk751() {
  return kCycle == 751 && kDecisions == 4 &&
         kAudibleGainFloor > 0.0;
}

class Policy {
 public:
  /* One alert-feedback request through
   * decision + gate; true iff the alert
   * effect should sound (player stamps
   * cooldown on that play). */
  bool onAlert(bool masterMuted, bool uiSoundsOn,
               double uiGain, bool cooldownElapsed) {
    if (tornDown_) return false;
    const Plan plan = planFor(masterMuted);
    if (masterMuted) {
      ++muted_;
      return false;
    }
    if (!audible(plan, uiSoundsOn, uiGain,
                 cooldownElapsed)) {
      ++gated_;
      return false;
    }
    ++cued_;
    return true;
  }

  int64_t cued() const { return cued_; }
  int64_t muted() const { return muted_; }
  int64_t gated() const { return gated_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    cued_ = muted_ = gated_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t cued_ = 0, muted_ = 0, gated_ = 0;
};

}  // namespace linkpoint::alertcue
