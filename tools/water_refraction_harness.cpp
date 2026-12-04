/*
 * water_refraction_harness — non-Qt check of the linkpoint-base
 * C ABI SCREEN-SPACE REFRACTION CONSUMPTION surface (mirror
 * cycle 118, Dec 3, 2026: Android remote main
 * 11b5e5d232e541f457659d74e1d92e80a34f52e5, parent
 * 9ec76b8764c92d125aded992f11fd2628753b171 —
 * "feat(water): screen-space refraction — water.mat samples
 * the RefractionPass texture (R/D/P)"). The pure helpers
 * (bind resolve, fog factor, sample-active gate) are
 * computed by the stub FOR REAL and are checked against
 * the trunk's water.mat fragment formulas + the
 * WaterRefractionMaterialTest 11/11 vectors (transcribed
 * in docs/WATER-REFRACTION-PARAMETERS.md §2 — the
 * source-text checks are encoded here as the same
 * constants + the same formulas through the pure helpers;
 * the .mat text itself is checked by the trunk test).
 * The per-sync plan resolution reuses the already-declared
 * lp_water_prim_refraction_resolve (eye-side-aware eta
 * since this cycle — checked as T11 in
 * tools/r_d_p_refraction_harness.cpp); the region plan is
 * that same helper called with the EEP scales + SIMPLE
 * defaults. The two bind verbs fail honestly: the stub
 * has no Filament engine, so no water material instance
 * ever exists to bind into. The three known-unverified
 * points from the .mat comment (double tone-mapping, the
 * transparent-blend ghost at low opacity, stereo sampling
 * the last mono-pass texture) are open items, not checks
 * — this harness does not pretend to settle them.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * uUseRefraction 0 until the first bind lands — unbound
 * water renders EXACTLY as before, and a null bind never
 * reads the texture; the gate is uUseRefraction > 0.5,
 * not != 0 — 0.5 itself does NOT sample; the fog constant
 * is 0.6, the SAME constant as the opacity term — do not
 * "correct" it to 1.0; D is the PATH LENGTH through the
 * water column (the resolved depth), not the view-path
 * length; eta is eye-side-aware in the RESOLVER — the
 * shader takes the plan's eta straight and never inverts
 * it itself; the TIR fallback tests dot(refr, refr) >
 * 0.0001, not refr != 0; dispersion P = 1 zeroes the blue
 * channel's offset (1 − P = 0), it does not invert it;
 * the region plan is the EEP scales + SIMPLE defaults —
 * the region water has no description and never takes a
 * prim's R/D/P keys; the underwater variant and the
 * finite-box walls do NOT consume R/D/P; the bind is
 * identity-gated — a resize rebuilds the target as a
 * fresh Texture object, so an identity check IS the
 * rebind trigger; stereo samples the LAST mono-pass
 * texture (no per-eye pass yet).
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

/* Stand-in Filament Texture identities — the resolver is
 * generic over the texture type (pointer equality is the
 * trunk's `===`); the stub never dereferences them. */
static const void* kTexA = reinterpret_cast<const void*>(0x1000);
static const void* kTexB = reinterpret_cast<const void*>(0x2000);

static LpWaterRefractionBind bind_resolve(LpTextureHandle texture,
                                          LpTextureHandle applied) {
    LpWaterRefractionBind out;
    std::memset(&out, 0, sizeof(out));
    LpStatus st = lp_water_refraction_bind_resolve(texture, applied,
                                                    &out);
    check("bind_resolve returns LP_OK", st == LP_OK);
    return out;
}

