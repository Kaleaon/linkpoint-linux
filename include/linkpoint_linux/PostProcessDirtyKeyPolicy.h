/* PostProcessDirtyKeyPolicy.h -- mirror cycle
 * 716 (Linux). Newest Android
 * 66458bda..ae55a3d1 is 10 commits / 63 files
 * (exact via PAT compare); the genuine
 * renderer contract is fba6c521 "Decouple
 * post-process dirty keys and defer ULTRA LUT
 * promotion" (PR #1581): the cinematic grade
 * now splits colorGradingActive from active
 * (a DoF-only look no longer selects the ULTRA
 * LUT), Filament ColorGrading rebuilds key on
 * an exact ColorGradingBuildKey (tone mapper,
 * exposure, contrast, saturation, temperature,
 * tint, shadows/midtones/highlights balance,
 * LUT quality, wide gamut -- bloom, DoF and
 * view flags excluded, so those edits never
 * trigger a synchronous 3D LUT rebuild), bloom
 * / DoF / dithering / post-processing-enabled
 * each apply only when their own key changes,
 * and an interactive ULTRA (64^3) edit is
 * capped at HIGH (32^3) while grading inputs
 * keep changing, promoting once they stay
 * stable for a 200 ms settle window. Sealed
 * core reasons (034946ab) and core-telecom
 * voice (8fdf656d) queue behind it; Apple
 * 5bf65462..5028c867 (47 commits / 55 files)
 * queues too. Linux had no grading build key,
 * LUT quality, or settle policy at all
 * (grep-verified).
 *
 * Linux translation (Qt6 desktop, Filament on
 * Vulkan, mouse+keyboard phototools dock,
 * resizable multi-window): the phototools
 * sliders feed the same resolved grade; the
 * render loop asks this tracker for a per-frame
 * apply plan and only touches the Filament
 * View/ColorGrading handles whose key changed.
 * Timestamps are monotonic nanoseconds
 * (CLOCK_MONOTONIC / steady_clock) supplied by
 * the mount, never wall time. Qt6/moc mount +
 * Filament Vulkan view + base .so grade feed
 * pending U-66 -- contract only, not claimed;
 * no protocol behaviour invented (the grade
 * values themselves are owned by the cinematic
 * look resolver, credited not duplicated).
 *
 * Defects not copied: Android's data-class
 * float equality distinguishes -0.0f from 0.0f
 * and a NaN input would compare unequal every
 * frame, rebuilding the LUT forever; Linux
 * sanitizes non-finite grading inputs to their
 * neutral values and normalizes -0.0 to 0.0
 * before keying. Android also leaves the
 * applied profile holding the capped HIGH
 * quality while promotion is pending, so its
 * frame early-out needs a separate
 * pendingUltraPromotion guard; Linux keeps
 * requested vs effective quality distinct in
 * the plan, making the pending state explicit.
 *
 * D-C716-1 grade activity split
 *          (colorGradingActive vs active;
 *          0.02 thresholds, DoF-only inactive),
 * D-C716-2 exact build key (grading fields +
 *          LUT + gamut; bloom/DoF/view edits
 *          leave it unchanged; sanitization),
 * D-C716-3 decoupled dirty keys + deferred
 *          ULTRA (per-pass dirty flags, 200 ms
 *          settle, never promote MEDIUM/HIGH,
 *          first frame immediate),
 * D-C716-4 consumer (counters, status,
 *          teardown).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::postdirty {

inline constexpr int kCycle = 716;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "post_process_dirty_key_status";
inline constexpr const char* kStatusKey =
    "shell.viewport.post_process_dirty_key_status";
/* Android COLOR_GRADING_ULTRA_SETTLE_WINDOW_NANOS. */
inline constexpr long long kUltraSettleWindowNanos =
    200000000LL;
/* Android CinematicLook activity threshold. */
inline constexpr float kGradeActivityThreshold = 0.02f;

enum class ToneMapper { Linear, Aces, Filmic, Neutral };
enum class LutQuality { Medium, High, Ultra };
enum class Dithering { None, Temporal };

