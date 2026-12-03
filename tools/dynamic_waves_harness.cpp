/*
 * dynamic_waves_harness — non-Qt check of the linkpoint-base
 * C ABI Y DYNAMIC WAVES surface (mirror cycle 105, Dec 3, 2026:
 * Android remote main e32ae6d3f62bfdd0ce5875e7cf920284583fb8de,
 * parent 3b0b7c70 — "feat(app): Killer Frost water prims — Y
 * dynamic waves freeze the wave field"). The four pure helpers
 * (lp_water_prim_dynamic_waves_resolve / _wave_time /
 * _analytic_phase / lp_water_prim_region_water_dynamic_waves)
 * are computed by the stub FOR REAL and are checked against
 * the trunk's water.mat :109 declaration, :189 scroll-time
 * gate and :261 phase gate, the WaterPrimRenderer.kt :444
 * per-sync line and the EnvironmentRenderer.kt :186 region
 * line, and against the WaterDynamicWavesMaterialTest 5/5
 * vectors (transcribed in
 * docs/WATER-PRIMS-DYNAMIC-WAVES-PARAMETERS.md §2). The
 * per-sync application (uDynamicWaves set per kept prim per
 * sync inside lp_water_prim_draw_sync, WaterPrimRenderer.kt
 * :444) is checked through a HARNESS-LOCAL reference model
 * of the trunk line — labelled as a model, not a live call:
 * the sync itself is a session verb and fails honestly as
 * LP_NOT_LINKED until the base exports the ABI. The wake
 * phase and the scroll offsets are likewise harness-local
 * models of the water.mat lines, labelled as models.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): Y = 0 freezes
 * the PHASE, not the pattern — the surface keeps its spatial
 * variation (a static snapshot), never a flat normal; absent
 * Y is 1 (animated), NOT 0 — only an explicit false freezes;
 * the gate multiplies the TIME, never the normal or the
 * amplitude; the displacer wake is NOT gated — it reads raw
 * uTime, so a wake keeps rippling against a frozen surface;
 * S = 0 and Y = 0 are different freezes (S scales uTime
 * itself, wake included; Y gates only the wave terms); the
 * region water sets uDynamicWaves 1 EXPLICITLY at creation,
 * never relying on the .mat default; Y parses as a 0/1
 * boolean (parseBool01), never a float — "2" / "0.5" are
 * rejected; underwater.mat does not consume Y.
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

/* Harness-local model of WaterPrimRenderer.kt :444
 * (mi.setParameter("uDynamicWaves", if (p.dynamicWaves ==
 * false) 0f else 1f)) — the per-sync value the draw sync
 * must set for one entry. */
static float feed_dynamic_waves_value(int has_dynamic_waves,
                                      int dynamic_waves) {
    if (has_dynamic_waves && !dynamic_waves) return 0.0f;
    return 1.0f;
}

/* Harness-local model of the water.mat :190-192 scroll
 * offsets, computed in double from the same formulas — an
 * independent recomputation of what the stub's wave-time
 * helper must produce when the time is fed in, not a copy
 * of the stub's code. dirs are the uWaveDir1/uWaveDir2 the
 * S/W/O consumer resolved; pos is vWorld.xy. */
static void scroll_offsets_reference(
    const double pos[2], const double dir1[2],
    const double dir2[2], double t,
    double big_out[2], double little_a_out[2],
    double little_b_out[2]) {
    big_out[0] = pos[0] * 0.04 + dir1[0] * t * 0.055;
    big_out[1] = pos[1] * 0.04 + dir1[1] * t * 0.055;
    little_a_out[0] = pos[0] * 0.45 + dir2[0] * t * 0.13;
    little_a_out[1] = pos[1] * 0.9 + dir2[1] * t * 0.13;
    little_b_out[0] = pos[0] * 0.1 + dir1[0] * t * 0.1;
    little_b_out[1] = pos[1] * 0.2 + dir1[1] * t * 0.1;
}

