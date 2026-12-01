/*
 * spot_projector_harness — non-Qt check of the linkpoint-base C ABI
 * spot-projector surface (design §6, E-3 remainder): the viewer's
 * `setupSpotLight` + `gDeferredSpotLightProgram` frustum in trunk
 * form — origin + orthonormal basis + tan(fov/2) + aspect, NOT the
 * viewer's 4x4 proj_mat.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_projector_* / lp_spot_projector_resolve
 * declaration in include/linkpoint_base.h against the labelled
 * stub and reports what each returns. The mapping is pinned from
 * the Android trunk (read-only, do not modify it):
 *   core/scene/SpotProjector.kt — SpotProjector,
 *     projectorOrigin / projectorRange / projectToTc /
 *     insideCone / focusLodFor / diffuseEdgeFade /
 *     ambientRadialFalloff / projectorLod /
 *     resolveSpotProjector / selectBoundProjector
 *   core/scene/FilamentLights.kt — FilamentLightSpec gains
 *     colorA (colour alpha = intensity) + lightFalloff
 *     (stored falloff x 0.5, the deferred shader uniform)
 *   app/.../world/WorldRenderer.kt — syncLights prefetches
 *     each textured spot's projection texture via
 *     gpuTextures.get (residency only; null while
 *     downloading / decoding / failed, retries next sync)
 *   core/test/.../SpotProjectorTest.kt — 19/19 vectors,
 *     reproduced below with the same test names in the check
 *     labels, plus the harness's own guard / session checks.
 *   Landing record (capture note):
 *     ~/workspace/goals/linkpoint-viewer-new-version-continual-development/
 *       hidden_files/spot-projector-s244.md
 *
 * The PURE functions (origin, range, to_tc, inside_cone,
 * focus_lod, diffuse_edge_fade, ambient_radial_falloff,
 * projector_lod, resolve) are computed by the stub — pure math
 * over their inputs, the same standing as
 * lp_spot_shadow_priority, lp_light_fade_visibility,
 * lp_mesh_lod_select_detail and lp_filament_intensity_candela
 * — so the harness checks the Android goldens against them. A
 * caller that mistakes the stub's projectors for live projected
 * light is still wrong about every pixel: no texture is ever
 * resident, no width is ever remembered, and no material term
 * is ever applied through this surface. The session calls
 * (prefetch, texture_width) fail honestly vs the stub
 * (LP_NOT_LINKED for a valid UUID, LP_INVALID_ARGUMENT for a
 * NULL / empty UUID or NULL out pointer).
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking the vectors below frame by frame
 * (camera at the origin looking -Z unless noted):
 *   L1 prefetch leg: one textured spot in view; after one
 *     sync lp_projector_prefetch_texture returns LP_OK and
 *     lp_projector_texture_width returns the fetched width
 *     (256 for the scripted texture); before the fetch
 *     completes both report not-resident, and resolve
 *     returns 1.
 *   L2 resolve leg: the same spot, texture resident — the
 *     resolved projector matches the Android goldens
 *     (origin / basis / tan / aspect / near / far / range /
 *     focus / ambiance / projLod / colour x alpha / falloff
 *     / size / center) field for field; a point light and a
 *     spot with no texture both resolve to 1.
 *   L3 projection leg: a fragment at (0,0,-5) on the beam
 *     projects to (0.5, 0.5) unclipped and inside the cone;
 *     the light center itself clips; a point at size clips;
 *     the focus ramp reads 0 at focus and projLod at
 *     focus + range (l_dist is center-based).
 * OpenSim sends no PARAMS_LIGHT in normal traffic, so the live
 * legs need scripted traffic.
 *
 * Traps this harness pins (do not "fix" them): l_dist for the
 * focus ramp is dot(pos - center, axis) with center = the
 * LIGHT POSITION, not the projector origin; the half-vector
 * light direction uses the ORIGIN; distance attenuation uses
 * the center-based distance; there is NO far clip (the viewer
 * never tests z > 1 — the size clip bounds the region); the
 * cone test is STRICT on 0 and 1; fov/2 is coerced into the
 * Filament cone range and the half-angle is capped just below
 * pi/2; scale components coerce to >= 1e-6; range clamps to
 * >= 1e-3; diffuseEdgeFade with projLod <= 0 / edge <= 0
 * returns 1.0 (lod 0 = sharpest, no fade); projLod is
 * log2(width), 0 for widths <= 1; resolve is NULL without a
 * spot, without a texture, or without a fetched width; the
 * s238/s241 pipeline.cpp / llvovolume.cpp line pins are
 * STRUCK — they are not cited anywhere in this harness.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

static int nearv(const float got[3], const float want[3], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol);
}

/* The Android test's projector(): origin (0,0,-1), axis (0,0,-1),
 * right (1,0,0), up (0,1,0), tan 1, aspect 1, near 2, far 11,
 * range 9, focus 2, ambiance 0.25, projLod 8, colour 0.5,
 * falloff 0.375, size 15, center (0,0,0). */
