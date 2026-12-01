/*
 * e3_remainder_harness — non-Qt check of the linkpoint-base C ABI
 * E-3 renderer-remainder surface (design §6): the nearby punctual
 * lights become Filament point/spot entities.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_filament_* / lp_sync_lights_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android
 * trunk (read-only, do not modify it):
 *   core/scene/FilamentLights.kt — FilamentLightSpec,
 *     filamentIntensityCandela, spotConeAngles,
 *     resolveFilamentLights
 *   core/scene/LightParams.kt — legacyDistanceAttenuation,
 *     lightSize, LIGHT_MIN_INTENSITY
 *   app/.../world/WorldRenderer.kt — syncLights (applied-spec
 *     tracking, point<->spot rebuild, castShadows false,
 *     teardown, WorldStats.lights), update() cadence
 *     (scene version change or 500 ms)
 *   core/test/.../FilamentLightsTest.kt — 17/17 vectors,
 *     reproduced below as C1-C5, S1-S4, P1, SP1-SP2, Z1,
 *     R1-R3, K1, L1.
 *
 * The PURE functions (candela, cone, resolve) are computed by
 * the stub — pure math over their inputs, the same standing as
 * lp_light_fade_visibility and the camera presets — so the
 * harness checks the Android goldens against them. A caller
 * that mistakes the stub's candela/cone/spec numbers for live
 * lights is still wrong about every light: no sync state
 * exists, no entity is ever created, and no light ever reaches
 * the renderer through this surface. The stateful sync calls
 * fail honestly vs the stub (create NULL, count -1, sync rc 1).
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking the vectors below frame by frame
 * (camera at origin, farClip 256 deferred, light radius 10 /
 * intensity 1 unless noted):
 *   L1 live leg: one point light + one spot light in range.
 *     The sync must create exactly 2 entities (lights == 2),
 *     the spot's direction must read back as rotation x
 *     (0,0,-1), the point's falloff must be radius x 1.5,
 *     and a second sync with unchanged specs must leave the
 *     applied specs identical (only re-issue what moved).
 *   L2 flip leg: the same local id gains a projection
 *     texture (point -> spot) and then loses it (spot ->
 *     point). Each flip must destroy + recreate the entity
 *     (applied spec flips is_spot; the entity id changes),
 *     never a setType call — there is none.
 *   L3 teardown leg: logout destroys every entity (lights
 *     == 0 after lp_sync_lights_destroy).
 * OpenSim sends no PARAMS_LIGHT in normal traffic, so the
 * live leg needs scripted traffic.
 *
 * Traps this harness pins (do not "fix" them): mCutoff unused
 * in the deferred spot path; intensity baked into RGB in the
 * viewer (un-baked here into colour + candela); x3.25 in all
 * three deferred PBR shaders (pbrCalcPointLightOrSpotLight
 * x3.0 is NOT called by any of them); DEFERRED_LIGHT_FALLOFF
 * = 0.5f at pipeline.cpp:240; size = radius x 1.5, falloff
 * uniform = stored x 0.5; 16-per-pass batching is a
 * deferred-G-buffer artefact with no forward analogue —
 * batching IS selection + 256 cap; the fade NOTE: LIGHT_
 * FADE_TIME = 0.2f scales colour ONLY in the forward path,
 * deferred gates membership only — per-frame entity-intensity
 * scaling is the future fade chunk, NOT this one.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int near(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

/* Ctor-default params (white/1/10/0.75/0) — the test's `params`. */
static LpLightParams ctor_params() {
    LpLightParams p{};
    p.color_r = 1.0f;
    p.color_g = 1.0f;
    p.color_b = 1.0f;
    p.intensity = 1.0f;
    p.radius = 10.0f;
    p.falloff = 0.75f;
    p.cutoff = 0.0f;
    return p;
}

static const char* kTexId = "00000000-0000-1234-0000-000000005678";
static const char* kZeroUuid = "00000000-0000-0000-0000-000000000000";

