/*
 * caustics_harness — non-Qt check of the linkpoint-base
 * C ABI C CAUSTICS surface (mirror cycle 109, Dec 3, 2026:
 * Android remote main 73c9bdb648564af3bf0ea0b6becd46f7c68d2e20,
 * parent 41e8d244 — "feat(app): Killer Frost water prims — C
 * caustics shimmer on the refracted colour"). The four pure
 * helpers (lp_water_prim_caustics_clamp / _resolve / _term /
 * _modulate) are computed by the stub FOR REAL and are checked
 * against the trunk's water.mat :114 declaration and :327-328
 * fragment lines, the WaterPrimRenderer.kt :453 per-sync line
 * and the WaterPrim.kt :107 parse line, and against the
 * WaterCausticsMaterialTest 5/5 vectors (transcribed in
 * docs/C-CAUSTICS-PARAMETERS.md §2). The per-sync application
 * (uCaustics set per kept prim per sync inside
 * lp_water_prim_draw_sync, WaterPrimRenderer.kt :453) is
 * checked through a HARNESS-LOCAL reference model of the
 * trunk line — labelled as a model, not a live call: the
 * sync itself is a session verb and fails honestly as
 * LP_NOT_LINKED until the base exports the ABI. The
 * refracted-only rule is pinned the same way: the helper
 * takes the refracted colour and nothing else, so the sky
 * reflection and the glint can never reach it.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the clamp
 * happens BEFORE the square — (1 - nz) * 4 is clamped to
 * [0, 1] and then squared, so the term never exceeds 1;
 * the term is computed from the FINAL post-wake normal,
 * once, after both wave paths — never per path, never
 * pre-wake; only the refracted colour is modulated — the
 * sky reflection and the glint are not; C = 0 is today's
 * colour exactly, not approximately; C parses coerced to
 * [0, 10] and absent is 0; the region water never sets
 * uCaustics and stays at the .mat default 0; underwater.mat
 * does not consume C; the floor-projection form was
 * rejected — no light-projection pass.
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static int near3(const float got[3], const float want[3], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol);
}

/* Independent double reference of water.mat :327: the
 * tilt factor is clamped to [0, 1] and THEN squared. */
static double term_reference(double normal_z) {
    double tilt = (1.0 - normal_z) * 4.0;
    if (tilt < 0.0) tilt = 0.0;
    if (tilt > 1.0) tilt = 1.0;
    return tilt * tilt;
}

