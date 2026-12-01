/*
 * water_glint_harness — non-Qt check of the linkpoint-base
 * C ABI PBR water-glint + underwater-variant surface (design
 * section 6, water bullet; E-4 remainder; mirror cycle 37,
 * Dec 1, 2026: PBR glint + gUnderWaterProgram surface variant,
 * LANDED in Kaleaon/Linkpoint-Android remote main 95f6a0fc,
 * sessions 249/250 — WaterGlint.kt, DynamicCubemap.levelsFor,
 * water.mat GGX pbrPunctual + probe-mip textureLod,
 * underwater.mat, EnvironmentRenderer material swap).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_water_glint_* / lp_water_underwater_* declaration
 * in include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android trunk
 * (read-only, do not modify it):
 *   core/.../env/WaterGlint.kt — glintRoughness, probeLod,
 *     waterSpecular, punctualNormal, pbrPunctualSpec
 *     (ROUGHNESS_FLOOR 8/255)
 *   core/.../WaterGlintTest.kt — 11 tests, reproduced below with
 *     the same test names in the check labels (G1-G9) and the same
 *     goldens (the trunk's deltas: 1e-12 exact, 1e-4 / 1e-6 /
 *     0.01 as the test states them)
 *   core/.../env/DynamicCubemap.kt — levelsFor(size) = log2(size)+1
 *   materials/water.mat — GGX pbrPunctual (uRoughness /
 *     uReflectionLod / uSpecular), textureLod env-map sample
 *   app/.../WaterGlintMaterialTest.kt — 5 tests (uniforms, no
 *     fixed exponent, GGX terms, distance-flattened normal,
 *     probe lod)
 *   materials/underwater.mat — the stripped gUnderWaterProgram
 *     variant (refracted fog colour + WaterFog fog term, no
 *     reflection / glint / fresnel / sample)
 *   app/.../WaterUnderwaterMaterialTest.kt — 4 tests (unlit +
 *     transparent, fog uniforms, fog term, stripped)
 *   app/.../viewer/world/EnvironmentRenderer.kt — per-sync glint
 *     bind + underwater uniforms ride every sync + the
 *     material-instance swap when the eye crosses the plane
 *
 * The PURE functions (roughness, probe_lod, cubemap_levels,
 * specular, punctual_normal, punctual_spec, the two resolvers)
 * are computed by the stub — pure math over their inputs, the same
 * standing as the lp_water_fog_* pure functions — so the harness
 * checks the Android goldens against them. There is NO session
 * function in this section (D-GLINT-L1): the per-sync values are
 * resolved and the per-frame push + the material swap are
 * shell-side material-instance state. The material-presence
 * vectors (WaterGlintMaterialTest 5 tests +
 * WaterUnderwaterMaterialTest 4 tests +
 * WaterReflectionEnvTest's textureLod / punctual pins) are
 * contract statements about the .mat sources, not runtime checks
 * — Linux ships no .mat files, so the harness does not probe
 * them; they are recorded in
 * docs/E4-GLINT-UNDERWATER-PARAMETERS.md section 6 and verified
 * by reading the trunk sources at 95f6a0fc, not probed here. A
 * caller that mistakes the stub's glint for live water rendering
 * is still wrong about every pixel: no cubemap is ever sampled,
 * no material instance is ever bound, and no eye ever crosses
 * the plane through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with the camera driven above and below
 * the region water height (default 20):
 *   L1 glint leg: the sun glint over the water reads the G6/G7
 *     goldens at roughness 0.08 (default blurMultiplier 0.04);
 *     roughening the water (blurMultiplier 0.5) saturates the
 *     roughness at 1.0 and the probe lod at 6.
 *   L2 probe-mip leg: the reflection sharpens as the roughness
 *     falls (lod 0 at roughness 0, lod 6 at roughness 1).
 *   L3 underwater-swap leg: the eye crossing the plane swaps the
 *     water entity to the underwater variant (fog colour
 *     dominates, nearly opaque); crossing back restores the water
 *     variant; the underwater uniforms track the live fog state
 *     every sync.
 *
 * Traps this harness pins (do not "fix" them): there is NO
 * Blinn-Phong exponent anywhere in the water path — the old
 * pow(..., 220) * 3.0 placeholder is gone; the roughness is
 * TWICE the blurMultiplier, clamped to [0, 1] (the viewer bind
 * has no upper clamp — the trunk's clamp is the recorded
 * deviation); the probe lod is roughness * (levels - 1), not
 * roughness * levels; the specular is the NORMALISED light
 * colour scaled by 1.5 + 6 * ground_proj_sq (1.5x overhead,
 * 7.5x at the horizon); zero light stays zero; the punctual
 * term is clamped to 10; the roughness floor is 8/255; the
 * flattening knee is 32 m (the viewer's max(dist, 5.0) clamp
 * does not affect the factor); the underwater variant samples
 * NOTHING — no env map, no normal map, no texture() call at all.
 */
