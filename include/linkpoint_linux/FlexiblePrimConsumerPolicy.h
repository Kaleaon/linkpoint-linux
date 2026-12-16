/* FlexiblePrimConsumerPolicy.h — mirror cycle 666.
 * Origin: Apple 23c27292..4fe41456 (s1382) is
 * formatting-only canonicalisation of the cycle-665
 * flexi policy/tests plus a reachability-allowlist
 * entry naming the still-pending renderer consumer:
 * deform + upload vertices through the scratch pool,
 * gated by the step policy. No new contract landed
 * there; Linux already mirrors the policy (c665).
 * This is that consumer, in Linux desktop parameters:
 * one Filament/Vulkan viewport (GL fallback shares
 * it), render-thread-owned, mouse/keyboard shell
 * unchanged. The base .so scene feed that would call
 * planPrim per prim is U-66 pending — constructed in
 * main, not faked as live; nothing deforms yet.
 * Qt6/moc compile pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "linkpoint_linux/FlexiblePrimStepPolicy.h"

namespace linkpoint::flexibleprimconsumer {

namespace fp = linkpoint::flexibleprimstep;

inline constexpr int kCycle = 666;
inline constexpr int kDecisions = 4;
/* Bytes per vertex in each of positions/normals:
 * 3 float32 components, no padding invented. */
inline constexpr std::size_t kBytesPerVertexStream =
    3 * sizeof(float);

/* D-C666-1 job plan: what the renderer does with one
 * prim this frame, from the c665 gate verdict.
 * Culled/deferred prims keep their last deformed
 * pose (re-uploading rest pose would pop); with no
 * pose yet they show rest. RejectedInvalid always
 * falls back to rest — a pose computed from
 * non-finite inputs is never retained. Empty and
 * overflowing geometry refuse distinctly instead of
 * uploading a zero/garbage buffer. */
enum class Action {
  DeformAndUpload,
  RetainLastPose,
  RestPose,
  RefusedEmpty,
  RefusedCapacity,
  DeferredFrameBudget,
};

struct UploadToken {
  uint64_t generation = 0;
  uint64_t sequence = 0;
  bool valid() const {
    return generation != 0 && sequence != 0;
  }
};

struct JobPlan {
  Action action = Action::RestPose;
  std::size_t vertexCount = 0;
  std::size_t positionBytes = 0;
  std::size_t normalBytes = 0;
  UploadToken token{};
  bool uploads() const {
    return action == Action::DeformAndUpload;
  }
};

inline JobPlan planJob(fp::Verdict verdict,
                       std::size_t vertexCount,
                       bool hasLastPose) {
  JobPlan plan;
  plan.vertexCount = vertexCount;
  switch (verdict) {
    case fp::Verdict::RejectedInvalid:
      plan.action = Action::RestPose;
      return plan;
    case fp::Verdict::CulledDistance:
    case fp::Verdict::CulledFrustum:
    case fp::Verdict::DeferredCadence:
      plan.action = hasLastPose
                        ? Action::RetainLastPose
                        : Action::RestPose;
      return plan;
    case fp::Verdict::Step:
      break;
  }
  if (vertexCount == 0) {
    plan.action = Action::RefusedEmpty;
    return plan;
  }
  if (vertexCount > std::numeric_limits<std::size_t>::
                            max() /
                        kBytesPerVertexStream) {
    plan.action = Action::RefusedCapacity;
    return plan;
  }
  plan.action = Action::DeformAndUpload;
  plan.positionBytes = vertexCount * kBytesPerVertexStream;
  plan.normalBytes = plan.positionBytes;
  return plan;
}

/* D-C666-2 bounds: exact min/max over the deformed
 * positions, written into the scratch pool's fixed
 * 6-float bounds. Empty/null/non-finite input is
 * invalid, never a zero box passed off as real;
 * upload is ready only for a DeformAndUpload plan
 * with valid bounds whose min <= max per axis. */
struct Bounds {
  float minMax[6] = {0, 0, 0, 0, 0, 0};
  bool valid = false;
};

inline Bounds computeBounds(const float* positions,
                            std::size_t vertexCount) {
  Bounds b;
  if (!positions || vertexCount == 0) return b;
  float lo[3] = {positions[0], positions[1], positions[2]};
  float hi[3] = {positions[0], positions[1], positions[2]};
  for (std::size_t i = 0; i < vertexCount; ++i) {
    for (int axis = 0; axis < 3; ++axis) {
      const float v = positions[i * 3 + axis];
      if (!std::isfinite(v)) return Bounds{};
      lo[axis] = std::min(lo[axis], v);
      hi[axis] = std::max(hi[axis], v);
    }
  }
  for (int axis = 0; axis < 3; ++axis) {
    b.minMax[axis] = lo[axis];
    b.minMax[axis + 3] = hi[axis];
  }
  b.valid = true;
  return b;
}

inline bool boundsSane(const Bounds& b) {
  if (!b.valid) return false;
  for (int axis = 0; axis < 3; ++axis) {
    if (!std::isfinite(b.minMax[axis]) ||
        !std::isfinite(b.minMax[axis + 3]) ||
        b.minMax[axis] > b.minMax[axis + 3])
      return false;
  }
  return true;
}

