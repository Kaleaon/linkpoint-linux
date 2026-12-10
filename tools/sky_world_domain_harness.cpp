/*
 * sky_world_domain_harness — non-Qt check of the mirror-
 * cycle-414 sky world-vertex-domain contract (Dec 10, 2026:
 * Android 96331384cc0617617a6f7446fd00bb86f71b55bb
 * "refactor(materials): switch sky elements to world vertex
 * domain", parent fe51689d, 34 files). Pinned from
 * FilamentRenderPolicy.kt (blob 13b2ddd3) +
 * FilamentAtmosphereMaterialsTest.kt (blob 98087758) read at
 * that ref via the GitHub connector.
 *
 * Pins: five world-domain dome layers, nested radii
 * 1060 > 1050 = 1050 > 1040 > 1030 inside CAMERA_FAR 1100,
 * priorities 0/1/1/2/7, depthCulling on / depthWrite off,
 * camera-centred vertex math, refraction gating, cascade
 * count/size/splits, scene-sync throttle, particle helpers.
 * No session verb (D-C414-1); pure helpers computed FOR
 * REAL by the stub. FORWARD/BACK untouched: no movement
 * symbol in this file beyond this comment.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}

static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-4f && d < 1e-4f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n      want: %f\n",
                    (double)got, (double)want);
        failures++;
    }
}

static void check_true(const char* name, int cond) {
    check_int(name, cond ? 1 : 0, 1);
}

int main() {
    /* Constants. */
    check_float("sky shell 1060", LP_SKY_SHELL_RADIUS_M, 1060.0f);
    check_float("stars/aurora 1050",
                LP_STARS_AURORA_DOME_RADIUS_M, 1050.0f);
    check_float("clouds 1040", LP_CLOUDS_DOME_RADIUS_M, 1040.0f);
    check_float("god rays 1030",
                LP_GOD_RAYS_DOME_RADIUS_M, 1030.0f);
    check_true("nested radii strictly decreasing shells",
               LP_SKY_SHELL_RADIUS_M >
                   LP_STARS_AURORA_DOME_RADIUS_M &&
               LP_STARS_AURORA_DOME_RADIUS_M >
                   LP_CLOUDS_DOME_RADIUS_M &&
               LP_CLOUDS_DOME_RADIUS_M >
                   LP_GOD_RAYS_DOME_RADIUS_M);
    check_true("sky shell inside CAMERA_FAR 1100",
               LP_SKY_SHELL_RADIUS_M < LP_SKY_DOME_CAMERA_FAR_M);
    check_true("god rays beyond max draw 512",
               LP_GOD_RAYS_DOME_RADIUS_M > 512.0f);
    check_float("c369 dome radius is stars/aurora shell",
                LP_SKY_DOME_RADIUS_M,
                LP_STARS_AURORA_DOME_RADIUS_M);
    check_int("priority sky 0", LP_RENDER_PRIORITY_SKY, 0);
    check_int("priority stars/aurora 1",
              LP_RENDER_PRIORITY_STARS_AND_AURORA, 1);
    check_int("priority clouds 2", LP_RENDER_PRIORITY_CLOUDS, 2);
    check_int("priority opaque 4",
              LP_RENDER_PRIORITY_OPAQUE_WORLD, 4);
    check_int("priority water 5", LP_RENDER_PRIORITY_WATER, 5);
    check_int("priority transparent 6",
              LP_RENDER_PRIORITY_TRANSPARENT_AND_PARTICLES, 6);
    check_int("priority god rays 7",
              LP_RENDER_PRIORITY_GOD_RAYS, 7);
    check_float("cloud plane offset 0.35",
                LP_CLOUD_DOME_PLANE_OFFSET, 0.35f);
    check_float("cloud horizon discard 0.02",
                LP_CLOUD_HORIZON_DISCARD_Z, 0.02f);
    check_float("water uv min 0.002",
                LP_WATER_REFRACTION_UV_MIN, 0.002f);
    check_float("water uv max 0.998",
                LP_WATER_REFRACTION_UV_MAX, 0.998f);
    check_int("cascade split array length 3",
              LP_FILAMENT_CASCADE_SPLIT_ARRAY_LENGTH, 3);
    check_int("sync min 80", LP_MIN_SCENE_SYNC_INTERVAL_MS, 80);
    check_int("sync overloaded 180",
              LP_OVERLOADED_SCENE_SYNC_INTERVAL_MS, 180);
    check_int("sync periodic 250",
              LP_PERIODIC_SCENE_SYNC_INTERVAL_MS, 250);

    /* Layer table. */
    check_int("layer count 5", lp_sky_dome_layer_count(), 5);
    static const char* kNames[5] = {"sky", "stars", "aurora_sky",
                                    "clouds", "god_rays"};
    static const float kRadii[5] = {1060.0f, 1050.0f, 1050.0f,
                                    1040.0f, 1030.0f};
    static const int kPrio[5] = {0, 1, 1, 2, 7};
    for (int i = 0; i < 5; i++) {
        LpSkyDomeLayer layer;
        char buf[64];
        std::snprintf(buf, sizeof(buf), "layer %d ok", i);
        check_int(buf, lp_sky_dome_layer(i, &layer), LP_OK);
        std::snprintf(buf, sizeof(buf), "layer %d name", i);
        check_true(buf, std::strcmp(layer.name, kNames[i]) == 0);
        std::snprintf(buf, sizeof(buf), "layer %d world domain", i);
        check_int(buf, layer.vertex_domain,
                  LP_VERTEX_DOMAIN_WORLD);
        std::snprintf(buf, sizeof(buf), "layer %d depthCulling", i);
        check_int(buf, layer.depth_culling, 1);
        std::snprintf(buf, sizeof(buf), "layer %d no depthWrite", i);
        check_int(buf, layer.depth_write, 0);
        std::snprintf(buf, sizeof(buf), "layer %d radius", i);
        check_float(buf, layer.radius_m, kRadii[i]);
        std::snprintf(buf, sizeof(buf), "layer %d priority", i);
        check_int(buf, layer.priority, kPrio[i]);
    }
    LpSkyDomeLayer layer;
    check_int("layer -1 invalid", lp_sky_dome_layer(-1, &layer),
              LP_INVALID_ARGUMENT);
    check_int("layer 5 invalid", lp_sky_dome_layer(5, &layer),
              LP_INVALID_ARGUMENT);
    check_int("layer NULL invalid", lp_sky_dome_layer(0, nullptr),
              LP_INVALID_ARGUMENT);

    /* Camera-centred vertex. */
    {
        const float cam[3] = {10.0f, 20.0f, 30.0f};
        const float up[3] = {0.0f, 0.0f, 1.0f};
        float out[3] = {0, 0, 0};
        check_int("dome vertex ok",
                  lp_sky_dome_vertex(cam, up, 1060.0f, out), LP_OK);
        check_float("dome vertex x", out[0], 10.0f);
        check_float("dome vertex y", out[1], 20.0f);
        check_float("dome vertex z cam+1060", out[2], 1090.0f);
        const float east[3] = {1.0f, 0.0f, 0.0f};
        check_int("dome vertex east ok",
                  lp_sky_dome_vertex(cam, east, 1030.0f, out),
                  LP_OK);
        check_float("dome vertex east x", out[0], 1040.0f);
        check_int("dome vertex NULL cam",
                  lp_sky_dome_vertex(nullptr, up, 1.0f, out),
                  LP_INVALID_ARGUMENT);
        check_int("dome vertex NULL out",
                  lp_sky_dome_vertex(cam, up, 1.0f, nullptr),
                  LP_INVALID_ARGUMENT);
    }

    /* Refraction gating. show,isolated,under,prims,camZ,
     * waterH,fwdZ,detail,battery,gpu */
    check_int("refraction baseline runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 30.0f, 20.0f, 0.0f, 2, 0, 0), 1);
    check_int("refraction no water off",
              lp_render_policy_should_run_refraction_pass(
                  0, 0, 0, 0, 30.0f, 20.0f, 0.0f, 2, 0, 0), 0);
    check_int("refraction isolated off",
              lp_render_policy_should_run_refraction_pass(
                  1, 1, 0, 0, 30.0f, 20.0f, 0.0f, 2, 0, 0), 0);
    check_int("refraction underwater off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 1, 0, 30.0f, 20.0f, 0.0f, 2, 0, 0), 0);
    check_int("refraction battery off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 1, 30.0f, 20.0f, 0.0f, 2, 1, 0), 0);
    check_int("refraction gpu off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 1, 30.0f, 20.0f, 0.0f, 2, 0, 1), 0);
    check_int("refraction low preset no prims off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 30.0f, 20.0f, 0.0f, 0, 0, 0), 0);
    check_int("refraction low preset with prims runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 1, 30.0f, 20.0f, 0.0f, 0, 0, 0), 1);
    check_int("refraction above 180 off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 201.0f, 20.0f, 0.0f, 2, 0, 0), 0);
    check_int("refraction at 180 runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 200.0f, 20.0f, 0.0f, 2, 0, 0), 1);
    check_int("refraction high + prims runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 1, 500.0f, 20.0f, 0.9f, 2, 0, 0), 1);
    check_int("refraction above 64 looking up off",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 100.0f, 20.0f, 0.2f, 2, 0, 0), 0);
    check_int("refraction above 64 level runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 100.0f, 20.0f, 0.15f, 2, 0, 0), 1);
    check_int("refraction at 64 looking up runs",
              lp_render_policy_should_run_refraction_pass(
                  1, 0, 0, 0, 84.0f, 20.0f, 0.9f, 2, 0, 0), 1);

    /* Cascade count / size. */
    check_int("cascades detail0", 
              lp_render_policy_resolve_sun_cascade_count(0,0,0), 0);
    check_int("cascades detail1",
              lp_render_policy_resolve_sun_cascade_count(1,0,0), 2);
    check_int("cascades detail2",
              lp_render_policy_resolve_sun_cascade_count(2,0,0), 3);
    check_int("cascades detail3",
              lp_render_policy_resolve_sun_cascade_count(3,0,0), 4);
    check_int("cascades detail9",
              lp_render_policy_resolve_sun_cascade_count(9,0,0), 4);
    check_int("cascades gpu sheds one",
              lp_render_policy_resolve_sun_cascade_count(3,1,0), 3);
    check_int("cascades gpu floor 1",
              lp_render_policy_resolve_sun_cascade_count(1,1,0), 1);
    check_int("cascades battery cap 2",
              lp_render_policy_resolve_sun_cascade_count(3,0,1), 2);
    check_int("cascades gpu beats battery",
              lp_render_policy_resolve_sun_cascade_count(3,1,1), 3);
    check_int("shadow size detail0",
              lp_render_policy_resolve_shadow_map_max_size(0,0,0),
              1024);
    check_int("shadow size detail1",
              lp_render_policy_resolve_shadow_map_max_size(1,0,0),
              1024);
    check_int("shadow size detail2",
              lp_render_policy_resolve_shadow_map_max_size(2,0,0),
              1536);
    check_int("shadow size detail3",
              lp_render_policy_resolve_shadow_map_max_size(3,0,0),
              2048);
    check_int("shadow size gpu 1024",
              lp_render_policy_resolve_shadow_map_max_size(3,1,0),
              1024);
    check_int("shadow size battery 1024",
              lp_render_policy_resolve_shadow_map_max_size(3,0,1),
              1024);

    /* Cascade splits: trunk test splits 0.06/0.22/0.54. */
    {
        const float full[3] = {0.06f, 0.22f, 0.54f};
        float out[3];
        check_int("splits c4 ok",
                  lp_render_policy_select_cascade_split_positions(
                      full, 4, out), LP_OK);
        check_float("splits c4 [0]", out[0], 0.06f);
        check_float("splits c4 [1]", out[1], 0.22f);
        check_float("splits c4 [2]", out[2], 0.54f);
        check_int("splits c1 ok",
                  lp_render_policy_select_cascade_split_positions(
                      full, 1, out), LP_OK);
        check_float("splits c1 [0] same as c4", out[0], 0.06f);
        check_float("splits c1 [2] same as c4", out[2], 0.54f);
        check_int("splits c3 ok",
                  lp_render_policy_select_cascade_split_positions(
                      full, 3, out), LP_OK);
        check_float("splits c3 [0]", out[0], 0.06f);
        check_float("splits c3 [1] is s2", out[1], 0.54f);
        check_float("splits c3 pad", out[2], 0.77f);
        check_int("splits c2 ok",
                  lp_render_policy_select_cascade_split_positions(
                      full, 2, out), LP_OK);
        check_float("splits c2 [0] is s1", out[0], 0.22f);
        check_float("splits c2 [1] is s2", out[1], 0.54f);
        check_float("splits c2 pad", out[2], 0.77f);
        check_int("splits NULL defaults ok",
                  lp_render_policy_select_cascade_split_positions(
                      nullptr, 4, out), LP_OK);
        check_float("splits default [0]", out[0], 0.08f);
        check_float("splits default [1]", out[1], 0.25f);
        check_float("splits default [2]", out[2], 0.55f);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float bad[3] = {nan, 0.99f, 0.10f};
        check_int("splits bad ok",
                  lp_render_policy_select_cascade_split_positions(
                      bad, 4, out), LP_OK);
        check_float("splits NaN falls back", out[0], 0.08f);
        check_float("splits s1 clamped 0.94", out[1], 0.94f);
        check_float("splits s2 raised above s1", out[2], 0.95f);
        check_true("splits strictly increasing",
                   out[0] < out[1] && out[1] < out[2]);
        check_int("splits cascades clamp high",
                  lp_render_policy_select_cascade_split_positions(
                      full, 99, out), LP_OK);
        check_float("splits clamp high = c4", out[2], 0.54f);
        check_int("splits NULL out invalid",
                  lp_render_policy_select_cascade_split_positions(
                      full, 4, nullptr), LP_INVALID_ARGUMENT);
    }

    /* Scene-sync throttle. */
    check_int("sync force",
              lp_render_policy_should_run_scene_sync(
                  1000, 999, 0, 1, 0, 0), 1);
    check_int("sync never synced",
              lp_render_policy_should_run_scene_sync(
                  1000, 0, 0, 0, 0, 0), 1);
    check_int("sync changed at 80",
              lp_render_policy_should_run_scene_sync(
                  1080, 1000, 1, 0, 0, 0), 1);
    check_int("sync changed at 79 waits",
              lp_render_policy_should_run_scene_sync(
                  1079, 1000, 1, 0, 0, 0), 0);
    check_int("sync changed overloaded 180",
              lp_render_policy_should_run_scene_sync(
                  1180, 1000, 1, 0, 1, 0), 1);
    check_int("sync changed battery 179 waits",
              lp_render_policy_should_run_scene_sync(
                  1179, 1000, 1, 0, 0, 1), 0);
    check_int("sync periodic 250",
              lp_render_policy_should_run_scene_sync(
                  1250, 1000, 0, 0, 0, 0), 1);
    check_int("sync periodic 249 waits",
              lp_render_policy_should_run_scene_sync(
                  1249, 1000, 0, 0, 0, 0), 0);
    check_int("sync periodic overloaded 500",
              lp_render_policy_should_run_scene_sync(
                  1500, 1000, 0, 0, 1, 0), 1);
    check_int("sync periodic overloaded 499 waits",
              lp_render_policy_should_run_scene_sync(
                  1499, 1000, 0, 0, 0, 1), 0);
    check_int("sync clock backwards waits",
              lp_render_policy_should_run_scene_sync(
                  900, 1000, 1, 0, 0, 0), 0);

    /* Particles. */
    check_int("particle no texture requested renders",
              lp_render_policy_should_render_particle_batch(0, 0), 1);
    check_int("particle requested not resident suppressed",
              lp_render_policy_should_render_particle_batch(1, 0), 0);
    check_int("particle resident renders",
              lp_render_policy_should_render_particle_batch(1, 1), 1);
    check_float("particle scale normal",
                lp_render_policy_sanitize_particle_scale(1.5f),
                1.5f);
    check_float("particle scale zero -> min",
                lp_render_policy_sanitize_particle_scale(0.0f),
                0.01f);
    check_float("particle scale negative -> min",
                lp_render_policy_sanitize_particle_scale(-2.0f),
                0.01f);
    check_float("particle scale huge -> max",
                lp_render_policy_sanitize_particle_scale(99.0f),
                4.0f);
    check_float("particle scale NaN -> min",
                lp_render_policy_sanitize_particle_scale(
                    std::numeric_limits<float>::quiet_NaN()),
                0.01f);
    check_float("particle scale inf -> min",
                lp_render_policy_sanitize_particle_scale(
                    std::numeric_limits<float>::infinity()),
                0.01f);
    check_float("near fade inside start 0",
                lp_render_policy_particle_near_camera_alpha_factor(
                    0.20f), 0.0f);
    check_float("near fade at start 0",
                lp_render_policy_particle_near_camera_alpha_factor(
                    0.35f), 0.0f);
    check_float("near fade midpoint smoothstep 0.5",
                lp_render_policy_particle_near_camera_alpha_factor(
                    0.75f), 0.5f);
    check_float("near fade at end 1",
                lp_render_policy_particle_near_camera_alpha_factor(
                    1.15f), 1.0f);
    check_float("near fade beyond end 1",
                lp_render_policy_particle_near_camera_alpha_factor(
                    5.0f), 1.0f);
    check_float("near fade NaN 0",
                lp_render_policy_particle_near_camera_alpha_factor(
                    std::numeric_limits<float>::quiet_NaN()),
                0.0f);

    std::printf("sky_world_domain_harness: %d checks, "
                "%d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
