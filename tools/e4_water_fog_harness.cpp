/*
 * e4_water_fog_harness — non-Qt check of the linkpoint-base C ABI
 * water-fog surface (design section 6, underwater bullet; mirror
 * cycle 32): camera-under-water detection, the modified fog density,
 * waterFogKS, and the getWaterFogViewNoClip + applyWaterFogViewLinear
 * fog term, plus the per-sync parameter resolver.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_water_fog_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android trunk
 * (read-only, do not modify it):
 *   core/.../env/WaterFog.kt — cameraUnderWater,
 *     modifiedWaterFogDensity, waterFogKS, waterFogViewNoClip,
 *     applyWaterFog
 *   core/.../WaterFogTest.kt — 14 tests, reproduced below with the
 *     same test names in the check labels (T1-T14; the trunk's
 *     delta is 0.002, used here too)
 *   materials/prim_blend.mat + materials/prim_lit_mask.mat — the
 *     fog term (NoClip core + plane gate + eye terms) via per-frame
 *     Materials.refog (EnvironmentRenderer sync +
 *     WorldRenderer.syncLights); the material-presence vectors
 *     (WaterFogMaterialTest.kt, 6 tests) are contract statements
 *     about the .mat sources, not runtime checks — they are
 *     recorded in docs/E4-WATER-FOG-PARAMETERS.md section 6 and
 *     verified by grep in docs/VERIFICATION.md, not probed here
 *   app/.../UnlitSrgbTest.kt — narrowed (test-only): the unlit
 *     rule now pins exactly one srgbToLinear definition + one
 *     call on uWaterFogColor in prim_blend.mat
 *   Landing record (sessions 247/248):
 *     Linkpoint-Android remote main 06997212 (local d137723,
 *     tree dec335ab; parent 1840ac32; sessions 247/248 COMPLETE
 *     ~09:06 CST Dec 1, 2026)
 *
 * The PURE functions (camera_under_water, modified_density,
 * ks, view_no_clip, apply, resolve) are computed by the stub —
 * pure math over their inputs, the same standing as the
 * lp_material_* pure functions — so the harness checks the
 * Android goldens against them. There is NO session function in
 * this section (D-FOG-L1): the per-sync parameters are resolved
 * by lp_water_fog_resolve and the per-frame push into material
 * instances (the trunk's Materials.refog) is shell-side
 * material-instance state, so there is no session-honesty
 * section here. A caller that mistakes the stub's fog for live
 * underwater rendering is still wrong about every pixel: no
 * water settings are ever read, no material instance is ever
 * fogged, and no camera ever goes under water through this
 * surface.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with the camera driven above and
 * below the region water height (default 20):
 *   L1 detection + resolve leg: eye at 19.9 / 20.0 / 20.1
 *     against the live region water height — under-water flips
 *     strictly below; the resolver returns the modified
 *     density (2.0^0.25 underwater, 2.0 above) and ks from the
 *     live light direction.
 *   L2 term leg: a fragment below the water plane seen through
 *     the alpha-path materials (blend + masked lit) reads the
 *     T8/T9 goldens; the same fragment through the opaque lit
 *     material reads unfogged — opaque objects are fogged
 *     through the water surface, never directly. A fragment
 *     above the plane reads unchanged through either path.
 *   L3 refog leg: the camera moves while under water and the
 *     fog tracks the live eye position frame by frame — the
 *     eye terms (e0, the ray-plane entry) move with the
 *     camera, so a ~1/s sync cadence would lag them visibly.
 *
 * Traps this harness pins (do not "fix" them): under-water is
 * STRICTLY below (eyeZ == waterHeight is NOT under water);
 * the density is modified ONLY underwater AND fogMod > 0, the
 * modifier clamps to [0,10], a negative density with a
 * non-integer modifier becomes 1.0 before the pow
 * (BUG-233797/233798); ks clamps lightDir.z at 0.3, never
 * below; the path length clamps at 0.1, never below; the fog
 * applies exactly AT the plane (frag z == waterHeight is NOT
 * above it); the fog colour is linearised with the sRGB EOTF
 * (srgb_to_linear(kc.rgb), waterFogF.glsl:73) — the default
 * colour (0.0156, 0.149, 0.2509) linearises to (0.001207,
 * 0.019419, 0.051265); shoreline/depth fade is CLOSED as a
 * non-gap (SHORELINE_FADE never defined, fade = 1) — there is
 * no fade symbol; there is NO fog symbol for the opaque lit /
 * terrain / prim paths, and NO symbol for the gUnderWaterProgram
 * surface variant or the PBR glint (blurMultiplier ->
 * roughness, x2 bind) — both are pending, not landed.
 */
