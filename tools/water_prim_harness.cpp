/*
 * water_prim_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims render-decision surface (mirror cycle 85,
 * Dec 2, 2026: Android remote main 0fb524a8, render-decision half;
 * marker + description-parser half v2.0.0.53 d24b2cb3 — both files
 * read in full via the GitHub API this cycle, see
 * docs/WATER-PRIMS-PARAMETERS.md and the header comment in
 * include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE verbs (marker test, surface-face test, clarity /
 * fog-density formulas, untortured-box and yaw-only tests, the
 * description parser, the face-0 reads, the DEFAULT_WATER filler,
 * and the description-over-EEP resolution) are computed by the
 * stub FOR REAL and are checked against the trunk's vectors
 * verbatim (WaterPrimRenderTest.kt 13/13 + WaterPrim.kt parser
 * rules). The session verb (plan_for) and the tracker verbs fail
 * honestly (LP_NOT_LINKED / NULL / -1) with the usual echoes —
 * an echo, never a live mesh, scene graph, or EEP sync. The
 * trunk's surface/level/bounds vectors (box top face 0, level
 * 30.5, yaw-AABB, pitch-not-finite, cylinder, flat-wide box)
 * are recorded as real-.so expectations in the parameters doc,
 * not computed here: the mesh supply (LlMesh->PrimMesh) has not
 * landed, so no mesh ever reaches plan_for through this surface.
 *
 * Traps this harness pins (do not "fix" them): the surface test
 * is STRICTLY z > 0.5 (exactly 0.5 is not a surface face); the
 * clarity floor is 0.05 (alpha 1 and alpha 0.998 both land
 * there); the parser clamps every value to the spec's ranges
 * and ignores unknown tokens and the removed c/f/t/q keys; a
 * zero UUID is rejected as a bad normal-map value, like
 * garbage; wind rotation wraps mod 360 into [0,360); later
 * tokens win; the displacer cut stays whatever it was on a bad
 * `x` value; description tokens never invent a setting — a
 * field left out stays null and falls back to EEP.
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

/* Parse and require LP_OK; returns 1 on success. */
static int parse_ok(const char* desc, LpWaterPrimSettings* s) {
    return lp_water_prim_parse_description(desc, s) == LP_OK;
}