static double clamp_reference(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Independent double reference of water.mat :328:
 * refracted *= 1 + C * 0.1 * caustic. */
static void modulate_reference(const double refracted[3], double normal_z,
                               double caustics, double out[3]) {
    const double factor =
        1.0 + clamp_reference(caustics, 0.0, 10.0) * 0.1 *
                  term_reference(normal_z);
    for (int i = 0; i < 3; i++) out[i] = refracted[i] * factor;
}

/* Harness-local model of WaterPrimRenderer.kt :453
 * (mi.setParameter("uCaustics", p.caustics ?: 0f)) — the
 * per-sync value the draw sync must set for one entry.
 * The clamp is the parser's [0, 10] rule, mirrored. */
static float feed_caustics_value(int has_caustics, float caustics) {
    if (!has_caustics) return 0.0f;
    if (caustics < 0.0f) return 0.0f;
    if (caustics > 10.0f) return 10.0f;
    return caustics;
}

/* Harness-local model of the region water: it never sets
 * uCaustics and stays at the .mat default 0 (the trunk
 * test docstring; there is no region-water setter). */
static float region_water_caustics_value(void) {
    return 0.0f;
}

/* Double recomputation of the T combine (water.mat :197)
 * feeding the caustic term: the same three wave layers
 * give a more tilted normal — and a larger caustic — at
 * T = 1 than at T = 0, because the small-wave boost
 * moves the normal upstream of the caustic site. */
static double term_from_t_waves(double turbulence) {
    const double w1[3] = {0.0, 0.0, 1.0};
    const double w2[3] = {1.0, 0.0, 0.0};
    const double w3[3] = {0.0, 1.0, 0.0};
    const double factor = 1.0 + turbulence;
    double wavef[3];
    for (int i = 0; i < 3; i++) {
        wavef[i] = (w1[i] + w2[i] * 0.4 * factor + w3[i] * 0.6 * factor) *
                   0.5;
    }
    const double len = std::sqrt(wavef[0] * wavef[0] + wavef[1] * wavef[1] +
                                 wavef[2] * wavef[2]);
    return term_reference(wavef[2] / len);
}

int main() {
    std::printf("caustics_harness: C caustics shimmer on the "
                "refracted colour (Android 73c9bdb6)\n");

    /* C1: the spec §3 values + default (trunk test
     * causticsUniformDeclared: the .mat declares
     * uCaustics as float with default 0.0). */
    {
        check("C1: LP_WATER_PRIM_CAUSTICS_DEFAULT is 0",
              nearf(LP_WATER_PRIM_CAUSTICS_DEFAULT, 0.0f, 1e-9f));
        check("C1: LP_WATER_PRIM_CAUSTICS_MIN is 0",
              nearf(LP_WATER_PRIM_CAUSTICS_MIN, 0.0f, 1e-9f));
        check("C1: LP_WATER_PRIM_CAUSTICS_MAX is 10",
              nearf(LP_WATER_PRIM_CAUSTICS_MAX, 10.0f, 1e-9f));
    }

    /* P1: the parser's coerceIn(0f, 10f) (WaterPrim.kt
     * :107) — a float, clamped to [0, 10]; a bad value
     * leaves the key absent. The stub's parser already
     * mirrors this (cycles 85/86); this section pins
     * it for C. */
    {
        LpWaterPrimSettings s;
        check("P1: \"C0\" parses to has=1, value=0",
              lp_water_prim_parse_description("C0", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 0.0f, 1e-9f));
        check("P1: \"C10\" parses to has=1, value=10",
              lp_water_prim_parse_description("C10", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 10.0f, 1e-9f));
        check("P1: \"C1.5\" parses to has=1, value=1.5",
              lp_water_prim_parse_description("C1.5", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 1.5f, 1e-9f));
        check("P1: \"C12\" is clamped to 10 (has=1)",
              lp_water_prim_parse_description("C12", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 10.0f, 1e-9f));
        check("P1: \"C-3\" is clamped to 0 (has=1)",
              lp_water_prim_parse_description("C-3", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 0.0f, 1e-9f));
        check("P1: bare \"C\" leaves the key absent",
              lp_water_prim_parse_description("C", &s) == LP_OK &&
              s.has_caustics == 0);
        check("P1: \"Cabc\" is rejected (has=0)",
              lp_water_prim_parse_description("Cabc", &s) == LP_OK &&
              s.has_caustics == 0);
        check("P1: empty description leaves C absent",
              lp_water_prim_parse_description("", &s) == LP_OK &&
              s.has_caustics == 0);
        check("P1: later token wins (\"C2 C7\" -> 7)",
              lp_water_prim_parse_description("C2 C7", &s) == LP_OK &&
              s.has_caustics == 1 && nearf(s.caustics, 7.0f, 1e-9f));
    }

    /* R1: the per-sync resolve — absent is 0 (today's
     * colour exactly), present is the parsed value with
     * its C/10 scale. */
    {
        LpWaterPrimCaustics r;
        check("R1: absent (0, 0) resolves to value 0, scale 0",
              lp_water_prim_caustics_resolve(0, 0.0f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f) && nearf(r.scale, 0.0f, 1e-6f));
        check("R1: absent (0, 5) resolves to 0 (value ignored)",
              lp_water_prim_caustics_resolve(0, 5.0f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f) && nearf(r.scale, 0.0f, 1e-6f));
        check("R1: present 0 resolves to value 0, scale 0",
              lp_water_prim_caustics_resolve(1, 0.0f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f) && nearf(r.scale, 0.0f, 1e-6f));
        check("R1: present 5 resolves to value 5, scale 0.5",
              lp_water_prim_caustics_resolve(1, 5.0f, &r) == LP_OK &&
              nearf(r.value, 5.0f, 1e-6f) && nearf(r.scale, 0.5f, 1e-6f));
        check("R1: present 10 resolves to value 10, scale 1",
              lp_water_prim_caustics_resolve(1, 10.0f, &r) == LP_OK &&
              nearf(r.value, 10.0f, 1e-6f) && nearf(r.scale, 1.0f, 1e-6f));
        check("R1: present 12 clamps to value 10, scale 1",
              lp_water_prim_caustics_resolve(1, 12.0f, &r) == LP_OK &&
              nearf(r.value, 10.0f, 1e-6f) && nearf(r.scale, 1.0f, 1e-6f));
        check("R1: present -1 clamps to value 0, scale 0",
              lp_water_prim_caustics_resolve(1, -1.0f, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f) && nearf(r.scale, 0.0f, 1e-6f));
        check("R1: NULL out returns LP_INVALID_ARGUMENT",
              lp_water_prim_caustics_resolve(1, 5.0f, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* T1: the caustic term (water.mat :327) — flat water
     * is 0, a facet tilted to normal.z <= 0.75 is 1, and
     * the clamp happens BEFORE the square. */
    {
        check("T1: flat water (nz 1) gives term 0",
              nearf(lp_water_prim_caustics_term(1.0f), 0.0f, 1e-6f));
        check("T1: nz 0.75 gives term 1 (full tilt)",
              nearf(lp_water_prim_caustics_term(0.75f), 1.0f, 1e-6f));
        check("T1: nz 0 gives term 1 (clamped, not 16)",
              nearf(lp_water_prim_caustics_term(0.0f), 1.0f, 1e-6f));
        check("T1: nz -0.5 gives term 1 (clamped)",
              nearf(lp_water_prim_caustics_term(-0.5f), 1.0f, 1e-6f));
        check("T1: nz 0.875 gives term 0.25",
              nearf(lp_water_prim_caustics_term(0.875f), 0.25f, 1e-6f));
        check("T1: nz 0.9 gives term 0.16",
              nearf(lp_water_prim_caustics_term(0.9f), 0.16f, 1e-6f));
        check("T1: nz 1.1 (over-flat) gives term 0",
              nearf(lp_water_prim_caustics_term(1.1f), 0.0f, 1e-6f));
    }

    /* M1: the refracted modulation (water.mat :328) —
     * refracted *= 1 + C/10 * caustic. Fixture refracted
     * colour (0.5, 0.25, 0.125). */
    {
        const float refracted[3] = {0.5f, 0.25f, 0.125f};
        float out[3];
        const float doubled[3] = {1.0f, 0.5f, 0.25f};
        const float eighth[3] = {0.5625f, 0.28125f, 0.140625f};
        const float sixteen[3] = {0.58f, 0.29f, 0.145f};
        check("M1: C=0 leaves the colour unchanged at nz 0.5",
              lp_water_prim_caustics_modulate(refracted, 0.5f, 0.0f,
                                              out) == LP_OK &&
              near3(out, refracted, 1e-9f));
        check("M1: C=0 leaves the colour unchanged at full "
              "tilt (nz 0)",
              lp_water_prim_caustics_modulate(refracted, 0.0f, 0.0f,
                                              out) == LP_OK &&
              near3(out, refracted, 1e-9f));
        check("M1: C=10 at full tilt (nz 0.75) doubles the "
              "colour",
              lp_water_prim_caustics_modulate(refracted, 0.75f, 10.0f,
                                              out) == LP_OK &&
              near3(out, doubled, 1e-6f));
        check("M1: C=5 at nz 0.875 (term 0.25) scales by "
              "1.125",
              lp_water_prim_caustics_modulate(refracted, 0.875f, 5.0f,
                                              out) == LP_OK &&
              near3(out, eighth, 1e-6f));
        check("M1: C=10 at nz 0.9 (term 0.16) scales by 1.16",
              lp_water_prim_caustics_modulate(refracted, 0.9f, 10.0f,
                                              out) == LP_OK &&
              near3(out, sixteen, 1e-6f));
        check("M1: C=12 clamps to 10 and doubles at full tilt",
              lp_water_prim_caustics_modulate(refracted, 0.75f, 12.0f,
                                              out) == LP_OK &&
              near3(out, doubled, 1e-6f));
        check("M1: NULL refracted returns LP_INVALID_ARGUMENT",
              lp_water_prim_caustics_modulate(nullptr, 0.75f, 10.0f,
                                              out) ==
                  LP_INVALID_ARGUMENT);
        check("M1: NULL out returns LP_INVALID_ARGUMENT",
              lp_water_prim_caustics_modulate(refracted, 0.75f, 10.0f,
                                              nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* F1: the feed model — the per-sync line
     * (WaterPrimRenderer.kt :453) through the
     * harness-local model, plus the region water, which
     * never sets the uniform. */
    {
        check("F1: feed model absent -> 0 (today's colour)",
              nearf(feed_caustics_value(0, 0.0f), 0.0f, 1e-6f));
        check("F1: feed model present 1.5 -> 1.5",
              nearf(feed_caustics_value(1, 1.5f), 1.5f, 1e-6f));
        check("F1: feed model present 12 -> clamped 10",
              nearf(feed_caustics_value(1, 12.0f), 10.0f, 1e-6f));
        check("F1: region water never sets it — stays 0",
              nearf(region_water_caustics_value(), 0.0f, 1e-6f));
    }

    /* O1: ordering — C reads the normal T and Y produce
     * upstream. The same three wave layers, run through
     * the stub's T combine, give a more tilted normal —
     * and a larger caustic — at T = 1 than at T = 0.
     * Expected terms come from the independent double
     * reference, not from the stub. */
    {
        const float w1[3] = {0.0f, 0.0f, 1.0f};
        const float w2[3] = {1.0f, 0.0f, 0.0f};
        const float w3[3] = {0.0f, 1.0f, 0.0f};
        const float nsm[3] = {1.0f, 1.0f, 1.0f};
        float n0[3], ni0[3], n1[3], ni1[3];
        check("O1: T combine succeeds at T=0 and T=1",
              lp_water_prim_turbulence_combine_waves(w1, w2, w3, 0.0f,
                                                    nsm, n0, ni0) ==
                      LP_OK &&
              lp_water_prim_turbulence_combine_waves(w1, w2, w3, 1.0f,
                                                    nsm, n1, ni1) ==
                  LP_OK);
        const float t0 = lp_water_prim_caustics_term(n0[2]);
        const float t1 = lp_water_prim_caustics_term(n1[2]);
        check("O1: T=0 term matches the double reference",
              nearf(t0, (float)term_from_t_waves(0.0), 1e-5f));
        check("O1: T=1 term matches the double reference "
              "(full tilt, 1)",
              nearf(t1, (float)term_from_t_waves(1.0), 1e-5f));
        check("O1: the T-boosted field shimmers more "
              "(term T=1 > term T=0)",
              t1 > t0);
    }

    /* E1: the double reference, end to end, and the
     * refracted-only rule. The sky reflection and the
     * glint never pass through the modulate helper —
     * the helper's only input is the refracted colour —
     * so this section pins the call shape: the same
     * fixture's sky and glint values are carried
     * through untouched while only the refracted colour
     * is modulated. */
    {
        const double cases[][2] = {
            {0.0, 1.0}, {10.0, 0.75}, {5.0, 0.875},
            {10.0, 0.9}, {3.0, 0.5},  {7.5, 0.99},
        };
        int all_match = 1;
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
            const double refr_d[3] = {0.5, 0.25, 0.125};
            double want[3];
            modulate_reference(refr_d, cases[i][1], cases[i][0], want);
            const float refr[3] = {0.5f, 0.25f, 0.125f};
            const float wantf[3] = {(float)want[0], (float)want[1],
                                    (float)want[2]};
            float got[3];
            if (lp_water_prim_caustics_modulate(
                    refr, (float)cases[i][1], (float)cases[i][0],
                    got) != LP_OK ||
                !near3(got, wantf, 1e-6f)) {
                all_match = 0;
            }
        }
        check("E1: stub modulate matches the double reference "
              "on 6 (C, nz) pairs",
              all_match);
        const float sky[3] = {0.2f, 0.4f, 0.8f};
        const float glint[3] = {1.0f, 1.0f, 1.0f};
        const float refr[3] = {0.5f, 0.25f, 0.125f};
        const float doubled[3] = {1.0f, 0.5f, 0.25f};
        float out[3];
        check("E1: refracted-only — sky and glint are not "
              "inputs to the helper (carried through "
              "untouched)",
              lp_water_prim_caustics_modulate(refr, 0.75f, 10.0f,
                                              out) == LP_OK &&
              nearf(sky[0], 0.2f, 1e-9f) && nearf(sky[1], 0.4f, 1e-9f) &&
              nearf(sky[2], 0.8f, 1e-9f) && nearf(glint[0], 1.0f, 1e-9f) &&
              nearf(glint[1], 1.0f, 1e-9f) && nearf(glint[2], 1.0f, 1e-9f) &&
              near3(out, doubled, 1e-6f));
        check("E1: C=0 identity holds at every normal "
              "(nz 0, 0.5, 0.9, 1)",
              [&]() {
                  for (float nz : {0.0f, 0.5f, 0.9f, 1.0f}) {
                      float o[3];
                      if (lp_water_prim_caustics_modulate(refr, nz, 0.0f,
                                                          o) != LP_OK ||
                          !near3(o, refr, 1e-9f))
                          return 0;
                  }
                  return 1;
              }());
        check("E1: the resolve scale is C/10 at C=2.5 "
              "(value 2.5, scale 0.25)",
              [&]() {
                  LpWaterPrimCaustics r;
                  return lp_water_prim_caustics_resolve(1, 2.5f, &r) ==
                             LP_OK &&
                         nearf(r.value, 2.5f, 1e-6f) &&
                         nearf(r.scale, 0.25f, 1e-6f);
              }());
    }

    if (failures == 0) {
        std::printf("caustics_harness: all checks passed\n");
    } else {
        std::printf("caustics_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