/* Resolved cinematic grade inputs (the fields
 * CinematicLook.resolve produces that this
 * policy keys on). lookFilterNeutral stands in
 * for PhotoLookFilter.NEUTRAL. */
struct GradeInputs {
  bool lookFilterNeutral = true;
  ToneMapper toneMapper = ToneMapper::Neutral;
  float exposureEv = 0.0f;
  float contrast = 1.0f;
  float saturation = 1.0f;
  float temperature = 0.0f;
  float tint = 0.0f;
  float shadowsBalance = 0.0f;
  float midtonesBalance = 0.0f;
  float highlightsBalance = 0.0f;
  bool dofEnabled = false;
  float dofFocusDistanceMeters = 0.0f;
  float dofApertureFStop = 2.8f;
};

inline float finiteOr(float v, float neutral) {
  if (!std::isfinite(v)) return neutral;
  return v == 0.0f ? 0.0f : v;  // normalize -0.0
}
/* Non-finite inputs fall back to neutral so a
 * bad slider value can never key a rebuild
 * every frame (defect not copied). */
inline GradeInputs sanitized(const GradeInputs& g) {
  GradeInputs out = g;
  out.exposureEv = finiteOr(g.exposureEv, 0.0f);
  out.contrast = finiteOr(g.contrast, 1.0f);
  out.saturation = finiteOr(g.saturation, 1.0f);
  out.temperature = finiteOr(g.temperature, 0.0f);
  out.tint = finiteOr(g.tint, 0.0f);
  out.shadowsBalance = finiteOr(g.shadowsBalance, 0.0f);
  out.midtonesBalance = finiteOr(g.midtonesBalance, 0.0f);
  out.highlightsBalance =
      finiteOr(g.highlightsBalance, 0.0f);
  out.dofFocusDistanceMeters =
      finiteOr(g.dofFocusDistanceMeters, 0.0f);
  out.dofApertureFStop = finiteOr(g.dofApertureFStop, 2.8f);
  return out;
}

/* ---- D-C716-1: activity split ---- */
/* Verbatim Android rule: any non-neutral look
 * filter / tone mapper, or any grading term
 * beyond the 0.02 threshold. DoF is NOT a
 * grading term. */
inline bool colorGradingActive(const GradeInputs& raw) {
  const GradeInputs g = sanitized(raw);
  const float t = kGradeActivityThreshold;
  return !g.lookFilterNeutral ||
         g.toneMapper != ToneMapper::Neutral ||
         std::fabs(g.exposureEv) > t ||
         std::fabs(g.contrast - 1.0f) > t ||
         std::fabs(g.saturation - 1.0f) > t ||
         std::fabs(g.temperature) > t ||
         std::fabs(g.tint) > t ||
         std::fabs(g.shadowsBalance) > t ||
         std::fabs(g.midtonesBalance) > t ||
         std::fabs(g.highlightsBalance) > t;
}
/* active (post required by the grade) is the
 * DoF term OR the grading term -- a DoF-only
 * look is active but not grading-active, so
 * the output profile keeps it at HIGH. */
inline bool gradeActive(const GradeInputs& g) {
  return g.dofEnabled || colorGradingActive(g);
}

/* ---- D-C716-2: exact build key ---- */
/* Exactly the fields Filament's
 * ColorGrading.Builder consumes. Bloom, DoF
 * and view-level flags are absent by design. */
struct ColorGradingBuildKey {
  ToneMapper toneMapper = ToneMapper::Neutral;
  float exposureEv = 0.0f;
  float contrast = 1.0f;
  float saturation = 1.0f;
  float temperature = 0.0f;
  float tint = 0.0f;
  float shadowsBalance = 0.0f;
  float midtonesBalance = 0.0f;
  float highlightsBalance = 0.0f;
  LutQuality lutQuality = LutQuality::High;
  bool wideColorGamutEnabled = false;

