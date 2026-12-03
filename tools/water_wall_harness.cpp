/*
 * water_wall_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims FINITE-BOX SIDE WALLS surface (mirror
 * cycle 88, Dec 2, 2026: Android remote main b8e4fb27, the
 * side-walls delta on top of the cycle-87 draw half 7e523fd1;
 * the full diff was read via the GitHub API this cycle, see
 * docs/WATER-WALL-PARAMETERS.md and the header comment in
 * include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE verbs (wall geometry from local bounds, fogKS) are
 * computed by the stub FOR REAL and are checked against the
 * trunk's vectors verbatim (WaterPrimRender.wallGeometry /
 * WaterPrimRenderer.syncWall / Materials.applyPrimWaterFog /
 * WaterPrimRenderTest.kt 22 tests at b8e4fb27). The session
 * verb (wall_geometry, which reads mesh.bounds()) and the
 * draw sync (which owns the Filament prim_blend wall entity)
 * fail honestly (LP_NOT_LINKED) with the usual echoes — an
 * echo, never a live mesh, scene graph, EnvSample, or
 * Filament engine. The pitched-box / cylinder no-walls cases
 * are decided by planFor (isFiniteBox) — a session verb —
 * so they are checked here as is_finite_box == 0 into the
 * pure helper, not as a plan verdict.
 *
 * Traps this harness pins (do not "fix" them): the walls are
 * built from the mesh's LOCAL bounds, NOT the world AABB — a
 * yaw-rotated box's AABB is wider than the box, so AABB walls
 * would float outside the prim; the bottom edge is
 * worldPosition.z + localMinZ * scale.z (unrotated — yaw-only
 * rotation leaves z alone); wall order is fixed y=min, y=max,
 * x=max, x=min with outward normals -Y, +Y, +X, -X; the wall
 * indexCount is a VERTEX count (positions.size / 3, T87-4);
 * degenerate zero-width / zero-height walls are skipped, not
 * padded; a box whose bottom is at or above its water level
 * (a mirrored box) has no walls at all; the wall fog runs on
 * the prim's OWN water (face-0 colour, clarity density,
 * water level), never the region's; fogKS is 1 / max
 * (lightDir.z, 0.3) — the 0.3 floor is a clamp, not a knob.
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

/* Trunk Quat.rotate (Math.kt): v + 2w(u x v) + u x (2(u x v)). */
static void quat_rotate(const float q[4], const float v[3], float out[3]) {
    float ux = q[0], uy = q[1], uz = q[2], w = q[3];
    float tx = 2.0f * (uy * v[2] - uz * v[1]);
    float ty = 2.0f * (uz * v[0] - ux * v[2]);
    float tz = 2.0f * (ux * v[1] - uy * v[0]);
    out[0] = v[0] + tx * w + (uy * tz - uz * ty);
    out[1] = v[1] + ty * w + (uz * tx - ux * tz);
    out[2] = v[2] + tz * w + (ux * ty - uy * tx);
}

