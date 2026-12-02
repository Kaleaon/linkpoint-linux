/*
 * amblit_harness — non-Qt check of the linkpoint-base C ABI
 * analytic-amblit surface (E-6 remainder, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_amblit_* pure resolver in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. Every function here is PURE, so unlike the
 * session verbs there is no base_not_linked return to expect:
 * the stub computes them for real, exactly like
 * lp_env_sun_ambient_raise, and the harness pins the trunk's
 * AmblitTest vectors (core/src/test/kotlin/app/linkpoint/core/
 * AmblitTest.kt, 13/13 on the trunk) at 1e-12 — double precision,
 * which float cannot carry. A check that passes against this
 * stub proves the resolver, not the material wiring: the
 * Filament expression (IndirectLight intensity carries the s²
 * probe weight; the amblit term enters prim_lit.mat as a
 * postLightingColor additive, ACCUMULATING, never overwriting)
 * is a contract in the header + docs/AMBLIT-PARAMETERS.md,
 * not probed here — the wiring is the next chunk (Android
 * session 262) and is deliberately NOT declared.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) across a day-cycle step, checking the
 * bind: at the default probe scale (s = 1, auto-adjust sky) the
 * amblit weight is 0 and the grey is still resolved (the
 * additive vanishes, the material is pure probe); at s = 0.5
 * the weights are 0.5 / 0.25.
 *
 * Deliberately NOT probed here: no material / renderer symbol
 * exists (no prim_lit.mat uniform bind, no IndirectLight
 * intensity call, no iblIntensity symbol); no emissive symbol
 * and no ambientOcclusion symbol exist anywhere in the section
 * — grep the header if you doubt it. The classic RGB path is
 * pinned for the record only; the trunk is non-classic and the
 * Linux shell binds the grey scalar.
 */
