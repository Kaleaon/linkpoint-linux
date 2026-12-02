/*
 * u57_render_harness — non-Qt check of the linkpoint-base C ABI
 * render-others-as / avatar-complexity surface (U-57, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_render_* pure helper and session verb in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The pure helpers compute for real
 * (isTooComplex / isTooSlow / isVisuallyMuted / computeTooSlow /
 * shouldImpostor / updateImpostorRendering / decideRender /
 * jellyColor / computeUpdatePeriod / shouldNotifyRegion, the
 * exceptions parse/serialize, textureCost, bodyPartsCost,
 * avatarComplexity, the MeshCostData trio); the session verbs fail
 * honestly with LP_NOT_LINKED / -1 until the base exports the ABI.
 *
 * Vectors are the base's own, pinned in
 * core/render/RenderMode.kt (521 lines), AvatarComplexity.kt
 * (454 lines), AvatarComplexityGatherer.kt (233 lines),
 * AvatarRenderInfo.kt (208 lines), core/net/Caps.kt and
 * ViewerSession.kt render verbs (remote base main f251ca87;
 * U-57 core 484ee96d, verified an ancestor — ahead 54, behind 0)
 * and the base's tests (targeted 68/68): the five Catznip modes
 * (EVERYONE / IMPOSTERS / SILHOUETTES / SELF_AND_EXCEPTIONS /
 * ONLY_SELF), the official defaults (mode 0, maxComplexity 0 =
 * disabled, maxNonImpostors 12, maxArtMs 4.699), the per-avatar
 * setting beating the mode switch (D57.1), the mute list beating
 * everything, the ONLY_SELF control-avatar exemption (D57.2),
 * the jelly grey 0.3 / white 1.0 / colourised spectrum, the
 * `linkpoint-render-exceptions v1` text form, the ARC constants
 * (body part 200, light +500, media face +1500, animated-object
 * 15.0 / 1.5 per ktri, mesh LOD sizes -> estTris), the
 * AvatarRenderInfo loop (GET 15 s, POST 60 + 2/av, timeouts
 * 15 s / 30 s). Mesh golden vectors were re-derived with Python
 * before pinning (rwt 81.298 / 77.325, streaming 776 / 208).
 *
 * Deliberately NOT probed here: no imposter-billboard draw symbol
 * exists (the shell owns the billboard; the core only decides),
 * no jelly tint / texture-download-suppression / warning-bar /
 * exceptions-floater symbol (Qt 6 consumption in
 * docs/U57-RENDER-OTHERS-PARAMETERS.md), no ART-feed reader
 * beyond the set verb (the feed is shell-side profiling only,
 * F57.9), no visibility-rank symbol (the rank is shell-supplied
 * — F57.8), no region-notification pop-up symbol (the 300 s delay
 * is shell-side — D57.10), no volumeRenderCost / attachmentCost /
 * gatherer symbol (base-internal; the shell's observable ends
 * are lp_animesh_complexity_for and lp_render_decision_for), no
 * AvatarRenderInfo transport symbol (base-internal loop; the
 * shell's observable ends are lp_render_info_*), no draw-distance
 * SETTER (U-65's `dd` owns it), no Filament / renderer symbol.
 * The U-58 interaction is covered where it touches this surface:
 * control avatars are exempt from the hiding modes and from the
 * mode-2 mute, and read only the too-slow rule.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/): settings round-trip + corrupt-file
 * behaviour, a crowded-region decision sweep (full / imposter /
 * silhouette / hidden across the five modes), the ART feed
 * driving the too-slow path, the exceptions file round-trip in
 * the real ~/.config/linkpoint/ layout, the region report (which
 * OpenSim cannot prove — it has no AvatarRenderInfo string —
 * so the loop leg needs a real SL region).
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

static int nearf(float got, float want) {
    return std::fabs(got - want) < 0.001f;
}

static int near3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0]) && nearf(got[1], want[1]) &&
           nearf(got[2], want[2]);
}

static LpRenderSettings base_settings() {
    LpRenderSettings s;
    std::memset(&s, 0, sizeof(s));
    lp_render_settings_defaults(&s);
    return s;
}

static LpRenderDecisionInputs plain_inputs() {
    LpRenderDecisionInputs in;
    std::memset(&in, 0, sizeof(in));
    in.setting = LP_VISUAL_MUTE_NORMALLY;
    return in;
}

int main() {
    std::printf("render-others-as / avatar complexity (U-57) — stub check\n");

    /* Constants. */
    check("maxComplexity 0 = disabled (unlimited)",
          LP_RENDER_MAX_COMPLEXITY_DISABLED == 0);
    check("maxNonImpostors default is 12",
          LP_RENDER_MAX_NON_IMPOSTORS_DEFAULT == 12);
    check("non-impostors slider max is 66",
          LP_RENDER_NON_IMPOSTORS_MAX_SLIDER == 66);
    check("maxArtMs default is 4.699",
          nearf(LP_RENDER_MAX_ART_MS, 4.699f));
    check("auto-tune impostor far-away distance is 64.0",
          nearf(LP_RENDER_AUTO_TUNE_IMPOSTOR_FAR_AWAY_DISTANCE, 64.0f));
    check("lodFactor default is 0.5",
          nearf(LP_RENDER_LOD_FACTOR_DEFAULT, 0.5f));
    check("physicsLodFactor default is 1.0",
          nearf(LP_RENDER_PHYSICS_LOD_FACTOR_DEFAULT, 1.0f));
    check("maxAttachmentComplexity default is 1.0e6",
          nearf(LP_RENDER_MAX_ATTACHMENT_COMPLEXITY_DEFAULT, 1.0e6f));
    check("autoMuteSurfaceAreaLimit default is 1000.0",
          nearf(LP_RENDER_AUTO_MUTE_SURFACE_AREA_LIMIT, 1000.0f));
    check("complexityChangesPopUpDelay is 300",
          LP_RENDER_COMPLEXITY_POPUP_DELAY == 300);
    check("nearby range is 20.0 m (chat range)",
          nearf(LP_RENDER_NEARBY_RANGE_METERS, 20.0f));
    check("body-part cost is 200",
          LP_RENDER_BODY_PART_COST == 200);
    check("light cost is +500",
          LP_RENDER_LIGHT_COST == 500);
    check("media face cost is +1500",
          LP_RENDER_MEDIA_FACE_COST == 1500);
    check("animated-object base cost is 15.0",
          nearf(LP_RENDER_ANIMATED_OBJECT_BASE_COST, 15.0f));
    check("animated-object cost per ktri is 1.5",
          nearf(LP_RENDER_ANIMATED_OBJECT_COST_PER_KTRI, 1.5f));
    check("GET interval is 15 s",
          LP_RENDER_INFO_GET_INTERVAL_SECS == 15L);
    check("POST interval is 60 s",
          LP_RENDER_INFO_POST_INTERVAL_SECS == 60L);
    check("POST adds 2 s per avatar",
          LP_RENDER_INFO_POST_PER_AVATAR_SECS == 2L);
    check("GET timeout is 15000 ms",
          LP_RENDER_INFO_GET_TIMEOUT_MS == 15000);
    check("POST timeout is 30000 ms",
          LP_RENDER_INFO_POST_TIMEOUT_MS == 30000);

    /* Defaults bundle. */
    LpRenderSettings def;
    check("defaults fills with rc 0",
          lp_render_settings_defaults(&def) == 0);
    check("defaults: complexityMode 0 (LIMIT_BY_COMPLEXITY)",
          def.complexity_mode ==
              LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY);
    check("defaults: maxComplexity 0 (disabled)",
          def.max_complexity == 0);
    check("defaults: maxNonImpostors 12",
          def.max_non_impostors == 12);
    check("defaults: maxArtMs 4.699",
          nearf(def.max_art_ms, 4.699f));
    check("defaults: friendsOnly false",
          def.friends_only == 0);
    check("defaults: lodFactor 0.5",
          nearf(def.lod_factor, 0.5f));
    check("defaults: physicsLodFactor 1.0",
          nearf(def.physics_lod_factor, 1.0f));
    check("defaults: autoTuneImpostorByDist false",
          def.auto_tune_impostor_by_dist == 0);
    check("defaults: autoTuneImpostorFarAwayDistance 64.0",
          nearf(def.auto_tune_impostor_far_away_distance, 64.0f));
    check("defaults: allowSelfImpostor false",
          def.allow_self_impostor == 0);
    check("defaults: maxAttachmentComplexity 1.0e6",
          nearf(def.max_attachment_complexity, 1.0e6f));
    check("defaults: autoMuteSurfaceAreaLimit 1000.0",
          nearf(def.auto_mute_surface_area_limit, 1000.0f));
    check("defaults: showMyComplexityChanges 0 (off)",
          def.show_my_complexity_changes == 0);
    check("defaults: complexityChangesPopUpDelay 300",
          def.complexity_changes_pop_up_delay == 300);
    check("defaults: colorizeJellydolls false (official build)",
          def.colorize_jellydolls == 0);
    check("defaults: friendsAlwaysFull true (D57.4)",
          def.friends_always_full == 1);
    check("defaults: nearbyExceptions false (opt-in)",
          def.nearby_exceptions == 0);
    check("defaults: nearbyRangeMeters 20.0",
          nearf(def.nearby_range_meters, 20.0f));
    check("defaults: othersMode EVERYONE",
          def.others_mode == LP_RENDER_OTHERS_EVERYONE);
    check("defaults NULL out is LP_INVALID_ARGUMENT",
          lp_render_settings_defaults(nullptr) == LP_INVALID_ARGUMENT);

    /* isTooComplex. */
    {
        LpRenderSettings s = base_settings();
        s.max_complexity = 100;
        LpRenderDecisionInputs in = plain_inputs();
        in.complexity = 100000;
        in.is_self = 1;
        check("isTooComplex: self is never too complex",
              lp_render_is_too_complex(&in, &s) == 0);
        in.is_self = 0;
        in.is_friend = 1;
        s.complexity_mode = LP_RENDER_COMPLEXITY_ALWAYS_SHOW_FRIENDS;
        check("isTooComplex: friend in mode 1 is never too complex",
              lp_render_is_too_complex(&in, &s) == 0);
        in.is_friend = 0;
        in.setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        s.complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
        check("isTooComplex: always-render is never too complex",
              lp_render_is_too_complex(&in, &s) == 0);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        in.complexity = 500;
        check("isTooComplex: over the limit is too complex",
              lp_render_is_too_complex(&in, &s) == 1);
        s.complexity_mode = LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS;
        check("isTooComplex: mode 2 mutes every non-friend",
              lp_render_is_too_complex(&in, &s) == 1);
        in.is_control_avatar = 1;
        in.complexity = 50;
        check("isTooComplex: mode 2 exempts control avatars (U-58)",
              lp_render_is_too_complex(&in, &s) == 0);
        in.is_control_avatar = 0;
        in.complexity = 500;
        s.max_complexity = 0;
        s.complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
        check("isTooComplex: unlimited cap disables the limit",
              lp_render_is_too_complex(&in, &s) == 0);
        s.max_complexity = 100;
        in.complexity = 50;
        in.attachment_surface_area = 1500.0f;
        check("isTooComplex: attachment-area gate fires",
              lp_render_is_too_complex(&in, &s) == 1);
        s.max_complexity = 0;
        check("isTooComplex: unlimited cap disregards the area gate too",
              lp_render_is_too_complex(&in, &s) == 0);
    }

    /* isTooSlow. */
    {
        LpRenderSettings s = base_settings();
        LpRenderDecisionInputs in = plain_inputs();
        in.is_control_avatar = 1;
        in.too_slow = 1;
        check("isTooSlow: control avatar reads the ART flag (slow)",
              lp_render_is_too_slow(&in, &s) == 1);
        in.too_slow = 0;
        check("isTooSlow: control avatar reads the ART flag (fast)",
              lp_render_is_too_slow(&in, &s) == 0);
        in.is_control_avatar = 0;
        in.is_friend = 1;
        s.complexity_mode = LP_RENDER_COMPLEXITY_ALWAYS_SHOW_FRIENDS;
        in.too_slow = 1;
        check("isTooSlow: friend in mode 1 is never too slow",
              lp_render_is_too_slow(&in, &s) == 0);
        in.is_friend = 0;
        in.setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        s.complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
        check("isTooSlow: always-render is never too slow",
              lp_render_is_too_slow(&in, &s) == 0);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        s.complexity_mode = LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS;
        check("isTooSlow: mode 2 makes every non-friend too slow",
              lp_render_is_too_slow(&in, &s) == 1);
        s.complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
        s.friends_only = 1;
        check("isTooSlow: friendsOnly makes a non-friend too slow",
              lp_render_is_too_slow(&in, &s) == 1);
        s.friends_only = 0;
        check("isTooSlow: plain ART flag drives the slow path",
              lp_render_is_too_slow(&in, &s) == 1);
    }

    /* isVisuallyMuted. */
    {
        LpRenderSettings s = base_settings();
        s.max_complexity = 100;
        LpRenderDecisionInputs in = plain_inputs();
        in.is_self = 1;
        in.complexity = 500;
        in.too_slow = 1;
        check("isVisuallyMuted: self is never muted",
              lp_render_is_visually_muted(&in, &s) == 0);
        in.is_self = 0;
        in.setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        check("isVisuallyMuted: always-render is never muted",
              lp_render_is_visually_muted(&in, &s) == 0);
        in.setting = LP_VISUAL_MUTE_DO_NOT_RENDER;
        check("isVisuallyMuted: do-not-render is muted",
              lp_render_is_visually_muted(&in, &s) == 1);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        in.is_muted = 1;
        check("isVisuallyMuted: mute list is muted",
              lp_render_is_visually_muted(&in, &s) == 1);
        in.is_muted = 0;
        in.is_control_avatar = 1;
        in.complexity = 500;
        in.too_slow = 0;
        check("isVisuallyMuted: control avatar ignores too-complex",
              lp_render_is_visually_muted(&in, &s) == 0);
        in.too_slow = 1;
        check("isVisuallyMuted: control avatar reads only too-slow",
              lp_render_is_visually_muted(&in, &s) == 1);
        in.is_control_avatar = 0;
        in.too_slow = 0;
        check("isVisuallyMuted: plain over-limit is muted",
              lp_render_is_visually_muted(&in, &s) == 1);
    }

    /* computeTooSlow. */
    {
        LpRenderSettings s = base_settings();
        LpRenderDecisionInputs in = plain_inputs();
        int32_t slow = -1, no_shadow = -1;
        check("computeTooSlow: below the limit is not slow",
              lp_render_compute_too_slow(4.0f, &s, &in, 0, &slow,
                                         &no_shadow) == 0 &&
                  slow == 0 && no_shadow == 0);
        check("computeTooSlow: at the limit is slow, shadows too",
              lp_render_compute_too_slow(4.699f, &s, &in, 0, &slow,
                                         &no_shadow) == 0 &&
                  slow == 1 && no_shadow == 1);
        in.is_friend = 1;
        s.complexity_mode = LP_RENDER_COMPLEXITY_ALWAYS_SHOW_FRIENDS;
        check("computeTooSlow: friend in mode 1 keeps shadows",
              lp_render_compute_too_slow(4.699f, &s, &in, 0, &slow,
                                         &no_shadow) == 0 &&
                  slow == 1 && no_shadow == 0);
        in.is_friend = 0;
        s.complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
        check("computeTooSlow: ignoreTune clears both flags",
              lp_render_compute_too_slow(4.699f, &s, &in, 1, &slow,
                                         &no_shadow) == 0 &&
                  slow == 0 && no_shadow == 0);
        in.is_self = 1;
        check("computeTooSlow: self keeps shadows (no self-impostor)",
              lp_render_compute_too_slow(4.699f, &s, &in, 0, &slow,
                                         &no_shadow) == 0 &&
                  slow == 1 && no_shadow == 0);
        in.is_self = 0;
        s.complexity_mode = LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS;
        check("computeTooSlow: mode 2 non-friend loses shadows",
              lp_render_compute_too_slow(4.699f, &s, &in, 0, &slow,
                                         &no_shadow) == 0 &&
                  slow == 1 && no_shadow == 1);
        check("computeTooSlow NULL args are LP_INVALID_ARGUMENT",
              lp_render_compute_too_slow(4.699f, nullptr, &in, 0, &slow,
                                         &no_shadow) ==
                  LP_INVALID_ARGUMENT);
    }

    /* shouldImpostor + updateImpostorRendering. */
    {
        LpRenderSettings s = base_settings();
        LpRenderDecisionInputs in = plain_inputs();
        in.is_self = 1;
        check("shouldImpostor: self never",
              lp_render_should_impostor(&in, &s, 99, 1.0f) == 0);
        in.is_self = 0;
        in.setting = LP_VISUAL_MUTE_DO_NOT_RENDER;
        check("shouldImpostor: visually muted always",
              lp_render_should_impostor(&in, &s, 1, 1.0f) == 1);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        check("shouldImpostor: rank 13 over the 12 budget",
              lp_render_should_impostor(&in, &s, 13, 1.0f) == 1);
        check("shouldImpostor: rank 12 inside the budget",
              lp_render_should_impostor(&in, &s, 12, 1.0f) == 0);
        s.max_non_impostors = LP_RENDER_NON_IMPOSTORS_MAX_SLIDER;
        check("shouldImpostor: slider at max is unlimited",
              lp_render_should_impostor(&in, &s, 999, 1.0f) == 0);
        int32_t budget = -1, limited = -1;
        check("updateImpostorRendering: slider max is unlimited",
              lp_render_update_impostor_rendering(66, &budget,
                                                  &limited) == 0 &&
                  budget == 0 && limited == 0);
        check("updateImpostorRendering: 12 is budget 12, limited",
              lp_render_update_impostor_rendering(12, &budget,
                                                  &limited) == 0 &&
                  budget == 12 && limited == 1);
        check("updateImpostorRendering: 0 is budget 0, limited",
              lp_render_update_impostor_rendering(0, &budget,
                                                  &limited) == 0 &&
                  budget == 0 && limited == 1);
        check("updateImpostorRendering NULL args are LP_INVALID_ARGUMENT",
              lp_render_update_impostor_rendering(12, nullptr,
                                                  &limited) ==
                  LP_INVALID_ARGUMENT);
    }

    /* decideRender — the five modes + the per-avatar / mute rules. */
    {
        LpRenderSettings s = base_settings();
        s.max_complexity = 100;
        LpRenderDecisionInputs in = plain_inputs();
        in.is_self = 1;
        check("decide: self renders FULL",
              lp_render_decide(&in, &s, 1) == LP_RENDER_DECISION_FULL);
        in.is_self = 0;
        in.is_muted = 1;
        check("decide: mute list is HIDDEN, never resurrected",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_HIDDEN);
        in.is_muted = 0;
        in.setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        check("decide: always-render is FULL",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        in.setting = LP_VISUAL_MUTE_DO_NOT_RENDER;
        check("decide: do-not-render is SILHOUETTE",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_SILHOUETTE);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        s.others_mode = LP_RENDER_OTHERS_ONLY_SELF;
        check("decide: ONLY_SELF hides every non-self avatar",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_HIDDEN);
        in.is_control_avatar = 1;
        check("decide: ONLY_SELF exempts control avatars (D57.2)",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        in.is_control_avatar = 0;
        s.others_mode = LP_RENDER_OTHERS_SELF_AND_EXCEPTIONS;
        check("decide: SELF_AND_EXCEPTIONS hides non-exceptions",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_HIDDEN);
        in.is_exception = 1;
        check("decide: SELF_AND_EXCEPTIONS shows exceptions",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        in.is_exception = 0;
        s.others_mode = LP_RENDER_OTHERS_IMPOSTERS;
        check("decide: IMPOSTERS makes non-exceptions imposters",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_IMPOSTER);
        in.is_exception = 1;
        check("decide: IMPOSTERS leaves exceptions full",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        in.is_exception = 0;
        s.others_mode = LP_RENDER_OTHERS_SILHOUETTES;
        check("decide: SILHOUETTES makes non-exceptions silhouettes",
              lp_render_decide(&in, &s, 2) ==
                  LP_RENDER_DECISION_SILHOUETTE);
        in.setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        check("decide: per-avatar beats the mode (ALWAYS_RENDER in "
              "SILHOUETTES is FULL, D57.1)",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        in.setting = LP_VISUAL_MUTE_DO_NOT_RENDER;
        s.others_mode = LP_RENDER_OTHERS_IMPOSTERS;
        check("decide: per-avatar beats the mode (DO_NOT_RENDER in "
              "IMPOSTERS is SILHOUETTE, D57.1)",
              lp_render_decide(&in, &s, 2) ==
                  LP_RENDER_DECISION_SILHOUETTE);
        in.setting = LP_VISUAL_MUTE_NORMALLY;
        s.others_mode = LP_RENDER_OTHERS_EVERYONE;
        in.complexity = 500;
        check("decide: over the limit is SILHOUETTE",
              lp_render_decide(&in, &s, 2) ==
                  LP_RENDER_DECISION_SILHOUETTE);
        in.complexity = 0;
        check("decide: rank over the budget demotes to IMPOSTER",
              lp_render_decide(&in, &s, 13) == LP_RENDER_DECISION_IMPOSTER);
        check("decide: plain avatar inside the budget is FULL",
              lp_render_decide(&in, &s, 2) == LP_RENDER_DECISION_FULL);
        check("decide NULL args return -1",
              lp_render_decide(nullptr, &s, 2) == -1);
    }

    /* jellyColor. */
    {
        float rgb[3] = {-1.0f, -1.0f, -1.0f};
        const float grey[3] = {0.3f, 0.3f, 0.3f};
        const float white[3] = {1.0f, 1.0f, 1.0f};
        check("jelly: DO_NOT_RENDER is grey4",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_DO_NOT_RENDER, 0, rgb) == 0 &&
                  near3(rgb, grey));
        check("jelly: MUTE_LIST is grey4",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_MUTE_LIST, 0, rgb) == 0 &&
                  near3(rgb, grey));
        check("jelly: SIMPLE_IMPOSTER is white",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_SIMPLE_IMPOSTER, 0, rgb) == 0 &&
                  near3(rgb, white));
        check("jelly: TOO_COMPLEX without colourise is grey4",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_COMPLEX, 0, rgb) == 0 &&
                  near3(rgb, grey));
        check("jelly: TOO_SLOW without colourise is grey4",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_SLOW, 0, rgb) == 0 &&
                  near3(rgb, grey));
        const float red28[3] = {0.28f, 0.0f, 0.0f};
        check("jelly: colourised 0x00 first byte is red x0.28",
              lp_render_jelly_color("00111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_COMPLEX, 1, rgb) == 0 &&
                  near3(rgb, red28));
        const float cyan28[3] = {0.0f, 0.19799f, 0.19799f};
        check("jelly: colourised 0x80 first byte is cyan / sqrt(2) x0.28",
              lp_render_jelly_color("80111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_COMPLEX, 1, rgb) == 0 &&
                  near3(rgb, cyan28));
        const float mix28[3] = {0.12522f, 0.0f, 0.25044f};
        check("jelly: colourised 0x40 first byte is the red-blue lerp",
              lp_render_jelly_color("40111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_SLOW, 1, rgb) == 0 &&
                  near3(rgb, mix28));
        check("jelly NULL rgb is LP_INVALID_ARGUMENT",
              lp_render_jelly_color("11111111-1111-1111-1111-111111111111",
                                    LP_JELLY_TOO_COMPLEX, 0,
                                    nullptr) == LP_INVALID_ARGUMENT);
        check("jelly bad UUID with colourise is LP_INVALID_ARGUMENT",
              lp_render_jelly_color("not-a-uuid", LP_JELLY_TOO_COMPLEX, 1,
                                    rgb) == LP_INVALID_ARGUMENT);
    }

    /* computeUpdatePeriod. */
    {
        LpRenderSettings s = base_settings();
        s.max_complexity = 100;
        LpRenderDecisionInputs in = plain_inputs();
        in.complexity = 500;
        check("updatePeriod: visually muted refreshes every 64 frames",
              lp_render_compute_update_period(&in, &s, 2, 5.0f, 1.0f, 2,
                                             1, 0, 0) == 64);
        in.complexity = 0;
        check("updatePeriod: invisible avatar refreshes every frame",
              lp_render_compute_update_period(&in, &s, 2, 5.0f, 1.0f, 2,
                                             0, 0, 0) == 1);
        check("updatePeriod: rank inside the budget refreshes every frame",
              lp_render_compute_update_period(&in, &s, 2, 5.0f, 1.0f, 2,
                                             1, 0, 0) == 1);
        check("updatePeriod: rank over 4x budget refreshes every 64",
              lp_render_compute_update_period(&in, &s, 49, 5.0f, 1.0f, 2,
                                             1, 0, 0) == 64);
        check("updatePeriod: cloud avatar (rezzed 0) refreshes every 64",
              lp_render_compute_update_period(&in, &s, 40, 5.0f, 1.0f, 0,
                                             1, 0, 0) == 64);
        check("updatePeriod: rank over 3x budget refreshes every 48",
              lp_render_compute_update_period(&in, &s, 40, 5.0f, 1.0f, 2,
                                             1, 0, 0) == 48);
        check("updatePeriod: rank over the budget refreshes every 32",
              lp_render_compute_update_period(&in, &s, 20, 5.0f, 1.0f, 2,
                                             1, 0, 0) == 32);
        check("updatePeriod NULL args return -1",
              lp_render_compute_update_period(nullptr, &s, 2, 5.0f, 1.0f,
                                             2, 1, 0, 0) == -1);
    }

    /* shouldNotifyRegion. */
    check("notify: reporting 0 -> 10 notifies",
          lp_render_should_notify_region(10, 0, 0, 0) == 1);
    check("notify: reporting 10 -> 0 notifies",
          lp_render_should_notify_region(0, 0, 10, 0) == 1);
    check("notify: reporting +15% notifies",
          lp_render_should_notify_region(115, 0, 100, 0) == 1);
    check("notify: reporting +5% does not notify",
          lp_render_should_notify_region(105, 0, 100, 0) == 0);
    check("notify: overlimit 0 -> 5 notifies",
          lp_render_should_notify_region(100, 5, 100, 0) == 1);
    check("notify: overlimit +5% does not notify",
          lp_render_should_notify_region(100, 105, 100, 100) == 0);

    /* Exceptions parse / serialize / settingFor. */
    {
        LpRenderExceptionEntry entries[8];
        std::memset(entries, 0, sizeof(entries));
        entries[0].setting = LP_VISUAL_MUTE_DO_NOT_RENDER;
        std::memcpy(entries[0].agent_id,
                    "22222222-2222-2222-2222-222222222222", 36);
        entries[0].agent_id[36] = '\0';
        entries[1].setting = LP_VISUAL_MUTE_ALWAYS_RENDER;
        std::memcpy(entries[1].agent_id,
                    "11111111-1111-1111-1111-111111111111", 36);
        entries[1].agent_id[36] = '\0';
        char text[512];
        check("exceptions serialize: empty list is the header line only",
              lp_render_exceptions_serialize(nullptr, 0, text,
                                             sizeof(text)) == 0 &&
                  std::strcmp(text,
                              "# linkpoint-render-exceptions v1\n") == 0);
        check("exceptions serialize: entries sort by UUID string",
              lp_render_exceptions_serialize(entries, 2, text,
                                             sizeof(text)) == 0 &&
                  std::strcmp(text,
                              "# linkpoint-render-exceptions v1\n"
                              "11111111-1111-1111-1111-111111111111 2\n"
                              "22222222-2222-2222-2222-222222222222 1\n") ==
                      0);
        LpRenderExceptionEntry parsed[8];
        size_t count = 0;
        check("exceptions parse: round-trip keeps both entries",
              lp_render_exceptions_parse(text, parsed, 8, &count) == 0 &&
                  count == 2);
        check("exceptions settingFor: 111... is ALWAYS_RENDER",
              lp_render_exceptions_setting_for(
                  parsed, count,
                  "11111111-1111-1111-1111-111111111111") ==
                  LP_VISUAL_MUTE_ALWAYS_RENDER);
        check("exceptions settingFor: absent id is NORMALLY",
              lp_render_exceptions_setting_for(
                  parsed, count,
                  "33333333-3333-3333-3333-333333333333") ==
                  LP_VISUAL_MUTE_NORMALLY);
        const char* messy =
            "# linkpoint-render-exceptions v1\n"
            "22222222-2222-2222-2222-222222222222 1\n"
            "not-a-uuid 1\n"
            "11111111-1111-1111-1111-111111111111 9\n"
            "11111111-1111-1111-1111-111111111111 2 extra\n"
            "11111111-1111-1111-1111-111111111111 2\n"
            "\n";
        count = 0;
        check("exceptions parse: bad lines are dropped, never fatal",
              lp_render_exceptions_parse(messy, parsed, 8, &count) == 0 &&
                  count == 2);
        const char* clear =
            "# linkpoint-render-exceptions v1\n"
            "11111111-1111-1111-1111-111111111111 2\n"
            "22222222-2222-2222-2222-222222222222 1\n"
            "11111111-1111-1111-1111-111111111111 0\n";
        count = 0;
        check("exceptions parse: NORMALLY removes the entry",
              lp_render_exceptions_parse(clear, parsed, 8, &count) == 0 &&
                  count == 1 &&
                  std::strcmp(parsed[0].agent_id,
                              "22222222-2222-2222-2222-222222222222") == 0);
        count = 99;
        check("exceptions parse: NULL text parses as empty",
              lp_render_exceptions_parse(nullptr, parsed, 8, &count) == 0 &&
                  count == 0);
        check("exceptions serialize NULL out is LP_INVALID_ARGUMENT",
              lp_render_exceptions_serialize(entries, 2, nullptr, 512) ==
                  LP_INVALID_ARGUMENT);
        char tiny[8] = "YYYYYYY";
        check("exceptions serialize too-small buffer is "
              "LP_INVALID_ARGUMENT",
              lp_render_exceptions_serialize(entries, 2, tiny,
                                             sizeof(tiny)) ==
                  LP_INVALID_ARGUMENT);
        check("exceptions parse NULL out is LP_INVALID_ARGUMENT",
              lp_render_exceptions_parse(text, nullptr, 8, &count) ==
                  LP_INVALID_ARGUMENT);
    }

    /* textureCost / bodyPartsCost / avatarComplexity. */
    check("textureCost: alpha-grad hardcodes 320",
          lp_render_texture_cost(LP_IMG_ALPHA_GRAD_ID, 256, 256) == 320);
    check("textureCost: alpha-grad-2d hardcodes 320",
          lp_render_texture_cost(LP_IMG_ALPHA_GRAD_2D_ID, 4, 256) == 320);
    check("textureCost: unknown 0x0 prices at 256",
          lp_render_texture_cost("11111111-1111-1111-1111-111111111111",
                                 0, 0) == 256);
    check("textureCost: 128x128 prices at 288",
          lp_render_texture_cost("11111111-1111-1111-1111-111111111111",
                                 128, 128) == 288);
    check("textureCost: 512x256 prices at 352",
          lp_render_texture_cost("11111111-1111-1111-1111-111111111111",
                                 512, 256) == 352);
    check("textureCost NULL id returns -1",
          lp_render_texture_cost(nullptr, 128, 128) == -1);
    check("bodyPartsCost: 3 slots, no skirt, is 600",
          lp_render_body_parts_cost(3, 0, 0) == 600);
    check("bodyPartsCost: skirt defined + worn adds 200",
          lp_render_body_parts_cost(3, 1, 1) == 800);
    check("bodyPartsCost: skirt defined but not worn adds nothing",
          lp_render_body_parts_cost(3, 1, 0) == 600);
    check("bodyPartsCost: negative argument returns -1",
          lp_render_body_parts_cost(-1, 0, 0) == -1);
    {
        const int32_t atts[2] = {100, 200};
        check("avatarComplexity: body + attachments totals 900",
              lp_render_avatar_complexity(600, atts, 2, 0) == 900);
        check("avatarComplexity: control-avatar component joins",
              lp_render_avatar_complexity(600, atts, 2, 1250) == 2150);
        check("avatarComplexity NULL attachments with count returns -1",
              lp_render_avatar_complexity(600, nullptr, 2, 0) == -1);
    }

    /* MeshCostData trio. */
    {
        float tris[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
        const int32_t no_high[4] = {1600, 3200, 6400, 0};
        check("meshCostTris: no high LOD is no cost data (0)",
              lp_render_mesh_cost_tris(no_high, tris) == 0);
        const int32_t sizes[4] = {1600, 3200, 6400, 12800};
        check("meshCostTris: LOD sizes become estTris",
              lp_render_mesh_cost_tris(sizes, tris) == 1 &&
                  nearf(tris[0], 76.0f) && nearf(tris[1], 176.0f) &&
                  nearf(tris[2], 376.0f) && nearf(tris[3], 776.0f));
        const int32_t sparse[4] = {0, 0, 6400, 12800};
        check("meshCostTris: missing LOD inherits the next-higher",
              lp_render_mesh_cost_tris(sparse, tris) == 1 &&
                  nearf(tris[0], 376.0f) && nearf(tris[1], 376.0f) &&
                  nearf(tris[2], 376.0f) && nearf(tris[3], 776.0f));
        const float flat[4] = {100.0f, 100.0f, 100.0f, 100.0f};
        check("radiusWeightedTris: equal LODs weight to the same count",
              nearf(lp_render_mesh_radius_weighted_tris(flat, 1.0f),
                    100.0f));
        lp_render_mesh_cost_tris(sizes, tris);
        check("radiusWeightedTris: r=1.0 golden 81.298",
              std::fabs(lp_render_mesh_radius_weighted_tris(tris, 1.0f) -
                        81.298f) < 0.05f);
        check("radiusWeightedTris: r=0.5 golden 77.325",
              std::fabs(lp_render_mesh_radius_weighted_tris(tris, 0.5f) -
                        77.325f) < 0.05f);
        check("estTrisStreaming: stepped LODs charge the high LOD only",
              nearf(lp_render_mesh_est_tris_streaming(tris), 776.0f));
        check("estTrisStreaming: flat LODs charge the 64-floor excess",
              nearf(lp_render_mesh_est_tris_streaming(flat), 208.0f));
        check("meshCostTris NULL args return -1",
              lp_render_mesh_cost_tris(nullptr, tris) == -1);
        check("radiusWeightedTris NULL tris returns -1.0f",
              nearf(lp_render_mesh_radius_weighted_tris(nullptr, 1.0f),
                    -1.0f));
        check("estTrisStreaming NULL tris returns -1.0f",
              nearf(lp_render_mesh_est_tris_streaming(nullptr), -1.0f));
    }

    /* Session verbs — all fail honestly against the stub. */
    {
        LpRenderSettings got;
        check("get_settings echoes viewer defaults + LP_NOT_LINKED",
              lp_render_get_settings(&got) == LP_NOT_LINKED &&
                  got.max_non_impostors == 12 &&
                  got.friends_always_full == 1 &&
                  got.others_mode == LP_RENDER_OTHERS_EVERYONE);
        check("get_settings NULL out is LP_INVALID_ARGUMENT",
              lp_render_get_settings(nullptr) == LP_INVALID_ARGUMENT);
        LpRenderSettings set = base_settings();
        check("set_settings is LP_NOT_LINKED",
              lp_render_set_settings(&set) == LP_NOT_LINKED);
        check("set_settings NULL is LP_INVALID_ARGUMENT",
              lp_render_set_settings(nullptr) == LP_INVALID_ARGUMENT);
        check("set_avatar_setting is LP_NOT_LINKED",
              lp_render_set_avatar_setting(
                  "11111111-1111-1111-1111-111111111111",
                  LP_VISUAL_MUTE_DO_NOT_RENDER) == LP_NOT_LINKED);
        check("set_avatar_setting NULL id is LP_INVALID_ARGUMENT",
              lp_render_set_avatar_setting(
                  nullptr, LP_VISUAL_MUTE_DO_NOT_RENDER) ==
                  LP_INVALID_ARGUMENT);
        check("clear_avatar_setting is LP_NOT_LINKED",
              lp_render_clear_avatar_setting(
                  "11111111-1111-1111-1111-111111111111") == LP_NOT_LINKED);
        check("clear_avatar_setting NULL id is LP_INVALID_ARGUMENT",
              lp_render_clear_avatar_setting(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("load_exceptions is LP_NOT_LINKED",
              lp_render_load_exceptions(
                  "# linkpoint-render-exceptions v1\n") == LP_NOT_LINKED);
        check("load_exceptions NULL text is LP_NOT_LINKED (empty load)",
              lp_render_load_exceptions(nullptr) == LP_NOT_LINKED);
        char text[512];
        check("exceptions_text echoes the empty form + LP_NOT_LINKED",
              lp_render_exceptions_text(text, sizeof(text)) ==
                      LP_NOT_LINKED &&
                  std::strcmp(text,
                              "# linkpoint-render-exceptions v1\n") == 0);
        check("exceptions_text NULL out is LP_INVALID_ARGUMENT",
              lp_render_exceptions_text(nullptr, sizeof(text)) ==
                  LP_INVALID_ARGUMENT);
        check("set_avatar_render_time is LP_NOT_LINKED",
              lp_render_set_avatar_render_time(
                  "11111111-1111-1111-1111-111111111111",
                  3.5f) == LP_NOT_LINKED);
        check("set_avatar_render_time NULL id is LP_INVALID_ARGUMENT",
              lp_render_set_avatar_render_time(nullptr, 3.5f) ==
                  LP_INVALID_ARGUMENT);
        check("recompute_avatar_complexity is LP_NOT_LINKED",
              lp_render_recompute_avatar_complexity() == LP_NOT_LINKED);
        check("decision_for returns -1 (unknown / base not linked)",
              lp_render_decision_for(
                  "11111111-1111-1111-1111-111111111111", 2) == -1);
        check("reported_complexity_for returns -1 (not reported)",
              lp_render_reported_complexity_for(
                  "11111111-1111-1111-1111-111111111111") == -1);
        LpRenderInfoRegionReport rep;
        check("info_region_report returns 1 with zeroed counts",
              lp_render_info_region_report(&rep) == 1 &&
                  rep.reporting_limit == 0 && rep.overlimit == 0);
        check("info_region_report NULL out returns -1",
              lp_render_info_region_report(nullptr) == -1);
        check("info_entries_count returns -1 (base not linked)",
              lp_render_info_entries_count() == -1);
        LpRenderInfoEntry entry;
        check("info_entry_at returns non-zero (base not linked)",
              lp_render_info_entry_at(0, &entry) != 0);
        check("info_loop_running is 0 (cap not offered / base not linked)",
              lp_render_info_loop_running() == 0);
        check("draw_distance_meters echoes the fresh Simplified far 64.0",
              nearf(lp_render_draw_distance_meters(), 64.0f));
    }

    std::printf("u57 render-others-as: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