/* Harness-local model of the water.mat :137 wake phase —
 * the sin() term inside displacerCut: sin(sd * 6.0 - time *
 * 3.0), where time is the RAW uTime (the four call sites
 * :154-156 pass materialParams.uTime, never the gated
 * value). S scales uTime itself, so the S-scaled time is
 * u_time * time_scale. */
static double wake_phase(double sd, double u_time) {
    return std::sin(sd * 6.0 - u_time * 3.0);
}

int main() {
    std::printf("dynamic_waves_harness: Y dynamic waves on prim "
                "water (Android e32ae6d3)\n");

    /* D1: the spec §3 values + default (trunk test
     * dynamicWavesUniformDeclared: the .mat declares
     * uDynamicWaves as float with default 1.0). */
    {
        check("D1: LP_WATER_PRIM_DYNAMIC_WAVES_DEFAULT is 1",
              nearf(LP_WATER_PRIM_DYNAMIC_WAVES_DEFAULT, 1.0f, 1e-9f));
        check("D1: LP_WATER_PRIM_DYNAMIC_WAVES_FROZEN is 0",
              nearf(LP_WATER_PRIM_DYNAMIC_WAVES_FROZEN, 0.0f, 1e-9f));
        check("D1: LP_WATER_PRIM_DYNAMIC_WAVES_ANIMATED is 1",
              nearf(LP_WATER_PRIM_DYNAMIC_WAVES_ANIMATED, 1.0f, 1e-9f));
    }

    /* P1: the parser's parseBool01 (WaterPrim.kt :109) —
     * exactly one char, '0' or '1'; anything else is
     * rejected and leaves the key absent. The stub's
     * parser already mirrors this (cycles 85/86); this
     * section pins it for Y. */
    {
        LpWaterPrimSettings s;
        check("P1: \"Y0\" parses to has=1, value=0",
              lp_water_prim_parse_description("Y0", &s) == LP_OK &&
              s.has_dynamic_waves == 1 && s.dynamic_waves == 0);
        check("P1: \"Y1\" parses to has=1, value=1",
              lp_water_prim_parse_description("Y1", &s) == LP_OK &&
              s.has_dynamic_waves == 1 && s.dynamic_waves == 1);
        check("P1: \"Y2\" is rejected (has=0)",
              lp_water_prim_parse_description("Y2", &s) == LP_OK &&
              s.has_dynamic_waves == 0);
        check("P1: \"Y0.5\" is rejected (has=0, not a float)",
              lp_water_prim_parse_description("Y0.5", &s) == LP_OK &&
              s.has_dynamic_waves == 0);
        check("P1: empty description leaves Y absent",
              lp_water_prim_parse_description("", &s) == LP_OK &&
              s.has_dynamic_waves == 0);
        check("P1: later token wins (\"Y0 Y1\" -> 1)",
              lp_water_prim_parse_description("Y0 Y1", &s) == LP_OK &&
              s.has_dynamic_waves == 1 && s.dynamic_waves == 1);
    }

    /* R1: the per-sync resolve — absent is 1 (today's
     * animated surface), present 0 is 0 (frozen), present
     * 1 is 1. Only an explicit false freezes. */
    {
        check("R1: absent (0, 0) resolves to 1 (animated)",
              nearf(lp_water_prim_dynamic_waves_resolve(0, 0), 1.0f,
                    1e-6f));
        check("R1: absent (0, 1) resolves to 1 (value ignored)",
              nearf(lp_water_prim_dynamic_waves_resolve(0, 1), 1.0f,
                    1e-6f));
        check("R1: present 1 resolves to 1",
              nearf(lp_water_prim_dynamic_waves_resolve(1, 1), 1.0f,
                    1e-6f));
        check("R1: present 0 resolves to 0 (frozen)",
              nearf(lp_water_prim_dynamic_waves_resolve(1, 0), 0.0f,
                    1e-6f));
        check("R1: present nonzero (2) animates — only an "
              "explicit 0 freezes (\"== false\" semantics)",
              nearf(lp_water_prim_dynamic_waves_resolve(1, 2), 1.0f,
                    1e-6f));
    }

    /* W1: the wave-time gate (water.mat :189: t = uTime *
     * 0.5 * uDynamicWaves). At gate 0 the time is 0 for
     * any uTime, so the scroll offsets sit at their t = 0
     * values — the frozen snapshot keeps its spatial
     * variation, it is never flattened. */
    {
        check("W1: wave time at uTime 7.5, gate 1 is 3.75",
              nearf(lp_water_prim_dynamic_waves_wave_time(7.5f, 1.0f),
                    3.75f, 1e-6f));
        check("W1: wave time at uTime 7.5, gate 0 is 0",
              nearf(lp_water_prim_dynamic_waves_wave_time(7.5f, 0.0f),
                    0.0f, 1e-6f));
        check("W1: wave time at uTime 0, gate 1 is 0",
              nearf(lp_water_prim_dynamic_waves_wave_time(0.0f, 1.0f),
                    0.0f, 1e-6f));
        check("W1: wave time at uTime 10, gate 1 is 5",
              nearf(lp_water_prim_dynamic_waves_wave_time(10.0f, 1.0f),
                    5.0f, 1e-6f));
        check("W1: wave time at gate 0 is 0 at uTime 1 and "
              "at uTime 2 (frozen snapshot)",
              nearf(lp_water_prim_dynamic_waves_wave_time(1.0f, 0.0f),
                    0.0f, 1e-6f) &&
              nearf(lp_water_prim_dynamic_waves_wave_time(2.0f, 0.0f),
                    0.0f, 1e-6f));
        /* Scroll offsets at gate 0 equal the t = 0
         * position-only terms, at two different uTimes —
         * and they DO move at gate 1. Fixture: pos (10,
         * 20), dir1 (1, 0), dir2 (0, 1). */
        const double pos[2] = {10.0, 20.0};
        const double dir1[2] = {1.0, 0.0};
        const double dir2[2] = {0.0, 1.0};
        double b0[2], a0[2], l0[2];
        scroll_offsets_reference(pos, dir1, dir2, 0.0, b0, a0, l0);
        float t_gate0_a =
            lp_water_prim_dynamic_waves_wave_time(1.0f, 0.0f);
        float t_gate0_b =
            lp_water_prim_dynamic_waves_wave_time(5.0f, 0.0f);
        float t_gate1 =
            lp_water_prim_dynamic_waves_wave_time(5.0f, 1.0f);
        double ba[2], aa[2], la[2], bb[2], ab[2], lb[2];
        scroll_offsets_reference(pos, dir1, dir2, t_gate0_a, ba, aa, la);
        scroll_offsets_reference(pos, dir1, dir2, t_gate0_b, bb, ab, lb);
        double bg[2], ag[2], lg[2];
        scroll_offsets_reference(pos, dir1, dir2, t_gate1, bg, ag, lg);
        check("W1: scroll offsets at gate 0 equal the t=0 "
              "terms at uTime 1 and uTime 5",
              nearf((float)ba[0], (float)b0[0], 1e-5f) &&
              nearf((float)ba[1], (float)b0[1], 1e-5f) &&
              nearf((float)aa[0], (float)a0[0], 1e-5f) &&
              nearf((float)aa[1], (float)a0[1], 1e-5f) &&
              nearf((float)la[0], (float)l0[0], 1e-5f) &&
              nearf((float)la[1], (float)l0[1], 1e-5f) &&
              nearf((float)bb[0], (float)b0[0], 1e-5f) &&
              nearf((float)ab[0], (float)a0[0], 1e-5f) &&
              nearf((float)lb[0], (float)l0[0], 1e-5f));
        check("W1: scroll offsets at gate 1 DO move with "
              "uTime (big wave x shifts by t*0.055)",
              nearf((float)bg[0], (float)(b0[0] + 2.5 * 0.055),
                    1e-5f) &&
              nearf((float)ag[1], (float)(a0[1] + 2.5 * 0.13),
                    1e-5f));
        /* The frozen snapshot still varies across the
         * surface: two positions give different t = 0
         * offsets — the pattern is frozen, not flat. */
        const double pos2[2] = {30.0, 20.0};
        double b2[2], a2[2], l2[2];
        scroll_offsets_reference(pos2, dir1, dir2, 0.0, b2, a2, l2);
        check("W1: frozen offsets still vary across the "
              "surface (pos 10 vs 30 differ at t=0)",
              std::fabs(b2[0] - b0[0]) > 0.5);
    }

    /* A1: the analytic phase gate (water.mat :261: arg =
     * dot(direction[i], vWorld.xy) * frequency[i] +
     * uTime * uDynamicWaves * phase[i]). Trunk wave
     * tables (WaterPrimRenderer.kt :313-318, pinned by
     * cycle 97): frequency {17.951958, 12.566371,
     * 8.975979, 15.707963}, phase {1.73, 0.64, 1.27,
     * 0.9}, direction01 (1, 0.3, 0.4, 0.75),
     * direction23 (-0.5, 0.7, 0.63, -0.3). */
    {
        check("A1: phase term at uTime 7.5, phase 1.73, "
              "gate 1 is 12.975",
              nearf(lp_water_prim_dynamic_waves_analytic_phase(
                        7.5f, 1.73f, 1.0f),
                    12.975f, 1e-4f));
        check("A1: phase term at uTime 7.5, phase 1.73, "
              "gate 0 is 0",
              nearf(lp_water_prim_dynamic_waves_analytic_phase(
                        7.5f, 1.73f, 0.0f),
                    0.0f, 1e-6f));
        check("A1: phase term at uTime 2, phase 0.9, "
              "gate 1 is 1.8",
              nearf(lp_water_prim_dynamic_waves_analytic_phase(
                        2.0f, 0.9f, 1.0f),
                    1.8f, 1e-6f));
        /* All four trunk phases give a 0 term at gate 0. */
        const float phases[4] = {1.73f, 0.64f, 1.27f, 0.9f};
        int all_zero = 1;
        for (int i = 0; i < 4; i++) {
            if (!nearf(lp_water_prim_dynamic_waves_analytic_phase(
                            7.5f, phases[i], 0.0f),
                       0.0f, 1e-6f)) {
                all_zero = 0;
            }
        }
        check("A1: all four trunk phases give a 0 term at "
              "gate 0", all_zero);
        /* arg at gate 0 is dot * frequency alone (wave 0
         * and wave 3, pos (10, 20)); at gate 1 the phase
         * term joins (wave 0, uTime 2). */
        const float freq[4] = {17.951958f, 12.566371f, 8.975979f,
                               15.707963f};
        const float dirx[4] = {1.0f, 0.4f, -0.5f, 0.63f};
        const float diry[4] = {0.3f, 0.75f, 0.7f, -0.3f};
        const float px = 10.0f, py = 20.0f;
        float arg0_gate0 =
            (dirx[0] * px + diry[0] * py) * freq[0] +
            lp_water_prim_dynamic_waves_analytic_phase(2.0f,
                                                       phases[0],
                                                       0.0f);
        float arg3_gate0 =
            (dirx[3] * px + diry[3] * py) * freq[3] +
            lp_water_prim_dynamic_waves_analytic_phase(2.0f,
                                                       phases[3],
                                                       0.0f);
        float arg0_gate1 =
            (dirx[0] * px + diry[0] * py) * freq[0] +
            lp_water_prim_dynamic_waves_analytic_phase(2.0f,
                                                       phases[0],
                                                       1.0f);
        check("A1: arg at gate 0 is dot*frequency alone "
              "(waves 0 and 3)",
              nearf(arg0_gate0, (1.0f * 10.0f + 0.3f * 20.0f) *
                                    17.951958f,
                    1e-3f) &&
              nearf(arg3_gate0, (0.63f * 10.0f - 0.3f * 20.0f) *
                                    15.707963f,
                    1e-3f));
        check("A1: arg at gate 1 adds uTime*phase (wave 0, "
              "uTime 2: +3.46)",
              nearf(arg0_gate1, arg0_gate0 + 3.46f, 1e-3f));
    }

    /* K1: the wake is NOT gated — it reads raw uTime
     * (water.mat :154-156 call sites, :137 phase). At
     * gate 0 the wake phase still moves with uTime while
     * the wave time stays 0; S = 0 freezes the wake too
     * (S scales uTime itself), which is the Y-vs-S
     * split. */
    {
        check("K1: wake phase moves with uTime at gate 0 "
              "(sin(3) vs sin(0)) while wave time stays 0",
              std::fabs(wake_phase(1.0, 1.0) -
                        wake_phase(1.0, 2.0)) > 0.1 &&
              nearf(lp_water_prim_dynamic_waves_wave_time(1.0f,
                                                          0.0f),
                    0.0f, 1e-6f) &&
              nearf(lp_water_prim_dynamic_waves_wave_time(2.0f,
                                                          0.0f),
                    0.0f, 1e-6f));
        check("K1: wake phase at S=0 is identical at "
              "uTime 1 and uTime 5 (S freezes the wake)",
              nearf((float)wake_phase(1.0, 1.0f * 0.0f),
                    (float)wake_phase(1.0, 5.0f * 0.0f), 1e-6f));
        check("K1: wake phase at S=1 still moves (uTime 1 "
              "vs 5 differ)",
              std::fabs(wake_phase(1.0, 1.0) -
                        wake_phase(1.0, 5.0)) > 0.1);
    }

    /* F1: the per-sync feed model (WaterPrimRenderer.kt
     * :444) + the region-water constant
     * (EnvironmentRenderer.kt :186). */
    {
        check("F1: absent key feeds 1 (today's surface)",
              nearf(feed_dynamic_waves_value(0, 0), 1.0f, 1e-6f));
        check("F1: present 0 feeds 0 (frozen)",
              nearf(feed_dynamic_waves_value(1, 0), 0.0f, 1e-6f));
        check("F1: present 1 feeds 1",
              nearf(feed_dynamic_waves_value(1, 1), 1.0f, 1e-6f));
        check("F1: region water value is 1 (pinned "
              "constant, no description)",
              nearf(lp_water_prim_region_water_dynamic_waves(), 1.0f,
                    1e-6f));
        check("F1: two entries keep their own values "
              "(0 vs 1)",
              nearf(lp_water_prim_dynamic_waves_resolve(1, 0), 0.0f,
                    1e-6f) &&
              nearf(lp_water_prim_dynamic_waves_resolve(1, 1), 1.0f,
                    1e-6f));
    }

    /* M1: the sync-application model — uDynamicWaves
     * rides every sync, per kept prim, from that prim's
     * own params; the draw sync is the only applicator. */
    {
        float v0 = lp_water_prim_dynamic_waves_resolve(1, 0);
        float v1 = lp_water_prim_dynamic_waves_resolve(1, 1);
        check("M1: in one sync, the Y=0 prim is frozen "
              "(wave time 0) and the Y=1 prim is animated "
              "(wave time 3.75 at uTime 7.5)",
              nearf(lp_water_prim_dynamic_waves_wave_time(7.5f, v0),
                    0.0f, 1e-6f) &&
              nearf(lp_water_prim_dynamic_waves_wave_time(7.5f, v1),
                    3.75f, 1e-6f));
        float r1 = lp_water_prim_dynamic_waves_resolve(1, 0);
        float r2 = lp_water_prim_dynamic_waves_resolve(1, 0);
        check("M1: the value is stable across successive "
              "syncs",
              nearf(r1, 0.0f, 1e-6f) && nearf(r2, 0.0f, 1e-6f));
        check("M1: region water stays 1 while a prim "
              "resolves 0",
              nearf(lp_water_prim_region_water_dynamic_waves(), 1.0f,
                    1e-6f) &&
              nearf(lp_water_prim_dynamic_waves_resolve(1, 0), 0.0f,
                    1e-6f));
    }

    if (failures == 0) {
        std::printf("dynamic_waves_harness: all checks passed\n");
    } else {
        std::printf("dynamic_waves_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
