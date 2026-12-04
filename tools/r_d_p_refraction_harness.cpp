/*
 * r_d_p_refraction_harness — non-Qt check of the linkpoint-base
 * C ABI R/D/P REFRACTION RESOLUTION surface (mirror cycle 112,
 * Dec 3, 2026: Android remote main
 * d7fb4747f2787d99e12f6a0d13d64e91679d8c0c, parent
 * 09a2beda811f9676d60a2cea76c6423896288893 — "feat(water):
 * R/D/P refraction resolution — :core contract for the
 * screen-sample pass"). The one pure helper
 * (lp_water_prim_refraction_resolve) is computed by the stub
 * FOR REAL and is checked against the trunk's
 * WaterPrimRefraction.kt resolve and the
 * WaterPrimRefractionTest 10/10 vectors (transcribed in
 * docs/R-D-P-REFRACTION-PARAMETERS.md §2), plus the parse
 * layer (WaterPrim.kt :93-102 tokens a/b/R/D/P, already in
 * the stub since cycle 85) feeding the resolver end to end.
 * The per-sync application (the screen-sample pass setting
 * the sample offset per kept prim per sync inside
 * lp_water_prim_draw_sync, when the pass lands) is NOT
 * checked here: there is no pass to call — the trunk has no
 * screen sample and no render-target path, water.mat and
 * underwater.mat have no R/D/P/a/b consumer today, and this
 * harness does not pretend otherwise. The plan is the
 * contract; the pass is the follow-up. UPDATE cycle 118:
 * the shader half HAS now landed on the trunk (11b5e5d2
 * — water.mat samples the RefractionPass texture with the
 * resolved offset); the consumption contract lives in the
 * SCREEN-SPACE REFRACTION CONSUMPTION section of the
 * header and is checked by tools/water_refraction_harness
 * .cpp. The plan is still the contract; the sample is now
 * drawn from it.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): absent R is
 * SIMPLE, never IOR — the first pass draws the simple
 * offset; eta is 1/1.33 above the surface / 1.33 below it
 * ONLY in IOR mode (UPDATE cycle 118: eye-side-aware —
 * the resolver, not the shader, owns the side) and absent
 * (has_eta 0) in SIMPLE, even when explicitly requested;
 * the active scale is picked by EYE side, not by which face
 * is drawn — the same prim resolves a different offsetScale
 * when the camera ducks under its own surface; D's default
 * 1.0 m is a trunk choice, not a spec value — never present
 * it as spec; P = 1 zeroes the blue channel scale (1 − P =
 * 0), it does not invert it; a/b arrive already resolved —
 * the resolver never re-reads EEP, and a caller passing raw
 * description floats must resolve them first (description
 * over EEP) or pass the EEP defaults 0.0299 / 0.2; the plan
 * is per-prim per-sync input — UPDATE cycle 118: water.mat
 * DOES now declare the uRefraction* uniforms and reads the
 * plan (see tools/water_refraction_harness.cpp).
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

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

/* EEP defaults (eep.ts): scaleAbove 0.0299, scaleBelow 0.2. */
static const float kEepAbove = 0.0299f;
static const float kEepBelow = 0.2f;

/* Mirror of the trunk test's plan() helper: resolve with the
 * EEP scales unless overridden, no keys unless given. */
static LpWaterPrimRefractionPlan plan(
    float above = kEepAbove, float below = kEepBelow,
    LpWaterPrimRefractionMode mode = LP_WATER_PRIM_REFRACTION_NONE,
    int has_depth = 0, float depth = 0.0f,
    int has_dispersion = 0, float dispersion = 0.0f,
    int eye_below = 0) {
    LpWaterPrimRefractionPlan out;
    std::memset(&out, 0, sizeof(out));
    LpStatus st = lp_water_prim_refraction_resolve(
        above, below, mode, has_depth, depth,
        has_dispersion, dispersion, eye_below, &out);
    check("resolve returns LP_OK", st == LP_OK);
    return out;
}

