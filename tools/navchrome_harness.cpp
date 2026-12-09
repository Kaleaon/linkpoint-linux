/*
 * navchrome_harness — non-Qt check of the mirror-cycle-348
 * 4-new-packs NavChrome contract (Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * the six SHA-1-verified blobs fetched fresh this cycle via the
 * GitHub API (git blob sha recomputed locally, all MATCH):
 *  ThemedToolChrome.kt head f86fefbb (43,596 B, 890 lines) vs
 *    parent 73948cd1 (37,241 B);
 *  WorldChatBar.kt head dabd1dbf (31,681 B, 741 lines) vs
 *    parent 8550bd0d (30,748 B);
 *  AdaptiveSplitCockpit.kt head d4f62ae9 (5,225 B) vs parent
 *    9235ad27 (5,096 B).
 * The Android parity spec (mirror-navchrome-parity-spec.md)
 * does NOT exist — this harness pins the diff text directly.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Enum completion (D-C348-1): cycle 337's LpLayoutNavChrome
 *    omitted ORBITAL_HUD and COMPACT_DOCK; they are appended
 *    as 11 and 12, existing values 0..10 untouched.
 *  - ThemedToolPanel tables, complete for all 12 chromes:
 *    shape (TOP_PIVOT rectangle; LCARS 24/10/24/10; TERMINAL/
 *    PIP_BOY/EDITORIAL 2; LEFT_RAIL/STARGATE 6; ORBITAL/
 *    LIQUID/M3/BOTTOM_DOCK pack.cornerLarge; COMPACT_DOCK
 *    pack.cornerMedium), container (LCARS black 0.94; TERMINAL/
 *    PIP_BOY background 0.95; STARGATE surfaceContainerLow
 *    0.95; TOP_PIVOT surface 0.97; ORBITAL high 0.89; LIQUID
 *    high 0.85; M3 high 0.96; COMPACT container 0.94;
 *    BOTTOM_DOCK high 0.92), border (PIP_BOY 1.5 accent 0.85;
 *    STARGATE 1.25 accent 0.65; LIQUID 1.0 onSurface 0.24; M3
 *    1.0 outlineVariant 0.5; LCARS/TOP_PIVOT null), elevation
 *    (BOTTOM_DOCK/ORBITAL/LIQUID/M3 tonal 6, shadow 8).
 *  - Panel header colours (panelHeaderColors): LCARS bg IS the
 *    accent, opaque; TERMINAL/PIP_BOY blend background 0.14,
 *    fg accent; STARGATE blend surfaceContainerLow 0.14, fg
 *    accent; ORBITAL/LIQUID blend surfaceContainerHigh 0.10,
 *    fg onSurface; M3/BOTTOM_DOCK/TOP_PIVOT/LEFT_RAIL/
 *    EDITORIAL/COMPACT no blend, fg onSurface.
 *  - Panel bodies (9 layouts, exhaustive): PIP_BOY strip 2 dp;
 *    STARGATE chevron band (padding 12/6/8/6, chevron 14x6 r2,
 *    title letter-spacing 1.4 sp, divider 1.25 dp @ 0.55,
 *    content 12 dp / 8 dp); M3 accent bar 4x22 dp + 10 dp
 *    spacer + Bold title; close 48 dp min, icon 18 dp.
 *  - HUD chip tables, complete for all 12 chromes: shape
 *    (TOP_PIVOT rectangle; LCARS/ORBITAL/BOTTOM_DOCK/LIQUID/M3
 *    999 pill; TERMINAL/PIP_BOY 2; LEFT_RAIL/EDITORIAL/
 *    STARGATE 4; COMPACT 8), colours (active = accent opaque;
 *    inactive LCARS accent-on-black, TERMINAL/PIP_BOY
 *    accent-on-background, STARGATE onSurface-on-low, else
 *    onSurface-on-high), bg (LCARS black 0.85; TERMINAL/
 *    PIP_BOY background 0.88; STARGATE low 0.88; LIQUID high
 *    0.78; ORBITAL high 0.82; else high 0.86), border
 *    (TOP_PIVOT null; LCARS 1.5 accent always; PIP_BOY 1.5,
 *    inactive accent 0.55; LIQUID 1.0, inactive onSurface
 *    0.22; STARGATE 1.25; COMPACT 0.75).
 *  - WorldChatBar tables, complete for all 12 chromes: bar
 *    shape (LCARS 20/10/20/10; ORBITAL/LIQUID 999 pill;
 *    M3/BOTTOM_DOCK cornerLarge; COMPACT cornerMedium),
 *    feed shape (LCARS 16/8/8/8; LIQUID 24; M3 20; else
 *    cornerMedium), container (LCARS black 0.88; TERMINAL/
 *    PIP_BOY background 0.92; STARGATE low 0.92; LIQUID high
 *    0.80; ORBITAL/M3 high 0.90; else container 0.90),
 *    border (TERMINAL/PIP_BOY 1.25, unfocused primary 0.65;
 *    STARGATE 1.25, unfocused primary 0.55; LCARS 1.5,
 *    unfocused secondary 0.7; LIQUID 1.0, unfocused
 *    onSurface 0.24; ORBITAL/M3 1.0, unfocused primary 0.45;
 *    else 1.0, unfocused outlineVariant 0.75; focused is the
 *    full colour, alpha 1.0), elevation (BOTTOM_DOCK/ORBITAL
 *    tonal 4 dp ONLY — LIQUID/M3 are NOT elevated here,
 *    D-C348-6).
 *  - AdaptiveSplitCockpit headerBg role: LCARS surface;
 *    TERMINAL/PIP_BOY background; ORBITAL/LIQUID/M3 high;
 *    STARGATE low; else low.
 *  - NO 680 dp max width (D-C348-5): grep finds no "680" in
 *    either WorldChatBar blob; no max-width symbol exists.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    NavChrome is chrome/geometry; no dispatch symbol is
 *    declared or touched; fwd and turn stay SEPARATE
 *    parameters in lp_movement_dispatch, and the
 *    style-toggle NEUTRAL reset (D-C347-3) is a contract
 *    rule on every style-change path.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are NO counted session verbs in this section:
 * NavChrome is pure geometry, no base session call exists.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>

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

static void check_int(const char* name, long long got, long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n", got);
        std::printf("      want: %lld\n", want);
        failures++;
    }
}

static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-5f && d < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_corners(const char* name, const LpNavChromeCorners& got,
                          int32_t rect, float ts, float te, float bs,
                          float be) {
    checks++;
    const int ok = got.is_rectangle == rect &&
                   (rect != 0 || (std::fabs(got.top_start_dp - ts) < 1e-5f &&
                                  std::fabs(got.top_end_dp - te) < 1e-5f &&
                                  std::fabs(got.bottom_start_dp - bs) < 1e-5f &&
                                  std::fabs(got.bottom_end_dp - be) < 1e-5f));
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  rect=%d %.2f/%.2f/%.2f/%.2f\n",
                    (int)got.is_rectangle, (double)got.top_start_dp,
                    (double)got.top_end_dp, (double)got.bottom_start_dp,
                    (double)got.bottom_end_dp);
        std::printf("      want: rect=%d %.2f/%.2f/%.2f/%.2f\n", (int)rect,
                    (double)ts, (double)te, (double)bs, (double)be);
        failures++;
    }
}

static void check_container(const char* name,
                            const LpNavChromeContainer& got,
                            LpNavChromeColorRole role, float alpha) {
    checks++;
    const int ok = got.role == role &&
                   std::fabs(got.alpha - alpha) < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  role=%d alpha=%f\n", (int)got.role,
                    (double)got.alpha);
        std::printf("      want: role=%d alpha=%f\n", (int)role,
                    (double)alpha);
        failures++;
    }
}

static void check_border(const char* name, const LpNavChromeBorder& got,
                         int32_t present, float width,
                         LpNavChromeColorRole role, float alpha) {
    checks++;
    const int ok = got.present == present &&
                   (present == 0 || (std::fabs(got.width_dp - width) < 1e-5f &&
                                     got.color_role == role &&
                                     std::fabs(got.color_alpha - alpha) < 1e-5f));
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  present=%d width=%f role=%d alpha=%f\n",
                    (int)got.present, (double)got.width_dp,
                    (int)got.color_role, (double)got.color_alpha);
        std::printf("      want: present=%d width=%f role=%d alpha=%f\n",
                    (int)present, (double)width, (int)role, (double)alpha);
        failures++;
    }
}

static void check_header(const char* name, const LpNavChromeHeader& got,
                         LpNavChromeColorRole bg, float blend,
                         LpNavChromeColorRole fg, int32_t opaque) {
    checks++;
    const int ok = got.bg_role == bg &&
                   std::fabs(got.blend_fraction - blend) < 1e-5f &&
                   got.fg_role == fg &&
                   got.bg_is_accent_opaque == opaque;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  bg=%d blend=%f fg=%d opaque=%d\n",
                    (int)got.bg_role, (double)got.blend_fraction,
                    (int)got.fg_role, (int)got.bg_is_accent_opaque);
        std::printf("      want: bg=%d blend=%f fg=%d opaque=%d\n", (int)bg,
                    (double)blend, (int)fg, (int)opaque);
        failures++;
    }
}

static void check_chip_colors(const char* name,
                              const LpNavChromeChipColors& got,
                              LpNavChromeColorRole fg,
                              LpNavChromeColorRole bg, int32_t opaque) {
    checks++;
    const int ok = got.fg_role == fg && got.bg_role == bg &&
                   got.bg_is_accent_opaque == opaque;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  fg=%d bg=%d opaque=%d\n", (int)got.fg_role,
                    (int)got.bg_role, (int)got.bg_is_accent_opaque);
        std::printf("      want: fg=%d bg=%d opaque=%d\n", (int)fg, (int)bg,
                    (int)opaque);
        failures++;
    }
}

/* Android NavChrome order (LayoutPacks.kt). Pack corners used
 * for the pack-relative expectations: Polished 16/22. */
