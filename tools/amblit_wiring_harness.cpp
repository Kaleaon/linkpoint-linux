/*
 * amblit_wiring_harness — non-Qt check of the linkpoint-base C ABI
 * amblit material-wiring surface (E-6 remainder, design §6, session
 * 262).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_dynamic_sh_* / lp_amblit_fragment_term pure helper
 * and every wiring session verb in include/linkpoint_base.h against
 * the labelled stub and reports what each returns. The three pure
 * helpers compute for real (DynamicSH.iblIntensity + fingerprint +
 * the prim_lit.mat fragment-term arithmetic); the four session
 * verbs (lp_env_sky_probe_scale, lp_materials_reamblit,
 * lp_env_indirect_light_update, lp_env_reflections_update) fail
 * honestly with rc 1 (base_not_linked) until the base exports the
 * ABI.
 *
 * Vectors are the trunk's own, pinned in
 * core/src/test/kotlin/app/linkpoint/core/DynamicSHTest.kt
 * (iblIntensityPins + iblIntensityCarriesTheProbeWeight +
 * fingerprintStableAndSensitive, 15/15 on the trunk) and
 * AmblitTest.kt (resolveBindDefaultSkyIsPureProbe +
 * resolveBindWeightsFollowTheMix + resolveBindGreyIsThePerFrame-
 * Grey, 3 of AmblitTest's 16/16) and AmblitMaterialTest.kt
 * (5/5 — the three uniforms, the += after the projector's =,
 * the normal factor + baseColor/pi, neither emissive nor
 * occlusion, unlit untouched). The fragment-term goldens were
 * re-derived with Python before pinning (double precision,
 * 1e-12); the intensity pins are the trunk's float pins (1e-3
 * for the 1.5147-class values, 1e-9 for the exact 0.0 / 4.0).
 *
 * The projector-term preservation is pinned here as arithmetic,
 * not as shader source (this repo holds no .mat files — the
 * Filament materials live in the base/app tree): the harness
 * composes projector + fragment-term and checks the projector
 * survives bit-for-bit at weight 0 and accumulates (+=, never
 * =) at weight 0.5. The shader-source form of the same rule is
 * AmblitMaterialTest.amblitTermAccumulatesAfterTheProjector-
 * Assignment on the trunk.
 *
 * Deliberately NOT probed here: no Filament implementation
 * symbol exists (no Engine/Scene/IndirectLight handle, no
 * cubemap/skybox builder) — the shell's Filament consumption is
 * specified in docs/AMBLIT-PARAMETERS.md, not declared; no
 * emissive / ambientOcclusion symbol exists anywhere in the
 * wiring section — grep the header if you doubt it; no
 * uAmblitProbeScale uniform exists (the mix weight is
 * precomputed on the CPU — the harness pins the three uniform
 * NAMES, and the absence is a grep check, see below).
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) across a day-cycle step with a
 * cloud-shadow-bearing sky, checking: at the default probe
 * scale (s = 1) the IndirectLight intensity is the Lumiya
 * luminance×4 base and the amblit weight is 0; at s = 0.5 the
 * intensity is a quarter of the base and the weights are
 * 0.5 / 0.25; at s = 0 the intensity is 0.0 and the diffuse is
 * pure amblit; a probe-scale move rebuilds the IndirectLight
 * AND the cubemap skybox on the same sync (fingerprint).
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

static int near(double got, double want) {
    return std::fabs(got - want) < 1e-12;
}

static int near3(const double got[3], const double want[3]) {
    return near(got[0], want[0]) && near(got[1], want[1]) &&
           near(got[2], want[2]);
}

static int nearf(float got, double want, double tol) {
    return std::fabs(static_cast<double>(got) - want) < tol;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* Constants — DynamicSH.kt, pinned session 262. */
    check("LP_DYNAMIC_SH_IBL_INTENSITY_FACTOR is 4.0f",
          LP_DYNAMIC_SH_IBL_INTENSITY_FACTOR == 4.0f);
    check("LP_DYNAMIC_SH_IBL_INTENSITY_MIN is 0.05f (base clamp "
          "only — the RESULT can still be 0.0 at s = 0)",
          LP_DYNAMIC_SH_IBL_INTENSITY_MIN == 0.05f);
    check("LP_DYNAMIC_SH_IBL_INTENSITY_MAX is 4.0f",
          LP_DYNAMIC_SH_IBL_INTENSITY_MAX == 4.0f);
    check("LP_DYNAMIC_SH_FINGERPRINT_QUANTUM is 0.002f",
          LP_DYNAMIC_SH_FINGERPRINT_QUANTUM == 0.002f);
    check("LP_DYNAMIC_SH_INTENSITY_FINGERPRINT_QUANTUM is 0.01f",
          LP_DYNAMIC_SH_INTENSITY_FINGERPRINT_QUANTUM == 0.01f);
    check("LP_DYNAMIC_SH_COEFFS is 27",
          LP_DYNAMIC_SH_COEFFS == 27);
    check("uniform name is uAmblitGrey",
          std::strcmp(LP_AMBLIT_UNIFORM_GREY, "uAmblitGrey") == 0);
    check("uniform name is uAmblitLightDir",
          std::strcmp(LP_AMBLIT_UNIFORM_LIGHT_DIR,
                      "uAmblitLightDir") == 0);
    check("uniform name is uAmblitWeight (precomputed 1-s, NOT "
          "the raw scale — no uAmblitProbeScale uniform exists)",
          std::strcmp(LP_AMBLIT_UNIFORM_WEIGHT, "uAmblitWeight") ==
              0);

    /* iblIntensity at the default probe scale — DynamicSHTest
     * iblIntensityPins: the old Lumiya rule, exactly. */
    {
        const float amb[3] = {0.35f, 0.38f, 0.45f};
        check("iblIntensity default ambient @ s=1 is 1.5147",
              nearf(lp_dynamic_sh_ibl_intensity(amb, 1.0), 1.5147,
                    0.001));
        const float black[3] = {0.0f, 0.0f, 0.0f};
        check("iblIntensity black ambient @ s=1 is the 0.05 base "
              "floor",
              nearf(lp_dynamic_sh_ibl_intensity(black, 1.0), 0.05,
                    1e-9));
        const float dim[3] = {0.01f, 0.01f, 0.01f};
        check("iblIntensity dim ambient @ s=1 is the 0.05 base "
              "floor",
              nearf(lp_dynamic_sh_ibl_intensity(dim, 1.0), 0.05,
                    1e-9));
        const float white[3] = {1.0f, 1.0f, 1.0f};
        check("iblIntensity white ambient @ s=1 caps at 4.0",
              lp_dynamic_sh_ibl_intensity(white, 1.0) == 4.0f);
        const float night[3] = {0.02f, 0.02f, 0.05f};
        check("iblIntensity night ambient @ s=1 is 0.0887",
              nearf(lp_dynamic_sh_ibl_intensity(night, 1.0), 0.0887,
                    0.001));
    }

    /* iblIntensity carries the probe weight — DynamicSHTest
     * iblIntensityCarriesTheProbeWeight. */
    {
        const float amb[3] = {0.35f, 0.38f, 0.45f};
        check("iblIntensity @ s=1 reproduces the old pins exactly",
              nearf(lp_dynamic_sh_ibl_intensity(amb, 1.0), 1.5147,
                    0.001));
        check("iblIntensity @ s=0.5 is a quarter of the base "
              "(0.25 x 1.514704)",
              nearf(lp_dynamic_sh_ibl_intensity(amb, 0.5), 0.3787,
                    0.001));
        check("iblIntensity @ s=0 is 0.0 — the old 0.05 floor is "
              "GONE from the result",
              nearf(lp_dynamic_sh_ibl_intensity(amb, 0.0), 0.0,
                    1e-9));
        const float black[3] = {0.0f, 0.0f, 0.0f};
        check("iblIntensity black ambient @ s=0 is 0.0",
              nearf(lp_dynamic_sh_ibl_intensity(black, 0.0), 0.0,
                    1e-9));
        check("iblIntensity @ s=2 keeps the raw scale (2 x "
              "1.514704)",
              nearf(lp_dynamic_sh_ibl_intensity(amb, 2.0), 3.0294,
                    0.001));
        check("iblIntensity @ s=3 still caps at 4.0",
              lp_dynamic_sh_ibl_intensity(amb, 3.0) == 4.0f);
        check("iblIntensity @ s=-0.5 clamps to pure amblit (0.0)",
              nearf(lp_dynamic_sh_ibl_intensity(amb, -0.5), 0.0,
                    1e-9));
        const float night[3] = {0.02f, 0.02f, 0.05f};
        check("iblIntensity night ambient @ s=0.5 is 0.0222",
              nearf(lp_dynamic_sh_ibl_intensity(night, 0.5), 0.0222,
                    0.001));
    }

    /* resolveBind — the wiring's input (AmblitTest, 3 vectors).
     * The resolver itself is cycle 57's; it is re-pinned here
     * because the wiring consumes exactly this bind. */
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        const LpAmblitBind def =
            lp_amblit_resolve_bind(amb, 0.2699, 1.0);
        check("resolveBind default sky: grey "
              "0.06071076308473411, weights (0, 1) — pure probe",
              near(def.grey, 0.06071076308473411) &&
                  near(def.amblit_weight, 0.0) &&
                  near(def.probe_weight, 1.0));
        const LpAmblitBind zero =
            lp_amblit_resolve_bind(amb, 0.0, 0.0);
        check("resolveBind s=0 is pure amblit (1, 0)",
              near(zero.amblit_weight, 1.0) &&
                  near(zero.probe_weight, 0.0));
        const LpAmblitBind half =
            lp_amblit_resolve_bind(amb, 0.0, 0.5);
        check("resolveBind s=0.5 is half amblit, quarter probe "
              "(0.5, 0.25)",
              near(half.amblit_weight, 0.5) &&
                  near(half.probe_weight, 0.25));
        const LpAmblitBind two =
            lp_amblit_resolve_bind(amb, 0.0, 2.0);
        check("resolveBind s=2 keeps scaling the probe up (0, 2)",
              near(two.amblit_weight, 0.0) &&
                  near(two.probe_weight, 2.0));
        const LpAmblitBind neg =
            lp_amblit_resolve_bind(amb, 0.0, -0.5);
        check("resolveBind s<0 clamps to pure amblit (1, 0)",
              near(neg.amblit_weight, 1.0) &&
                  near(neg.probe_weight, 0.0));
        const double mixed[3] = {0.1, 0.5, 0.9};
        const LpAmblitBind bind =
            lp_amblit_resolve_bind(mixed, 0.5, 0.5);
        check("resolveBind grey is the composition "
              "(amblitGreyPerFrame for the same inputs)",
              near(bind.grey,
                   lp_amblit_grey_per_frame(
                       mixed, 0.5, LP_AMBLIT_SKY_AMBIENT_SCALE)));
    }

    /* The -0.0 trap: probeMixWeights at s < 0 yields probeWeight
     * -0.0 (0.0 x a negative scale). It compares equal to 0.0
     * under == but is NOT identical under Kotlin data-class ==
     * / Double.equals — so the bind is compared field-wise with
     * an epsilon, never with == on the struct. */
    {
        const LpProbeMixWeights w =
            lp_amblit_probe_mix_weights(-0.5);
        check("-0.0 trap: probeWeight at s=-0.5 is -0.0 "
              "(signbit set) yet epsilon-equal to 0.0",
              std::signbit(w.probe_weight) != 0 &&
                  std::fabs(w.probe_weight - 0.0) < 1e-12);
        const float amb[3] = {0.35f, 0.38f, 0.45f};
        const float inten =
            lp_dynamic_sh_ibl_intensity(amb, -0.5);
        check("-0.0 trap: iblIntensity at s=-0.5 is -0.0 yet "
              "== 0.0f",
              std::signbit(inten) != 0 && inten == 0.0f);
    }

    /* Fragment term — the prim_lit.mat arithmetic, pinned as a
     * pure helper: term = grey x ambientLightingFactor(normal,
     * lightDir) x weight x baseColor/pi. */
    {
        const double normal[3] = {0.0, 0.0, 1.0};
        const double light_dir[3] = {0.0, 0.0, 1.0};
        const double base_color[3] = {0.5, 0.25, 1.0};
        double term[3] = {};
        /* Default-sky bind: weight 0 — the term is exactly 0. */
        lp_amblit_fragment_term(base_color, 0.06071076308473411,
                                normal, light_dir, 0.0, term);
        const double zero[3] = {0.0, 0.0, 0.0};
        check("fragment term at weight 0 (default sky) is "
              "exactly 0",
              near3(term, zero));
        /* s=0.5 golden: grey 0.034345707433052874 (A7: 0.25
         * ambient, no cloud), factor 0.75 (parallel normal),
         * weight 0.5, baseColor/pi. */
        lp_amblit_fragment_term(base_color, 0.034345707433052874,
                                normal, light_dir, 0.5, term);
        const double want[3] = {0.0020498584169844065,
                                0.0010249292084922033,
                                0.004099716833968813};
        check("fragment term s=0.5 golden (parallel normal, "
              "factor 0.75)",
              near3(term, want));
        /* Perpendicular normal — factor 1.0. */
        const double side_dir[3] = {1.0, 0.0, 0.0};
        lp_amblit_fragment_term(base_color, 0.034345707433052874,
                                normal, side_dir, 0.5, term);
        const double want_perp[3] = {0.0027331445559792087,
                                     0.0013665722779896044,
                                     0.005466289111958417};
        check("fragment term s=0.5 golden (perpendicular normal, "
              "factor 1.0)",
              near3(term, want_perp));
        /* Projector-term preservation: postLightingColor +=
         * term, never term alone. At weight 0 the projector
         * survives bit-for-bit; at weight 0.5 the result is
         * projector + term, and the projector is still in it. */
        const double projector[3] = {0.4, 0.3, 0.2};
        double out[3] = {};
        lp_amblit_fragment_term(base_color, 0.034345707433052874,
                                normal, light_dir, 0.0, out);
        const double kept[3] = {projector[0] + out[0],
                                projector[1] + out[1],
                                projector[2] + out[2]};
        check("projector preserved bit-for-bit at weight 0 "
              "(projector + 0 == projector)",
              kept[0] == projector[0] && kept[1] == projector[1] &&
                  kept[2] == projector[2]);
        lp_amblit_fragment_term(base_color, 0.034345707433052874,
                                normal, light_dir, 0.5, out);
        const double acc[3] = {projector[0] + out[0],
                               projector[1] + out[1],
                               projector[2] + out[2]};
        check("amblit term ACCUMULATES: projector + term, never "
              "term alone (projector survives in the sum)",
              acc[0] == projector[0] + want[0] &&
                  acc[1] == projector[1] + want[1] &&
                  acc[2] == projector[2] + want[2] &&
                  acc[0] > out[0] && acc[1] > out[1] &&
                  acc[2] > out[2]);
    }

    /* Fingerprint — DynamicSHTest fingerprintStableAndSensitive
     * + the probe-scale-aware leg. */
    {
        float sh[27] = {};
        sh[0] = 0.5f;
        sh[3] = -0.25f;
        sh[8] = 0.1f;
        const int64_t fp =
            lp_dynamic_sh_fingerprint(sh, 1.5147f);
        check("fingerprint is stable for identical inputs",
              lp_dynamic_sh_fingerprint(sh, 1.5147f) == fp);
        float nudged[27] = {};
        for (int i = 0; i < 27; i++) nudged[i] = sh[i];
        nudged[0] = nudged[0] + 0.0005f;
        check("fingerprint ignores a sub-quantum SH change "
              "(0.0005 < 0.002)",
              lp_dynamic_sh_fingerprint(nudged, 1.5147f) == fp);
        float moved[27] = {};
        for (int i = 0; i < 27; i++) moved[i] = sh[i];
        moved[0] = moved[0] + 0.01f;
        check("fingerprint moves on a visible SH change (0.01)",
              lp_dynamic_sh_fingerprint(moved, 1.5147f) != fp);
        check("fingerprint ignores a sub-quantum intensity "
              "change (+0.002 at 1.0)",
              lp_dynamic_sh_fingerprint(sh, 1.002f) ==
                  lp_dynamic_sh_fingerprint(sh, 1.0f));
        check("fingerprint moves on a visible intensity change "
              "(+0.05 at 1.0)",
              lp_dynamic_sh_fingerprint(sh, 1.05f) !=
                  lp_dynamic_sh_fingerprint(sh, 1.0f));
        const float amb[3] = {0.35f, 0.38f, 0.45f};
        check("fingerprint is probe-scale-aware: s=1 vs s=0.5 "
              "vs s=0 give different fingerprints (a probe-scale "
              "move rebuilds)",
              lp_dynamic_sh_fingerprint(
                  sh, lp_dynamic_sh_ibl_intensity(amb, 1.0)) !=
                  lp_dynamic_sh_fingerprint(
                      sh, lp_dynamic_sh_ibl_intensity(amb, 0.5)) &&
                  lp_dynamic_sh_fingerprint(
                      sh, lp_dynamic_sh_ibl_intensity(amb, 1.0)) !=
                      lp_dynamic_sh_fingerprint(
                          sh,
                          lp_dynamic_sh_ibl_intensity(amb, 0.0)));
    }

    /* Session verbs fail honestly vs the stub. */
    {
        double scale = -1.0;
        check("lp_env_sky_probe_scale fails honestly "
              "(base_not_linked)",
              lp_env_sky_probe_scale(&scale) == 1);
        const double dir[3] = {0.0, 0.0, 1.0};
        check("lp_materials_reamblit fails honestly "
              "(base_not_linked)",
              lp_materials_reamblit(0.06, dir, 0.0) == 1);
        check("lp_materials_reamblit with NULL light_dir fails "
              "honestly without crashing",
              lp_materials_reamblit(0.06, nullptr, 0.0) == 1);
        const float sh[27] = {};
        const float amb[3] = {0.35f, 0.38f, 0.45f};
        int rebuilt = -7;
        check("lp_env_indirect_light_update fails honestly "
              "(base_not_linked)",
              lp_env_indirect_light_update(sh, amb, 1.0,
                                           &rebuilt) == 1);
        check("lp_env_reflections_update fails honestly "
              "(base_not_linked)",
              lp_env_reflections_update(sh, amb, 1.0, &rebuilt) ==
                  1);
    }

    /* NULL handling: pure helpers ignore NULL silently, never
     * crash. If any of these crashed, the harness would die here. */
    (void)lp_dynamic_sh_ibl_intensity(nullptr, 1.0);
    (void)lp_dynamic_sh_fingerprint(nullptr, 1.0f);
    lp_amblit_fragment_term(nullptr, 0.06, nullptr, nullptr, 0.5,
                            nullptr);
    check("NULL calls returned without crashing", 1);

    std::printf("amblit wiring surface: pure helpers computed for "
                "real (stub) — header + request shape proven, "
                "Filament implementation + live leg wait on the "
                ".so\n");
    if (failures != 0) {
        std::printf("amblit_wiring_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("amblit_wiring_harness: all stub checks passed\n");
    return 0;
}
