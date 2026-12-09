/*
 * materials_harness — non-Qt check of the mirror-cycle-369
 * materials / renderer contract (Dec 9, 2026: Kaleaon/
 * Linkpoint-Android remote commit 853f4c00 "feat(materials):
 * enable depth culling and correct sky dome clipping", full
 * sha 853f4c00de4f3b547d96b8634549550af847167a, parent
 * d7557524; remote Android main fe51689d is a README-only
 * marker on top; v2.0.0.107 LIVE). This cycle mirrors ONLY
 * the MATERIALS/RENDERER half (14 files); the UI-shell half
 * of the same commit (ClassicAppShells / LiquidGlassShaders /
 * SkinNativeControls + UI deltas, incl. the "glass effects
 * state configuration in ViewerHost") is cycle 370 — NOT
 * touched here, and no symbol for it exists in this file.
 *
 * Pinned from the 14 files in the saved patches (goal
 * hidden_files/c369-materials-patches.txt), with the commit
 * verified via the GitHub API this cycle (STATUS 200,
 * message + tree 8696df3c match):
 *  - aurora_sky.mat / clouds.mat / god_rays.mat / stars.mat
 *    (app assets + materials/ sources): depthCulling false
 *    -> true; 1050 m dome (< CAMERA_FAR 1100 m) via
 *    Filament's projection matrix (no more clip.xyww far
 *    pin — z/w = 1.0 is the NEAR plane under reversed Z);
 *    zero-output arms became `discard`; clouds premultiply
 *    alpha for Filament's transparent blend; god rays
 *    retuned (radial 2.15 -> 2.45, pattern 0.45+0.95 ->
 *    0.35+0.90, core 7.5/0.42 -> 9.0/0.24, factor 0.52 ->
 *    0.42, clamp 0.85 -> 0.45, intensity discard 0.002).
 *  - EnvironmentRenderer.kt: setLayerVisibility gains
 *    showCloudsAndStars (default true); clouds/stars leave
 *    when !showSky OR !showCloudsAndStars; aurora/god-rays
 *    leave ONLY when !showSky; updateAurora takes effective
 *    strengths + tracks lastAppliedGodRaysStrength.
 *  - Materials.kt: clouds/stars via MobileMaterialCompiler
 *    .loadOrCompile(..., preferSourceOverAsset = true)
 *    with a load() fallback.
 *  - WorldRenderer.kt: syncGlow / syncAuroraFog move to
 *    FilamentRenderPolicy plans; the diagnostics snapshot
 *    carries RenderPipelineTelemetry; the GLES renderer
 *    reports the same telemetry shape with fixed values.
 *  - FilamentRenderPolicy.kt (NEW, +202): the pure policy
 *    resolvers mirrored here.
 *  - SceneDiagnostics.kt: RenderDebugFilter gains six
 *    toggles; RenderPipelineTelemetry (15 fields) joins the
 *    snapshot; the formatter prints the new fields + the
 *    telemetry section.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Constants: REVERSED_Z_FAR_PLANE_NDC 0.0,
 *    MAX_BLOOM_HIGHLIGHT_CLAMP 4.0,
 *    MAX_FILAMENT_BLOOM_STRENGTH 0.28,
 *    MAX_FILAMENT_GOD_RAYS_STRENGTH 0.45, SAFE levels = 3
 *    (= LP_GLOW_FILAMENT_LEVELS_MIN), bloom-resolution cap
 *    384, dome 1050 m / CAMERA_FAR 1100 m, discard
 *    thresholds, god-rays retune numbers, view-fog literals.
 *  - Filter defaults: 1/1/1/1/0/1 (showFilamentViewFog OFF).
 *  - resolvePostProcess: the bloomActive gate (glowOn &&
 *    showFilamentBloom && settings > 0.01 && requested >
 *    0.01); the OFF plan (512 px / 3 levels / "OFF"); the
 *    ON plan (safeStrength = requested * 0.35 in
 *    [0.02, 0.28], resolution capped at 384, levels 3,
 *    "LINEAR"); frame-absent falls back to the settings
 *    strength.
 *  - resolveViewFog: the enable gate (showFilamentViewFog
 *    && !underwater && fogDensity > 0.0005); the OFF plan
 *    (cutOff +infinity, inScatteringSize -1); the ON plan
 *    (distance 36, cutOff (draw * 1.10) in [64, max(far -
 *    40, 64)], maxOpacity (density * 14) in [0.04, 0.45],
 *    density (density * 0.25) in [0.0005, 0.012], height /
 *    heightFalloff 0, fogColorFromIbl 0, colour clamped
 *    [0, 1] with NULL -> 0.6/0.7/0.85).
 *  - resolveDynamicResolutionEnabled: user && filter.
 *  - resolveGodRaysStrength: 0 on the gates / non-finite /
 *    <= 0.005, else (raw * 0.65) in [0, 0.45].
 *  - resolveSkyAuroraStrength: 0 on the gates / non-finite
 *    / <= 0.005, else raw in [0, 1].
 *  - Sky-dome defaults: the 1050 m dome contract.
 *  - Layer visibility: clouds/stars need showSky AND
 *    showCloudsAndStars; aurora needs showSky only;
 *    god rays need showSky AND showGodRays (GLES gate).
 *  - GLES telemetry: ES3/ES2 labels, ACES/DIRECT, the
 *    fixed values (highlight 1, viewFog 0, dynRes 0,
 *    maxScale 100, refraction 0) and the active gates.
 *
 * Deliberately NOT declared (see the header, D-C369-6/7):
 * no Filament material / entity / compile symbol, no
 * MobileMaterialCompiler symbol, no glass-effects /
 * ViewerHost symbol. No session verb exists in this cycle
 * (D-C369-1): the applied plans + renderer flags are
 * shell-side Filament state. The five resolvers + defaults
 * + layer predicates + GLES telemetry are PURE and are
 * computed FOR REAL by the stub.
 *
 * FORWARD/BACK: untouched — no setMovement / lp_movement /
 * joystick symbol appears in any file this cycle adds or
 * changes; LpMovementInput keeps fwd and turn as SEPARATE
 * int32 fields; no movement state is read or written.
 * STALE-STICK: untouched — this piece adds no joystick
 * state and no style-change call site.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_status(const char* name, LpStatus got, LpStatus want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-4f && d < 1e-4f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_int(const char* name, int got, int want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", got);
        std::printf("      want: %d\n", want);
        failures++;
    }
}

static void check_string(const char* name, const char* got,
                         const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got ? got : "(null)");
        std::printf("      want: %s\n", want ? want : "(null)");
        failures++;
    }
}

static LpRenderDebugFilter default_filter() {
    LpRenderDebugFilter f{};
    (void)lp_render_debug_filter_defaults(&f);
    return f;
}

int main() {
    /* ---- Constants (FilamentRenderPolicy.kt + .mat files) ---- */
    check_float("REVERSED_Z_FAR_PLANE_NDC 0.0",
                LP_RENDER_POLICY_REVERSED_Z_FAR_PLANE_NDC, 0.0f);
    check_float("MAX_BLOOM_HIGHLIGHT_CLAMP 4.0",
                LP_RENDER_POLICY_MAX_BLOOM_HIGHLIGHT_CLAMP, 4.0f);
    check_float("MAX_FILAMENT_BLOOM_STRENGTH 0.28",
                LP_RENDER_POLICY_MAX_FILAMENT_BLOOM_STRENGTH, 0.28f);
    check_float("MAX_FILAMENT_GOD_RAYS_STRENGTH 0.45",
                LP_RENDER_POLICY_MAX_FILAMENT_GOD_RAYS_STRENGTH,
                0.45f);
    check_int("SAFE_FILAMENT_BLOOM_LEVELS 3",
              LP_RENDER_POLICY_SAFE_FILAMENT_BLOOM_LEVELS, 3);
    check_int("SAFE levels == GLOW_FILAMENT_LEVELS_MIN",
              LP_RENDER_POLICY_SAFE_FILAMENT_BLOOM_LEVELS,
              LP_GLOW_FILAMENT_LEVELS_MIN);
    check_int("BLOOM_RESOLUTION_MAX 384",
              LP_RENDER_POLICY_BLOOM_RESOLUTION_MAX, 384);
    check_float("SKY_DOME_RADIUS_M 1050",
                LP_SKY_DOME_RADIUS_M, 1050.0f);
    check_float("SKY_DOME_CAMERA_FAR_M 1100",
                LP_SKY_DOME_CAMERA_FAR_M, 1100.0f);
    check_float("SKY_DOME_CAMERA_FAR == LP_SUN_CAMERA_FAR",
                LP_SKY_DOME_CAMERA_FAR_M, LP_SUN_CAMERA_FAR);
    check_float("SKY_AURORA_ELEV_DISCARD 0.05",
                LP_SKY_AURORA_ELEV_DISCARD, 0.05f);
    check_float("SKY_AURORA_STRENGTH_DISCARD 0.005",
                LP_SKY_AURORA_STRENGTH_DISCARD, 0.005f);
    check_float("CLOUD_SCALE_DISCARD 0.001",
                LP_CLOUD_SCALE_DISCARD, 0.001f);
    check_float("CLOUD_ALPHA_DISCARD 0.001",
                LP_CLOUD_ALPHA_DISCARD, 0.001f);
    check_float("STAR_ALPHA_DISCARD 0.001",
                LP_STAR_ALPHA_DISCARD, 0.001f);
    check_float("GOD_RAYS_STRENGTH_DISCARD 0.005",
                LP_GOD_RAYS_STRENGTH_DISCARD, 0.005f);
    check_float("GOD_RAYS_INTENSITY_DISCARD 0.002",
                LP_GOD_RAYS_INTENSITY_DISCARD, 0.002f);
    check_float("GOD_RAYS_RADIAL_DECAY 2.45",
                LP_GOD_RAYS_RADIAL_DECAY, 2.45f);
    check_float("GOD_RAYS_PATTERN_BASE 0.35",
                LP_GOD_RAYS_PATTERN_BASE, 0.35f);
    check_float("GOD_RAYS_PATTERN_SCALE 0.90",
                LP_GOD_RAYS_PATTERN_SCALE, 0.90f);
    check_float("GOD_RAYS_CORE_DECAY 9.0",
                LP_GOD_RAYS_CORE_DECAY, 9.0f);
    check_float("GOD_RAYS_CORE_GAIN 0.24",
                LP_GOD_RAYS_CORE_GAIN, 0.24f);
    check_float("GOD_RAYS_INTENSITY_FACTOR 0.42",
                LP_GOD_RAYS_INTENSITY_FACTOR, 0.42f);
    check_float("GOD_RAYS_INTENSITY_MAX 0.45",
                LP_GOD_RAYS_INTENSITY_MAX, 0.45f);
    check_float("VIEW_FOG_DISTANCE_M 36",
                LP_RENDER_POLICY_VIEW_FOG_DISTANCE_M, 36.0f);
    check_float("VIEW_FOG_DENSITY_GATE 0.0005",
                LP_RENDER_POLICY_VIEW_FOG_DENSITY_GATE, 0.0005f);

    /* ---- Filter defaults (SceneDiagnostics.kt) ---- */
    {
        LpRenderDebugFilter f{};
        check_status("filter defaults ok",
                     lp_render_debug_filter_defaults(&f), LP_OK);
        check_int("default show_clouds_and_stars 1",
                  f.show_clouds_and_stars, 1);
        check_int("default show_sky_aurora 1",
                  f.show_sky_aurora, 1);
        check_int("default show_god_rays 1",
                  f.show_god_rays, 1);
        check_int("default show_filament_bloom 1",
                  f.show_filament_bloom, 1);
        check_int("default show_filament_view_fog 0",
                  f.show_filament_view_fog, 0);
        check_int("default enable_dynamic_resolution 1",
                  f.enable_dynamic_resolution, 1);
        check_status("filter defaults NULL -> INVALID_ARGUMENT",
                     lp_render_debug_filter_defaults(nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- resolvePostProcess (FilamentRenderPolicy.kt) ---- */
    {
        LpRenderDebugFilter f = default_filter();
        LpFilamentPostProcessPlan p{};
        /* OFF: glow off. */
        check_status("post glow-off ok",
                     lp_render_policy_resolve_post_process(
                         0, 0.5f, 0, 0.0f, &f, &p), LP_OK);
        check_int("post glow-off postProcessing 0",
                  p.post_processing_enabled, 0);
        check_int("post glow-off bloom 0", p.bloom_enabled, 0);
        check_float("post glow-off strength 0",
                    p.bloom_strength, 0.0f);
        check_int("post glow-off resolution 512",
                  p.bloom_resolution, 512);
        check_int("post glow-off levels 3", p.bloom_levels, 3);
        check_int("post glow-off threshold 1",
                  p.bloom_threshold, 1);
        check_float("post glow-off highlight 4.0",
                    p.bloom_highlight_clamp, 4.0f);
        check_float("post glow-off anamorphism 1.0",
                    p.bloom_anamorphism, 1.0f);
        check_int("post glow-off lensFlare 0",
                  p.bloom_lens_flare, 0);
        check_int("post glow-off additive 1",
                  p.bloom_additive, 1);
        check_string("post glow-off tone OFF",
                     p.tone_mapping_label, "OFF");
        /* OFF: bloom filter off. */
        LpRenderDebugFilter no_bloom = f;
        no_bloom.show_filament_bloom = 0;
        check_status("post bloom-filter-off ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 1, 0.5f, &no_bloom, &p), LP_OK);
        check_int("post bloom-filter-off postProcessing 0",
                  p.post_processing_enabled, 0);
        check_string("post bloom-filter-off tone OFF",
                     p.tone_mapping_label, "OFF");
        /* OFF: settings strength at the 0.01 gate. */
        check_status("post settings-0.005 ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.005f, 0, 0.0f, &f, &p), LP_OK);
        check_int("post settings-0.005 postProcessing 0",
                  p.post_processing_enabled, 0);
        /* OFF: frame strength at the 0.01 gate. */
        check_status("post frame-0.005 ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 1, 0.005f, &f, &p), LP_OK);
        check_int("post frame-0.005 postProcessing 0",
                  p.post_processing_enabled, 0);
        /* ON: no frame — settings strength is the request. */
        check_status("post no-frame ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 0, 0.0f, &f, &p), LP_OK);
        check_int("post no-frame postProcessing 1",
                  p.post_processing_enabled, 1);
        check_int("post no-frame bloom 1", p.bloom_enabled, 1);
        check_float("post no-frame strength 0.5*0.35=0.175",
                    p.bloom_strength, 0.175f);
        check_int("post no-frame resolution 384",
                  p.bloom_resolution, 384);
        check_int("post no-frame levels 3", p.bloom_levels, 3);
        check_int("post no-frame threshold 1",
                  p.bloom_threshold, 1);
        check_float("post no-frame highlight 4.0",
                    p.bloom_highlight_clamp, 4.0f);
        check_float("post no-frame anamorphism 1.0",
                    p.bloom_anamorphism, 1.0f);
        check_int("post no-frame lensFlare 0",
                  p.bloom_lens_flare, 0);
        check_int("post no-frame additive 1",
                  p.bloom_additive, 1);
        check_string("post no-frame tone LINEAR",
                     p.tone_mapping_label, "LINEAR");
        /* ON: frame 1.0 caps at 0.28. */
        check_status("post frame-1.0 ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 1, 1.0f, &f, &p), LP_OK);
        check_float("post frame-1.0 strength capped 0.28",
                    p.bloom_strength, 0.28f);
        check_int("post frame-1.0 postProcessing 1",
                  p.post_processing_enabled, 1);
        /* ON: frame 0.03 floors at 0.02. */
        check_status("post frame-0.03 ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 1, 0.03f, &f, &p), LP_OK);
        check_float("post frame-0.03 strength floored 0.02",
                    p.bloom_strength, 0.02f);
        /* ON: frame 0.08 -> 0.028. */
        check_status("post frame-0.08 ok",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 1, 0.08f, &f, &p), LP_OK);
        check_float("post frame-0.08 strength 0.028",
                    p.bloom_strength, 0.028f);
        /* NULL args. */
        check_status("post NULL filter -> INVALID_ARGUMENT",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 0, 0.0f, nullptr, &p),
                     LP_INVALID_ARGUMENT);
        check_status("post NULL out -> INVALID_ARGUMENT",
                     lp_render_policy_resolve_post_process(
                         1, 0.5f, 0, 0.0f, &f, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- resolveViewFog (FilamentRenderPolicy.kt) ---- */
    {
        LpRenderDebugFilter f = default_filter();
        LpRenderDebugFilter fog_on = f;
        LpFilamentViewFogPlan p{};
        const float colour[3] = {0.2f, 0.4f, 0.9f};
        fog_on.show_filament_view_fog = 1;
        /* OFF: filter off. */
        check_status("fog filter-off ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 192.0f, 1100.0f, &f, &p),
                     LP_OK);
        check_int("fog filter-off enabled 0", p.enabled, 0);
        check_float("fog filter-off distance 0", p.distance, 0.0f);
        check_int("fog filter-off cutOff +inf",
                  std::isinf(p.cut_off_distance) ? 1 : 0, 1);
        check_float("fog filter-off maxOpacity 0",
                    p.maximum_opacity, 0.0f);
        check_float("fog filter-off density 0", p.density, 0.0f);
        check_float("fog filter-off height 0", p.height, 0.0f);
        check_float("fog filter-off heightFalloff 0",
                    p.height_falloff, 0.0f);
        check_float("fog filter-off inScatteringStart 0",
                    p.in_scattering_start, 0.0f);
        check_float("fog filter-off inScatteringSize -1",
                    p.in_scattering_size, -1.0f);
        check_int("fog filter-off fogColorFromIbl 0",
                  p.fog_color_from_ibl, 0);
        check_float("fog filter-off colorR 0", p.color_r, 0.0f);
        check_float("fog filter-off colorG 0", p.color_g, 0.0f);
        check_float("fog filter-off colorB 0", p.color_b, 0.0f);
        /* OFF: underwater. */
        check_status("fog underwater ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 1, 192.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_int("fog underwater enabled 0", p.enabled, 0);
        /* OFF: density at the 0.0005 gate. */
        check_status("fog density-0.0005 ok",
                     lp_render_policy_resolve_view_fog(
                         0.0005f, colour, 0, 192.0f, 1100.0f,
                         &fog_on, &p), LP_OK);
        check_int("fog density-0.0005 enabled 0", p.enabled, 0);
        /* OFF: density 0. */
        check_status("fog density-0 ok",
                     lp_render_policy_resolve_view_fog(
                         0.0f, colour, 0, 192.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_int("fog density-0 enabled 0", p.enabled, 0);
        /* ON: density 0.01, draw 192, far 1100. */
        check_status("fog on ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 192.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_int("fog on enabled 1", p.enabled, 1);
        check_float("fog on distance 36", p.distance, 36.0f);
        check_float("fog on cutOff 192*1.10=211.2",
                    p.cut_off_distance, 211.2f);
        check_float("fog on maxOpacity 0.01*14=0.14",
                    p.maximum_opacity, 0.14f);
        check_float("fog on density 0.01*0.25=0.0025",
                    p.density, 0.0025f);
        check_float("fog on height 0", p.height, 0.0f);
        check_float("fog on heightFalloff 0",
                    p.height_falloff, 0.0f);
        check_float("fog on inScatteringStart 0",
                    p.in_scattering_start, 0.0f);
        check_float("fog on inScatteringSize -1",
                    p.in_scattering_size, -1.0f);
        check_int("fog on fogColorFromIbl 0",
                  p.fog_color_from_ibl, 0);
        check_float("fog on colorR 0.2", p.color_r, 0.2f);
        check_float("fog on colorG 0.4", p.color_g, 0.4f);
        check_float("fog on colorB 0.9", p.color_b, 0.9f);
        /* ON: density 0.05 clamps opacity + density. */
        check_status("fog density-0.05 ok",
                     lp_render_policy_resolve_view_fog(
                         0.05f, colour, 0, 512.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog density-0.05 maxOpacity capped 0.45",
                    p.maximum_opacity, 0.45f);
        check_float("fog density-0.05 density capped 0.012",
                    p.density, 0.012f);
        check_float("fog density-0.05 cutOff 512*1.10=563.2",
                    p.cut_off_distance, 563.2f);
        /* ON: draw 1024 clamps cutOff to far-40 = 1060. */
        check_status("fog draw-1024 ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 1024.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog draw-1024 cutOff capped 1060",
                    p.cut_off_distance, 1060.0f);
        /* ON: draw 10 clamps cutOff to 64. */
        check_status("fog draw-10 ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 10.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog draw-10 cutOff floored 64",
                    p.cut_off_distance, 64.0f);
        /* ON: cameraFar 100 -> hi = max(60, 64) = 64. */
        check_status("fog far-100 ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 192.0f, 100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog far-100 cutOff 64",
                    p.cut_off_distance, 64.0f);
        /* ON: NULL colour -> trunk defaults 0.6/0.7/0.85. */
        check_status("fog NULL colour ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, nullptr, 0, 192.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog NULL colour R 0.6", p.color_r, 0.6f);
        check_float("fog NULL colour G 0.7", p.color_g, 0.7f);
        check_float("fog NULL colour B 0.85", p.color_b, 0.85f);
        /* ON: out-of-range colour clamps to [0, 1]. */
        const float wild[3] = {1.5f, -0.2f, 0.5f};
        check_status("fog wild colour ok",
                     lp_render_policy_resolve_view_fog(
                         0.01f, wild, 0, 192.0f, 1100.0f, &fog_on,
                         &p), LP_OK);
        check_float("fog wild colour R clamped 1.0",
                    p.color_r, 1.0f);
        check_float("fog wild colour G clamped 0.0",
                    p.color_g, 0.0f);
        check_float("fog wild colour B 0.5", p.color_b, 0.5f);
        /* NULL args. */
        check_status("fog NULL filter -> INVALID_ARGUMENT",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 192.0f, 1100.0f, nullptr,
                         &p), LP_INVALID_ARGUMENT);
        check_status("fog NULL out -> INVALID_ARGUMENT",
                     lp_render_policy_resolve_view_fog(
                         0.01f, colour, 0, 192.0f, 1100.0f, &fog_on,
                         nullptr), LP_INVALID_ARGUMENT);
    }

    /* ---- resolveDynamicResolutionEnabled ---- */
    {
        LpRenderDebugFilter f = default_filter();
        LpRenderDebugFilter off = f;
        off.enable_dynamic_resolution = 0;
        check_int("dynres user 1 + filter 1 -> 1",
                  lp_render_policy_dynamic_resolution_enabled(1, &f),
                  1);
        check_int("dynres user 0 + filter 1 -> 0",
                  lp_render_policy_dynamic_resolution_enabled(0, &f),
                  0);
        check_int("dynres user 1 + filter 0 -> 0",
                  lp_render_policy_dynamic_resolution_enabled(1,
                                                              &off),
                  0);
        check_int("dynres user 0 + filter 0 -> 0",
                  lp_render_policy_dynamic_resolution_enabled(0,
                                                              &off),
                  0);
        check_int("dynres NULL filter -> -1",
                  lp_render_policy_dynamic_resolution_enabled(1,
                                                              nullptr),
                  -1);
    }

    /* ---- resolveGodRaysStrength ---- */
    {
        LpRenderDebugFilter f = default_filter();
        LpRenderDebugFilter off = f;
        off.show_god_rays = 0;
        const float nan = std::numeric_limits<float>::quiet_NaN();
        check_float("godrays 0.5 -> 0.325",
                    lp_render_policy_god_rays_strength(0.5f, 1, &f),
                    0.325f);
        check_float("godrays 1.0 capped 0.45",
                    lp_render_policy_god_rays_strength(1.0f, 1, &f),
                    0.45f);
        check_float("godrays 0.005 gate -> 0",
                    lp_render_policy_god_rays_strength(0.005f, 1, &f),
                    0.0f);
        check_float("godrays 0.004 -> 0",
                    lp_render_policy_god_rays_strength(0.004f, 1, &f),
                    0.0f);
        check_float("godrays NaN -> 0",
                    lp_render_policy_god_rays_strength(nan, 1, &f),
                    0.0f);
        check_float("godrays -1 -> 0",
                    lp_render_policy_god_rays_strength(-1.0f, 1, &f),
                    0.0f);
        check_float("godrays showSky 0 -> 0",
                    lp_render_policy_god_rays_strength(0.5f, 0, &f),
                    0.0f);
        check_float("godrays filter off -> 0",
                    lp_render_policy_god_rays_strength(0.5f, 1, &off),
                    0.0f);
        check_float("godrays 0.01 -> 0.0065",
                    lp_render_policy_god_rays_strength(0.01f, 1, &f),
                    0.0065f);
        check_float("godrays NULL filter -> -1",
                    lp_render_policy_god_rays_strength(0.5f, 1,
                                                       nullptr),
                    -1.0f);
    }

    /* ---- resolveSkyAuroraStrength ---- */
    {
        LpRenderDebugFilter f = default_filter();
        LpRenderDebugFilter off = f;
        off.show_sky_aurora = 0;
        const float nan = std::numeric_limits<float>::quiet_NaN();
        check_float("aurora 0.5 -> 0.5",
                    lp_render_policy_sky_aurora_strength(0.5f, 1,
                                                         &f),
                    0.5f);
        check_float("aurora 2.0 capped 1.0",
                    lp_render_policy_sky_aurora_strength(2.0f, 1,
                                                         &f),
                    1.0f);
        check_float("aurora 0.005 gate -> 0",
                    lp_render_policy_sky_aurora_strength(0.005f, 1,
                                                         &f),
                    0.0f);
        check_float("aurora NaN -> 0",
                    lp_render_policy_sky_aurora_strength(nan, 1, &f),
                    0.0f);
        check_float("aurora showSky 0 -> 0",
                    lp_render_policy_sky_aurora_strength(0.5f, 0,
                                                         &f),
                    0.0f);
        check_float("aurora filter off -> 0",
                    lp_render_policy_sky_aurora_strength(0.5f, 1,
                                                         &off),
                    0.0f);
        check_float("aurora 0.007 -> 0.007",
                    lp_render_policy_sky_aurora_strength(0.007f, 1,
                                                         &f),
                    0.007f);
        check_float("aurora NULL filter -> -1",
                    lp_render_policy_sky_aurora_strength(0.5f, 1,
                                                         nullptr),
                    -1.0f);
    }

    /* ---- Sky-dome defaults ---- */
    {
        LpSkyDome d{};
        check_status("sky dome defaults ok",
                     lp_sky_dome_defaults(&d), LP_OK);
        check_float("dome radius 1050", d.dome_radius_m, 1050.0f);
        check_float("dome camera far 1100", d.camera_far_m, 1100.0f);
        check_float("dome reversed-Z far 0.0",
                    d.reversed_z_far_plane_ndc, 0.0f);
        check_int("dome depthCulling 1", d.depth_culling, 1);
        check_float("dome aurora elev discard 0.05",
                    d.aurora_elev_discard, 0.05f);
        check_float("dome aurora strength discard 0.005",
                    d.aurora_strength_discard, 0.005f);
        check_float("dome cloud scale discard 0.001",
                    d.cloud_scale_discard, 0.001f);
        check_float("dome cloud alpha discard 0.001",
                    d.cloud_alpha_discard, 0.001f);
        check_float("dome star alpha discard 0.001",
                    d.star_alpha_discard, 0.001f);
        check_float("dome god-rays strength discard 0.005",
                    d.god_rays_strength_discard, 0.005f);
        check_float("dome god-rays intensity discard 0.002",
                    d.god_rays_intensity_discard, 0.002f);
        check_int("dome clouds premultiplied alpha 1",
                  d.clouds_premultiplied_alpha, 1);
        check_float("dome god-rays radial 2.45",
                    d.god_rays_radial_decay, 2.45f);
        check_float("dome god-rays pattern base 0.35",
                    d.god_rays_pattern_base, 0.35f);
        check_float("dome god-rays pattern scale 0.90",
                    d.god_rays_pattern_scale, 0.90f);
        check_float("dome god-rays core decay 9.0",
                    d.god_rays_core_decay, 9.0f);
        check_float("dome god-rays core gain 0.24",
                    d.god_rays_core_gain, 0.24f);
        check_float("dome god-rays intensity factor 0.42",
                    d.god_rays_intensity_factor, 0.42f);
        check_float("dome god-rays intensity max 0.45",
                    d.god_rays_intensity_max, 0.45f);
        check_status("sky dome NULL out -> INVALID_ARGUMENT",
                     lp_sky_dome_defaults(nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Layer visibility (EnvironmentRenderer.kt) ---- */
    {
        LpEnvironmentLayerVisibility v{1, 1, 1, 1};
        LpEnvironmentLayerVisibility no_clouds{1, 1, 0, 1};
        LpEnvironmentLayerVisibility no_sky{0, 1, 1, 1};
        LpEnvironmentLayerVisibility no_both{0, 1, 0, 1};
        LpEnvironmentLayerVisibility no_rays{1, 1, 1, 0};
        check_int("layers clouds+stars all on -> 1",
                  lp_env_layer_clouds_stars_visible(&v), 1);
        check_int("layers clouds off -> 0",
                  lp_env_layer_clouds_stars_visible(&no_clouds), 0);
        check_int("layers sky off -> clouds 0",
                  lp_env_layer_clouds_stars_visible(&no_sky), 0);
        check_int("layers sky off + clouds off -> 0",
                  lp_env_layer_clouds_stars_visible(&no_both), 0);
        check_int("layers aurora sky on -> 1",
                  lp_env_layer_aurora_visible(&v), 1);
        check_int("layers aurora sky off -> 0",
                  lp_env_layer_aurora_visible(&no_sky), 0);
        check_int("layers aurora clouds off still 1",
                  lp_env_layer_aurora_visible(&no_clouds), 1);
        check_int("layers god-rays all on -> 1",
                  lp_env_layer_god_rays_visible(&v), 1);
        check_int("layers god-rays gate off -> 0",
                  lp_env_layer_god_rays_visible(&no_rays), 0);
        check_int("layers god-rays sky off -> 0",
                  lp_env_layer_god_rays_visible(&no_sky), 0);
        check_int("layers clouds NULL -> -1",
                  lp_env_layer_clouds_stars_visible(nullptr), -1);
        check_int("layers aurora NULL -> -1",
                  lp_env_layer_aurora_visible(nullptr), -1);
        check_int("layers god-rays NULL -> -1",
                  lp_env_layer_god_rays_visible(nullptr), -1);
    }

    /* ---- GLES telemetry (GlesWorldRenderer.kt) ---- */
    {
        LpRenderPipelineTelemetry t{};
        check_status("gles telemetry ES3 ok",
                     lp_render_pipeline_telemetry_gles(
                         1, 1, 1, 0.325f, 1, 1, 1, 1, 1, 0.4f, &t),
                     LP_OK);
        check_string("gles ES3 backend label",
                     t.backend_label, "OpenGL ES 3.0");
        check_int("gles ES3 postProcessing 1",
                  t.post_processing_enabled, 1);
        check_string("gles ES3 tone ACES", t.tone_mapping, "ACES");
        check_int("gles ES3 bloom 1", t.bloom_enabled, 1);
        check_float("gles ES3 bloom strength 0.325",
                    t.bloom_strength, 0.325f);
        check_int("gles ES3 bloom levels 2", t.bloom_levels, 2);
        check_float("gles ES3 highlight clamp 1.0",
                    t.bloom_highlight_clamp, 1.0f);
        check_int("gles ES3 viewFog 0", t.view_fog_enabled, 0);
        check_int("gles ES3 viewFogIbl 0", t.view_fog_ibl_color, 0);
        check_int("gles ES3 dynRes 0",
                  t.dynamic_resolution_enabled, 0);
        check_int("gles ES3 maxScale 100",
                  t.max_render_scale_percent, 100);
        check_int("gles ES3 aurora active 1",
                  t.aurora_sky_active, 1);
        check_int("gles ES3 god-rays active 1",
                  t.god_rays_active, 1);
        check_float("gles ES3 god-rays strength 0.4",
                    t.god_rays_strength, 0.4f);
        check_int("gles ES3 refraction 0",
                  t.refraction_pass_active, 0);
        /* ES2, glow off — the active flags do NOT depend on
         * glow; the strength fields do. */
        check_status("gles telemetry ES2 glow-off ok",
                     lp_render_pipeline_telemetry_gles(
                         0, 0, 1, 0.325f, 1, 1, 1, 1, 1, 0.4f, &t),
                     LP_OK);
        check_string("gles ES2 backend label",
                     t.backend_label, "OpenGL ES 2.0");
        check_int("gles ES2 postProcessing 0",
                  t.post_processing_enabled, 0);
        check_string("gles ES2 tone DIRECT",
                     t.tone_mapping, "DIRECT");
        check_int("gles ES2 bloom 0", t.bloom_enabled, 0);
        check_float("gles ES2 bloom strength 0",
                    t.bloom_strength, 0.0f);
        check_int("gles ES2 bloom levels 0", t.bloom_levels, 0);
        check_float("gles ES2 highlight clamp 1.0",
                    t.bloom_highlight_clamp, 1.0f);
        check_int("gles ES2 viewFog 0", t.view_fog_enabled, 0);
        check_int("gles ES2 viewFogIbl 0", t.view_fog_ibl_color, 0);
        check_int("gles ES2 dynRes 0",
                  t.dynamic_resolution_enabled, 0);
        check_int("gles ES2 maxScale 100",
                  t.max_render_scale_percent, 100);
        check_int("gles ES2 aurora active 1 (glow-independent)",
                  t.aurora_sky_active, 1);
        check_int("gles ES2 god-rays active 1 (glow-independent)",
                  t.god_rays_active, 1);
        check_float("gles ES2 god-rays strength 0.4",
                    t.god_rays_strength, 0.4f);
        check_int("gles ES2 refraction 0",
                  t.refraction_pass_active, 0);
        /* Gates: sky off kills both actives; rays gate off
         * kills the god-rays active flag AND the strength. */
        check_status("gles telemetry gates ok",
                     lp_render_pipeline_telemetry_gles(
                         1, 1, 0, 0.325f, 0, 1, 1, 0, 1, 0.4f, &t),
                     LP_OK);
        check_int("gles gates bloom 0 (filter off)",
                  t.bloom_enabled, 0);
        check_int("gles gates aurora 0 (sky off)",
                  t.aurora_sky_active, 0);
        check_int("gles gates god-rays 0 (sky + gate off)",
                  t.god_rays_active, 0);
        check_float("gles gates god-rays strength 0",
                    t.god_rays_strength, 0.0f);
        check_status("gles telemetry NULL out -> INVALID_ARGUMENT",
                     lp_render_pipeline_telemetry_gles(
                         1, 1, 1, 0.325f, 1, 1, 1, 1, 1, 0.4f,
                         nullptr),
                     LP_INVALID_ARGUMENT);
    }

    std::printf("materials_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
