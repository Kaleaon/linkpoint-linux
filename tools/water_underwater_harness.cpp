/*
 * water_underwater_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims UNDERWATER VARIANT surface
 * (mirror cycle 92, Dec 3, 2026: Android remote main
 * 84017d5186b488c86e1a2e8d1dc0f9f67353d60f, parent 0985e441;
 * the reflections bind was cycle 91, the displacer cuts
 * cycle 89, the side walls cycle 88, the draw half cycle 87 —
 * the full diff was read via the GitHub API this cycle, see
 * docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md and the header
 * comment in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE eye test (lp_water_prim_eye_inside_volume) is
 * computed by the stub FOR REAL, transcribed from
 * :core WaterPrimRender.isEyeInsideVolume at 84017d51, and
 * is checked against the trunk's 6 new
 * WaterPrimRenderTest vectors verbatim (35/35 on the
 * trunk). The mesh reaches the C ABI as explicit
 * local-frame triangle soup — the trunk's opaque PrimMesh
 * has no shell-side constructor — so the harness builds
 * the box mesh itself: the trunk's boxObj() is scale
 * (2,4,1) at (10,20,30), identity rotation, PrimParams()
 * default, water level 30.5. The mesh is the trunk's
 * PrimVolume.build UNIT box — local half-extents
 * (0.5, 0.5, 0.5); scale (2,4,1) stretches it to the
 * world half-extents (1, 2, 0.5) the trunk's vectors
 * assume. (A mesh written at the world half-extents
 * would double the box in x/y and put the hollow-wall
 * eye inside the cavity instead of the wall.) The U0 gate
 * (lp_water_prim_underwater_effect) is checked against
 * WaterPrimRenderer.isUnderwaterEffect, and the wall /
 * uwMi fog density through the already-declared
 * lp_water_fog_modified_density (E-4 section). The
 * session verbs (lp_water_prim_eye_inside_mesh,
 * lp_water_prim_swap_underwater) fail honestly
 * (LP_NOT_LINKED) — an echo, never a live PrimMesh,
 * draw set, or Filament material instance.
 *
 * Traps this harness pins (do not "fix" them): the eye
 * at or above the level is NEVER inside, whatever the
 * mesh says; the test is ray PARITY, not an AABB test —
 * a point inside the yawed box's AABB but outside the
 * box reads outside; a hollow prim's core reads OUTSIDE
 * (the ray crosses the inner wall and the outer wall:
 * even parity), while an eye inside the wall material
 * itself reads inside; an absent `U` leaves the effect
 * ON — only an explicit U0 turns it off; the uwMi
 * always takes the UNDERWATER branch of the modified
 * density (it is only bound while the eye is inside),
 * while the walls take the modified density only while
 * underwater and the raw density above water.
 */
#include <cmath>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int near_float(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

/* The trunk's boxObj() mesh as local-frame triangle soup:
 * the unit box, half-extents (0.5, 0.5, 0.5),
 * 12 triangles. Winding is irrelevant to the parity
 * test: the trunk's Möller–Trumbore accepts either
 * sign of det. */
static const float kBoxTris[12 * 9] = {
    /* top (+z) */
    -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
    -0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
    /* bottom (-z) */
    -0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f,
    -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f,
    /* +x */
    0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
    0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f,
    /* -x */
    -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f,
    -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f,
    /* +y */
    -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f,
    -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
    /* -y */
    -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,
    -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f,
};

/* The hollow core (profileHollow 0.5): the inner box,
 * local half-extents (0.25, 0.25, 0.5) — the hollow is
 * 0.5 of the profile in x/y, full height in z. The
 * hollow mesh is the outer box plus this inner box
 * (24 triangles). */
static const float kInnerTris[12 * 9] = {
    /* top (+z) */
    -0.25f, -0.25f, 0.5f, 0.25f, -0.25f, 0.5f, 0.25f, 0.25f, 0.5f,
    -0.25f, -0.25f, 0.5f, 0.25f, 0.25f, 0.5f, -0.25f, 0.25f, 0.5f,
    /* bottom (-z) */
    -0.25f, -0.25f, -0.5f, 0.25f, 0.25f, -0.5f, 0.25f, -0.25f, -0.5f,
    -0.25f, -0.25f, -0.5f, 0.25f, -0.25f, -0.5f, -0.25f, 0.25f, -0.5f,
    /* +x */
    0.25f, -0.25f, -0.5f, 0.25f, -0.25f, 0.5f, 0.25f, 0.25f, 0.5f,
    0.25f, -0.25f, -0.5f, 0.25f, 0.25f, 0.5f, 0.25f, 0.25f, -0.5f,
    /* -x */
    -0.25f, -0.25f, -0.5f, -0.25f, 0.25f, -0.5f, -0.25f, 0.25f, 0.5f,
    -0.25f, -0.25f, -0.5f, -0.25f, 0.25f, 0.5f, -0.25f, -0.25f, 0.5f,
    /* +y */
    -0.25f, 0.25f, -0.5f, 0.25f, 0.25f, -0.5f, 0.25f, 0.25f, 0.5f,
    -0.25f, 0.25f, -0.5f, 0.25f, 0.25f, 0.5f, -0.25f, 0.25f, 0.5f,
    /* -y */
    -0.25f, -0.25f, -0.5f, -0.25f, -0.25f, 0.5f, 0.25f, -0.25f, 0.5f,
    -0.25f, -0.25f, -0.5f, 0.25f, -0.25f, 0.5f, 0.25f, -0.25f, -0.5f,
};

