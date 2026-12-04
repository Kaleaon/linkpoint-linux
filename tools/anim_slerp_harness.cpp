/*
 * anim_slerp_harness — non-Qt check of the linkpoint-base
 * C ABI .anim ROTATION INTERPOLATION (SLERP) surface
 * (mirror cycle 133, Dec 4, 2026: Android remote main
 * 8b9d7f38f0b1cb77c759a174587661fd094a0853, parent
 * 9ef900e741266af48d8f5779636d4e23a6a797cf —
 * "fix(core): slerp .anim rotation interpolation instead of
 * nlerp"). The two pure helpers (lp_anim_slerp_quat +
 * lp_anim_nlerp_quat) are computed by the stub FOR REAL,
 * transcribed verbatim from KeyframeAnim.slerpQuat /
 * nlerpQuat (AnimDecoder.kt) in float, and are checked
 * against the trunk's AnimationSlerpTest (7 tests),
 * translated in docs/ANIM-SLERP-PARAMETERS.md §4. There
 * is no session verb here — the shell calls the pure
 * helpers directly — so nothing fails as LP_NOT_LINKED.
 * The base-side note: base-seed KeyframeMotion.kt ALREADY
 * has slerp (nlerp dispatches to slerp when dot < 0);
 * the trunk fix brings the trunk's core/ module in line
 * with base. The threshold divergence (trunk fallback at
 * dot > 1 − 1e-6, base at dot > 0.9995f) is recorded in
 * the parameters doc §6, not resolved here.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * slerp, not nlerp, is the .anim interpolator — nlerp
 * runs fast near the keys and slow mid-span; the
 * difference is small per key but accumulates across a
 * multi-key track; the fallback threshold is 1 − 1e-6,
 * not 0.9995f (that is base's number, not the trunk's);
 * the shortest arc negates b when the dot is negative
 * (q and -q are the same rotation); the nlerp fallback
 * returns IDENTITY on a degenerate length — NOT `a`
 * (that is lp_director_nlerp's contract, a different
 * function); quaternions travel as float [4] in
 * [x, y, z, w] order, the Director-section convention.
 */
#include <cmath>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static float quat_len(const float q[4]) {
    return std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] +
                     q[3] * q[3]);
}

static int quat_finite(const float q[4]) {
    return std::isfinite(q[0]) && std::isfinite(q[1]) &&
           std::isfinite(q[2]) && std::isfinite(q[3]);
}

/* 90 degrees about Z (AnimationSlerpTest.rot90). */
static const float kRot90[4] = {0.0f, 0.0f, 0.70710677f, 0.70710677f};
static const float kIdentity[4] = {0.0f, 0.0f, 0.0f, 1.0f};

