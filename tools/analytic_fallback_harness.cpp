/*
 * analytic_fallback_harness — non-Qt check of the linkpoint-base
 * C ABI analytic four-wave fallback surface (mirror cycle 97,
 * Dec 3, 2026: Android remote main
 * 20ed52435f506029ec9a278738b070891ccfe800, parent 1e424b26 —
 * "feat(app): Killer Frost water prims — T turbulence on prim
 * water", the SAME trunk commit cycle 96 pinned for T). The
 * three pure helpers (lp_water_prim_analytic_slope /
 * _fresnel / _normal) are computed by the stub FOR REAL and
 * are checked against the trunk's water.mat :220-254
 * analytic branch verbatim, through an independent double
 * reference model of the whole branch, and against the
 * WaterPrimRenderer.kt :313-318 wave tables. The per-sync
 * application (wave tables once at create, uTime /
 * uPixelAngle / uFresnelScale / uFresnelOffset / uTurbulence
 * per kept prim per sync inside lp_water_prim_draw_sync,
 * WaterPrimRenderer.kt :403-404/:424-425/:431-435) is
 * checked through a HARNESS-LOCAL model of the branch gate
 * and the feed — labelled as a model, not a live call: the
 * sync itself is a session verb and fails honestly as
 * LP_NOT_LINKED until the base exports the ABI.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the PI
 * literal is 3.14159, not the full constant; the direction
 * pairs are NOT unit vectors and must not be normalised;
 * the footprint divides by max(viewDir.z, 0.1), not by
 * viewDir.z; the (1 + T) scale happens AFTER the wave loop
 * and BEFORE the normal is built, and it is the SAME factor
 * cycle 96 pinned; normalIbl IS normal in the analytic
 * path (no uNormalScaleMap here); the fresnel reads the
 * PRE-WAKE normal; the wake is added AFTER the slope scale
 * and is NEVER itself scaled by T — the slope helper takes
 * NO wake input; uFresnelScale / uFresnelOffset have NO
 * fixed numeric default on the trunk (description key or
 * EEP water); the wave tables are create-time constants,
 * not per-sync values.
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

/* Slope comparisons (stub float vs double reference) use
 * 1e-3, not 1e-5: the phase arguments are large (tens of
 * radians at fixture A — wave 0 arg ~55.7), so float
 * rounding of arg (~3e-6 rad) times amplitude x frequency
 * (~9) puts ~2.5e-5 of float noise into the slope, and
 * 1e-5 would fail a correct implementation. 1e-3 is safely
 * above float noise while still catching any real error —
 * a wrong weight, a dropped wave, or a wrong direction
 * moves the slope by ~0.1-1.0. (Cycle-96 class: the code
 * was right; the test tolerance was wrong.) Float-vs-float
 * checks below keep 1e-5. */
static int near_slope(const float got[2], const float want[2]) {
    return nearf(got[0], want[0], 1e-3f) && nearf(got[1], want[1], 1e-3f);
}

static int near_dir3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0], 1e-5f) &&
           nearf(got[1], want[1], 1e-5f) &&
           nearf(got[2], want[2], 1e-5f);
}

/* Independent double reference of the whole water.mat
 * :220-254 analytic branch — a recomputation of what the
 * stub's float helpers must produce, not a copy of the
 * stub's code. slope_out is the T-scaled slope;
 * normal_out is the PRE-WAKE normal (the fresnel reads
 * it before the wake is applied); reflectance_out is the
 * analytic fresnel from that normal; waked_out is the
 * post-wake normal (water.mat :258-260, wake added
 * AFTER the slope scale, NEVER itself scaled). Pass
 * scale_wake = 1 + T to model the WRONG variant (wake
 * scaled by the turbulence factor) — the harness uses
 * it to show the exclusion is observable. */
