/* IkConstraintArbitrationPolicy.h — mirror cycle 672.
 * Origin: Linkpoint-Android 228613a3..b18f4cb5,
 * PR #1105 commit 5172327e "Arbitrate IK
 * constraints by per-joint priority and track
 * ease weight" (AnimConstraints.kt +260/-19,
 * AnimationPlayer.kt +96/-10, AvatarRig.kt
 * +86/-4). Audit gap was real: the Linux
 * LpAnimConstraintApplication carried only the
 * constraint + sample time — no owning
 * priority, no sequence id, no track ease
 * weight, no leftover-weight arbitration
 * against keyframe ownership or previously
 * applied constraints, and no stable
 * descending solve order, so two animations
 * constraining one joint would both pull at
 * full ease weight.
 * Linux parameters: desktop keyboard/mouse
 * shell, Qt 6 + Vulkan renderer over the base
 * linuxX64/linuxArm64 C ABI. Arbitration is a
 * pure per-frame policy the renderer consumer
 * runs before the existing constraint solver:
 * applications arrive with the animation's
 * basePriority, its live sequence id, and its
 * current track weight (ease in/out included),
 * are solved highest (priority, sequenceId)
 * first, and each is scaled to the leftover
 * joint weight. A diagnostics status line
 * names contention for the avatar panel; no
 * user setting is invented — priorities come
 * from the .anim data, never from a slider.
 * Qt6/moc compile and the base .so solver
 * feed are U-66 pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace linkpoint::ikconstraintarbitration {

inline constexpr int kCycle = 672;
inline constexpr int kDecisions = 4;
/* AnimConstraints skip threshold: an ease (or
 * leftover) weight at or below this does not
 * move the pose (LP_ANIM_CONSTRAINT_MIN_WEIGHT
 * in the C ABI header is the same 1e-4). */
inline constexpr float kMinWeight = 0.0001f;
inline constexpr int kDefaultPriority = 0;
inline constexpr int kDefaultSequenceId = 0;
inline constexpr int kDefaultTrackWeightPermille = 1000;
/* Chain length is capped at 3 by the decoder
 * (LP_ANIM_CONSTRAINT_MAX_CHAIN_LENGTH), so a
 * chain names at most source + 3 joints. */
inline constexpr int kMaxChainJoints = 4;
inline constexpr const char* kDiagnosticsObjectName =
    "ik_constraint_arbitration_status";
inline constexpr const char* kStatusTextKey =
    "avatar.ik_arbitration.status";

/* D-C672-1 application metadata + solve order.
 * Every live constraint carries its owning
 * animation's basePriority, the track's live
 * sequence id, and the track's current ease
 * weight (1 at full strength, decaying through
 * ease-out after the track stops). Defaults
 * match Android's ConstraintApplication
 * (priority 0, sequenceId 0, trackWeight 1).
 * Solve order is descending (priority,
 * sequenceId), STABLE: equal keys keep arrival
 * order, so arbitration never depends on sort
 * internals. A non-finite track weight is
 * refused to 0 — a NaN ease must suppress the
 * constraint, never poison the pose (Android
 * guards isFinite the same way). */
inline float sanitizeWeight(float weight) {
  if (!std::isfinite(weight)) return 0.0f;
  return std::clamp(weight, 0.0f, 1.0f);
}
inline int weightPermille(float weight) {
  return static_cast<int>(
      std::lround(sanitizeWeight(weight) * 1000.0f));
}

struct ApplicationMeta {
  int priority = kDefaultPriority;
  int sequenceId = kDefaultSequenceId;
  float trackWeight = 1.0f;
};

inline float effectiveTrackWeight(
    const ApplicationMeta& meta) {
  return sanitizeWeight(meta.trackWeight);
}

/* Indices into `applications` in solve order:
 * descending (priority, sequenceId), stable. */