int main() {
    LpWaterPrimSettings s;
    LpPrimParams p;
    LpWaterPrimEepWater eep;
    LpWaterPrimParams rp;
    float rgb[3];
    float q[4];

    /* P1 — marker detection (WaterPrim.isWaterMarker: trimmed
     * text is exactly one U+2800, the 3 UTF-8 bytes E2 80 80). */
    check("marker: single U+2800 is water",
          lp_water_prim_is_marker("\xE2\x80\x80") == 1);
    check("marker: spaces around the marker still water",
          lp_water_prim_is_marker("  \xE2\x80\x80  ") == 1);
    check("marker: tab/newline around the marker still water",
          lp_water_prim_is_marker("\t\xE2\x80\x80\n") == 1);
    check("marker: NULL is not water",
          lp_water_prim_is_marker(nullptr) == 0);
    check("marker: empty is not water",
          lp_water_prim_is_marker("") == 0);
    check("marker: spaces only is not water",
          lp_water_prim_is_marker("   ") == 0);
    check("marker: plain letter is not water",
          lp_water_prim_is_marker("a") == 0);
    check("marker: two markers is not water",
          lp_water_prim_is_marker("\xE2\x80\x80\xE2\x80\x80") == 0);
    check("marker: marker plus letter is not water",
          lp_water_prim_is_marker("\xE2\x80\x80x") == 0);
    check("marker: letter plus marker is not water",
          lp_water_prim_is_marker("x\xE2\x80\x80") == 0);
    check("marker: truncated UTF-8 (first two bytes) is not water",
          lp_water_prim_is_marker("\xE2\x80") == 0);
    check("marker: different braille cell U+2801 is not water",
          lp_water_prim_is_marker("\xE2\x80\x81") == 0);

    /* P2 — surface-face test (isSurfaceFace: z > 0.5, strict). */
    check("surface: z 1.0 is a surface face",
          lp_water_prim_is_surface_face(1.0f) == 1);
    check("surface: z 0.5001 is a surface face",
          lp_water_prim_is_surface_face(0.5001f) == 1);
    check("surface: z exactly 0.5 is NOT a surface face",
          lp_water_prim_is_surface_face(0.5f) == 0);
    check("surface: z 0.0 is not a surface face",
          lp_water_prim_is_surface_face(0.0f) == 0);
    check("surface: z -1.0 is not a surface face",
          lp_water_prim_is_surface_face(-1.0f) == 0);
    check("surface: NaN is not a surface face",
          lp_water_prim_is_surface_face(std::nanf("")) == 0);

    /* P3 — clarity from face alpha: max((25-25a)/2, 0.05). */
    check("clarity: alpha 0 (clear) -> 12.5",
          feq(lp_water_prim_clarity_from_face_alpha(0.0f), 12.5f, 1e-4f));
    check("clarity: alpha 0.5 -> 6.25",
          feq(lp_water_prim_clarity_from_face_alpha(0.5f), 6.25f, 1e-4f));
    check("clarity: alpha 0.96 -> 0.5",
          feq(lp_water_prim_clarity_from_face_alpha(0.96f), 0.5f, 1e-4f));
    check("clarity: alpha 1 (opaque) -> floor 0.05",
          feq(lp_water_prim_clarity_from_face_alpha(1.0f), 0.05f, 1e-4f));
    check("clarity: alpha 0.998 hits the 0.05 floor",
          feq(lp_water_prim_clarity_from_face_alpha(0.998f), 0.05f, 1e-4f));
    check("clarity: alpha 2 clamps to 1 -> floor 0.05",
          feq(lp_water_prim_clarity_from_face_alpha(2.0f), 0.05f, 1e-4f));
    check("clarity: alpha -1 clamps to 0 -> 12.5",
          feq(lp_water_prim_clarity_from_face_alpha(-1.0f), 12.5f, 1e-4f));

    /* P4 — fog density from clarity: -1 / (clarity * ln 0.98). */
    check("fog density: clarity 0.05 -> 989.97",
          feq(lp_water_prim_fog_density_from_clarity(0.05f), 989.97f, 0.05f));
    check("fog density: clarity 12.5 -> 3.9599",
          feq(lp_water_prim_fog_density_from_clarity(12.5f), 3.9599f, 0.001f));
    check("fog density: clarity 2.5 -> 19.799",
          feq(lp_water_prim_fog_density_from_clarity(2.5f), 19.799f, 0.01f));
    check("fog density: clarity 0 clamps to the 0.05 floor",
          feq(lp_water_prim_fog_density_from_clarity(0.0f), 989.97f, 0.05f));
    check("fog density: negative clarity clamps to the floor",
          feq(lp_water_prim_fog_density_from_clarity(-3.0f), 989.97f, 0.05f));

    /* P5 — untortured box (trunk vectors: default is untortured;
     * twist / taper / hollow / profileCurve 0 / pathCurve 0x20
     * each break it). */
    check("untortured: defaults are untortured",
          lp_water_prim_default_prim_params(&p) == LP_OK &&
          lp_water_prim_is_untortured_box(&p) == 1);
    check("untortured: NULL params is not untortured",
          lp_water_prim_is_untortured_box(nullptr) == 0);
    lp_water_prim_default_prim_params(&p);
    p.twist = 0.5f;
    check("untortured: twist 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.taper_x = 0.5f;
    check("untortured: taperX 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.profile_hollow = 0.5f;
    check("untortured: profileHollow 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.profile_curve = 0;
    check("untortured: profileCurve 0 (cylinder) breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.path_curve = 0x20;
    check("untortured: pathCurve 0x20 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.path_begin = 0.5f;
    check("untortured: pathBegin 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.revolutions = 2.0f;
    check("untortured: revolutions 2 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.shear_x = 0.5f;
    check("untortured: shearX 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.skew = 0.5f;
    check("untortured: skew 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);
    lp_water_prim_default_prim_params(&p);
    p.profile_end = 0.5f;
    check("untortured: profileEnd 0.5 breaks it",
          lp_water_prim_is_untortured_box(&p) == 0);

    /* P6 — yaw-only (identity and 45 deg about Z pass; x or y
     * 0.1 in the quat fails; epsilon is 1e-4). */
    q[0] = 0.0f; q[1] = 0.0f; q[2] = 0.0f; q[3] = 1.0f;
    check("yaw-only: identity passes",
          lp_water_prim_is_yaw_only(q) == 1);
    /* Quat.aroundZ(PI/4): (0, 0, sin(PI/8), cos(PI/8)). */
    q[0] = 0.0f; q[1] = 0.0f; q[2] = 0.38268343f; q[3] = 0.92387953f;
    check("yaw-only: 45 deg about Z passes",
          lp_water_prim_is_yaw_only(q) == 1);
    q[0] = 0.1f; q[1] = 0.0f; q[2] = 0.0f; q[3] = 0.995f;
    check("yaw-only: x 0.1 fails",
          lp_water_prim_is_yaw_only(q) == 0);
    q[0] = 0.0f; q[1] = 0.1f; q[2] = 0.0f; q[3] = 0.995f;
    check("yaw-only: y 0.1 fails",
          lp_water_prim_is_yaw_only(q) == 0);
    q[0] = 0.00001f; q[1] = 0.0f; q[2] = 0.0f; q[3] = 1.0f;
    check("yaw-only: x 1e-5 (below epsilon) passes",
          lp_water_prim_is_yaw_only(q) == 1);
    q[0] = 0.001f; q[1] = 0.0f; q[2] = 0.0f; q[3] = 1.0f;
    check("yaw-only: x 1e-3 (above epsilon) fails",
          lp_water_prim_is_yaw_only(q) == 0);
    check("yaw-only: NULL quat fails",
          lp_water_prim_is_yaw_only(nullptr) == 0);

    /* P7 — description parser (WaterPrim.parseDescription).
     * Empty description: plain water, all nulls, not a
     * displacer, cut BOTH. */
    check("parser: empty description is plain water",
          parse_ok("", &s) && s.is_displacer == 0 &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH &&
          s.has_wake_strength == 0 && s.has_caustics == 0 &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_NONE);
    check("parser: blank-only description is plain water",
          parse_ok("   \t\n ", &s) && s.is_displacer == 0 &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH);
    check("parser: NULL description is an error",
          lp_water_prim_parse_description(nullptr, &s) == LP_INVALID_ARGUMENT);
    check("parser: NULL out is an error",
          lp_water_prim_parse_description("d", nullptr) == LP_INVALID_ARGUMENT);
    /* Displacers (trunk vectors). */
    check("parser: bare 'd' is a displacer, cut BOTH, no wake",
          parse_ok("d", &s) && s.is_displacer == 1 &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH &&
          s.has_wake_strength == 0);
    check("parser: 'd xp k2.5' is PRIMS with wake 2.5",
          parse_ok("d xp k2.5", &s) && s.is_displacer == 1 &&
          s.displacer_cut == LP_WATER_PRIM_CUT_PRIMS &&
          s.has_wake_strength == 1 &&
          feq(s.wake_strength, 2.5f, 1e-4f));
    check("parser: 'd xr' cuts region water",
          parse_ok("d xr", &s) &&
          s.displacer_cut == LP_WATER_PRIM_CUT_REGION);
    check("parser: 'd xrp' cuts both",
          parse_ok("d xrp", &s) &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH);
    check("parser: 'd x0' cuts neither",
          parse_ok("d x0", &s) &&
          s.displacer_cut == LP_WATER_PRIM_CUT_NONE);
    check("parser: bad cut 'xq' is ignored, cut stays BOTH",
          parse_ok("d xq", &s) &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH);
    check("parser: 'd' mid-string still marks a displacer",
          parse_ok("w1,2 d", &s) && s.is_displacer == 1 &&
          s.has_large_wave_direction == 1);
    /* Clamps. */
    check("parser: wake k99 clamps to 10",
          parse_ok("k99", &s) && s.has_wake_strength == 1 &&
          feq(s.wake_strength, 10.0f, 1e-4f));
    check("parser: wake k-1 clamps to 0",
          parse_ok("k-1", &s) &&
          feq(s.wake_strength, 0.0f, 1e-4f));
    check("parser: fog modifier u25 clamps to 20",
          parse_ok("u25", &s) && s.has_underwater_fog_modifier == 1 &&
          feq(s.underwater_fog_modifier, 20.0f, 1e-4f));
    check("parser: wavelet scale n11,2,3 clamps first to 10",
          parse_ok("n11,2,3", &s) && s.has_wavelet_normal_scale == 1 &&
          feq(s.wavelet_normal_scale[0], 10.0f, 1e-4f) &&
          feq(s.wavelet_normal_scale[1], 2.0f, 1e-4f) &&
          feq(s.wavelet_normal_scale[2], 3.0f, 1e-4f));
    check("parser: large wave w25,0 clamps first to 20",
          parse_ok("w25,0", &s) && s.has_large_wave_direction == 1 &&
          feq(s.large_wave_direction[0], 20.0f, 1e-4f));
    check("parser: large wave w-25,0 clamps first to -20",
          parse_ok("w-25,0", &s) &&
          feq(s.large_wave_direction[0], -20.0f, 1e-4f));
    check("parser: fresnel r2,0.5 clamps first to 1",
          parse_ok("r2,0.5", &s) && s.has_fresnel == 1 &&
          feq(s.fresnel[0], 1.0f, 1e-4f) &&
          feq(s.fresnel[1], 0.5f, 1e-4f));
    check("parser: refraction above a9 clamps to 3",
          parse_ok("a9", &s) && s.has_refraction_above == 1 &&
          feq(s.refraction_above, 3.0f, 1e-4f));
    check("parser: blur l0.7 clamps to 0.5",
          parse_ok("l0.7", &s) && s.has_blur_multiplier == 1 &&
          feq(s.blur_multiplier, 0.5f, 1e-4f));
    check("parser: blur l-0.7 clamps to -0.5",
          parse_ok("l-0.7", &s) &&
          feq(s.blur_multiplier, -0.5f, 1e-4f));
    check("parser: depth D0.05 clamps to 0.1",
          parse_ok("D0.05", &s) && s.has_refraction_depth == 1 &&
          feq(s.refraction_depth, 0.1f, 1e-4f));
    check("parser: depth D99 clamps to 50",
          parse_ok("D99", &s) &&
          feq(s.refraction_depth, 50.0f, 1e-4f));
    check("parser: wind speed W0.05 clamps to 0.1",
          parse_ok("W0.05", &s) && s.has_wind_speed == 1 &&
          feq(s.wind_speed, 0.1f, 1e-4f));
    /* Wind rotation wraps mod 360 into [0,360). */
    check("parser: wind rotation O370 wraps to 10",
          parse_ok("O370", &s) && s.has_wind_rotation == 1 &&
          feq(s.wind_rotation, 10.0f, 1e-4f));
    check("parser: wind rotation O-10 wraps to 350",
          parse_ok("O-10", &s) &&
          feq(s.wind_rotation, 350.0f, 1e-4f));
    check("parser: wind rotation O720 wraps to 0",
          parse_ok("O720", &s) &&
          feq(s.wind_rotation, 0.0f, 1e-4f));
    /* UUIDs, refraction mode, bools. */
    check("parser: normal map m<default-uuid> is kept",
          parse_ok("m822ded49-9a6c-f61c-cb89-6df54f42cdf4", &s) &&
          s.has_normal_map_id == 1 &&
          std::strcmp(s.normal_map_id,
                      "822ded49-9a6c-f61c-cb89-6df54f42cdf4") == 0);
    check("parser: zero UUID normal map is rejected",
          parse_ok("m00000000-0000-0000-0000-000000000000", &s) &&
          s.has_normal_map_id == 0);
    check("parser: garbage UUID normal map is rejected",
          parse_ok("mgarbage", &s) && s.has_normal_map_id == 0);
    check("parser: refraction mode Ri is IOR",
          parse_ok("Ri", &s) &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_IOR);
    check("parser: refraction mode Rs is SIMPLE",
          parse_ok("Rs", &s) &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_SIMPLE);
    check("parser: bad refraction mode Rx stays NONE",
          parse_ok("Rx", &s) &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_NONE);
    check("parser: V1/Y1/U0 set the renderer flags",
          parse_ok("V1 Y1 U0", &s) &&
          s.has_volumetric_lighting == 1 && s.volumetric_lighting == 1 &&
          s.has_dynamic_waves == 1 && s.dynamic_waves == 1 &&
          s.has_underwater_effect == 1 && s.underwater_effect == 0);
    check("parser: V2 is a bad bool and is ignored",
          parse_ok("V2", &s) && s.has_volumetric_lighting == 0);
    /* Unknown / removed keys, bad values, later-wins. */
    check("parser: unknown key z9 is ignored",
          parse_ok("z9", &s) && s.is_displacer == 0 &&
          s.has_wake_strength == 0);
    check("parser: removed keys c/f/t/q are ignored",
          parse_ok("c1.0 f0.5 t2 q3", &s) && s.is_displacer == 0 &&
          s.has_wake_strength == 0 && s.has_caustics == 0);
    check("parser: bad float kabc is ignored",
          parse_ok("kabc", &s) && s.has_wake_strength == 0);
    check("parser: bare key k with no value is ignored",
          parse_ok("k", &s) && s.has_wake_strength == 0);
    check("parser: short vector w1 is ignored (needs 2)",
          parse_ok("w1", &s) && s.has_large_wave_direction == 0);
    check("parser: short vector n1,2 is ignored (needs 3)",
          parse_ok("n1,2", &s) && s.has_wavelet_normal_scale == 0);
    check("parser: later token wins for the same key",
          parse_ok("k1 k3", &s) && s.has_wake_strength == 1 &&
          feq(s.wake_strength, 3.0f, 1e-4f));
    check("parser: hex float 0x10 is rejected, not 16",
          parse_ok("k0x10", &s) && s.has_wake_strength == 0);
    check("parser: full override vector parses every field",
          parse_ok("w0.5,-0.3 v1.2,0.8 a0.04 b0.2 C1.5 Ri D2.5", &s) &&
          feq(s.large_wave_direction[0], 0.5f, 1e-4f) &&
          feq(s.large_wave_direction[1], -0.3f, 1e-4f) &&
          feq(s.small_wave_direction[0], 1.2f, 1e-4f) &&
          feq(s.small_wave_direction[1], 0.8f, 1e-4f) &&
          feq(s.refraction_above, 0.04f, 1e-4f) &&
          feq(s.refraction_below, 0.2f, 1e-4f) &&
          feq(s.caustics, 1.5f, 1e-4f) &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_IOR &&
          feq(s.refraction_depth, 2.5f, 1e-4f));

    /* P8 — face-0 colour / clarity reads. */
    {
        float rgba[4] = {0.2f, 0.4f, 0.6f, 0.8f};
        check("face0: entry rgb passes through",
              lp_water_prim_face_zero_rgb(rgba, 1, rgb) == LP_OK &&
              feq(rgb[0], 0.2f, 1e-4f) && feq(rgb[1], 0.4f, 1e-4f) &&
              feq(rgb[2], 0.6f, 1e-4f));
        check("face0: no entry is white",
              lp_water_prim_face_zero_rgb(rgba, 0, rgb) == LP_OK &&
              feq(rgb[0], 1.0f, 1e-4f) && feq(rgb[1], 1.0f, 1e-4f) &&
              feq(rgb[2], 1.0f, 1e-4f));
        check("face0: NULL rgb is an error",
              lp_water_prim_face_zero_rgb(rgba, 1, nullptr) == LP_INVALID_ARGUMENT);
        check("face0: NULL rgba with entry is an error",
              lp_water_prim_face_zero_rgb(nullptr, 1, rgb) == LP_INVALID_ARGUMENT);
        check("face0: clarity from entry alpha 0.8 is 2.5",
              feq(lp_water_prim_clarity_from_entry(rgba, 1), 2.5f, 1e-4f));
        check("face0: clarity with no entry is the 0.05 floor",
              feq(lp_water_prim_clarity_from_entry(rgba, 0), 0.05f, 1e-4f));
    }

    /* P9 — DEFAULT_WATER filler + description-over-EEP
     * resolution (trunk vectors: empty description falls back
     * to EEP; the override vector wins where present). */
    check("default eep: Env.DEFAULT_WATER values pinned",
          lp_water_prim_default_eep_water(&eep) == LP_OK &&
          feq((float)eep.fog_mod, 0.25f, 1e-4f) &&
          feq((float)eep.fresnel_scale, 0.3999f, 1e-4f) &&
          feq((float)eep.fresnel_offset, 0.5f, 1e-4f) &&
          feq((float)eep.scale_above, 0.0299f, 1e-4f) &&
          feq((float)eep.scale_below, 0.2f, 1e-4f) &&
          feq((float)eep.blur_multiplier, 0.04f, 1e-4f) &&
          feq(eep.normal_scale[0], 1.75f, 1e-4f) &&
          feq(eep.wave1_direction[0], 1.04999f, 1e-4f) &&
          feq(eep.wave1_direction[1], -0.42f, 1e-4f) &&
          feq(eep.wave2_direction[0], 1.10999f, 1e-4f) &&
          feq(eep.wave2_direction[1], -1.16f, 1e-4f) &&
          std::strcmp(eep.normal_map_id,
                      "822ded49-9a6c-f61c-cb89-6df54f42cdf4") == 0);
    check("default eep: NULL out is an error",
          lp_water_prim_default_eep_water(nullptr) == LP_INVALID_ARGUMENT);
    check("default settings: plain water, cut BOTH, all null",
          lp_water_prim_default_settings(&s) == LP_OK &&
          s.is_displacer == 0 &&
          s.displacer_cut == LP_WATER_PRIM_CUT_BOTH &&
          s.has_wake_strength == 0 && s.has_caustics == 0 &&
          s.refraction_mode == LP_WATER_PRIM_REFRACTION_NONE);
    {
        /* Empty description vs DEFAULT_WATER, no face-0 entry. */
        lp_water_prim_default_settings(&s);
        lp_water_prim_default_eep_water(&eep);
        check("resolve: empty description falls back to EEP",
              lp_water_prim_resolve_params(&s, &eep, nullptr, 0, &rp) == LP_OK &&
              feq(rp.colour[0], 1.0f, 1e-4f) &&
              feq(rp.colour[1], 1.0f, 1e-4f) &&
              feq(rp.colour[2], 1.0f, 1e-4f) &&
              feq(rp.clarity, 0.05f, 1e-4f) &&
              feq(rp.fog_density, 989.97f, 0.05f) &&
              feq(rp.fog_modifier, 0.25f, 1e-4f) &&
              feq(rp.fresnel_scale, 0.3999f, 1e-4f) &&
              feq(rp.fresnel_offset, 0.5f, 1e-4f) &&
              feq(rp.refraction_above, 0.0299f, 1e-4f) &&
              feq(rp.refraction_below, 0.2f, 1e-4f) &&
              feq(rp.blur_multiplier, 0.04f, 1e-4f) &&
              std::strcmp(rp.normal_map_id,
                          "822ded49-9a6c-f61c-cb89-6df54f42cdf4") == 0 &&
              feq(rp.wavelet_normal_scale[0], 1.75f, 1e-4f) &&
              feq(rp.large_wave_direction[0], 1.04999f, 1e-4f) &&
              feq(rp.small_wave_direction[0], 1.10999f, 1e-4f) &&
              rp.refraction_mode == LP_WATER_PRIM_REFRACTION_NONE &&
              rp.has_wind_speed == 0);
        /* Trunk override vector vs DEFAULT_WATER. */
        parse_ok("w0.5,-0.3 v1.2,0.8 a0.04 b0.2 C1.5 Ri D2.5", &s);
        check("resolve: description overrides EEP where present",
              lp_water_prim_resolve_params(&s, &eep, nullptr, 0, &rp) == LP_OK &&
              feq(rp.large_wave_direction[0], 0.5f, 1e-4f) &&
              feq(rp.large_wave_direction[1], -0.3f, 1e-4f) &&
              feq(rp.small_wave_direction[0], 1.2f, 1e-4f) &&
              feq(rp.small_wave_direction[1], 0.8f, 1e-4f) &&
              feq(rp.refraction_above, 0.04f, 1e-4f) &&
              feq(rp.refraction_below, 0.2f, 1e-4f) &&
              feq(rp.caustics, 1.5f, 1e-4f) && rp.has_caustics == 1 &&
              rp.refraction_mode == LP_WATER_PRIM_REFRACTION_IOR &&
              feq(rp.refraction_depth, 2.5f, 1e-4f) &&
              rp.has_refraction_depth == 1 &&
              feq(rp.fog_modifier, 0.25f, 1e-4f) &&
              feq(rp.fresnel_scale, 0.3999f, 1e-4f));
        /* Face-0 entry drives colour + clarity + fog density. */
        float rgba[4] = {0.2f, 0.4f, 0.6f, 0.8f};
        lp_water_prim_default_settings(&s);
        check("resolve: face-0 entry drives colour/clarity/fog",
              lp_water_prim_resolve_params(&s, &eep, rgba, 1, &rp) == LP_OK &&
              feq(rp.colour[0], 0.2f, 1e-4f) &&
              feq(rp.colour[1], 0.4f, 1e-4f) &&
              feq(rp.colour[2], 0.6f, 1e-4f) &&
              feq(rp.clarity, 2.5f, 1e-4f) &&
              feq(rp.fog_density, 19.799f, 0.01f));
        check("resolve: NULL settings is an error",
              lp_water_prim_resolve_params(nullptr, &eep, nullptr, 0, &rp) ==
                  LP_INVALID_ARGUMENT);
        check("resolve: NULL eep is an error",
              lp_water_prim_resolve_params(&s, nullptr, nullptr, 0, &rp) ==
                  LP_INVALID_ARGUMENT);
        check("resolve: NULL out is an error",
              lp_water_prim_resolve_params(&s, &eep, nullptr, 0, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("resolve: NULL rgba with face0 set is an error",
              lp_water_prim_resolve_params(&s, &eep, nullptr, 1, &rp) ==
                  LP_INVALID_ARGUMENT);
    }

    /* P10 — plan_for is a session verb: LP_NOT_LINKED, and the
     * out plan is left untouched (sentinel survives). */
    {
        LpWaterPrimPlan plan;
        std::memset(&plan, 0, sizeof(plan));
        plan.water_level = -12345.0f;
        plan.kind = LP_WATER_PRIM_NOT_WATER;
        float scale[3] = {2.0f, 4.0f, 1.0f};
        float pos[3] = {10.0f, 20.0f, 30.0f};
        float rot[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        lp_water_prim_default_settings(&s);
        lp_water_prim_default_prim_params(&p);
        lp_water_prim_default_eep_water(&eep);
        check("plan: plan_for fails honestly as LP_NOT_LINKED",
              lp_water_prim_plan_for("11111111-2222-3333-4444-555555555555",
                                     nullptr, &p, &s, &eep, nullptr, 0,
                                     0, 0, scale, pos, rot,
                                     &plan) == LP_NOT_LINKED);
        check("plan: out plan is untouched by the stub",
              plan.water_level == -12345.0f &&
              plan.kind == LP_WATER_PRIM_NOT_WATER);
        check("plan: all-NULL call still fails honestly",
              lp_water_prim_plan_for(nullptr, nullptr, nullptr, nullptr,
                                     nullptr, nullptr, 0, 0, 0, nullptr,
                                     nullptr, nullptr,
                                     &plan) == LP_NOT_LINKED);
    }

    /* P11 — tracker: create returns NULL, verbs fail honestly. */
    {
        LpWaterPrimTracker* t = lp_water_prim_tracker_create();
        check("tracker: create returns NULL until the export lands",
              t == nullptr);
        check("tracker: note returns -1",
              lp_water_prim_tracker_note(
                  t, "11111111-2222-3333-4444-555555555555", 1, 1) == -1);
        check("tracker: is_marked returns -1",
              lp_water_prim_tracker_is_marked(
                  t, "11111111-2222-3333-4444-555555555555") == -1);
        check("tracker: marked_count returns -1",
              lp_water_prim_tracker_marked_count(t) == -1);
        check("tracker: mark_fetched fails honestly",
              lp_water_prim_tracker_mark_fetched(
                  t, "11111111-2222-3333-4444-555555555555") == LP_NOT_LINKED);
        const char* known[1] = {"11111111-2222-3333-4444-555555555555"};
        check("tracker: prune fails honestly",
              lp_water_prim_tracker_prune(t, known, 1) == LP_NOT_LINKED);
        check("tracker: clear fails honestly",
              lp_water_prim_tracker_clear(t) == LP_NOT_LINKED);
        lp_water_prim_tracker_destroy(t); /* no-op on NULL */
        check("tracker: destroy(NULL) does not crash", 1);
    }

    if (failures == 0) {
        std::printf("water_prim_harness: all checks passed\n");
    } else {
        std::printf("water_prim_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