  bool operator==(const ColorGradingBuildKey& o) const {
    return toneMapper == o.toneMapper &&
           exposureEv == o.exposureEv &&
           contrast == o.contrast &&
           saturation == o.saturation &&
           temperature == o.temperature && tint == o.tint &&
           shadowsBalance == o.shadowsBalance &&
           midtonesBalance == o.midtonesBalance &&
           highlightsBalance == o.highlightsBalance &&
           lutQuality == o.lutQuality &&
           wideColorGamutEnabled == o.wideColorGamutEnabled;
  }
  bool operator!=(const ColorGradingBuildKey& o) const {
    return !(*this == o);
  }
  /* Look parameters only, ignoring LUT
   * precision and gamut mapping -- the settle
   * clock keys on this. */
  bool hasSameGradingInputs(
      const ColorGradingBuildKey& o) const {
    return toneMapper == o.toneMapper &&
           exposureEv == o.exposureEv &&
           contrast == o.contrast &&
           saturation == o.saturation &&
           temperature == o.temperature && tint == o.tint &&
           shadowsBalance == o.shadowsBalance &&
           midtonesBalance == o.midtonesBalance &&
           highlightsBalance == o.highlightsBalance;
  }
};

inline ColorGradingBuildKey buildColorGradingKey(
    const GradeInputs& raw, LutQuality lutQuality,
    bool wideColorGamutEnabled) {
  const GradeInputs g = sanitized(raw);
  ColorGradingBuildKey k;
  k.toneMapper = g.toneMapper;
  k.exposureEv = g.exposureEv;
  k.contrast = g.contrast;
  k.saturation = g.saturation;
  k.temperature = g.temperature;
  k.tint = g.tint;
  k.shadowsBalance = g.shadowsBalance;
  k.midtonesBalance = g.midtonesBalance;
  k.highlightsBalance = g.highlightsBalance;
  k.lutQuality = lutQuality;
  k.wideColorGamutEnabled = wideColorGamutEnabled;
  return k;
}

/* ---- D-C716-3: deferred ULTRA promotion ---- */
/* Cap interactive drags at HIGH while inputs
 * change frame-to-frame; promote to ULTRA once
 * stable past the settle window. First-frame
 * initialization builds immediately at the
 * requested quality; MEDIUM/HIGH never promote.
 * Timestamps are monotonic nanoseconds. */
inline LutQuality resolveInteractiveLutQuality(
    LutQuality requested, bool hasAppliedColorGrading,
    long long nowNanos,
    std::optional<long long> lastInputChangeNanos,
    long long settleWindowNanos =
        kUltraSettleWindowNanos) {
  if (requested != LutQuality::Ultra) return requested;
  if (!hasAppliedColorGrading || !lastInputChangeNanos)
    return LutQuality::Ultra;
  const long long elapsed = nowNanos - *lastInputChangeNanos;
  return (elapsed < 0 || elapsed >= settleWindowNanos)
             ? LutQuality::Ultra
             : LutQuality::High;
}

/* One frame's post-process inputs. bloomKey is
 * the caller's exact bloom-plan identity (any
 * change dirties bloom only); the grade feeds
 * the build key and the DoF key. */
struct FrameInputs {
  GradeInputs grade;
  LutQuality requestedLutQuality = LutQuality::High;
  bool wideColorGamutEnabled = false;
  long long bloomKey = 0;
  bool bloomEnabled = false;
  bool postRequiredByPasses = false;
  bool capOptionalPostFx = false;
  Dithering dithering = Dithering::None;
  bool postProcessingEnabled = false;
  long long nowNanos = 0;
};

struct ApplyPlan {
  bool gradingDirty = false;
  bool bloomDirty = false;
  bool dofDirty = false;
  bool ditheringDirty = false;
  bool postProcessingDirty = false;
  bool dofEnabled = false;
  bool gamutMapping = true;
  bool pendingUltraPromotion = false;
  LutQuality effectiveLutQuality = LutQuality::High;
  ColorGradingBuildKey targetKey;
  bool anyDirty() const {
    return gradingDirty || bloomDirty || dofDirty ||
           ditheringDirty || postProcessingDirty;
  }
};