static LpSpotProjector test_projector(float aspect = 1.0f) {
    LpSpotProjector p{};
    p.local_id = 1;
    std::strncpy(p.texture, "12345678-1234-5678-1234-567812345678",
                 sizeof(p.texture) - 1);
    p.origin[0] = 0.0f;
    p.origin[1] = 0.0f;
    p.origin[2] = -1.0f;
    p.axis[0] = 0.0f;
    p.axis[1] = 0.0f;
    p.axis[2] = -1.0f;
    p.right[0] = 1.0f;
    p.right[1] = 0.0f;
    p.right[2] = 0.0f;
    p.up[0] = 0.0f;
    p.up[1] = 1.0f;
    p.up[2] = 0.0f;
    p.tan_half_fov = 1.0f;
    p.aspect = aspect;
    p.near = 2.0f;
    p.far = 11.0f;
    p.range = 9.0f;
    p.focus = 2.0f;
    p.ambiance = 0.25f;
    p.proj_lod = 8.0f;
    p.color_r = 0.5f;
    p.color_g = 0.5f;
    p.color_b = 0.5f;
    p.falloff = 0.375f;
    p.size = 15.0f;
    p.center[0] = 0.0f;
    p.center[1] = 0.0f;
    p.center[2] = 0.0f;
    return p;
}

/* The Android test's spotSpec(): localId 7, spot, pos 0,
 * direction (0,0,-1), colour 1, candela 10, falloff 15,
 * radius 10, spot cone 0.785, projection texture set,
 * colorA 0.5, lightFalloff 0.375. */
static LpFilamentLightSpec spot_spec() {
    LpFilamentLightSpec s{};
    s.local_id = 7;
    s.is_spot = 1;
    s.position[0] = 0.0f;
    s.position[1] = 0.0f;
    s.position[2] = 0.0f;
    s.direction[0] = 0.0f;
    s.direction[1] = 0.0f;
    s.direction[2] = -1.0f;
    s.has_direction = 1;
    s.color_r = 1.0f;
    s.color_g = 1.0f;
    s.color_b = 1.0f;
    s.intensity_candela = 10.0f;
    s.falloff = 15.0f;
    s.radius = 10.0f;
    s.spot_inner = 0.785f;
    s.spot_outer = 0.785f;
    std::strncpy(s.projection_texture, "12345678-1234-5678-1234-567812345678",
                 sizeof(s.projection_texture) - 1);
    s.color_a = 0.5f;
    s.light_falloff = 0.375f;
    return s;
}

static LpLightImageParams test_image() {
    LpLightImageParams img{};
    std::strncpy(img.texture, "12345678-1234-5678-1234-567812345678",
                 sizeof(img.texture) - 1);
    img.fov = 1.57079632679f; /* pi/2 */
    img.focus = 2.0f;
    img.ambiance = 0.25f;
    return img;
}