#include <cmath>
#include <cstdint>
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

static int near_double(double a, double b, double tol) {
    double d = a - b;
    if (d < 0) d = -d;
    return d <= tol;
}

static int near_vec3(const double a[3], const double b[3], double tol) {
    return near_double(a[0], b[0], tol) &&
           near_double(a[1], b[1], tol) &&
           near_double(a[2], b[2], tol);
}

int main() {
    /* ---- Pinned constants ---- */
    check("roughness floor is 8/255",
          near_double(LP_WATER_GLINT_ROUGHNESS_FLOOR, 8.0 / 255.0, 1e-15));
    check("punctual clamp is 10.0",
          near_double(LP_WATER_GLINT_PUNCTUAL_CLAMP, 10.0, 0.0));
    check("default blurMultiplier is 0.04",
          near_double(LP_WATER_GLINT_DEFAULT_BLUR, 0.04, 0.0));
    check("cubemap base size is 64",
          LP_WATER_GLINT_CUBEMAP_BASE_SIZE == 64);
    check("cubemap levels are 7",
          LP_WATER_GLINT_CUBEMAP_LEVELS == 7);
    check("flatten distance is 32.0",
          near_double(LP_WATER_GLINT_FLATTEN_DISTANCE, 32.0, 0.0));

    /* ---- G1 roughnessIsTwiceTheSetting ---- */
    check("roughness(0.04) is 0.08 (the default water setting)",
          near_double(lp_water_glint_roughness(0.04), 0.08, 1e-12));
    check("roughness(0.0) is 0.0",
          near_double(lp_water_glint_roughness(0.0), 0.0, 1e-12));
    check("roughness(0.5) saturates at 1.0",
          near_double(lp_water_glint_roughness(0.5), 1.0, 1e-12));

    /* ---- G2 roughnessClampsNegativeAndAboveOne ---- */
    check("roughness(-1.0) clamps to 0.0",
          near_double(lp_water_glint_roughness(-1.0), 0.0, 1e-12));
    check("roughness(0.6) clamps to 1.0",
          near_double(lp_water_glint_roughness(0.6), 1.0, 1e-12));
    check("roughness(2.0) clamps to 1.0",
          near_double(lp_water_glint_roughness(2.0), 1.0, 1e-12));

    /* ---- G3 probeLodIsRoughnessTimesMaxLevel ---- */
    check("cubemap levels for 64 is 7",
          lp_water_glint_cubemap_levels(64) == 7);
    check("cubemap levels for 1 is 1",
          lp_water_glint_cubemap_levels(1) == 1);
    check("cubemap levels for 32 is 6",
          lp_water_glint_cubemap_levels(32) == 6);
    check("cubemap levels for 128 is 8",
          lp_water_glint_cubemap_levels(128) == 8);
    check("cubemap levels for 0 is -1 (D-GLINT-L5)",
          lp_water_glint_cubemap_levels(0) == -1);
    check("cubemap levels for 3 is -1 (not a power of two)",
          lp_water_glint_cubemap_levels(3) == -1);
    check("cubemap levels for 63 is -1 (not a power of two)",
          lp_water_glint_cubemap_levels(63) == -1);
    check("probeLod(0.08, 7) is 0.48",
          near_double(lp_water_glint_probe_lod(0.08, 7), 0.48, 1e-12));
    check("probeLod(0.0, 7) is 0.0",
          near_double(lp_water_glint_probe_lod(0.0, 7), 0.0, 1e-12));
    check("probeLod(1.0, 7) is 6.0",
          near_double(lp_water_glint_probe_lod(1.0, 7), 6.0, 1e-12));
    check("probeLod(0.5, 1) is 0.0 (single level has no mip)",
          near_double(lp_water_glint_probe_lod(0.5, 1), 0.0, 1e-12));
    check("probeLod with levels 0 is -1.0 (D-GLINT-L5)",
          near_double(lp_water_glint_probe_lod(0.5, 0), -1.0, 0.0));

    /* ---- G4 specularIsScaledLightColour ---- */
    {
        const double sun[3] = {0.7342, 0.7815, 0.8999};
        const double overhead[3] = {0.0, 0.0, 1.0};
        const double horizon[3] = {1.0, 0.0, 0.0};
        double out[3] = {-1.0, -1.0, -1.0};
        check("waterSpecular returns 0 overhead",
              lp_water_glint_specular(sun, overhead, out) == 0);
        const double want_overhead[3] = {0.78672, 0.83740, 0.96427};
        check("waterSpecular overhead is 1.5x the normalised sun",
              near_vec3(out, want_overhead, 1e-4));
        check("waterSpecular returns 0 at the horizon",
              lp_water_glint_specular(sun, horizon, out) == 0);
        const double want_horizon[3] = {3.93360, 4.18702, 4.82137};
        check("waterSpecular at the horizon is 7.5x the normalised sun",
              near_vec3(out, want_horizon, 1e-4));
    }

    /* ---- G5 zeroLightStaysZero ---- */
    {
        const double zero[3] = {0.0, 0.0, 0.0};
        const double dir[3] = {0.0, 0.0, 1.0};
        double out[3] = {-1.0, -1.0, -1.0};
        check("waterSpecular returns 0 for zero light",
              lp_water_glint_specular(zero, dir, out) == 0);
        const double want[3] = {0.0, 0.0, 0.0};
        check("zero light stays zero",
              near_vec3(out, want, 0.0));
        check("waterSpecular NULL light returns 1",
              lp_water_glint_specular(nullptr, dir, out) == 1);
        check("waterSpecular NULL direction returns 1",
              lp_water_glint_specular(zero, nullptr, out) == 1);
        check("waterSpecular NULL out returns 1",
              lp_water_glint_specular(zero, dir, nullptr) == 1);
    }

    /* ---- G6 punctualNormalFlattensWithDistanceAtGrazing ---- */
    {
        const double n[3] = {0.6, 0.0, 0.8};
        double out[3];
        check("punctualNormal returns 0 at grazing, 64 m",
              lp_water_glint_punctual_normal(n, 64.0, 0.0, out) == 0);
        const double want[3] = {0.20953, 0.0, 0.97780};
        check("grazing at 64 m flattens by a factor of 2",
              near_vec3(out, want, 1e-4));
    }

    /* ---- G7 punctualNormalIsUnchangedOverhead ---- */
    {
        const double n[3] = {0.6, 0.0, 0.8};
        double out[3];
        check("punctualNormal returns 0 overhead, 10 m",
              lp_water_glint_punctual_normal(n, 10.0, 1.0, out) == 0);
        check("overhead the normal is untouched",
              near_vec3(out, n, 1e-12));
        check("punctualNormal NULL normal returns 1",
              lp_water_glint_punctual_normal(nullptr, 10.0, 1.0, out) == 1);
        check("punctualNormal NULL out returns 1",
              lp_water_glint_punctual_normal(n, 10.0, 1.0, nullptr) == 1);
        const double zero[3] = {0.0, 0.0, 0.0};
        /* A zero input normal degenerates ONLY overhead (viewDirZ 1,
         * vdu 1, factor 0 — nothing is added to z); at grazing the
         * flattening term adds +1 to z and the normal rescues to
         * (0,0,1), so that case must NOT fail. */
        check("punctualNormal zero-length normal overhead returns 1 (D-GLINT-L4)",
              lp_water_glint_punctual_normal(zero, 10.0, 1.0, out) == 1);
        check("punctualNormal zero-length normal at grazing rescues to +Z",
              lp_water_glint_punctual_normal(zero, 10.0, 0.0, out) == 0 &&
                  near_double(out[2], 1.0, 1e-12));
    }

    /* ---- G8 ggxSpecOverheadSmooth ---- */
    {
        const double white[3] = {1.0, 1.0, 1.0};
        const double up[3] = {0.0, 0.0, 1.0};
        double spec[3];
        double nl = -1.0;
        check("pbrPunctualSpec returns 0 overhead, smooth",
              lp_water_glint_punctual_spec(white, 0.08, up, up, up,
                                           spec, &nl) == 0);
        check("nl is 1.0 overhead", near_double(nl, 1.0, 1e-12));
        const double want[3] = {1942.8094, 1942.8094, 1942.8094};
        check("GGX peak is D/4 = 1942.81 at roughness 0.08",
              near_vec3(spec, want, 0.01));
    }

    /* ---- G9 ggxSpecRough ---- */
    {
        const double grey[3] = {0.5, 0.5, 0.5};
        const double up[3] = {0.0, 0.0, 1.0};
        double spec[3];
        double nl = -1.0;
        check("pbrPunctualSpec returns 0 at roughness 1.0",
              lp_water_glint_punctual_spec(grey, 1.0, up, up, up,
                                           spec, &nl) == 0);
        check("nl is 1.0 at roughness 1.0", near_double(nl, 1.0, 1e-12));
        const double want[3] = {0.039789, 0.039789, 0.039789};
        check("rough grey spec is 0.039789 (D = 1/pi, F = 0.5, G = 1)",
              near_vec3(spec, want, 1e-6));
    }

    /* ---- G10 ggxSpecAngled ---- */
    {
        const double spec_color[3] = {0.8, 0.7, 0.6};
        const double n[3] = {0.0, 0.0, 1.0};
        const double v[3] = {0.5, 0.0, 0.8660254};
        const double l[3] = {0.0, 0.0, 1.0};
        double spec[3];
        double nl = -1.0;
        check("pbrPunctualSpec returns 0 angled",
              lp_water_glint_punctual_spec(spec_color, 0.08, n, v, l,
                                           spec, &nl) == 0);
        check("nl is 1.0 angled (light overhead)",
              near_double(nl, 1.0, 1e-12));
        const double want[3] = {0.000670, 0.000586, 0.000503};
        check("angled spec is far off-peak",
              near_vec3(spec, want, 1e-6));
    }

    /* ---- G11 roughnessFloorApplies ---- */
    {
        const double white[3] = {1.0, 1.0, 1.0};
        const double up[3] = {0.0, 0.0, 1.0};
        double floored[3], at_floor[3];
        double nl1 = -1.0, nl2 = -1.0;
        check("pbrPunctualSpec returns 0 at roughness 0.0",
              lp_water_glint_punctual_spec(white, 0.0, up, up, up,
                                           floored, &nl1) == 0);
        check("pbrPunctualSpec returns 0 at the floor 8/255",
              lp_water_glint_punctual_spec(white, 8.0 / 255.0, up, up, up,
                                           at_floor, &nl2) == 0);
        check("roughness 0.0 floors to 8/255 (identical spec)",
              near_vec3(floored, at_floor, 1e-12) &&
                  near_double(nl1, nl2, 1e-12));
    }

    /* ---- punctual_spec guards (D-GLINT-L4) ---- */
    {
        const double white[3] = {1.0, 1.0, 1.0};
        const double up[3] = {0.0, 0.0, 1.0};
        const double down[3] = {0.0, 0.0, -1.0};
        double spec[3];
        double nl = -1.0;
        check("pbrPunctualSpec l+v zero returns 1 (D-GLINT-L4)",
              lp_water_glint_punctual_spec(white, 0.08, up, up, down,
                                           spec, &nl) == 1);
        check("pbrPunctualSpec NULL specular returns 1",
              lp_water_glint_punctual_spec(nullptr, 0.08, up, up, up,
                                           spec, &nl) == 1);
        check("pbrPunctualSpec NULL out returns 1",
              lp_water_glint_punctual_spec(white, 0.08, up, up, up,
                                           nullptr, &nl) == 1);
        check("pbrPunctualSpec NULL nl returns 1",
              lp_water_glint_punctual_spec(white, 0.08, up, up, up,
                                           spec, nullptr) == 1);
    }

    /* ---- lp_water_glint_resolve (the EnvironmentRenderer sync shape) ---- */
    {
        const double sun[3] = {0.7342, 0.7815, 0.8999};
        const double overhead[3] = {0.0, 0.0, 1.0};
        LpWaterGlint g;
        std::memset(&g, 0, sizeof(g));
        check("glint resolve returns 0",
              lp_water_glint_resolve(0.04, sun, overhead, 7, &g) == 0);
        check("resolved roughness is 0.08",
              near_double(g.roughness, 0.08, 1e-12));
        check("resolved reflection lod is 0.48",
              near_double(g.reflection_lod, 0.48, 1e-12));
        const double want[3] = {0.78672, 0.83740, 0.96427};
        check("resolved specular is the overhead WATER_SPECULAR",
              near_vec3(g.specular, want, 1e-4));
        check("glint resolve with levels 0 returns 1",
              lp_water_glint_resolve(0.04, sun, overhead, 0, &g) == 1);
        check("glint resolve NULL light returns 1",
              lp_water_glint_resolve(0.04, nullptr, overhead, 7, &g) == 1);
        check("glint resolve NULL out returns 1",
              lp_water_glint_resolve(0.04, sun, overhead, 7, nullptr) == 1);
    }

    /* ---- lp_water_underwater_resolve (the underwater sync shape) ---- */
    {
        const double fog_color[3] = {0.0156, 0.149, 0.2509};
        const double camera[3] = {10.0, 20.0, 15.0};
        const double ambient[3] = {0.1, 0.1, 0.1};
        const double light[3] = {0.7342, 0.7815, 0.8999};
        LpWaterUnderwaterParams u;
        std::memset(&u, 0, sizeof(u));
        check("underwater resolve returns 0",
              lp_water_underwater_resolve(fog_color, 1.189207, 1.176471,
                                          20.0, camera, ambient, light,
                                          &u) == 0);
        check("underwater fog colour passes through",
              near_vec3(u.fog_color, fog_color, 0.0));
        check("underwater fog density is the modified density",
              near_double(u.fog_density, 1.189207, 1e-6));
        check("underwater fog ks passes through",
              near_double(u.fog_ks, 1.176471, 1e-6));
        check("underwater water height passes through",
              near_double(u.water_height, 20.0, 0.0));
        check("underwater camera position passes through",
              near_vec3(u.camera_pos, camera, 0.0));
        check("underwater surface ambient passes through",
              near_vec3(u.surface_ambient, ambient, 0.0));
        check("underwater light colour passes through",
              near_vec3(u.light_color, light, 0.0));
        check("underwater resolve NULL fog colour returns 1",
              lp_water_underwater_resolve(nullptr, 1.0, 1.0, 20.0, camera,
                                          ambient, light, &u) == 1);
        check("underwater resolve NULL camera returns 1",
              lp_water_underwater_resolve(fog_color, 1.0, 1.0, 20.0, nullptr,
                                          ambient, light, &u) == 1);
        check("underwater resolve NULL out returns 1",
              lp_water_underwater_resolve(fog_color, 1.0, 1.0, 20.0, camera,
                                          ambient, light, nullptr) == 1);
    }

    /* ---- the swap decision reuses the cycle-32 detector (D-GLINT-L1) ---- */
    check("eye at 19.9 is under water (swap to the underwater variant)",
          lp_water_fog_camera_under_water(19.9, 20.0) == 1);
    check("eye at 20.0 is NOT under water (no swap)",
          lp_water_fog_camera_under_water(20.0, 20.0) == 0);
    check("eye at 20.1 is NOT under water (no swap)",
          lp_water_fog_camera_under_water(20.1, 20.0) == 0);

    std::printf("water_glint_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