static float kHollowTris[24 * 9];

static const float kPos[3] = {10.0f, 20.0f, 30.0f};
static const float kScale[3] = {2.0f, 4.0f, 1.0f};
static const float kIdentity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
/* 45 deg yaw about Z: (0, 0, sin 22.5, cos 22.5). */
static const float kYaw45[4] = {0.0f, 0.0f, 0.38268343f, 0.92387953f};
/* 30 deg pitch about X (trunk test constant). */
static const float kPitch30[4] = {0.25881905f, 0.0f, 0.0f, 0.9659258f};

static int dummy_mesh_storage = 0;
static int dummy_set_storage = 0;

int main() {
    for (int i = 0; i < 12 * 9; i++) {
        kHollowTris[i] = kBoxTris[i];
        kHollowTris[12 * 9 + i] = kInnerTris[i];
    }

    /* Constants — the fixed tilted ray from the trunk. */
    check("C1: ray direction is (1, 0.317, 0.113)",
          LP_WATER_PRIM_EYE_RAY_X == 1.0f &&
          LP_WATER_PRIM_EYE_RAY_Y == 0.317f &&
          LP_WATER_PRIM_EYE_RAY_Z == 0.113f);
    check("C1: det epsilon is 1e-8",
          LP_WATER_PRIM_RAY_DET_EPS == 1e-8f);
    check("C1: t minimum is 1e-4",
          LP_WATER_PRIM_RAY_T_MIN == 1e-4f);

    /* U1 — eyeInsideBoxBelowLevel: centre eye, below 30.5. */
    {
        const float eye[3] = {10.0f, 20.0f, 30.0f};
        check("U1: centre eye below the level is inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 1);
    }

    /* U1b — the level gate is >=: the eye exactly AT the
     * level is never inside, whatever the mesh says. */
    {
        const float eye[3] = {10.0f, 20.0f, 30.5f};
        check("U1b: eye exactly at the level is not inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
    }

    /* U2 — eyeAboveLevelIsNotInside. */
    {
        const float eye[3] = {10.0f, 20.0f, 31.0f};
        check("U2: eye above the level is not inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
    }

    /* U3 — eyeOutsideFootprintBelowLevelIsNotInside. */
    {
        const float eye[3] = {13.0f, 20.0f, 30.0f};
        check("U3: eye outside the footprint below the level is not inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
    }

    /* U4 — eyeInsideYawRotatedBoxButNotAabbCorner. */
    {
        const float centre[3] = {10.0f, 20.0f, 30.0f};
        check("U4: centre eye in the 45-deg yawed box is inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, centre, 30.5f,
                                              kPos, kYaw45, kScale) == 1);
        /* Inside the yawed box's AABB (half-extent 3/sqrt(2)
         * ~= 2.12) but outside the box itself (local x 2.12
         * > half-width 1 after rotating back) — parity, not
         * an AABB test. */
        const float corner[3] = {11.5f, 21.5f, 30.0f};
        check("U4: AABB-corner eye outside the yawed box is not inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, corner, 30.5f,
                                              kPos, kYaw45, kScale) == 0);
    }

    /* U5 — eyeInHollowCoreIsNotInside. */
    {
        const float centre[3] = {10.0f, 20.0f, 30.0f};
        check("U5: centre eye in the hollow core is not inside",
              lp_water_prim_eye_inside_volume(kHollowTris, 24, centre, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
        /* The same eye inside the WALL material — world
         * (10.75, 20.5, 30) is local (0.375, 0.125, 0),
         * between the inner 0.25 and outer 0.5
         * half-widths — IS inside: the hollow core is
         * outside the solid, the wall is not. (The eye
         * sits off the +x face's shared diagonal: an eye
         * on the face centreline sends the tilted ray
         * through that diagonal, where both triangles
         * reject it on their shared edge — the tilt
         * avoids edges in general, not for every point.)
         */
        const float wall[3] = {10.75f, 20.5f, 30.0f};
        check("U5: eye inside the hollow wall material is inside",
              lp_water_prim_eye_inside_volume(kHollowTris, 24, wall, 30.5f,
                                              kPos, kIdentity, kScale) == 1);
    }

    /* U6 — eyeInsidePitchedBoxBelowLevel. */
    {
        const float eye[3] = {10.0f, 20.0f, 30.0f};
        check("U6: centre eye in the 30-deg pitched box is inside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kPitch30, kScale) == 1);
    }

    /* E1 — NULL / empty inputs never crash and read outside. */
    {
        const float eye[3] = {10.0f, 20.0f, 30.0f};
        check("E1: NULL triangles reads outside",
              lp_water_prim_eye_inside_volume(nullptr, 12, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
        check("E1: NULL eye reads outside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, nullptr, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
        check("E1: NULL position reads outside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              nullptr, kIdentity, kScale) == 0);
        check("E1: NULL rotation reads outside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, nullptr, kScale) == 0);
        check("E1: NULL scale reads outside",
              lp_water_prim_eye_inside_volume(kBoxTris, 12, eye, 30.5f,
                                              kPos, kIdentity, nullptr) == 0);
        check("E1: zero triangles reads outside",
              lp_water_prim_eye_inside_volume(kBoxTris, 0, eye, 30.5f,
                                              kPos, kIdentity, kScale) == 0);
    }

    /* F1 — the U0 gate (isUnderwaterEffect): an absent `U`
     * leaves the effect on; only an explicit U0 turns it
     * off. */
    check("F1: inside + absent U is underwater",
          lp_water_prim_underwater_effect(1, 0, 0) == 1);
    check("F1: inside + U1 is underwater",
          lp_water_prim_underwater_effect(1, 1, 1) == 1);
    check("F1: inside + U0 is NOT underwater",
          lp_water_prim_underwater_effect(1, 1, 0) == 0);
    check("F1: outside + absent U is not underwater",
          lp_water_prim_underwater_effect(0, 0, 0) == 0);
    check("F1: outside + U1 is not underwater",
          lp_water_prim_underwater_effect(0, 1, 1) == 0);

    /* W1 — the fog density: the uwMi always takes the
     * underwater branch (density = pow(density, fog_mod)
     * when underwater AND fog_mod > 0); the walls take
     * the same modified density while underwater and the
     * raw density above water. DEFAULT_WATER fog density
     * 2.0 with fogMod 0.25: 2^0.25 ~= 1.1892071. */
    check("W1: modified density underwater is pow(2, 0.25)",
          near_float((float)lp_water_fog_modified_density(2.0, 0.25, 1),
                     1.1892071f, 1e-6f));
    check("W1: density above water is unchanged",
          near_float((float)lp_water_fog_modified_density(2.0, 0.25, 0),
                     2.0f, 1e-6f));
    check("W1: fog_mod 0 underwater is unchanged",
          near_float((float)lp_water_fog_modified_density(2.0, 0.0, 1),
                     2.0f, 1e-6f));
    check("W1: fogKS is 1/max(lightDir.z, 0.3)",
          near_float((float)lp_water_fog_ks(0.5), 2.0f, 1e-6f));

    /* S1 — session verbs fail honestly vs the stub. */
    {
        const float eye[3] = {10.0f, 20.0f, 30.0f};
        const LpWaterPrimMesh* mesh =
            reinterpret_cast<const LpWaterPrimMesh*>(&dummy_mesh_storage);
        int out = -7;
        check("S1: eye test over the base mesh returns LP_NOT_LINKED",
              lp_water_prim_eye_inside_mesh(mesh, eye, 30.5f, kPos, kIdentity,
                                            kScale, &out) == LP_NOT_LINKED);
        check("S1: out is untouched until the export lands",
              out == -7);
        check("S1: eye test with NULL mesh returns LP_INVALID_ARGUMENT",
              lp_water_prim_eye_inside_mesh(nullptr, eye, 30.5f, kPos,
                                            kIdentity, kScale,
                                            &out) == LP_INVALID_ARGUMENT);
        check("S1: eye test with NULL out returns LP_INVALID_ARGUMENT",
              lp_water_prim_eye_inside_mesh(mesh, eye, 30.5f, kPos, kIdentity,
                                            kScale,
                                            nullptr) == LP_INVALID_ARGUMENT);
        LpWaterPrimDrawSet* set =
            reinterpret_cast<LpWaterPrimDrawSet*>(&dummy_set_storage);
        check("S1: swap to underwater returns LP_NOT_LINKED",
              lp_water_prim_swap_underwater(set, 1, 1) == LP_NOT_LINKED);
        check("S1: swap back to surface returns LP_NOT_LINKED",
              lp_water_prim_swap_underwater(set, 1, 0) == LP_NOT_LINKED);
        check("S1: swap with NULL set returns LP_INVALID_ARGUMENT",
              lp_water_prim_swap_underwater(nullptr, 1, 1) ==
                  LP_INVALID_ARGUMENT);
    }

    if (failures == 0) {
        std::printf("water_underwater_harness: all checks passed\n");
    } else {
        std::printf("water_underwater_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