inline std::vector<int> stableSolveOrder(
    const std::vector<ApplicationMeta>& applications) {
  std::vector<int> order(applications.size());
  for (std::size_t i = 0; i < order.size(); ++i) {
    order[i] = static_cast<int>(i);
  }
  std::stable_sort(order.begin(), order.end(),
      [&applications](int a, int b) {
        const auto& lhs = applications[a];
        const auto& rhs = applications[b];
        if (lhs.priority != rhs.priority) {
          return lhs.priority > rhs.priority;
        }
        return lhs.sequenceId > rhs.sequenceId;
      });
  return order;
}

/* D-C672-2 leftover joint weight. A joint's
 * keyframe claim counts only when its priority
 * is STRICTLY higher than the constraint's; a
 * prior constraint claim counts when its
 * (priority, sequenceId) is strictly higher.
 * Equal priority never blocks: same-priority
 * animations share the joint. When the
 * keyframe and constraint claims sit at the
 * same priority they are the same animation's
 * claim seen twice, so the larger counts, not
 * the sum; otherwise claims add, clamped to
 * the whole joint. */
struct JointClaim {
  int priority = std::numeric_limits<int>::min();
  int sequenceId = std::numeric_limits<int>::min();
  float weight = 0.0f;
};

inline float availableJointWeight(
    int priority, int sequenceId,
    const JointClaim& keyframe,
    const JointClaim& constraint) {
  const float kfWeight = sanitizeWeight(keyframe.weight);
  const float kfClaimed =
      (kfWeight > 0.0f && keyframe.priority > priority)
          ? kfWeight : 0.0f;
  const float cWeight = sanitizeWeight(constraint.weight);
  const bool cHigher =
      constraint.priority > priority ||
      (constraint.priority == priority &&
       constraint.sequenceId > sequenceId);
  const float cClaimed =
      (cWeight > 0.0f && cHigher) ? cWeight : 0.0f;
  float claimed;
  if (kfClaimed > 0.0f && cClaimed > 0.0f &&
      keyframe.priority == constraint.priority) {
    claimed = std::max(kfClaimed, cClaimed);
  } else {
    claimed = std::clamp(kfClaimed + cClaimed, 0.0f, 1.0f);
  }
  return std::clamp(1.0f - claimed, 0.0f, 1.0f);
}

/* D-C672-3 claim recording. A constraint that
 * applied records its weight on every chain
 * joint: a higher priority replaces the claim,
 * the same (priority, sequenceId) keeps the
 * larger weight (one animation, several
 * constraints, one claim), anything else adds
 * clamped. Keyframe ownership is the highest
 * contributing priority per joint: higher
 * replaces, equal keeps the larger, lower is
 * ignored, and a claim at or below the skip
 * threshold records nothing. Non-finite
 * weights record nothing. */
inline void recordConstraintClaim(
    JointClaim& claim, int priority, int sequenceId,
    float weight) {
  const float clamped = sanitizeWeight(weight);
  if (clamped <= 0.0f) return;
  const float current = sanitizeWeight(claim.weight);
  if (current <= 0.0f || priority > claim.priority) {
    claim.priority = priority;
    claim.sequenceId = sequenceId;
    claim.weight = clamped;
  } else if (priority == claim.priority &&
             sequenceId == claim.sequenceId) {
    claim.weight = std::max(current, clamped);
  } else {
    claim.weight = std::clamp(current + clamped, 0.0f, 1.0f);
  }
}

inline void recordKeyframeOwnership(
    JointClaim& claim, int priority, float weight) {
  const float clamped = sanitizeWeight(weight);
  if (clamped <= kMinWeight) return;
  const float current = sanitizeWeight(claim.weight);
  if (current <= 0.0f || priority > claim.priority) {
    claim.priority = priority;
    claim.sequenceId = std::numeric_limits<int>::min();
    claim.weight = clamped;
  } else if (priority == claim.priority &&
             clamped > current) {
    claim.weight = clamped;
  }
}