#include <cmath>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int neard(double got, double want, double tol) {
    return std::fabs(got - want) < tol;
}

/* The trunk test's default fog colour (0.0156, 0.149, 0.2509) and
 * water height 20.0; the trunk's delta is 0.002. */
static const double kFogColor[3] = {0.0156, 0.149, 0.2509};
static const double kH = 20.0;
static const double kDelta = 0.002;

int main() {
    std::printf("e4_water_fog_harness: E-4 water fog vs stub\n");

    std::printf("constants:\n");
    check("FOG_F is 0.98",
          neard(LP_WATER_FOG_F, 0.98, 1e-9));
    check("WATER_FOG_LIGHT_CLAMP is 0.3",
          neard(LP_WATER_FOG_LIGHT_CLAMP, 0.3, 1e-9));
    check("DEFAULT_HEIGHT is 20.0",
          neard(LP_WATER_FOG_DEFAULT_HEIGHT, 20.0, 1e-9));
    check("DEFAULT_DENSITY is 2.0",
          neard(LP_WATER_FOG_DEFAULT_DENSITY, 2.0, 1e-9));
    check("DEFAULT_FOG_MOD is 0.25",
          neard(LP_WATER_FOG_DEFAULT_FOG_MOD, 0.25, 1e-9));
    check("DEFAULT_COLOR_R is 0.0156",
          neard(LP_WATER_FOG_DEFAULT_COLOR_R, 0.0156, 1e-9));
    check("DEFAULT_COLOR_G is 0.149",
          neard(LP_WATER_FOG_DEFAULT_COLOR_G, 0.149, 1e-9));
    check("DEFAULT_COLOR_B is 0.2509",
          neard(LP_WATER_FOG_DEFAULT_COLOR_B, 0.2509, 1e-9));
    check("MIN_PATH_LENGTH is 0.1",
          neard(LP_WATER_FOG_MIN_PATH_LENGTH, 0.1, 1e-9));
    check("LIGHT_EXPONENT is 1.7",
          neard(LP_WATER_FOG_LIGHT_EXPONENT, 1.7, 1e-9));

    std::printf("T1 cameraUnderWaterIsStrictlyBelow:\n");
    check("T1 eye 19.9 is under water",
          lp_water_fog_camera_under_water(19.9, kH) == 1);
    check("T1 eye 20.0 is NOT under water",
          lp_water_fog_camera_under_water(20.0, kH) == 0);
    check("T1 eye 20.1 is NOT under water",
          lp_water_fog_camera_under_water(20.1, kH) == 0);

    std::printf("T2 modifiedDensityUnchangedAboveWater:\n");
    check("T2 (2.0, 0.25, above) is 2.0",
          neard(lp_water_fog_modified_density(2.0, 0.25, 0), 2.0, 1e-9));
    check("T2 (2.0, 0.0, under) is 2.0",
          neard(lp_water_fog_modified_density(2.0, 0.0, 1), 2.0, 1e-9));
    check("T2 (2.0, -1.0, under) is 2.0",
          neard(lp_water_fog_modified_density(2.0, -1.0, 1), 2.0, 1e-9));

    std::printf("T3 modifiedDensityIsPowUnderwater:\n");
    check("T3 (2.0, 0.25, under) is 2.0^0.25",
          neard(lp_water_fog_modified_density(2.0, 0.25, 1),
                std::pow(2.0, 0.25), 1e-9));

    std::printf("T4 modifiedDensityClampsModifierToTen:\n");
    check("T4 (2.0, 25.0, under) is 2.0^10",
          neard(lp_water_fog_modified_density(2.0, 25.0, 1),
                std::pow(2.0, 10.0), 1e-9));

    std::printf("T5 modifiedDensityNegativeDensityNonIntegerModBecomesOne:\n");
    check("T5 (-1.0, 0.5, under) is 1.0",
          neard(lp_water_fog_modified_density(-1.0, 0.5, 1), 1.0, 1e-9));

    std::printf("T6 modifiedDensityNegativeDensityIntegerModPows:\n");
    check("T6 (-2.0, 2.0, under) is 4.0",
          neard(lp_water_fog_modified_density(-2.0, 2.0, 1), 4.0, 1e-9));

    std::printf("T7 waterFogKsClampsLightDirZ:\n");
    check("T7 ks(0.85) is 1/0.85",
          neard(lp_water_fog_ks(0.85), 1.0 / 0.85, 1e-9));
    check("T7 ks(0.1) is 1/0.3",
          neard(lp_water_fog_ks(0.1), 1.0 / 0.3, 1e-9));
    check("T7 ks(-0.5) is 1/0.3",
          neard(lp_water_fog_ks(-0.5), 1.0 / 0.3, 1e-9));

    std::printf("T8 eyeAboveFragmentBelowTenMetres:\n");
    {
        const double frag[3] = {0.0, 0.0, 10.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double rgb[3] = {0.0, 0.0, 0.0};
        double alpha = 0.0;
        int rc = lp_water_fog_view_no_clip(frag, eye, kH, 2.0, 1.0,
                                           kFogColor, rgb, &alpha);
        check("T8 rc is 0", rc == 0);
        check("T8 D is 0.667608",
              neard(alpha, 0.667608, kDelta));
        check("T8 fog rgb[0] is 0.000598",
              neard(rgb[0], 0.000598, kDelta));
        check("T8 fog rgb[1] is 0.009622",
              neard(rgb[1], 0.009622, kDelta));
        check("T8 fog rgb[2] is 0.025401",
              neard(rgb[2], 0.025401, kDelta));
    }

    std::printf("T9 eyeBelowFragmentBelowFiveMetres:\n");
    {
        const double frag[3] = {0.0, 0.0, 10.0};
        const double eye[3] = {0.0, 0.0, 15.0};
        double rgb[3] = {0.0, 0.0, 0.0};
        double alpha = 0.0;
        int rc = lp_water_fog_view_no_clip(frag, eye, kH, 2.0, 1.0,
                                           kFogColor, rgb, &alpha);
        check("T9 rc is 0", rc == 0);
        check("T9 D is 0.817073",
              neard(alpha, 0.817073, kDelta));
        check("T9 fog rgb[0] is 0.000407",
              neard(rgb[0], 0.000407, kDelta));
        check("T9 fog rgb[1] is 0.006550",
              neard(rgb[1], 0.006550, kDelta));
        check("T9 fog rgb[2] is 0.017292",
              neard(rgb[2], 0.017292, kDelta));
    }

    std::printf("T10 pathLengthClampsAtPointOne:\n");
    {
        const double frag[3] = {0.0, 0.0, 19.95};
        const double eye[3] = {0.0, 0.0, 30.0};
        double rgb[3] = {0.0, 0.0, 0.0};
        double alpha = 0.0;
        int rc = lp_water_fog_view_no_clip(frag, eye, kH, 2.0, 1.0,
                                           kFogColor, rgb, &alpha);
        check("T10 rc is 0", rc == 0);
        check("T10 D is 0.995967",
              neard(alpha, 0.995967, kDelta));
        check("T10 fog rgb[2] is 0.001999",
              neard(rgb[2], 0.001999, kDelta));
    }

    std::printf("T11 denserFogAttenuatesMore:\n");
    {
        const double frag[3] = {0.0, 0.0, 10.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double thin_rgb[3] = {0.0, 0.0, 0.0};
        double thin_alpha = 0.0;
        double thick_rgb[3] = {0.0, 0.0, 0.0};
        double thick_alpha = 0.0;
        int rc1 = lp_water_fog_view_no_clip(frag, eye, kH, 2.0, 1.0,
                                            kFogColor, thin_rgb, &thin_alpha);
        int rc2 = lp_water_fog_view_no_clip(frag, eye, kH, 4.0, 1.0,
                                            kFogColor, thick_rgb, &thick_alpha);
        check("T11 both rc are 0", rc1 == 0 && rc2 == 0);
        check("T11 thick D < thin D", thick_alpha < thin_alpha);
        check("T11 thick D is 0.98^40",
              neard(thick_alpha, std::pow(0.98, 40.0), 1e-9));
    }

    std::printf("T12 applyWaterFogLeavesAboveWaterFragmentsAlone:\n");
    {
        const double color[3] = {0.5, 0.25, 0.75};
        const double frag[3] = {0.0, 0.0, 25.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double out[3] = {0.0, 0.0, 0.0};
        int rc = lp_water_fog_apply(color, frag, eye, kH, 2.0, 1.0,
                                    kFogColor, out);
        check("T12 rc is 0 and colour is copied exactly",
              rc == 0 && out[0] == 0.5 && out[1] == 0.25 && out[2] == 0.75);
    }

    std::printf("T13 applyWaterFogMultipliesAndAddsBelowWater:\n");
    {
        const double color[3] = {1.0, 1.0, 1.0};
        const double frag[3] = {0.0, 0.0, 10.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double out[3] = {0.0, 0.0, 0.0};
        int rc = lp_water_fog_apply(color, frag, eye, kH, 2.0, 1.0,
                                    kFogColor, out);
        check("T13 rc is 0", rc == 0);
        check("T13 out[0] is 0.668206",
              neard(out[0], 0.668206, kDelta));
        check("T13 out[1] is 0.677230",
              neard(out[1], 0.677230, kDelta));
        check("T13 out[2] is 0.693009",
              neard(out[2], 0.693009, kDelta));
    }

    std::printf("T14 applyWaterFogAppliesExactlyAtThePlane:\n");
    {
        const double color[3] = {1.0, 1.0, 1.0};
        const double frag[3] = {0.0, 0.0, 20.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double out[3] = {0.0, 0.0, 0.0};
        int rc = lp_water_fog_apply(color, frag, eye, kH, 2.0, 1.0,
                                    kFogColor, out);
        check("T14 rc is 0", rc == 0);
        check("T14 out[0] is 0.996014",
              neard(out[0], 0.996014, kDelta));
    }

    std::printf("T15 resolve (EnvironmentRenderer sync):\n");
    {
        LpWaterFog p{};
        int rc = lp_water_fog_resolve(2.0, 0.25, 1, 0.85, kFogColor, kH, &p);
        check("T15 rc is 0", rc == 0);
        check("T15 density is 2.0^0.25 (modified underwater)",
              neard(p.density, std::pow(2.0, 0.25), 1e-9));
        check("T15 ks is 1/0.85",
              neard(p.ks, 1.0 / 0.85, 1e-9));
        check("T15 fog colour passes through (r)",
              neard(p.fog_color[0], 0.0156, 1e-9));
        check("T15 fog colour passes through (g)",
              neard(p.fog_color[1], 0.149, 1e-9));
        check("T15 fog colour passes through (b)",
              neard(p.fog_color[2], 0.2509, 1e-9));
        check("T15 water height passes through",
              neard(p.water_height, 20.0, 1e-9));
        LpWaterFog above{};
        int rc2 = lp_water_fog_resolve(2.0, 0.25, 0, 0.85, kFogColor, kH,
                                       &above);
        check("T15 above water the density is unmodified (2.0)",
              rc2 == 0 && neard(above.density, 2.0, 1e-9));
    }

    std::printf("guards (degenerate inputs are caller errors, rc 1):\n");
    {
        const double frag[3] = {0.0, 0.0, 10.0};
        const double eye[3] = {0.0, 0.0, 30.0};
        double rgb[3] = {0.0, 0.0, 0.0};
        double alpha = 0.0;
        check("guard view_no_clip NULL frag returns 1",
              lp_water_fog_view_no_clip(nullptr, eye, kH, 2.0, 1.0,
                                        kFogColor, rgb, &alpha) == 1);
        check("guard view_no_clip NULL out_alpha returns 1",
              lp_water_fog_view_no_clip(frag, eye, kH, 2.0, 1.0,
                                        kFogColor, rgb, nullptr) == 1);
        check("guard view_no_clip frag == eye returns 1",
              lp_water_fog_view_no_clip(eye, eye, kH, 2.0, 1.0,
                                        kFogColor, rgb, &alpha) == 1);
        const double flat_frag[3] = {5.0, 0.0, 30.0};
        check("guard view_no_clip horizontal ray above water returns 1",
              lp_water_fog_view_no_clip(flat_frag, eye, kH, 2.0, 1.0,
                                        kFogColor, rgb, &alpha) == 1);
        double out[3] = {0.0, 0.0, 0.0};
        check("guard apply NULL colour returns 1",
              lp_water_fog_apply(nullptr, frag, eye, kH, 2.0, 1.0,
                                 kFogColor, out) == 1);
        check("guard resolve NULL out returns 1",
              lp_water_fog_resolve(2.0, 0.25, 1, 0.85, kFogColor, kH,
                                   nullptr) == 1);
    }

    std::printf("e4_water_fog_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
