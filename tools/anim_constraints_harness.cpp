/*
 * anim_constraints_harness — non-Qt check of the linkpoint-base C ABI
 * .anim joint-constraints contract (mirror cycle 175; Android remote
 * main e62cc9fb, parent d8dc1da7; AnimConstraints.kt +332, 12 tests in
 * AnimConstraintsTest.kt +324, AvatarRig.kt +61/-25, AnimationPlayer.kt
 * +9, AvatarRenderer.kt +3/-1).
 *
 * SPDX-License-Identifier: MIT
 *
 * The solver lives in the Android trunk core, NOT in linkpoint-base —
 * there is no AvatarRig/computePose surface in base-seed and the base
 * has NO exported C ABI yet (no @CName exports, no .so) — so this
 * harness checks what a C ABI can pin without the solver: the pure
 * helpers (ease-window weight incl. the easeOutStop == 0 viewer
 * quirk, clampRescale, shortest-arc), the skip predicate, the
 * constraints-only-pose-is-non-null rule, and the 86-byte decoder
 * record. Every solver call fails honestly LP_NOT_LINKED against
 * the stub — never faked. The live legs (V-AC-5..V-AC-8, V-AC-12 in
 * docs/ANIM-CONSTRAINTS-PARAMETERS.md) wait on the .so link.
 *
 * Vectors are the Android test values, hand-computed from
 * llkeyframemotion.cpp, not from the implementation: ease windows
 * (0.5 at 1.5 s, 1 at 5 s, 0.5 at 8.5 s, 0 at 9.5 s), the quirk
 * (weight 0 at t=0.5, 1 at t=0 when easeOutStop == 0), the
 * quarter-turn shortest arc (z = w = 0.70710677), the 3-joint
 * chain R(0,0,0)-A(1,0,0)-B(2,0,0), the chainLength-0 exact
 * delta (1,0,0) and its parent-space conversion under a +90 deg
 * Z-rotated root, the unreachable target (0,10,0) vs a 3 m chain,
 * and the decoder record (chain 2, PLANE, L_HAND -> R_HAND).
 *
 * Traps this harness pins (do not "fix" them): easeOutStop == 0
 * deactivates the constraint for any time > 0 while the weight
 * formula itself treats 0 as "no ease-out" (weight 1 at time 0);
 * chain length is NOT inclusive of the source bone (R_HAND chain
 * 2 = elbow + shoulder); chain > 3 is skipped (4 crashes the
 * viewer, > 4 will not play); GROUND constraints are skipped —
 * there is no ground in avatar-root space; the end joint keeps
 * its pre-solve world orientation; a chainLength == 0 constraint
 * moves the source joint itself here (the viewer moves the END
 * joint and only with POS usage — the two agree on the source
 * point's world delta); the stateless first cut applies the
 * reachability weight immediately (1 / 0) and starts each frame
 * from the keyframed pose (no mWeight smoothing, no mPositions);
 * targetDir is parsed but unused, exactly as in the viewer.
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles, and a live counter cannot drift from the checks
 * actually run.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

static int quat_eq(const LpQuat* a, float x, float y, float z, float w,
                   float eps) {
    return feq(a->x, x, eps) && feq(a->y, y, eps) && feq(a->z, z, eps) &&
           feq(a->w, w, eps);
}

/* Rotate v by unit quaternion q (q * v * q^-1), float math. */
static LpVec3 quat_rotate(const LpQuat* q, const LpVec3* v) {
    float qx = q->x, qy = q->y, qz = q->z, qw = q->w;
    float tx = 2.0f * (qy * v->z - qz * v->y);
    float ty = 2.0f * (qz * v->x - qx * v->z);
    float tz = 2.0f * (qx * v->y - qy * v->x);
    LpVec3 out;
    out.x = v->x + qw * tx + (qy * tz - qz * ty);
    out.y = v->y + qw * ty + (qz * tx - qx * tz);
    out.z = v->z + qw * tz + (qx * ty - qy * tx);
    return out;
}

/* One joint of the synthetic 3-joint chain (test fk: identity
 * rotations, parent-before-child, no normalisation). */
static void chain_fk(const LpVec3* offsets, const LpQuat* rotations,
                     LpVec3* world_pos, LpQuat* world_rot) {
    for (int i = 0; i < 3; i++) {
        world_rot[i] = rotations[i];
        if (i == 0) {
            world_pos[i] = offsets[i];
        } else {
            LpVec3 rotated = quat_rotate(&world_rot[i - 1], &offsets[i]);
            world_pos[i].x = world_pos[i - 1].x + rotated.x;
            world_pos[i].y = world_pos[i - 1].y + rotated.y;
            world_pos[i].z = world_pos[i - 1].z + rotated.z;
        }
    }
}

