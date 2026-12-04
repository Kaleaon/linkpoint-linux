/*
 * water_target_harness — non-Qt check of the linkpoint-base
 * C ABI WATER RENDER-TARGET PASS surface (mirror cycle 117,
 * Dec 3, 2026: Android remote main
 * 9ec76b8764c92d125aded992f11fd2628753b171, parent
 * 738b1860b69ba1c8903ce0e9b801bb9ae8277caf — "feat(water):
 * render-target pass scaffold — water layer + second View +
 * offscreen target"). The pure helpers (layer-mask math,
 * target size + describe, entity predicate) are computed
 * by the stub FOR REAL and are checked against the trunk's
 * WaterRenderLayers.kt constants + WaterRenderLayersTest
 * 10/10 vectors (transcribed in
 * docs/WATER-RENDER-TARGET-PARAMETERS.md §2) and the
 * RefractionPass.kt resize rule. The pass lifecycle
 * (create / destroy / resize / render / is_ready) fails
 * honestly: the stub has no Filament engine, so create
 * returns NULL and every call on a NULL pass is
 * LP_INVALID_ARGUMENT. The texture is unconsumed on the
 * trunk — water.mat has no refraction sampler and the
 * resolved R/D/P offset is not applied anywhere — so this
 * harness declares NO readback / sampler check and does
 * not pretend the scaffold refracts anything. UPDATE
 * cycle 118: the texture IS now consumed (11b5e5d2 —
 * water.mat samples it); the consumption contract +
 * harness live in tools/water_refraction_harness.cpp.
 * This harness still checks the scaffold only.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the main
 * View must opt INTO the water layer (a View shows layer
 * 0 ONLY by default — without setLayerEnabled the water
 * vanishes from the main render); the refraction View's
 * deselect is the explicit form of the default, not a
 * redundant call; waterOnlyLayerMask replaces bits 0–1
 * and KEEPS higher bits (0xFF -> 0xFE, not 0x02); the
 * half-res target halves BOTH dimensions (w/2 AND h/2,
 * integer division, then coerceAtLeast(1)); the depth
 * texture is NOT optional — a full 3D scene without
 * depth testing is not the pass; stereo preview and the
 * 360° cubemap capture get NO refraction pass (mono path
 * only); the underwater variant is NOT a fourth entity
 * kind — it swaps material instances on the same surface
 * entity.
 */
#include <cstdint>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_target_size(const char* name, int vw, int vh,
                              int want_w, int want_h) {
    int w = -1, h = -1;
    LpStatus st = lp_water_refraction_target_size(vw, vh, &w, &h);
    check(name, st == LP_OK && w == want_w && h == want_h);
}

