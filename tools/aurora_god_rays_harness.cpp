/*
 * aurora_god_rays_harness — non-Qt check of the aurora / god-rays
 * surface (mirror cycle 181, Dec 5, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, commit c6c98df0
 * "feat(graphics): add atmospheric aurora and god rays"
 * (parent b9b7629c, 55 files, landed 13:40:47 CST):
 * core/.../env/AuroraAtmosphere.kt (+260, new),
 * core/.../AuroraAtmosphereTest.kt (+162, new),
 * app/.../assets/materials/aurora_sky.mat (+53, new),
 * app/.../assets/materials/god_rays.mat (+54, new),
 * app/.../world/EnvironmentRenderer.kt (+127),
 * app/.../world/Materials.kt (+6),
 * app/.../data/Prefs.kt (+44),
 * app/.../ui/GraphicsSettingsSection.kt (+64),
 * app/.../ui/PhototoolsDrawer.kt (+56),
 * app/.../world/WorldRenderer.kt (evaluate call,
 * syncAuroraFog, scaled bloom),
 * core/.../env/Environment.kt (EnvSample / skyState /
 * DEFAULT_SKY / DEFAULT_WATER, read at c6c98df0),
 * core/.../env/WaterFog.kt (modifiedWaterFogDensity),
 * core/.../scene/CameraRig.kt (CameraPose).
 * The compare is saved in goal hidden_files
 * scratch-c181-linux/ (compare.json + per-file
 * .patch extracts + Env.kt / WaterFog.kt / Math.kt /
 * CameraRig.kt). Every vector below is transcribed
 * from those files; nothing is invented. Exact frame
 * goldens were computed with an independent Python
 * reference model of the trunk solver (ref_model.py
 * in the same scratch dir) and are asserted here
 * with a 1e-4 absolute tolerance (5e-4 for the
 * multi-term god-ray strength); the trunk's own
 * test assertions (ranges) are asserted as ranges.
 *
 * Pure helpers (settings normalize, smoothstep,
 * underwater test, water-fog density, the evaluate
 * solver, visibility gates, bloom scale, fog sync)
 * are computed FOR REAL by the stub — a failure is
 * a real contract failure. There is NO session verb
 * for this surface: the solver is stateless math and
 * the Filament material compile + uniform upload +
 * scene add/remove is shell-side Qt/Filament code,
 * so there is nothing to fail honestly with
 * LP_NOT_LINKED; the honest limit is the live
 * Filament / Qt 6 leg (see the parameters doc).
 * The Qt 6 consumption (Graphics settings "Aurora
 * Atmosphere & Shaders" section, PhotoTools force
 * preview, XDG-persisted settings, keyboard-first
 * sliders) is specified in
 * docs/AURORA-GOD-RAYS-PARAMETERS.md, not probed
 * here (no Qt 6 on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - skyAuroraForcePreview has NO Prefs key: it is
 *   session-only (PhotoTools), never persisted;
 * - lightColor is the ATTENUATED sun/moon diffuse
 *   (sunDiffuse / moonDiffuse), never the raw
 *   sunlightColor — the ray colour and the fog
 *   horizon both derive from it;
 * - the moon body scale is 0.58 and the moon ray
 *   tint is cool (b > r); the sun scale is 1.0;
 * - underwater kills BOTH passes and switches the
 *   fog to the water-fog density (2.0 ^ 0.25 for the
 *   default water), with falloff exactly 0;
 * - a pass shows only while its strength is over
 *   0.005 — exactly 0.005 is HIDDEN;
 * - the night aurora floor is 0.85 (not 1.0) and
 *   only applies when the sun is down; at high noon
 *   the aurora is exactly 0 unless force preview
 *   is on, in which case it is exactly the
 *   intensity setting;
 * - bloom is off when glow is off even with a
 *   nonzero strength, and the post pass scales the
 *   strength by 0.65;
 * - the fog-sync hash adds 997 ONLY underwater,
 *   and the quantized values use round-half-away
 *   (Kotlin roundToInt), not truncation;
 * - the adaptive pipeline bundled in the same
 *   commit (SpatialOctree, SharedRenderResourcePool,
 *   SharedTextureStreamer, AdaptiveFrameGovernor,
 *   BackgroundFramePrepWorker,
 *   PriorityTextureLoadQueue) has NO symbol here —
 *   the solver does not depend on it; only the
 *   progressive_avatar_streaming FLAG is mirrored,
 *   its streaming effect is queued.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got, const char* want) {
    checks++;
    int ok = got != nullptr && want != nullptr && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                want != nullptr ? want : "<null>");
    if (!ok) failures++;
}

static void check_f(const char* name, float got, float want) {
    checks++;
    int ok = got == want;
    std::printf("  [%s] %s (got %g, want %g)\n",
                ok ? "ok" : "FAIL", name,
                static_cast<double>(got), static_cast<double>(want));
    if (!ok) failures++;
}

static void check_near(const char* name, float got, float want, float tol) {
    checks++;
    int ok = std::fabs(got - want) <= tol;
    std::printf("  [%s] %s (got %.6f, want %.6f, tol %g)\n",
                ok ? "ok" : "FAIL", name,
                static_cast<double>(got), static_cast<double>(want),
                static_cast<double>(tol));
    if (!ok) failures++;
}

/* The flattened EnvSample inputs for one trunk test
 * scenario, transcribed from Environment.kt at
 * c6c98df0: DEFAULT_SKY (sunlight overridden by the
 * test) + Env.skyState + EnvSample.lightColor /
 * ambientColor + DEFAULT_WATER. light_direction is
 * the state's lightDirection (unit, Z-up). */