#include <cmath>
#include <cstdio>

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

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* Constants — Amblit.kt, pinned cf58687. */
    check("LP_AMBLIT_EXPONENT is 0.9",
          LP_AMBLIT_EXPONENT == 0.9);
    check("LP_AMBLIT_SCALE is 0.57", LP_AMBLIT_SCALE == 0.57);
    check("LP_AMBLIT_SKY_AMBIENT_SCALE is 1.5",
          LP_AMBLIT_SKY_AMBIENT_SCALE == 1.5);
    check("LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST is 1.0",
          LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST == 1.0);
    check("luminance weights sum to 1.0",
          LP_AMBLIT_LUMINANCE_R + LP_AMBLIT_LUMINANCE_G +
                  LP_AMBLIT_LUMINANCE_B ==
              1.0);

    /* srgbToLinear — DynamicSH.kt:104, the sRGB EOTF. */
    check("srgb_to_linear(0.0) is 0.0",
          lp_amblit_srgb_to_linear(0.0) == 0.0);
    check("srgb_to_linear(1.0) is 1.0",
          lp_amblit_srgb_to_linear(1.0) == 1.0);
    check("srgb_to_linear(0.04045) takes the linear branch",
          near(lp_amblit_srgb_to_linear(0.04045),
               0.0031308049535603713));
    check("srgb_to_linear(0.5) takes the power branch",
          near(lp_amblit_srgb_to_linear(0.5), 0.21404114048223255));

    /* tmpAmbient — atmosphericsFuncs.glsl:113. */
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        double out[3] = {};
        lp_amblit_tmp_ambient(amb, 0.5, out);
        const double want[3] = {0.4375, 0.4375, 0.4375};
        std::printf("tmpAmbient(0.25, 0.5) = (%.4f, %.4f, %.4f) "
                    "(expect 0.4375 — the s259 golden)\n",
                    out[0], out[1], out[2]);
        check("tmpAmbient golden: 0.25 @ cloudShadow 0.5 -> 0.4375",
              near3(out, want));
    }
    {
        const double amb[3] = {0.1, 0.5, 0.9};
        double out[3] = {};
        lp_amblit_tmp_ambient(amb, 0.0, out);
        check("tmpAmbient identity: no cloudShadow is the ambient",
              near3(out, amb));
    }
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        double out[3] = {};
        lp_amblit_tmp_ambient(amb, 1.0, out);
        const double want[3] = {0.625, 0.625, 0.625};
        check("tmpAmbient full cloud: 0.25 @ 1.0 -> 0.625",
              near3(out, want));
    }
    {
        const double amb[3] = {0.1, 0.5, 0.9};
        double out[3] = {};
        lp_amblit_tmp_ambient(amb, 0.5, out);
        const double want[3] = {0.325, 0.625, 0.925};
        check("tmpAmbient is per-channel", near3(out, want));
    }

    /* amblitRaw — atmosphericsFuncs.glsl:125. */
    {
        const double tmp[3] = {0.4375, 0.4375, 0.4375};
        double out[3] = {};
        lp_amblit_raw(tmp, out);
        const double want[3] = {0.2708663822776884, 0.2708663822776884,
                                0.2708663822776884};
        check("amblitRaw pin: pow(0.4375, 0.9)*0.57",
              near3(out, want));
    }
    {
        const double tmp[3] = {0.25, 0.25, 0.25};
        double out[3] = {};
        lp_amblit_raw(tmp, out);
        const double want[3] = {0.16368951558707745, 0.16368951558707745,
                                0.16368951558707745};
        check("amblitRaw pin: pow(0.25, 0.9)*0.57", near3(out, want));
    }

    /* ambientLightingFactor — atmosphericsFuncs.glsl:137-144.
     * Perpendicular -> 1.0; parallel / anti-parallel -> 0.75;
     * |dot| 0.5 -> 1 - (0.25)^2 = 0.9375. */
    {
        const double n1[3] = {1.0, 0.0, 0.0};
        const double l[3] = {0.0, 0.0, 1.0};
        check("ambientLightingFactor perpendicular -> 1.0",
              near(lp_amblit_ambient_lighting_factor(n1, l), 1.0));
        const double n2[3] = {0.0, 0.0, 1.0};
        check("ambientLightingFactor parallel -> 0.75",
              near(lp_amblit_ambient_lighting_factor(n2, l), 0.75));
        const double n3[3] = {0.0, 0.0, -1.0};
        check("ambientLightingFactor anti-parallel -> 0.75",
              near(lp_amblit_ambient_lighting_factor(n3, l), 0.75));
        const double l2[3] = {0.0, 0.8660254037844386, 0.5};
        check("ambientLightingFactor |dot| 0.5 -> 0.9375",
              near(lp_amblit_ambient_lighting_factor(n2, l2), 0.9375));
    }

    /* amblitGreyPerFrame — non-classic grey, :154-159 + :164. */
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        std::printf("amblitGreyPerFrame(0.25, 0.0) = %.17g "
                    "(expect 0.034345707433052874)\n",
                    lp_amblit_grey_per_frame(amb, 0.0,
                                             LP_AMBLIT_SKY_AMBIENT_SCALE));
        check("grey no cloud: 0.034345707433052874",
              near(lp_amblit_grey_per_frame(
                       amb, 0.0, LP_AMBLIT_SKY_AMBIENT_SCALE),
                   0.034345707433052874));
        check("grey half cloud: 0.08944999032424292",
              near(lp_amblit_grey_per_frame(
                       amb, 0.5, LP_AMBLIT_SKY_AMBIENT_SCALE),
                   0.08944999032424292));
        check("grey full cloud: 0.1724679879013701",
              near(lp_amblit_grey_per_frame(
                       amb, 1.0, LP_AMBLIT_SKY_AMBIENT_SCALE),
                   0.1724679879013701));
    }

    /* amblitClassicPerFrame — classic RGB, no decode, no grey. */
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        double out[3] = {};
        lp_amblit_classic_per_frame(amb, 0.5,
                                    LP_AMBLIT_SKY_AMBIENT_SCALE, out);
        const double want[3] = {0.4062995734165326, 0.4062995734165326,
                                0.4062995734165326};
        check("classic keeps RGB: raw * 1.5 per channel",
              near3(out, want));
    }

    /* probeMixWeights — tapIrradianceMap :569/:571. */
    {
        LpProbeMixWeights w = lp_amblit_probe_mix_weights(1.0);
        check("mix weights s=1: amblit 0, probe 1",
              near(w.amblit_weight, 0.0) && near(w.probe_weight, 1.0));
        w = lp_amblit_probe_mix_weights(0.0);
        check("mix weights s=0: amblit 1, probe 0",
              near(w.amblit_weight, 1.0) && near(w.probe_weight, 0.0));
        w = lp_amblit_probe_mix_weights(0.5);
        check("mix weights s=0.5: amblit 0.5, probe 0.25 (s^2)",
              near(w.amblit_weight, 0.5) &&
                  near(w.probe_weight, 0.25));
        w = lp_amblit_probe_mix_weights(1.5);
        check("mix weights s=1.5: amblit 0, probe keeps raw scale 1.5",
              near(w.amblit_weight, 0.0) &&
                  near(w.probe_weight, 1.5));
        w = lp_amblit_probe_mix_weights(-0.5);
        check("mix weights s=-0.5: clamps to pure amblit",
              near(w.amblit_weight, 1.0) && near(w.probe_weight, 0.0));
    }

    /* mixAmblitProbe — (1-s)·amblit + s²·probe per channel. */
    {
        const double amblit[3] = {0.1, 0.2, 0.3};
        const double probe[3] = {0.4, 0.5, 0.6};
        double out[3] = {};
        lp_amblit_mix(amblit, probe, 0.5, out);
        const double want[3] = {0.15, 0.225, 0.30};
        check("mix s=0.5: (0.15, 0.225, 0.30)", near3(out, want));
        lp_amblit_mix(amblit, probe, 1.0, out);
        check("mix s=1 is pure probe", near3(out, probe));
        lp_amblit_mix(amblit, probe, 0.0, out);
        check("mix s=0 is pure amblit", near3(out, amblit));
    }

    /* probeScaleForAsset — absent key -> 1.0 auto-adjust. */
    check("probe scale absent key -> 1.0",
          near(lp_amblit_probe_scale_for_asset(0, 0.0), 1.0));
    check("probe scale present key -> the asset value",
          near(lp_amblit_probe_scale_for_asset(1, 0.75), 0.75));

    /* resolveBind — one resolver for the per-frame bind. */
    {
        const double amb[3] = {0.25, 0.25, 0.25};
        LpAmblitBind b = lp_amblit_resolve_bind(amb, 0.2699, 1.0);
        std::printf("resolveBind default sky: grey=%.17g "
                    "(expect 0.06071076308473411)\n",
                    b.grey);
        check("bind default sky grey is 0.06071076308473411",
              near(b.grey, 0.06071076308473411));
        check("bind default sky: additive vanishes (amblit weight 0)",
              near(b.amblit_weight, 0.0));
        check("bind default sky: probe carries diffuse (weight 1)",
              near(b.probe_weight, 1.0));
        b = lp_amblit_resolve_bind(amb, 0.0, 0.0);
        check("bind s=0 is pure amblit",
              near(b.amblit_weight, 1.0) &&
                  near(b.probe_weight, 0.0));
        b = lp_amblit_resolve_bind(amb, 0.0, 0.5);
        check("bind s=0.5: half amblit, quarter probe",
              near(b.amblit_weight, 0.5) &&
                  near(b.probe_weight, 0.25));
        b = lp_amblit_resolve_bind(amb, 0.0, 2.0);
        check("bind s=2 keeps scaling the probe up",
              near(b.amblit_weight, 0.0) &&
                  near(b.probe_weight, 2.0));
        b = lp_amblit_resolve_bind(amb, 0.0, -0.5);
        check("bind s<0 clamps to pure amblit",
              near(b.amblit_weight, 1.0) &&
                  near(b.probe_weight, 0.0));
        const double mixed[3] = {0.1, 0.5, 0.9};
        b = lp_amblit_resolve_bind(mixed, 0.5, 0.5);
        check("bind grey is the per-frame grey (composition, not a "
              "second formula)",
              near(b.grey,
                   lp_amblit_grey_per_frame(
                       mixed, 0.5, LP_AMBLIT_SKY_AMBIENT_SCALE)));
    }

    /* NULL handling: pure functions ignore NULL silently, never
     * crash. If any of these crashed, the harness would die here. */
    lp_amblit_tmp_ambient(nullptr, 0.5, nullptr);
    lp_amblit_raw(nullptr, nullptr);
    lp_amblit_classic_per_frame(nullptr, 0.5, 1.5, nullptr);
    lp_amblit_mix(nullptr, nullptr, 0.5, nullptr);
    (void)lp_amblit_ambient_lighting_factor(nullptr, nullptr);
    (void)lp_amblit_grey_per_frame(nullptr, 0.5, 1.5);
    (void)lp_amblit_resolve_bind(nullptr, 0.5, 1.0);
    check("NULL calls returned without crashing", 1);

    std::printf("amblit surface: pure resolver computed for real "
                "(stub) — header + request shape proven, material "
                "wiring is the next chunk\n");
    if (failures != 0) {
        std::printf("amblit_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("amblit_harness: all stub checks passed\n");
    return 0;
}