int main() {
    std::printf("R/D/P refraction resolution harness\n");

    /* T1 — defaultsAreSimpleWithEepScales (trunk test 1). */
    {
        LpWaterPrimRefractionPlan above = plan();
        check("T1 above mode SIMPLE",
              above.mode == LP_WATER_PRIM_REFRACTION_SIMPLE);
        check("T1 above offsetScale is EEP 0.0299",
              nearf(above.offset_scale, kEepAbove, 1e-6f));
        check("T1 above depthMeters default 1.0",
              nearf(above.depth_meters, 1.0f, 1e-6f));
        check("T1 above dispersion default 0",
              nearf(above.dispersion, 0.0f, 1e-6f));
        check("T1 above has_eta 0", above.has_eta == 0);
        check("T1 above eta 0.0", nearf(above.eta, 0.0f, 1e-6f));
        check("T1 above channelScales r 1",
              nearf(above.channel_scales[0], 1.0f, 1e-6f));
        check("T1 above channelScales g 1",
              nearf(above.channel_scales[1], 1.0f, 1e-6f));
        check("T1 above channelScales b 1",
              nearf(above.channel_scales[2], 1.0f, 1e-6f));
        LpWaterPrimRefractionPlan below =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                 0, 0.0f, 0, 0.0f, 1);
        check("T1 below offsetScale is EEP 0.2",
              nearf(below.offset_scale, kEepBelow, 1e-6f));
    }

    /* T2 — eyeSideSwitchesScale (trunk test 2). */
    check("T2 above eye takes a 0.5",
          nearf(plan(0.5f, 1.5f, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 0)
                    .offset_scale,
                0.5f, 1e-6f));
    check("T2 below eye takes b 1.5",
          nearf(plan(0.5f, 1.5f, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 1)
                    .offset_scale,
                1.5f, 1e-6f));

    /* T3 — descriptionScalesWinOverEep (trunk test 3; spec
     * example values a0.04 b0.2). */
    check("T3 above eye takes description a 0.04",
          nearf(plan(0.04f, 0.2f, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 0)
                    .offset_scale,
                0.04f, 1e-6f));
    check("T3 below eye takes description b 0.2",
          nearf(plan(0.04f, 0.2f, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 1)
                    .offset_scale,
                0.2f, 1e-6f));

    /* T4 — scaleClampedToSpecRange (trunk test 4). */
    check("T4 above 9 clamps to 3",
          nearf(plan(9.0f, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 0)
                    .offset_scale,
                3.0f, 1e-6f));
    check("T4 above -1 clamps to 0",
          nearf(plan(-1.0f, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 0)
                    .offset_scale,
                0.0f, 1e-6f));
    check("T4 below 9 clamps to 3",
          nearf(plan(kEepAbove, 9.0f, LP_WATER_PRIM_REFRACTION_NONE,
                      0, 0.0f, 0, 0.0f, 1)
                    .offset_scale,
                3.0f, 1e-6f));

    /* T5 — iorModeCarriesEta (trunk test 5). */
    {
        LpWaterPrimRefractionPlan r =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_IOR);
        check("T5 IOR mode", r.mode == LP_WATER_PRIM_REFRACTION_IOR);
        check("T5 IOR has_eta 1", r.has_eta == 1);
        check("T5 IOR eta is 1/1.33",
              nearf(r.eta, 1.0f / 1.33f, 1e-6f));
    }

    /* T6 — simpleModeExplicitHasNoEta (trunk test 6). */
    {
        LpWaterPrimRefractionPlan r =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_SIMPLE);
        check("T6 SIMPLE mode",
              r.mode == LP_WATER_PRIM_REFRACTION_SIMPLE);
        check("T6 SIMPLE has_eta 0", r.has_eta == 0);
    }

    /* T7 — depthPassthrough (trunk test 7). */
    check("T7 depth 5 passes through",
          nearf(plan(kEepAbove, kEepBelow,
                      LP_WATER_PRIM_REFRACTION_NONE, 1, 5.0f)
                    .depth_meters,
                5.0f, 1e-6f));
    check("T7 depth 0.1 passes through (lower bound)",
          nearf(plan(kEepAbove, kEepBelow,
                      LP_WATER_PRIM_REFRACTION_NONE, 1, 0.1f)
                    .depth_meters,
                0.1f, 1e-6f));
    check("T7 depth 50 passes through (upper bound)",
          nearf(plan(kEepAbove, kEepBelow,
                      LP_WATER_PRIM_REFRACTION_NONE, 1, 50.0f)
                    .depth_meters,
                50.0f, 1e-6f));

    /* T8 — depthClampedToSpecRange (trunk test 8). */
    check("T8 depth 100 clamps to 50",
          nearf(plan(kEepAbove, kEepBelow,
                      LP_WATER_PRIM_REFRACTION_NONE, 1, 100.0f)
                    .depth_meters,
                50.0f, 1e-6f));
    check("T8 depth 0.01 clamps to 0.1",
          nearf(plan(kEepAbove, kEepBelow,
                      LP_WATER_PRIM_REFRACTION_NONE, 1, 0.01f)
                    .depth_meters,
                0.1f, 1e-6f));

    /* T9 — dispersionSpreadsChannels (trunk test 9). */
    {
        LpWaterPrimRefractionPlan r =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                 0, 0.0f, 1, 0.5f);
        check("T9 dispersion 0.5", nearf(r.dispersion, 0.5f, 1e-6f));
        check("T9 channelScales r 1.5",
              nearf(r.channel_scales[0], 1.5f, 1e-6f));
        check("T9 channelScales g 1",
              nearf(r.channel_scales[1], 1.0f, 1e-6f));
        check("T9 channelScales b 0.5",
              nearf(r.channel_scales[2], 0.5f, 1e-6f));
    }

    /* T10 — dispersionClampedToSpecRange (trunk test 10). */
    {
        LpWaterPrimRefractionPlan r =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                 0, 0.0f, 1, 2.0f);
        check("T10 dispersion 2 clamps to 1",
              nearf(r.dispersion, 1.0f, 1e-6f));
        check("T10 P=2 channelScales r 2",
              nearf(r.channel_scales[0], 2.0f, 1e-6f));
        check("T10 P=2 channelScales g 1",
              nearf(r.channel_scales[1], 1.0f, 1e-6f));
        check("T10 P=2 channelScales b 0 (not inverted)",
              nearf(r.channel_scales[2], 0.0f, 1e-6f));
        LpWaterPrimRefractionPlan n =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
                 0, 0.0f, 1, -0.5f);
        check("T10 dispersion -0.5 clamps to 0",
              nearf(n.dispersion, 0.0f, 1e-6f));
        check("T10 P=-0.5 channelScales r 1",
              nearf(n.channel_scales[0], 1.0f, 1e-6f));
        check("T10 P=-0.5 channelScales g 1",
              nearf(n.channel_scales[1], 1.0f, 1e-6f));
        check("T10 P=-0.5 channelScales b 1",
              nearf(n.channel_scales[2], 1.0f, 1e-6f));
    }

    /* T11 — iorEtaInvertsBelowWater (trunk test 11, added
     * in 11b5e5d2). Snell's law runs the other way under
     * the surface: water-to-air eta is 1.33, not 1/1.33.
     * The shader's refract() takes the plan's eta
     * straight, so the resolver — not the shader — owns
     * the side. */
    {
        LpWaterPrimRefractionPlan below =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_IOR,
                 0, 0.0f, 0, 0.0f, 1);
        check("T11 IOR below eye has_eta 1", below.has_eta == 1);
        check("T11 IOR below eye eta is 1.33",
              nearf(below.eta, 1.33f, 1e-6f));
        LpWaterPrimRefractionPlan above =
            plan(kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_IOR,
                 0, 0.0f, 0, 0.0f, 0);
        check("T11 IOR above eye has_eta 1", above.has_eta == 1);
        check("T11 IOR above eye eta is 1/1.33",
              nearf(above.eta, 1.0f / 1.33f, 1e-6f));
    }

    /* P1 — parse layer feeds the resolver end to end
     * (WaterPrim.kt :93-102 tokens; the stub's parse has
     * carried them since cycle 85 — this checks the join,
     * not the parse alone). */
    {
        LpWaterPrimSettings s;
        LpStatus st = lp_water_prim_parse_description(
            "Ri D5 P0.5 a0.04 b0.2", &s);
        check("P1 parse returns LP_OK", st == LP_OK);
        check("P1 parse R i -> IOR",
              s.refraction_mode == LP_WATER_PRIM_REFRACTION_IOR);
        check("P1 parse D has_depth", s.has_refraction_depth == 1);
        check("P1 parse D 5",
              nearf(s.refraction_depth, 5.0f, 1e-6f));
        check("P1 parse P has_dispersion", s.has_dispersion == 1);
        check("P1 parse P 0.5", nearf(s.dispersion, 0.5f, 1e-6f));
        check("P1 parse a has_refraction_above",
              s.has_refraction_above == 1);
        check("P1 parse a 0.04",
              nearf(s.refraction_above, 0.04f, 1e-6f));
        check("P1 parse b has_refraction_below",
              s.has_refraction_below == 1);
        check("P1 parse b 0.2",
              nearf(s.refraction_below, 0.2f, 1e-6f));
        LpWaterPrimRefractionPlan r;
        st = lp_water_prim_refraction_resolve(
            s.refraction_above, s.refraction_below,
            s.refraction_mode, s.has_refraction_depth,
            s.refraction_depth, s.has_dispersion, s.dispersion,
            0, &r);
        check("P1 resolve from parsed settings LP_OK", st == LP_OK);
        check("P1 resolved mode IOR",
              r.mode == LP_WATER_PRIM_REFRACTION_IOR);
        check("P1 resolved offsetScale a 0.04 (above eye)",
              nearf(r.offset_scale, 0.04f, 1e-6f));
        check("P1 resolved depth 5",
              nearf(r.depth_meters, 5.0f, 1e-6f));
        check("P1 resolved dispersion 0.5",
              nearf(r.dispersion, 0.5f, 1e-6f));
        check("P1 resolved eta 1/1.33",
              nearf(r.eta, 1.0f / 1.33f, 1e-6f));
        check("P1 resolved channelScales r 1.5",
              nearf(r.channel_scales[0], 1.5f, 1e-6f));
        check("P1 resolved channelScales b 0.5",
              nearf(r.channel_scales[2], 0.5f, 1e-6f));
        /* Below-eye on the same parsed settings takes b. */
        st = lp_water_prim_refraction_resolve(
            s.refraction_above, s.refraction_below,
            s.refraction_mode, s.has_refraction_depth,
            s.refraction_depth, s.has_dispersion, s.dispersion,
            1, &r);
        check("P1 below eye takes b 0.2",
              nearf(r.offset_scale, 0.2f, 1e-6f));
    }

    /* P2 — parse edge tokens (WaterPrim.kt :98-102). */
    {
        LpWaterPrimSettings s;
        check("P2 parse Rs -> SIMPLE",
              lp_water_prim_parse_description("Rs", &s) == LP_OK &&
                  s.refraction_mode ==
                      LP_WATER_PRIM_REFRACTION_SIMPLE);
        check("P2 parse Rx ignored, mode stays NONE",
              lp_water_prim_parse_description("Rx", &s) == LP_OK &&
                  s.refraction_mode ==
                      LP_WATER_PRIM_REFRACTION_NONE);
        check("P2 parse D100 clamps to 50",
              lp_water_prim_parse_description("D100", &s) == LP_OK &&
                  s.has_refraction_depth == 1 &&
                  nearf(s.refraction_depth, 50.0f, 1e-6f));
        check("P2 parse P2 clamps to 1",
              lp_water_prim_parse_description("P2", &s) == LP_OK &&
                  s.has_dispersion == 1 &&
                  nearf(s.dispersion, 1.0f, 1e-6f));
    }

    /* E1 — NULL out is LP_INVALID_ARGUMENT. */
    check("E1 NULL out -> LP_INVALID_ARGUMENT",
          lp_water_prim_refraction_resolve(
              kEepAbove, kEepBelow, LP_WATER_PRIM_REFRACTION_NONE,
              0, 0.0f, 0, 0.0f, 0, nullptr) ==
              LP_INVALID_ARGUMENT);

    std::printf("r_d_p_refraction_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