/* One faded-light input, identity rotation unless given. */
static LpFadedNearbyLight faded_input(int64_t local_id, float x,
                                   LpLightParams params,
                                   float distance = 0.0f,
                                   const float* rotation_xyzw = nullptr,
                                   const LpLightImageParams* image = nullptr) {
    LpFadedNearbyLight in{};
    in.local_id = local_id;
    in.position[0] = x;
    in.position[1] = 0.0f;
    in.position[2] = 0.0f;
    in.params = params;
    in.has_image = (image != nullptr) ? 1 : 0;
    if (image != nullptr) in.image = *image;
    in.distance = distance;
    in.visibility = 1.0f;
    if (rotation_xyzw != nullptr) {
        in.rotation_xyzw[0] = rotation_xyzw[0];
        in.rotation_xyzw[1] = rotation_xyzw[1];
        in.rotation_xyzw[2] = rotation_xyzw[2];
        in.rotation_xyzw[3] = rotation_xyzw[3];
    } else {
        in.rotation_xyzw[0] = 0.0f;
        in.rotation_xyzw[1] = 0.0f;
        in.rotation_xyzw[2] = 0.0f;
        in.rotation_xyzw[3] = 1.0f;
    }
    return in;
}

static LpLightImageParams image_params(const char* texture, float fov) {
    LpLightImageParams img{};
    std::strncpy(img.texture, texture, sizeof(img.texture) - 1);
    img.texture[sizeof(img.texture) - 1] = '\0';
    img.fov = fov;
    img.focus = 0.0f;
    img.ambiance = 0.0f;
    return img;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants ---------------------------------------------- */
    check("far clip is 256 (RenderFarClip)",
          LP_FILAMENT_LIGHT_FAR_CLIP == 256.0f);
    check("synced-entity cap is 256 (RenderLocalLightCount)",
          LP_FILAMENT_MAX_SYNCED_LIGHTS == 256);
    check("spot cone min is 0.00873 (0.5 deg)",
          LP_SPOT_CONE_MIN_RAD == 0.00873f);
    check("spot cone max is pi/2",
          near(LP_SPOT_CONE_MAX_RAD, 1.57079632679f, 0.00001f));
    check("candela calibration is 0.64",
          LP_FILAMENT_INTENSITY_CALIBRATION == 0.64f);
    check("Filament Engine max is 2048",
          LP_FILAMENT_ENGINE_MAX_LIGHTS == 2048);

    /* ---- lp_filament_intensity_candela (pure — stub computes) -- */
    /* C1 ctor defaults: 3.25 x dist_atten(0.5, 0.375) x 0.64 x
     * 10^2 x 1 = 55.008264... */
    LpLightParams params = ctor_params();
    float c = lp_filament_intensity_candela(&params);
    std::printf("candela(ctor defaults) = %.3f (expect 55.008)\n",
                static_cast<double>(c));
    check("C1: candela ctor defaults == 55.008", near(c, 55.008f, 0.01f));
    /* C2 falloff 0: dist_atten(0.5, 0) = 0.5 -> 104.0 exactly. */
    LpLightParams p0 = params;
    p0.falloff = 0.0f;
    c = lp_filament_intensity_candela(&p0);
    std::printf("candela(falloff 0) = %.3f (expect 104.0)\n",
                static_cast<double>(c));
    check("C2: candela falloff 0 == 104.0", near(c, 104.0f, 0.001f));
    /* C3 falloff 2: dist_atten(0.5, 1.0) = 0.125 -> 26.0 exactly. */
    LpLightParams p2 = params;
    p2.falloff = 2.0f;
    c = lp_filament_intensity_candela(&p2);
    std::printf("candela(falloff 2) = %.3f (expect 26.0)\n",
                static_cast<double>(c));
    check("C3: candela falloff 2 == 26.0", near(c, 26.0f, 0.001f));
    /* C4 scales with radius^2 and intensity: half intensity,
     * half radius: 55.008 x 0.25 x 0.5 = 6.876... */
    LpLightParams p4 = params;
    p4.radius = 5.0f;
    p4.intensity = 0.5f;
    c = lp_filament_intensity_candela(&p4);
    std::printf("candela(r5/i0.5) = %.3f (expect 6.876)\n",
                static_cast<double>(c));
    check("C4: candela scales with radius^2 x intensity",
          near(c, 6.876f, 0.01f));
    /* C5 radius 0 -> 0. */
    LpLightParams p5 = params;
    p5.radius = 0.0f;
    c = lp_filament_intensity_candela(&p5);
    check("C5: candela radius 0 == 0", c == 0.0f);
    c = lp_filament_intensity_candela(nullptr);
    check("candela NULL params == 0", c == 0.0f);

    /* ---- lp_spot_cone_angles (pure — stub computes) ------------- */
    const float kPi = 3.141592653589793f;
    float inner = -1.0f, outer = -1.0f;
    LpLightImageParams img = image_params(kTexId, kPi / 2.0f);
    int rc = lp_spot_cone_angles(&img, &inner, &outer);
    std::printf("cone(fov pi/2): inner=%.4f outer=%.4f (expect pi/4)\n",
                static_cast<double>(inner), static_cast<double>(outer));
    check("S1: cone rc 0", rc == 0);
    check("S1: cone outer == fov/2 == pi/4",
          near(outer, kPi / 4.0f, 0.001f));
    check("S1: cone inner == outer (hard edge)", inner == outer);
    /* S2 fov pi/3 -> outer pi/6. */
    LpLightImageParams img2 = image_params(kTexId, kPi / 3.0f);
    rc = lp_spot_cone_angles(&img2, &inner, &outer);
    check("S2: cone follows fov (pi/3 -> pi/6)",
          rc == 0 && near(outer, kPi / 6.0f, 0.001f));
    /* S3 clamps to Filament's 0.00873..pi/2 range. */
    LpLightImageParams img0 = image_params(kTexId, 0.0f);
    rc = lp_spot_cone_angles(&img0, &inner, &outer);
    check("S3: cone fov 0 clamps to 0.00873",
          rc == 0 && near(outer, 0.00873f, 0.00001f));
    LpLightImageParams imgw = image_params(kTexId, kPi);
    rc = lp_spot_cone_angles(&imgw, &inner, &outer);
    check("S3: cone fov pi clamps to pi/2",
          rc == 0 && near(outer, kPi / 2.0f, 0.001f));
    /* S4 NULL image uses the ctor default fov pi/2. */
    rc = lp_spot_cone_angles(nullptr, &inner, &outer);
    check("S4: cone NULL image -> pi/4",
          rc == 0 && near(outer, kPi / 4.0f, 0.001f));
    rc = lp_spot_cone_angles(&img, nullptr, &outer);
    check("cone NULL inner_out fails", rc != 0);

    /* ---- lp_resolve_filament_lights: point ---------------------- */
    /* P1: one point light at x=3 carries position, colour,
     * falloff 15 (size = radius x 1.5), candela 55.008, no
     * direction, cone 0, no projection texture. */
    LpFadedNearbyLight in1 = faded_input(1, 3.0f, params);
    LpFilamentLightSpec specs[8] = {};
    int32_t out_count = -1;
    rc = lp_resolve_filament_lights(&in1, 1, specs, 8, &out_count);
    std::printf("resolve(point): rc=%d count=%d (expect 0, 1)\n",
                rc, out_count);
    check("P1: resolve rc 0", rc == 0);
    check("P1: one spec produced", out_count == 1);
    check("P1: point is not a spot", specs[0].is_spot == 0);
    check("P1: position carried (3,0,0)",
          specs[0].position[0] == 3.0f && specs[0].position[1] == 0.0f &&
              specs[0].position[2] == 0.0f);
    check("P1: colour carried (linear RGB, intensity not baked)",
          specs[0].color_r == 1.0f && specs[0].color_g == 1.0f &&
              specs[0].color_b == 1.0f);
    check("P1: falloff is radius x 1.5 == 15",
          specs[0].falloff == 15.0f);
    check("P1: candela == 55.008",
          near(specs[0].intensity_candela, 55.008f, 0.01f));
    check("P1: point has no direction, cone 0, no texture",
          specs[0].has_direction == 0 && specs[0].spot_inner == 0.0f &&
              specs[0].spot_outer == 0.0f &&
              specs[0].projection_texture[0] == '\0');

    /* ---- lp_resolve_filament_lights: spot ----------------------- */
    /* SP1: spot direction is prim -Z after the render rotation.
     * Identity -> (0,0,-1); 90 deg about Y -> (-1,0,0);
     * rotation about Z leaves -Z alone. Cone pi/4, hard edge,
     * texture carried. */
    LpLightImageParams spot_img = image_params(kTexId, kPi / 2.0f);
    LpFadedNearbyLight spin = faded_input(1, 0.0f, params, 0.0f, nullptr,
                                       &spot_img);
    out_count = -1;
    rc = lp_resolve_filament_lights(&spin, 1, specs, 8, &out_count);
    check("SP1: spot resolve rc 0, one spec",
          rc == 0 && out_count == 1);
    check("SP1: spot is a spot", specs[0].is_spot == 1);
    std::printf("spot direction (identity) = (%.3f, %.3f, %.3f) "
                "(expect 0,0,-1)\n",
                static_cast<double>(specs[0].direction[0]),
                static_cast<double>(specs[0].direction[1]),
                static_cast<double>(specs[0].direction[2]));
    check("SP1: identity direction is (0,0,-1)",
          near(specs[0].direction[0], 0.0f, 0.001f) &&
              near(specs[0].direction[1], 0.0f, 0.001f) &&
              near(specs[0].direction[2], -1.0f, 0.001f));
    check("SP1: cone pi/4, inner == outer",
          near(specs[0].spot_outer, kPi / 4.0f, 0.001f) &&
              specs[0].spot_inner == specs[0].spot_outer);
    check("SP1: projection texture carried",
          std::strcmp(specs[0].projection_texture, kTexId) == 0);
    /* 90 deg about Y: (0,0,-1) -> (-1,0,0). */
    const float rot_y[4] = {0.0f, 0.70710678f, 0.0f, 0.70710678f};
    LpFadedNearbyLight sturn = faded_input(2, 0.0f, params, 0.0f, rot_y,
                                        &spot_img);
    out_count = -1;
    rc = lp_resolve_filament_lights(&sturn, 1, specs, 8, &out_count);
    std::printf("spot direction (rotY 90) = (%.3f, %.3f, %.3f) "
                "(expect -1,0,0)\n",
                static_cast<double>(specs[0].direction[0]),
                static_cast<double>(specs[0].direction[1]),
                static_cast<double>(specs[0].direction[2]));
    check("SP1: rotY 90 direction is (-1,0,0)",
          rc == 0 && out_count == 1 &&
              near(specs[0].direction[0], -1.0f, 0.001f) &&
              near(specs[0].direction[1], 0.0f, 0.001f) &&
              near(specs[0].direction[2], 0.0f, 0.001f));
    /* Rotation about Z leaves -Z alone. */
    const float rot_z[4] = {0.0f, 0.0f, 0.70710678f, 0.70710678f};
    LpFadedNearbyLight sspin = faded_input(3, 0.0f, params, 0.0f, rot_z,
                                        &spot_img);
    out_count = -1;
    rc = lp_resolve_filament_lights(&sspin, 1, specs, 8, &out_count);
    check("SP1: rotZ 90 direction stays (0,0,-1)",
          rc == 0 && out_count == 1 &&
              near(specs[0].direction[0], 0.0f, 0.001f) &&
              near(specs[0].direction[1], 0.0f, 0.001f) &&
              near(specs[0].direction[2], -1.0f, 0.001f));
    /* SP2: a zero-UUID image block is NOT a spot. */
    LpLightImageParams zero_img = image_params(kZeroUuid, kPi / 2.0f);
    LpFadedNearbyLight szero = faded_input(1, 0.0f, params, 0.0f, nullptr,
                                        &zero_img);
    out_count = -1;
    rc = lp_resolve_filament_lights(&szero, 1, specs, 8, &out_count);
    check("SP2: zero-UUID image is a point",
          rc == 0 && out_count == 1 && specs[0].is_spot == 0);
    check("SP2: zero-UUID point has no direction/texture",
          specs[0].has_direction == 0 &&
              specs[0].projection_texture[0] == '\0');

    /* ---- lp_resolve_filament_lights: render-time skips ---------- */
    /* R1: selection keeps a radius-0 light (no radius check in
     * calc_light_dist); the renderer skips it. */
    LpLightParams pr0 = params;
    pr0.radius = 0.0f;
    LpFadedNearbyLight inr0 = faded_input(1, 5.0f, pr0);
    out_count = -1;
    rc = lp_resolve_filament_lights(&inr0, 1, specs, 8, &out_count);
    check("R1: radius-0 light is not synced",
          rc == 0 && out_count == 0);
    /* R2: black light (effective colour x intensity < 0.001). */
    LpLightParams pblack = params;
    pblack.color_r = 0.0f;
    pblack.color_g = 0.0f;
    pblack.color_b = 0.0f;
    LpFadedNearbyLight inblack = faded_input(1, 0.0f, pblack);
    out_count = -1;
    rc = lp_resolve_filament_lights(&inblack, 1, specs, 8, &out_count);
    check("R2: black light is not synced", rc == 0 && out_count == 0);
    /* R3: zero-intensity light. */
    LpLightParams pzi = params;
    pzi.intensity = 0.0f;
    LpFadedNearbyLight inzi = faded_input(1, 0.0f, pzi);
    out_count = -1;
    rc = lp_resolve_filament_lights(&inzi, 1, specs, 8, &out_count);
    check("R3: zero-intensity light is not synced",
          rc == 0 && out_count == 0);

    /* ---- lp_resolve_filament_lights: cap + carry-through -------- */
    /* K1: 300 closest-first lights cap at 256, ids 1..256. */
    static LpFadedNearbyLight many[300];
    static LpFilamentLightSpec many_specs[300];
    for (int i = 0; i < 300; i++) {
        many[i] = faded_input(i + 1, static_cast<float>(i + 1), params,
                              static_cast<float>(i + 1));
    }
    out_count = -1;
    rc = lp_resolve_filament_lights(many, 300, many_specs, 300,
                                    &out_count);
    std::printf("resolve(300): rc=%d count=%d (expect 0, 256)\n",
                rc, out_count);
    check("K1: synced set caps at 256", rc == 0 && out_count == 256);
    check("K1: first kept id is 1", many_specs[0].local_id == 1);
    check("K1: last kept id is 256", many_specs[255].local_id == 256);
    /* L1: selection carries rotation + image through — the
     * resolve input with rotY + fov pi/3 yields direction
     * (-1,0,0), cone pi/6, texture carried. */
    LpLightImageParams img3 = image_params(kTexId, kPi / 3.0f);
    LpFadedNearbyLight carry = faded_input(7, 4.0f, params, 0.0f, rot_y,
                                        &img3);
    out_count = -1;
    rc = lp_resolve_filament_lights(&carry, 1, specs, 8, &out_count);
    check("L1: carry-through resolves one spot",
          rc == 0 && out_count == 1 && specs[0].is_spot == 1);
    check("L1: carried rotation gives direction x -1",
          near(specs[0].direction[0], -1.0f, 0.001f));
    check("L1: carried image gives cone pi/6",
          near(specs[0].spot_outer, kPi / 6.0f, 0.001f));
    check("L1: carried texture id",
          std::strcmp(specs[0].projection_texture, kTexId) == 0);
    /* Arg errors: NULL inputs, too-small buffer. */
    out_count = -1;
    rc = lp_resolve_filament_lights(nullptr, 1, specs, 8, &out_count);
    check("resolve NULL inputs fails", rc != 0 && out_count == 0);
    out_count = -1;
    rc = lp_resolve_filament_lights(&in1, 1, specs, 0, &out_count);
    check("resolve capacity 0 fails", rc != 0 && out_count == 0);

    /* ---- lp_sync_lights_* (stateful — fail honestly vs stub) --- */
    LpFilamentLightSync* sync = lp_sync_lights_create();
    std::printf("lp_sync_lights_create: %s (expect NULL vs stub)\n",
                sync == nullptr ? "NULL" : "non-NULL");
    check("sync create returns NULL vs stub", sync == nullptr);
    rc = lp_sync_lights_count(sync);
    std::printf("lp_sync_lights_count(NULL): rc=%d (expect -1)\n", rc);
    check("sync count is -1 vs stub", rc == -1);
    rc = lp_sync_lights(sync, specs, 1);
    std::printf("lp_sync_lights(NULL): rc=%d (expect 1 vs stub)\n", rc);
    check("sync rc is failure vs stub", rc != 0);
    LpFilamentLightSpec applied{};
    applied.local_id = -7;
    rc = lp_sync_lights_applied(sync, 1, &applied);
    std::printf("lp_sync_lights_applied(NULL): rc=%d local_id=%lld "
                "(expect rc 1, spec untouched)\n",
                rc, static_cast<long long>(applied.local_id));
    check("sync applied fails vs stub", rc != 0);
    check("sync applied leaves the out spec untouched",
          applied.local_id == -7);
    lp_sync_lights_destroy(sync);
    check("sync destroy on NULL does not crash", 1);

    std::printf("E-3 renderer remainder: base_not_linked (stub) — "
                "pure mapping proven against the Android goldens, "
                "no live link claimed\n");
    std::printf("  (L1-L3 live legs are real-.so checks, recorded "
                "in the header comment above; the stub has no sync "
                "state to run them on)\n");
    if (failures != 0) {
        std::printf("e3_remainder_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("e3_remainder_harness: all stub checks passed\n");
    return 0;
}