static const LpLayoutNavChrome kChromes[12] = {
    LP_NAV_CHROME_BOTTOM_DOCK,
    LP_NAV_CHROME_BOTTOM_TERMINAL,
    LP_NAV_CHROME_LCARS_SPLIT_FRAME,
    LP_NAV_CHROME_TOP_PIVOT,
    LP_NAV_CHROME_LEFT_RAIL,
    LP_NAV_CHROME_BOTTOM_EDITORIAL,
    LP_NAV_CHROME_ORBITAL_HUD,
    LP_NAV_CHROME_COMPACT_DOCK,
    LP_NAV_CHROME_PIP_BOY,
    LP_NAV_CHROME_STARGATE_COMMAND,
    LP_NAV_CHROME_LIQUID_GLASS,
    LP_NAV_CHROME_M3_EXPRESSIVE,
};
static const char* kNames[12] = {
    "BOTTOM_DOCK", "BOTTOM_TERMINAL", "LCARS_SPLIT_FRAME", "TOP_PIVOT",
    "LEFT_RAIL", "BOTTOM_EDITORIAL", "ORBITAL_HUD", "COMPACT_DOCK",
    "PIP_BOY", "STARGATE_COMMAND", "LIQUID_GLASS", "M3_EXPRESSIVE",
};
static const float kMedium = 16.0f;
static const float kLarge = 22.0f;