static void analytic_reference(
    double wx, double wy, double distance_to_camera,
    double pixel_angle, double view_dir_z, double time,
    double turbulence, double fresnel_offset,
    double fresnel_scale, const double wake[2],
    double scale_wake,
    double slope_out[2], double normal_out[3],
    double* reflectance_out, double waked_out[3]) {
    static const double freq[4] = {17.951958, 12.566371,
                                   8.975979, 15.707963};
    static const double phase[4] = {1.73, 0.64, 1.27, 0.9};
    static const double amp[4] = {0.5, 0.5, 0.3, 0.4};
    static const double dir_x[4] = {1.0, 0.4, -0.5, 0.63};
    static const double dir_y[4] = {0.3, 0.75, 0.7, -0.3};
    double view_z = view_dir_z < 0.1 ? 0.1 : view_dir_z;
    double footprint = distance_to_camera * pixel_angle / view_z;
    double sx = 0.0, sy = 0.0;
    for (int i = 0; i < 4; i++) {
        double weight = 1.0 - footprint * freq[i] / 3.14159;
        if (weight < 0.0) weight = 0.0;
        if (weight > 1.0) weight = 1.0;
        double arg = (dir_x[i] * wx + dir_y[i] * wy) * freq[i] +
                     time * phase[i];
        sx += dir_x[i] * amp[i] * freq[i] * std::cos(arg) * weight;
        sy += dir_y[i] * amp[i] * freq[i] * std::cos(arg) * weight;
    }
    double t = turbulence < 0.0 ? 0.0
              : (turbulence > 1.0 ? 1.0 : turbulence);
    sx *= (1.0 + t);
    sy *= (1.0 + t);
    slope_out[0] = sx;
    slope_out[1] = sy;
    double nx = -sx * 0.06, ny = -sy * 0.06;
    double len = std::sqrt(nx * nx + ny * ny + 1.0);
    normal_out[0] = nx / len;
    normal_out[1] = ny / len;
    normal_out[2] = 1.0 / len;
    /* Fresnel from the PRE-WAKE normal (water.mat :247-253
     * runs before the wake at :255-260). view_dir here is
     * straight up, so cosV is the normal's z. */
    double cos_v = normal_out[2];
    if (cos_v < 0.0) cos_v = 0.0;
    double f1 = fresnel_offset - fresnel_scale * cos_v;
    if (f1 < 0.0) f1 = 0.0;
    if (f1 > 1.0) f1 = 1.0;
    double reflectance = f1 * f1 * 4.0;
    if (reflectance > 1.0) reflectance = 1.0;
    *reflectance_out = reflectance;
    double waked_x = normal_out[0] + wake[0] * scale_wake;
    double waked_y = normal_out[1] + wake[1] * scale_wake;
    double waked_z = normal_out[2];
    double wlen = std::sqrt(waked_x * waked_x + waked_y * waked_y +
                            waked_z * waked_z);
    waked_out[0] = waked_x / wlen;
    waked_out[1] = waked_y / wlen;
    waked_out[2] = waked_z / wlen;
}

/* Harness-local model of the water.mat :255-260 wake
 * application: normal = normalize(vec3(normal.xy +
 * wakeSlope, normal.z)) — added AFTER the normal is
 * built, never scaled. */
static void apply_wake_model(const float normal[3],
                             const float wake[2],
                             float out[3]) {
    float x = normal[0] + wake[0];
    float y = normal[1] + wake[1];
    float z = normal[2];
    float len = std::sqrt(x * x + y * y + z * z);
    out[0] = x / len;
    out[1] = y / len;
    out[2] = z / len;
}

/* Harness-local model of the water.mat :158 branch gate:
 * the normal-mapped path runs when uUseNormalMap > 0.5,
 * the analytic fallback otherwise. */
static int branch_is_analytic(float use_normal_map) {
    return use_normal_map > 0.5f ? 0 : 1;
}