class Tracker {
 public:
  /* Compute (and stage) this frame's plan.
   * Staging records the input-change timestamp
   * exactly as Android does: when the candidate
   * grading inputs differ from the applied key. */
  ApplyPlan plan(const FrameInputs& in) {
    ApplyPlan p;
    const ColorGradingBuildKey candidate =
        buildColorGradingKey(in.grade,
                             in.requestedLutQuality,
                             in.wideColorGamutEnabled);
    if (appliedKey_ &&
        !appliedKey_->hasSameGradingInputs(candidate))
      lastInputChangeNanos_ = in.nowNanos;
    p.effectiveLutQuality = resolveInteractiveLutQuality(
        in.requestedLutQuality, appliedKey_.has_value(),
        in.nowNanos, lastInputChangeNanos_);
    p.targetKey = candidate;
    p.targetKey.lutQuality = p.effectiveLutQuality;
    p.gamutMapping = !in.wideColorGamutEnabled;
    p.gradingDirty =
        !appliedKey_ || *appliedKey_ != p.targetKey;
    p.pendingUltraPromotion =
        p.effectiveLutQuality != in.requestedLutQuality;
    p.bloomDirty =
        !appliedBloomKey_ || *appliedBloomKey_ != in.bloomKey;
    p.dofEnabled = in.grade.dofEnabled &&
                   in.postRequiredByPasses &&
                   !in.capOptionalPostFx;
    const float focus =
        finiteOr(in.grade.dofFocusDistanceMeters, 0.0f);
    p.dofDirty = !dofInitialized_ ||
                 appliedDofEnabled_ != p.dofEnabled ||
                 (p.dofEnabled &&
                  appliedDofFocusMeters_ != focus);
    p.ditheringDirty =
        !appliedDithering_ || *appliedDithering_ != in.dithering;
    p.postProcessingDirty =
        !appliedPostEnabled_ ||
        *appliedPostEnabled_ != in.postProcessingEnabled;
    staged_ = in;
    stagedPlan_ = p;
    return p;
  }

  /* Apply the staged plan: only dirty passes
   * touch their Filament handles. Rebuilding
   * grading destroys the previous handle
   * (counted); reaching the requested quality
   * clears the settle clock. */
  void commit() {
    if (!stagedPlan_) return;
    const ApplyPlan& p = *stagedPlan_;
    const FrameInputs& in = *staged_;
    if (p.bloomDirty) {
      appliedBloomKey_ = in.bloomKey;
      ++bloomApplies_;
    }
    if (p.dofDirty) {
      appliedDofEnabled_ = p.dofEnabled;
      appliedDofFocusMeters_ =
          finiteOr(in.grade.dofFocusDistanceMeters, 0.0f);
      dofInitialized_ = true;
      ++dofApplies_;
    }
    if (p.gradingDirty) {
      const bool wasUltra =
          appliedKey_ &&
          appliedKey_->lutQuality == LutQuality::Ultra;
      const bool hadApplied = appliedKey_.has_value();
      if (appliedKey_) ++gradingDestroys_;
      appliedKey_ = p.targetKey;
      ++gradingRebuilds_;
      if (hadApplied && !wasUltra &&
          p.effectiveLutQuality == LutQuality::Ultra)
        ++ultraPromotions_;
      if (p.effectiveLutQuality == in.requestedLutQuality)
        lastInputChangeNanos_.reset();
    }
    if (p.pendingUltraPromotion) ++deferredUltraFrames_;
    if (p.ditheringDirty) {
      appliedDithering_ = in.dithering;
      ++ditheringApplies_;
    }
    if (p.postProcessingDirty) {
      appliedPostEnabled_ = in.postProcessingEnabled;
      ++postToggles_;
    }
    staged_.reset();
    stagedPlan_.reset();
  }

  bool hasAppliedColorGrading() const {
    return appliedKey_.has_value();
  }
  std::optional<ColorGradingBuildKey> appliedKey() const {
    return appliedKey_;
  }
  std::optional<long long> lastInputChangeNanos() const {
    return lastInputChangeNanos_;
  }

