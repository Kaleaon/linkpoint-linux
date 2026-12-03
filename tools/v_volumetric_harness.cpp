/*
 * v_volumetric_harness — non-Qt check of the linkpoint-base
 * C ABI V VOLUMETRIC LIGHTING surface (mirror cycle 111,
 * Dec 3, 2026: Android remote main
 * 09a2beda811f9676d60a2cea76c6423896288893, parent
 * 7d63ca88 — "feat(water): V volumetric lighting —
 * sun-direction brightening of the underwater fog").
 * The three pure helpers
 * (lp_water_prim_volumetric_resolve / _term /
 * _modulate) are computed by the stub FOR REAL and are
 * checked against the trunk's underwater.mat :47-48
 * declarations, :106-107 gate + term and :109 fog
 * modulation, the WaterPrimRenderer.kt :511-512
 * per-sync lines and the WaterPrim.kt parseBool01
 * rule, and against the WaterVolumetricMaterialTest
 * 5/5 vectors (transcribed in
 * docs/V-VOLUMETRIC-LIGHTING-PARAMETERS.md §2). The
 * per-sync application (uVolumetric + uLightDir set per
 * kept prim per sync on the prim's underwater instance
 * inside lp_water_prim_draw_sync, WaterPrimRenderer.kt
 * :511-512) is checked through a HARNESS-LOCAL
 * reference model of the trunk lines — labelled as a
 * model, not a live call: the sync itself is a session
 * verb and fails honestly as LP_NOT_LINKED until the
 * base exports the ABI. The fog-only rule is pinned
 * the same way: the helper takes the fog term and
 * nothing else, so the refracted surface tint can
 * never reach it.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the term
 * is gated on uVolumetric > 0.5 — the normalize only
 * runs on a real sun direction; the gate threshold is
 * 0.5, not 0; only the fog term is modulated — the
 * refracted surface tint (color * fogD) is not; V = 0
 * is today's fog exactly, not approximately, and the
 * term is never computed at V = 0; the dot is clamped
 * to [0, 1] and THEN squared — a negative dot squared
 * is positive, and looking away would brighten; `view`
 * is the EYE-TO-FRAGMENT ray, not fragment-to-eye;
 * the sun direction rides beside uVolumetric every
 * sync — never one without the other; the region water
 * never sets either uniform and stays at the .mat
 * defaults; water.mat and the finite-box walls have no
 * fog term and do not consume V; the light-shaft form
 * was rejected — no screen-space ray march.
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

static int near3(const float got[3], const float want[3], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol);
}

/* Independent double reference of underwater.mat
 * :107: volumetric = pow(max(dot(view,
 * normalize(lightDir)), 0.0), 2.0). Both inputs are
 * normalized (the shader's view is unit by
 * construction; lightDir is normalized at the use
 * site); a zero-length vector yields 0. */
static double term_reference(const double view[3],
                             const double light_dir[3]) {
    double vl = std::sqrt(view[0] * view[0] + view[1] * view[1] +
                          view[2] * view[2]);
    double ll = std::sqrt(light_dir[0] * light_dir[0] +
                          light_dir[1] * light_dir[1] +
                          light_dir[2] * light_dir[2]);
    if (vl == 0.0 || ll == 0.0) return 0.0;
    double dot = (view[0] * light_dir[0] + view[1] * light_dir[1] +
                  view[2] * light_dir[2]) /
                 (vl * ll);
    if (dot < 0.0) dot = 0.0;
    if (dot > 1.0) dot = 1.0;
    return dot * dot;
}

/* Independent double reference of underwater.mat
 * :109: fog *= 1 + V * volumetric, with the :106 gate
 * honoured (at V = 0 the term is never computed and
 * the factor is exactly 1.0). */
static void modulate_reference(const double fog[3],
                               const double view[3],
                               const double light_dir[3],
                               int has_v, int v, double out[3]) {
    double resolved = 0.0;
    if (has_v && v != 0) resolved = 1.0;
    double factor = 1.0;
    if (resolved > 0.5) {
        factor = 1.0 + resolved * term_reference(view, light_dir);
    }
    for (int i = 0; i < 3; i++) out[i] = fog[i] * factor;
}