int main() {
    /* The trunk box: PrimVolume.build box local coords are
     * +-0.5; scale (2,4,1), position (10,20,30), identity
     * rotation, water level 30.5 (top of the surface
     * faces). Local bounds are min/max of the mesh. */
    const float box_bounds[6] = {-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};
    const float box_scale[3] = {2.0f, 4.0f, 1.0f};
    const float box_pos[3] = {10.0f, 20.0f, 30.0f};
    const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    LpWaterPrimWallGeometry walls;

    /* D1 — boxWallsSpanBottomToLevel (identity box, 24
     * vertices, z [29.5, 30.5], x [9,11], y [18,22]). */
    {
        check("walls: identity box returns LP_OK with 24 vertices",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, ident, box_scale,
                  &walls) == LP_OK && walls.index_count == 24);
        float min_x = walls.positions[0], max_x = walls.positions[0];
        float min_y = walls.positions[1], max_y = walls.positions[1];
        float min_z = walls.positions[2], max_z = walls.positions[2];
        for (int i = 1; i < walls.index_count; i++) {
            float x = walls.positions[i * 3];
            float y = walls.positions[i * 3 + 1];
            float z = walls.positions[i * 3 + 2];
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
            if (z < min_z) min_z = z;
            if (z > max_z) max_z = z;
        }
        check("walls: x spans [9,11]",
              feq(min_x, 9.0f, 1e-4f) && feq(max_x, 11.0f, 1e-4f));
        check("walls: y spans [18,22]",
              feq(min_y, 18.0f, 1e-4f) && feq(max_y, 22.0f, 1e-4f));
        check("walls: z spans bottom 29.5 to water level 30.5",
              feq(min_z, 29.5f, 1e-4f) && feq(max_z, 30.5f, 1e-4f) &&
              feq(max_z, 30.5f, 1e-4f));
        /* Normals are outward, horizontal, unit; every
         * wall's 6 vertices share one. */
        int normals_ok = 1;
        for (int i = 0; i < walls.index_count; i++) {
            float nx = walls.normals[i * 3];
            float ny = walls.normals[i * 3 + 1];
            float nz = walls.normals[i * 3 + 2];
            if (!feq(nz, 0.0f, 0.0f) ||
                !feq(std::sqrt(nx * nx + ny * ny), 1.0f, 1e-4f)) {
                normals_ok = 0;
            }
        }
        check("walls: normals horizontal and unit", normals_ok);
        int shared_ok = 1;
        for (int w = 0; w < 4; w++) {
            for (int v = 1; v < 6; v++) {
                if (!feq(walls.normals[w * 18], walls.normals[(w * 6 + v) * 3], 1e-4f) ||
                    !feq(walls.normals[w * 18 + 1], walls.normals[(w * 6 + v) * 3 + 1], 1e-4f)) {
                    shared_ok = 0;
                }
            }
        }
        check("walls: each wall's 6 vertices share one normal", shared_ok);
        /* The four outward normals are -Y, +Y, +X, -X, in
         * wall order (y=min, y=max, x=max, x=min). */
        check("walls: outward normals are -Y,+Y,+X,-X in wall order",
              feq(walls.normals[0], 0.0f, 1e-4f) &&
              feq(walls.normals[1], -1.0f, 1e-4f) &&
              feq(walls.normals[18], 0.0f, 1e-4f) &&
              feq(walls.normals[19], 1.0f, 1e-4f) &&
              feq(walls.normals[36], 1.0f, 1e-4f) &&
              feq(walls.normals[37], 0.0f, 1e-4f) &&
              feq(walls.normals[54], -1.0f, 1e-4f) &&
              feq(walls.normals[55], 0.0f, 1e-4f));
        /* UVs stay in [0,1]; each wall runs 0→1 across and
         * 0→1 bottom→top. */
        int uvs_ok = 1;
        for (int i = 0; i < walls.index_count * 2; i++) {
            if (walls.uvs[i] < 0.0f || walls.uvs[i] > 1.0f) uvs_ok = 0;
        }
        check("walls: all UVs in [0,1]", uvs_ok);
        int uv_pat_ok = 1;
        for (int w = 0; w < 4; w++) {
            const float* u = &walls.uvs[w * 12];
            if (!feq(u[0], 0.0f, 0.0f) || !feq(u[2], 1.0f, 0.0f) ||
                !feq(u[1], 0.0f, 0.0f) || !feq(u[5], 1.0f, 0.0f)) {
                uv_pat_ok = 0;
            }
        }
        check("walls: each wall runs 0->1 across, 0->1 bottom->top",
              uv_pat_ok);
        check("walls: NULL local bounds is an error",
              lp_water_prim_wall_geometry_from_bounds(
                  1, nullptr, 30.5f, box_pos, ident, box_scale,
                  &walls) == LP_INVALID_ARGUMENT);
        check("walls: NULL out is an error",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, ident, box_scale,
                  nullptr) == LP_INVALID_ARGUMENT);
        check("walls: NULL rotation is an error",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, nullptr, box_scale,
                  &walls) == LP_INVALID_ARGUMENT);
    }

    /* D2 — yawRotatedBoxWallsFollowTheBoxNotTheAabb (45 deg
     * yaw: every vertex, rotated back by -45 deg, sits on
     * local x = ±1 or y = ±2 — the box's half-extents). */
    {
        float q45[4];
        quat_z(0.78539816339f, q45);
        check("walls: 45 deg yaw box returns 24 vertices",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, q45, box_scale,
                  &walls) == LP_OK && walls.index_count == 24);
        float qback[4];
        quat_z(-0.78539816339f, qback);
        int on_boundary = 1;
        for (int i = 0; i < walls.index_count; i++) {
            float v[3] = {walls.positions[i * 3] - 10.0f,
                          walls.positions[i * 3 + 1] - 20.0f, 0.0f};
            float local[3];
            quat_rotate(qback, v, local);
            int on_x = feq(std::fabs(local[0]), 1.0f, 1e-4f);
            int on_y = feq(std::fabs(local[1]), 2.0f, 1e-4f);
            if (!on_x && !on_y) on_boundary = 0;
        }
        check("walls: 45 deg yaw vertices sit on the box boundary, not the AABB",
              on_boundary);
        float min_z = walls.positions[2], max_z = walls.positions[2];
        for (int i = 1; i < walls.index_count; i++) {
            float z = walls.positions[i * 3 + 2];
            if (z < min_z) min_z = z;
            if (z > max_z) max_z = z;
        }
        check("walls: 45 deg yaw z still spans [29.5,30.5]",
              feq(min_z, 29.5f, 1e-4f) && feq(max_z, 30.5f, 1e-4f));
        /* 90 deg yaw swaps the 2x4 footprint (the trunk's
         * yawRotatedBoxFootprintRotates ranges): x [8,12],
         * y [19,21]. */
        float q90[4];
        quat_z(1.57079632679f, q90);
        check("walls: 90 deg yaw box returns 24 vertices",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, q90, box_scale,
                  &walls) == LP_OK && walls.index_count == 24);
        float min_x = walls.positions[0], max_x = walls.positions[0];
        float min_y = walls.positions[1], max_y = walls.positions[1];
        for (int i = 1; i < walls.index_count; i++) {
            float x = walls.positions[i * 3];
            float y = walls.positions[i * 3 + 1];
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
        }
        check("walls: 90 deg yaw x spans [8,12], y spans [19,21]",
              feq(min_x, 8.0f, 1e-4f) && feq(max_x, 12.0f, 1e-4f) &&
              feq(min_y, 19.0f, 1e-4f) && feq(max_y, 21.0f, 1e-4f));
    }

    /* D3 — no-walls cases: non-finite plan (pitched box /
     * cylinder stand-ins — planFor decides finiteness),
     * mirrored box (bottom at/above the water level),
     * degenerate zero-width box, zero-height box. */
    {
        check("walls: non-finite plan (pitched box / cylinder) has no walls",
              lp_water_prim_wall_geometry_from_bounds(
                  0, box_bounds, 30.5f, box_pos, ident, box_scale,
                  &walls) == LP_OK && walls.index_count == 0);
        /* Mirrored box: scale.z -1 puts the bottom at
         * 30 + (-0.5 * -1) = 30.5 == water level. */
        const float mirror_scale[3] = {2.0f, 4.0f, -1.0f};
        check("walls: mirrored box (bottom at water level) has no walls",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, ident, mirror_scale,
                  &walls) == LP_OK && walls.index_count == 0);
        /* Zero-width box: minX == maxX == 0 — the y=min /
         * y=max walls are zero-width and the x walls sit
         * on the centre, so every wall is skipped. */
        const float flat_bounds[6] = {0.0f, -0.5f, -0.5f, 0.0f, 0.5f, 0.5f};
        check("walls: zero-width box has no walls",
              lp_water_prim_wall_geometry_from_bounds(
                  1, flat_bounds, 30.5f, box_pos, ident, box_scale,
                  &walls) == LP_OK && walls.index_count == 0);
        /* Zero-height box: water level == bottom (29.5). */
        check("walls: zero-height box (level == bottom) has no walls",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 29.5f, box_pos, ident, box_scale,
                  &walls) == LP_OK && walls.index_count == 0);
        /* Empty geometry zeroes its arrays (no stale
         * vertices survive a no-walls call). */
        int zeroed = 1;
        for (int i = 0; i < 72; i++) {
            if (walls.positions[i] != 0.0f || walls.normals[i] != 0.0f) {
                zeroed = 0;
            }
        }
        for (int i = 0; i < 48; i++) {
            if (walls.uvs[i] != 0.0f) zeroed = 0;
        }
        check("walls: empty geometry zeroes positions/normals/uvs", zeroed);
    }

    /* D4 — fogKS (applyPrimWaterFog: 1 / max(lightDir.z,
     * 0.3), llsettingsvo.cpp:1123). */
    check("fogKS: lightDir.z 0.5 -> 2.0",
          feq(lp_water_prim_wall_fog_ks(0.5f), 2.0f, 1e-4f));
    check("fogKS: lightDir.z 0.3 -> 10/3",
          feq(lp_water_prim_wall_fog_ks(0.3f), 10.0f / 3.0f, 1e-4f));
    check("fogKS: lightDir.z 0.1 clamps to 0.3 -> 10/3",
          feq(lp_water_prim_wall_fog_ks(0.1f), 10.0f / 3.0f, 1e-4f));
    check("fogKS: lightDir.z 1.0 -> 1.0",
          feq(lp_water_prim_wall_fog_ks(1.0f), 1.0f, 1e-4f));
    check("fogKS: lightDir.z -0.5 clamps to 0.3 -> 10/3",
          feq(lp_water_prim_wall_fog_ks(-0.5f), 10.0f / 3.0f, 1e-4f));
    check("fogKS: lightDir.z 0.0 clamps to 0.3 -> 10/3",
          feq(lp_water_prim_wall_fog_ks(0.0f), 10.0f / 3.0f, 1e-4f));

    /* D5 — wall_geometry is a session verb: LP_NOT_LINKED,
     * and the out values are left untouched (sentinel
     * survives). */
    {
        LpWaterPrimPlan plan;
        std::memset(&plan, 0, sizeof(plan));
        plan.kind = LP_WATER_PRIM_WATER;
        plan.water_level = 30.5f;
        plan.is_finite_box = 1;
        LpWaterPrimWallGeometry out;
        out.index_count = -999;
        check("wall geometry: session verb fails honestly as LP_NOT_LINKED",
              lp_water_prim_wall_geometry(&plan, nullptr, box_pos, ident,
                                         box_scale, &out) == LP_NOT_LINKED);
        check("wall geometry: out index count untouched by the stub",
              out.index_count == -999);
        check("wall geometry: all-NULL call still fails honestly",
              lp_water_prim_wall_geometry(nullptr, nullptr, nullptr, nullptr,
                                         nullptr, nullptr) == LP_NOT_LINKED);
    }

    /* D6 — the draw sync carries the walls (wall_* entry
     * fields + wallAlpha) and still fails honestly as
     * LP_NOT_LINKED; the wall index guard is the same
     * USHORT guard as the surface (0 < count <= 65535). */
    {
        /* wallAlpha is the face-0 alpha (trunk
         * wallAlphaComesFromFaceZero: face-0 RGBA
         * (0.2,0.4,0.6,0.5) -> wallAlpha 0.5). The value
         * itself comes from plan_for (a session verb);
         * this pins the struct field the sync reads. */
        LpWaterPrimParams params;
        std::memset(&params, 0, sizeof(params));
        params.colour[0] = 0.2f; params.colour[1] = 0.4f;
        params.colour[2] = 0.6f; params.wall_alpha = 0.5f;
        check("wallAlpha: LpWaterPrimParams carries face-0 alpha 0.5",
              feq(params.wall_alpha, 0.5f, 0.0f) &&
              feq(params.colour[0], 0.2f, 0.0f) &&
              feq(params.colour[1], 0.4f, 0.0f) &&
              feq(params.colour[2], 0.6f, 0.0f));
        LpWaterPrimDrawSet* ds = lp_water_prim_draw_create();
        check("wall sync: create still returns NULL until the export lands",
              ds == nullptr);
        LpWaterPrimDrawEntry entry;
        std::memset(&entry, 0, sizeof(entry));
        std::memcpy(entry.object_id, "00000000-0000-0000-0000-000000000001", 36);
        entry.object_id[36] = '\0';
        entry.water_level = 30.5f;
        entry.params = params;
        /* A wall-carrying entry: 24 wall vertices from the
         * pure helper. */
        check("wall sync: pure helper fills 24 wall vertices for the entry",
              lp_water_prim_wall_geometry_from_bounds(
                  1, box_bounds, 30.5f, box_pos, ident, box_scale,
                  &walls) == LP_OK && walls.index_count == 24);
        entry.wall_positions = walls.positions;
        entry.wall_normals = walls.normals;
        entry.wall_uvs = walls.uvs;
        entry.wall_index_count = walls.index_count;
        LpWaterPrimDrawFrame frame;
        std::memset(&frame, 0, sizeof(frame));
        frame.sun_up = 1;
        frame.time_seconds = 1.0f;
        frame.pixel_angle = 0.01f;
        check("wall sync: sync with a wall-carrying entry returns LP_NOT_LINKED",
              lp_water_prim_draw_sync(ds, &entry, 1, &frame) == LP_NOT_LINKED);
        check("wall sync: wall indexCount 24 passes the USHORT guard",
              lp_water_prim_draw_index_guard(24) == 1);
        check("wall sync: wall indexCount 0 is skipped by the same guard",
              lp_water_prim_draw_index_guard(0) == 0);
        lp_water_prim_draw_destroy(ds); /* no-op on NULL */
        check("wall sync: destroy(NULL) does not crash", 1);
    }

    if (failures == 0) {
        std::printf("water_wall_harness: all checks passed\n");
    } else {
        std::printf("water_wall_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
