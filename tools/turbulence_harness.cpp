/*
 * turbulence_harness — non-Qt check of the linkpoint-base
 * C ABI T TURBULENCE surface (mirror cycle 96, Dec 3, 2026:
 * Android remote main 20ed52435f506029ec9a278738b070891ccfe800,
 * parent 1e424b26 — "feat(app): Killer Frost water prims — T
 * turbulence on prim water"). The four pure helpers
 * (lp_water_prim_turbulence_clamp / _resolve /
 * _combine_waves / _analytic_slope) are computed by the stub
 * FOR REAL and are checked against the trunk's water.mat
 * :197 wavef line and :246 slope line verbatim, and against
 * the WaterTurbulenceMaterialTest 4/4 vectors (transcribed
 * in docs/TURBULENCE-PARAMETERS.md §2). The per-sync
 * application (uTurbulence set per kept prim per sync inside
 * lp_water_prim_draw_sync, WaterPrimRenderer.kt :431-435) is
 * checked through a HARNESS-LOCAL reference model of the
 * trunk line — labelled as a model, not a live call: the
 * sync itself is a session verb and fails honestly as
 * LP_NOT_LINKED until the base exports the ABI.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): a uniform
 * scale of wavef would normalise away — the boost MUST be
 * relative (small waves vs the big wave); the big wave
 * (weight 1.0) is NEVER boosted; the (1 + T) factor is the
 * SAME in both paths; the slope scale happens AFTER the
 * wave loop and BEFORE the normal is built; the per-layer
 * fresnel uses the raw layers and does not move with T; the
 * glint uniforms do not move with T (only the reflected
 * radiance does, through the moved normal); T is parsed
 * coerced to [0, 1] and absent is 0; uTurbulence has no
 * explicit default in the .mat — the 0 is Filament's
 * zero-initialisation, which is what the region water
 * relies on.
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

static int near_dir2(const float got[2], const float want[2]) {
    return nearf(got[0], want[0], 1e-5f) && nearf(got[1], want[1], 1e-5f);
}

static int near_dir3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0], 1e-5f) &&
           nearf(got[1], want[1], 1e-5f) &&
           nearf(got[2], want[2], 1e-5f);
}

/* Harness-local reference of the water.mat :197 wavef line
 * with T, computed in double from the same formula — an
 * independent recomputation of what the stub's float helper
 * must produce, not a copy of the stub's code. */
static void turbulence_combine_reference(
    const double wave1[3], const double wave2[3],
    const double wave3[3], double turbulence,
    const double scale_map[3],
    double normal_out[3], double normal_ibl_out[3]) {
    double t = turbulence < 0.0 ? 0.0 : (turbulence > 1.0 ? 1.0 : turbulence);
    double factor = 1.0 + t;
    double wavef[3];
    for (int i = 0; i < 3; i++) {
        wavef[i] = (wave1[i] + wave2[i] * 0.4 * factor +
                    wave3[i] * 0.6 * factor) * 0.5;
    }
    double wave_ibl[3];
    for (int i = 0; i < 3; i++) wave_ibl[i] = wavef[i] * scale_map[i];
    wave_ibl[2] *= 2.0;
    double len = std::sqrt(wavef[0] * wavef[0] + wavef[1] * wavef[1] +
                           wavef[2] * wavef[2]);
    double len_ibl = std::sqrt(wave_ibl[0] * wave_ibl[0] +
                               wave_ibl[1] * wave_ibl[1] +
                               wave_ibl[2] * wave_ibl[2]);
    for (int i = 0; i < 3; i++) {
        normal_out[i] = len > 0.0 ? wavef[i] / len : 0.0;
        normal_ibl_out[i] = len_ibl > 0.0 ? wave_ibl[i] / len_ibl : 0.0;
    }
}

/* Harness-local model of WaterPrimRenderer.kt :435
 * (mi.setParameter("uTurbulence", p.turbulence ?: 0f)) with
 * the parser's coerceIn(0f, 1f) applied — the per-sync value
 * the draw sync must set for one entry. */
static float feed_turbulence_value(int has_turbulence, float turbulence) {
    if (!has_turbulence) return 0.0f;
    if (turbulence < 0.0f) return 0.0f;
    if (turbulence > 1.0f) return 1.0f;
    return turbulence;
}