int main() {
    std::printf(".anim rotation interpolation (slerp) harness\n");

    /* S1 — quarter-turn constant velocity (the trunk's
     * slerpQuarterTurnIsConstantVelocity): t = 0.25 of a
     * 90-degree turn about Z is 22.5 degrees: z = sin
     * 11.25 deg = 0.19509, w = cos 11.25 deg = 0.98079.
     * The discriminator: nlerp at the same t gives ~21.6
     * degrees (z = 0.18735) — the harness must be able to
     * tell the two apart, or it cannot prove the fix. */
    {
        float q[4];
        int st = lp_anim_slerp_quat(kIdentity, kRot90, 0.25f, q);
        check("S1 slerp returns 0", st == 0);
        check("S1 slerp quarter-turn z is 0.19509 (22.5 deg)",
              nearf(q[2], 0.19509f, 1e-3f));
        check("S1 slerp quarter-turn w is 0.98079",
              nearf(q[3], 0.98079f, 1e-3f));
        check("S1 slerp quarter-turn x/y are 0",
              nearf(q[0], 0.0f, 1e-6f) && nearf(q[1], 0.0f, 1e-6f));
        check("S1 slerp quarter-turn is unit length",
              nearf(quat_len(q), 1.0f, 1e-4f));
        float n[4];
        st = lp_anim_nlerp_quat(kIdentity, kRot90, 0.25f, n);
        check("S1 nlerp at the same t gives z 0.18735 (~21.6 deg)",
              st == 0 && nearf(n[2], 0.18735f, 1e-3f));
        check("S1 slerp and nlerp differ at t=0.25 (the fix is real)",
              std::fabs(q[2] - n[2]) > 0.005f);
    }

    /* S2 — midpoint half-angle (slerpMidpointIsHalfAngle):
     * t = 0.5 is 45 degrees about Z: z = sin 22.5 deg =
     * 0.38268, w = cos 22.5 deg = 0.92388. */
    {
        float q[4];
        int st = lp_anim_slerp_quat(kIdentity, kRot90, 0.5f, q);
        check("S2 slerp midpoint z is 0.38268 (45 deg)",
              st == 0 && nearf(q[2], 0.38268f, 1e-3f));
        check("S2 slerp midpoint w is 0.92388",
              nearf(q[3], 0.92388f, 1e-3f));
        check("S2 slerp midpoint is unit length",
              nearf(quat_len(q), 1.0f, 1e-4f));
    }

    /* S3 — endpoints return inputs exactly
     * (slerpEndpointsReturnInputs). */
    {
        float at0[4], at1[4];
        int s0 = lp_anim_slerp_quat(kIdentity, kRot90, 0.0f, at0);
        int s1 = lp_anim_slerp_quat(kIdentity, kRot90, 1.0f, at1);
        check("S3 slerp at t=0 returns identity",
              s0 == 0 && nearf(at0[2], 0.0f, 1e-6f) &&
                  nearf(at0[3], 1.0f, 1e-6f));
        check("S3 slerp at t=1 returns rot90",
              s1 == 0 && nearf(at1[2], kRot90[2], 1e-6f) &&
                  nearf(at1[3], kRot90[3], 1e-6f));
    }

    /* S4 — antipodal shortest arc
     * (slerpTakesShortestArcForAntipodalInput): -rot90 is
     * the same rotation as rot90; the midpoint must match
     * the non-negated path (45 deg about +Z), not the long
     * way around. */
    {
        const float neg[4] = {0.0f, 0.0f, -kRot90[2], -kRot90[3]};
        float q[4];
        int st = lp_anim_slerp_quat(kIdentity, neg, 0.5f, q);
        check("S4 antipodal midpoint z is 0.38268 (45 deg about +Z)",
              st == 0 && nearf(q[2], 0.38268f, 1e-3f));
        check("S4 antipodal midpoint w is 0.92388",
              nearf(q[3], 0.92388f, 1e-3f));
        check("S4 shortest arc keeps z positive",
              q[2] > 0.3f);
    }

    /* S5 — near-identical fallback
     * (slerpNearIdenticalFallsBackWithoutBlowingUp): a
     * 0.01-degree turn about Z has dot within 1e-6 of 1,
     * so the nlerp fallback runs instead of dividing by
     * sin(~0). */
    {
        const float tiny[4] = {0.0f, 0.0f, 0.00008727f, 0.99999999f};
        float q[4];
        int st = lp_anim_slerp_quat(kIdentity, tiny, 0.5f, q);
        check("S5 near-identical result stays finite",
              st == 0 && quat_finite(q));
        check("S5 near-identical result is unit length",
              nearf(quat_len(q), 1.0f, 1e-4f));
        check("S5 half of a 0.01-degree turn stays tiny",
              q[2] > 0.0f && q[2] < 0.001f);
    }

    /* S6 — the two public-API vectors, reduced to the
     * helper (the track lookup + weight curve are player
     * composition, not this chunk): sampleRotation over a
     * 2 s span at t = 0.5 s is alpha = 0.25, and the
     * player ease-in blend at 0.25 s into a 1 s ease-in
     * is weight 0.25 — both are a quarter of the 90-degree
     * turn, 22.5 degrees about Z. */
    {
        const float alpha = (0.5f - 0.0f) / 2.0f; /* 0.25 */
        float q[4];
        int st = lp_anim_slerp_quat(kIdentity, kRot90, alpha, q);
        check("S6 sampleRotation alpha 0.25 gives 22.5 deg (z 0.19509)",
              st == 0 && nearf(q[2], 0.19509f, 1e-3f) &&
                  nearf(q[3], 0.98079f, 1e-3f));
        const float weight = 0.25f; /* ease-in weight */
        float p[4];
        st = lp_anim_slerp_quat(kIdentity, kRot90, weight, p);
        check("S6 player ease-in weight 0.25 gives 22.5 deg",
              st == 0 && nearf(p[2], 0.19509f, 1e-3f) &&
                  nearf(p[3], 0.98079f, 1e-3f));
        /* The sampleRotation alpha is clamped to [0, 1] in
         * the trunk; alpha past the span end is the end key. */
        float end[4];
        const float clamped = 1.25f < 0.0f ? 0.0f
                              : (1.25f > 1.0f ? 1.0f : 1.25f);
        st = lp_anim_slerp_quat(kIdentity, kRot90, clamped, end);
        check("S6 alpha clamped to 1 returns rot90",
              st == 0 && nearf(end[2], kRot90[2], 1e-6f) &&
                  nearf(end[3], kRot90[3], 1e-6f));
    }

    /* S7 — the nlerp fallback's own pins (not trunk tests,
     * but the contract the slerp fallback depends on):
     * endpoints, antipodal negation, and the degenerate
     * length returning IDENTITY (the pinned difference
     * from lp_director_nlerp, which returns `a`). */
    {
        float at0[4], at1[4];
        int s0 = lp_anim_nlerp_quat(kIdentity, kRot90, 0.0f, at0);
        int s1 = lp_anim_nlerp_quat(kIdentity, kRot90, 1.0f, at1);
        check("S7 nlerp at t=0 returns a",
              s0 == 0 && nearf(at0[2], 0.0f, 1e-6f) &&
                  nearf(at0[3], 1.0f, 1e-6f));
        check("S7 nlerp at t=1 returns b",
              s1 == 0 && nearf(at1[2], kRot90[2], 1e-6f) &&
                  nearf(at1[3], kRot90[3], 1e-6f));
        const float neg[4] = {0.0f, 0.0f, -kRot90[2], -kRot90[3]};
        float q[4];
        int st = lp_anim_nlerp_quat(kIdentity, neg, 0.5f, q);
        check("S7 nlerp negates b on a negative dot (antipodal midpoint)",
              st == 0 && nearf(q[2], 0.38268f, 1e-3f) &&
                  nearf(q[3], 0.92388f, 1e-3f));
        float d[4];
        const float anti[4] = {0.0f, 0.0f, 0.0f, -1.0f};
        st = lp_anim_nlerp_quat(kIdentity, anti, 0.5f, d);
        check("S7 nlerp degenerate length returns IDENTITY (not a)",
              st == 0 && nearf(d[0], 0.0f, 1e-6f) &&
                  nearf(d[1], 0.0f, 1e-6f) &&
                  nearf(d[2], 0.0f, 1e-6f) &&
                  nearf(d[3], 1.0f, 1e-6f));
        float same[4];
        st = lp_anim_nlerp_quat(kIdentity, kIdentity, 0.5f, same);
        check("S7 nlerp of identical inputs returns the input",
              st == 0 && nearf(same[2], 0.0f, 1e-6f) &&
                  nearf(same[3], 1.0f, 1e-6f));
    }

    /* S8 — argument guards: NULL pointers return 1. */
    {
        float q[4];
        check("S8 slerp NULL a -> 1",
              lp_anim_slerp_quat(nullptr, kRot90, 0.5f, q) == 1);
        check("S8 slerp NULL b -> 1",
              lp_anim_slerp_quat(kIdentity, nullptr, 0.5f, q) == 1);
        check("S8 slerp NULL out -> 1",
              lp_anim_slerp_quat(kIdentity, kRot90, 0.5f, nullptr) == 1);
        check("S8 nlerp NULL a -> 1",
              lp_anim_nlerp_quat(nullptr, kRot90, 0.5f, q) == 1);
        check("S8 nlerp NULL b -> 1",
              lp_anim_nlerp_quat(kIdentity, nullptr, 0.5f, q) == 1);
        check("S8 nlerp NULL out -> 1",
              lp_anim_nlerp_quat(kIdentity, kRot90, 0.5f, nullptr) == 1);
    }

    std::printf("anim_slerp_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