int main() {
    std::printf("screen-space refraction consumption harness\n");

    /* U1 — uniform set (water.mat parameters block, v81
     * unlit; WaterRefractionMaterialTest
     * refractionUniformsDeclared). */
    check("U1 uRefractionMap name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_MAP,
                      "uRefractionMap") == 0);
    check("U1 uUseRefraction name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_USE,
                      "uUseRefraction") == 0);
    check("U1 uRefractionOffset name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_OFFSET,
                      "uRefractionOffset") == 0);
    check("U1 uRefractionEta name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_ETA,
                      "uRefractionEta") == 0);
    check("U1 uRefractionDispersion name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_DISPERSION,
                      "uRefractionDispersion") == 0);
    check("U1 uRefractionDepth name",
          std::strcmp(LP_WATER_REFRACTION_UNIFORM_DEPTH,
                      "uRefractionDepth") == 0);
    check("U1 uRefractionMap sampler binding is 4 "
          "(filamat sampler table)",
          LP_WATER_REFRACTION_MAP_SAMPLER_BINDING == 4);
    check("U1 compiled water.filamat material version is 81",
          LP_WATER_REFRACTION_MATERIAL_VERSION == 81);
    check("U1 uUseRefraction default 0.0 (unbound renders as before)",
          nearf(LP_WATER_REFRACTION_USE_DEFAULT, 0.0f, 1e-6f));
    check("U1 uRefractionOffset default 0.0",
          nearf(LP_WATER_REFRACTION_OFFSET_DEFAULT, 0.0f, 1e-6f));
    check("U1 uRefractionEta default 0.0",
          nearf(LP_WATER_REFRACTION_ETA_DEFAULT, 0.0f, 1e-6f));
    check("U1 uRefractionDispersion default 0.0",
          nearf(LP_WATER_REFRACTION_DISPERSION_DEFAULT, 0.0f,
                1e-6f));
    check("U1 uRefractionDepth default 1.0 (shallow-water default)",
          nearf(LP_WATER_PRIM_REFRACTION_DEFAULT_DEPTH_METERS,
                1.0f, 1e-6f));
    check("U1 fog-path constant is 0.6 (same as the opacity term)",
          nearf(LP_WATER_REFRACTION_FOG_PATH, 0.6f, 1e-6f));
    check("U1 sample gate is 0.5 (uUseRefraction > 0.5)",
          nearf(LP_WATER_REFRACTION_USE_GATE, 0.5f, 1e-6f));

    /* F1 — fog factor goldens (water.mat fragment:
     * 1 − exp(−fogDensity * 0.6 * D);
     * WaterRefractionMaterialTest
     * depthFogsSampleTowardAnalyticTint). */
    check("F1 fog(0, 1) is 0 (no density, no fog)",
          nearf(lp_water_refraction_fog_factor(0.0f, 1.0f),
                0.0f, 1e-6f));
    check("F1 fog(1, 0) is 0 (no depth, no fog)",
          nearf(lp_water_refraction_fog_factor(1.0f, 0.0f),
                0.0f, 1e-6f));
    check("F1 fog(1, 1) is 1-exp(-0.6)",
          nearf(lp_water_refraction_fog_factor(1.0f, 1.0f),
                1.0f - std::exp(-0.6f), 1e-6f));
    check("F1 fog(0.5, 2.5) is 1-exp(-0.75)",
          nearf(lp_water_refraction_fog_factor(0.5f, 2.5f),
                1.0f - std::exp(-0.75f), 1e-6f));
    check("F1 fog(0.8, 2.5) is 1-exp(-1.2)",
          nearf(lp_water_refraction_fog_factor(0.8f, 2.5f),
                1.0f - std::exp(-1.2f), 1e-6f));
    check("F1 fog(2, 50) is ~1 (deep murky water keeps the tint)",
          nearf(lp_water_refraction_fog_factor(2.0f, 50.0f),
                1.0f, 1e-6f));
    check("F1 fog grows with D (0.5, 5) > (0.5, 1)",
          lp_water_refraction_fog_factor(0.5f, 5.0f) >
              lp_water_refraction_fog_factor(0.5f, 1.0f));
    check("F1 fog grows with density (1, 1) > (0.5, 1)",
          lp_water_refraction_fog_factor(1.0f, 1.0f) >
              lp_water_refraction_fog_factor(0.5f, 1.0f));

    /* G1 — sample-active gate (water.mat fragment:
     * `if (materialParams.uUseRefraction > 0.5)`). */
    check("G1 use 0.0 does NOT sample",
          lp_water_refraction_sample_active(0.0f) == 0);
    check("G1 use 0.5 does NOT sample (gate is strict >)",
          lp_water_refraction_sample_active(0.5f) == 0);
    check("G1 use 0.5001 samples",
          lp_water_refraction_sample_active(0.5001f) == 1);
    check("G1 use 1.0 samples",
          lp_water_refraction_sample_active(1.0f) == 1);
    check("G1 use -1.0 does NOT sample",
          lp_water_refraction_sample_active(-1.0f) == 0);

    /* B1 — bind resolve vectors (bindRefractionMap
     * identity gate; same three cases as
     * lp_env_map_bind_resolve). */
    {
        LpWaterRefractionBind b;
        b = bind_resolve(nullptr, nullptr);
        check("B1 null-to-null: no change",
              b.changed == 0 && b.texture == nullptr &&
                  b.use_refraction == 0);
        b = bind_resolve(kTexA, nullptr);
        check("B1 real texture vs none: changed, bind it, use 1",
              b.changed == 1 && b.texture == kTexA &&
                  b.use_refraction == 1);
        b = bind_resolve(kTexB, kTexA);
        check("B1 real texture vs another: changed, bind it, use 1",
              b.changed == 1 && b.texture == kTexB &&
                  b.use_refraction == 1);
        b = bind_resolve(kTexA, kTexA);
        check("B1 same texture: no change (identity gate)",
              b.changed == 0 && b.texture == nullptr &&
                  b.use_refraction == 0);
        b = bind_resolve(nullptr, kTexA);
        check("B1 null after a real texture: changed, use 0 "
              "(analytic path resumes)",
              b.changed == 1 && b.texture == nullptr &&
                  b.use_refraction == 0);
        /* Fresh instance (applied = NULL) takes a bound
         * texture at once — a prim created after the
         * first bind starts in the bound state. */
        b = bind_resolve(kTexA, nullptr);
        check("B1 fresh instance vs bound texture: changed, bind it",
              b.changed == 1 && b.texture == kTexA &&
                  b.use_refraction == 1);
        b = bind_resolve(nullptr, nullptr);
        check("B1 fresh instance vs none: no change "
              "(white placeholder defaults)",
              b.changed == 0 && b.texture == nullptr &&
                  b.use_refraction == 0);
    }

    /* B2 — bind verbs fail honestly vs the stub (no
     * Filament engine here, so no water material
     * instance ever exists to bind into). */
    check("B2 region bind (stand-in texture) -> LP_NOT_LINKED",
          lp_region_water_bind_refraction_map(kTexA) ==
              LP_NOT_LINKED);
    check("B2 region bind (NULL) -> LP_NOT_LINKED",
          lp_region_water_bind_refraction_map(nullptr) ==
              LP_NOT_LINKED);
    check("B2 prim bind (stand-in texture) -> LP_NOT_LINKED",
          lp_water_prim_bind_refraction_map(kTexA) ==
              LP_NOT_LINKED);
    check("B2 prim bind (NULL) -> LP_NOT_LINKED",
          lp_water_prim_bind_refraction_map(nullptr) ==
              LP_NOT_LINKED);

    /* R1 — region plan via the existing pure helper:
     * the region water resolves from the EEP scales
     * (a 0.0299 / b 0.2) with mode null, depth null ->
     * 1.0 m, dispersion null -> 0 — NOT a second
     * resolver. Eye side picks the active scale. */
    {
        LpWaterPrimRefractionPlan p;
        LpStatus st = lp_water_prim_refraction_resolve(
            0.0299f, 0.2f, LP_WATER_PRIM_REFRACTION_NONE,
            0, 0.0f, 0, 0.0f, 0, &p);
        check("R1 region plan above eye returns LP_OK", st == LP_OK);
        check("R1 region plan above eye is SIMPLE",
              p.mode == LP_WATER_PRIM_REFRACTION_SIMPLE);
        check("R1 region plan above eye offset is EEP a 0.0299",
              nearf(p.offset_scale, 0.0299f, 1e-6f));
        check("R1 region plan depth default 1.0",
              nearf(p.depth_meters, 1.0f, 1e-6f));
        check("R1 region plan dispersion default 0",
              nearf(p.dispersion, 0.0f, 1e-6f));
        check("R1 region plan SIMPLE has_eta 0", p.has_eta == 0);
        st = lp_water_prim_refraction_resolve(
            0.0299f, 0.2f, LP_WATER_PRIM_REFRACTION_NONE,
            0, 0.0f, 0, 0.0f, 1, &p);
        check("R1 region plan below eye returns LP_OK", st == LP_OK);
        check("R1 region plan below eye offset is EEP b 0.2",
              nearf(p.offset_scale, 0.2f, 1e-6f));
        /* IOR region plan: eta follows the eye side. */
        st = lp_water_prim_refraction_resolve(
            0.0299f, 0.2f, LP_WATER_PRIM_REFRACTION_IOR,
            0, 0.0f, 0, 0.0f, 0, &p);
        check("R1 region IOR plan above eye eta is 1/1.33",
              st == LP_OK && p.has_eta == 1 &&
                  nearf(p.eta, 1.0f / 1.33f, 1e-6f));
        st = lp_water_prim_refraction_resolve(
            0.0299f, 0.2f, LP_WATER_PRIM_REFRACTION_IOR,
            0, 0.0f, 0, 0.0f, 1, &p);
        check("R1 region IOR plan below eye eta is 1.33",
              st == LP_OK && p.has_eta == 1 &&
                  nearf(p.eta, 1.33f, 1e-6f));
    }

    /* S1 — fog factor from a resolved plan depth: the
     * plan's D is the path length the sample is fogged
     * over (D 2.5, density 0.8 -> 1-exp(-1.2)). */
    {
        LpWaterPrimRefractionPlan p;
        LpStatus st = lp_water_prim_refraction_resolve(
            0.0299f, 0.2f, LP_WATER_PRIM_REFRACTION_NONE,
            1, 2.5f, 0, 0.0f, 0, &p);
        check("S1 plan with D 2.5 returns LP_OK", st == LP_OK);
        check("S1 fog over the resolved D 2.5 is 1-exp(-1.2)",
              nearf(lp_water_refraction_fog_factor(0.8f,
                                                  p.depth_meters),
                    1.0f - std::exp(-1.2f), 1e-6f));
    }

    /* E1 — NULL out is LP_INVALID_ARGUMENT. */
    check("E1 bind_resolve NULL out -> LP_INVALID_ARGUMENT",
          lp_water_refraction_bind_resolve(kTexA, nullptr,
                                           nullptr) ==
              LP_INVALID_ARGUMENT);

    std::printf("water_refraction_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
