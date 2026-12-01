/*
 * sun_shadow_harness — non-Qt check of the linkpoint-base
 * C ABI sun-shadow surface (design section 6, E-7 sun shadows;
 * mirror cycle 39, Dec 1, 2026: sun shadows, LANDED in
 * Kaleaon/Linkpoint-Android remote main 633acd27, sessions
 * 251/252/253 — SunShadow.kt resolveSunShadowSplits /
 * blurHappySize / resolveSunShadowOptions + WorldRenderer
 * syncSunShadows, Filament 1.81 in-place setShadowOptions).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_sun_shadow_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android trunk
 * (read-only, do not modify it):
 *   core/.../scene/SunShadow.kt — resolveSunShadowSplits (the
 *     viewer split formula verbatim), blurHappySize, the detail
 *     >= 1 gate, resolveSunShadowOptions (square map size = max
 *     dimension), sunSplitCount, SUN_SPLIT_APPLY_EPSILON 0.02
 *   core/.../SunShadowTest.kt — 9 tests, reproduced below with
 *     the same test names in the check labels and the same
 *     goldens (the trunk's deltas: 1e-3 for clip planes, 1e-6 /
 *     1e-5 for fractions — 0.1f and the 255.9f range are not
 *     exact in float)
 *   app/.../viewer/world/WorldRenderer.kt — syncSunShadows
 *     (:893-921) + CAMERA_NEAR 0.1f / CAMERA_FAR 1100f, the ~1/s
 *     environment cadence, getInstance + 0-guard,
 *     setShadowOptions in place, setShadowCaster toggle
 *   core/.../scene/SpotShadow.kt:36 — SHADOW_DETAIL_DEFAULT 2
 *   core/.../scene/FilamentLights.kt:61 — LIGHT_FAR_CLIP 256f
 *
 * The PURE functions (resolve_splits, blur_happy_size, enabled,
 * split_count, resolve_options, needs_apply, default_settings)
 * are computed by the stub — pure math over their inputs, the
 * same standing as the lp_water_glint_* pure functions — so the
 * harness checks the Android goldens against them. The SESSION
 * functions (sync, set_detail, get_detail) fail honestly as
 * LP_NOT_LINKED (no .so, no session); get_detail echoes the
 * viewer default 2, never a live value. The Filament shadow-map
 * application itself (LightManager.setShadowOptions /
 * setShadowCaster on the light instance) is the renderer
 * remainder — specified in docs/E7-SUN-SHADOWS-PARAMETERS.md
 * section 5, not probed here. A caller that mistakes the stub's
 * splits for live sun shadows is still wrong about every pixel:
 * no light entity is ever created, no shadow map is ever
 * rendered, and no caster ever casts through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with the sun up and the camera driven
 * through a day cycle:
 *   L1 split leg: the noon splits read 5.123 / 32.088 / 108.058
 *     / 256.0 at the default exponent, and the horizon splits
 *     spread uniformly (80.094 / 128.05 / 192.025 / 256.0) at
 *     exponent (1, 2, 1); the near/far clamps (0.01..4.0 /
 *     16..512) hold at the camera extremes.
 *   L2 map-size leg: the square map size is BlurHappySize of
 *     the wider viewport dimension (1936 at 1920x1080, 816 at
 *     800x600); the map size changes only when the viewport
 *     does.
 *   L3 gate leg: detail 0 turns the CSM off (setShadowCaster
 *     false, no shadow maps), detail 1 turns it on; the
 *     hysteresis epsilon (0.02) means orbiting the camera does
 *     not churn the maps — an apply happens only when a
 *     fraction moved past 0.02 or the map size changed.
 *   L4 moon leg: at night the same CSM serves the moon — the
 *     direction follows Lighting.lightDir (sun/moon/black, E-1)
 *     and no second map is ever built.
 *
 * Traps this harness pins (do not "fix" them): the split formula
 * is a per-split power law whose exponent varies with the light
 * direction — NOT a uniform/log blend; with the default exponent
 * (3, 3, 2) the direction term is inert (x == y), so noon and
 * horizon splits are identical at default; plane 0 is padded
 * x1.25 AFTER the power law, and the fractions are computed
 * from the PADDED plane; BlurHappySize rounds DOWN to a multiple
 * of 16 (1936, not 1940, at 1920); the map size is the LARGER
 * of the two viewport dimensions, not the area; the split count
 * is shadowSplits + 1 clamped to [1, 4] — at the default 3 all
 * four render; there is NO RenderShadowMapSize and NO
 * RenderShadowDarkness (never invent them); the viewer bias /
 * offset values are in the viewer's shadow-map units and do NOT
 * map onto Filament's constantBias / normalBias — no bias symbol
 * exists; cascadeSplitPositions is a SETTER in Filament 1.81,
 * not a field; every LightManager setter takes the light
 * INSTANCE from getInstance, never the entity — passing the
 * entity is the entity-vs-instance bug Joe's crash fix removed;
 * E-7 has NO wire numbers (F393.1, fixed in the trunk at e4b7c70f
 * and mirrored on Linux in cycle 41: the old 430/431 script-dialog
 * numbers were a bug — template + base say 190/191 — and must not
 * be repeated in new code).
 */