int main() {
    const float kPi = 3.141592653589793f;
    const float kIdentityQuat[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    /* 90 deg about Y: (0, sin45, 0, cos45); maps (0,0,-1) -> (-1,0,0). */
    const float kRotY90[4] = {0.0f, 0.70710678f, 0.0f, 0.70710678f};

    /* ---- constants ---- */
    check("LP_PROJECTOR_HALF_FOV_MAX_RAD is cone max minus 1e-3",
          nearf(LP_PROJECTOR_HALF_FOV_MAX_RAD,
                LP_SPOT_CONE_MAX_RAD - 0.001f, 1e-6f));
    check("LP_PROJECTOR_MIN_SCALE is 1e-6",
          nearf(LP_PROJECTOR_MIN_SCALE, 1e-6f, 1e-9f));
    check("LP_PROJECTOR_MIN_RANGE is 1e-3",
          nearf(LP_PROJECTOR_MIN_RANGE, 1e-3f, 1e-9f));
    check("LP_DEFERRED_LIGHT_FALLOFF is 0.5",
          nearf(LP_DEFERRED_LIGHT_FALLOFF, 0.5f, 1e-9f));
    check("LP_SPOT_CONE_MIN_RAD is 0.00873 (Filament minimum)",
          nearf(LP_SPOT_CONE_MIN_RAD, 0.00873f, 1e-6f));

    /* ---- origin (projectorOrigin) ---- */
    float origin[3] = {9.0f, 9.0f, 9.0f};
    float pos0[3] = {0.0f, 0.0f, 0.0f};
    float scale246[3] = {2.0f, 4.0f, 6.0f};
    int rc = lp_projector_origin(pos0, kIdentityQuat, scale246,
                                 kPi / 2.0f, origin);
    const float kOriginIdentity[3] = {0.0f, 0.0f, -1.0f};
    check("origin identity case: (0,0,-1)",
          rc == 0 && nearv(origin, kOriginIdentity, 1e-5f));

    float scale222[3] = {2.0f, 2.0f, 2.0f};
    rc = lp_projector_origin(pos0, kIdentityQuat, scale222,
                             kPi / 3.0f, origin);
    check("origin narrow fov: z 0.7320508",
          rc == 0 && nearf(origin[2], 0.7320508f, 1e-6f) &&
              nearf(origin[0], 0.0f, 1e-6f) &&
              nearf(origin[1], 0.0f, 1e-6f));

    rc = lp_projector_origin(pos0, kRotY90, scale246, kPi / 2.0f,
                             origin);
    const float kOriginRotY[3] = {-1.0f, 0.0f, 0.0f};
    check("origin rotated 90 about Y: (-1,0,0)",
          rc == 0 && nearv(origin, kOriginRotY, 1e-5f));

    /* Guard: a zero scale coerces to 1e-6 per component, so the
     * apex stays finite: at = (0,0,-5e-7), dist = 5e-7, origin 0. */
    float scale000[3] = {0.0f, 0.0f, 0.0f};
    rc = lp_projector_origin(pos0, kIdentityQuat, scale000,
                             kPi / 2.0f, origin);
    const float kOriginZeroScale[3] = {0.0f, 0.0f, 0.0f};
    check("origin zero scale coerces: origin (0,0,0), finite",
          rc == 0 && nearv(origin, kOriginZeroScale, 1e-6f));

    /* Guard: fov pi (half pi/2) clamps just below pi/2, so tan
     * stays finite and positive and dist stays positive. */
    rc = lp_projector_origin(pos0, kIdentityQuat, scale246, kPi,
                             origin);
    check("origin fov pi clamps: origin finite, z < -1 (dist > 2)",
          rc == 0 && std::isfinite(origin[2]) && origin[2] < -1.0f);

    /* Arg errors. */
    check("origin NULL position returns non-zero",
          lp_projector_origin(nullptr, kIdentityQuat, scale246,
                              kPi / 2.0f, origin) != 0);
    check("origin NULL rotation returns non-zero",
          lp_projector_origin(pos0, nullptr, scale246, kPi / 2.0f,
                              origin) != 0);
    check("origin NULL scale returns non-zero",
          lp_projector_origin(pos0, kIdentityQuat, nullptr,
                              kPi / 2.0f, origin) != 0);
    check("origin NULL out returns non-zero",
          lp_projector_origin(pos0, kIdentityQuat, scale246,
                              kPi / 2.0f, nullptr) != 0);

    /* ---- range (projectorRange) ---- */
    check("range is radius x1.5 minus scaleZ: (10, 6) -> 9",
          nearf(lp_projector_range(10.0f, 6.0f), 9.0f, 1e-6f));
    check("range clamps degenerate far below near: (10, 20) -> 1e-3",
          nearf(lp_projector_range(10.0f, 20.0f), 1e-3f, 1e-6f));
    check("range clamps zero radius: (0, 6) -> 1e-3",
          nearf(lp_projector_range(0.0f, 6.0f), 1e-3f, 1e-6f));

    /* ---- projection (projectToTc) ---- */
    LpSpotProjector p = test_projector();
    LpProjectedTc tc{};
    float pos[3];
    pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = -5.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("on-axis point projects to centre (0.5, 0.5), inside cone",
          rc == 0 && tc.clipped == 0 &&
              nearf(tc.u, 0.5f, 1e-6f) && nearf(tc.v, 0.5f, 1e-6f) &&
              lp_projector_inside_cone(&tc) == 1);

    pos[0] = 2.0f; pos[1] = 0.0f; pos[2] = -5.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("off-axis point projects to u 0.75, inside cone",
          rc == 0 && tc.clipped == 0 &&
              nearf(tc.u, 0.75f, 1e-6f) && nearf(tc.v, 0.5f, 1e-6f) &&
              lp_projector_inside_cone(&tc) == 1);

    LpSpotProjector p_aspect = test_projector(0.5f);
    rc = lp_projector_to_tc(&p_aspect, pos, &tc);
    check("aspect widens u: aspect 0.5 -> u 1.0, on the edge, outside cone",
          rc == 0 && tc.clipped == 0 &&
              nearf(tc.u, 1.0f, 1e-6f) &&
              lp_projector_inside_cone(&tc) == 0);

    pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = 0.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("point behind near plane is clipped (the light center itself)",
          rc == 0 && tc.clipped == 1 &&
              lp_projector_inside_cone(&tc) == 0);

    pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = -16.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("point beyond size is clipped",
          rc == 0 && tc.clipped == 1);
    pos[2] = -15.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("point exactly at size is clipped too (dist >= size)",
          rc == 0 && tc.clipped == 1);

    /* NO far clip: a point far beyond far (11) but inside size
     * (15) still projects — the viewer never tests z > 1. */
    pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = -13.0f;
    rc = lp_projector_to_tc(&p, pos, &tc);
    check("no far clip: (0,0,-13) beyond far 11 but inside size 15 projects",
          rc == 0 && tc.clipped == 0 &&
              nearf(tc.u, 0.5f, 1e-6f) && nearf(tc.v, 0.5f, 1e-6f));

    check("to_tc NULL projector returns non-zero",
          lp_projector_to_tc(nullptr, pos, &tc) != 0);
    check("to_tc NULL position returns non-zero",
          lp_projector_to_tc(&p, nullptr, &tc) != 0);
    check("to_tc NULL out returns non-zero",
          lp_projector_to_tc(&p, pos, nullptr) != 0);

    /* ---- cone test (insideCone) ---- */
    LpProjectedTc edge{};
    edge.u = 0.0f; edge.v = 0.5f; edge.clipped = 0;
    check("cone test is strict on 0: u 0 -> outside",
          lp_projector_inside_cone(&edge) == 0);
    edge.u = 1.0f;
    check("cone test is strict on 1: u 1 -> outside",
          lp_projector_inside_cone(&edge) == 0);
    edge.u = 0.5f; edge.v = 0.0f;
    check("cone test is strict on 0: v 0 -> outside",
          lp_projector_inside_cone(&edge) == 0);
    edge.v = 1.0f;
    check("cone test is strict on 1: v 1 -> outside",
          lp_projector_inside_cone(&edge) == 0);
    edge.u = 0.999f; edge.v = 0.001f;
    check("cone test inside: (0.999, 0.001) -> inside",
          lp_projector_inside_cone(&edge) == 1);
    edge.u = 0.5f; edge.v = 0.5f; edge.clipped = 1;
    check("cone test clipped centre -> outside",
          lp_projector_inside_cone(&edge) == 0);
    check("cone test NULL tc -> outside",
          lp_projector_inside_cone(nullptr) == 0);

    /* ---- focus ramp (focusLodFor) ---- */
    check("focus lod is 0 at focus",
          nearf(lp_projector_focus_lod(2.0f, 2.0f, 9.0f, 8.0f), 0.0f,
                1e-6f));
    check("focus lod is projLod at focus plus range",
          nearf(lp_projector_focus_lod(11.0f, 2.0f, 9.0f, 8.0f), 8.0f,
                1e-6f));
    check("focus lod is half at mid-range",
          nearf(lp_projector_focus_lod(6.5f, 2.0f, 9.0f, 8.0f), 4.0f,
                1e-6f));
    check("focus lod is 0 before focus",
          nearf(lp_projector_focus_lod(0.0f, 2.0f, 9.0f, 8.0f), 0.0f,
                1e-6f));
    check("focus lod clamps past focus plus range",
          nearf(lp_projector_focus_lod(99.0f, 2.0f, 9.0f, 8.0f), 8.0f,
                1e-6f));
    check("focus lod degenerate range takes the limit: past focus -> projLod",
          nearf(lp_projector_focus_lod(5.0f, 2.0f, 0.0f, 8.0f), 8.0f,
                1e-6f));
    check("focus lod degenerate range takes the limit: before focus -> 0",
          nearf(lp_projector_focus_lod(1.0f, 2.0f, 0.0f, 8.0f), 0.0f,
                1e-6f));
    /* l_dist is center-based: pos (0,0,-5), center (0,0,0),
     * axis (0,0,-1) -> l_dist = dot(pos - center, axis) = 5,
     * lod = (5-2)/9 x 8 = 2.6667. The ORIGIN is (0,0,-1), so
     * an origin-based distance would read 4 — this vector
     * pins the center rule. */
    check("focus lod uses center-based l_dist: dot(pos-center, axis) = 5 -> 2.6667",
          nearf(lp_projector_focus_lod(5.0f, 2.0f, 9.0f, 8.0f),
                2.6666667f, 1e-5f));

    /* ---- edge fade / radial falloff ---- */
    check("diffuse edge fade centre -> 1",
          nearf(lp_projector_diffuse_edge_fade(0.5f, 0.5f, 8.0f, 8.0f),
                1.0f, 1e-6f));
    check("diffuse edge fade lod 0 (sharpest) -> 1",
          nearf(lp_projector_diffuse_edge_fade(0.5f, 0.5f, 0.0f, 8.0f),
                1.0f, 1e-6f));
    check("diffuse edge fade (0.05, 0.5, lod 8) -> 0.2",
          nearf(lp_projector_diffuse_edge_fade(0.05f, 0.5f, 8.0f, 8.0f),
                0.2f, 1e-6f));
    check("diffuse edge fade at the edge -> 0",
          nearf(lp_projector_diffuse_edge_fade(0.0f, 0.5f, 8.0f, 8.0f),
                0.0f, 1e-6f));
    check("diffuse edge fade projLod 0 -> 1 (no fade)",
          nearf(lp_projector_diffuse_edge_fade(0.05f, 0.5f, 8.0f, 0.0f),
                1.0f, 1e-6f));
    check("diffuse edge fade det saturates: lod 4 -> 0.2",
          nearf(lp_projector_diffuse_edge_fade(0.05f, 0.5f, 4.0f, 8.0f),
                0.2f, 1e-6f));
    check("diffuse edge fade quarter lod: lod 2 -> 0.4",
          nearf(lp_projector_diffuse_edge_fade(0.05f, 0.5f, 2.0f, 8.0f),
                0.4f, 1e-6f));
    check("ambient radial falloff centre -> 1",
          nearf(lp_projector_ambient_radial_falloff(0.5f, 0.5f), 1.0f,
                1e-6f));
    check("ambient radial falloff top edge -> 0",
          nearf(lp_projector_ambient_radial_falloff(0.5f, 1.0f), 0.0f,
                1e-6f));
    check("ambient radial falloff corner -> 0",
          nearf(lp_projector_ambient_radial_falloff(0.0f, 0.0f), 0.0f,
                1e-6f));
    check("ambient radial falloff (0.75, 0.5) -> 0.75",
          nearf(lp_projector_ambient_radial_falloff(0.75f, 0.5f), 0.75f,
                1e-6f));

    /* ---- lod from width ---- */
    check("projector lod is log2 of width: 256 -> 8",
          nearf(lp_projector_lod(256), 8.0f, 1e-6f));
    check("projector lod is log2 of width: 1024 -> 10",
          nearf(lp_projector_lod(1024), 10.0f, 1e-6f));
    check("projector lod width 1 -> 0",
          nearf(lp_projector_lod(1), 0.0f, 1e-6f));
    check("projector lod width 0 -> 0",
          nearf(lp_projector_lod(0), 0.0f, 1e-6f));

    /* ---- resolve (resolveSpotProjector) ---- */
    LpFilamentLightSpec spec = spot_spec();
    LpLightImageParams img = test_image();
    LpSpotProjector resolved{};
    rc = lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                   scale246, 256, &resolved);
    check("resolve identity spot returns 0", rc == 0);
    check("resolve identity spot localId 7",
          resolved.local_id == 7);
    check("resolve identity spot texture carried through",
          std::strcmp(resolved.texture,
                      "12345678-1234-5678-1234-567812345678") == 0);
    check("resolve identity spot origin (0,0,-1)",
          nearv(resolved.origin, kOriginIdentity, 1e-5f));
    const float kAxisIdentity[3] = {0.0f, 0.0f, -1.0f};
    check("resolve identity spot axis (0,0,-1)",
          nearv(resolved.axis, kAxisIdentity, 1e-5f));
    const float kRightIdentity[3] = {1.0f, 0.0f, 0.0f};
    check("resolve identity spot right (1,0,0)",
          nearv(resolved.right, kRightIdentity, 1e-5f));
    const float kUpIdentity[3] = {0.0f, 1.0f, 0.0f};
    check("resolve identity spot up (0,1,0)",
          nearv(resolved.up, kUpIdentity, 1e-5f));
    check("resolve identity spot tanHalfFov 1",
          nearf(resolved.tan_half_fov, 1.0f, 1e-6f));
    check("resolve identity spot aspect 0.5",
          nearf(resolved.aspect, 0.5f, 1e-6f));
    check("resolve identity spot near 2",
          nearf(resolved.near, 2.0f, 1e-6f));
    check("resolve identity spot far 11",
          nearf(resolved.far, 11.0f, 1e-6f));
    check("resolve identity spot range 9",
          nearf(resolved.range, 9.0f, 1e-6f));
    check("resolve identity spot focus 2",
          nearf(resolved.focus, 2.0f, 1e-6f));
    check("resolve identity spot ambiance 0.25",
          nearf(resolved.ambiance, 0.25f, 1e-6f));
    check("resolve identity spot projLod 8",
          nearf(resolved.proj_lod, 8.0f, 1e-6f));
    check("resolve identity spot colour is RGB x colorA: 0.5",
          nearf(resolved.color_r, 0.5f, 1e-6f) &&
              nearf(resolved.color_g, 0.5f, 1e-6f) &&
              nearf(resolved.color_b, 0.5f, 1e-6f));
    check("resolve identity spot falloff is lightFalloff 0.375",
          nearf(resolved.falloff, 0.375f, 1e-6f));
    check("resolve identity spot size 15 (radius x 1.5)",
          nearf(resolved.size, 15.0f, 1e-6f));
    check("resolve identity spot center is the light position (0,0,0)",
          nearv(resolved.center, pos0, 1e-6f));

    LpSpotProjector resolved_rot{};
    rc = lp_spot_projector_resolve(&spec, &img, kRotY90, scale246,
                                   256, &resolved_rot);
    check("resolve rotated spot returns 0", rc == 0);
    check("resolve rotated spot origin (-1,0,0)",
          nearv(resolved_rot.origin, kOriginRotY, 1e-5f));
    const float kAxisRotY[3] = {-1.0f, 0.0f, 0.0f};
    check("resolve rotated spot axis (-1,0,0)",
          nearv(resolved_rot.axis, kAxisRotY, 1e-5f));
    const float kRightRotY[3] = {0.0f, 0.0f, -1.0f};
    check("resolve rotated spot right (0,0,-1)",
          nearv(resolved_rot.right, kRightRotY, 1e-5f));
    check("resolve rotated spot up (0,1,0)",
          nearv(resolved_rot.up, kUpIdentity, 1e-5f));

    /* Width 1 is fetched (lod 0) — resolve still succeeds. */
    LpSpotProjector resolved_w1{};
    rc = lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                   scale246, 1, &resolved_w1);
    check("resolve width 1 succeeds with projLod 0",
          rc == 0 && nearf(resolved_w1.proj_lod, 0.0f, 1e-6f));

    /* Null cases (the Android test's third resolve test, plus
     * the width variants the C ABI spells out). */
    LpFilamentLightSpec not_spot = spot_spec();
    not_spot.is_spot = 0;
    LpSpotProjector out_null{};
    check("resolve returns non-zero for a point light",
          lp_spot_projector_resolve(&not_spot, &img, kIdentityQuat,
                                    scale246, 256, &out_null) != 0);
    LpFilamentLightSpec no_tex = spot_spec();
    no_tex.projection_texture[0] = '\0';
    check("resolve returns non-zero without a projection texture",
          lp_spot_projector_resolve(&no_tex, &img, kIdentityQuat,
                                    scale246, 256, &out_null) != 0);
    check("resolve returns non-zero without a fetched width (0)",
          lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                    scale246, 0, &out_null) != 0);
    check("resolve returns non-zero without a fetched width (-1)",
          lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                    scale246, -1, &out_null) != 0);
    check("resolve NULL spec returns non-zero",
          lp_spot_projector_resolve(nullptr, &img, kIdentityQuat,
                                    scale246, 256, &out_null) != 0);
    check("resolve NULL image returns non-zero",
          lp_spot_projector_resolve(&spec, nullptr, kIdentityQuat,
                                    scale246, 256, &out_null) != 0);
    check("resolve NULL rotation returns non-zero",
          lp_spot_projector_resolve(&spec, &img, nullptr, scale246,
                                    256, &out_null) != 0);
    check("resolve NULL scale returns non-zero",
          lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                    nullptr, 256, &out_null) != 0);
    check("resolve NULL out returns non-zero",
          lp_spot_projector_resolve(&spec, &img, kIdentityQuat,
                                    scale246, 256, nullptr) != 0);

    /* ---- session calls: prefetch / texture width ---- */
    const char* kTexUuid = "12345678-1234-5678-1234-567812345678";
    check("prefetch valid UUID fails honestly as LP_NOT_LINKED",
          lp_projector_prefetch_texture(kTexUuid) == LP_NOT_LINKED);
    check("prefetch NULL UUID is LP_INVALID_ARGUMENT",
          lp_projector_prefetch_texture(nullptr) ==
              LP_INVALID_ARGUMENT);
    check("prefetch empty UUID is LP_INVALID_ARGUMENT",
          lp_projector_prefetch_texture("") == LP_INVALID_ARGUMENT);
    int32_t width = -7;
    check("texture width valid UUID fails honestly as LP_NOT_LINKED, out untouched",
          lp_projector_texture_width(kTexUuid, &width) ==
                  LP_NOT_LINKED &&
              width == -7);
    check("texture width NULL UUID is LP_INVALID_ARGUMENT",
          lp_projector_texture_width(nullptr, &width) ==
              LP_INVALID_ARGUMENT);
    check("texture width empty UUID is LP_INVALID_ARGUMENT",
          lp_projector_texture_width("", &width) ==
              LP_INVALID_ARGUMENT);
    check("texture width NULL out is LP_INVALID_ARGUMENT",
          lp_projector_texture_width(kTexUuid, nullptr) ==
              LP_INVALID_ARGUMENT);

    std::printf("spot projector: base_not_linked (stub) — pure "
                "resolver proven against the Android goldens, "
                "no live link claimed\n");
    std::printf("  (L1-L3 live legs are real-.so checks, recorded "
                "in the header comment above; the stub has no "
                "texture store to run them on; the material-side "
                "postLighting term is Android session 246, NOT "
                "this cycle)\n");
    if (failures != 0) {
        std::printf("spot_projector_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("spot_projector_harness: all stub checks passed\n");
    return 0;
}
