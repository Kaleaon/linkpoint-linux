/*
 * per_eye_refraction_harness — non-Qt check of the linkpoint-base
 * C ABI PER-EYE REFRACTION PASS surface (mirror cycle 119,
 * Dec 3, 2026: Android remote main
 * e58394041d5319640d519e59696e6ad06ffdc13e, parent
 * 11b5e5d232e541f457659d74e1d92e80a34f52e5 —
 * "feat(water): per-eye refraction pass for the
 * stereoscopic preview"). The pure helpers (eye-viewport
 * split, eye target shape, stereo aspect, null-eye
 * predicate) are computed by the stub FOR REAL and are
 * checked against the trunk's WorldRenderer.surfaceChanged
 * / doFrame stereo-branch rules transcribed in
 * docs/PER-EYE-REFRACTION-PARAMETERS.md §4. The
 * pass-texture accessor returns NULL vs the stub (no
 * pass exists — create returns NULL) and the single
 * call-site bind verb fails honestly as LP_NOT_LINKED
 * (no Filament engine here, so no water material
 * instance ever exists to bind into). The two
 * known-unverified points the trunk still carries
 * (double tone-mapping, the transparent-blend ghost at
 * low opacity) are open items, not checks — this
 * harness does not pretend to settle them. The third
 * cycle-118 point (stereo samples the last mono-pass
 * texture) is CLOSED by this chunk and is checked here
 * as the per-eye split + bind, not as a mono texture.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * the odd pixel goes to the RIGHT eye (width -
 * width/2), not the left — the split is (w/2,
 * w - w/2), never (w/2, w/2) with a pixel dropped;
 * the pass halves INTERNALLY, so an eye target is
 * half the EYE viewport (quarter of the full width),
 * not half the full viewport; the stereo aspect uses
 * the LEFT eye's halfW for both eyes, with the
 * height coerced to at least 1; a null eye texture is
 * NO BIND AT ALL — never a null bind, never
 * refraction switched off for that eye (the null-bind
 * placeholder policy belongs to the mono-restore path
 * only); the per-eye binds win over the mono sync bind
 * for that frame because they land after update() and
 * before each main render; leaving stereo restores
 * the mono texture on the TRANSITION, not on the next
 * sync; the cubemap capture has no per-eye pass and
 * keeps sampling the mono texture; the R/D/P plan is
 * eye-independent — the passes change WHICH texture
 * is bound, not the resolved plan; the eye passes
 * share the mono pass's scene and camera — no second
 * scene, no second camera.
 */
#include <cmath>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

/* Stand-in Filament Texture identities — the pass
 * texture is generic over the texture type (pointer
 * equality is the trunk's `===`); the stub never
 * dereferences them. */
static const void* kTexLeft = reinterpret_cast<const void*>(0x3000);
static const void* kTexRight = reinterpret_cast<const void*>(0x4000);
static const void* kTexMono = reinterpret_cast<const void*>(0x5000);

static void eye_viewport(int vw, int vh, LpWaterRefractionEye eye,
                         int want_w, int want_h, const char* name) {
    int w = -1, h = -1;
    LpStatus st = lp_water_refraction_eye_viewport(vw, vh, eye,
                                                   &w, &h);
    check(name, st == LP_OK && w == want_w && h == want_h);
}