/* The weight a constraint actually solves at:
 * its ease weight scaled by the track ease
 * weight, capped by the smallest leftover
 * weight across the whole chain — a chain
 * moves as one, so its most-claimed joint
 * governs. */
inline float effectiveConstraintWeight(
    float easeWeight, float trackWeight,
    float minAvailableWeight) {
  const float eased = sanitizeWeight(easeWeight) *
                      sanitizeWeight(trackWeight);
  return std::min(eased, sanitizeWeight(minAvailableWeight));
}

enum class Verdict {
  Applied,
  /* Ease x track weight at/below the skip
   * threshold: fading out or zero-weight. */
  SuppressedZeroWeight,
  /* Higher-priority work already claims the
   * chain; no leftover weight to solve at. */
  SuppressedByPriority,
  /* Empty/oversize chain, joint out of range,
   * or a joint named twice in one chain. */
  InvalidChain,
};

struct ChainRequest {
  ApplicationMeta meta;
  float easeWeight = 0.0f;
  /* Joint indices, source first, then the
   * chain joints (1..kMaxChainJoints). */
  std::vector<int> chainJoints;
};

struct ArbitrationResult {
  Verdict verdict = Verdict::InvalidChain;
  float weight = 0.0f;
  int weightPermille = 0;
  int minAvailablePermille = 0;
};

/* D-C672-4 frame consumer. One arbitrator per
 * avatar pose evaluation: beginFrame sizes it
 * to the rig and clears last frame's claims,
 * the animation player records keyframe
 * ownership as it blends, then arbitrate()
 * solves the frame's constraint applications
 * in stable descending order and records each
 * applied claim before the next application is
 * weighed. Results come back aligned with the
 * caller's input order. Teardown clears all
 * state; nothing carries across frames or
 * avatars. The diagnostics projection is a
 * plain status line for the desktop avatar
 * panel (keyboard-focusable, no colour-only
 * meaning); contention is named, never hidden. */
class FrameArbitrator {
 public:
  void beginFrame(int jointCount) {
    jointCount_ = jointCount > 0 ? jointCount : 0;
    keyframe_.assign(jointCount_, JointClaim{});
    constraint_.assign(jointCount_, JointClaim{});
    applied_ = 0;
    suppressedZero_ = 0;
    suppressedPriority_ = 0;
    invalid_ = 0;
  }

  void teardown() { beginFrame(0); }
  int jointCount() const { return jointCount_; }
  int appliedCount() const { return applied_; }
  int suppressedZeroCount() const { return suppressedZero_; }
  int suppressedPriorityCount() const {
    return suppressedPriority_;
  }
  int invalidCount() const { return invalid_; }

  bool recordOwnership(int joint, int priority,
                       float weight) {
    if (joint < 0 || joint >= jointCount_) return false;
    recordKeyframeOwnership(keyframe_[joint], priority,
                            weight);
    return true;
  }

  float availableAt(int joint, int priority,
                    int sequenceId) const {
    if (joint < 0 || joint >= jointCount_) return 0.0f;
    return availableJointWeight(priority, sequenceId,
                                keyframe_[joint],
                                constraint_[joint]);
  }

  JointClaim constraintClaimAt(int joint) const {
    if (joint < 0 || joint >= jointCount_) return JointClaim{};
    return constraint_[joint];
  }

  std::vector<ArbitrationResult> arbitrate(
      const std::vector<ChainRequest>& requests) {
    std::vector<ArbitrationResult> results(requests.size());
    std::vector<ApplicationMeta> metas;
    metas.reserve(requests.size());
    for (const auto& request : requests) {
      metas.push_back(request.meta);
    }
    for (int index : stableSolveOrder(metas)) {
      results[index] = arbitrateOne(requests[index]);
    }
    return results;
  }