inline bool uploadReady(const JobPlan& plan,
                        const Bounds& b) {
  return plan.uploads() && boundsSane(b);
}

/* D-C666-3 frame step budget: a desktop cap on
 * prims deformed per frame (0 = unlimited, the
 * default until the governor supplies one — no
 * number invented here). Admission is deterministic
 * first-come in scene order; excess DeformAndUpload
 * plans become DeferredFrameBudget with byte counts
 * zeroed, and their ids are remembered (bounded by
 * the cap) so the renderer can prioritise them next
 * frame instead of letting the c665 stagger slot
 * silently add a whole divisor cycle of latency.
 * Non-upload plans never consume budget. */
struct FrameBudget {
  std::size_t maxSteppedPerFrame = 0;
  std::size_t steppedThisFrame = 0;
  std::size_t deferredThisFrame = 0;
  uint64_t totalDeferred = 0;
  std::vector<int64_t> pendingRetry;

  void beginFrame() {
    steppedThisFrame = 0;
    deferredThisFrame = 0;
  }
  bool isPending(int64_t localId) const {
    return std::find(pendingRetry.begin(),
                     pendingRetry.end(),
                     localId) != pendingRetry.end();
  }
  JobPlan admit(int64_t localId, JobPlan plan) {
    if (!plan.uploads()) return plan;
    if (maxSteppedPerFrame != 0 &&
        steppedThisFrame >= maxSteppedPerFrame) {
      plan.action = Action::DeferredFrameBudget;
      plan.positionBytes = 0;
      plan.normalBytes = 0;
      plan.token = UploadToken{};
      ++deferredThisFrame;
      ++totalDeferred;
      if (!isPending(localId) &&
          pendingRetry.size() < maxSteppedPerFrame)
        pendingRetry.push_back(localId);
      return plan;
    }
    ++steppedThisFrame;
    pendingRetry.erase(
        std::remove(pendingRetry.begin(),
                    pendingRetry.end(), localId),
        pendingRetry.end());
    return plan;
  }
};

/* D-C666-4 consumer lifecycle: owns the c665 gate
 * for the single desktop viewport, the frame budget,
 * and upload tokens. Tokens are (generation,
 * sequence); completion is exactly-once and only for
 * the latest issued token of the current generation,
 * so a stale async upload finishing after a region
 * change/teleport/window reset mutates nothing.
 * Reset keeps scratch capacity (grow-only pool) but
 * zeroes its contents, clears pending retries and
 * frame counters, and keeps cumulative totals for
 * the render-stats HUD. */
struct Consumer {
  fp::FrameGate gate;
  FrameBudget budget;
  uint64_t generation = 1;
  uint64_t lastSequence = 0;
  bool lastCompleted = false;

  void beginFrame() {
    gate.advanceFrame();
    budget.beginFrame();
  }

  JobPlan planPrim(int64_t localId, fp::Vec3 center,
                   fp::Vec3 halfExtents, fp::Vec3 scale,
                   const fp::FlexParams& flex,
                   fp::Vec3 camera,
                   std::optional<bool> frustumIntersects,
                   std::size_t vertexCount,
                   bool hasLastPose) {
    const fp::Verdict verdict = gate.evaluatePrim(
        localId, center, halfExtents, scale, flex,
        camera, frustumIntersects);
    JobPlan plan = budget.admit(
        localId, planJob(verdict, vertexCount,
                         hasLastPose));
    if (plan.uploads()) {
      if (!gate.scratch.ensureCapacity(vertexCount)) {
        plan.action = Action::RefusedCapacity;
        plan.positionBytes = 0;
        plan.normalBytes = 0;
        return plan;
      }
      plan.token = UploadToken{generation,
                               ++lastSequence};
      lastCompleted = false;
    }
    return plan;
  }

  bool completeUpload(UploadToken token) {
    if (!token.valid() ||
        token.generation != generation ||
        token.sequence != lastSequence || lastCompleted)
      return false;
    lastCompleted = true;
    return true;
  }

  uint64_t resetForRegionChange() {
    ++generation;
    lastCompleted = false;
    budget.beginFrame();
    budget.pendingRetry.clear();
    gate.frameStepped = gate.frameCulledDistance =
        gate.frameCulledFrustum = gate.frameDeferred =
            gate.frameRejected = 0;
    std::fill(gate.scratch.positions.begin(),
              gate.scratch.positions.end(), 0.0f);
    std::fill(gate.scratch.normals.begin(),
              gate.scratch.normals.end(), 0.0f);
    for (float& v : gate.scratch.boundsMinMax) v = 0.0f;
    return generation;
  }
};

inline bool flexiblePrimConsumerOk666() {
  Consumer c;
  const JobPlan plan = c.planPrim(
      2, {10, 0, 0}, {0.5f, 0.5f, 0.5f}, {1, 1, 1},
      fp::FlexParams{}, {0, 0, 0}, std::nullopt, 24,
      false);
  return kCycle == 666 && kDecisions == 4 &&
         plan.uploads() && plan.positionBytes == 288 &&
         plan.token.valid() &&
         c.completeUpload(plan.token) &&
         !c.completeUpload(plan.token);
}

}  // namespace linkpoint::flexibleprimconsumer