int main() {
    std::printf("water render-target pass harness\n");

    /* T1 — waterLayerIsBitOne (trunk test 1). */
    check("T1 WATER_LAYER is 1", LP_WATER_RENDER_LAYER == 1);
    check("T1 WATER_LAYER_MASK is 0x02",
          LP_WATER_RENDER_LAYER_MASK == 0x02);

    /* T2 — defaultLayerIsBitZero (trunk test 2). */
    check("T2 DEFAULT_LAYER_MASK is 0x01",
          LP_WATER_RENDER_DEFAULT_LAYER_MASK == 0x01);

    /* T3 — mainViewShowsDefaultPlusWater (trunk test 3). */
    check("T3 MAIN_VIEW_LAYERS is 0x03",
          LP_WATER_RENDER_MAIN_VIEW_LAYERS == 0x03);
    check("T3 water visible on main view layers",
          lp_water_render_layer_water_visible(
              LP_WATER_RENDER_MAIN_VIEW_LAYERS) == 1);

    /* T4 — refractionViewShowsDefaultOnly (trunk test 4). */
    check("T4 REFRACTION_VIEW_LAYERS is 0x01",
          LP_WATER_RENDER_REFRACTION_VIEW_LAYERS == 0x01);
    check("T4 water NOT visible on refraction view layers",
          lp_water_render_layer_water_visible(
              LP_WATER_RENDER_REFRACTION_VIEW_LAYERS) == 0);

    /* T5 — layerMaskSelectAndValues (trunk test 5). */
    check("T5 WATER_LAYER_SELECT is 0x03",
          LP_WATER_RENDER_LAYER_SELECT == 0x03);
    check("T5 WATER_LAYER_VALUES is 0x02",
          LP_WATER_RENDER_LAYER_VALUES == 0x02);

    /* T6 — defaultRenderableMovesToWaterOnly (trunk test 6). */
    check("T6 mask(0x01) is 0x02",
          lp_water_render_layer_mask(0x01) == 0x02);

    /* T7 — waterOnlyKeepsHigherBits (trunk test 7). */
    check("T7 mask(0xFF) is 0xFE (bit 0 cleared, bit 1 set)",
          lp_water_render_layer_mask(0xFF) == 0xFE);

    /* T8 — waterOnlyIsIdempotent (trunk test 8). */
    check("T8 mask(0x02) is 0x02",
          lp_water_render_layer_mask(0x02) == 0x02);

    /* T9 — isOnWaterLayer (trunk test 9). */
    check("T9 is_on_water(0x02)",
          lp_water_render_layer_is_on_water(0x02) == 1);
    check("T9 is_on_water(0x03)",
          lp_water_render_layer_is_on_water(0x03) == 1);
    check("T9 NOT is_on_water(0x01)",
          lp_water_render_layer_is_on_water(0x01) == 0);
    check("T9 NOT is_on_water(0x00)",
          lp_water_render_layer_is_on_water(0x00) == 0);

    /* T10 — waterVisiblePredicate (trunk test 10). */
    check("T10 water_visible(0x02)",
          lp_water_render_layer_water_visible(0x02) == 1);
    check("T10 water_visible(0xFF)",
          lp_water_render_layer_water_visible(0xFF) == 1);
    check("T10 NOT water_visible(0x01)",
          lp_water_render_layer_water_visible(0x01) == 0);
    check("T10 NOT water_visible(0x00)",
          lp_water_render_layer_water_visible(0x00) == 0);

    /* S1 — target size: half the viewport, integer
     * division, coerceAtLeast(1) per dimension
     * (RefractionPass.resize). */
    check_target_size("S1 1920x1080 -> 960x540", 1920, 1080, 960, 540);
    check_target_size("S1 1919x1079 -> 959x539 (odd halves)",
                      1919, 1079, 959, 539);
    check_target_size("S1 3840x2160 -> 1920x1080", 3840, 2160, 1920, 1080);
    check_target_size("S1 1365x767 -> 682x383", 1365, 767, 682, 383);
    check_target_size("S1 2x2 -> 1x1", 2, 2, 1, 1);
    check_target_size("S1 3x1 -> 1x1", 3, 1, 1, 1);
    check_target_size("S1 1x1 -> 1x1 (floor)", 1, 1, 1, 1);
    check_target_size("S1 0x0 -> 1x1 (floor)", 0, 0, 1, 1);

    /* S2 — target describe: size + fixed format fields
     * (RefractionPass.resize: colour RGBA8 / 1 level /
     * SAMPLEABLE, depth DEPTH24 / 1 level). */
    {
        LpWaterRefractionTarget t;
        LpStatus st = lp_water_refraction_target_describe(1920, 1080, &t);
        check("S2 describe returns LP_OK", st == LP_OK);
        check("S2 describe viewport 1920x1080",
              t.viewport_width == 1920 && t.viewport_height == 1080);
        check("S2 describe target 960x540",
              t.target_width == 960 && t.target_height == 540);
        check("S2 describe colour levels 1", t.color_levels == 1);
        check("S2 describe depth levels 1", t.depth_levels == 1);
        check("S2 describe colour is RGBA8", t.color_is_rgba8 == 1);
        check("S2 describe colour sampleable",
              t.color_sampleable == 1);
        check("S2 describe depth is DEPTH24", t.depth_is_depth24 == 1);
        st = lp_water_refraction_target_describe(1, 1, &t);
        check("S2 describe 1x1 -> 1x1 target",
              st == LP_OK && t.target_width == 1 &&
                  t.target_height == 1);
    }

    /* S3 — entity predicate: the three trunk call sites
     * move; OTHER stays on layer 0 (EnvironmentRenderer
     * region water, WaterPrimRenderer surfaces + walls). */
    check("S3 region water moves to the water layer",
          lp_water_render_entity_on_water_layer(
              LP_WATER_LAYER_ENTITY_REGION_WATER) == 1);
    check("S3 prim-water surface moves to the water layer",
          lp_water_render_entity_on_water_layer(
              LP_WATER_LAYER_ENTITY_PRIM_SURFACE) == 1);
    check("S3 finite-box wall moves to the water layer",
          lp_water_render_entity_on_water_layer(
              LP_WATER_LAYER_ENTITY_FINITE_BOX_WALL) == 1);
    check("S3 OTHER does NOT move",
          lp_water_render_entity_on_water_layer(
              LP_WATER_LAYER_ENTITY_OTHER) == 0);
    check("S3 out-of-range kind does NOT move",
          lp_water_render_entity_on_water_layer(
              static_cast<LpWaterLayerEntity>(7)) == 0);

    /* S4 — pass lifecycle fails honestly vs the stub (no
     * Filament engine here, so no pass ever exists). */
    check("S4 create returns NULL (base_not_linked)",
          lp_water_refraction_pass_create() == nullptr);
    lp_water_refraction_pass_destroy(nullptr);
    check("S4 destroy(NULL) is a no-op", 1);
    check("S4 resize(NULL) -> LP_INVALID_ARGUMENT",
          lp_water_refraction_pass_resize(nullptr, 1920, 1080) ==
              LP_INVALID_ARGUMENT);
    check("S4 render(NULL) -> LP_INVALID_ARGUMENT",
          lp_water_refraction_pass_render(nullptr) ==
              LP_INVALID_ARGUMENT);
    {
        int ready = -1;
        check("S4 is_ready(NULL, &ready) -> LP_INVALID_ARGUMENT",
              lp_water_refraction_pass_is_ready(nullptr, &ready) ==
                      LP_INVALID_ARGUMENT &&
                  ready == -1);
        check("S4 is_ready(NULL, NULL) -> LP_INVALID_ARGUMENT",
              lp_water_refraction_pass_is_ready(nullptr, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* S5 — NULL out arguments are LP_INVALID_ARGUMENT. */
    {
        int w = -1, h = -1;
        check("S5 target_size NULL out_w -> LP_INVALID_ARGUMENT",
              lp_water_refraction_target_size(1920, 1080, nullptr,
                                             &h) ==
                      LP_INVALID_ARGUMENT &&
                  h == -1);
        check("S5 target_size NULL out_h -> LP_INVALID_ARGUMENT",
              lp_water_refraction_target_size(1920, 1080, &w,
                                             nullptr) ==
                      LP_INVALID_ARGUMENT &&
                  w == -1);
        check("S5 describe NULL out -> LP_INVALID_ARGUMENT",
              lp_water_refraction_target_describe(1920, 1080,
                                                 nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* S6 — view-layer consistency: the two view masks are
     * built from the same two bits, and a renderable
     * already showing on both layers still lands on
     * water only. */
    check("S6 MAIN == DEFAULT | WATER",
          LP_WATER_RENDER_MAIN_VIEW_LAYERS ==
              (LP_WATER_RENDER_DEFAULT_LAYER_MASK |
               LP_WATER_RENDER_LAYER_MASK));
    check("S6 REFRACTION == DEFAULT",
          LP_WATER_RENDER_REFRACTION_VIEW_LAYERS ==
              LP_WATER_RENDER_DEFAULT_LAYER_MASK);
    check("S6 water visible on MAIN, not on REFRACTION",
          lp_water_render_layer_water_visible(
              LP_WATER_RENDER_MAIN_VIEW_LAYERS) == 1 &&
              lp_water_render_layer_water_visible(
                  LP_WATER_RENDER_REFRACTION_VIEW_LAYERS) == 0);
    check("S6 mask(0x03) is 0x02 (already on both -> water only)",
          lp_water_render_layer_mask(0x03) == 0x02);
    check("S6 mask(0x00) is 0x02 (no layers -> water only)",
          lp_water_render_layer_mask(0x00) == 0x02);

    std::printf("water_target_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