int main() {
    std::printf("analytic_fallback_harness: analytic four-wave "
                "fallback on prim water (Android 20ed5243)\n");

    /* C1: the wave tables (WaterPrimRenderer.kt :313-318)
     * + the branch constants. The tables are the web
     * renderer's WATER_WAVES, the same constants
     * EnvironmentRenderer sets on region water. */
    {
        const float freq[4] = {17.951958f, 12.566371f, 8.975979f,
                               15.707963f};
        const float phase[4] = {1.73f, 0.64f, 1.27f, 0.9f};
        const float amp[4] = {0.5f, 0.5f, 0.3f, 0.4f};
        const float dir01[4] = {1.0f, 0.3f, 0.4f, 0.75f};
        const float dir23[4] = {-0.5f, 0.7f, 0.63f, -0.3f};
        int freq_ok = 1, phase_ok = 1, amp_ok = 1;
        int dir01_ok = 1, dir23_ok = 1;
        for (int i = 0; i < 4; i++) {
            if (!nearf(LP_WATER_PRIM_ANALYTIC_FREQUENCY[i], freq[i],
                       1e-6f)) freq_ok = 0;
            if (!nearf(LP_WATER_PRIM_ANALYTIC_PHASE[i], phase[i],
                       1e-6f)) phase_ok = 0;
            if (!nearf(LP_WATER_PRIM_ANALYTIC_AMPLITUDE[i], amp[i],
                       1e-6f)) amp_ok = 0;
            if (!nearf(LP_WATER_PRIM_ANALYTIC_DIRECTION01[i], dir01[i],
                       1e-6f)) dir01_ok = 0;
            if (!nearf(LP_WATER_PRIM_ANALYTIC_DIRECTION23[i], dir23[i],
                       1e-6f)) dir23_ok = 0;
        }
        check("C1: uFrequency table (17.951958, 12.566371, "
              "8.975979, 15.707963)",
              freq_ok);
        check("C1: uPhase table (1.73, 0.64, 1.27, 0.9)",
              phase_ok);
        check("C1: uAmplitude table (0.5, 0.5, 0.3, 0.4)",
              amp_ok);
        check("C1: uDirection01 table (1, 0.3, 0.4, 0.75)",
              dir01_ok);
        check("C1: uDirection23 table (-0.5, 0.7, 0.63, -0.3)",
              dir23_ok);
        check("C1: uNormalScale is 0.06",
              nearf(LP_WATER_PRIM_ANALYTIC_NORMAL_SCALE, 0.06f,
                    1e-9f));
        check("C1: PI literal is 3.14159 (the .mat text, not "
              "the full constant)",
              nearf(LP_WATER_PRIM_ANALYTIC_PI, 3.14159f, 1e-9f));
        check("C1: footprint grazing guard max(viewDir.z, 0.1)",
              nearf(LP_WATER_PRIM_ANALYTIC_FOOTPRINT_MIN_VIEW_Z,
                    0.1f, 1e-9f));
        check("C1: analytic radianceScale is the constant 1.0",
              nearf(LP_WATER_PRIM_ANALYTIC_RADIANCE_SCALE, 1.0f,
                    1e-9f));
    }

    /* Shared fixture A: world (3, -2), 12.5 m out,
     * pixelAngle 0.001, viewDir.z 0.8, time 7.3. */
    const float world_a[2] = {3.0f, -2.0f};
    const double wake_a[2] = {0.1, -0.05};
    const float wake_a_f[2] = {0.1f, -0.05f};

    /* S1: the four-wave slope loop + footprint fade +
     * (1 + T), against the independent double reference. */
    {
        float slope[2];
        double rslope[2], rnormal[3], rrefl, rwaked[3];
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        float want[2] = {(float)rslope[0], (float)rslope[1]};
        check("S1: slope at T=0 matches the double reference",
              lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f,
                                           0.8f, 7.3f, 0.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 1.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rslope[0];
        want[1] = (float)rslope[1];
        check("S1: slope at T=1 matches the double reference "
              "(doubled)",
              lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f,
                                           0.8f, 7.3f, 1.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
        /* The (1 + T) factor is the SAME factor cycle 96
         * pinned: the analytic slope at T = 1 equals the
         * cycle-96 turbulence slope scale applied to the
         * T = 0 slope. */
        float slope0[2], slope1[2], scaled[2];
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 0.0f, slope0);
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 1.0f, slope1);
        lp_water_prim_turbulence_analytic_slope(slope0[0], slope0[1],
                                                1.0f, scaled);
        check("S1: slope(T=1) is the cycle-96 (1 + T) scale of "
              "slope(T=0) — same factor in both paths",
              near_dir2(slope1, scaled));
        check("S1: slope at T=2 clamps to x2 (parser coercion)",
              lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f,
                                           0.8f, 7.3f, 2.0f,
                                           slope) == LP_OK &&
              near_dir2(slope, slope1));
        /* Footprint kill: distance 175, pixelAngle 0.001,
         * viewDir.z 1.0 -> footprint 0.175, weights
         * (0, 0.3, 0.5, 0.125) — wave 0 fades out
         * exactly, the others fade in proportion. */
        analytic_reference(3.0, -2.0, 175.0, 0.001, 1.0, 7.3, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rslope[0];
        want[1] = (float)rslope[1];
        check("S1: footprint 0.175 kills wave 0 (weight 0)",
              lp_water_prim_analytic_slope(world_a, 175.0f, 0.001f,
                                           1.0f, 7.3f, 0.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
        /* The same slope from a hand-rolled 3-wave sum
         * (waves 1..3 only, wave 0 dropped) — the kill
         * is in the weights, not the reference. */
        {
            double sx = 0.0, sy = 0.0;
            static const double freq[4] = {17.951958, 12.566371,
                                           8.975979, 15.707963};
            static const double phase[4] = {1.73, 0.64, 1.27, 0.9};
            static const double amp[4] = {0.5, 0.5, 0.3, 0.4};
            static const double dir_x[4] = {1.0, 0.4, -0.5, 0.63};
            static const double dir_y[4] = {0.3, 0.75, 0.7, -0.3};
            static const double weight[4] = {0.0, 0.3, 0.5, 0.125};
            for (int i = 1; i < 4; i++) {
                double arg = (dir_x[i] * 3.0 + dir_y[i] * -2.0) *
                                 freq[i] + 7.3 * phase[i];
                sx += dir_x[i] * amp[i] * freq[i] *
                      std::cos(arg) * weight[i];
                sy += dir_y[i] * amp[i] * freq[i] *
                      std::cos(arg) * weight[i];
            }
            float want3[2] = {(float)sx, (float)sy};
            check("S1: killed-wave slope equals the 3-wave sum "
                  "(waves 1..3 only)",
                  near_slope(slope, want3));
        }
        /* Grazing: viewDir.z 0.05 is floored to 0.1, so
         * distance 17.5 at pixelAngle 0.001 has the same
         * footprint (0.175) as the kill fixture. */
        analytic_reference(3.0, -2.0, 17.5, 0.001, 0.05, 7.3, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rslope[0];
        want[1] = (float)rslope[1];
        check("S1: grazing viewDir.z 0.05 floors to 0.1",
              lp_water_prim_analytic_slope(world_a, 17.5f, 0.001f,
                                           0.05f, 7.3f, 0.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
        float grazing[2] = {slope[0], slope[1]};
        check("S1: viewDir.z 0 (exactly edge-on) gives the same "
              "footprint as 0.05",
              lp_water_prim_analytic_slope(world_a, 17.5f, 0.001f,
                                           0.0f, 7.3f, 0.0f,
                                           slope) == LP_OK &&
              near_dir2(slope, grazing));
        /* Degenerate: distance 0 -> footprint 0, all
         * weights 1. */
        analytic_reference(3.0, -2.0, 0.0, 0.001, 0.8, 7.3, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rslope[0];
        want[1] = (float)rslope[1];
        check("S1: distance 0 gives footprint 0 (all weights 1)",
              lp_water_prim_analytic_slope(world_a, 0.0f, 0.001f,
                                           0.8f, 7.3f, 0.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
        /* Time 0: the phase term drops out. */
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 0.0, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rslope[0];
        want[1] = (float)rslope[1];
        check("S1: time 0 matches the double reference (phase "
              "term drops out)",
              lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f,
                                           0.8f, 0.0f, 0.0f,
                                           slope) == LP_OK &&
              near_slope(slope, want));
    }

    /* F1: the analytic fresnel (water.mat :247-252). */
    {
        const float up[3] = {0.0f, 0.0f, 1.0f};
        float refl = -1.0f;
        check("F1: head-on, offset 0.5 scale 0.4 -> 0.04",
              lp_water_prim_analytic_fresnel(up, up, 0.5f, 0.4f,
                                            &refl) == LP_OK &&
              nearf(refl, 0.04f, 1e-6f));
        const float down[3] = {0.0f, 0.0f, -1.0f};
        check("F1: view from below, offset 1.0 scale 0.5 -> 1.0",
              lp_water_prim_analytic_fresnel(up, down, 1.0f, 0.5f,
                                            &refl) == LP_OK &&
              nearf(refl, 1.0f, 1e-6f));
        check("F1: f1 0.6 squares to 1.44 and clamps to 1.0",
              lp_water_prim_analytic_fresnel(up, up, 0.6f, 0.0f,
                                            &refl) == LP_OK &&
              nearf(refl, 1.0f, 1e-6f));
        const float half[3] = {0.0f, 0.8660254f, 0.5f};
        check("F1: cosV 0.5, offset 0.3 scale 0.5 -> 0.01",
              lp_water_prim_analytic_fresnel(up, half, 0.3f, 0.5f,
                                            &refl) == LP_OK &&
              nearf(refl, 0.01f, 1e-6f));
        check("F1: negative offset clamps f1 to 0 -> 0",
              lp_water_prim_analytic_fresnel(up, up, -0.2f, 0.4f,
                                            &refl) == LP_OK &&
              nearf(refl, 0.0f, 1e-6f));
        /* Full branch: the fresnel on the pre-wake
         * analytic normal at T = 1 matches the double
         * reference. */
        float slope[2], normal[3], ibl[3];
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 1.0f, slope);
        lp_water_prim_analytic_normal(slope, 0.06f, normal, ibl);
        double rslope[2], rnormal[3], rrefl, rwaked[3];
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 1.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        check("F1: fresnel on the T=1 pre-wake normal matches "
              "the double reference",
              lp_water_prim_analytic_fresnel(normal, up, 0.5f, 0.4f,
                                            &refl) == LP_OK &&
              nearf(refl, (float)rrefl, 1e-5f));
    }

    /* N1: the analytic normal (water.mat :246-248). */
    {
        const float slope[2] = {0.3f, -0.7f};
        float normal[3], ibl[3];
        double nx = -0.3 * 0.06, ny = 0.7 * 0.06;
        double len = std::sqrt(nx * nx + ny * ny + 1.0);
        float want[3] = {(float)(nx / len), (float)(ny / len),
                         (float)(1.0 / len)};
        check("N1: slope (0.3, -0.7) at scale 0.06 gives the "
              "reference normal",
              lp_water_prim_analytic_normal(slope, 0.06f, normal,
                                           ibl) == LP_OK &&
              near_dir3(normal, want));
        check("N1: normalIbl IS normal in the analytic path",
              near_dir3(ibl, normal));
        float nlen = std::sqrt(normal[0] * normal[0] +
                               normal[1] * normal[1] +
                               normal[2] * normal[2]);
        check("N1: the analytic normal has length 1",
              nearf(nlen, 1.0f, 1e-6f));
        const float zero[2] = {0.0f, 0.0f};
        float want_up[3] = {0.0f, 0.0f, 1.0f};
        check("N1: zero slope gives (0, 0, 1)",
              lp_water_prim_analytic_normal(zero, 0.06f, normal,
                                           ibl) == LP_OK &&
              near_dir3(normal, want_up));
        check("N1: scale 0 gives (0, 0, 1)",
              lp_water_prim_analytic_normal(slope, 0.0f, normal,
                                           ibl) == LP_OK &&
              near_dir3(normal, want_up));
    }

    /* W1: the wake exclusion — the wake is added AFTER
     * the slope scale and is NEVER itself scaled by T
     * (water.mat :255-260). */
    {
        float slope[2], normal[3], ibl[3], waked[3];
        double rslope[2], rnormal[3], rrefl, rwaked[3];
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 1.0f, slope);
        lp_water_prim_analytic_normal(slope, 0.06f, normal, ibl);
        apply_wake_model(normal, wake_a_f, waked);
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 1.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        float want[3] = {(float)rwaked[0], (float)rwaked[1],
                         (float)rwaked[2]};
        check("W1: post-wake normal at T=1 matches the double "
              "reference (wake added after, unscaled)",
              near_dir3(waked, want));
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 0.0f, slope);
        lp_water_prim_analytic_normal(slope, 0.06f, normal, ibl);
        apply_wake_model(normal, wake_a_f, waked);
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 0.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        want[0] = (float)rwaked[0];
        want[1] = (float)rwaked[1];
        want[2] = (float)rwaked[2];
        check("W1: post-wake normal at T=0 matches the double "
              "reference",
              near_dir3(waked, want));
        /* The exclusion is observable: scaling the wake
         * by (1 + T) would give a DIFFERENT normal than
         * the unscaled wake at the same T. */
        double rwaked_scaled[3];
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 1.0,
                           0.5, 0.4, wake_a, 1.0, rslope, rnormal,
                           &rrefl, rwaked);
        float want_unscaled[3] = {(float)rwaked[0],
                                  (float)rwaked[1],
                                  (float)rwaked[2]};
        analytic_reference(3.0, -2.0, 12.5, 0.001, 0.8, 7.3, 1.0,
                           0.5, 0.4, wake_a, 2.0, rslope, rnormal,
                           &rrefl, rwaked_scaled);
        float want_scaled[3] = {(float)rwaked_scaled[0],
                                (float)rwaked_scaled[1],
                                (float)rwaked_scaled[2]};
        check("W1: a (1 + T)-scaled wake would give a different "
              "normal — the exclusion is observable",
              !near_dir3(want_unscaled, want_scaled));
        /* The fresnel reads the PRE-WAKE normal: the
         * fresnel on the waked normal differs from the
         * fresnel on the pre-wake normal, so the order
         * matters. */
        const float up[3] = {0.0f, 0.0f, 1.0f};
        float refl_pre = -1.0f, refl_waked = -1.0f;
        lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f, 0.8f,
                                     7.3f, 1.0f, slope);
        lp_water_prim_analytic_normal(slope, 0.06f, normal, ibl);
        apply_wake_model(normal, wake_a_f, waked);
        lp_water_prim_analytic_fresnel(normal, up, 0.5f, 0.4f,
                                       &refl_pre);
        lp_water_prim_analytic_fresnel(waked, up, 0.5f, 0.4f,
                                       &refl_waked);
        check("W1: fresnel on the waked normal differs — the "
              "fresnel reads the pre-wake normal",
              !nearf(refl_pre, refl_waked, 1e-6f));
    }

    /* M1: the feed model — the branch gate and the
     * per-sync ride (WaterPrimRenderer.kt :313-318
     * create, :403-404/:424-425/:431-435 sync). The
     * sync itself is a session verb and fails honestly
     * as LP_NOT_LINKED until the base exports the ABI;
     * this section pins the gate + the value the sync
     * must carry, not a live call. */
    {
        check("M1: uUseNormalMap 0 takes the analytic branch",
              branch_is_analytic(0.0f) == 1);
        check("M1: uUseNormalMap 0.5 still takes the analytic "
              "branch (strictly greater than 0.5)",
              branch_is_analytic(0.5f) == 1);
        check("M1: uUseNormalMap 1 takes the normal-mapped "
              "branch",
              branch_is_analytic(1.0f) == 0);
        /* T rides the same sync as the analytic inputs:
         * the cycle-96 resolve gives the (1 + T) factor
         * the slope helper applies. */
        LpWaterPrimTurbulence resolved;
        check("M1: the sync's T value resolves to factor 1.5 "
              "at T=0.5 (cycle-96 resolve)",
              lp_water_prim_turbulence_resolve(1, 0.5f,
                                               &resolved) == LP_OK &&
              nearf(resolved.factor, 1.5f, 1e-6f));
    }

    /* E1: NULL errors — every helper fails honestly. */
    {
        float slope[2], normal[3], ibl[3];
        float refl = -1.0f;
        const float up[3] = {0.0f, 0.0f, 1.0f};
        check("E1: slope rejects NULL world_xy",
              lp_water_prim_analytic_slope(nullptr, 12.5f, 0.001f,
                                           0.8f, 7.3f, 0.0f,
                                           slope) ==
                  LP_INVALID_ARGUMENT);
        check("E1: slope rejects NULL slope_out",
              lp_water_prim_analytic_slope(world_a, 12.5f, 0.001f,
                                           0.8f, 7.3f, 0.0f,
                                           nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("E1: fresnel rejects NULL normal",
              lp_water_prim_analytic_fresnel(nullptr, up, 0.5f, 0.4f,
                                            &refl) ==
                  LP_INVALID_ARGUMENT);
        check("E1: fresnel rejects NULL view_dir",
              lp_water_prim_analytic_fresnel(up, nullptr, 0.5f, 0.4f,
                                            &refl) ==
                  LP_INVALID_ARGUMENT);
        check("E1: fresnel rejects NULL reflectance_out",
              lp_water_prim_analytic_fresnel(up, up, 0.5f, 0.4f,
                                            nullptr) ==
                  LP_INVALID_ARGUMENT);
        const float slope_in[2] = {0.3f, -0.7f};
        check("E1: normal rejects NULL slope",
              lp_water_prim_analytic_normal(nullptr, 0.06f, normal,
                                           ibl) ==
                  LP_INVALID_ARGUMENT);
        check("E1: normal rejects NULL normal_out",
              lp_water_prim_analytic_normal(slope_in, 0.06f, nullptr,
                                           ibl) ==
                  LP_INVALID_ARGUMENT);
        check("E1: normal rejects NULL normal_ibl_out",
              lp_water_prim_analytic_normal(slope_in, 0.06f, normal,
                                           nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    if (failures == 0) {
        std::printf("analytic_fallback_harness: all checks passed\n");
    } else {
        std::printf("analytic_fallback_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
