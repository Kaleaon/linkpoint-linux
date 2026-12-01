/*
 * e3_light_harness — non-Qt check of the linkpoint-base C ABI
 * punctual (local) light surface (E-3, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_light_* / lp_nearby_lights_select declaration in
 * include/linkpoint_base.h (light decode, light-image decode,
 * is-light / is-spotlight, nearby selection) against the labelled
 * stub and reports what each returns. Against the stub every call
 * must report base_not_linked — that is the expected result and
 * proves the header, the request shapes and the link all work.
 * The stub fills the viewer's LLLightParams constructor defaults
 * (white, intensity 1, radius 10, falloff 0.75, cutoff 0) and the
 * LLLightImageParams constructor defaults (zero UUID, fov pi/2)
 * alongside the failure code; the harness checks those fills
 * match the constructor defaults while insisting the return code
 * is failure, so no caller mistakes the stub for the core.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking: wire scalars ARE clamped on receipt
 * (radius 0..20, falloff 0..2, cutoff 0..180 — a radius-25
 * payload must come back 20); a <16-byte light payload and a
 * <28-byte image payload are dropped, never fatal; the
 * intensity < 0.001 gate excludes, selected lights win at
 * distance 0, moving lights get the radius*0.25 surface-distance
 * bonus; the 6-cap applies in non-deferred mode ONLY (deferred
 * selection is uncapped); a radius-0 light is NOT excluded.
 * OpenSim sends no PARAMS_LIGHT in normal traffic, so the live
 * leg needs scripted traffic — the base's own LightParamsTest /
 * NearbyLightsTest already prove the core side of these rules.
 *
 * Traps this harness pins (do not "fix" them): the 6-cap is
 * non-deferred-only; radius <= 0 does NOT exclude a light;
 * mCutoff has no renderer caller. Fade hysteresis is NOT probed
 * (needs frame state — next chunk).
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Write one little-endian F32 into a byte buffer (wire order). */
static void put_f32le(uint8_t* out, size_t p, float v) {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    out[p] = static_cast<uint8_t>(bits & 0xFF);
    out[p + 1] = static_cast<uint8_t>((bits >> 8) & 0xFF);
    out[p + 2] = static_cast<uint8_t>((bits >> 16) & 0xFF);
    out[p + 3] = static_cast<uint8_t>((bits >> 24) & 0xFF);
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- lp_light_decode_params -------------------------------- */
    /* 16-byte PARAMS_LIGHT payload: colour (255, 128, 0, 255)
     * = white-red at intensity 1, then radius 25.0 (ABOVE the
     * 20.0 max — the real decode clamps it to 20 on receipt),
     * cutoff 45.0, falloff 0.75. Against the stub the call fails
     * and fills the constructor defaults; the clamp itself is a
     * real-.so check, recorded here so the shape is pinned. */
    uint8_t light_wire[16] = {};
    light_wire[0] = 255;
    light_wire[1] = 128;
    light_wire[2] = 0;
    light_wire[3] = 255;
    put_f32le(light_wire, 4, 25.0f);  /* radius — clamps to 20 */
    put_f32le(light_wire, 8, 45.0f);  /* cutoff */
    put_f32le(light_wire, 12, 0.75f); /* falloff */

    LpLightParams lp{};
    int rc = lp_light_decode_params(light_wire, sizeof(light_wire), &lp);
    std::printf("lp_light_decode_params: rc=%d (expect 1 vs stub)\n", rc);
    std::printf("  colour=(%.2f, %.2f, %.2f) intensity=%.2f "
                "radius=%.2f falloff=%.2f cutoff=%.2f\n",
                lp.color_r, lp.color_g, lp.color_b, lp.intensity,
                lp.radius, lp.falloff, lp.cutoff);
    std::printf("  (real .so must clamp radius 25 -> 20; "
                "stub fills ctor defaults)\n");
    check("light decode rc is failure vs stub", rc != 0);
    check("stub fill: ctor defaults white/1/10/0.75/0",
          lp.color_r == 1.0f && lp.color_g == 1.0f &&
          lp.color_b == 1.0f && lp.intensity == 1.0f &&
          lp.radius == 10.0f && lp.falloff == 0.75f &&
          lp.cutoff == 0.0f);

    /* Malformed payload: fewer than 16 bytes must be dropped,
     * never fatal. Against the stub this fails the same way;
     * against the real .so it must also fail (rc != 0). */
    uint8_t short_wire[10] = {};
    LpLightParams lp_short{};
    rc = lp_light_decode_params(short_wire, sizeof(short_wire), &lp_short);
    std::printf("lp_light_decode_params (10 bytes): rc=%d "
                "(expect non-zero: malformed block dropped)\n", rc);
    check("short light payload is rejected", rc != 0);

    /* ---- lp_light_image_decode_params --------------------------- */
    /* 28-byte PARAMS_LIGHT_IMAGE payload: a projection-texture
     * UUID (non-zero, so this IS a spot), then fov 1.2, focus
     * 0.5, ambiance 0.25 as little-endian F32. */
    uint8_t image_wire[28] = {};
    for (int i = 0; i < 16; i++) image_wire[i] = static_cast<uint8_t>(i + 1);
    put_f32le(image_wire, 16, 1.2f);  /* fov */
    put_f32le(image_wire, 20, 0.5f);  /* focus */
    put_f32le(image_wire, 24, 0.25f); /* ambiance */

    LpLightImageParams lip{};
    rc = lp_light_image_decode_params(image_wire, sizeof(image_wire), &lip);
    std::printf("lp_light_image_decode_params: rc=%d (expect 1 vs stub)\n",
                rc);
    std::printf("  texture=\"%s\" fov=%.2f focus=%.2f ambiance=%.2f\n",
                lip.texture, lip.fov, lip.focus, lip.ambiance);
    check("image decode rc is failure vs stub", rc != 0);
    check("stub fill: no texture, fov pi/2, focus/ambiance 0",
          lip.texture[0] == '\0' && lip.fov > 1.57f &&
          lip.fov < 1.58f && lip.focus == 0.0f &&
          lip.ambiance == 0.0f);

    uint8_t short_image[20] = {};
    LpLightImageParams lip_short{};
    rc = lp_light_image_decode_params(short_image, sizeof(short_image),
                                      &lip_short);
    std::printf("lp_light_image_decode_params (20 bytes): rc=%d "
                "(expect non-zero: malformed block dropped)\n", rc);
    check("short image payload is rejected", rc != 0);

    /* ---- lp_light_is_light / lp_light_is_spotlight ------------- */
    const char* obj = "12345678-1234-1234-1234-123456789abc";
    rc = lp_light_is_light(obj);
    std::printf("lp_light_is_light: rc=%d (expect -1 vs stub)\n", rc);
    check("is_light is unknown vs stub", rc == -1);
    rc = lp_light_is_spotlight(obj);
    std::printf("lp_light_is_spotlight: rc=%d (expect -1 vs stub)\n", rc);
    check("is_spotlight is unknown vs stub", rc == -1);

    /* ---- lp_nearby_lights_select -------------------------------- */
    /* Three candidates, chosen so the real-.so rules are pinned
     * by the request shape: (1) a bright light 5 m from the
     * camera — in range; (2) an intensity-0 light at the camera
     * — excluded by the 0.001 gate even at distance 0; (3) a
     * selected light 100 m out — distance 0, highest priority.
     * Against the stub the call fails and writes nothing. */
    LpLightCandidate cands[3] = {};
    cands[0].local_id = 101;
    cands[0].position[0] = 5.0f;
    cands[0].position[1] = 0.0f;
    cands[0].position[2] = 0.0f;
    cands[0].params.color_r = 1.0f;
    cands[0].params.color_g = 1.0f;
    cands[0].params.color_b = 1.0f;
    cands[0].params.intensity = 1.0f;
    cands[0].params.radius = 10.0f;
    cands[0].params.falloff = 0.75f;
    cands[0].params.cutoff = 0.0f;
    cands[0].is_moving = 0;
    cands[0].is_selected = 0;

    cands[1].local_id = 102;
    cands[1].position[0] = 0.0f;
    cands[1].position[1] = 0.0f;
    cands[1].position[2] = 0.0f;
    cands[1].params.color_r = 1.0f;
    cands[1].params.color_g = 0.0f;
    cands[1].params.color_b = 0.0f;
    cands[1].params.intensity = 0.0f; /* below the 0.001 gate */
    cands[1].params.radius = 10.0f;
    cands[1].params.falloff = 1.0f;
    cands[1].params.cutoff = 0.0f;

    cands[2].local_id = 103;
    cands[2].position[0] = 100.0f;
    cands[2].position[1] = 0.0f;
    cands[2].position[2] = 0.0f;
    cands[2].params.color_r = 0.0f;
    cands[2].params.color_g = 1.0f;
    cands[2].params.color_b = 0.0f;
    cands[2].params.intensity = 1.0f;
    cands[2].params.radius = 5.0f;
    cands[2].params.falloff = 1.0f;
    cands[2].params.cutoff = 0.0f;
    cands[2].is_selected = 1; /* selected -> distance 0 */

    float camera[3] = {0.0f, 0.0f, 0.0f};
    LpNearbyLight selected[8] = {};
    int32_t out_count = -1;
    rc = lp_nearby_lights_select(cands, 3, camera, 256.0f, 0,
                                 LP_LIGHT_LOCAL_COUNT_DEFAULT,
                                 selected, 8, &out_count);
    std::printf("lp_nearby_lights_select (non-deferred): rc=%d "
                "out_count=%d (expect rc 1, count 0 vs stub)\n",
                rc, out_count);
    std::printf("  (real .so must return 2: local 103 at distance 0 "
                "first, local 101 next; local 102 excluded by the "
                "intensity gate; the 6-cap is non-deferred-only)\n");
    check("select rc is failure vs stub", rc != 0);
    check("select writes no lights vs stub", out_count == 0);

    /* Deferred mode, same candidates: uncapped by design — the
     * stub still fails honestly. */
    out_count = -1;
    rc = lp_nearby_lights_select(cands, 3, camera, 256.0f, 1,
                                 LP_LIGHT_LOCAL_COUNT_DEFAULT,
                                 selected, 8, &out_count);
    std::printf("lp_nearby_lights_select (deferred): rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub)\n", rc, out_count);
    check("deferred select rc is failure vs stub", rc != 0);
    check("deferred select writes no lights vs stub", out_count == 0);

    /* local_light_count below 1 -> no lights, even against the
     * real .so; the stub fails the same way. */
    out_count = -1;
    rc = lp_nearby_lights_select(cands, 3, camera, 256.0f, 0, 0,
                                 selected, 8, &out_count);
    std::printf("lp_nearby_lights_select (count 0): rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub)\n", rc, out_count);
    check("zero local_light_count select fails vs stub", rc != 0);
    check("zero local_light_count writes no lights", out_count == 0);

    std::printf("E-3 surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    if (failures != 0) {
        std::printf("e3_light_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("e3_light_harness: all stub checks passed\n");
    return 0;
}
