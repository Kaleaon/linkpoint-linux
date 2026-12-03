/*
 * displacer_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims DISPLACER CUTS surface (mirror
 * cycle 89, Dec 2, 2026: Android remote main dedb0723, the
 * displacer-cut delta on top of the cycle-88 side walls
 * b8e4fb27; the full diff was read via the GitHub API this
 * cycle, see docs/WATER-PRIMS-DISPLACER-PARAMETERS.md and
 * the header comment in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE verbs (cut from local bounds, per-level
 * selection, slot packing, wake slope) are computed by
 * the stub FOR REAL and are checked against the trunk's
 * vectors verbatim (WaterPrimRender.displacerCut /
 * cutsForLevel / worldBounds / Materials.applyDisplacers
 * / water.mat displacerCut / WaterPrimRenderTest.kt 7 new
 * tests + WaterDisplacerMaterialTest.kt 5 tests at
 * dedb0723). The session verb (cut_resolve, which reads
 * mesh.bounds() from the base's PrimMesh) fails honestly
 * (LP_NOT_LINKED) with the usual echoes — an echo, never
 * a live mesh, scene graph, EnvSample, or Filament
 * engine. The wake formula is a TRUNK CHOICE (the spec
 * gives no wake formula) — the 1 m band, the 0.15 cap,
 * and the sin(sd*6 - time*3) ripple are pinned here so
 * a later change is deliberate.
 *
 * Traps this harness pins (do not "fix" them): the
 * footprint is the world AABB of the mesh bounds — a
 * yaw-rotated box's AABB is wider than the box, so the
 * cut covers a slightly larger rectangle than the prim
 * (the walls in cycle 88 are built from the true
 * corners instead); the straddle test is STRICT
 * (zMin < L < zMax — exactly at the top or bottom does
 * NOT straddle); BOTH and NONE are not valid `want`
 * values and match nothing; the sort is largest first
 * and stable on ties; the cap is 4 (the water.mat
 * uniform slots) and drops the smallest; unused slots
 * are zeroed and uDisplacerCount gates every slot;
 * the wake slope is 0 inside the footprint (the
 * fragment is discarded there, not rippled) and 0 at
 * or beyond the 1 m band; the wake perturbs BOTH
 * normals (surface + IBL) — the C ABI carries the
 * scalar slope, the shader adds it along the outward
 * unit direction; sculpt displacers never reach the
 * resolve (planFor returns NotWater for them).
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int feq(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

/* Quat.aroundZ(angle): (0, 0, sin(angle/2), cos(angle/2)). */
static void quat_z(float angle, float q[4]) {
    q[0] = 0.0f; q[1] = 0.0f;
    q[2] = std::sin(angle / 2.0f);
    q[3] = std::cos(angle / 2.0f);
}

/* The trunk box: PrimVolume.build box local coords are
 * +-0.5; scale (2,4,1), position (10,20,30), identity
 * rotation. Local bounds are min/max of the mesh. */
static const float kBoxBounds[6] = {-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};
static const float kBoxScale[3] = {2.0f, 4.0f, 1.0f};
static const float kBoxPos[3] = {10.0f, 20.0f, 30.0f};
static const float kIdent[4] = {0.0f, 0.0f, 0.0f, 1.0f};

static LpDisplacerCut make_cut(float min_x, float min_y, float max_x,
                               float max_y, float z_min, float z_max,
                               LpWaterPrimDisplacerCut cut, float wake) {
    LpDisplacerCut c;
    c.rect[0] = min_x; c.rect[1] = min_y;
    c.rect[2] = max_x; c.rect[3] = max_y;
    c.z_min = z_min; c.z_max = z_max;
    c.cut = cut;
    c.wake_strength = wake;
    return c;
}

static float cut_area(const LpDisplacerCut* c) {
    return (c->rect[2] - c->rect[0]) * (c->rect[3] - c->rect[1]);
}