int main() {
    std::printf("navchrome harness — C348 4-new-packs NavChrome vs stub\n");

    /* ---- Enum completion (D-C348-1) ---- */
    check_int("enum: ORBITAL_HUD is 11",
              (long long)LP_NAV_CHROME_ORBITAL_HUD, 11);
    check_int("enum: COMPACT_DOCK is 12",
              (long long)LP_NAV_CHROME_COMPACT_DOCK, 12);
    check_int("enum: BOTTOM_DOCK still 1",
              (long long)LP_NAV_CHROME_BOTTOM_DOCK, 1);
    check_int("enum: PIP_BOY still 7",
              (long long)LP_NAV_CHROME_PIP_BOY, 7);
    check_int("enum: M3_EXPRESSIVE still 10",
              (long long)LP_NAV_CHROME_M3_EXPRESSIVE, 10);
    check_int("enum: NONE still 0",
              (long long)LP_NAV_CHROME_NONE, 0);
    check_int("define: LP_NAV_CHROME_ANDROID_COUNT is 12",
              (long long)LP_NAV_CHROME_ANDROID_COUNT, 12);

    /* ---- Geometry constants ---- */
    check_float("const: panel tonal elevation 6 dp",
                LP_NAV_CHROME_PANEL_TONAL_ELEVATION_DP, 6.0f);
    check_float("const: panel shadow elevation 8 dp",
                LP_NAV_CHROME_PANEL_SHADOW_ELEVATION_DP, 8.0f);
    check_float("const: chat tonal elevation 4 dp",
                LP_NAV_CHROME_CHAT_TONAL_ELEVATION_DP, 4.0f);
    check_float("const: pill radius 999 dp",
                LP_NAV_CHROME_PILL_RADIUS_DP, 999.0f);
    check_float("const: stargate band pad start 12 dp",
                LP_NAV_CHROME_STARGATE_BAND_PAD_START_DP, 12.0f);
    check_float("const: stargate band pad end 6 dp",
                LP_NAV_CHROME_STARGATE_BAND_PAD_END_DP, 6.0f);
    check_float("const: stargate band pad top 8 dp",
                LP_NAV_CHROME_STARGATE_BAND_PAD_TOP_DP, 8.0f);
    check_float("const: stargate band pad bottom 6 dp",
                LP_NAV_CHROME_STARGATE_BAND_PAD_BOTTOM_DP, 6.0f);
    check_float("const: stargate band item spacing 8 dp",
                LP_NAV_CHROME_STARGATE_BAND_ITEM_SPACING_DP, 8.0f);
    check_float("const: stargate chevron 14 dp wide",
                LP_NAV_CHROME_STARGATE_CHEVRON_WIDTH_DP, 14.0f);
    check_float("const: stargate chevron 6 dp high",
                LP_NAV_CHROME_STARGATE_CHEVRON_HEIGHT_DP, 6.0f);
    check_float("const: stargate chevron corner 2 dp",
                LP_NAV_CHROME_STARGATE_CHEVRON_CORNER_DP, 2.0f);
    check_float("const: stargate title letter-spacing 1.4 sp",
                LP_NAV_CHROME_STARGATE_TITLE_LETTER_SPACING_SP, 1.4f);
    check_float("const: stargate divider 1.25 dp",
                LP_NAV_CHROME_STARGATE_DIVIDER_THICKNESS_DP, 1.25f);
    check_float("const: stargate divider alpha 0.55",
                LP_NAV_CHROME_STARGATE_DIVIDER_ALPHA, 0.55f);
    check_float("const: stargate band bg alpha 0.14",
                LP_NAV_CHROME_STARGATE_BAND_BG_ALPHA, 0.14f);
    check_float("const: stargate content pad 12 dp",
                LP_NAV_CHROME_STARGATE_CONTENT_PAD_DP, 12.0f);
    check_float("const: stargate content spacing 8 dp",
                LP_NAV_CHROME_STARGATE_CONTENT_SPACING_DP, 8.0f);
    check_float("const: pip-boy strip 2 dp",
                LP_NAV_CHROME_PIP_BOY_STRIP_HEIGHT_DP, 2.0f);
    check_float("const: M3 accent bar 4 dp wide",
                LP_NAV_CHROME_M3_ACCENT_BAR_WIDTH_DP, 4.0f);
    check_float("const: M3 accent bar 22 dp high",
                LP_NAV_CHROME_M3_ACCENT_BAR_HEIGHT_DP, 22.0f);
    check_float("const: M3 accent bar spacer 10 dp",
                LP_NAV_CHROME_M3_ACCENT_BAR_SPACER_DP, 10.0f);
    check_float("const: panel close min 48 dp",
                LP_NAV_CHROME_PANEL_CLOSE_MIN_DP, 48.0f);
    check_float("const: panel close icon 18 dp",
                LP_NAV_CHROME_PANEL_CLOSE_ICON_DP, 18.0f);
    check_float("const: chat column spacing 6 dp",
                LP_NAV_CHROME_CHAT_COLUMN_SPACING_DP, 6.0f);
    check_float("const: chat row pad h 4 dp",
                LP_NAV_CHROME_CHAT_ROW_PAD_H_DP, 4.0f);
    check_float("const: chat row pad v 2 dp",
                LP_NAV_CHROME_CHAT_ROW_PAD_V_DP, 2.0f);
    check_float("const: chat row spacing 2 dp",
                LP_NAV_CHROME_CHAT_ROW_SPACING_DP, 2.0f);
    check_float("const: split header pad h 8 dp",
                LP_NAV_CHROME_SPLIT_HEADER_PAD_H_DP, 8.0f);
    check_float("const: split header pad v 6 dp",
                LP_NAV_CHROME_SPLIT_HEADER_PAD_V_DP, 6.0f);
    check_float("const: split tab spacing 6 dp",
                LP_NAV_CHROME_SPLIT_TAB_SPACING_DP, 6.0f);

    /* ---- Panel shape (all 12) ---- */
    /* Expected corners in kChromes order: {rect, ts, te, bs, be}. */
    static const struct { int rect; float ts, te, bs, be; } kPanelShape[12] = {
        {0, 22, 22, 22, 22},  /* BOTTOM_DOCK: cornerLarge */
        {0, 2, 2, 2, 2},      /* BOTTOM_TERMINAL */
        {0, 24, 10, 24, 10},  /* LCARS_SPLIT_FRAME */
        {1, 0, 0, 0, 0},      /* TOP_PIVOT: Rectangle */
        {0, 6, 6, 6, 6},      /* LEFT_RAIL */
        {0, 2, 2, 2, 2},      /* BOTTOM_EDITORIAL */
        {0, 22, 22, 22, 22},  /* ORBITAL_HUD: cornerLarge */
        {0, 16, 16, 16, 16},  /* COMPACT_DOCK: cornerMedium */
        {0, 2, 2, 2, 2},      /* PIP_BOY */
        {0, 6, 6, 6, 6},      /* STARGATE_COMMAND */
        {0, 22, 22, 22, 22},  /* LIQUID_GLASS: cornerLarge */
        {0, 22, 22, 22, 22},  /* M3_EXPRESSIVE: cornerLarge */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeCorners got{};
        char name[96];
        std::snprintf(name, sizeof(name), "panel shape: %s", kNames[i]);
        check_status(name, lp_nav_chrome_panel_shape(
                               kChromes[i], kMedium, kLarge, &got),
                     LP_OK);
        check_corners(name, got, kPanelShape[i].rect, kPanelShape[i].ts,
                      kPanelShape[i].te, kPanelShape[i].bs,
                      kPanelShape[i].be);
    }

    /* ---- Panel container (all 12) ---- */
    static const struct { LpNavChromeColorRole role; float alpha; }
    kPanelContainer[12] = {
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.92f}, /* BOTTOM_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.95f},             /* BOTTOM_TERMINAL */
        {LP_NAV_COLOR_BLACK, 0.94f},                  /* LCARS */
        {LP_NAV_COLOR_SURFACE, 0.97f},                /* TOP_PIVOT */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.96f},       /* LEFT_RAIL: else */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.96f},       /* BOTTOM_EDITORIAL */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.89f},  /* ORBITAL_HUD */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.94f},       /* COMPACT_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.95f},             /* PIP_BOY */
        {LP_NAV_COLOR_SURFACE_CONTAINER_LOW, 0.95f},   /* STARGATE */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.85f},  /* LIQUID_GLASS */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.96f},  /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeContainer got{};
        char name[96];
        std::snprintf(name, sizeof(name), "panel container: %s", kNames[i]);
        check_status(name, lp_nav_chrome_panel_container(kChromes[i], &got),
                     LP_OK);
        check_container(name, got, kPanelContainer[i].role,
                        kPanelContainer[i].alpha);
    }

    /* ---- Panel border (all 12) ---- */
    static const struct {
        int present; float width; LpNavChromeColorRole role; float alpha;
    } kPanelBorder[12] = {
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.55f}, /* BOTTOM_DOCK */
        {1, 1.0f, LP_NAV_COLOR_ACCENT, 0.7f},           /* BOTTOM_TERMINAL */
        {0, 0.0f, LP_NAV_COLOR_BLACK, 0.0f},            /* LCARS: null */
        {0, 0.0f, LP_NAV_COLOR_BLACK, 0.0f},            /* TOP_PIVOT: null */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* LEFT_RAIL */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* BOTTOM_EDITORIAL */
        {1, 1.0f, LP_NAV_COLOR_ACCENT, 0.48f},          /* ORBITAL_HUD */
        {1, 0.75f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.65f},/* COMPACT_DOCK */
        {1, 1.5f, LP_NAV_COLOR_ACCENT, 0.85f},          /* PIP_BOY */
        {1, 1.25f, LP_NAV_COLOR_ACCENT, 0.65f},         /* STARGATE */
        {1, 1.0f, LP_NAV_COLOR_ON_SURFACE, 0.24f},      /* LIQUID_GLASS */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.5f},  /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeBorder got{};
        char name[96];
        std::snprintf(name, sizeof(name), "panel border: %s", kNames[i]);
        check_status(name, lp_nav_chrome_panel_border(kChromes[i], &got),
                     LP_OK);
        check_border(name, got, kPanelBorder[i].present,
                     kPanelBorder[i].width, kPanelBorder[i].role,
                     kPanelBorder[i].alpha);
    }

    /* ---- Panel elevation (all 12) ---- */
    static const int kPanelElevated[12] = {
        1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1,
    };
    for (int i = 0; i < 12; i++) {
        char name[96];
        std::snprintf(name, sizeof(name), "panel elevated: %s", kNames[i]);
        check_int(name, lp_nav_chrome_panel_elevated(kChromes[i]),
                  kPanelElevated[i]);
    }

    /* ---- Panel layout (all 12) + strip/bar/bold flags ---- */
    static const LpToolPanelLayout kPanelLayout[12] = {
        LP_TOOL_PANEL_LAYOUT_DOCK_CARD,         /* BOTTOM_DOCK */
        LP_TOOL_PANEL_LAYOUT_TERMINAL_COLUMN,   /* BOTTOM_TERMINAL */
        LP_TOOL_PANEL_LAYOUT_LCARS_ELBOW,       /* LCARS */
        LP_TOOL_PANEL_LAYOUT_TOP_PIVOT,         /* TOP_PIVOT */
        LP_TOOL_PANEL_LAYOUT_LEFT_RAIL,         /* LEFT_RAIL */
        LP_TOOL_PANEL_LAYOUT_BOTTOM_EDITORIAL,  /* BOTTOM_EDITORIAL */
        LP_TOOL_PANEL_LAYOUT_ORBITAL_HUD,       /* ORBITAL_HUD */
        LP_TOOL_PANEL_LAYOUT_COMPACT_DOCK,      /* COMPACT_DOCK */
        LP_TOOL_PANEL_LAYOUT_TERMINAL_COLUMN,   /* PIP_BOY */
        LP_TOOL_PANEL_LAYOUT_STARGATE_BAND,     /* STARGATE */
        LP_TOOL_PANEL_LAYOUT_DOCK_CARD,         /* LIQUID_GLASS */
        LP_TOOL_PANEL_LAYOUT_DOCK_CARD,         /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpToolPanelLayout got = LP_TOOL_PANEL_LAYOUT_LCARS_ELBOW;
        char name[96];
        std::snprintf(name, sizeof(name), "panel layout: %s", kNames[i]);
        check_status(name, lp_nav_chrome_panel_layout(kChromes[i], &got),
                     LP_OK);
        check_int(name, (long long)got, (long long)kPanelLayout[i]);
    }
    check_int("panel accent strip: PIP_BOY only",
              lp_nav_chrome_panel_accent_strip(LP_NAV_CHROME_PIP_BOY), 1);
    check_int("panel accent strip: BOTTOM_TERMINAL has none",
              lp_nav_chrome_panel_accent_strip(
                  LP_NAV_CHROME_BOTTOM_TERMINAL),
              0);
    check_int("panel accent strip: STARGATE has none",
              lp_nav_chrome_panel_accent_strip(
                  LP_NAV_CHROME_STARGATE_COMMAND),
              0);
    check_int("panel accent bar: M3_EXPRESSIVE only",
              lp_nav_chrome_panel_accent_bar(LP_NAV_CHROME_M3_EXPRESSIVE),
              1);
    check_int("panel accent bar: BOTTOM_DOCK has none",
              lp_nav_chrome_panel_accent_bar(LP_NAV_CHROME_BOTTOM_DOCK), 0);
    check_int("panel accent bar: LIQUID_GLASS has none",
              lp_nav_chrome_panel_accent_bar(LP_NAV_CHROME_LIQUID_GLASS),
              0);
    check_int("panel title bold: M3_EXPRESSIVE only",
              lp_nav_chrome_panel_title_bold(LP_NAV_CHROME_M3_EXPRESSIVE),
              1);
    check_int("panel title bold: BOTTOM_DOCK regular",
              lp_nav_chrome_panel_title_bold(LP_NAV_CHROME_BOTTOM_DOCK), 0);

    /* ---- Panel header colours (all 12) ---- */
    static const struct {
        LpNavChromeColorRole bg; float blend;
        LpNavChromeColorRole fg; int opaque;
    } kPanelHeader[12] = {
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.0f,
         LP_NAV_COLOR_ON_SURFACE, 0},   /* BOTTOM_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.14f, LP_NAV_COLOR_ACCENT, 0},
        /* BOTTOM_TERMINAL */
        {LP_NAV_COLOR_ACCENT, 0.0f, LP_NAV_COLOR_ACCENT, 1}, /* LCARS */
        {LP_NAV_COLOR_SURFACE, 0.0f, LP_NAV_COLOR_ON_SURFACE, 0},
        /* TOP_PIVOT */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.0f, LP_NAV_COLOR_ON_SURFACE, 0},
        /* LEFT_RAIL */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.0f, LP_NAV_COLOR_ON_SURFACE, 0},
        /* BOTTOM_EDITORIAL */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.10f,
         LP_NAV_COLOR_ON_SURFACE, 0},   /* ORBITAL_HUD */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.0f, LP_NAV_COLOR_ON_SURFACE, 0},
        /* COMPACT_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.14f, LP_NAV_COLOR_ACCENT, 0},
        /* PIP_BOY */
        {LP_NAV_COLOR_SURFACE_CONTAINER_LOW, 0.14f, LP_NAV_COLOR_ACCENT, 0},
        /* STARGATE_COMMAND */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.10f,
         LP_NAV_COLOR_ON_SURFACE, 0},   /* LIQUID_GLASS */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.0f,
         LP_NAV_COLOR_ON_SURFACE, 0},   /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeHeader got{};
        char name[96];
        std::snprintf(name, sizeof(name), "panel header: %s", kNames[i]);
        check_status(name, lp_nav_chrome_panel_header(kChromes[i], &got),
                     LP_OK);
        check_header(name, got, kPanelHeader[i].bg, kPanelHeader[i].blend,
                     kPanelHeader[i].fg, kPanelHeader[i].opaque);
    }

    /* ---- HUD chip shape (all 12) ---- */
    static const struct { int rect; float r; } kChipShape[12] = {
        {0, 999.0f}, /* BOTTOM_DOCK */
        {0, 2.0f},   /* BOTTOM_TERMINAL */
        {0, 999.0f}, /* LCARS */
        {1, 0.0f},   /* TOP_PIVOT: Rectangle */
        {0, 4.0f},   /* LEFT_RAIL */
        {0, 4.0f},   /* BOTTOM_EDITORIAL */
        {0, 999.0f}, /* ORBITAL_HUD */
        {0, 8.0f},   /* COMPACT_DOCK */
        {0, 2.0f},   /* PIP_BOY */
        {0, 4.0f},   /* STARGATE_COMMAND */
        {0, 999.0f}, /* LIQUID_GLASS */
        {0, 999.0f}, /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeCorners got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip shape: %s", kNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_shape(kChromes[i], &got),
                     LP_OK);
        check_corners(name, got, kChipShape[i].rect, kChipShape[i].r,
                      kChipShape[i].r, kChipShape[i].r, kChipShape[i].r);
    }

    /* ---- HUD chip colours: inactive (all 12) + active (3) ---- */
    static const struct { LpNavChromeColorRole fg, bg; } kChipColors[12] = {
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* BOTTOM_DOCK */
        {LP_NAV_COLOR_ACCENT, LP_NAV_COLOR_BACKGROUND},
        /* BOTTOM_TERMINAL */
        {LP_NAV_COLOR_ACCENT, LP_NAV_COLOR_BLACK}, /* LCARS */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* TOP_PIVOT */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* LEFT_RAIL */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* BOTTOM_EDITORIAL */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* ORBITAL_HUD */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* COMPACT_DOCK */
        {LP_NAV_COLOR_ACCENT, LP_NAV_COLOR_BACKGROUND}, /* PIP_BOY */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_LOW},
        /* STARGATE_COMMAND */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* LIQUID_GLASS */
        {LP_NAV_COLOR_ON_SURFACE, LP_NAV_COLOR_SURFACE_CONTAINER_HIGH},
        /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeChipColors got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip colours inactive: %s",
                      kNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_colors(kChromes[i], 0,
                                                         &got),
                     LP_OK);
        check_chip_colors(name, got, kChipColors[i].fg, kChipColors[i].bg,
                          0);
    }
    static const LpLayoutNavChrome kActiveChromes[3] = {
        LP_NAV_CHROME_LCARS_SPLIT_FRAME,
        LP_NAV_CHROME_BOTTOM_TERMINAL,
        LP_NAV_CHROME_STARGATE_COMMAND,
    };
    static const char* kActiveNames[3] = {
        "LCARS_SPLIT_FRAME", "BOTTOM_TERMINAL", "STARGATE_COMMAND",
    };
    for (int i = 0; i < 3; i++) {
        LpNavChromeChipColors got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip colours active: %s",
                      kActiveNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_colors(kActiveChromes[i],
                                                         1, &got),
                     LP_OK);
        check_chip_colors(name, got, LP_NAV_COLOR_ACCENT,
                          LP_NAV_COLOR_ACCENT, 1);
    }

    /* ---- HUD chip bg: inactive (all 12) + active (2) ---- */
    static const struct { LpNavChromeColorRole role; float alpha; }
    kChipBg[12] = {
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f}, /* BOTTOM_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.88f},             /* BOTTOM_TERMINAL */
        {LP_NAV_COLOR_BLACK, 0.85f},                  /* LCARS */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f},  /* TOP_PIVOT */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f},  /* LEFT_RAIL */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f},  /* BOTTOM_EDITORIAL */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.82f},  /* ORBITAL_HUD */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f},  /* COMPACT_DOCK */
        {LP_NAV_COLOR_BACKGROUND, 0.88f},             /* PIP_BOY */
        {LP_NAV_COLOR_SURFACE_CONTAINER_LOW, 0.88f},   /* STARGATE */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.78f},  /* LIQUID_GLASS */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.86f},  /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeContainer got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip bg inactive: %s", kNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_bg(kChromes[i], 0, &got),
                     LP_OK);
        check_container(name, got, kChipBg[i].role, kChipBg[i].alpha);
    }
    for (int i = 0; i < 3; i++) {
        LpNavChromeContainer got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip bg active: %s",
                      kActiveNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_bg(kActiveChromes[i], 1,
                                                     &got),
                     LP_OK);
        check_container(name, got, LP_NAV_COLOR_ACCENT, 1.0f);
    }

    /* ---- HUD chip border: inactive + active (all 12) ---- */
    static const struct {
        int present; float width; LpNavChromeColorRole role; float alpha;
    } kChipBorderInactive[12] = {
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* BOTTOM_DOCK */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* BOTTOM_TERMINAL */
        {1, 1.5f, LP_NAV_COLOR_ACCENT, 1.0f},           /* LCARS */
        {0, 0.0f, LP_NAV_COLOR_BLACK, 0.0f},            /* TOP_PIVOT: null */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* LEFT_RAIL */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* BOTTOM_EDITORIAL */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* ORBITAL_HUD */
        {1, 0.75f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f}, /* COMPACT_DOCK */
        {1, 1.5f, LP_NAV_COLOR_ACCENT, 0.55f},          /* PIP_BOY */
        {1, 1.25f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f}, /* STARGATE */
        {1, 1.0f, LP_NAV_COLOR_ON_SURFACE, 0.22f},      /* LIQUID_GLASS */
        {1, 1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 1.0f},  /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeBorder got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip border inactive: %s",
                      kNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_border(kChromes[i], 0,
                                                         &got),
                     LP_OK);
        check_border(name, got, kChipBorderInactive[i].present,
                     kChipBorderInactive[i].width,
                     kChipBorderInactive[i].role,
                     kChipBorderInactive[i].alpha);
    }
    for (int i = 0; i < 12; i++) {
        LpNavChromeBorder got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chip border active: %s",
                      kNames[i]);
        check_status(name, lp_nav_chrome_hud_chip_border(kChromes[i], 1,
                                                         &got),
                     LP_OK);
        /* Active: accent at 1.0 everywhere except TOP_PIVOT
         * (null), LCARS (1.5 accent) and LEFT_RAIL /
         * BOTTOM_EDITORIAL (1.0 outlineVariant). */
        int present = kChipBorderInactive[i].present;
        float width = kChipBorderInactive[i].width;
        LpNavChromeColorRole role = LP_NAV_COLOR_ACCENT;
        float alpha = 1.0f;
        if (kChromes[i] == LP_NAV_CHROME_LCARS_SPLIT_FRAME ||
            kChromes[i] == LP_NAV_CHROME_LEFT_RAIL ||
            kChromes[i] == LP_NAV_CHROME_BOTTOM_EDITORIAL) {
            role = kChipBorderInactive[i].role;
        }
        check_border(name, got, present, width, role, alpha);
    }

    /* ---- Chat bar shape (all 12) ---- */
    static const struct { int rect; float ts, te, bs, be; } kChatShape[12] = {
        {0, 22, 22, 22, 22}, /* BOTTOM_DOCK: cornerLarge */
        {0, 2, 2, 2, 2},     /* BOTTOM_TERMINAL */
        {0, 20, 10, 20, 10}, /* LCARS_SPLIT_FRAME */
        {1, 0, 0, 0, 0},     /* TOP_PIVOT: Rectangle */
        {0, 6, 6, 6, 6},     /* LEFT_RAIL */
        {0, 2, 2, 2, 2},     /* BOTTOM_EDITORIAL */
        {0, 999, 999, 999, 999}, /* ORBITAL_HUD: pill */
        {0, 16, 16, 16, 16}, /* COMPACT_DOCK: cornerMedium */
        {0, 2, 2, 2, 2},     /* PIP_BOY */
        {0, 4, 4, 4, 4},     /* STARGATE_COMMAND */
        {0, 999, 999, 999, 999}, /* LIQUID_GLASS: pill */
        {0, 22, 22, 22, 22}, /* M3_EXPRESSIVE: cornerLarge */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeCorners got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chat bar shape: %s", kNames[i]);
        check_status(name, lp_nav_chrome_chat_bar_shape(
                               kChromes[i], kMedium, kLarge, &got),
                     LP_OK);
        check_corners(name, got, kChatShape[i].rect, kChatShape[i].ts,
                      kChatShape[i].te, kChatShape[i].bs, kChatShape[i].be);
    }

    /* ---- Chat feed shape (all 12) ---- */
    static const struct { int rect; float ts, te, bs, be; } kFeedShape[12] = {
        {0, 16, 16, 16, 16}, /* BOTTOM_DOCK: else -> cornerMedium */
        {0, 2, 2, 2, 2},     /* BOTTOM_TERMINAL */
        {0, 16, 8, 8, 8},    /* LCARS_SPLIT_FRAME */
        {1, 0, 0, 0, 0},     /* TOP_PIVOT: Rectangle */
        {0, 16, 16, 16, 16}, /* LEFT_RAIL: else -> cornerMedium */
        {0, 2, 2, 2, 2},     /* BOTTOM_EDITORIAL */
        {0, 16, 16, 16, 16}, /* ORBITAL_HUD: else -> cornerMedium */
        {0, 16, 16, 16, 16}, /* COMPACT_DOCK: else -> cornerMedium */
        {0, 2, 2, 2, 2},     /* PIP_BOY */
        {0, 4, 4, 4, 4},     /* STARGATE_COMMAND */
        {0, 24, 24, 24, 24}, /* LIQUID_GLASS */
        {0, 20, 20, 20, 20}, /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeCorners got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chat feed shape: %s", kNames[i]);
        check_status(name, lp_nav_chrome_chat_feed_shape(
                               kChromes[i], kMedium, kLarge, &got),
                     LP_OK);
        check_corners(name, got, kFeedShape[i].rect, kFeedShape[i].ts,
                      kFeedShape[i].te, kFeedShape[i].bs, kFeedShape[i].be);
    }

    /* ---- Chat container (all 12) ---- */
    static const struct { LpNavChromeColorRole role; float alpha; }
    kChatContainer[12] = {
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.90f},       /* BOTTOM_DOCK: else */
        {LP_NAV_COLOR_BACKGROUND, 0.92f},             /* BOTTOM_TERMINAL */
        {LP_NAV_COLOR_BLACK, 0.88f},                  /* LCARS */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.90f},       /* TOP_PIVOT: else */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.90f},       /* LEFT_RAIL: else */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.90f},       /* BOTTOM_EDITORIAL */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.90f},  /* ORBITAL_HUD */
        {LP_NAV_COLOR_SURFACE_CONTAINER, 0.90f},       /* COMPACT_DOCK: else */
        {LP_NAV_COLOR_BACKGROUND, 0.92f},             /* PIP_BOY */
        {LP_NAV_COLOR_SURFACE_CONTAINER_LOW, 0.92f},   /* STARGATE */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.80f},  /* LIQUID_GLASS */
        {LP_NAV_COLOR_SURFACE_CONTAINER_HIGH, 0.90f},  /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeContainer got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chat container: %s", kNames[i]);
        check_status(name, lp_nav_chrome_chat_container(kChromes[i], &got),
                     LP_OK);
        check_container(name, got, kChatContainer[i].role,
                        kChatContainer[i].alpha);
    }

    /* ---- Chat border: unfocused (all 12) + focused (6) ---- */
    static const struct {
        float width; LpNavChromeColorRole role; float alpha;
    } kChatBorderUnfocused[12] = {
        {1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.75f}, /* BOTTOM_DOCK */
        {1.25f, LP_NAV_COLOR_PRIMARY, 0.65f},        /* BOTTOM_TERMINAL */
        {1.5f, LP_NAV_COLOR_SECONDARY, 0.7f},        /* LCARS */
        {1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.75f}, /* TOP_PIVOT */
        {1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.75f}, /* LEFT_RAIL */
        {1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.75f}, /* BOTTOM_EDITORIAL */
        {1.0f, LP_NAV_COLOR_PRIMARY, 0.45f},         /* ORBITAL_HUD */
        {1.0f, LP_NAV_COLOR_OUTLINE_VARIANT, 0.75f}, /* COMPACT_DOCK */
        {1.25f, LP_NAV_COLOR_PRIMARY, 0.65f},        /* PIP_BOY */
        {1.25f, LP_NAV_COLOR_PRIMARY, 0.55f},        /* STARGATE */
        {1.0f, LP_NAV_COLOR_ON_SURFACE, 0.24f},      /* LIQUID_GLASS */
        {1.0f, LP_NAV_COLOR_PRIMARY, 0.45f},         /* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        LpNavChromeBorder got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chat border unfocused: %s",
                      kNames[i]);
        check_status(name, lp_nav_chrome_chat_border(kChromes[i], 0, &got),
                     LP_OK);
        check_border(name, got, 1, kChatBorderUnfocused[i].width,
                     kChatBorderUnfocused[i].role,
                     kChatBorderUnfocused[i].alpha);
    }
    static const LpLayoutNavChrome kFocusChromes[6] = {
        LP_NAV_CHROME_BOTTOM_TERMINAL,
        LP_NAV_CHROME_STARGATE_COMMAND,
        LP_NAV_CHROME_LCARS_SPLIT_FRAME,
        LP_NAV_CHROME_LIQUID_GLASS,
        LP_NAV_CHROME_ORBITAL_HUD,
        LP_NAV_CHROME_BOTTOM_DOCK,
    };
    static const char* kFocusNames[6] = {
        "BOTTOM_TERMINAL", "STARGATE_COMMAND", "LCARS_SPLIT_FRAME",
        "LIQUID_GLASS", "ORBITAL_HUD", "BOTTOM_DOCK",
    };
    static const struct { float width; LpNavChromeColorRole role; }
    kChatBorderFocused[6] = {
        {1.25f, LP_NAV_COLOR_PRIMARY}, /* BOTTOM_TERMINAL */
        {1.25f, LP_NAV_COLOR_PRIMARY}, /* STARGATE_COMMAND */
        {1.5f, LP_NAV_COLOR_PRIMARY},  /* LCARS: focused is primary */
        {1.0f, LP_NAV_COLOR_PRIMARY},  /* LIQUID_GLASS */
        {1.0f, LP_NAV_COLOR_PRIMARY},  /* ORBITAL_HUD */
        {1.0f, LP_NAV_COLOR_PRIMARY},  /* BOTTOM_DOCK */
    };
    for (int i = 0; i < 6; i++) {
        LpNavChromeBorder got{};
        char name[96];
        std::snprintf(name, sizeof(name), "chat border focused: %s",
                      kFocusNames[i]);
        check_status(name, lp_nav_chrome_chat_border(kFocusChromes[i], 1,
                                                     &got),
                     LP_OK);
        check_border(name, got, 1, kChatBorderFocused[i].width,
                     kChatBorderFocused[i].role, 1.0f);
    }

    /* ---- Chat elevation (all 12; D-C348-6) ---- */
    static const int kChatElevated[12] = {
        1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
    };
    for (int i = 0; i < 12; i++) {
        char name[96];
        std::snprintf(name, sizeof(name), "chat elevated: %s", kNames[i]);
        check_int(name, lp_nav_chrome_chat_elevated(kChromes[i]),
                  kChatElevated[i]);
    }
    check_int("chat elevated: LIQUID_GLASS is NOT elevated here",
              lp_nav_chrome_chat_elevated(LP_NAV_CHROME_LIQUID_GLASS), 0);
    check_int("chat elevated: M3_EXPRESSIVE is NOT elevated here",
              lp_nav_chrome_chat_elevated(LP_NAV_CHROME_M3_EXPRESSIVE), 0);

    /* ---- Split header role (all 12) ---- */
    static const LpNavChromeColorRole kSplitRole[12] = {
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* BOTTOM_DOCK: else */
        LP_NAV_COLOR_BACKGROUND,            /* BOTTOM_TERMINAL */
        LP_NAV_COLOR_SURFACE,               /* LCARS */
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* TOP_PIVOT: else */
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* LEFT_RAIL: else */
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* BOTTOM_EDITORIAL: else */
        LP_NAV_COLOR_SURFACE_CONTAINER_HIGH,/* ORBITAL_HUD */
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* COMPACT_DOCK: else */
        LP_NAV_COLOR_BACKGROUND,            /* PIP_BOY */
        LP_NAV_COLOR_SURFACE_CONTAINER_LOW, /* STARGATE */
        LP_NAV_COLOR_SURFACE_CONTAINER_HIGH,/* LIQUID_GLASS */
        LP_NAV_COLOR_SURFACE_CONTAINER_HIGH,/* M3_EXPRESSIVE */
    };
    for (int i = 0; i < 12; i++) {
        char name[96];
        std::snprintf(name, sizeof(name), "split header role: %s",
                      kNames[i]);
        check_int(name, (long long)lp_nav_chrome_split_header_role(
                            kChromes[i]),
                  (long long)kSplitRole[i]);
    }

    /* ---- Invalid inputs ---- */
    {
        LpNavChromeCorners corners{};
        LpNavChromeContainer container{};
        LpNavChromeBorder border{};
        LpToolPanelLayout layout = LP_TOOL_PANEL_LAYOUT_LCARS_ELBOW;
        check_status("invalid: panel shape NULL out",
                     lp_nav_chrome_panel_shape(
                         LP_NAV_CHROME_BOTTOM_DOCK, kMedium, kLarge, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel shape NONE chrome",
                     lp_nav_chrome_panel_shape(
                         LP_NAV_CHROME_NONE, kMedium, kLarge, &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel shape chrome 99",
                     lp_nav_chrome_panel_shape(
                         (LpLayoutNavChrome)99, kMedium, kLarge, &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel shape negative corner",
                     lp_nav_chrome_panel_shape(
                         LP_NAV_CHROME_BOTTOM_DOCK, -1.0f, kLarge, &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel shape NaN corner",
                     lp_nav_chrome_panel_shape(
                         LP_NAV_CHROME_BOTTOM_DOCK, kMedium, NAN, &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel container NULL out",
                     lp_nav_chrome_panel_container(
                         LP_NAV_CHROME_BOTTOM_DOCK, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel container NONE chrome",
                     lp_nav_chrome_panel_container(LP_NAV_CHROME_NONE,
                                                   &container),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel border NULL out",
                     lp_nav_chrome_panel_border(LP_NAV_CHROME_BOTTOM_DOCK,
                                                nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel layout NONE chrome",
                     lp_nav_chrome_panel_layout(LP_NAV_CHROME_NONE, &layout),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: panel header NULL out",
                     lp_nav_chrome_panel_header(LP_NAV_CHROME_BOTTOM_DOCK,
                                                nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chip shape NONE chrome",
                     lp_nav_chrome_hud_chip_shape(LP_NAV_CHROME_NONE,
                                                  &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chip colours NULL out",
                     lp_nav_chrome_hud_chip_colors(
                         LP_NAV_CHROME_BOTTOM_DOCK, 0, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chip bg chrome 99",
                     lp_nav_chrome_hud_chip_bg((LpLayoutNavChrome)99, 0,
                                               &container),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chip border NONE chrome",
                     lp_nav_chrome_hud_chip_border(LP_NAV_CHROME_NONE, 0,
                                                   &border),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chat bar shape NULL out",
                     lp_nav_chrome_chat_bar_shape(
                         LP_NAV_CHROME_BOTTOM_DOCK, kMedium, kLarge, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chat feed shape NONE chrome",
                     lp_nav_chrome_chat_feed_shape(LP_NAV_CHROME_NONE,
                                                   kMedium, kLarge, &corners),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chat container chrome 99",
                     lp_nav_chrome_chat_container((LpLayoutNavChrome)99,
                                                  &container),
                     LP_INVALID_ARGUMENT);
        check_status("invalid: chat border NULL out",
                     lp_nav_chrome_chat_border(LP_NAV_CHROME_BOTTOM_DOCK, 0,
                                              nullptr),
                     LP_INVALID_ARGUMENT);
        check_int("invalid: panel elevated chrome 99 is 0",
                  lp_nav_chrome_panel_elevated((LpLayoutNavChrome)99), 0);
        check_int("invalid: chat elevated chrome 99 is 0",
                  lp_nav_chrome_chat_elevated((LpLayoutNavChrome)99), 0);
        check_int("invalid: accent strip chrome 99 is 0",
                  lp_nav_chrome_panel_accent_strip((LpLayoutNavChrome)99),
                  0);
        check_int("invalid: accent bar chrome 99 is 0",
                  lp_nav_chrome_panel_accent_bar((LpLayoutNavChrome)99), 0);
        check_int("invalid: title bold chrome 99 is 0",
                  lp_nav_chrome_panel_title_bold((LpLayoutNavChrome)99), 0);
        check_int("invalid: split header chrome 99 is else (low)",
                  (long long)lp_nav_chrome_split_header_role(
                      (LpLayoutNavChrome)99),
                  (long long)LP_NAV_COLOR_SURFACE_CONTAINER_LOW);
        check_int("invalid: split header NONE is else (low)",
                  (long long)lp_nav_chrome_split_header_role(
                      LP_NAV_CHROME_NONE),
                  (long long)LP_NAV_COLOR_SURFACE_CONTAINER_LOW);
    }

    std::printf("navchrome_harness: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