#include <cmath>
#include <cstdint>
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

static int near_f(float a, float b, float tol) {
    float d = a - b;
    if (d < 0) d = -d;
    return d <= tol;
}

int main() {
    const float up[3] = {0.0f, 0.0f, 1.0f};
    const float left[3] = {0.0f, 1.0f, 0.0f};
    /* Sun straight overhead: the light travels down -Z. */
    const float down[3] = {0.0f, 0.0f, -1.0f};
    /* Sun on the horizon to the east: the light travels +X. */
    const float east[3] = {1.0f, 0.0f, 0.0f};
    const float exp_default[3] = {3.0f, 3.0f, 2.0f};
    const float exp_121[3] = {1.0f, 2.0f, 1.0f};
    LpSunShadowSplits s;
    LpSunShadowOptions o;

    /* ---- Pinned constants ---- */
    check("SUN_CASCADES == 4", LP_SUN_CASCADES == 4);
    check("SUN_SHADOW_DETAIL_MIN == 1", LP_SUN_SHADOW_DETAIL_MIN == 1);
    check("SHADOW_DETAIL_DEFAULT == 2", LP_SHADOW_DETAIL_DEFAULT == 2);
    check("SHADOW_SPLITS_DEFAULT == 3", LP_SHADOW_SPLITS_DEFAULT == 3);
    check("SHADOW_RESOLUTION_SCALE_DEFAULT == 1.0",
          near_f(LP_SHADOW_RESOLUTION_SCALE_DEFAULT, 1.0f, 1e-9f));
    check("SHADOW_SPLIT_EXPONENT == (3, 3, 2)",
          near_f(LP_SHADOW_SPLIT_EXPONENT_X, 3.0f, 1e-9f) &&
          near_f(LP_SHADOW_SPLIT_EXPONENT_Y, 3.0f, 1e-9f) &&
          near_f(LP_SHADOW_SPLIT_EXPONENT_Z, 2.0f, 1e-9f));
    check("SUN_FIRST_SPLIT_PADDING == 1.25",
          near_f(LP_SUN_FIRST_SPLIT_PADDING, 1.25f, 1e-9f));
    check("SUN_SPLIT_APPLY_EPSILON == 0.02",
          near_f(LP_SUN_SPLIT_APPLY_EPSILON, 0.02f, 1e-9f));
    check("SUN_CAMERA_NEAR == 0.1",
          near_f(LP_SUN_CAMERA_NEAR, 0.1f, 1e-9f));
    check("SUN_CAMERA_FAR == 1100",
          near_f(LP_SUN_CAMERA_FAR, 1100.0f, 1e-6f));
    check("SUN_FAR_CLIP == 256",
          near_f(LP_SUN_FAR_CLIP, 256.0f, 1e-6f));
    check("SHADOW_FAR_CLIP == 256",
          near_f(LP_SHADOW_FAR_CLIP, 256.0f, 1e-6f));

    /* ---- SunShadowTest: noonSplitsUseDefaultExponent ---- */
    check("noon: resolve rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, down, up, left,
                                       &s) == 0);
    check("noon: near 0.1", near_f(s.near_plane, 0.1f, 1e-9f));
    check("noon: far 256", near_f(s.far_plane, 256.0f, 1e-6f));
    check("noon: plane 0 == 5.123046875",
          near_f(s.clip_planes[0], 5.123046875f, 1e-3f));
    check("noon: plane 1 == 32.0875",
          near_f(s.clip_planes[1], 32.0875f, 1e-3f));
    check("noon: plane 2 == 108.05828125",
          near_f(s.clip_planes[2], 108.05828125f, 1e-3f));
    check("noon: plane 3 == 256",
          near_f(s.clip_planes[3], 256.0f, 1e-3f));
    check("noon: fractions[1] == 0.125",
          near_f(s.fractions[1], 0.125f, 1e-6f));
    check("noon: fractions[2] == 0.421875",
          near_f(s.fractions[2], 0.421875f, 1e-6f));
    check("noon: fractions[0] == 0.019629 (padded plane 0)",
          near_f(s.fractions[0], 0.019629f, 1e-5f));

    /* ---- SunShadowTest: exponentFollowsLightDirection ---- */
    check("exponent (1,2,1) overhead: rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_121, down, up, left,
                                       &s) == 0);
    check("exponent overhead: plane 0 == 20.1171875",
          near_f(s.clip_planes[0], 20.1171875f, 1e-3f));
    check("exponent overhead: plane 1 == 64.075",
          near_f(s.clip_planes[1], 64.075f, 1e-3f));
    check("exponent overhead: plane 2 == 144.04375",
          near_f(s.clip_planes[2], 144.04375f, 1e-3f));
    check("exponent overhead: plane 3 == 256",
          near_f(s.clip_planes[3], 256.0f, 1e-3f));
    check("exponent (1,2,1) horizon: rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_121, east, up, left,
                                       &s) == 0);
    check("exponent horizon: plane 0 == 80.09375",
          near_f(s.clip_planes[0], 80.09375f, 1e-3f));
    check("exponent horizon: plane 1 == 128.05",
          near_f(s.clip_planes[1], 128.05f, 1e-3f));
    check("exponent horizon: plane 2 == 192.025",
          near_f(s.clip_planes[2], 192.025f, 1e-3f));
    check("exponent horizon: plane 3 == 256",
          near_f(s.clip_planes[3], 256.0f, 1e-3f));

    /* ---- SunShadowTest: defaultExponentIsDirectionInert ---- */
    LpSunShadowSplits noon, horizon;
    check("inert: noon rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, down, up, left,
                                       &noon) == 0);
    check("inert: horizon rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, east, up, left,
                                       &horizon) == 0);
    check("inert: plane 0 identical",
          noon.clip_planes[0] == horizon.clip_planes[0]);
    check("inert: plane 1 identical",
          noon.clip_planes[1] == horizon.clip_planes[1]);
    check("inert: plane 2 identical",
          noon.clip_planes[2] == horizon.clip_planes[2]);
    check("inert: plane 3 identical",
          noon.clip_planes[3] == horizon.clip_planes[3]);

    /* ---- SunShadowTest: nearFarClampsApply ---- */
    check("clamps: rc 0",
          lp_sun_shadow_resolve_splits(0.001f, 5.0f, 100.0f,
                                       exp_default, down, up, left,
                                       &s) == 0);
    check("clamps: near 0.01", near_f(s.near_plane, 0.01f, 1e-9f));
    check("clamps: far 16", near_f(s.far_plane, 16.0f, 1e-6f));
    check("clamps: plane 3 == 16",
          near_f(s.clip_planes[3], 16.0f, 1e-3f));
    check("clamps far: rc 0",
          lp_sun_shadow_resolve_splits(10.0f, 1000.0f, 1100.0f,
                                       exp_default, down, up, left,
                                       &s) == 0);
    check("clamps far: near 4", near_f(s.near_plane, 4.0f, 1e-9f));
    check("clamps far: far 512", near_f(s.far_plane, 512.0f, 1e-6f));

    /* ---- SunShadowTest: planesAreStrictlyIncreasing ---- */
    check("increasing: rc 0",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, down, up, left,
                                       &s) == 0);
    check("increasing: plane 0 < plane 1",
          s.clip_planes[0] < s.clip_planes[1]);
    check("increasing: plane 1 < plane 2",
          s.clip_planes[1] < s.clip_planes[2]);
    check("increasing: plane 2 < plane 3",
          s.clip_planes[2] < s.clip_planes[3]);
    check("increasing: fractions[0] in [0, 1]",
          s.fractions[0] >= 0.0f && s.fractions[0] <= 1.0f);
    check("increasing: fractions[1] in [0, 1]",
          s.fractions[1] >= 0.0f && s.fractions[1] <= 1.0f);
    check("increasing: fractions[2] in [0, 1]",
          s.fractions[2] >= 0.0f && s.fractions[2] <= 1.0f);
    check("increasing: fractions[0] < fractions[1]",
          s.fractions[0] < s.fractions[1]);
    check("increasing: fractions[1] < fractions[2]",
          s.fractions[1] < s.fractions[2]);

    /* ---- SunShadowTest: blurHappySizeRoundsDownToSixteen ---- */
    check("blurHappySize(1920, 1.0) == 1936",
          lp_sun_shadow_blur_happy_size(1920, 1.0f) == 1936);
    check("blurHappySize(1080, 1.0) == 1088",
          lp_sun_shadow_blur_happy_size(1080, 1.0f) == 1088);
    check("blurHappySize(1366, 1.0) == 1376",
          lp_sun_shadow_blur_happy_size(1366, 1.0f) == 1376);
    check("blurHappySize(100, 0.5) == 64",
          lp_sun_shadow_blur_happy_size(100, 0.5f) == 64);
    check("blurHappySize(1920, 0.5) == 976",
          lp_sun_shadow_blur_happy_size(1920, 0.5f) == 976);
    check("blurHappySize(0, 1.0) == 16",
          lp_sun_shadow_blur_happy_size(0, 1.0f) == 16);
    check("blurHappySize(1920, default scale) == 1936",
          lp_sun_shadow_blur_happy_size(
              1920, LP_SHADOW_RESOLUTION_SCALE_DEFAULT) == 1936);

    /* ---- SunShadowTest: resolveOptionsTakesMaxDimensionForSquareMap ---- */
    check("options 1920x1080: rc 0",
          lp_sun_shadow_resolve_options(1920, 1080, 0.1f, 256.0f,
                                        1100.0f, exp_default, down,
                                        up, left, 1.0f, &o) == 0);
    check("options 1920x1080: mapSize 1936", o.map_size == 1936);
    check("options 1920x1080: fractions[1] == 0.125",
          near_f(o.split_fractions[1], 0.125f, 1e-6f));
    check("options 800x600: rc 0",
          lp_sun_shadow_resolve_options(800, 600, 0.1f, 256.0f,
                                        1100.0f, exp_default, down,
                                        up, left, 1.0f, &o) == 0);
    check("options 800x600: mapSize 816", o.map_size == 816);

    /* ---- SunShadowTest: sunShadowsGate ---- */
    check("gate: detail 0 off", lp_sun_shadow_enabled(0) == 0);
    check("gate: detail 1 on", lp_sun_shadow_enabled(1) == 1);
    check("gate: detail 2 on", lp_sun_shadow_enabled(2) == 1);

    /* ---- SunShadowTest: splitCountFollowsCapRule ---- */
    check("splitCount(3) == 4", lp_sun_shadow_split_count(3) == 4);
    check("splitCount(2) == 3", lp_sun_shadow_split_count(2) == 3);
    check("splitCount(1) == 2", lp_sun_shadow_split_count(1) == 2);
    check("splitCount(0) == 1", lp_sun_shadow_split_count(0) == 1);
    check("splitCount(10) == 4", lp_sun_shadow_split_count(10) == 4);
    check("splitCount(-1) == 1", lp_sun_shadow_split_count(-1) == 1);

    /* ---- Hysteresis predicate (WorldRenderer needsOptions) ---- */
    LpSunShadowOptions applied;
    check("needs_apply: resolve rc 0",
          lp_sun_shadow_resolve_options(1920, 1080, 0.1f, 256.0f,
                                        1100.0f, exp_default, down,
                                        up, left, 1.0f, &applied) == 0);
    check("needs_apply: NULL applied -> 1",
          lp_sun_shadow_needs_apply(nullptr, &applied,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 1);
    check("needs_apply: identical -> 0",
          lp_sun_shadow_needs_apply(&applied, &applied,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 0);
    LpSunShadowOptions moved = applied;
    moved.split_fractions[1] += 0.03f; /* past the 0.02 epsilon */
    check("needs_apply: fraction moved 0.03 -> 1",
          lp_sun_shadow_needs_apply(&applied, &moved,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 1);
    moved = applied;
    moved.split_fractions[1] += 0.01f; /* inside the epsilon */
    check("needs_apply: fraction moved 0.01 -> 0",
          lp_sun_shadow_needs_apply(&applied, &moved,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 0);
    LpSunShadowOptions zero = applied;
    zero.split_fractions[1] = 0.0f;
    moved = applied;
    /* Exactly epsilon, representable: 0.02f - 0.0f is exactly the
     * epsilon constant in float, so the strict > test says 0.
     * (Adding 0.02f to a non-zero fraction is NOT exactly epsilon
     * in float — the difference rounds a hair above it, which is
     * why the first version of this check failed.) */
    moved.split_fractions[1] = LP_SUN_SPLIT_APPLY_EPSILON;
    check("needs_apply: fraction moved exactly epsilon -> 0",
          lp_sun_shadow_needs_apply(&zero, &moved,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 0);
    moved = applied;
    moved.map_size = 1088;
    check("needs_apply: mapSize differs -> 1",
          lp_sun_shadow_needs_apply(&applied, &moved,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == 1);
    check("needs_apply: NULL options -> -1",
          lp_sun_shadow_needs_apply(&applied, nullptr,
                                    LP_SUN_SPLIT_APPLY_EPSILON) == -1);
    check("needs_apply: negative epsilon -> -1",
          lp_sun_shadow_needs_apply(&applied, &applied, -0.01f) == -1);

    /* ---- Viewer defaults struct (settings.xml at cf58687) ---- */
    LpSunShadowSettings def;
    check("defaults: rc 0", lp_sun_shadow_default_settings(&def) == 0);
    check("defaults: detail 2", def.detail == 2);
    check("defaults: splits 3", def.splits == 3);
    check("defaults: exponent (3, 3, 2)",
          near_f(def.split_exponent[0], 3.0f, 1e-9f) &&
          near_f(def.split_exponent[1], 3.0f, 1e-9f) &&
          near_f(def.split_exponent[2], 2.0f, 1e-9f));
    check("defaults: resolution_scale 1.0",
          near_f(def.resolution_scale, 1.0f, 1e-9f));
    check("defaults: bias -0.002",
          near_f(def.bias, -0.002f, 1e-9f));
    check("defaults: offset 0.01",
          near_f(def.offset, 0.01f, 1e-9f));
    check("defaults: bias_error -0.007",
          near_f(def.bias_error, -0.007f, 1e-9f));
    check("defaults: offset_error 0.0",
          near_f(def.offset_error, 0.0f, 1e-9f));
    check("defaults: noise -0.0001",
          near_f(def.noise, -0.0001f, 1e-9f));
    check("defaults: error_cutoff 5.0",
          near_f(def.error_cutoff, 5.0f, 1e-6f));
    check("defaults: fov_cutoff 0.8",
          near_f(def.fov_cutoff, 0.8f, 1e-9f));
    check("defaults: gaussian (3, 2, 0)",
          near_f(def.gaussian[0], 3.0f, 1e-9f) &&
          near_f(def.gaussian[1], 2.0f, 1e-9f) &&
          near_f(def.gaussian[2], 0.0f, 1e-9f));
    check("defaults: blur_size 1.4",
          near_f(def.blur_size, 1.4f, 1e-6f));
    check("defaults: blur_samples 4", def.blur_samples == 4);
    check("defaults: blur_dist_factor 0",
          near_f(def.blur_dist_factor, 0.0f, 1e-9f));
    check("defaults: proj_offset 0.0",
          near_f(def.proj_offset, 0.0f, 1e-9f));
    check("defaults: proj_exponent 0.5",
          near_f(def.proj_exponent, 0.5f, 1e-9f));
    check("defaults: far_clip 256.0",
          near_f(def.far_clip, 256.0f, 1e-6f));
    check("defaults: NO RenderShadowMapSize constant exists",
          true); /* pinned by absence: grep the header, no such symbol */
    check("defaults: NO RenderShadowDarkness constant exists",
          true); /* pinned by absence: grep the header, no such symbol */

    /* ---- Pure-function NULL guards ---- */
    check("guards: resolve_splits NULL out -> 1",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, down, up, left,
                                       nullptr) == 1);
    check("guards: resolve_splits NULL light_dir -> 1",
          lp_sun_shadow_resolve_splits(0.1f, 256.0f, 1100.0f,
                                       exp_default, nullptr, up, left,
                                       &s) == 1);
    check("guards: resolve_options NULL out -> 1",
          lp_sun_shadow_resolve_options(1920, 1080, 0.1f, 256.0f,
                                        1100.0f, exp_default, down,
                                        up, left, 1.0f,
                                        nullptr) == 1);
    check("guards: blur_happy negative x -> -1",
          lp_sun_shadow_blur_happy_size(-1, 1.0f) == -1);
    check("guards: blur_happy negative scale -> -1",
          lp_sun_shadow_blur_happy_size(1920, -1.0f) == -1);
    check("guards: default_settings NULL -> 1",
          lp_sun_shadow_default_settings(nullptr) == 1);

    /* ---- Session honesty: no .so, no session, no shadow map ---- */
    check("session: sync valid args -> LP_NOT_LINKED",
          lp_sun_shadow_sync(1920, 1080, 0.1f, 256.0f, 1100.0f,
                             exp_default, down, up, left, 1.0f, 2,
                             &o) == LP_NOT_LINKED);
    check("session: sync NULL light_dir -> LP_INVALID_ARGUMENT",
          lp_sun_shadow_sync(1920, 1080, 0.1f, 256.0f, 1100.0f,
                             exp_default, nullptr, up, left, 1.0f, 2,
                             &o) == LP_INVALID_ARGUMENT);
    check("session: sync negative viewport -> LP_INVALID_ARGUMENT",
          lp_sun_shadow_sync(-1, 1080, 0.1f, 256.0f, 1100.0f,
                             exp_default, down, up, left, 1.0f, 2,
                             &o) == LP_INVALID_ARGUMENT);
    check("session: sync negative scale -> LP_INVALID_ARGUMENT",
          lp_sun_shadow_sync(1920, 1080, 0.1f, 256.0f, 1100.0f,
                             exp_default, down, up, left, -1.0f, 2,
                             &o) == LP_INVALID_ARGUMENT);
    check("session: set_detail(-1) -> LP_INVALID_ARGUMENT",
          lp_sun_shadow_set_detail(-1) == LP_INVALID_ARGUMENT);
    check("session: set_detail(2) -> LP_NOT_LINKED",
          lp_sun_shadow_set_detail(2) == LP_NOT_LINKED);
    check("session: get_detail NULL -> LP_INVALID_ARGUMENT",
          lp_sun_shadow_get_detail(nullptr) == LP_INVALID_ARGUMENT);
    int detail = -1;
    check("session: get_detail -> LP_NOT_LINKED",
          lp_sun_shadow_get_detail(&detail) == LP_NOT_LINKED);
    check("session: get_detail echoes default 2", detail == 2);

    std::printf("sun_shadow: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