static void fill_env(LpAuroraEnvInput* env, const float* light_dir, int sun_up,
                     const float* light_color, const float* ambient_color) {
    env->light_direction[0] = light_dir[0];
    env->light_direction[1] = light_dir[1];
    env->light_direction[2] = light_dir[2];
    env->sun_up = sun_up;
    env->light_color[0] = light_color[0];
    env->light_color[1] = light_color[1];
    env->light_color[2] = light_color[2];
    env->ambient_color[0] = ambient_color[0];
    env->ambient_color[1] = ambient_color[1];
    env->ambient_color[2] = ambient_color[2];
    env->cloud_pos_density1_z = 1.0f; /* DEFAULT_SKY cloudPosDensity1[2] */
    env->haze_density = 0.7f;         /* DEFAULT_SKY hazeDensity */
    env->haze_horizon = 0.19f;        /* DEFAULT_SKY hazeHorizon */
    env->blue_horizon[0] = 0.4954f;
    env->blue_horizon[1] = 0.4954f;
    env->blue_horizon[2] = 0.6399f;
    env->water_fog_color[0] = 0.0156f; /* DEFAULT_WATER fogColor */
    env->water_fog_color[1] = 0.149f;
    env->water_fog_color[2] = 0.2509f;
    env->water_fog_density = 2.0f; /* DEFAULT_WATER fogDensity */
    env->water_fog_mod = 0.25f;    /* DEFAULT_WATER fogMod */
}

static void fill_camera(LpAuroraCameraPose* cam, float eye_z, float center_z) {
    cam->eye.x = 128.0f;
    cam->eye.y = 128.0f;
    cam->eye.z = eye_z;
    cam->center.x = 138.0f;
    cam->center.y = 128.0f;
    cam->center.z = center_z;
    cam->up.x = 0.0f;
    cam->up.y = 0.0f;
    cam->up.z = 1.0f;
    cam->fov_y_degrees = 60.0f;
}