int main() {
    LpDisplacerCut cut;

    /* Constants: the water.mat slot count and the trunk
     * wake choices. */
    check("constants: MAX_DISPLACERS is 4 (uDisplacerRect0..3)",
          LP_WATER_PRIM_MAX_DISPLACERS == 4);
    check("constants: wake band is 1 m (trunk choice)",
          feq(LP_WATER_PRIM_WAKE_BAND_METERS, 1.0f, 0.0f));
    check("constants: wake slope caps at 0.15 (trunk choice)",
          feq(LP_WATER_PRIM_WAKE_MAX_SLOPE, 0.15f, 0.0f));
    check("constants: wake strength range is 0..10",
          feq(LP_WATER_PRIM_WAKE_MAX_STRENGTH, 10.0f, 0.0f));

    /* D1 — displacerCutIsWorldAabb (trunk: "d xr k2.5"
     * on the box at (10,20,30), scale (2,4,1)). */
    {
        check("cut: identity box resolves LP_OK",
              lp_displacer_cut_from_bounds(
                  kBoxBounds, kBoxScale, kBoxPos, kIdent,
                  LP_WATER_PRIM_CUT_REGION, 2.5f, &cut) == LP_OK);
        check("cut: kind is REGION (`xr`)",
              cut.cut == LP_WATER_PRIM_CUT_REGION);
        check("cut: wake strength is 2.5 (`k2.5`)",
              feq(cut.wake_strength, 2.5f, 1e-4f));
        check("cut: rect is (9,18,11,22)",
              feq(cut.rect[0], 9.0f, 1e-4f) &&
              feq(cut.rect[1], 18.0f, 1e-4f) &&
              feq(cut.rect[2], 11.0f, 1e-4f) &&
              feq(cut.rect[3], 22.0f, 1e-4f));
        check("cut: z range is (29.5,30.5)",
              feq(cut.z_min, 29.5f, 1e-4f) &&
              feq(cut.z_max, 30.5f, 1e-4f));
    }

    /* D2 — displacerCutDefaultsWakeZero (trunk: "d" with
     * no `k` -> BOTH, wake 0). */
    {
        check("cut: bare `d` resolves LP_OK",
              lp_displacer_cut_from_bounds(
                  kBoxBounds, kBoxScale, kBoxPos, kIdent,
                  LP_WATER_PRIM_CUT_BOTH, 0.0f, &cut) == LP_OK);
        check("cut: bare `d` defaults to BOTH",
              cut.cut == LP_WATER_PRIM_CUT_BOTH);
        check("cut: no `k` means wake 0",
              feq(cut.wake_strength, 0.0f, 0.0f));
    }

    /* D3 — displacerCutYawRotatedBoxWidensRect (trunk:
     * 45 deg yaw on the 2x4 box -> 10/20 +/- 3/sqrt(2),
     * z still (29.5,30.5)). */
    {
        float q45[4];
        quat_z(0.78539816339f, q45);
        check("cut: 45 deg yaw box resolves LP_OK",
              lp_displacer_cut_from_bounds(
                  kBoxBounds, kBoxScale, kBoxPos, q45,
                  LP_WATER_PRIM_CUT_BOTH, 0.0f, &cut) == LP_OK);
        const float d = 3.0f / std::sqrt(2.0f);
        check("cut: 45 deg yaw rect is 10/20 +/- 3/sqrt(2)",
              feq(cut.rect[0], 10.0f - d, 1e-4f) &&
              feq(cut.rect[1], 20.0f - d, 1e-4f) &&
              feq(cut.rect[2], 10.0f + d, 1e-4f) &&
              feq(cut.rect[3], 20.0f + d, 1e-4f));
        check("cut: 45 deg yaw z still (29.5,30.5)",
              feq(cut.z_min, 29.5f, 1e-4f) &&
              feq(cut.z_max, 30.5f, 1e-4f));
    }

    /* D4 — displacerCutNullWithoutBounds (trunk: a
     * PrimMesh with no bounds -> null). In C the
     * caller passes the bounds directly, so "no
     * bounds" is a NULL pointer -> LP_INVALID_ARGUMENT. */
    check("cut: NULL local bounds is an error",
          lp_displacer_cut_from_bounds(
              nullptr, kBoxScale, kBoxPos, kIdent,
              LP_WATER_PRIM_CUT_BOTH, 0.0f, &cut) ==
              LP_INVALID_ARGUMENT);
    check("cut: NULL scale is an error",
          lp_displacer_cut_from_bounds(
              kBoxBounds, nullptr, kBoxPos, kIdent,
              LP_WATER_PRIM_CUT_BOTH, 0.0f, &cut) ==
              LP_INVALID_ARGUMENT);
    check("cut: NULL out is an error",
          lp_displacer_cut_from_bounds(
              kBoxBounds, kBoxScale, kBoxPos, kIdent,
              LP_WATER_PRIM_CUT_BOTH, 0.0f, nullptr) ==
              LP_INVALID_ARGUMENT);

    /* D5 — cutsForLevelNeedsStraddlingZ (trunk: rect
     * (0,0,2,2), z (29.5,30.5), BOTH; level 30 -> 1,
     * 31 / 29 / 30.5 / 29.5 -> 0). */
    {
        LpDisplacerCut one = make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                                      LP_WATER_PRIM_CUT_BOTH, 0.0f);
        LpDisplacerCut out[4];
        int count = -1;
        check("level: straddling level 30 picks the cut",
              lp_displacer_cuts_for_level(
                  &one, 1, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 1);
        check("level: above the top (31) picks nothing",
              lp_displacer_cuts_for_level(
                  &one, 1, 31.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 0);
        check("level: below the bottom (29) picks nothing",
              lp_displacer_cuts_for_level(
                  &one, 1, 29.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 0);
        check("level: exactly at the top (30.5) does NOT straddle",
              lp_displacer_cuts_for_level(
                  &one, 1, 30.5f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 0);
        check("level: exactly at the bottom (29.5) does NOT straddle",
              lp_displacer_cuts_for_level(
                  &one, 1, 29.5f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 0);
    }

    /* D6 — cutsForLevelFiltersByKind (trunk: REGION /
     * PRIMS / BOTH / NONE at level 30; REGION want ->
     * [REGION, BOTH], PRIMS want -> [PRIMS, BOTH]). */
    {
        LpDisplacerCut four[4] = {
            make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_REGION, 0.0f),
            make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_PRIMS, 0.0f),
            make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_BOTH, 0.0f),
            make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_NONE, 0.0f),
        };
        LpDisplacerCut out[4];
        int count = -1;
        check("level: REGION want takes REGION + BOTH",
              lp_displacer_cuts_for_level(
                  four, 4, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 2 &&
              out[0].cut == LP_WATER_PRIM_CUT_REGION &&
              out[1].cut == LP_WATER_PRIM_CUT_BOTH);
        check("level: PRIMS want takes PRIMS + BOTH",
              lp_displacer_cuts_for_level(
                  four, 4, 30.0f, LP_WATER_PRIM_CUT_PRIMS, 4,
                  out, 4, &count) == LP_OK && count == 2 &&
              out[0].cut == LP_WATER_PRIM_CUT_PRIMS &&
              out[1].cut == LP_WATER_PRIM_CUT_BOTH);
        check("level: BOTH as want matches nothing",
              lp_displacer_cuts_for_level(
                  four, 4, 30.0f, LP_WATER_PRIM_CUT_BOTH, 4,
                  out, 4, &count) == LP_OK && count == 0);
        check("level: NONE as want matches nothing",
              lp_displacer_cuts_for_level(
                  four, 4, 30.0f, LP_WATER_PRIM_CUT_NONE, 4,
                  out, 4, &count) == LP_OK && count == 0);
        check("level: empty input picks nothing",
              lp_displacer_cuts_for_level(
                  nullptr, 0, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 0);
    }

    /* D7 — cutsForLevelLargestFirstAndCapped (trunk:
     * six straddling displacers, areas 1,4,9,16,25,36
     * -> the four largest, largest first). */
    {
        LpDisplacerCut six[6];
        for (int n = 1; n <= 6; n++) {
            six[n - 1] = make_cut(0.0f, 0.0f, (float)n, (float)n,
                                  29.5f, 30.5f,
                                  LP_WATER_PRIM_CUT_BOTH, 0.0f);
        }
        LpDisplacerCut out[4];
        int count = -1;
        check("level: six straddling cuts cap at 4",
              lp_displacer_cuts_for_level(
                  six, 6, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_OK && count == 4);
        check("level: capped picks are 36,25,16,9 largest first",
              feq(cut_area(&out[0]), 36.0f, 1e-4f) &&
              feq(cut_area(&out[1]), 25.0f, 1e-4f) &&
              feq(cut_area(&out[2]), 16.0f, 1e-4f) &&
              feq(cut_area(&out[3]), 9.0f, 1e-4f));
        /* A smaller max caps harder: max 2 -> 36,25. */
        check("level: max 2 keeps only the two largest",
              lp_displacer_cuts_for_level(
                  six, 6, 30.0f, LP_WATER_PRIM_CUT_REGION, 2,
                  out, 4, &count) == LP_OK && count == 2 &&
              feq(cut_area(&out[0]), 36.0f, 1e-4f) &&
              feq(cut_area(&out[1]), 25.0f, 1e-4f));
    }

    /* D8 — applyDisplacers packing (trunk Materials.
     * applyDisplacers: n = minOf(cuts.size,
     * MAX_DISPLACERS); slots beyond n zeroed). */
    {
        float rects[4][4];
        float wakes[4];
        int count = -1;
        LpDisplacerCut two[2] = {
            make_cut(9.0f, 18.0f, 11.0f, 22.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_REGION, 2.5f),
            make_cut(0.0f, 0.0f, 3.0f, 3.0f, 29.5f, 30.5f,
                     LP_WATER_PRIM_CUT_BOTH, 7.0f),
        };
        check("slots: two cuts pack count 2",
              lp_displacer_apply_slots(two, 2, rects, wakes, &count) ==
                  LP_OK && count == 2);
        check("slots: slot 0 rect + wake carried verbatim",
              feq(rects[0][0], 9.0f, 1e-4f) &&
              feq(rects[0][1], 18.0f, 1e-4f) &&
              feq(rects[0][2], 11.0f, 1e-4f) &&
              feq(rects[0][3], 22.0f, 1e-4f) &&
              feq(wakes[0], 2.5f, 1e-4f));
        check("slots: slot 1 rect + wake carried verbatim",
              feq(rects[1][0], 0.0f, 1e-4f) &&
              feq(rects[1][2], 3.0f, 1e-4f) &&
              feq(rects[1][3], 3.0f, 1e-4f) &&
              feq(wakes[1], 7.0f, 1e-4f));
        check("slots: unused slots 2..3 are zeroed",
              feq(rects[2][0], 0.0f, 0.0f) &&
              feq(rects[2][3], 0.0f, 0.0f) &&
              feq(rects[3][0], 0.0f, 0.0f) &&
              feq(wakes[2], 0.0f, 0.0f) &&
              feq(wakes[3], 0.0f, 0.0f));
        LpDisplacerCut six[6];
        for (int n = 1; n <= 6; n++) {
            six[n - 1] = make_cut(0.0f, 0.0f, (float)n, (float)n,
                                  29.5f, 30.5f,
                                  LP_WATER_PRIM_CUT_BOTH, (float)n);
        }
        check("slots: six cuts pack count 4 (first four, in order)",
              lp_displacer_apply_slots(six, 6, rects, wakes, &count) ==
                  LP_OK && count == 4 &&
              feq(rects[3][2], 4.0f, 1e-4f) &&
              feq(wakes[3], 4.0f, 1e-4f));
        check("slots: empty list packs all-zero with count 0",
              lp_displacer_apply_slots(nullptr, 0, rects, wakes, &count) ==
                  LP_OK && count == 0 &&
              feq(rects[0][0], 0.0f, 0.0f) &&
              feq(wakes[3], 0.0f, 0.0f));
        check("slots: NULL cuts with count > 0 is an error",
              lp_displacer_apply_slots(nullptr, 1, rects, wakes, &count) ==
                  LP_INVALID_ARGUMENT);
        check("slots: negative count is an error",
              lp_displacer_apply_slots(two, -1, rects, wakes, &count) ==
                  LP_INVALID_ARGUMENT);
    }

    /* D9 — wake slope (trunk water.mat displacerCut:
     * (wake/10) * 0.15 * (1 - sd) * sin(sd*6 - time*3)
     * for wake > 0 and 0 < sd < 1; 0 otherwise. */
    {
        /* sd 0.5, wake 10, time 0: 0.15 * 0.5 * sin(3.0). */
        const float expect_full = 0.15f * 0.5f * std::sin(3.0f);
        check("wake: k=10 at sd 0.5, t=0 matches the trunk formula",
              feq(lp_displacer_wake_slope(10.0f, 0.5f, 0.0f),
                  expect_full, 1e-6f));
        check("wake: k=5 at sd 0.5, t=0 is half the k=10 slope",
              feq(lp_displacer_wake_slope(5.0f, 0.5f, 0.0f),
                  expect_full / 2.0f, 1e-6f));
        /* sd 0.5, wake 10, time 1: sin(3 - 3) = 0. */
        check("wake: k=10 at sd 0.5, t=1 is 0 (sin(0))",
              feq(lp_displacer_wake_slope(10.0f, 0.5f, 1.0f),
                  0.0f, 1e-6f));
        check("wake: wake 0 is 0 at any distance",
              feq(lp_displacer_wake_slope(0.0f, 0.5f, 0.0f),
                  0.0f, 0.0f));
        check("wake: inside the footprint (sd 0) is 0 — discarded, not rippled",
              feq(lp_displacer_wake_slope(10.0f, 0.0f, 0.0f),
                  0.0f, 0.0f));
        check("wake: at the band edge (sd 1.0) is 0",
              feq(lp_displacer_wake_slope(10.0f, 1.0f, 0.0f),
                  0.0f, 0.0f));
        check("wake: beyond the band (sd 1.5) is 0",
              feq(lp_displacer_wake_slope(10.0f, 1.5f, 0.0f),
                  0.0f, 0.0f));
        check("wake: negative distance is 0",
              feq(lp_displacer_wake_slope(10.0f, -0.5f, 0.0f),
                  0.0f, 0.0f));
    }

    /* D10 — cut_resolve is a session verb: LP_NOT_LINKED,
     * and the out values are left untouched (sentinel
     * survives). */
    {
        LpWaterPrimSettings settings;
        std::memset(&settings, 0, sizeof(settings));
        settings.is_displacer = 1;
        settings.displacer_cut = LP_WATER_PRIM_CUT_REGION;
        settings.has_wake_strength = 1;
        settings.wake_strength = 2.5f;
        LpDisplacerCut out;
        out.rect[0] = -999.0f;
        out.z_min = -999.0f;
        check("resolve: session verb fails honestly as LP_NOT_LINKED",
              lp_displacer_cut_resolve(&settings, nullptr, kBoxPos, kIdent,
                                      kBoxScale, &out) == LP_NOT_LINKED);
        check("resolve: out rect untouched by the stub",
              feq(out.rect[0], -999.0f, 0.0f) &&
              feq(out.z_min, -999.0f, 0.0f));
        check("resolve: all-NULL call still fails honestly",
              lp_displacer_cut_resolve(nullptr, nullptr, nullptr, nullptr,
                                      nullptr, nullptr) == LP_NOT_LINKED);
    }

    /* D11 — selection error cases. */
    {
        LpDisplacerCut one = make_cut(0.0f, 0.0f, 2.0f, 2.0f, 29.5f, 30.5f,
                                      LP_WATER_PRIM_CUT_BOTH, 0.0f);
        LpDisplacerCut out[4];
        int count = -1;
        check("level: NULL cuts with count > 0 is an error",
              lp_displacer_cuts_for_level(
                  nullptr, 1, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_INVALID_ARGUMENT);
        check("level: NULL out_count is an error",
              lp_displacer_cuts_for_level(
                  &one, 1, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, nullptr) == LP_INVALID_ARGUMENT);
        check("level: NULL out with capacity > 0 is an error",
              lp_displacer_cuts_for_level(
                  &one, 1, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  nullptr, 4, &count) == LP_INVALID_ARGUMENT);
        check("level: negative max is an error",
              lp_displacer_cuts_for_level(
                  &one, 1, 30.0f, LP_WATER_PRIM_CUT_REGION, -1,
                  out, 4, &count) == LP_INVALID_ARGUMENT);
        check("level: negative count is an error",
              lp_displacer_cuts_for_level(
                  &one, -1, 30.0f, LP_WATER_PRIM_CUT_REGION, 4,
                  out, 4, &count) == LP_INVALID_ARGUMENT);
    }

    if (failures == 0) {
        std::printf("displacer_harness: all checks passed\n");
    } else {
        std::printf("displacer_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
