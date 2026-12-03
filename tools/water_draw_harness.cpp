/*
 * water_draw_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims DRAW surface (mirror cycle 87,
 * Dec 2, 2026: Android remote main 7e523fd1, draw half;
 * render-decision half was cycle 85, 0fb524a8 — the full diff
 * was read via the GitHub API this cycle, see
 * docs/WATER-PRIMS-DRAW-PARAMETERS.md and the header comment
 * in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE verbs (sculpt gate, footprint-vertex projection,
 * footprint bounds, index guard, prim-local wave-direction
 * rotation, analytic wave tables) are computed by the stub
 * FOR REAL and are checked against the trunk's vectors
 * verbatim (WaterPrimRender.surfaceFootprint /
 * WaterPrimRenderer.sync / footprintBounds / updateUniforms /
 * Math.kt Quat.rotate at 7e523fd1, WaterPrimRenderTest.kt
 * 17 tests). The session verbs (surface_footprint, the draw
 * set) fail honestly (LP_NOT_LINKED / NULL / -1) with the
 * usual echoes — an echo, never a live mesh, scene graph,
 * EnvSample, or Filament engine. The trunk's footprint
 * vectors (box top face x [9,11] / y [18,22] at z 0; 90 deg
 * yaw x [8,12] / y [19,21]) are checked through the pure
 * vertex + bounds helpers, which are the exact math the
 * session verb applies per face vertex.
 *
 * Traps this harness pins (do not "fix" them): the footprint
 * z is ALWAYS 0, even for a vertex below the prim's centre
 * (water.mat lifts every vertex to uWaterHeight); the index
 * guard is 0 < count <= 65535 — an empty footprint draws
 * nothing and a 65536-vertex footprint is skipped, not
 * truncated; a 90 deg yaw maps (x,y) to (-y,x), not (y,-x)
 * (positive angle is counter-clockwise about +Z); the wave
 * tables are the sky.ts WATER_WAVES constants, not the
 * description's wave directions (those rotate per prim);
 * the sculpt gate is ANY sculpt — type 1 (SCULPT) gates
 * exactly like type 5 (MESH); the finite-box side walls are
 * NOT drawn by this commit (water.mat flattens z) — no
 * harness check invents them.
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

int main() {
    LpWaterPrimWaveTables wt;
    float out3[3];
    float out2[2];
    float bounds[6];

    /* The trunk box: scale (2,4,1), position (10,20,30), identity
     * rotation. PrimVolume.build's box local coords are +-0.5, so
     * the top-face corners are local (+-0.5, +-0.5, 0.5). */
    const float box_scale[3] = {2.0f, 4.0f, 1.0f};
    const float box_pos[3] = {10.0f, 20.0f, 30.0f};
    const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    /* D1 — sculpt gate (7e523fd1 widens planFor: ANY sculpt ->
     * NotWater; cycle 85 gated only MESH kind). */
    check("sculpt gate: no sculpt is water",
          lp_water_prim_sculpt_is_not_water(0) == 0);
    check("sculpt gate: any sculpt is NotWater",
          lp_water_prim_sculpt_is_not_water(1) == 1);

    /* D2 — footprint vertex (surfaceFootprint: world = pos +
     * rot * scaled(local, scale), z forced to 0). */
    {
        float local[3] = {0.5f, 0.5f, 0.5f};
        check("footprint vertex: box top corner (0.5,0.5,0.5) -> (11,22,0)",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, ident, out3) == LP_OK &&
              feq(out3[0], 11.0f, 1e-4f) && feq(out3[1], 22.0f, 1e-4f) &&
              feq(out3[2], 0.0f, 0.0f));
        local[0] = -0.5f; local[1] = -0.5f;
        check("footprint vertex: box top corner (-0.5,-0.5,0.5) -> (9,18,0)",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, ident, out3) == LP_OK &&
              feq(out3[0], 9.0f, 1e-4f) && feq(out3[1], 18.0f, 1e-4f) &&
              feq(out3[2], 0.0f, 0.0f));
        /* z is forced to 0 even for a vertex below the centre. */
        local[0] = 0.5f; local[1] = -0.5f; local[2] = -0.5f;
        check("footprint vertex: bottom vertex z is forced to 0, not -0.5",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, ident, out3) == LP_OK &&
              feq(out3[0], 11.0f, 1e-4f) && feq(out3[1], 18.0f, 1e-4f) &&
              feq(out3[2], 0.0f, 0.0f));
        /* 90 deg yaw: (x,y) -> (-y,x) — the trunk's
         * yawRotatedBoxFootprintRotates vector (x [8,12]). */
        float q90[4];
        quat_z(1.57079632679f, q90);
        local[0] = 0.5f; local[1] = 0.5f; local[2] = 0.5f;
        check("footprint vertex: 90 deg yaw corner -> (8,21,0)",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, q90, out3) == LP_OK &&
              feq(out3[0], 8.0f, 1e-4f) && feq(out3[1], 21.0f, 1e-4f) &&
              feq(out3[2], 0.0f, 0.0f));
        local[0] = -0.5f; local[1] = -0.5f;
        check("footprint vertex: 90 deg yaw opposite corner -> (12,19,0)",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, q90, out3) == LP_OK &&
              feq(out3[0], 12.0f, 1e-4f) && feq(out3[1], 19.0f, 1e-4f) &&
              feq(out3[2], 0.0f, 0.0f));
        /* 45 deg yaw: (1,2) scaled -> (-0.7071, 2.1213) + (10,20). */
        float q45[4];
        quat_z(0.78539816339f, q45);
        local[0] = 0.5f; local[1] = 0.5f; local[2] = 0.5f;
        check("footprint vertex: 45 deg yaw corner -> (9.2929,22.1213,0)",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, q45, out3) == LP_OK &&
              feq(out3[0], 9.2929f, 1e-3f) && feq(out3[1], 22.1213f, 1e-3f) &&
              feq(out3[2], 0.0f, 0.0f));
        check("footprint vertex: NULL local is an error",
              lp_water_prim_footprint_vertex(nullptr, box_scale, box_pos, ident, out3) ==
                  LP_INVALID_ARGUMENT);
        check("footprint vertex: NULL out is an error",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, ident, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("footprint vertex: NULL rotation is an error",
              lp_water_prim_footprint_vertex(local, box_scale, box_pos, nullptr, out3) ==
                  LP_INVALID_ARGUMENT);
    }

    /* D3 — footprint bounds (footprintBounds: centre (cx, cy,
     * waterLevel), half-extents (hx, hy, 1.0f)). */
    {
        /* Box top face corners at z 0 (the trunk's
         * boxFootprintIsTopFaceAtZeroZ ranges). */
        float pos[12] = {9.0f, 18.0f, 0.0f, 11.0f, 18.0f, 0.0f,
                         9.0f, 22.0f, 0.0f, 11.0f, 22.0f, 0.0f};
        check("footprint bounds: box top -> centre (10,20,30.5), half (1,2,1)",
              lp_water_prim_footprint_bounds(pos, 4, 30.5f, bounds) == LP_OK &&
              feq(bounds[0], 10.0f, 1e-4f) && feq(bounds[1], 20.0f, 1e-4f) &&
              feq(bounds[2], 30.5f, 1e-4f) && feq(bounds[3], 1.0f, 1e-4f) &&
              feq(bounds[4], 2.0f, 1e-4f) && feq(bounds[5], 1.0f, 1e-4f));
        /* 90 deg yaw footprint: x [8,12], y [19,21] (the trunk's
         * yawRotatedBoxFootprintRotates ranges). */
        float pos90[12] = {8.0f, 19.0f, 0.0f, 12.0f, 19.0f, 0.0f,
                           8.0f, 21.0f, 0.0f, 12.0f, 21.0f, 0.0f};
        check("footprint bounds: yawed top -> centre (10,20,30.5), half (2,1,1)",
              lp_water_prim_footprint_bounds(pos90, 4, 30.5f, bounds) == LP_OK &&
              feq(bounds[0], 10.0f, 1e-4f) && feq(bounds[1], 20.0f, 1e-4f) &&
              feq(bounds[2], 30.5f, 1e-4f) && feq(bounds[3], 2.0f, 1e-4f) &&
              feq(bounds[4], 1.0f, 1e-4f) && feq(bounds[5], 1.0f, 1e-4f));
        /* A single vertex has zero XY half-extents, halfZ still 1. */
        float one[3] = {5.0f, 6.0f, 0.0f};
        check("footprint bounds: single vertex -> centre (5,6,level), half (0,0,1)",
              lp_water_prim_footprint_bounds(one, 1, 7.5f, bounds) == LP_OK &&
              feq(bounds[0], 5.0f, 1e-4f) && feq(bounds[1], 6.0f, 1e-4f) &&
              feq(bounds[2], 7.5f, 1e-4f) && feq(bounds[3], 0.0f, 0.0f) &&
              feq(bounds[4], 0.0f, 0.0f) && feq(bounds[5], 1.0f, 1e-4f));
        check("footprint bounds: NULL positions is an error",
              lp_water_prim_footprint_bounds(nullptr, 4, 30.5f, bounds) ==
                  LP_INVALID_ARGUMENT);
        check("footprint bounds: zero vertices is an error",
              lp_water_prim_footprint_bounds(pos, 0, 30.5f, bounds) ==
                  LP_INVALID_ARGUMENT);
    }

    /* D4 — index guard (sync skips indexCount 0 or > 65535;
     * the index buffer is USHORT). */
    check("index guard: 0 is skipped", lp_water_prim_draw_index_guard(0) == 0);
    check("index guard: 1 draws", lp_water_prim_draw_index_guard(1) == 1);
    check("index guard: 3 draws", lp_water_prim_draw_index_guard(3) == 1);
    check("index guard: 65535 draws", lp_water_prim_draw_index_guard(65535) == 1);
    check("index guard: 65536 is skipped, not truncated",
          lp_water_prim_draw_index_guard(65536) == 0);
    check("index guard: -1 is skipped", lp_water_prim_draw_index_guard(-1) == 0);

    /* D5 — prim-local wave directions rotated into world frame
     * by the prim's yaw (updateUniforms: uWaveDir1/uWaveDir2). */
    {
        float w[2] = {0.5f, -0.3f};
        check("wave dir: identity leaves (0.5,-0.3) alone",
              lp_water_prim_rotate_wave_direction(w, ident, out2) == LP_OK &&
              feq(out2[0], 0.5f, 1e-4f) && feq(out2[1], -0.3f, 1e-4f));
        float q90[4];
        quat_z(1.57079632679f, q90);
        check("wave dir: 90 deg yaw maps (0.5,-0.3) to (0.3,0.5)",
              lp_water_prim_rotate_wave_direction(w, q90, out2) == LP_OK &&
              feq(out2[0], 0.3f, 1e-4f) && feq(out2[1], 0.5f, 1e-4f));
        float q45[4];
        quat_z(0.78539816339f, q45);
        float unit[2] = {1.0f, 0.0f};
        check("wave dir: 45 deg yaw maps (1,0) to (0.7071,0.7071)",
              lp_water_prim_rotate_wave_direction(unit, q45, out2) == LP_OK &&
              feq(out2[0], 0.7071f, 1e-4f) && feq(out2[1], 0.7071f, 1e-4f));
        float q180[4];
        quat_z(3.14159265359f, q180);
        check("wave dir: 180 deg yaw maps (1,0) to (-1,0)",
              lp_water_prim_rotate_wave_direction(unit, q180, out2) == LP_OK &&
              feq(out2[0], -1.0f, 1e-4f) && feq(out2[1], 0.0f, 1e-4f));
        /* Non-yaw rotation (90 deg about X) is the general
         * Quat.rotate path: (0,0,1) -> (0,-1,0). */
        float qx[4] = {0.70710678f, 0.0f, 0.0f, 0.70710678f};
        float v3[3] = {0.0f, 0.0f, 1.0f};
        float r3[3];
        check("wave dir: quat rotate (0,0,1) about X 90 deg -> (0,-1,0)",
              lp_water_prim_footprint_vertex(v3, box_scale, box_pos, qx, r3) == LP_OK &&
              feq(r3[0], 10.0f, 1e-4f) && feq(r3[1], 19.0f, 1e-4f) &&
              feq(r3[2], 0.0f, 0.0f));
        check("wave dir: NULL wave dir is an error",
              lp_water_prim_rotate_wave_direction(nullptr, ident, out2) ==
                  LP_INVALID_ARGUMENT);
        check("wave dir: NULL out is an error",
              lp_water_prim_rotate_wave_direction(w, ident, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* D6 — analytic wave tables (WATER_WAVES in sky.ts; the
     * same constants EnvironmentRenderer sets on the region
     * water instance). */
    check("wave tables: frequency pinned",
          lp_water_prim_wave_tables(&wt) == LP_OK &&
          feq(wt.frequency[0], 17.951958f, 1e-5f) &&
          feq(wt.frequency[1], 12.566371f, 1e-5f) &&
          feq(wt.frequency[2], 8.975979f, 1e-5f) &&
          feq(wt.frequency[3], 15.707963f, 1e-5f));
    check("wave tables: phase pinned",
          feq(wt.phase[0], 1.73f, 1e-4f) && feq(wt.phase[1], 0.64f, 1e-4f) &&
          feq(wt.phase[2], 1.27f, 1e-4f) && feq(wt.phase[3], 0.9f, 1e-4f));
    check("wave tables: amplitude pinned",
          feq(wt.amplitude[0], 0.5f, 1e-4f) && feq(wt.amplitude[1], 0.5f, 1e-4f) &&
          feq(wt.amplitude[2], 0.3f, 1e-4f) && feq(wt.amplitude[3], 0.4f, 1e-4f));
    check("wave tables: direction01 pinned",
          feq(wt.direction01[0], 1.0f, 1e-4f) && feq(wt.direction01[1], 0.3f, 1e-4f) &&
          feq(wt.direction01[2], 0.4f, 1e-4f) && feq(wt.direction01[3], 0.75f, 1e-4f));
    check("wave tables: direction23 pinned",
          feq(wt.direction23[0], -0.5f, 1e-4f) && feq(wt.direction23[1], 0.7f, 1e-4f) &&
          feq(wt.direction23[2], 0.63f, 1e-4f) && feq(wt.direction23[3], -0.3f, 1e-4f));
    check("wave tables: normal scale is 0.06",
          feq(wt.normal_scale, 0.06f, 1e-4f));
    check("wave tables: NULL out is an error",
          lp_water_prim_wave_tables(nullptr) == LP_INVALID_ARGUMENT);

    /* D7 — surface_footprint is a session verb: LP_NOT_LINKED,
     * and the out values are left untouched (sentinel survives). */
    {
        LpWaterPrimPlan plan;
        std::memset(&plan, 0, sizeof(plan));
        plan.kind = LP_WATER_PRIM_WATER;
        plan.water_level = 30.5f;
        float positions[9];
        for (int i = 0; i < 9; i++) positions[i] = -777.0f;
        int index_count = -999;
        check("footprint: session verb fails honestly as LP_NOT_LINKED",
              lp_water_prim_surface_footprint(&plan, nullptr, box_pos, ident,
                                             box_scale, positions, 9,
                                             &index_count) == LP_NOT_LINKED);
        check("footprint: out positions untouched by the stub",
              positions[0] == -777.0f && positions[8] == -777.0f);
        check("footprint: out index count untouched by the stub",
              index_count == -999);
        check("footprint: all-NULL call still fails honestly",
              lp_water_prim_surface_footprint(nullptr, nullptr, nullptr, nullptr,
                                             nullptr, nullptr, 0,
                                             nullptr) == LP_NOT_LINKED);
    }

    /* D8 — draw set: create returns NULL, verbs fail honestly. */
    {
        LpWaterPrimDrawSet* ds = lp_water_prim_draw_create();
        check("draw set: create returns NULL until the export lands",
              ds == nullptr);
        LpWaterPrimDrawFrame frame;
        std::memset(&frame, 0, sizeof(frame));
        frame.sun_up = 1;
        frame.time_seconds = 1.0f;
        frame.pixel_angle = 0.01f;
        check("draw set: sync returns LP_NOT_LINKED",
              lp_water_prim_draw_sync(ds, nullptr, 0, &frame) == LP_NOT_LINKED);
        check("draw set: count returns -1",
              lp_water_prim_draw_count(ds) == -1);
        check("draw set: is_hidden returns -1",
              lp_water_prim_draw_is_hidden(ds, 12345L) == -1);
        check("draw set: is_hidden on NULL set is -1",
              lp_water_prim_draw_is_hidden(nullptr, 12345L) == -1);
        check("draw set: count on NULL set is -1",
              lp_water_prim_draw_count(nullptr) == -1);
        lp_water_prim_draw_destroy(ds); /* no-op on NULL */
        check("draw set: destroy(NULL) does not crash", 1);
    }

    if (failures == 0) {
        std::printf("water_draw_harness: all checks passed\n");
    } else {
        std::printf("water_draw_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