  /* ---- D-C716-4: consumer ---- */
  long long gradingRebuilds() const { return gradingRebuilds_; }
  long long gradingDestroys() const { return gradingDestroys_; }
  long long bloomApplies() const { return bloomApplies_; }
  long long dofApplies() const { return dofApplies_; }
  long long ditheringApplies() const {
    return ditheringApplies_;
  }
  long long postToggles() const { return postToggles_; }
  long long deferredUltraFrames() const {
    return deferredUltraFrames_;
  }
  long long ultraPromotions() const { return ultraPromotions_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " rebuilds=" + std::to_string(gradingRebuilds_) +
           " bloom=" + std::to_string(bloomApplies_) +
           " dof=" + std::to_string(dofApplies_) +
           " deferred=" +
           std::to_string(deferredUltraFrames_) +
           " promotions=" + std::to_string(ultraPromotions_);
  }
  /* Renderer teardown: drop the applied key and
   * settle clock with the ColorGrading handle
   * (Android destroy path), reset every pass. */
  void teardown() {
    appliedKey_.reset();
    lastInputChangeNanos_.reset();
    appliedBloomKey_.reset();
    appliedDithering_.reset();
    appliedPostEnabled_.reset();
    staged_.reset();
    stagedPlan_.reset();
    dofInitialized_ = false;
    appliedDofEnabled_ = false;
    appliedDofFocusMeters_ = 0.0f;
    gradingRebuilds_ = gradingDestroys_ = 0;
    bloomApplies_ = dofApplies_ = 0;
    ditheringApplies_ = postToggles_ = 0;
    deferredUltraFrames_ = ultraPromotions_ = 0;
    tornDown_ = true;
  }

 private:
  std::optional<ColorGradingBuildKey> appliedKey_;
  std::optional<long long> lastInputChangeNanos_;
  std::optional<long long> appliedBloomKey_;
  std::optional<Dithering> appliedDithering_;
  std::optional<bool> appliedPostEnabled_;
  std::optional<FrameInputs> staged_;
  std::optional<ApplyPlan> stagedPlan_;
  bool dofInitialized_ = false;
  bool appliedDofEnabled_ = false;
  float appliedDofFocusMeters_ = 0.0f;
  bool tornDown_ = false;
  long long gradingRebuilds_ = 0, gradingDestroys_ = 0;
  long long bloomApplies_ = 0, dofApplies_ = 0;
  long long ditheringApplies_ = 0, postToggles_ = 0;
  long long deferredUltraFrames_ = 0, ultraPromotions_ = 0;
};

inline bool postProcessDirtyKeyOk716() {
  GradeInputs dofOnly;
  dofOnly.dofEnabled = true;
  dofOnly.dofFocusDistanceMeters = 12.0f;
  dofOnly.dofApertureFStop = 1.8f;
  if (!gradeActive(dofOnly) || colorGradingActive(dofOnly))
    return false;
  const auto neutralKey = buildColorGradingKey(
      GradeInputs{}, LutQuality::High, true);
  const auto dofKey =
      buildColorGradingKey(dofOnly, LutQuality::High, true);
  if (neutralKey != dofKey) return false;
  Tracker t;
  FrameInputs in;
  in.grade.exposureEv = 0.5f;
  in.requestedLutQuality = LutQuality::Ultra;
  in.wideColorGamutEnabled = true;
  in.nowNanos = 1000000000LL;
  ApplyPlan p = t.plan(in);
  if (!p.gradingDirty ||
      p.effectiveLutQuality != LutQuality::Ultra)
    return false;
  t.commit();
  /* Rapid drag tick: capped at HIGH. */
  in.grade.exposureEv = 0.6f;
  in.nowNanos += 50000000LL;
  p = t.plan(in);
  if (!p.pendingUltraPromotion ||
      p.effectiveLutQuality != LutQuality::High)
    return false;
  t.commit();
  /* Bloom-only edit: no grading rebuild. */
  in.bloomKey = 7;
  in.nowNanos += 50000000LL;
  p = t.plan(in);
  if (p.gradingDirty || !p.bloomDirty) return false;
  t.commit();
  /* Settle window elapsed: promote to ULTRA. */
  in.nowNanos += kUltraSettleWindowNanos;
  p = t.plan(in);
  if (p.effectiveLutQuality != LutQuality::Ultra ||
      !p.gradingDirty)
    return false;
  t.commit();
  return t.gradingRebuilds() == 3 &&
         t.deferredUltraFrames() == 2 &&
         !t.lastInputChangeNanos().has_value();
}

}  // namespace linkpoint::postdirty