  enum class Contention {
    Quiet,           /* everything applied */
    Contended,       /* some suppressed by priority */
    FullySuppressed, /* nothing applied, priority ate all */
  };

  Contention contention() const {
    if (suppressedPriority_ == 0) return Contention::Quiet;
    return applied_ == 0 ? Contention::FullySuppressed
                         : Contention::Contended;
  }

  std::string statusLine() const {
    return std::string(kStatusTextKey) + ": applied=" +
           std::to_string(applied_) + " suppressed=" +
           std::to_string(suppressedPriority_) + " fading=" +
           std::to_string(suppressedZero_) + " invalid=" +
           std::to_string(invalid_);
  }

 private:
  ArbitrationResult arbitrateOne(const ChainRequest& request) {
    ArbitrationResult result;
    const auto& chain = request.chainJoints;
    bool valid = !chain.empty() &&
        static_cast<int>(chain.size()) <= kMaxChainJoints;
    for (std::size_t i = 0; valid && i < chain.size(); ++i) {
      if (chain[i] < 0 || chain[i] >= jointCount_) {
        valid = false;
      }
      for (std::size_t j = i + 1; valid && j < chain.size();
           ++j) {
        if (chain[i] == chain[j]) valid = false;
      }
    }
    if (!valid) {
      result.verdict = Verdict::InvalidChain;
      ++invalid_;
      return result;
    }
    float minAvailable = 1.0f;
    for (int joint : chain) {
      minAvailable = std::min(minAvailable,
          availableAt(joint, request.meta.priority,
                      request.meta.sequenceId));
    }
    result.minAvailablePermille = weightPermille(minAvailable);
    const float eased = sanitizeWeight(request.easeWeight) *
        effectiveTrackWeight(request.meta);
    if (eased <= kMinWeight) {
      result.verdict = Verdict::SuppressedZeroWeight;
      ++suppressedZero_;
      return result;
    }
    if (minAvailable <= kMinWeight) {
      result.verdict = Verdict::SuppressedByPriority;
      ++suppressedPriority_;
      return result;
    }
    result.weight = effectiveConstraintWeight(
        request.easeWeight, request.meta.trackWeight,
        minAvailable);
    result.weightPermille = weightPermille(result.weight);
    result.verdict = Verdict::Applied;
    ++applied_;
    for (int joint : chain) {
      recordConstraintClaim(constraint_[joint],
                            request.meta.priority,
                            request.meta.sequenceId,
                            result.weight);
    }
    return result;
  }

  int jointCount_ = 0;
  std::vector<JointClaim> keyframe_;
  std::vector<JointClaim> constraint_;
  int applied_ = 0;
  int suppressedZero_ = 0;
  int suppressedPriority_ = 0;
  int invalid_ = 0;
};

inline bool ikConstraintArbitrationOk672() {
  FrameArbitrator frame;
  frame.beginFrame(4);
  /* Higher-priority keyframes claim joint 1. */
  frame.recordOwnership(1, 5, 0.75f);
  ChainRequest low;
  low.meta = ApplicationMeta{2, 7, 1.0f};
  low.easeWeight = 1.0f;
  low.chainJoints = {0, 1};
  ChainRequest high;
  high.meta = ApplicationMeta{5, 3, 0.5f};
  high.easeWeight = 1.0f;
  high.chainJoints = {0, 1};
  const auto results = frame.arbitrate({low, high});
  /* High solves first at ease x track = 0.5
   * (equal-priority keyframes do not block);
   * low then sees max(0.75 kf, ...) leftover
   * 0.25 on joint 1. */
  return results[1].verdict == Verdict::Applied &&
         results[1].weightPermille == 500 &&
         results[0].verdict == Verdict::Applied &&
         results[0].weightPermille == 250 &&
         frame.appliedCount() == 2 &&
         frame.contention() ==
             FrameArbitrator::Contention::Quiet;
}

}  // namespace linkpoint::ikconstraintarbitration