int main() {
    std::printf("per-eye refraction pass harness\n");

    /* V1 — eye-viewport split (WorldRenderer.surfaceChanged:
     * left resize(width / 2, height), right resize
     * (width - width / 2, height)). */
    check("V1 eye count is 2 (left + right; mono is a third "
          "instance of the same class)",
          LP_WATER_REFRACTION_EYE_COUNT == 2);
    check("V1 LEFT is 0, RIGHT is 1",
          LP_WATER_REFRACTION_EYE_LEFT == 0 &&
              LP_WATER_REFRACTION_EYE_RIGHT == 1);
    eye_viewport(1920, 1080, LP_WATER_REFRACTION_EYE_LEFT,
                 960, 1080, "V1 1920x1080 left is 960x1080");
    eye_viewport(1920, 1080, LP_WATER_REFRACTION_EYE_RIGHT,
                 960, 1080, "V1 1920x1080 right is 960x1080");
    eye_viewport(1921, 1080, LP_WATER_REFRACTION_EYE_LEFT,
                 960, 1080, "V1 1921x1080 left is 960x1080 (odd "
                            "pixel NOT to the left)");
    eye_viewport(1921, 1080, LP_WATER_REFRACTION_EYE_RIGHT,
                 961, 1080, "V1 1921x1080 right is 961x1080 (odd "
                            "pixel goes to the right eye)");
    eye_viewport(1280, 720, LP_WATER_REFRACTION_EYE_LEFT,
                 640, 720, "V1 1280x720 left is 640x720");
    eye_viewport(1280, 720, LP_WATER_REFRACTION_EYE_RIGHT,
                 640, 720, "V1 1280x720 right is 640x720");
    eye_viewport(1, 1, LP_WATER_REFRACTION_EYE_LEFT,
                 0, 1, "V1 1x1 left is 0x1 (degenerate, no clamp "
                       "on the split)");
    eye_viewport(1, 1, LP_WATER_REFRACTION_EYE_RIGHT,
                 1, 1, "V1 1x1 right is 1x1");
    {
        int lw = -1, rw = -1, lh = -1, rh = -1;
        LpStatus sl = lp_water_refraction_eye_viewport(
            1921, 1080, LP_WATER_REFRACTION_EYE_LEFT, &lw, &lh);
        LpStatus sr = lp_water_refraction_eye_viewport(
            1921, 1080, LP_WATER_REFRACTION_EYE_RIGHT, &rw, &rh);
        check("V1 eye widths sum to the full width (960 + 961 "
              "= 1921)",
              sl == LP_OK && sr == LP_OK && lw + rw == 1921);
    }
    {
        int w = -1, h = -1;
        check("V1 out-of-range eye -> LP_INVALID_ARGUMENT",
              lp_water_refraction_eye_viewport(
                  1920, 1080, static_cast<LpWaterRefractionEye>(2),
                  &w, &h) == LP_INVALID_ARGUMENT);
        check("V1 NULL out_w -> LP_INVALID_ARGUMENT",
              lp_water_refraction_eye_viewport(
                  1920, 1080, LP_WATER_REFRACTION_EYE_LEFT,
                  nullptr, &h) == LP_INVALID_ARGUMENT);
        check("V1 NULL out_h -> LP_INVALID_ARGUMENT",
              lp_water_refraction_eye_viewport(
                  1920, 1080, LP_WATER_REFRACTION_EYE_LEFT,
                  &w, nullptr) == LP_INVALID_ARGUMENT);
    }

    /* T1 — eye target shape (the pass halves internally:
     * each eye target is half its EYE viewport, quarter
     * of the full width; min 1x1). */
    {
        LpWaterRefractionTarget t;
        LpStatus st = lp_water_refraction_eye_target_describe(
            1920, 1080, LP_WATER_REFRACTION_EYE_LEFT, &t);
        check("T1 1920x1080 left target is 480x540",
              st == LP_OK && t.viewport_width == 960 &&
                  t.viewport_height == 1080 &&
                  t.target_width == 480 && t.target_height == 540);
        check("T1 left target format is RGBA8 / 1 level / "
              "sampleable / DEPTH24",
              t.color_levels == 1 && t.depth_levels == 1 &&
                  t.color_is_rgba8 == 1 && t.color_sampleable == 1 &&
                  t.depth_is_depth24 == 1);
        st = lp_water_refraction_eye_target_describe(
            1920, 1080, LP_WATER_REFRACTION_EYE_RIGHT, &t);
        check("T1 1920x1080 right target is 480x540",
              st == LP_OK && t.viewport_width == 960 &&
                  t.target_width == 480 && t.target_height == 540);
        st = lp_water_refraction_eye_target_describe(
            1921, 1080, LP_WATER_REFRACTION_EYE_LEFT, &t);
        check("T1 1921x1080 left target is 480x540 (960/2)",
              st == LP_OK && t.viewport_width == 960 &&
                  t.target_width == 480 && t.target_height == 540);
        st = lp_water_refraction_eye_target_describe(
            1921, 1080, LP_WATER_REFRACTION_EYE_RIGHT, &t);
        check("T1 1921x1080 right target is 480x540 (961/2 "
              "truncates to 480)",
              st == LP_OK && t.viewport_width == 961 &&
                  t.target_width == 480 && t.target_height == 540);
        st = lp_water_refraction_eye_target_describe(
            1, 1, LP_WATER_REFRACTION_EYE_LEFT, &t);
        check("T1 1x1 left target floors at 1x1 (0-wide eye "
              "viewport still gets a target)",
              st == LP_OK && t.viewport_width == 0 &&
                  t.target_width == 1 && t.target_height == 1);
        check("T1 NULL out -> LP_INVALID_ARGUMENT",
              lp_water_refraction_eye_target_describe(
                  1920, 1080, LP_WATER_REFRACTION_EYE_LEFT,
                  nullptr) == LP_INVALID_ARGUMENT);
        check("T1 out-of-range eye -> LP_INVALID_ARGUMENT",
              lp_water_refraction_eye_target_describe(
                  1920, 1080, static_cast<LpWaterRefractionEye>(-1),
                  &t) == LP_INVALID_ARGUMENT);
    }

    /* A1 — stereo aspect (doFrame: halfW /
     * max(viewportHeight, 1); the LEFT eye's halfW for
     * both eyes). */
    check("A1 aspect(960, 1080) is 960/1080",
          nearf(lp_water_refraction_stereo_aspect(960, 1080),
                960.0f / 1080.0f, 1e-6f));
    check("A1 aspect(640, 720) is 640/720",
          nearf(lp_water_refraction_stereo_aspect(640, 720),
                640.0f / 720.0f, 1e-6f));
    check("A1 aspect(960, 0) coerces height to 1 (960.0)",
          nearf(lp_water_refraction_stereo_aspect(960, 0),
                960.0f, 1e-6f));
    check("A1 aspect(0, 1080) is 0 (degenerate left eye)",
          nearf(lp_water_refraction_stereo_aspect(0, 1080),
                0.0f, 1e-6f));

    /* N1 — null-eye rule (doFrame stereo branch:
     * `texture?.let { bindWaterRefractionMap(it) }` —
     * null is NO bind call at all, never a null bind,
     * never refraction switched off for that eye). */
    check("N1 non-null left texture needs a bind",
          lp_water_refraction_eye_bind_needed(kTexLeft) == 1);
    check("N1 non-null right texture needs a bind",
          lp_water_refraction_eye_bind_needed(kTexRight) == 1);
    check("N1 NULL eye texture needs NO bind (current bind "
          "left alone)",
          lp_water_refraction_eye_bind_needed(nullptr) == 0);

    /* P1 — pass-texture accessor (RefractionPass.texture:
     * NULL before the first resize). The stub holds no
     * pass at all — create returns NULL. */
    check("P1 create returns NULL (base_not_linked)",
          lp_water_refraction_pass_create() == nullptr);
    check("P1 texture of a NULL pass is NULL",
          lp_water_refraction_pass_texture(nullptr) == nullptr);

    /* B1 — single call-site bind verb fails honestly vs
     * the stub (no Filament engine here, so no water
     * material instance ever exists to bind into).
     * The same verb carries the per-eye binds, the
     * mono-restore bind on leaving stereo, and the
     * mono sync bind — one call site owns the pair. */
    check("B1 bind (left eye texture) -> LP_NOT_LINKED",
          lp_water_refraction_bind_water_refraction_map(
              kTexLeft) == LP_NOT_LINKED);
    check("B1 bind (right eye texture) -> LP_NOT_LINKED",
          lp_water_refraction_bind_water_refraction_map(
              kTexRight) == LP_NOT_LINKED);
    check("B1 bind (mono texture, leaving-stereo restore) "
          "-> LP_NOT_LINKED",
          lp_water_refraction_bind_water_refraction_map(
              kTexMono) == LP_NOT_LINKED);
    check("B1 bind (NULL, mono restore before first resize) "
          "-> LP_NOT_LINKED",
          lp_water_refraction_bind_water_refraction_map(
              nullptr) == LP_NOT_LINKED);

    /* L1 — pass lifecycle NULL guards (regression guards
     * after the stub change; the lifecycle verbs are
     * unchanged by this chunk). */
    check("L1 resize(NULL) -> LP_INVALID_ARGUMENT",
          lp_water_refraction_pass_resize(nullptr, 1920, 1080) ==
              LP_INVALID_ARGUMENT);
    check("L1 render(NULL) -> LP_INVALID_ARGUMENT",
          lp_water_refraction_pass_render(nullptr) ==
              LP_INVALID_ARGUMENT);
    {
        int ready = -1;
        check("L1 is_ready(NULL) -> LP_INVALID_ARGUMENT",
              lp_water_refraction_pass_is_ready(nullptr, &ready) ==
                  LP_INVALID_ARGUMENT);
    }

    std::printf("per_eye_refraction_harness: %d failure(s)\n",
                failures);
    return failures == 0 ? 0 : 1;
}
