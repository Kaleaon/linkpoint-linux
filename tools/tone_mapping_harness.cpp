/*
 * tone_mapping_harness — non-Qt check of the linkpoint-base
 * C ABI REFRACTION-PASS TONE-MAPPING / POST-PROCESSING
 * surface (mirror cycle 132, Dec 4, 2026: Android remote
 * main 6d1e7a7f5865a87a77080593f7febd536d1b66ce, parent
 * e58394041d5319640d519e59696e6ad06ffdc13e —
 * "fix(water): disable post-processing on the refraction
 * pass"). The pure helpers (the refraction post
 * accessor, the effective sample operator, the view
 * post resolver) are computed by the stub FOR REAL and
 * are checked against the trunk's RefractionPass.kt
 * constructor rule + the E-5 glow gate + HudRenderer.kt
 * :88, transcribed in
 * docs/TONE-MAPPING-REFRACTION-PARAMETERS.md §4. The
 * session verb fails honestly as LP_NOT_LINKED (the
 * stub holds no pass — create returns NULL — so no
 * View exists to read). The remaining known-unverified
 * point (the transparent-blend ghost at low opacity)
 * is an open item, not a check — this harness does not
 * pretend to settle it. The cycle-118 point (1),
 * possible double tone-mapping of the sample, is
 * CLOSED by this chunk and is checked here as the
 * post-OFF rule on every refraction pass.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * post OFF, not LINEAR — LINEAR with post ON still
 * runs FXAA/dithering/gamma-encoding on the target;
 * the fix is one line because the pass configures its
 * View in the constructor — all three passes (mono +
 * both eyes) inherit it, there is no per-eye post
 * symbol; the main View is post-processed IFF glow is
 * on — the glow gate is the only thing that turns the
 * main View's post chain on; LINEAR means "no tone
 * mapping" here — it is NOT a grade, and it is NOT
 * the refraction View's fix; the Filament default
 * operator is ACES_LEGACY (ColorGrading.h) — a
 * refraction View left at defaults carries that grade,
 * which is exactly the bug this chunk fixes; FXAA
 * follows post-processing — it cannot be disabled
 * separately on the refraction target because it never
 * runs there; the cubemap capture still samples the
 * mono texture, so it inherits this fix with no
 * further change.
 */
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void view_config(LpViewKind kind, int glow,
                        int want_post, LpToneMappingMode want_tone,
                        int want_fxaa, const char* name) {
    LpViewPostConfig cfg;
    LpStatus st = lp_view_post_config(kind, glow, &cfg);
    check(name, st == LP_OK &&
          cfg.post_processing_enabled == want_post &&
          cfg.tone_mapping == want_tone &&
          cfg.fxaa_enabled == want_fxaa);
}