static LpAnimConstraint make_constraint(
    int32_t chain_length, int32_t type, const char* source,
    const char* target, float ease_in_start, float ease_in_stop,
    float ease_out_start, float ease_out_stop) {
    LpAnimConstraint c{};
    c.chain_length = chain_length;
    c.constraint_type = type;
    std::strncpy(c.source_volume, source, sizeof(c.source_volume) - 1);
    c.source_offset.x = 0.0f;
    c.source_offset.y = 0.0f;
    c.source_offset.z = 0.0f;
    std::strncpy(c.target_volume, target, sizeof(c.target_volume) - 1);
    c.target_offset.x = 0.0f;
    c.target_offset.y = 0.0f;
    c.target_offset.z = 0.0f;
    c.target_dir.x = 0.0f;
    c.target_dir.y = 0.0f;
    c.target_dir.z = 0.0f;
    c.ease_in_start = ease_in_start;
    c.ease_in_stop = ease_in_stop;
    c.ease_out_start = ease_out_start;
    c.ease_out_stop = ease_out_stop;
    return c;
}

static void put_le_float(unsigned char* p, float v) {
    std::memcpy(p, &v, 4);
}

static void put_fixed_string(unsigned char* p, const char* s) {
    std::memset(p, 0, 16);
    std::strncpy(reinterpret_cast<char*>(p), s, 15);
}