int main() {
    std::printf("turbulence_harness: T turbulence on prim water "
                "(Android 20ed5243)\n");

    /* C1: the spec §3 range + default (trunk test
     * turbulenceUniformDeclared: the .mat declares
     * uTurbulence as float with default 0). */
    {
        check("C1: LP_WATER_PRIM_TURBULENCE_DEFAULT is 0",
              nearf(LP_WATER_PRIM_TURBULENCE_DEFAULT, 0.0f, 1e-9f));
        check("C1: LP_WATER_PRIM_TURBULENCE_MIN is 0",
              nearf(LP_WATER_PRIM_TURBULENCE_MIN, 0.0f, 1e-9f));
        check("C1: LP_WATER_PRIM_TURBULENCE_MAX is 1",
              nearf(LP_WATER_PRIM_TURBULENCE_MAX, 1.0f, 1e-9f));
    }

    /* C2: the parser's coerceIn(0f, 1f) (WaterPrim.kt :105). */
    {
        check("C2: clamp(-0.5) is 0",
              nearf(lp_water_prim_turbulence_clamp(-0.5f), 0.0f, 1e-6f));
        check("C2: clamp(0) is 0",
              nearf(lp_water_prim_turbulence_clamp(0.0f), 0.0f, 1e-6f));
        check("C2: clamp(0.5) is 0.5",
              nearf(lp_water_prim_turbulence_clamp(0.5f), 0.5f, 1e-6f));
        check("C2: clamp(1) is 1",
              nearf(lp_water_prim_turbulence_clamp(1.0f), 1.0f, 1e-6f));
        check("C2: clamp(2) is 1",
              nearf(lp_water_prim_turbulence_clamp(2.0f), 1.0f, 1e-6f));
    }

    /* R1: the per-sync resolve — absent is 0 (today's
     * surface exactly), present is the clamped value, the
     * factor is 1 + value. */
    {
        LpWaterPrimTurbulence r;
        check("R1: absent resolves to value 0",
              lp_water_prim_turbulence_resolve(0, 0.75f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f));
        check("R1: absent resolves to factor 1",
              lp_water_prim_turbulence_resolve(0, 0.75f, &r) == LP_OK &&
              nearf(r.factor, 1.0f, 1e-6f));
        check("R1: present 0 resolves to value 0",
              lp_water_prim_turbulence_resolve(1, 0.0f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f));
        check("R1: present 0 resolves to factor 1",
              lp_water_prim_turbulence_resolve(1, 0.0f, &r) == LP_OK &&
              nearf(r.factor, 1.0f, 1e-6f));
        check("R1: present 0.5 resolves to value 0.5",
              lp_water_prim_turbulence_resolve(1, 0.5f, &r) == LP_OK &&
              nearf(r.value, 0.5f, 1e-6f));
        check("R1: present 0.5 resolves to factor 1.5",
              lp_water_prim_turbulence_resolve(1, 0.5f, &r) == LP_OK &&
              nearf(r.factor, 1.5f, 1e-6f));
        check("R1: present 1 resolves to value 1 / factor 2",
              lp_water_prim_turbulence_resolve(1, 1.0f, &r) == LP_OK &&
              nearf(r.value, 1.0f, 1e-6f) &&
              nearf(r.factor, 2.0f, 1e-6f));
        check("R1: present 2 clamps to value 1 (parser coercion)",
              lp_water_prim_turbulence_resolve(1, 2.0f, &r) == LP_OK &&
              nearf(r.value, 1.0f, 1e-6f) &&
              nearf(r.factor, 2.0f, 1e-6f));
        check("R1: present -0.5 clamps to value 0 / factor 1",
              lp_water_prim_turbulence_resolve(1, -0.5f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f) &&
              nearf(r.factor, 1.0f, 1e-6f));
    }

    /* Shared layer fixture: big wave + both small waves, and
     * the normal scale map (1, 1, 1) so the IBL normal tracks
     * wavef directly. */
    const float w1[3] = {0.2f, -0.1f, 0.9f};
    const float w2[3] = {0.6f, 0.3f, -0.2f};
    const float w3[3] = {-0.4f, 0.5f, 0.1f};
    const float scale_map[3] = {1.0f, 1.0f, 1.0f};

    /* W1: T = 0 identity — the T-aware combine reproduces
     * the cycle-95 combine exactly (trunk test
     * normalPathBoostsSmallWavesRelatively: at T = 0 the
     * weights are today's 0.4/0.6). */
    {
        float n_t[3], i_t[3], n_0[3], i_0[3];
        check("W1: combine at T=0 matches cycle-95 combine (normal)",
              lp_water_prim_turbulence_combine_waves(w1, w2, w3, 0.0f,
                                                    scale_map, n_t, i_t) == LP_OK &&
              lp_water_prim_combine_waves(w1, w2, w3, scale_map,
                                          n_0, i_0) == LP_OK &&
              near_dir3(n_t, n_0));
        check("W1: combine at T=0 matches cycle-95 combine (IBL)",
              near_dir3(i_t, i_0));
    }

    /* W2: T = 1 doubles the small waves — checked against
     * the independent double reference, and the big wave is
     * never boosted. */
    {
        const double dw1[3] = {0.2, -0.1, 0.9};
        const double dw2[3] = {0.6, 0.3, -0.2};
        const double dw3[3] = {-0.4, 0.5, 0.1};
        const double dsm[3] = {1.0, 1.0, 1.0};
        double rn[3], ri[3];
        turbulence_combine_reference(dw1, dw2, dw3, 1.0, dsm, rn, ri);
        float want_n[3] = {(float)rn[0], (float)rn[1], (float)rn[2]};
        float want_i[3] = {(float)ri[0], (float)ri[1], (float)ri[2]};
        float n[3], ib[3];
        check("W2: combine at T=1 matches the double reference (normal)",
              lp_water_prim_turbulence_combine_waves(w1, w2, w3, 1.0f,
                                                    scale_map, n, ib) == LP_OK &&
              near_dir3(n, want_n));
        check("W2: combine at T=1 matches the double reference (IBL)",
              near_dir3(ib, want_i));
        /* Big-wave-only field: identical at every T — the
         * big wave (weight 1.0) is never boosted. */
        const float big_only[3] = {0.2f, -0.1f, 0.9f};
        const float zero3[3] = {0.0f, 0.0f, 0.0f};
        float nb0[3], ib0[3], nb1[3], ib1[3];
        lp_water_prim_turbulence_combine_waves(big_only, zero3, zero3, 0.0f,
                                               scale_map, nb0, ib0);
        lp_water_prim_turbulence_combine_waves(big_only, zero3, zero3, 1.0f,
                                               scale_map, nb1, ib1);
        check("W2: big-wave-only field is identical at T=0 and T=1",
              near_dir3(nb0, nb1) && near_dir3(ib0, ib1));
        /* Small-wave-only field: the normal does NOT move —
         * both small waves scale by the SAME (1 + T), so
         * wavef scales uniformly and normalize() erases it.
         * The boost is RELATIVE to the big wave, which is
         * why the full fixture (below) is the moving case. */
        float ns0[3], is0[3], ns1[3], is1[3];
        lp_water_prim_turbulence_combine_waves(zero3, w2, w3, 0.0f,
                                               scale_map, ns0, is0);
        lp_water_prim_turbulence_combine_waves(zero3, w2, w3, 1.0f,
                                               scale_map, ns1, is1);
        check("W2: small-wave-only normal does NOT move with T "
              "(both small waves scale together)",
              near_dir3(ns0, ns1));
        /* Full fixture: with the big wave present, the normal
         * DOES move — the boost is relative. */
        float nf0[3], if0[3], nf1[3], if1[3];
        lp_water_prim_turbulence_combine_waves(w1, w2, w3, 0.0f,
                                               scale_map, nf0, if0);
        lp_water_prim_turbulence_combine_waves(w1, w2, w3, 1.0f,
                                               scale_map, nf1, if1);
        check("W2: full-fixture normal moves with T (relative boost)",
              !near_dir3(nf0, nf1));
    }

    /* W3: the degenerate all-zero field yields (0,0,0)
     * rather than NaN — the same documented guard as the
     * cycle-95 combine. */
    {
        const float zero3[3] = {0.0f, 0.0f, 0.0f};
        float n[3], ib[3];
        check("W3: all-zero field yields (0,0,0) normal at T=0.5",
              lp_water_prim_turbulence_combine_waves(zero3, zero3, zero3,
                                                    0.5f, scale_map,
                                                    n, ib) == LP_OK &&
              nearf(n[0], 0.0f, 1e-9f) && nearf(n[1], 0.0f, 1e-9f) &&
              nearf(n[2], 0.0f, 1e-9f));
        check("W3: all-zero field yields (0,0,0) IBL normal at T=0.5",
              nearf(ib[0], 0.0f, 1e-9f) && nearf(ib[1], 0.0f, 1e-9f) &&
              nearf(ib[2], 0.0f, 1e-9f));
    }

    /* A1: the analytic slope scale (trunk test
     * analyticPathScalesSlope: slope *= (1 + T) after the
     * wave loop, before the normal is built). */
    {
        float out[2];
        const float want_03[2] = {0.3f, -0.7f};
        const float want_06[2] = {0.6f, -1.4f};
        const float want_045[2] = {0.45f, -1.05f};
        const float want_neg[2] = {-0.8f, 0.0f};
        check("A1: slope at T=0 is untouched",
              lp_water_prim_turbulence_analytic_slope(0.3f, -0.7f, 0.0f,
                                                     out) == LP_OK &&
              near_dir2(out, want_03));
        check("A1: slope at T=1 doubles",
              lp_water_prim_turbulence_analytic_slope(0.3f, -0.7f, 1.0f,
                                                     out) == LP_OK &&
              near_dir2(out, want_06));
        check("A1: slope at T=0.5 scales by 1.5",
              lp_water_prim_turbulence_analytic_slope(0.3f, -0.7f, 0.5f,
                                                     out) == LP_OK &&
              near_dir2(out, want_045));
        check("A1: negative slope scales too (T=1)",
              lp_water_prim_turbulence_analytic_slope(-0.4f, 0.0f, 1.0f,
                                                     out) == LP_OK &&
              near_dir2(out, want_neg));
        check("A1: slope at T=2 clamps to x2 (parser coercion)",
              lp_water_prim_turbulence_analytic_slope(0.3f, -0.7f, 2.0f,
                                                     out) == LP_OK &&
              near_dir2(out, want_06));
    }

    /* F1: the per-sync feed model (WaterPrimRenderer.kt
     * :435 — mi.setParameter("uTurbulence", p.turbulence
     * ?: 0f)). The region water has no description, so it
     * never sets the uniform and stays at the .mat
     * default 0. */
    {
        check("F1: absent key feeds 0 (today's surface)",
              nearf(feed_turbulence_value(0, 0.75f), 0.0f, 1e-6f));
        check("F1: present 0.75 feeds 0.75",
              nearf(feed_turbulence_value(1, 0.75f), 0.75f, 1e-6f));
        check("F1: region water (no description) feeds 0",
              nearf(feed_turbulence_value(0, 0.0f), 0.0f, 1e-6f));
        check("F1: present 2.0 feeds clamped 1.0",
              nearf(feed_turbulence_value(1, 2.0f), 1.0f, 1e-6f));
    }

    /* M1: the sync-application model — uTurbulence rides
     * every sync, per kept prim, from that prim's own
     * params; the draw sync is the only applicator. */
    {
        LpWaterPrimTurbulence a, b;
        lp_water_prim_turbulence_resolve(1, 0.0f, &a);
        lp_water_prim_turbulence_resolve(1, 1.0f, &b);
        check("M1: two entries keep their own factors (1 vs 2)",
              nearf(a.factor, 1.0f, 1e-6f) &&
              nearf(b.factor, 2.0f, 1e-6f));
        float v1 = feed_turbulence_value(1, 0.5f);
        float v2 = feed_turbulence_value(1, 0.5f);
        check("M1: the value is stable across successive syncs",
              nearf(v1, 0.5f, 1e-6f) && nearf(v2, 0.5f, 1e-6f));
        float n0[3], i0[3], n1[3], i1[3], n95[3], i95[3];
        lp_water_prim_turbulence_combine_waves(w1, w2, w3, 0.0f,
                                               scale_map, n0, i0);
        lp_water_prim_turbulence_combine_waves(w1, w2, w3, 1.0f,
                                               scale_map, n1, i1);
        lp_water_prim_combine_waves(w1, w2, w3, scale_map, n95, i95);
        check("M1: in one sync, the T=0 prim is today's surface "
              "and the T=1 prim's normal has moved",
              near_dir3(n0, n95) && near_dir3(i0, i95) &&
              !near_dir3(n0, n1));
    }

    /* E1: NULL errors — every helper fails honestly. */
    {
        check("E1: resolve rejects NULL out",
              lp_water_prim_turbulence_resolve(1, 0.5f, nullptr) ==
                  LP_INVALID_ARGUMENT);
        float n[3], ib[3];
        check("E1: combine rejects NULL wave1",
              lp_water_prim_turbulence_combine_waves(
                  nullptr, w2, w3, 0.5f, scale_map, n, ib) ==
                  LP_INVALID_ARGUMENT);
        check("E1: combine rejects NULL normal_out",
              lp_water_prim_turbulence_combine_waves(
                  w1, w2, w3, 0.5f, scale_map, nullptr, ib) ==
                  LP_INVALID_ARGUMENT);
        check("E1: analytic slope rejects NULL slope_out",
              lp_water_prim_turbulence_analytic_slope(0.3f, -0.7f, 0.5f,
                                                     nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    if (failures == 0) {
        std::printf("turbulence_harness: all checks passed\n");
    } else {
        std::printf("turbulence_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