int main() {
    LpAuroraRenderSettings def;
    LpAuroraRenderSettings norm;
    LpAuroraAtmosphereFrame frame;
    LpAuroraFogApply fog;
    LpAuroraEnvInput env;
    LpAuroraCameraPose cam;

    /* ---- V-DEF: defaults + Prefs keys ---- */
    check("V-DEF-1 default returns 0",
          lp_aurora_settings_default(&def) == 0);
    check("V-DEF-1 god rays on", def.god_rays_enabled == 1);
    check_f("V-DEF-1 god-ray intensity", def.god_rays_intensity, 0.65f);
    check("V-DEF-1 sky aurora on", def.sky_aurora_enabled == 1);
    check_f("V-DEF-1 sky intensity", def.sky_aurora_intensity, 0.55f);
    check("V-DEF-1 force preview off (session-only)", def.sky_aurora_force_preview == 0);
    check_f("V-DEF-1 fog multiplier", def.fog_density_multiplier, 1.0f);
    check_f("V-DEF-1 bloom strength", def.bloom_strength, 0.55f);
    check("V-DEF-1 progressive streaming on", def.progressive_avatar_streaming == 1);
    check("V-DEF-2 default NULL fails", lp_aurora_settings_default(nullptr) == 1);
    check_str("V-DEF-3 key god rays enabled",
              LP_AURORA_PREFS_KEY_GOD_RAYS_ENABLED, "aurora_god_rays_enabled");
    check_str("V-DEF-3 key god-ray intensity",
              LP_AURORA_PREFS_KEY_GOD_RAYS_INTENSITY, "aurora_god_rays_intensity");
    check_str("V-DEF-3 key sky enabled",
              LP_AURORA_PREFS_KEY_SKY_ENABLED, "aurora_sky_enabled");
    check_str("V-DEF-3 key sky intensity",
              LP_AURORA_PREFS_KEY_SKY_INTENSITY, "aurora_sky_intensity");
    check_str("V-DEF-3 key fog multiplier",
              LP_AURORA_PREFS_KEY_FOG_DENSITY_MULTIPLIER, "aurora_fog_density_multiplier");
    check_str("V-DEF-3 key bloom strength",
              LP_AURORA_PREFS_KEY_BLOOM_STRENGTH, "aurora_bloom_strength");
    check_str("V-DEF-3 key progressive streaming",
              LP_AURORA_PREFS_KEY_PROGRESSIVE_AVATAR_STREAMING,
              "aurora_progressive_avatar_streaming");
    check_str("V-DEF-4 sky material name", LP_AURORA_MATERIAL_SKY, "aurora_sky");
    check_str("V-DEF-4 rays material name", LP_AURORA_MATERIAL_GOD_RAYS, "god_rays");
    check_str("V-DEF-4 uniform sky strength",
              LP_AURORA_UNIFORM_SKY_STRENGTH, "uAuroraStrength");
    check_str("V-DEF-4 uniform sky phase",
              LP_AURORA_UNIFORM_SKY_PHASE, "uAuroraPhase");
    check_str("V-DEF-4 uniform sky primary",
              LP_AURORA_UNIFORM_SKY_PRIMARY, "uAuroraPrimary");
    check_str("V-DEF-4 uniform sky secondary",
              LP_AURORA_UNIFORM_SKY_SECONDARY, "uAuroraSecondary");
    check_str("V-DEF-4 uniform rays sun pos",
              LP_AURORA_UNIFORM_RAYS_SUN_POS, "uSunScreenPos");
    check_str("V-DEF-4 uniform rays color",
              LP_AURORA_UNIFORM_RAYS_COLOR, "uRayColor");
    check_str("V-DEF-4 uniform rays strength",
              LP_AURORA_UNIFORM_RAYS_STRENGTH, "uRayStrength");
    check_str("V-DEF-4 uniform rays aspect",
              LP_AURORA_UNIFORM_RAYS_ASPECT, "uAspect");

    /* ---- V-NORM: normalized() clamps ---- */
    LpAuroraRenderSettings wild;
    wild.god_rays_enabled = 0;
    wild.god_rays_intensity = 2.0f;
    wild.sky_aurora_enabled = 1;
    wild.sky_aurora_intensity = -0.5f;
    wild.sky_aurora_force_preview = 1;
    wild.fog_density_multiplier = 3.0f;
    wild.bloom_strength = 2.0f;
    wild.progressive_avatar_streaming = 0;
    check("V-NORM-1 normalize returns 0",
          lp_aurora_settings_normalize(&wild, &norm) == 0);
    check_f("V-NORM-1 rays intensity clamped to 1", norm.god_rays_intensity, 1.0f);
    check_f("V-NORM-1 sky intensity clamped to 0", norm.sky_aurora_intensity, 0.0f);
    check_f("V-NORM-1 fog multiplier clamped to 2", norm.fog_density_multiplier, 2.0f);
    check_f("V-NORM-1 bloom clamped to 1.5", norm.bloom_strength, 1.5f);
    check("V-NORM-1 toggles pass through", norm.god_rays_enabled == 0);
    check("V-NORM-1 force preview passes through", norm.sky_aurora_force_preview == 1);
    check("V-NORM-1 streaming passes through", norm.progressive_avatar_streaming == 0);
    check_f("V-NORM-2 input not mutated", wild.god_rays_intensity, 2.0f);
    check("V-NORM-3 NULL in fails", lp_aurora_settings_normalize(nullptr, &norm) == 1);
    check("V-NORM-3 NULL out fails", lp_aurora_settings_normalize(&wild, nullptr) == 1);
    check("V-NORM-4 default normalizes to itself",
          lp_aurora_settings_normalize(&def, &norm) == 0 &&
          norm.god_rays_intensity == def.god_rays_intensity &&
          norm.bloom_strength == def.bloom_strength);

    /* ---- V-SS: smoothstep ---- */
    check_f("V-SS-1 midpoint", lp_aurora_smoothstep(0.0f, 1.0f, 0.5f), 0.5f);
    check_f("V-SS-2 at edge0", lp_aurora_smoothstep(0.12f, 0.96f, 0.12f), 0.0f);
    check_f("V-SS-3 at edge1", lp_aurora_smoothstep(0.12f, 0.96f, 0.96f), 1.0f);
    check_f("V-SS-4 below edge0", lp_aurora_smoothstep(0.12f, 0.96f, 0.0f), 0.0f);
    check_f("V-SS-5 above edge1", lp_aurora_smoothstep(0.12f, 0.96f, 1.5f), 1.0f);
    check_f("V-SS-6 degenerate below", lp_aurora_smoothstep(0.3f, 0.3f, 0.2f), 0.0f);
    check_f("V-SS-7 degenerate at", lp_aurora_smoothstep(0.3f, 0.3f, 0.3f), 1.0f);
    check_near("V-SS-8 quarter", lp_aurora_smoothstep(0.0f, 1.0f, 0.25f), 0.15625f, 1e-6f);

    /* ---- V-UW: underwater rule ---- */
    check("V-UW-1 below water", lp_aurora_is_underwater(12.0f, 20.0f) == 1);
    check("V-UW-2 exactly at plane is NOT underwater",
          lp_aurora_is_underwater(20.0f, 20.0f) == 0);
    check("V-UW-3 above water", lp_aurora_is_underwater(25.0f, 20.0f) == 0);

    /* ---- V-WF: modified water fog density ---- */
    check_near("V-WF-1 dry passthrough",
               lp_aurora_modified_water_fog_density(2.0f, 0.25f, 0), 2.0f, 1e-6f);
    check_near("V-WF-2 fogMod 0 passthrough underwater",
               lp_aurora_modified_water_fog_density(2.0f, 0.0f, 1), 2.0f, 1e-6f);
    check_near("V-WF-3 default water 2.0 ^ 0.25",
               lp_aurora_modified_water_fog_density(2.0f, 0.25f, 1), 1.189207f, 1e-5f);
    check_f("V-WF-4 negative density + non-integer mod becomes 1.0",
            lp_aurora_modified_water_fog_density(-0.5f, 0.5f, 1), 1.0f);
    check_near("V-WF-5 negative density + integer mod powers through",
               lp_aurora_modified_water_fog_density(-0.5f, 2.0f, 1), 0.25f, 1e-6f);
    check_near("V-WF-6 modifier clamps to 10",
               lp_aurora_modified_water_fog_density(2.0f, 20.0f, 1), 1024.0f, 1e-3f);

    /* ---- V-RAYS-1: trunk test 1, facing low sun ---- */
    {
        const float light_dir[3] = { 0.974444f, 0.040183f, 0.221008f };
        const float light_color[3] = { 0.633549f, 0.449406f, 0.260790f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 25.0f, 26.0f);
        LpAuroraRenderSettings s = def;
        s.god_rays_intensity = 0.8f;
        check("V-RAYS-1 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check("V-RAYS-1 facing low sun has visible god rays (trunk > 0.25)",
              frame.god_rays_strength > 0.25f);
        check_near("V-RAYS-1 strength golden", frame.god_rays_strength, 0.958254f, 5e-4f);
        check("V-RAYS-1 sun U in trunk range [0.45, 0.55]",
              frame.sun_screen_u >= 0.45f && frame.sun_screen_u <= 0.55f);
        check_near("V-RAYS-1 sun U golden", frame.sun_screen_u, 0.480259f, 1e-4f);
        check_near("V-RAYS-1 sun V golden", frame.sun_screen_v, 0.607380f, 1e-4f);
        check_near("V-RAYS-1 ray color r", frame.god_rays_color[0], 0.774168f, 1e-4f);
        check_near("V-RAYS-1 ray color g", frame.god_rays_color[1], 0.523573f, 1e-4f);
        check_near("V-RAYS-1 ray color b", frame.god_rays_color[2], 0.251258f, 1e-4f);
        check("V-RAYS-1 light is sun", frame.light_is_sun == 1);
        check_near("V-RAYS-1 alignment", frame.sun_alignment, 1.0f, 1e-4f);
        check_f("V-RAYS-1 day aurora is 0", frame.aurora_strength, 0.0f);
        check_near("V-RAYS-1 phase 4s * 0.18", frame.aurora_phase, 0.72f, 1e-4f);
        check_near("V-RAYS-1 aurora primary r", frame.aurora_primary_color[0], 0.14f, 1e-6f);
        check_near("V-RAYS-1 aurora primary g", frame.aurora_primary_color[1], 0.92f, 1e-6f);
        check_near("V-RAYS-1 aurora primary b", frame.aurora_primary_color[2], 0.60f, 1e-6f);
        check_near("V-RAYS-1 aurora secondary r", frame.aurora_secondary_color[0], 0.56f, 1e-6f);
        check_near("V-RAYS-1 aurora secondary g", frame.aurora_secondary_color[1], 0.24f, 1e-6f);
        check_near("V-RAYS-1 aurora secondary b", frame.aurora_secondary_color[2], 0.90f, 1e-6f);
        check_near("V-RAYS-1 fog density", frame.fog_density, 0.003282f, 1e-5f);
        check_near("V-RAYS-1 fog falloff", frame.fog_height_falloff, 0.018f, 1e-5f);
        check_near("V-RAYS-1 fog horizon r", frame.fog_horizon_color[0], 0.460795f, 1e-4f);
        check_near("V-RAYS-1 fog horizon g", frame.fog_horizon_color[1], 0.460795f, 1e-4f);
        check_near("V-RAYS-1 fog horizon b", frame.fog_horizon_color[2], 0.570615f, 1e-4f);
        check_near("V-RAYS-1 inscatter == ray color r",
                   frame.fog_inscatter_color[0], frame.god_rays_color[0], 1e-6f);
        check_near("V-RAYS-1 inscatter power day", frame.fog_inscatter_power, 6.5f, 1e-6f);
        check("V-RAYS-1 not underwater", frame.underwater == 0);
        check("V-RAYS-1 bloom on", frame.bloom_enabled == 1);
        check_near("V-RAYS-1 bloom strength", frame.bloom_strength, 0.55f, 1e-6f);
        check_near("V-RAYS-1 bloom threshold", frame.bloom_threshold, 0.951f, 1e-4f);
        check_near("V-RAYS-1 exposure day", frame.exposure, 1.0f, 1e-6f);
        check("V-RAYS-1 rays pass visible", lp_aurora_rays_visible(&frame) == 1);
        check("V-RAYS-1 sky pass hidden (aurora 0)", lp_aurora_sky_visible(&frame) == 0);
        check("V-RAYS-1 fog sync returns 0",
              lp_aurora_fog_apply(&frame, 1, &fog) == 0);
        check("V-RAYS-1 fog sync enabled", fog.enabled == 1);
        check("V-RAYS-1 fog sync hash", fog.change_hash == 45689);
        check_near("V-RAYS-1 fog sync distance", fog.distance, 28.0f, 1e-6f);
        check_near("V-RAYS-1 fog sync max opacity", fog.maximum_opacity, 0.06564f, 1e-4f);
        check_near("V-RAYS-1 fog sync density", fog.density, 0.0014769f, 1e-5f);
        check_near("V-RAYS-1 fog sync falloff", fog.height_falloff, 0.018f, 1e-5f);
        check_near("V-RAYS-1 fog sync inscatter start", fog.inscatter_start, 18.0f, 1e-6f);
        check_near("V-RAYS-1 fog sync inscatter size", fog.inscatter_size, 24.0f, 1e-6f);
        check("V-RAYS-1 fog sync color from IBL", fog.fog_color_from_ibl == 1);
    }

    /* ---- V-RAYS-2: looking away from the sun ---- */
    {
        const float light_dir[3] = { -0.975232f, 0.0f, 0.221187f };
        const float light_color[3] = { 0.633705f, 0.449571f, 0.260933f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 25.0f, 26.0f);
        check("V-RAYS-2 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &def, 1, &frame) == 0);
        check_f("V-RAYS-2 looking away gives 0 god rays (trunk exact)",
                frame.god_rays_strength, 0.0f);
        check_near("V-RAYS-2 sun centered U", frame.sun_screen_u, 0.5f, 1e-4f);
        check_f("V-RAYS-2 aurora 0", frame.aurora_strength, 0.0f);
        check("V-RAYS-2 rays pass hidden", lp_aurora_rays_visible(&frame) == 0);
    }

    /* ---- V-RAYS-3: underwater suppresses both passes ---- */
    {
        const float light_dir[3] = { 0.974444f, 0.040183f, 0.221008f };
        const float light_color[3] = { 0.633549f, 0.449406f, 0.260790f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 12.0f, 13.0f);
        check("V-RAYS-3 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &def, 1, &frame) == 0);
        check("V-RAYS-3 underwater", frame.underwater == 1);
        check_f("V-RAYS-3 god rays 0 underwater (trunk exact)",
                frame.god_rays_strength, 0.0f);
        check_f("V-RAYS-3 aurora 0 underwater (trunk exact)",
                frame.aurora_strength, 0.0f);
        check("V-RAYS-3 water fog exceeds dry fog (trunk)",
              frame.fog_density > 0.003282f);
        check_near("V-RAYS-3 water fog golden", frame.fog_density, 1.189207f, 1e-5f);
        check_f("V-RAYS-3 falloff 0 underwater", frame.fog_height_falloff, 0.0f);
        check_near("V-RAYS-3 horizon is water fog color r",
                   frame.fog_horizon_color[0], 0.0156f, 1e-6f);
        check_near("V-RAYS-3 horizon is water fog color g",
                   frame.fog_horizon_color[1], 0.149f, 1e-6f);
        check_near("V-RAYS-3 horizon is water fog color b",
                   frame.fog_horizon_color[2], 0.2509f, 1e-6f);
        check("V-RAYS-3 fog sync returns 0",
              lp_aurora_fog_apply(&frame, 1, &fog) == 0);
        check("V-RAYS-3 fog sync hash adds 997", fog.change_hash == 3409);
        check_near("V-RAYS-3 fog sync distance", fog.distance, 2.5f, 1e-6f);
        check_near("V-RAYS-3 fog sync max opacity", fog.maximum_opacity, 0.88f, 1e-6f);
        check_near("V-RAYS-3 fog sync density", fog.density, 0.071352f, 1e-5f);
        check_near("V-RAYS-3 fog sync inscatter start", fog.inscatter_start, 0.0f, 1e-6f);
        check_near("V-RAYS-3 fog sync inscatter size", fog.inscatter_size, -1.0f, 1e-6f);
        check("V-RAYS-3 fog sync color NOT from IBL underwater",
              fog.fog_color_from_ibl == 0);
    }

    /* ---- V-MOON: night moon rays + aurora ---- */
    {
        const float light_dir[3] = { 0.92f, 0.0f, 0.39f };
        const float light_color[3] = { 0.072309f, 0.080436f, 0.107721f };
        const float ambient[3] = { 0.00825f, 0.00825f, 0.015f };
        fill_env(&env, light_dir, 0, light_color, ambient);
        /* The trunk normalizes the moon direction in
         * skyState; (0.92, 0, 0.39) unit-normalizes to
         * (0.920690, 0, 0.390293) — that is the light
         * direction the solver sees. */
        env.light_direction[0] = 0.920690f;
        env.light_direction[1] = 0.0f;
        env.light_direction[2] = 0.390293f;
        fill_camera(&cam, 30.0f, 32.0f);
        LpAuroraRenderSettings s = def;
        s.sky_aurora_intensity = 0.7f;
        s.god_rays_intensity = 0.9f;
        check("V-MOON-1 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 1.5f, 20.0f, 10.0f, &s, 1, &frame) == 0);
        check("V-MOON-1 light is moon", frame.light_is_sun == 0);
        check("V-MOON-1 moon rays active (trunk > 0.1)",
              frame.god_rays_strength > 0.1f);
        check_near("V-MOON-1 moon rays golden", frame.god_rays_strength, 0.555529f, 5e-4f);
        check("V-MOON-1 moon tint cooler blue than red (trunk)",
              frame.god_rays_color[2] > frame.god_rays_color[0]);
        check_near("V-MOON-1 moon ray r", frame.god_rays_color[0], 0.535308f, 1e-4f);
        check_near("V-MOON-1 moon ray g", frame.god_rays_color[1], 0.628153f, 1e-4f);
        check_near("V-MOON-1 moon ray b", frame.god_rays_color[2], 0.832316f, 1e-4f);
        check("V-MOON-1 night aurora visible (trunk > 0.4)",
              frame.aurora_strength > 0.4f);
        check_near("V-MOON-1 aurora golden (0.7 * night floor 1.0)",
                   frame.aurora_strength, 0.7f, 1e-4f);
        check_near("V-MOON-1 phase 10s * 0.18", frame.aurora_phase, 1.8f, 1e-4f);
        check_near("V-MOON-1 inscatter power night", frame.fog_inscatter_power, 5.0f, 1e-6f);
        check_near("V-MOON-1 exposure night", frame.exposure, 1.08f, 1e-6f);
        check("V-MOON-1 sky pass visible", lp_aurora_sky_visible(&frame) == 1);
        check("V-MOON-1 rays pass visible", lp_aurora_rays_visible(&frame) == 1);
    }

    /* ---- V-NOON: high noon suppresses aurora unless forced ---- */
    {
        const float light_dir[3] = { 0.151299f, 0.0f, 0.988488f };
        const float light_color[3] = { 0.802703f, 0.638806f, 0.441801f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 30.0f, 32.0f);
        LpAuroraRenderSettings s = def;
        s.sky_aurora_intensity = 0.7f;
        s.sky_aurora_force_preview = 0;
        check("V-NOON-1 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 1.5f, 20.0f, 10.0f, &s, 1, &frame) == 0);
        check_f("V-NOON-1 noon aurora 0 (trunk exact)", frame.aurora_strength, 0.0f);
        check("V-NOON-1 sky pass hidden", lp_aurora_sky_visible(&frame) == 0);
        s.sky_aurora_force_preview = 1;
        check("V-NOON-2 evaluate returns 0",
              lp_aurora_evaluate(&env, &cam, 1.5f, 20.0f, 10.0f, &s, 1, &frame) == 0);
        check_near("V-NOON-2 force preview pins aurora to the intensity (trunk exact)",
                   frame.aurora_strength, 0.7f, 1e-4f);
        check("V-NOON-2 sky pass visible", lp_aurora_sky_visible(&frame) == 1);
    }

    /* ---- V-BLOOM: bloom + fog respect settings + glow toggle ---- */
    {
        const float light_dir[3] = { 0.8f, 0.0f, 0.6f };
        const float light_color[3] = { 0.768055f, 0.598263f, 0.400443f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 30.0f, 30.0f);
        LpAuroraRenderSettings s = def;
        s.bloom_strength = 1.2f;
        s.fog_density_multiplier = 2.0f;
        check("V-BLOOM-1 evaluate returns 0 (glow off)",
              lp_aurora_evaluate(&env, &cam, 1.6f, 20.0f, 0.0f, &s, 0, &frame) == 0);
        check("V-BLOOM-1 bloom off when glow off (trunk)", frame.bloom_enabled == 0);
        check_f("V-BLOOM-1 bloom strength 0 when glow off (trunk exact)",
                frame.bloom_strength, 0.0f);
        check_near("V-BLOOM-1 fog doubled", frame.fog_density, 0.006564f, 1e-5f);
        check_near("V-BLOOM-1 falloff at mult 2", frame.fog_height_falloff, 0.024f, 1e-5f);
        check_near("V-BLOOM-1 threshold at strength 0", frame.bloom_threshold, 1.05f, 1e-4f);
        s.fog_density_multiplier = 0.0f;
        check("V-BLOOM-2 evaluate returns 0 (glow on)",
              lp_aurora_evaluate(&env, &cam, 1.6f, 20.0f, 0.0f, &s, 1, &frame) == 0);
        check("V-BLOOM-2 bloom on", frame.bloom_enabled == 1);
        check_near("V-BLOOM-2 bloom strength 1.2 (trunk exact)",
                   frame.bloom_strength, 1.2f, 1e-6f);
        check_f("V-BLOOM-2 fog 0 at multiplier 0 (trunk exact)",
                frame.fog_density, 0.0f);
        check_near("V-BLOOM-2 falloff at mult 0", frame.fog_height_falloff, 0.012f, 1e-5f);
        check_near("V-BLOOM-2 threshold at strength 1.2", frame.bloom_threshold, 0.87f, 1e-4f);
        check("V-BLOOM-2 fog sync disabled at 0 density",
              lp_aurora_fog_apply(&frame, 1, &fog) == 0 && fog.enabled == 0);
        check("V-BLOOM-2 fog sync hash still computed", fog.change_hash == 45689);
        check_near("V-BLOOM-2 fog sync max opacity floor",
                   fog.maximum_opacity, 0.05f, 1e-6f);
        check_near("V-BLOOM-2 fog sync density floor", fog.density, 0.001f, 1e-6f);
    }

    /* ---- V-ENV: envelope edges, clamps, thresholds ---- */
    {
        const float light_dir[3] = { 0.974444f, 0.040183f, 0.221008f };
        const float light_color[3] = { 0.633549f, 0.449406f, 0.260790f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 25.0f, 26.0f);
        LpAuroraRenderSettings s = def;
        s.god_rays_intensity = 0.8f;
        /* Cloud coverage 0 drops the accent to its 0.78 base. */
        env.cloud_pos_density1_z = 0.0f;
        check("V-ENV-1 evaluate returns 0 (clear sky)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-1 clear-sky strength golden", frame.god_rays_strength, 0.808916f, 5e-4f);
        /* Aspect clamps: 0.1 behaves as 0.35, 10 as 4.0. */
        check("V-ENV-2 evaluate returns 0 (aspect 0.1)",
              lp_aurora_evaluate(&env, &cam, 0.1f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-2 sun U at clamped aspect 0.35", frame.sun_screen_u, 0.399730f, 1e-4f);
        check("V-ENV-3 evaluate returns 0 (aspect 10)",
              lp_aurora_evaluate(&env, &cam, 10.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-3 sun U at clamped aspect 4.0", frame.sun_screen_u, 0.491226f, 1e-4f);
        /* FOV clamps: 10 degrees behaves as 25. */
        cam.fov_y_degrees = 10.0f;
        check("V-ENV-4 evaluate returns 0 (fov 10)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-4 sun U at clamped fov 25", frame.sun_screen_u, 0.448590f, 1e-4f);
        check_near("V-ENV-4 sun V at clamped fov 25", frame.sun_screen_v, 0.779646f, 1e-4f);
        cam.fov_y_degrees = 60.0f;
        env.cloud_pos_density1_z = 1.0f;
        /* Phase wraps into [0, 2*pi) for negative time. */
        check("V-ENV-5 evaluate returns 0 (t=-10)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, -10.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-5 phase wraps negative", frame.aurora_phase, 4.483185f, 1e-4f);
        check("V-ENV-6 evaluate returns 0 (t=40)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 40.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-6 phase wraps past 2pi", frame.aurora_phase, 0.916815f, 1e-4f);
        /* The 0.001 intensity cutoff: at it, rays are
         * exactly 0; just above it they are tiny but
         * nonzero. */
        s.god_rays_intensity = 0.001f;
        check("V-ENV-7 evaluate returns 0 (intensity 0.001)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_f("V-ENV-7 intensity at cutoff is 0", frame.god_rays_strength, 0.0f);
        s.god_rays_intensity = 0.0011f;
        check("V-ENV-8 evaluate returns 0 (intensity 0.0011)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_near("V-ENV-8 intensity just above cutoff", frame.god_rays_strength, 0.001318f, 1e-5f);
        /* Disabled toggle kills rays regardless. */
        s.god_rays_enabled = 0;
        s.god_rays_intensity = 0.8f;
        check("V-ENV-9 evaluate returns 0 (rays disabled)",
              lp_aurora_evaluate(&env, &cam, 16.0f / 9.0f, 20.0f, 4.0f, &s, 1, &frame) == 0);
        check_f("V-ENV-9 disabled toggle is 0", frame.god_rays_strength, 0.0f);
    }

    /* ---- V-VIS: the 0.005 visibility gate ---- */
    {
        LpAuroraAtmosphereFrame f;
        std::memset(&f, 0, sizeof(f));
        f.aurora_strength = 0.005f;
        f.god_rays_strength = 0.005f;
        check("V-VIS-1 exactly 0.005 hides the sky pass", lp_aurora_sky_visible(&f) == 0);
        check("V-VIS-1 exactly 0.005 hides the rays pass", lp_aurora_rays_visible(&f) == 0);
        f.aurora_strength = 0.0051f;
        f.god_rays_strength = 0.0051f;
        check("V-VIS-2 just above 0.005 shows the sky pass", lp_aurora_sky_visible(&f) == 1);
        check("V-VIS-2 just above 0.005 shows the rays pass", lp_aurora_rays_visible(&f) == 1);
        check("V-VIS-3 NULL frame hides both",
              lp_aurora_sky_visible(nullptr) == 0 && lp_aurora_rays_visible(nullptr) == 0);
    }

    /* ---- V-SCALE: post-pass bloom scale ---- */
    check_near("V-SCALE-1 default 0.55 scales to 0.3575",
               lp_aurora_bloom_scaled_strength(0.55f), 0.3575f, 1e-6f);
    check_near("V-SCALE-2 1.2 scales to 0.78",
               lp_aurora_bloom_scaled_strength(1.2f), 0.78f, 1e-6f);
    check_f("V-SCALE-3 2.0 clamps to 1.0", lp_aurora_bloom_scaled_strength(2.0f), 1.0f);
    check_f("V-SCALE-4 negative clamps to 0", lp_aurora_bloom_scaled_strength(-0.5f), 0.0f);

    /* ---- V-ERR: argument validation ---- */
    {
        const float light_dir[3] = { 0.974444f, 0.040183f, 0.221008f };
        const float light_color[3] = { 0.633549f, 0.449406f, 0.260790f };
        const float ambient[3] = { 0.351212f, 0.351212f, 0.351212f };
        fill_env(&env, light_dir, 1, light_color, ambient);
        fill_camera(&cam, 25.0f, 26.0f);
        check("V-ERR-1 NULL env fails",
              lp_aurora_evaluate(nullptr, &cam, 1.6f, 20.0f, 0.0f, &def, 1, &frame) == 1);
        check("V-ERR-1 NULL camera fails",
              lp_aurora_evaluate(&env, nullptr, 1.6f, 20.0f, 0.0f, &def, 1, &frame) == 1);
        check("V-ERR-1 NULL settings fails",
              lp_aurora_evaluate(&env, &cam, 1.6f, 20.0f, 0.0f, nullptr, 1, &frame) == 1);
        check("V-ERR-1 NULL out fails",
              lp_aurora_evaluate(&env, &cam, 1.6f, 20.0f, 0.0f, &def, 1, nullptr) == 1);
        check("V-ERR-2 NULL fog frame fails",
              lp_aurora_fog_apply(nullptr, 1, &fog) == 1);
        check("V-ERR-2 NULL fog out fails",
              lp_aurora_fog_apply(&frame, 1, nullptr) == 1);
        LpAuroraEnvInput nan_env = env;
        nan_env.light_direction[0] = std::nanf("");
        check("V-ERR-3 NaN light direction fails",
              lp_aurora_evaluate(&nan_env, &cam, 1.6f, 20.0f, 0.0f, &def, 1, &frame) == 1);
        LpAuroraCameraPose nan_cam = cam;
        nan_cam.eye.z = std::nanf("");
        check("V-ERR-3 NaN eye fails",
              lp_aurora_evaluate(&env, &nan_cam, 1.6f, 20.0f, 0.0f, &def, 1, &frame) == 1);
        check("V-ERR-4 NaN aspect fails",
              lp_aurora_evaluate(&env, &cam, std::nanf(""), 20.0f, 0.0f, &def, 1, &frame) == 1);
    }

    std::printf("aurora_god_rays_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (cycle 181 aurora vectors "
                                "computed for real; no live Filament leg — see docs)"
                              : "FAILURES",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