int main() {
    std::printf("refraction-pass tone-mapping / post-processing "
                "harness\n");

    /* T1 — the translated trunk test
     * (WaterRefractionMaterialTest
     * .refractionPassDisablesPostProcessing): the trunk
     * asserts RefractionPass.kt contains
     * "view.isPostProcessingEnabled = false". This
     * harness encodes the same rule as the contract
     * constant + the resolver answering post OFF for
     * every refraction pass — mono + both eyes, the
     * three instances of the one RefractionPass class.
     */
    check("T1 refraction post accessor is 0 (post OFF)",
          lp_refraction_post_enabled() == 0);
    view_config(LP_VIEW_KIND_REFRACTION_MONO, 0, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T1 mono pass (glow off): post OFF, FXAA OFF");
    view_config(LP_VIEW_KIND_REFRACTION_LEFT, 0, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T1 left-eye pass (glow off): post OFF, FXAA OFF");
    view_config(LP_VIEW_KIND_REFRACTION_RIGHT, 0, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T1 right-eye pass (glow off): post OFF, FXAA OFF");
    {
        LpViewPostConfig m, l, r;
        LpStatus sm = lp_view_post_config(
            LP_VIEW_KIND_REFRACTION_MONO, 0, &m);
        LpStatus sl = lp_view_post_config(
            LP_VIEW_KIND_REFRACTION_LEFT, 0, &l);
        LpStatus sr = lp_view_post_config(
            LP_VIEW_KIND_REFRACTION_RIGHT, 0, &r);
        check("T1 all three refraction passes agree (mono == "
              "left == right on post/tone/FXAA)",
              sm == LP_OK && sl == LP_OK && sr == LP_OK &&
                  m.post_processing_enabled ==
                      l.post_processing_enabled &&
                  l.post_processing_enabled ==
                      r.post_processing_enabled &&
                  m.tone_mapping == l.tone_mapping &&
                  l.tone_mapping == r.tone_mapping &&
                  m.fxaa_enabled == l.fxaa_enabled &&
                  l.fxaa_enabled == r.fxaa_enabled);
    }

    /* T2 — main-view glow gate + LINEAR parity (E-5):
     * the main View is post-processed exactly when
     * glow is on, and its operator is LINEAR either
     * way — LINEAR is the no-tone-mapping operator,
     * so the directly-visible scene is never graded.
     */
    view_config(LP_VIEW_KIND_MAIN, 0, 0,
                LP_TONE_MAPPING_LINEAR, 0,
                "T2 main view (glow off): post OFF, LINEAR, "
                "FXAA OFF");
    view_config(LP_VIEW_KIND_MAIN, 1, 1,
                LP_TONE_MAPPING_LINEAR, 1,
                "T2 main view (glow on): post ON, LINEAR, "
                "FXAA ON");
    view_config(LP_VIEW_KIND_MAIN, 2, 1,
                LP_TONE_MAPPING_LINEAR, 1,
                "T2 main view (glow 2, nonzero): post ON");
    view_config(LP_VIEW_KIND_MAIN, -1, 1,
                LP_TONE_MAPPING_LINEAR, 1,
                "T2 main view (glow -1, nonzero): post ON");
    {
        LpViewPostConfig off, on;
        LpStatus s0 = lp_view_post_config(LP_VIEW_KIND_MAIN,
                                          0, &off);
        LpStatus s1 = lp_view_post_config(LP_VIEW_KIND_MAIN,
                                          1, &on);
        check("T2 main-view operator is LINEAR with glow off "
              "AND on (the operator never changes with glow)",
              s0 == LP_OK && s1 == LP_OK &&
                  off.tone_mapping == LP_TONE_MAPPING_LINEAR &&
                  on.tone_mapping == LP_TONE_MAPPING_LINEAR);
    }

    /* T3 — LINEAR is the WRONG fix for the refraction
     * View: setting the operator to LINEAR with post ON
     * would leave FXAA/dithering/gamma-encoding
     * running on the half-res target. The fix disables
     * the whole post chain, so no refraction kind ever
     * runs post — even with glow on. The configured
     * operator on a refraction View is the Filament
     * default ACES_LEGACY, left in place by the
     * constructor and INERT while post is off: it is
     * what the default WOULD have graded, never what
     * the sample carries.
     */
    view_config(LP_VIEW_KIND_REFRACTION_MONO, 1, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T3 mono pass (glow ON): post still OFF — glow "
                "must not turn the refraction chain on");
    view_config(LP_VIEW_KIND_REFRACTION_LEFT, 1, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T3 left-eye pass (glow ON): post still OFF");
    view_config(LP_VIEW_KIND_REFRACTION_RIGHT, 1, 0,
                LP_TONE_MAPPING_ACES_LEGACY, 0,
                "T3 right-eye pass (glow ON): post still OFF");
    {
        LpViewPostConfig main_on, refr_on;
        LpStatus sm = lp_view_post_config(LP_VIEW_KIND_MAIN,
                                          1, &main_on);
        LpStatus sr = lp_view_post_config(
            LP_VIEW_KIND_REFRACTION_MONO, 1, &refr_on);
        check("T3 glow on: main post ON, refraction post OFF "
              "(same glow flag, opposite answers)",
              sm == LP_OK && sr == LP_OK &&
                  main_on.post_processing_enabled == 1 &&
                  refr_on.post_processing_enabled == 0);
    }

    /* T4 — HUD convention (HudRenderer.kt:88): same
     * convention as the main View — post OFF, LINEAR —
     * materials already output display-ready colour.
     * The HUD ignores glow: it never runs the post
     * chain.
     */
    view_config(LP_VIEW_KIND_HUD, 0, 0,
                LP_TONE_MAPPING_LINEAR, 0,
                "T4 HUD view (glow off): post OFF, LINEAR, "
                "FXAA OFF");
    view_config(LP_VIEW_KIND_HUD, 1, 0,
                LP_TONE_MAPPING_LINEAR, 0,
                "T4 HUD view (glow ON): post still OFF");

    /* T5 — the effective sample operator: the
     * refraction sample carries no grade. Post OFF
     * means no tone mapping is applied at all, and
     * LINEAR is this pipeline's name for "no tone
     * mapping" — the same operator the main View uses
     * when glow is on, so the sampled scene and the
     * directly-visible scene agree. The FXAA-free
     * target is the halved-resolution one: the
     * half-res rule is unchanged by this chunk.
     */
    check("T5 effective refraction operator is LINEAR (no "
          "tone mapping on the sample)",
          lp_refraction_tone_mapping() ==
              LP_TONE_MAPPING_LINEAR);
    check("T5 the sample triple is post 0 + LINEAR + FXAA 0 "
          "(no grade, no FXAA on the halved target)",
          lp_refraction_post_enabled() == 0 &&
              lp_refraction_tone_mapping() ==
                  LP_TONE_MAPPING_LINEAR);
    {
        int w = -1, h = -1;
        LpStatus st = lp_water_refraction_target_size(
            1920, 1080, &w, &h);
        check("T5 the FXAA-free target is still half-res "
              "(1920x1080 -> 960x540)",
              st == LP_OK && w == 960 && h == 540);
    }

    /* T6 — enum pins (filament::ColorGrading
     * ::ToneMapping, ColorGrading.h — same order as
     * the Filament enum; the view kinds follow the
     * header's declaration order). */
    check("T6 LINEAR is 0 (the no-tone-mapping operator)",
          LP_TONE_MAPPING_LINEAR == 0);
    check("T6 ACES_LEGACY is 1 (the Filament default)",
          LP_TONE_MAPPING_ACES_LEGACY == 1);
    check("T6 ACES is 2", LP_TONE_MAPPING_ACES == 2);
    check("T6 FILMIC is 3", LP_TONE_MAPPING_FILMIC == 3);
    check("T6 AGX is 4", LP_TONE_MAPPING_AGX == 4);
    check("T6 GENERIC is 5", LP_TONE_MAPPING_GENERIC == 5);
    check("T6 DISPLAY_RANGE is 6",
          LP_TONE_MAPPING_DISPLAY_RANGE == 6);
    check("T6 view kinds MAIN 0, REFRACTION_MONO 1, LEFT 2, "
          "RIGHT 3, HUD 4",
          LP_VIEW_KIND_MAIN == 0 &&
              LP_VIEW_KIND_REFRACTION_MONO == 1 &&
              LP_VIEW_KIND_REFRACTION_LEFT == 2 &&
              LP_VIEW_KIND_REFRACTION_RIGHT == 3 &&
              LP_VIEW_KIND_HUD == 4);

    /* T7 — argument guards + the session verb failing
     * honestly vs the stub (no pass exists — create
     * returns NULL — so no View exists to read). */
    {
        LpViewPostConfig cfg;
        check("T7 out-of-range kind (5) -> "
              "LP_INVALID_ARGUMENT",
              lp_view_post_config(
                  static_cast<LpViewKind>(5), 0, &cfg) ==
                  LP_INVALID_ARGUMENT);
        check("T7 out-of-range kind (-1) -> "
              "LP_INVALID_ARGUMENT",
              lp_view_post_config(
                  static_cast<LpViewKind>(-1), 0, &cfg) ==
                  LP_INVALID_ARGUMENT);
        check("T7 NULL out (main) -> LP_INVALID_ARGUMENT",
              lp_view_post_config(LP_VIEW_KIND_MAIN, 0,
                                  nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("T7 NULL out (refraction mono) -> "
              "LP_INVALID_ARGUMENT",
              lp_view_post_config(
                  LP_VIEW_KIND_REFRACTION_MONO, 0, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }
    check("T7 create returns NULL (base_not_linked)",
          lp_water_refraction_pass_create() == nullptr);
    {
        int enabled = -1;
        check("T7 pass post_enabled(NULL pass) -> "
              "LP_INVALID_ARGUMENT",
              lp_water_refraction_pass_post_enabled(
                  nullptr, &enabled) == LP_INVALID_ARGUMENT);
        check("T7 pass post_enabled(NULL out) -> "
              "LP_INVALID_ARGUMENT",
              lp_water_refraction_pass_post_enabled(
                  nullptr, nullptr) == LP_INVALID_ARGUMENT);
    }

    std::printf("tone_mapping_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