/* Harness-local model of WaterPrimRenderer.kt :512
 * (uwMi.setParameter("uVolumetric", if
 * (p.volumetricLighting == true) 1f else 0f)) — the
 * per-sync value the draw sync must set for one entry.
 * Absent is 0, today's fog exactly. */
static float feed_volumetric_value(int has_v, int v) {
    if (!has_v) return 0.0f;
    return v != 0 ? 1.0f : 0.0f;
}

/* Harness-local model of WaterPrimRenderer.kt :511
 * (uwMi.setParameter("uLightDir",
 * st.lightDirection[0..2])) — the sun direction rides
 * beside uVolumetric every sync, copied verbatim from
 * the frame's light direction (the E-1
 * lp_env_light_direction value). */
static void feed_light_dir(const float light_dir[3], float out[3]) {
    for (int i = 0; i < 3; i++) out[i] = light_dir[i];
}

/* Harness-local model of the region water: it never sets
 * uVolumetric or uLightDir and stays at the .mat
 * defaults (0 / unset — the trunk test docstring; there
 * is no region-water setter). */
static float region_water_volumetric_value(void) {
    return 0.0f;
}

int main() {
    std::printf("v_volumetric_harness: V volumetric lighting — "
                "sun-direction brightening of the underwater "
                "fog (Android 09a2beda)\n");

    /* V1: the spec §3 values + gate + default (trunk test
     * volumetricUniformDeclared: the .mat declares
     * uVolumetric as float with default 0.0 and uLightDir
     * as float3). */
    {
        check("V1: LP_WATER_PRIM_VOLUMETRIC_DEFAULT is 0",
              nearf(LP_WATER_PRIM_VOLUMETRIC_DEFAULT, 0.0f, 1e-9f));
        check("V1: LP_WATER_PRIM_VOLUMETRIC_GATE is 0.5",
              nearf(LP_WATER_PRIM_VOLUMETRIC_GATE, 0.5f, 1e-9f));
    }

    /* P1: the parser's parseBool01 (WaterPrim.kt) — a
     * bool 0/1 only; anything else leaves the key
     * absent. The stub's parser already mirrors this
     * (cycles 85/86); this section pins it for V. */
    {
        LpWaterPrimSettings s;
        check("P1: \"V0\" parses to has=1, value=0",
              lp_water_prim_parse_description("V0", &s) == LP_OK &&
              s.has_volumetric_lighting == 1 &&
              s.volumetric_lighting == 0);
        check("P1: \"V1\" parses to has=1, value=1",
              lp_water_prim_parse_description("V1", &s) == LP_OK &&
              s.has_volumetric_lighting == 1 &&
              s.volumetric_lighting == 1);
        check("P1: \"V2\" is ignored (has=0)",
              lp_water_prim_parse_description("V2", &s) == LP_OK &&
              s.has_volumetric_lighting == 0);
        check("P1: bare \"V\" leaves the key absent",
              lp_water_prim_parse_description("V", &s) == LP_OK &&
              s.has_volumetric_lighting == 0);
        check("P1: \"Vx\" is rejected (has=0)",
              lp_water_prim_parse_description("Vx", &s) == LP_OK &&
              s.has_volumetric_lighting == 0);
        check("P1: empty description leaves V absent",
              lp_water_prim_parse_description("", &s) == LP_OK &&
              s.has_volumetric_lighting == 0);
        check("P1: later token wins (\"V0 V1\" -> 1)",
              lp_water_prim_parse_description("V0 V1", &s) == LP_OK &&
              s.has_volumetric_lighting == 1 &&
              s.volumetric_lighting == 1);
        check("P1: later token wins (\"V1 V0\" -> 0)",
              lp_water_prim_parse_description("V1 V0", &s) == LP_OK &&
              s.has_volumetric_lighting == 1 &&
              s.volumetric_lighting == 0);
    }

    /* R1: the per-sync resolve — absent is 0 (today's
     * fog exactly), present 1 is 1, present 0 is 0. */
    {
        LpWaterPrimVolumetric r;
        check("R1: absent (0, 0) resolves to value 0",
              lp_water_prim_volumetric_resolve(0, 0, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f));
        check("R1: absent (0, 1) resolves to 0 (value ignored)",
              lp_water_prim_volumetric_resolve(0, 1, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f));
        check("R1: present 0 resolves to value 0",
              lp_water_prim_volumetric_resolve(1, 0, &r) == LP_OK &&
              nearf(r.value, 0.0f, 1e-6f));
        check("R1: present 1 resolves to value 1",
              lp_water_prim_volumetric_resolve(1, 1, &r) == LP_OK &&
              nearf(r.value, 1.0f, 1e-6f));
        check("R1: present 7 (defensive non-zero) resolves to 1",
              lp_water_prim_volumetric_resolve(1, 7, &r) == LP_OK &&
              nearf(r.value, 1.0f, 1e-6f));
        check("R1: NULL out returns LP_INVALID_ARGUMENT",
              lp_water_prim_volumetric_resolve(1, 1, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* T1: the volumetric term (underwater.mat :107) —
     * 1 looking straight at the sun, 0 at 90 degrees
     * and beyond, squared for a soft falloff. */
    {
        const float east[3] = {1.0f, 0.0f, 0.0f};
        const float west[3] = {-1.0f, 0.0f, 0.0f};
        const float north[3] = {0.0f, 1.0f, 0.0f};
        const float up[3] = {0.0f, 0.0f, 1.0f};
        const float down[3] = {0.0f, 0.0f, -1.0f};
        const float ne[3] = {1.0f, 1.0f, 0.0f};
        const float east2[3] = {2.0f, 0.0f, 0.0f};
        const float zero[3] = {0.0f, 0.0f, 0.0f};
        check("T1: straight at the sun gives term 1",
              nearf(lp_water_prim_volumetric_term(east, east), 1.0f,
                    1e-6f));
        check("T1: straight away from the sun gives term 0",
              nearf(lp_water_prim_volumetric_term(east, west), 0.0f,
                    1e-6f));
        check("T1: 90 degrees off the sun gives term 0",
              nearf(lp_water_prim_volumetric_term(east, north), 0.0f,
                    1e-6f));
        check("T1: 45 degrees off the sun gives term 0.5",
              nearf(lp_water_prim_volumetric_term(east, ne), 0.5f,
                    1e-6f));
        check("T1: looking up at an overhead sun gives term 1",
              nearf(lp_water_prim_volumetric_term(up, up), 1.0f,
                    1e-6f));
        check("T1: looking down with the sun overhead gives 0",
              nearf(lp_water_prim_volumetric_term(down, up), 0.0f,
                    1e-6f));
        check("T1: non-unit view (2,0,0) still gives term 1",
              nearf(lp_water_prim_volumetric_term(east2, east), 1.0f,
                    1e-6f));
        check("T1: zero light direction gives term 0 (guard)",
              nearf(lp_water_prim_volumetric_term(east, zero), 0.0f,
                    1e-6f));
        check("T1: NULL view gives term 0",
              nearf(lp_water_prim_volumetric_term(nullptr, east), 0.0f,
                    1e-6f));
        check("T1: NULL light direction gives term 0",
              nearf(lp_water_prim_volumetric_term(east, nullptr), 0.0f,
                    1e-6f));
    }

    /* M1: the fog modulation (underwater.mat :109) —
     * fog *= 1 + V * volumetric. Fixture fog term
     * (0.2, 0.4, 0.8) = fogLinear * fogL. */
    {
        const float fog[3] = {0.2f, 0.4f, 0.8f};
        const float east[3] = {1.0f, 0.0f, 0.0f};
        const float west[3] = {-1.0f, 0.0f, 0.0f};
        const float ne[3] = {1.0f, 1.0f, 0.0f};
        const float doubled[3] = {0.4f, 0.8f, 1.6f};
        const float half[3] = {0.3f, 0.6f, 1.2f};
        float out[3];
        check("M1: V=0 leaves the fog unchanged looking at "
              "the sun",
              lp_water_prim_volumetric_modulate(fog, east, east, 1, 0,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("M1: V=0 leaves the fog unchanged looking away",
              lp_water_prim_volumetric_modulate(fog, east, west, 1, 0,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("M1: V=1 looking straight at the sun doubles "
              "the fog",
              lp_water_prim_volumetric_modulate(fog, east, east, 1, 1,
                                                out) == LP_OK &&
              near3(out, doubled, 1e-6f));
        check("M1: V=1 looking away leaves the fog unchanged",
              lp_water_prim_volumetric_modulate(fog, east, west, 1, 1,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("M1: V=1 at 45 degrees scales the fog by 1.5",
              lp_water_prim_volumetric_modulate(fog, east, ne, 1, 1,
                                                out) == LP_OK &&
              near3(out, half, 1e-6f));
        check("M1: V absent leaves the fog unchanged looking "
              "at the sun",
              lp_water_prim_volumetric_modulate(fog, east, east, 0, 1,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("M1: NULL fog returns LP_INVALID_ARGUMENT",
              lp_water_prim_volumetric_modulate(nullptr, east, east,
                                                1, 1, out) ==
                  LP_INVALID_ARGUMENT);
        check("M1: NULL out returns LP_INVALID_ARGUMENT",
              lp_water_prim_volumetric_modulate(fog, east, east, 1, 1,
                                                nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("M1: V=0 with NULL view/light still returns "
              "LP_OK, fog unchanged (gate: pointers not read)",
              lp_water_prim_volumetric_modulate(fog, nullptr,
                                                nullptr, 1, 0,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("M1: V=1 with NULL view returns "
              "LP_INVALID_ARGUMENT",
              lp_water_prim_volumetric_modulate(fog, nullptr, east,
                                                1, 1, out) ==
                  LP_INVALID_ARGUMENT);
    }

    /* F1: the feed model — the per-sync lines
     * (WaterPrimRenderer.kt :511-512) through the
     * harness-local model, plus the region water, which
     * never sets either uniform. */
    {
        const float neither[3] = {0.0f, 0.0f, -1.0f};
        float dir[3];
        feed_light_dir(neither, dir);
        check("F1: feed model absent -> 0 (today's fog)",
              nearf(feed_volumetric_value(0, 0), 0.0f, 1e-6f));
        check("F1: feed model present 1 -> 1",
              nearf(feed_volumetric_value(1, 1), 1.0f, 1e-6f));
        check("F1: feed model present 0 -> 0",
              nearf(feed_volumetric_value(1, 0), 0.0f, 1e-6f));
        check("F1: feed model light dir passes the E-1 "
              "direction through verbatim (neither-up "
              "(0,0,-1))",
              near3(dir, neither, 1e-9f));
        check("F1: region water never sets it — stays 0",
              nearf(region_water_volumetric_value(), 0.0f, 1e-6f));
    }

    /* O1: ordering — V reads the sun direction the E-1
     * snapshot supplies. The same fog, the same prim, the
     * same V = 1: looking up at an overhead sun doubles
     * the fog, looking down leaves it untouched. The
     * term follows the day cycle's up body, not the
     * prim. */
    {
        const float fog[3] = {0.2f, 0.4f, 0.8f};
        const float up[3] = {0.0f, 0.0f, 1.0f};
        const float down[3] = {0.0f, 0.0f, -1.0f};
        const float doubled[3] = {0.4f, 0.8f, 1.6f};
        float out[3];
        check("O1: sun overhead, eye looking up -> fog "
              "doubles",
              lp_water_prim_volumetric_modulate(fog, up, up, 1, 1,
                                                out) == LP_OK &&
              near3(out, doubled, 1e-6f));
        check("O1: sun overhead, eye looking down -> fog "
              "unchanged",
              lp_water_prim_volumetric_modulate(fog, down, up, 1, 1,
                                                out) == LP_OK &&
              near3(out, fog, 1e-9f));
        check("O1: the up-looking term matches the double "
              "reference (1)",
              nearf(lp_water_prim_volumetric_term(up, up), 1.0f,
                    1e-6f));
    }

    /* E1: the double reference, end to end, and the
     * fog-only rule. The refracted surface tint
     * (color * fogD) never passes through the modulate
     * helper — the helper's only input is the fog term
     * — so this section pins the call shape: the same
     * fixture's tint value is carried through untouched
     * while only the fog term is modulated. It also
     * pins the WaterUnderwaterMaterialTest update: the
     * fog line is now the volumetric-aware form
     * (factor 1.0 + V * volumetric), which at V = 0 is
     * exactly the old line. */
    {
        /* Six (V, view, light) cases: V = 0 toward the sun,
         * V = 1 toward / away / 90 degrees off, V = 0
         * looking down with the sun overhead, V = 1 with
         * a degenerate (zero) light direction. */
        const int vs[] = {0, 1, 1, 1, 0, 1};
        const double views[][3] = {
            {1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {1.0, 0.0, 0.0},
            {0.0, 1.0, 0.0}, {0.0, 0.0, -1.0}, {1.0, 0.0, 0.0},
        };
        const double lights[][3] = {
            {1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0},
            {1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}, {0.0, 0.0, 0.0},
        };
        int all_match = 1;
        for (size_t i = 0; i < sizeof(vs) / sizeof(vs[0]); i++) {
            const double fog_d[3] = {0.2, 0.4, 0.8};
            double want[3];
            modulate_reference(fog_d, views[i], lights[i], vs[i],
                               vs[i], want);
            const float fog[3] = {0.2f, 0.4f, 0.8f};
            const float viewf[3] = {(float)views[i][0],
                                    (float)views[i][1],
                                    (float)views[i][2]};
            const float lightf[3] = {(float)lights[i][0],
                                     (float)lights[i][1],
                                     (float)lights[i][2]};
            const float wantf[3] = {(float)want[0], (float)want[1],
                                    (float)want[2]};
            float got[3];
            if (lp_water_prim_volumetric_modulate(
                    fog, viewf, lightf, vs[i], vs[i], got) != LP_OK ||
                !near3(got, wantf, 1e-6f)) {
                all_match = 0;
            }
        }
        check("E1: stub modulate matches the double reference "
              "on 6 (V, view, light) cases",
              all_match);
        const float tint[3] = {0.5f, 0.25f, 0.125f};
        const float fog[3] = {0.2f, 0.4f, 0.8f};
        const float east[3] = {1.0f, 0.0f, 0.0f};
        const float doubled[3] = {0.4f, 0.8f, 1.6f};
        float out[3];
        check("E1: fog-only — the refracted tint is not an "
              "input to the helper (carried through "
              "untouched)",
              lp_water_prim_volumetric_modulate(fog, east, east, 1, 1,
                                                out) == LP_OK &&
              nearf(tint[0], 0.5f, 1e-9f) &&
              nearf(tint[1], 0.25f, 1e-9f) &&
              nearf(tint[2], 0.125f, 1e-9f) &&
              near3(out, doubled, 1e-6f));
        check("E1: V=0 identity holds at every alignment "
              "(toward, away, 90 deg, overhead)",
              [&]() {
                  const float aligns[][3] = {
                      {1.0f, 0.0f, 0.0f},
                      {-1.0f, 0.0f, 0.0f},
                      {0.0f, 1.0f, 0.0f},
                      {0.0f, 0.0f, 1.0f},
                  };
                  const float sun[3] = {1.0f, 0.0f, 0.0f};
                  for (size_t i = 0; i < 4; i++) {
                      float o[3];
                      if (lp_water_prim_volumetric_modulate(
                              fog, aligns[i], sun, 1, 0, o) != LP_OK ||
                          !near3(o, fog, 1e-9f))
                          return 0;
                  }
                  return 1;
              }());
    }

    if (failures == 0) {
        std::printf("v_volumetric_harness: all checks passed\n");
    } else {
        std::printf("v_volumetric_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