int main() {
    std::printf(".anim joint constraints, Phase 1 (Android e62cc9fb)\n");

    /* V-AC-1 — ease-window weight (AnimConstraintsTest
     * constraintWeightFollowsEaseWindows): easeIn 1..2, easeOut
     * 8..9. */
    LpAnimConstraint w = make_constraint(1, LP_ANIM_CONSTRAINT_TYPE_POINT,
                                         "B", "R", 1.0f, 2.0f, 8.0f, 9.0f);
    check("V-AC-1a weight 0 before easeInStart (t=0.5)",
          feq(lp_anim_constraint_weight(&w, 0.5f), 0.0f, 1e-6f));
    check("V-AC-1b weight 0.5 mid ease-in (t=1.5)",
          feq(lp_anim_constraint_weight(&w, 1.5f), 0.5f, 1e-6f));
    check("V-AC-1c weight 1 inside the window (t=5)",
          feq(lp_anim_constraint_weight(&w, 5.0f), 1.0f, 1e-6f));
    check("V-AC-1d weight 0.5 mid ease-out (t=8.5)",
          feq(lp_anim_constraint_weight(&w, 8.5f), 0.5f, 1e-6f));
    check("V-AC-1e weight 0 after easeOutStop (t=9.5)",
          feq(lp_anim_constraint_weight(&w, 9.5f), 0.0f, 1e-6f));
    check("V-AC-1f weight with NULL constraint is NaN",
          std::isnan(lp_anim_constraint_weight(nullptr, 5.0f)));

    /* V-AC-2 — the easeOutStop == 0 viewer quirk
     * (constraintWeightEaseOutStopZeroMatchesViewerQuirk):
     * all four ease times 0. */
    LpAnimConstraint q = make_constraint(1, LP_ANIM_CONSTRAINT_TYPE_POINT,
                                         "B", "R", 0.0f, 0.0f, 0.0f, 0.0f);
    check("V-AC-2a quirk: weight 0 at t=0.5 (early return wins)",
          feq(lp_anim_constraint_weight(&q, 0.5f), 0.0f, 1e-6f));
    check("V-AC-2b quirk: weight 1 at t=0 (formula treats 0 as no ease-out)",
          feq(lp_anim_constraint_weight(&q, 0.0f), 1.0f, 1e-6f));

    /* V-AC-3 — clampRescale, incl. the degenerate zero-span guard. */
    check("V-AC-3a clampRescale mid-window maps 0.5",
          feq(lp_anim_constraint_clamp_rescale(1.5f, 1.0f, 2.0f, 0.0f, 1.0f),
              0.5f, 1e-6f));
    check("V-AC-3b clampRescale clamps below the window to outMin",
          feq(lp_anim_constraint_clamp_rescale(0.0f, 1.0f, 2.0f, 0.0f, 1.0f),
              0.0f, 1e-6f));
    check("V-AC-3c clampRescale clamps above the window to outMax",
          feq(lp_anim_constraint_clamp_rescale(3.0f, 1.0f, 2.0f, 0.0f, 1.0f),
              1.0f, 1e-6f));
    check("V-AC-3d degenerate span: value >= inMin maps to outMax",
          feq(lp_anim_constraint_clamp_rescale(1.0f, 1.0f, 1.0f, 0.0f, 1.0f),
              1.0f, 1e-6f));
    check("V-AC-3e degenerate span: value < inMin maps to outMin",
          feq(lp_anim_constraint_clamp_rescale(0.5f, 1.0f, 1.0f, 0.0f, 1.0f),
              0.0f, 1e-6f));

    /* V-AC-4 — shortest arc (shortestArcQuarterTurnAboutZ +
     * shortestArcParallelAndOpposite). */
    LpQuat arc{};
    LpVec3 from{1.0f, 0.0f, 0.0f};
    LpVec3 to{0.0f, 1.0f, 0.0f};
    int arc_rc = lp_anim_constraint_shortest_arc(&from, &to, &arc);
    check("V-AC-4a quarter turn about Z: z = w = 0.70710677",
          arc_rc == 1 && feq(arc.z, 0.70710677f, 1e-5f) &&
              feq(arc.w, 0.70710677f, 1e-5f));
    LpVec3 mapped = quat_rotate(&arc, &from);
    check("V-AC-4b quarter turn maps (1,0,0) onto (0,1,0)",
          feq(mapped.x, 0.0f, 1e-5f) && feq(mapped.y, 1.0f, 1e-5f) &&
              feq(mapped.z, 0.0f, 1e-5f));
    LpVec3 parallel{2.0f, 0.0f, 0.0f};
    arc_rc = lp_anim_constraint_shortest_arc(&from, &parallel, &arc);
    check("V-AC-4c parallel vectors give identity",
          arc_rc == 1 && quat_eq(&arc, 0.0f, 0.0f, 0.0f, 1.0f, 1e-6f));
    LpVec3 opposite{-1.0f, 0.0f, 0.0f};
    arc_rc = lp_anim_constraint_shortest_arc(&from, &opposite, &arc);
    mapped = quat_rotate(&arc, &from);
    check("V-AC-4d opposite vectors map (1,0,0) onto (-1,0,0)",
          arc_rc == 1 && feq(mapped.x, -1.0f, 1e-5f) &&
              feq(mapped.y, 0.0f, 1e-5f) && feq(mapped.z, 0.0f, 1e-5f));
    LpVec3 zero{0.0f, 0.0f, 0.0f};
    arc_rc = lp_anim_constraint_shortest_arc(&zero, &to, &arc);
    check("V-AC-4e zero-length input gives identity",
          arc_rc == 1 && quat_eq(&arc, 0.0f, 0.0f, 0.0f, 1.0f, 1e-6f));
    check("V-AC-4f shortest arc with NULL out is invalid (-1)",
          lp_anim_constraint_shortest_arc(&from, &to, nullptr) == -1);

    /* V-AC-5 — the skip predicate (invalidConstraintsAreSkipped,
     * the parts decidable without a rig): unknown type, chain
     * 4, GROUND target, zero weight. Unknown source/target
     * volumes are the solver's skip (live leg L-AC-2). */
    LpAnimConstraint bad_type = make_constraint(
        1, 2, "B", "R", 0.0f, 1.0f, 9.0f, 10.0f);
    check("V-AC-5a unknown constraint type (2) does not apply",
          lp_anim_constraint_applies(&bad_type, 5.0f) == 0);
    LpAnimConstraint bad_chain = make_constraint(
        4, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "R", 0.0f, 1.0f, 9.0f,
        10.0f);
    check("V-AC-5b chain length 4 does not apply",
          lp_anim_constraint_applies(&bad_chain, 5.0f) == 0);
    LpAnimConstraint ground = make_constraint(
        1, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "GROUND", 0.0f, 1.0f, 9.0f,
        10.0f);
    check("V-AC-5c GROUND target does not apply",
          lp_anim_constraint_applies(&ground, 5.0f) == 0);
    LpAnimConstraint zero_weight = make_constraint(
        1, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "R", 6.0f, 7.0f, 9.0f,
        10.0f);
    check("V-AC-5d zero weight at t=5 (easeInStart 6) does not apply",
          lp_anim_constraint_applies(&zero_weight, 5.0f) == 0);
    LpAnimConstraint good = make_constraint(
        1, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "R", 0.0f, 1.0f, 9.0f,
        10.0f);
    check("V-AC-5e valid POINT chain-1 constraint applies at t=5",
          lp_anim_constraint_applies(&good, 5.0f) == 1);
    check("V-AC-5f applies with NULL constraint is invalid (-1)",
          lp_anim_constraint_applies(nullptr, 5.0f) == -1);

    /* V-AC-6 — the AvatarRenderer rule: a constraints-only pose
     * is non-null (playerCollectsLiveConstraintsWithSampleTime
     * carries the constraint; the renderer must not drop it). */
    check("V-AC-6a constraints-only pose is non-null",
          lp_anim_pose_is_nonnull(1, 1, 0) == 1);
    check("V-AC-6b empty pose (no rotations/positions/constraints) is null",
          lp_anim_pose_is_nonnull(1, 1, 1) == 0);
    check("V-AC-6c rotations-only pose is non-null",
          lp_anim_pose_is_nonnull(0, 1, 1) == 1);

    /* V-AC-7 — the 86-byte decoder record
     * (decoderReadsOneConstraintRecord): chain 2, PLANE,
     * L_HAND -> R_HAND, offsets (0.01, 0.05, 0) /
     * (0.01, -0.05, 0), target dir (0, 0, 1), ease 0/1/9/10. */
    unsigned char record[LP_ANIM_CONSTRAINT_RECORD_BYTES];
    std::memset(record, 0, sizeof(record));
    record[0] = 2;
    record[1] = 1;
    put_fixed_string(record + 2, "L_HAND");
    put_le_float(record + 18, 0.01f);
    put_le_float(record + 22, 0.05f);
    put_le_float(record + 26, 0.0f);
    put_fixed_string(record + 30, "R_HAND");
    put_le_float(record + 46, 0.01f);
    put_le_float(record + 50, -0.05f);
    put_le_float(record + 54, 0.0f);
    put_le_float(record + 58, 0.0f);
    put_le_float(record + 62, 0.0f);
    put_le_float(record + 66, 1.0f);
    put_le_float(record + 70, 0.0f);
    put_le_float(record + 74, 1.0f);
    put_le_float(record + 78, 9.0f);
    put_le_float(record + 82, 10.0f);
    LpAnimConstraint decoded{};
    int dec_rc = lp_anim_constraint_decode_record(record, &decoded);
    check("V-AC-7a decoder record decodes (rc 1)",
          dec_rc == 1);
    check("V-AC-7b decoded chain length is 2",
          decoded.chain_length == 2);
    check("V-AC-7c decoded type is PLANE",
          decoded.constraint_type == LP_ANIM_CONSTRAINT_TYPE_PLANE);
    check("V-AC-7d decoded source volume is L_HAND",
          std::strcmp(decoded.source_volume, "L_HAND") == 0);
    check("V-AC-7e decoded target volume is R_HAND",
          std::strcmp(decoded.target_volume, "R_HAND") == 0);
    check("V-AC-7f decoded source offset is (0.01, 0.05, 0)",
          feq(decoded.source_offset.x, 0.01f, 1e-6f) &&
              feq(decoded.source_offset.y, 0.05f, 1e-6f) &&
              feq(decoded.source_offset.z, 0.0f, 1e-6f));
    check("V-AC-7g decoded target offset y is -0.05",
          feq(decoded.target_offset.y, -0.05f, 1e-6f));
    check("V-AC-7h decoded target dir is (0, 0, 1)",
          feq(decoded.target_dir.x, 0.0f, 1e-6f) &&
              feq(decoded.target_dir.y, 0.0f, 1e-6f) &&
              feq(decoded.target_dir.z, 1.0f, 1e-6f));
    check("V-AC-7i decoded ease windows are 0 / 1 / 9 / 10",
          feq(decoded.ease_in_start, 0.0f, 1e-6f) &&
              feq(decoded.ease_in_stop, 1.0f, 1e-6f) &&
              feq(decoded.ease_out_start, 9.0f, 1e-6f) &&
              feq(decoded.ease_out_stop, 10.0f, 1e-6f));
    check("V-AC-7j decode with NULL record is invalid (-1)",
          lp_anim_constraint_decode_record(nullptr, &decoded) == -1);
    check("V-AC-7k decode with NULL out is invalid (-1)",
          lp_anim_constraint_decode_record(record, nullptr) == -1);
    unsigned char bad_record[LP_ANIM_CONSTRAINT_RECORD_BYTES];
    std::memcpy(bad_record, record, sizeof(record));
    bad_record[0] = 4;
    check("V-AC-7l record with chain 4 decodes but is not applied (rc 0)",
          lp_anim_constraint_decode_record(bad_record, &decoded) == 0);

    /* V-AC-8 — the solver entry points fail honestly: the base
     * has NO exported C ABI yet, so the chain solve
     * (chainConstraintRotatesRootAndPreservesEndOrientation),
     * the chainLength-0 positional moves
     * (chainLengthZeroMovesSourceJointByExactDelta +
     * chainLengthZeroDeltaIsConvertedToParentSpace), the
     * unreachable target (unreachableTargetAppliesNothing) and
     * the end-to-end rig leg
     * (computePoseMovesConstrainedHandTowardTarget) are live
     * legs L-AC-1..L-AC-4, not stub results. The harness pins
     * the honest failure and the argument validation. */
    const char* names[3] = {"R", "A", "B"};
    const char* parents[3] = {nullptr, "R", "A"};
    LpVec3 offsets[3] = {{0.0f, 0.0f, 0.0f},
                         {1.0f, 0.0f, 0.0f},
                         {1.0f, 0.0f, 0.0f}};
    LpQuat identity_rot[3] = {{0.0f, 0.0f, 0.0f, 1.0f},
                              {0.0f, 0.0f, 0.0f, 1.0f},
                              {0.0f, 0.0f, 0.0f, 1.0f}};
    LpVec3 world_pos[3];
    LpQuat world_rot[3];
    chain_fk(offsets, identity_rot, world_pos, world_rot);
    check("V-AC-8a chain FK: B sits at (2,0,0)",
          feq(world_pos[2].x, 2.0f, 1e-6f) &&
              feq(world_pos[2].y, 0.0f, 1e-6f));
    LpAnimConstraint chain_c = make_constraint(
        1, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "R", 0.0f, 1.0f, 9.0f,
        10.0f);
    chain_c.target_offset.x = 0.0f;
    chain_c.target_offset.y = 2.0f;
    LpAnimConstraintApplication app{};
    app.constraint = chain_c;
    app.sample_time_sec = 5.0f;
    LpQuat out_rot[3];
    LpVec3 out_pos[3];
    LpStatus rc = lp_anim_constraints_solve(
        names, parents, offsets, identity_rot, world_pos, world_rot, 3,
        &app, 1, out_rot, out_pos);
    check("V-AC-8b chain solve fails honestly base_not_linked (live leg L-AC-1)",
          rc == LP_NOT_LINKED);
    LpAnimConstraint zero_c = make_constraint(
        0, LP_ANIM_CONSTRAINT_TYPE_POINT, "A", "B", 0.0f, 1.0f, 9.0f,
        10.0f);
    app.constraint = zero_c;
    rc = lp_anim_constraints_solve(names, parents, offsets, identity_rot,
                                   world_pos, world_rot, 3, &app, 1,
                                   out_rot, out_pos);
    check("V-AC-8c chainLength-0 solve fails honestly base_not_linked (live legs L-AC-3/L-AC-4)",
          rc == LP_NOT_LINKED);
    LpAnimConstraint far_c = make_constraint(
        1, LP_ANIM_CONSTRAINT_TYPE_POINT, "B", "R", 0.0f, 1.0f, 9.0f,
        10.0f);
    far_c.target_offset.y = 10.0f;
    app.constraint = far_c;
    rc = lp_anim_constraints_solve(names, parents, offsets, identity_rot,
                                   world_pos, world_rot, 3, &app, 1,
                                   out_rot, out_pos);
    check("V-AC-8d unreachable-target solve fails honestly base_not_linked (live leg L-AC-2)",
          rc == LP_NOT_LINKED);
    check("V-AC-8e solve with NULL joint names is invalid",
          lp_anim_constraints_solve(nullptr, parents, offsets, identity_rot,
                                    world_pos, world_rot, 3, &app, 1,
                                    out_rot, out_pos) ==
              LP_INVALID_ARGUMENT);
    check("V-AC-8f solve with NULL applications is invalid",
          lp_anim_constraints_solve(names, parents, offsets, identity_rot,
                                    world_pos, world_rot, 3, nullptr, 1,
                                    out_rot, out_pos) ==
              LP_INVALID_ARGUMENT);
    check("V-AC-8g solve with negative joint count is invalid",
          lp_anim_constraints_solve(names, parents, offsets, identity_rot,
                                    world_pos, world_rot, -1, &app, 1,
                                    out_rot, out_pos) ==
              LP_INVALID_ARGUMENT);

    std::printf("anim_constraints: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
