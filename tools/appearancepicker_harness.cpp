/*
 * appearancepicker_harness — non-Qt check of the mirror-cycle-350
 * R2 AppearancePicker wireframe preview 4-pack branches + live
 * preview card contract (Dec 9, 2026: Kaleaon/Linkpoint-Android
 * remote commit a60b1d1c "feat(viewer): add new UI layout packs
 * and movement preferences", parent cea65f1a; remote Android main
 * d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE). Depends on R1
 * (cycle 349, remote 92e37cb5).
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * SHA-1-verified blobs fetched fresh this cycle via the GitHub
 * API (git blob sha recomputed locally, all MATCH):
 *  AppearancePicker.kt head 5e08c1e3db9d14006bd766f0f0c3ff9b
 *    43d85c47 (42,958 B, 954 lines) vs parent
 *    6dcb1fe69617f975b56bb9c8bc2a559c890829ae (29,427 B,
 *    680 lines); diff +279/-5.
 *  LayoutPacks.kt head 3d6acd3799498e0a8359a0214f93708bdc49
 *    680 (14,455 B) vs parent e019d86a8a6c77ffc941de1f1ff74
 *    048c255f5d0 (10,487 B) — the FEATURED_COMBOS catalogue
 *    + the 4 new pack definitions. The 10 new Palettes.kt
 *    palettes (41 -> 51) ARE pinned here since cycle 355
 *    (D-C350-8 CLOSED) — see the D-C350-8 section in
 *    main(): picker count 51, 6 featured-combo palettes
 *    resolve, full 51-key family cross-check. Cycle 370
 *    (Android 853f4c00) moves the catalogue to 56
 *    palettes / 17 packs and the combos to 12 entries.
 * The Android parity spec does NOT exist — this harness pins
 * the diff directly, as cycles 347/348/349 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Wireframe frame corner radius, complete for all 12
 *    chromes: BOTTOM_DOCK 6; ORBITAL_HUD + LIQUID_GLASS 10
 *    (ORBITAL_HUD was 9 before this commit); M3_EXPRESSIVE
 *    9; LCARS_SPLIT_FRAME 8; COMPACT_DOCK + STARGATE_COMMAND
 *    3; TOP_PIVOT + BOTTOM_EDITORIAL 0 (rectangle); else 2
 *    (BOTTOM_TERMINAL, LEFT_RAIL, PIP_BOY).
 *  - Wireframe frame background: black iff LCARS_SPLIT_FRAME.
 *  - Wireframe draw ops, complete for all 12 chromes (48 ops
 *    total): the 8 pre-existing branches are non-regression
 *    anchors transcribed from the PARENT blob (D-C350-7);
 *    the 4 new branches are the a60b1d1c delta — PIP_BOY 8
 *    ops (tab bar + scanlines + 3 telemetry segments),
 *    STARGATE_COMMAND 9 ops (7 chevrons, #2 accent, +
 *    viewport + dock bar), LIQUID_GLASS 3 ops (canopy +
 *    viewport + dock pill), M3_EXPRESSIVE 3 ops (viewport
 *    + muted bar + accent pill). Geometry is affine in the
 *    canvas size (D-C350-1); LINE ops carry the END point
 *    in (w, h).
 *  - Live preview card: border width = pack.borderWidth
 *    coerced to >= 1 dp; title "[ name · palette ]" for
 *    PIP_BOY else "name · palette" (middle dot U+00B7,
 *    pre-formatTitle — D-C350-3); second badge CRT ON/OFF
 *    (Pip-Boy) vs Daylight/Dark (others, role INFO); CRT
 *    overlay iff Pip-Boy AND CRT enabled.
 *  - Featured combos: the 12-entry catalogue in source
 *    order (id / label / layout key / palette key) and the
 *    exact key-pair selection rule (D-C350-5). Cycle 370
 *    (Android 853f4c00, D-C370-7): liquid_glass_light
 *    moved first, metro_zune_hd + the 5 classic skins
 *    appended.
 *  - Layout-pack section title "Layout Pack (N)" and the
 *    verbatim subtitle with the palette count as a
 *    parameter (Android 56 at 853f4c00; Linux pins 56
 *    since cycle 370 — LP_APPEARANCE_PALETTE_COUNT,
 *    D-C350-8 CLOSED).
 *  - CRT switch row: visible iff Pip-Boy AND a toggle
 *    handler exists; title / summary / test tag verbatim;
 *    toggle state set/is_enabled (no pinned default —
 *    D-C350-4).
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - Invalid chrome: NONE (0) / 99 — corner radius returns
 *    LP_THEME_VALUE_UNPINNED (-1.0f); frame-bg returns -1;
 *    the LpStatus helpers return LP_INVALID_ARGUMENT.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    the wireframe branches, the live card, the combo
 *    strip, the CRT switch and the section titles are pure
 *    preview/style tables and state; no dispatch symbol is
 *    declared or touched; fwd and turn stay SEPARATE
 *    parameters in lp_movement_dispatch. The style-toggle
 *    NEUTRAL reset (D-C347-3, restated as D-C350-6) is a
 *    contract rule on the two NEW style-change call sites
 *    (combo tap, layout tile tap): reset the joystick to
 *    NEUTRAL through
 *    lp_world_chrome_joystick_reset_for_style_change
 *    BEFORE applying the new pack.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are NO counted session verbs in this section:
 * AppearancePicker is pure preview/style geometry plus a
 * plain toggle struct; the base session verb for
 * host.crtEffectsEnabled waits on the export.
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

static void check_int(const char* name, int32_t got, int32_t want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  \"%s\"\n", got == nullptr ? "(null)" : got);
        std::printf("      want: \"%s\"\n", want);
        failures++;
    }
}

static const char* chrome_name(LpLayoutNavChrome c) {
    switch (c) {
    case LP_NAV_CHROME_NONE: return "NONE";
    case LP_NAV_CHROME_BOTTOM_DOCK: return "BOTTOM_DOCK";
    case LP_NAV_CHROME_BOTTOM_TERMINAL: return "BOTTOM_TERMINAL";
    case LP_NAV_CHROME_LCARS_SPLIT_FRAME: return "LCARS_SPLIT_FRAME";
    case LP_NAV_CHROME_TOP_PIVOT: return "TOP_PIVOT";
    case LP_NAV_CHROME_LEFT_RAIL: return "LEFT_RAIL";
    case LP_NAV_CHROME_BOTTOM_EDITORIAL: return "BOTTOM_EDITORIAL";
    case LP_NAV_CHROME_PIP_BOY: return "PIP_BOY";
    case LP_NAV_CHROME_STARGATE_COMMAND: return "STARGATE_COMMAND";
    case LP_NAV_CHROME_LIQUID_GLASS: return "LIQUID_GLASS";
    case LP_NAV_CHROME_M3_EXPRESSIVE: return "M3_EXPRESSIVE";
    case LP_NAV_CHROME_ORBITAL_HUD: return "ORBITAL_HUD";
    case LP_NAV_CHROME_COMPACT_DOCK: return "COMPACT_DOCK";
    default: return "?";
    }
}

/* The 12 real chromes, in enum order. */
static const LpLayoutNavChrome kChromes[12] = {
    LP_NAV_CHROME_BOTTOM_DOCK,
    LP_NAV_CHROME_BOTTOM_TERMINAL,
    LP_NAV_CHROME_LCARS_SPLIT_FRAME,
    LP_NAV_CHROME_TOP_PIVOT,
    LP_NAV_CHROME_LEFT_RAIL,
    LP_NAV_CHROME_BOTTOM_EDITORIAL,
    LP_NAV_CHROME_PIP_BOY,
    LP_NAV_CHROME_STARGATE_COMMAND,
    LP_NAV_CHROME_LIQUID_GLASS,
    LP_NAV_CHROME_M3_EXPRESSIVE,
    LP_NAV_CHROME_ORBITAL_HUD,
    LP_NAV_CHROME_COMPACT_DOCK,
};

static float want_radius(LpLayoutNavChrome c) {
    switch (c) {
    case LP_NAV_CHROME_BOTTOM_DOCK: return 6.0f;
    case LP_NAV_CHROME_ORBITAL_HUD:
    case LP_NAV_CHROME_LIQUID_GLASS: return 10.0f;
    case LP_NAV_CHROME_M3_EXPRESSIVE: return 9.0f;
    case LP_NAV_CHROME_LCARS_SPLIT_FRAME: return 8.0f;
    case LP_NAV_CHROME_COMPACT_DOCK:
    case LP_NAV_CHROME_STARGATE_COMMAND: return 3.0f;
    case LP_NAV_CHROME_TOP_PIVOT:
    case LP_NAV_CHROME_BOTTOM_EDITORIAL: return 0.0f;
    default: return 2.0f;
    }
}

static int32_t want_op_count(LpLayoutNavChrome c) {
    switch (c) {
    case LP_NAV_CHROME_BOTTOM_DOCK: return 2;
    case LP_NAV_CHROME_ORBITAL_HUD: return 3;
    case LP_NAV_CHROME_COMPACT_DOCK: return 3;
    case LP_NAV_CHROME_BOTTOM_TERMINAL: return 3;
    case LP_NAV_CHROME_LCARS_SPLIT_FRAME: return 4;
    case LP_NAV_CHROME_TOP_PIVOT: return 4;
    case LP_NAV_CHROME_LEFT_RAIL: return 3;
    case LP_NAV_CHROME_BOTTOM_EDITORIAL: return 3;
    case LP_NAV_CHROME_PIP_BOY: return 8;
    case LP_NAV_CHROME_STARGATE_COMMAND: return 9;
    case LP_NAV_CHROME_LIQUID_GLASS: return 3;
    case LP_NAV_CHROME_M3_EXPRESSIVE: return 3;
    default: return -1;
    }
}

/* Expected-op builder: same affine encoding as the stub,
 * values transcribed INDEPENDENTLY from the diff / parent
 * blob (never copied from the stub). */
static LpAppearanceWireframeOp eop(
    LpAppearanceWireframeOpKind kind,
    LpAppearanceWireframeColorRole color,
    float xc, float xo, LpAppearanceWireframeOpBase xb,
    float yc, float yo, LpAppearanceWireframeOpBase yb,
    float wc, float wo, LpAppearanceWireframeOpBase wb,
    float hc, float ho, LpAppearanceWireframeOpBase hb,
    float stroke, float radius, float alpha) {
    LpAppearanceWireframeOp op{};
    op.kind = kind;
    op.color = color;
    op.x_coeff = xc; op.x_offset = xo; op.x_base = xb;
    op.y_coeff = yc; op.y_offset = yo; op.y_base = yb;
    op.w_coeff = wc; op.w_offset = wo; op.w_base = wb;
    op.h_coeff = hc; op.h_offset = ho; op.h_base = hb;
    op.stroke_width = stroke;
    op.corner_radius = radius;
    op.alpha = alpha;
    return op;
}

#define E_ABS(v) 0.0f, (v), LP_APPEARANCE_BASE_CONST
#define E_FRW(f) (f), 0.0f, LP_APPEARANCE_BASE_W
#define E_FRH(f) (f), 0.0f, LP_APPEARANCE_BASE_H
#define E_WMIN(v) 1.0f, (-(v)), LP_APPEARANCE_BASE_W
#define E_HMIN(v) 1.0f, (-(v)), LP_APPEARANCE_BASE_H
#define E_RR LP_APPEARANCE_OP_ROUND_RECT
#define E_RT LP_APPEARANCE_OP_RECT
#define E_LN LP_APPEARANCE_OP_LINE
#define E_A LP_APPEARANCE_COLOR_ACCENT
#define E_M LP_APPEARANCE_COLOR_MUTED
#define E_S LP_APPEARANCE_COLOR_SURFACE
#define E_T LP_APPEARANCE_COLOR_TERTIARY

static void check_op(const char* name,
                     const LpAppearanceWireframeOp& got,
                     const LpAppearanceWireframeOp& want) {
    checks++;
    const int ok =
        got.kind == want.kind && got.color == want.color &&
        std::fabs(got.x_coeff - want.x_coeff) < 1e-5f &&
        std::fabs(got.x_offset - want.x_offset) < 1e-5f &&
        got.x_base == want.x_base &&
        std::fabs(got.y_coeff - want.y_coeff) < 1e-5f &&
        std::fabs(got.y_offset - want.y_offset) < 1e-5f &&
        got.y_base == want.y_base &&
        std::fabs(got.w_coeff - want.w_coeff) < 1e-5f &&
        std::fabs(got.w_offset - want.w_offset) < 1e-5f &&
        got.w_base == want.w_base &&
        std::fabs(got.h_coeff - want.h_coeff) < 1e-5f &&
        std::fabs(got.h_offset - want.h_offset) < 1e-5f &&
        got.h_base == want.h_base &&
        std::fabs(got.stroke_width - want.stroke_width) < 1e-5f &&
        std::fabs(got.corner_radius - want.corner_radius) < 1e-5f &&
        std::fabs(got.alpha - want.alpha) < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  kind=%d col=%d x=(%f,%f,%d) y=(%f,%f,%d) "
                    "w=(%f,%f,%d) h=(%f,%f,%d) st=%.2f r=%.2f a=%.2f\n",
                    (int)got.kind, (int)got.color,
                    (double)got.x_coeff, (double)got.x_offset,
                    (int)got.x_base, (double)got.y_coeff,
                    (double)got.y_offset, (int)got.y_base,
                    (double)got.w_coeff, (double)got.w_offset,
                    (int)got.w_base, (double)got.h_coeff,
                    (double)got.h_offset, (int)got.h_base,
                    (double)got.stroke_width,
                    (double)got.corner_radius, (double)got.alpha);
        std::printf("      want: kind=%d col=%d x=(%f,%f,%d) y=(%f,%f,%d) "
                    "w=(%f,%f,%d) h=(%f,%f,%d) st=%.2f r=%.2f a=%.2f\n",
                    (int)want.kind, (int)want.color,
                    (double)want.x_coeff, (double)want.x_offset,
                    (int)want.x_base, (double)want.y_coeff,
                    (double)want.y_offset, (int)want.y_base,
                    (double)want.w_coeff, (double)want.w_offset,
                    (int)want.w_base, (double)want.h_coeff,
                    (double)want.h_offset, (int)want.h_base,
                    (double)want.stroke_width,
                    (double)want.corner_radius, (double)want.alpha);
        failures++;
    }
}

static void check_argb(const char* name, uint32_t got, uint32_t want) {
    checks++;
    const int ok = (got == want);
    std::printf("  [%s] %s (got 0x%08X, want 0x%08X)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

/* ---- D-C350-8 (cycle 355): trunk family() rule, re-derived ----
 * LayoutPacks.kt at a60b1d1c, family() :359-373: light ->
 * DAYLIGHT; the 16 TERMINAL_NEON keys / 12 CONSOLE_AMBER
 * keys below; anything else dark -> METAL_JEWEL. The
 * harness re-derives the family from (light, key) and
 * compares it with the catalogue's family column for all
 * 56 palettes (cycle 370) — a hand-maintained family column
 * cannot
 * drift from the trunk rule without failing here. The
 * light flags themselves are pinned independently: the
 * 10 new palettes in kPickerNew below, the old 41 in
 * the d220/d206 harnesses. */
static const char* kTerminalKeys[17] = {
    "ink", "metro", "noir", "aurora", "slatec", "cyberv",
    "phosphor", "metro_cyan", "metro_zune",
    "material_design_dark", "liquid_glass_dark",
    "pipboy_green", "pipboy_blue", "pipboy_white",
    "synthwave", "cyber_ice", "winamp_classic",
};

static const char* kConsoleKeys[13] = {
    "lcars", "amber", "crimson", "obsidian_copper",
    "lcars_tng", "stargate_atlantis", "stargate_sg1",
    "forest", "royalb",
    "pipboy_amber", "lcars_picard", "stargate_destiny",
    "aero_aurora",
};

static int key_in_set(const char* key, const char* const* set, int n) {
    for (int i = 0; i < n; i++) {
        if (std::strcmp(key, set[i]) == 0) return 1;
    }
    return 0;
}

static LpPaletteFamily picker_family_for(const char* key, int32_t light) {
    if (light != 0) return LP_PALETTE_FAMILY_DAYLIGHT;
    if (key_in_set(key, kTerminalKeys, 17))
        return LP_PALETTE_FAMILY_TERMINAL_NEON;
    if (key_in_set(key, kConsoleKeys, 13))
        return LP_PALETTE_FAMILY_CONSOLE_AMBER;
    return LP_PALETTE_FAMILY_METAL_JEWEL;
}

/* The 10 cycle-337 palettes, trunk order (indices 41..50):
 * identity only (key / name / light / family). Token
 * values are pinned in full by the c337 theme harness
 * (230 values); this contract pins the identity the
 * picker shows (name, light flag, family) plus the 3
 * swatch tokens (bg/pri/sec) for the two that ride the
 * featured-combo strip — see the combo section below. */
struct PickerNewPalette {
    const char* key;
    const char* name;
    int32_t light;
    LpPaletteFamily family;
};

static const PickerNewPalette kPickerNew[10] = {
    { "pipboy_green", "Pip-Boy 3000 Green", 0,
      LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "pipboy_amber", "Pip-Boy Mojave Amber", 0,
      LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "pipboy_blue", "Pip-Boy Vault Blue", 0,
      LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "pipboy_white", "Pip-Boy Monochrome", 0,
      LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "synthwave", "Synthwave Arcade", 0,
      LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "cyber_ice", "Cyber Ice", 0,
      LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "lcars_picard", "LCARS \xe2\x80\x94 Picard", 0,
      LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "stargate_destiny", "Stargate Destiny", 0,
      LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "pipboy_manual", "Pip-Boy Field Manual", 1,
      LP_PALETTE_FAMILY_DAYLIGHT },
    { "liquid_sky", "Liquid Sky Daylight", 1,
      LP_PALETTE_FAMILY_DAYLIGHT },
};

/* The 12 featured-combo palettes' families (LayoutPacks.kt
 * family() rule) + the trunk PaletteFamily.label strings
 * the picker shows as the first badge. Combo order is
 * the catalogue order at cycle 370 (liquid_glass_light,
 * pipboy_3000, mojave_amber, metro_zune_hd,
 * winamp_classic_combo, win95_desktop, frutiger_aero_glass,
 * psp_xmb_wave, mac_aqua_gel, stargate_atlantis,
 * m3_expressive_dark, lcars_tng). */
static const LpPaletteFamily kComboFamily[12] = {
    LP_PALETTE_FAMILY_DAYLIGHT,
    LP_PALETTE_FAMILY_TERMINAL_NEON,
    LP_PALETTE_FAMILY_CONSOLE_AMBER,
    LP_PALETTE_FAMILY_TERMINAL_NEON,
    LP_PALETTE_FAMILY_TERMINAL_NEON,
    LP_PALETTE_FAMILY_DAYLIGHT,
    LP_PALETTE_FAMILY_CONSOLE_AMBER,
    LP_PALETTE_FAMILY_METAL_JEWEL,
    LP_PALETTE_FAMILY_DAYLIGHT,
    LP_PALETTE_FAMILY_CONSOLE_AMBER,
    LP_PALETTE_FAMILY_TERMINAL_NEON,
    LP_PALETTE_FAMILY_CONSOLE_AMBER,
};

static const char* kComboFamilyLabel[12] = {
    "Daylight", "Terminal & Neon", "Console & Amber",
    "Terminal & Neon", "Terminal & Neon", "Daylight",
    "Console & Amber", "Metal & Jewel", "Daylight",
    "Console & Amber", "Terminal & Neon", "Console & Amber",
};

/* Swatch tokens (bg/pri/sec) for the two NEW palettes that
 * ride the featured-combo strip — transcribed from the
 * c337 theme harness table (Palettes.kt at a60b1d1c).
 * The strip draws exactly these 3 dots per chip. */
struct PickerSwatch {
    const char* key;
    uint32_t bg, pri, sec;
};

static const PickerSwatch kComboSwatch[2] = {
    { "pipboy_green", 0xFF040D06u, 0xFF20FF6Bu, 0xFF38E89Au },
    { "pipboy_amber", 0xFF100A03u, 0xFFFFB642u, 0xFFFF9642u },
};

int main() {
    char name[160];
    char buf[256];

    /* ---- wireframe corner radius: exact, every chrome -- */
    for (int i = 0; i < 12; i++) {
        LpLayoutNavChrome c = kChromes[i];
        std::snprintf(name, sizeof(name), "wireframeRadius %s is %.0f",
                      chrome_name(c), (double)want_radius(c));
        check_float(name, lp_appearance_wireframe_corner_radius(c),
                    want_radius(c));
    }
    check_float("wireframeRadius NONE is UNPINNED (-1)",
                lp_appearance_wireframe_corner_radius(
                    LP_NAV_CHROME_NONE),
                LP_THEME_VALUE_UNPINNED);
    check_float("wireframeRadius chrome 99 is UNPINNED (-1)",
                lp_appearance_wireframe_corner_radius(
                    (LpLayoutNavChrome)99),
                LP_THEME_VALUE_UNPINNED);

    /* ---- wireframe frame background: black iff LCARS ---- */
    for (int i = 0; i < 12; i++) {
        LpLayoutNavChrome c = kChromes[i];
        std::snprintf(name, sizeof(name), "frameBgBlack %s is %d",
                      chrome_name(c),
                      c == LP_NAV_CHROME_LCARS_SPLIT_FRAME ? 1 : 0);
        check_int(name,
                  lp_appearance_wireframe_frame_bg_black(c),
                  c == LP_NAV_CHROME_LCARS_SPLIT_FRAME ? 1 : 0);
    }
    check_int("frameBgBlack NONE is -1",
              lp_appearance_wireframe_frame_bg_black(
                  LP_NAV_CHROME_NONE),
              -1);
    check_int("frameBgBlack chrome 99 is -1",
              lp_appearance_wireframe_frame_bg_black(
                  (LpLayoutNavChrome)99),
              -1);

    /* ---- wireframe op counts: exact, every chrome ------ */
    for (int i = 0; i < 12; i++) {
        LpLayoutNavChrome c = kChromes[i];
        int32_t count = -1;
        std::snprintf(name, sizeof(name), "wireframeOpCount %s rc",
                      chrome_name(c));
        check_status(name, lp_appearance_wireframe_op_count(c, &count),
                     LP_OK);
        std::snprintf(name, sizeof(name), "wireframeOpCount %s is %d",
                      chrome_name(c), (int)want_op_count(c));
        check_int(name, count, want_op_count(c));
    }
    {
        int32_t count = -1;
        check_status("wireframeOpCount NULL out",
                     lp_appearance_wireframe_op_count(
                         LP_NAV_CHROME_PIP_BOY, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("wireframeOpCount NONE",
                     lp_appearance_wireframe_op_count(
                         LP_NAV_CHROME_NONE, &count),
                     LP_INVALID_ARGUMENT);
        check_status("wireframeOpCount chrome 99",
                     lp_appearance_wireframe_op_count(
                         (LpLayoutNavChrome)99, &count),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- wireframe ops: every op, every chrome ---------
     * Expected values are built inline per chrome below
     * (transcribed from the diff / parent blob). */
    {
        LpAppearanceWireframeOp got{};
        LpAppearanceWireframeOp want{};
        /* BOTTOM_DOCK (parent anchor) */
        want = eop(E_RR, E_S, E_ABS(3.0f), E_ABS(3.0f), E_WMIN(6.0f),
                   E_HMIN(13.0f), 0.0f, 4.0f, 1.0f);
        check_status("op BOTTOM_DOCK[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_DOCK, 0, &got),
                     LP_OK);
        check_op("op BOTTOM_DOCK[0] surface viewport", got, want);
        want = eop(E_RR, E_A, E_ABS(6.0f), E_HMIN(8.0f), E_WMIN(12.0f),
                   E_ABS(5.0f), 0.0f, 4.0f, 1.0f);
        check_status("op BOTTOM_DOCK[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_DOCK, 1, &got),
                     LP_OK);
        check_op("op BOTTOM_DOCK[1] accent dock pill", got, want);
        /* ORBITAL_HUD (parent anchor) */
        want = eop(E_RR, E_M, E_ABS(8.0f), E_ABS(2.0f), E_WMIN(16.0f),
                   E_ABS(3.0f), 0.0f, 3.0f, 1.0f);
        check_status("op ORBITAL_HUD[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_ORBITAL_HUD, 0, &got),
                     LP_OK);
        check_op("op ORBITAL_HUD[0] muted top bar", got, want);
        want = eop(E_RR, E_S, E_ABS(3.0f), E_ABS(7.0f), E_WMIN(6.0f),
                   E_HMIN(15.0f), 0.0f, 6.0f, 1.0f);
        check_status("op ORBITAL_HUD[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_ORBITAL_HUD, 1, &got),
                     LP_OK);
        check_op("op ORBITAL_HUD[1] surface viewport", got, want);
        want = eop(E_RR, E_A, E_ABS(9.0f), E_HMIN(6.0f), E_WMIN(18.0f),
                   E_ABS(4.0f), 0.0f, 4.0f, 1.0f);
        check_status("op ORBITAL_HUD[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_ORBITAL_HUD, 2, &got),
                     LP_OK);
        check_op("op ORBITAL_HUD[2] accent dock pill", got, want);
        /* COMPACT_DOCK (parent anchor) */
        want = eop(E_RT, E_M, E_ABS(2.0f), E_ABS(2.0f), E_WMIN(4.0f),
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op COMPACT_DOCK[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_COMPACT_DOCK, 0, &got),
                     LP_OK);
        check_op("op COMPACT_DOCK[0] muted top bar", got, want);
        want = eop(E_RT, E_S, E_ABS(2.0f), E_ABS(6.0f), E_WMIN(4.0f),
                   E_HMIN(12.0f), 0.0f, 0.0f, 1.0f);
        check_status("op COMPACT_DOCK[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_COMPACT_DOCK, 1, &got),
                     LP_OK);
        check_op("op COMPACT_DOCK[1] surface viewport", got, want);
        want = eop(E_RR, E_A, E_ABS(4.0f), E_HMIN(5.0f), E_WMIN(8.0f),
                   E_ABS(3.0f), 0.0f, 2.0f, 1.0f);
        check_status("op COMPACT_DOCK[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_COMPACT_DOCK, 2, &got),
                     LP_OK);
        check_op("op COMPACT_DOCK[2] accent dock pill", got, want);
        /* BOTTOM_TERMINAL (parent anchor) */
        want = eop(E_RT, E_M, E_ABS(2.0f), E_ABS(2.0f), E_WMIN(4.0f),
                   E_ABS(5.0f), 0.0f, 0.0f, 1.0f);
        check_status("op BOTTOM_TERMINAL[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_TERMINAL, 0, &got),
                     LP_OK);
        check_op("op BOTTOM_TERMINAL[0] muted top bar", got, want);
        want = eop(E_RT, E_S, E_ABS(2.0f), E_ABS(9.0f), E_WMIN(4.0f),
                   E_HMIN(18.0f), 0.0f, 0.0f, 1.0f);
        check_status("op BOTTOM_TERMINAL[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_TERMINAL, 1, &got),
                     LP_OK);
        check_op("op BOTTOM_TERMINAL[1] surface screen", got, want);
        want = eop(E_RT, E_A, E_ABS(2.0f), E_HMIN(7.0f), E_WMIN(4.0f),
                   E_ABS(5.0f), 0.0f, 0.0f, 1.0f);
        check_status("op BOTTOM_TERMINAL[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_TERMINAL, 2, &got),
                     LP_OK);
        check_op("op BOTTOM_TERMINAL[2] accent bottom bar", got, want);
        /* LCARS_SPLIT_FRAME (parent anchor) */
        want = eop(E_RR, E_A, E_ABS(2.0f), E_ABS(2.0f), E_WMIN(4.0f),
                   E_ABS(6.0f), 0.0f, 4.0f, 1.0f);
        check_status("op LCARS[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 0, &got),
                     LP_OK);
        check_op("op LCARS[0] accent top bar", got, want);
        want = eop(E_RR, E_A, E_ABS(2.0f), E_ABS(2.0f), E_ABS(11.0f),
                   E_FRH(0.48f), 0.0f, 4.0f, 1.0f);
        check_status("op LCARS[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 1, &got),
                     LP_OK);
        check_op("op LCARS[1] accent left column", got, want);
        want = eop(E_RR, E_T, E_ABS(2.0f), E_FRH(0.56f), E_ABS(11.0f),
                   E_FRH(0.40f), 0.0f, 4.0f, 1.0f);
        check_status("op LCARS[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 2, &got),
                     LP_OK);
        check_op("op LCARS[2] tertiary left column", got, want);
        want = eop(E_RT, E_S, E_ABS(16.0f), E_ABS(11.0f), E_WMIN(18.0f),
                   E_HMIN(13.0f), 0.0f, 0.0f, 1.0f);
        check_status("op LCARS[3] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 3, &got),
                     LP_OK);
        check_op("op LCARS[3] surface viewport", got, want);
        /* TOP_PIVOT (parent anchor) */
        want = eop(E_RT, E_A, E_ABS(2.0f), E_ABS(3.0f), E_FRW(0.45f),
                   E_ABS(4.0f), 0.0f, 0.0f, 1.0f);
        check_status("op TOP_PIVOT[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_TOP_PIVOT, 0, &got),
                     LP_OK);
        check_op("op TOP_PIVOT[0] accent top bar", got, want);
        want = eop(E_RT, E_M, E_FRW(0.52f), E_ABS(3.0f), E_FRW(0.35f),
                   E_ABS(4.0f), 0.0f, 0.0f, 1.0f);
        check_status("op TOP_PIVOT[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_TOP_PIVOT, 1, &got),
                     LP_OK);
        check_op("op TOP_PIVOT[1] muted top bar", got, want);
        want = eop(E_RT, E_A, E_ABS(2.0f), E_ABS(9.0f), E_FRW(0.35f),
                   E_ABS(2.0f), 0.0f, 0.0f, 1.0f);
        check_status("op TOP_PIVOT[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_TOP_PIVOT, 2, &got),
                     LP_OK);
        check_op("op TOP_PIVOT[2] accent rule", got, want);
        want = eop(E_RT, E_S, E_ABS(2.0f), E_ABS(13.0f), E_WMIN(4.0f),
                   E_HMIN(15.0f), 0.0f, 0.0f, 1.0f);
        check_status("op TOP_PIVOT[3] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_TOP_PIVOT, 3, &got),
                     LP_OK);
        check_op("op TOP_PIVOT[3] surface viewport", got, want);
        /* LEFT_RAIL (parent anchor) */
        want = eop(E_RT, E_A, E_ABS(2.0f), E_ABS(2.0f), E_ABS(10.0f),
                   E_HMIN(4.0f), 0.0f, 0.0f, 1.0f);
        check_status("op LEFT_RAIL[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LEFT_RAIL, 0, &got),
                     LP_OK);
        check_op("op LEFT_RAIL[0] accent rail", got, want);
        want = eop(E_LN, E_M, E_ABS(14.0f), E_ABS(2.0f), E_ABS(14.0f),
                   E_HMIN(2.0f), 1.5f, 0.0f, 1.0f);
        check_status("op LEFT_RAIL[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LEFT_RAIL, 1, &got),
                     LP_OK);
        check_op("op LEFT_RAIL[1] muted divider line", got, want);
        want = eop(E_RT, E_S, E_ABS(16.0f), E_ABS(2.0f), E_WMIN(18.0f),
                   E_HMIN(4.0f), 0.0f, 0.0f, 1.0f);
        check_status("op LEFT_RAIL[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LEFT_RAIL, 2, &got),
                     LP_OK);
        check_op("op LEFT_RAIL[2] surface viewport", got, want);
        /* BOTTOM_EDITORIAL (parent anchor) */
        want = eop(E_LN, E_A, E_ABS(3.0f), E_ABS(7.0f), E_WMIN(3.0f),
                   E_ABS(7.0f), 1.5f, 0.0f, 1.0f);
        check_status("op BOTTOM_EDITORIAL[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_EDITORIAL, 0, &got),
                     LP_OK);
        check_op("op BOTTOM_EDITORIAL[0] accent top rule", got, want);
        want = eop(E_RT, E_S, E_ABS(3.0f), E_ABS(10.0f), E_WMIN(6.0f),
                   E_HMIN(18.0f), 0.0f, 0.0f, 1.0f);
        check_status("op BOTTOM_EDITORIAL[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_EDITORIAL, 1, &got),
                     LP_OK);
        check_op("op BOTTOM_EDITORIAL[1] surface viewport", got, want);
        want = eop(E_LN, E_A, E_ABS(3.0f), E_HMIN(6.0f), E_WMIN(3.0f),
                   E_HMIN(6.0f), 2.0f, 0.0f, 1.0f);
        check_status("op BOTTOM_EDITORIAL[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_BOTTOM_EDITORIAL, 2, &got),
                     LP_OK);
        check_op("op BOTTOM_EDITORIAL[2] accent bottom rule", got, want);
        /* PIP_BOY (new in a60b1d1c, 8 ops) */
        want = eop(E_LN, E_A, E_ABS(2.0f), E_ABS(7.0f), E_WMIN(2.0f),
                   E_ABS(7.0f), 1.5f, 0.0f, 1.0f);
        check_status("op PIP_BOY[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 0, &got),
                     LP_OK);
        check_op("op PIP_BOY[0] accent tab line", got, want);
        want = eop(E_RT, E_A, E_ABS(4.0f), E_ABS(3.0f), E_FRW(0.28f),
                   E_ABS(4.0f), 0.0f, 0.0f, 1.0f);
        check_status("op PIP_BOY[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 1, &got),
                     LP_OK);
        check_op("op PIP_BOY[1] accent tab block", got, want);
        want = eop(E_RT, E_S, E_ABS(2.0f), E_ABS(9.0f), E_WMIN(4.0f),
                   E_HMIN(16.0f), 0.0f, 0.0f, 1.0f);
        check_status("op PIP_BOY[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 2, &got),
                     LP_OK);
        check_op("op PIP_BOY[2] surface screen", got, want);
        want = eop(E_LN, E_A, E_ABS(3.0f), E_FRH(0.42f), E_WMIN(3.0f),
                   E_FRH(0.42f), 1.0f, 0.0f, 0.25f);
        check_status("op PIP_BOY[3] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 3, &got),
                     LP_OK);
        check_op("op PIP_BOY[3] scanline 0.42 alpha 0.25", got, want);
        want = eop(E_LN, E_A, E_ABS(3.0f), E_FRH(0.58f), E_WMIN(3.0f),
                   E_FRH(0.58f), 1.0f, 0.0f, 0.25f);
        check_status("op PIP_BOY[4] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 4, &got),
                     LP_OK);
        check_op("op PIP_BOY[4] scanline 0.58 alpha 0.25", got, want);
        want = eop(E_RT, E_A, E_ABS(2.0f), E_HMIN(5.0f),
                   1.0f / 3.0f, -8.0f / 3.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op PIP_BOY[5] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 5, &got),
                     LP_OK);
        check_op("op PIP_BOY[5] segment 0 accent", got, want);
        want = eop(E_RT, E_M,
                   1.0f / 3.0f, 4.0f / 3.0f, LP_APPEARANCE_BASE_W,
                   E_HMIN(5.0f),
                   1.0f / 3.0f, -8.0f / 3.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op PIP_BOY[6] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 6, &got),
                     LP_OK);
        check_op("op PIP_BOY[6] segment 1 muted", got, want);
        want = eop(E_RT, E_M,
                   2.0f / 3.0f, 2.0f / 3.0f, LP_APPEARANCE_BASE_W,
                   E_HMIN(5.0f),
                   1.0f / 3.0f, -8.0f / 3.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op PIP_BOY[7] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 7, &got),
                     LP_OK);
        check_op("op PIP_BOY[7] segment 2 muted", got, want);
        /* STARGATE_COMMAND (new in a60b1d1c, 9 ops) */
        want = eop(E_RT, E_M,
                   0.0f, 2.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 0, &got),
                     LP_OK);
        check_op("op STARGATE[0] chevron 0 muted", got, want);
        want = eop(E_RT, E_M,
                   1.0f / 7.0f, 11.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 1, &got),
                     LP_OK);
        check_op("op STARGATE[1] chevron 1 muted", got, want);
        want = eop(E_RT, E_A,
                   2.0f / 7.0f, 8.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 2, &got),
                     LP_OK);
        check_op("op STARGATE[2] chevron 2 ACCENT", got, want);
        want = eop(E_RT, E_M,
                   3.0f / 7.0f, 5.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[3] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 3, &got),
                     LP_OK);
        check_op("op STARGATE[3] chevron 3 muted", got, want);
        want = eop(E_RT, E_M,
                   4.0f / 7.0f, 2.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[4] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 4, &got),
                     LP_OK);
        check_op("op STARGATE[4] chevron 4 muted", got, want);
        want = eop(E_RT, E_M,
                   5.0f / 7.0f, -1.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[5] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 5, &got),
                     LP_OK);
        check_op("op STARGATE[5] chevron 5 muted", got, want);
        want = eop(E_RT, E_M,
                   6.0f / 7.0f, -4.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(2.0f),
                   1.0f / 7.0f, -10.0f / 7.0f, LP_APPEARANCE_BASE_W,
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[6] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 6, &got),
                     LP_OK);
        check_op("op STARGATE[6] chevron 6 muted", got, want);
        want = eop(E_RT, E_S, E_ABS(2.0f), E_ABS(7.0f), E_WMIN(4.0f),
                   E_HMIN(14.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[7] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 7, &got),
                     LP_OK);
        check_op("op STARGATE[7] surface viewport", got, want);
        want = eop(E_RT, E_A, E_ABS(2.0f), E_HMIN(5.0f), E_WMIN(4.0f),
                   E_ABS(3.0f), 0.0f, 0.0f, 1.0f);
        check_status("op STARGATE[8] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_STARGATE_COMMAND, 8, &got),
                     LP_OK);
        check_op("op STARGATE[8] accent dock bar", got, want);
        /* LIQUID_GLASS (new in a60b1d1c, 3 ops) */
        want = eop(E_RR, E_A, E_ABS(5.0f), E_ABS(2.0f), E_WMIN(10.0f),
                   E_ABS(5.0f), 0.0f, 6.0f, 0.45f);
        check_status("op LIQUID_GLASS[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LIQUID_GLASS, 0, &got),
                     LP_OK);
        check_op("op LIQUID_GLASS[0] canopy alpha 0.45 r6", got, want);
        want = eop(E_RR, E_S, E_ABS(3.0f), E_ABS(9.0f), E_WMIN(6.0f),
                   E_HMIN(17.0f), 0.0f, 6.0f, 1.0f);
        check_status("op LIQUID_GLASS[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LIQUID_GLASS, 1, &got),
                     LP_OK);
        check_op("op LIQUID_GLASS[1] surface viewport r6", got, want);
        want = eop(E_RR, E_A, E_ABS(6.0f), E_HMIN(7.0f), E_WMIN(12.0f),
                   E_ABS(5.0f), 0.0f, 8.0f, 1.0f);
        check_status("op LIQUID_GLASS[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_LIQUID_GLASS, 2, &got),
                     LP_OK);
        check_op("op LIQUID_GLASS[2] accent dock pill r8", got, want);
        /* M3_EXPRESSIVE (new in a60b1d1c, 3 ops) */
        want = eop(E_RR, E_S, E_ABS(2.0f), E_ABS(3.0f), E_WMIN(4.0f),
                   E_HMIN(11.0f), 0.0f, 6.0f, 1.0f);
        check_status("op M3[0] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_M3_EXPRESSIVE, 0, &got),
                     LP_OK);
        check_op("op M3[0] surface viewport r6", got, want);
        want = eop(E_RT, E_M, E_ABS(2.0f), E_HMIN(7.0f), E_WMIN(4.0f),
                   E_ABS(5.0f), 0.0f, 0.0f, 0.5f);
        check_status("op M3[1] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_M3_EXPRESSIVE, 1, &got),
                     LP_OK);
        check_op("op M3[1] muted bar alpha 0.5", got, want);
        want = eop(E_RR, E_A, E_FRW(0.16f), E_HMIN(6.0f), E_FRW(0.28f),
                   E_ABS(3.5f), 0.0f, 4.0f, 1.0f);
        check_status("op M3[2] rc",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_M3_EXPRESSIVE, 2, &got),
                     LP_OK);
        check_op("op M3[2] accent pill r4", got, want);
        /* op(): invalid inputs */
        check_status("op NULL out",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 0, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("op NONE",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_NONE, 0, &got),
                     LP_INVALID_ARGUMENT);
        check_status("op chrome 99",
                     lp_appearance_wireframe_op(
                         (LpLayoutNavChrome)99, 0, &got),
                     LP_INVALID_ARGUMENT);
        check_status("op index -1",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, -1, &got),
                     LP_INVALID_ARGUMENT);
        check_status("op index == count",
                     lp_appearance_wireframe_op(
                         LP_NAV_CHROME_PIP_BOY, 8, &got),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- live preview card: border width ----------------- */
    check_float("liveBorder 1.5 stays 1.5",
                lp_appearance_live_preview_border_width(1.5f), 1.5f);
    check_float("liveBorder 1.25 stays 1.25",
                lp_appearance_live_preview_border_width(1.25f), 1.25f);
    check_float("liveBorder 1.0 stays 1.0",
                lp_appearance_live_preview_border_width(1.0f), 1.0f);
    check_float("liveBorder 0.5 coerces to 1.0",
                lp_appearance_live_preview_border_width(0.5f), 1.0f);
    check_float("liveBorder 0 coerces to 1.0",
                lp_appearance_live_preview_border_width(0.0f), 1.0f);
    check_float("liveBorder -2 coerces to 1.0",
                lp_appearance_live_preview_border_width(-2.0f), 1.0f);

    /* ---- live preview card: title ------------------------ */
    {
        /* The middle dot is U+00B7 (0xC2 0xB7 in UTF-8). */
        check_status("liveTitle PIP_BOY rc",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_PIP_BOY, "Pip-Boy",
                         "Pip-Boy 3000 Green", buf, sizeof(buf)),
                     LP_OK);
        check_str("liveTitle PIP_BOY bracketed",
                  buf, "[ Pip-Boy \xc2\xb7 Pip-Boy 3000 Green ]");
        check_status("liveTitle BOTTOM_DOCK rc",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_BOTTOM_DOCK, "Polished",
                         "Ink", buf, sizeof(buf)),
                     LP_OK);
        check_str("liveTitle plain", buf, "Polished \xc2\xb7 Ink");
        check_status("liveTitle LCARS rc",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, "LCARS",
                         "LCARS TNG", buf, sizeof(buf)),
                     LP_OK);
        check_str("liveTitle LCARS plain", buf, "LCARS \xc2\xb7 LCARS TNG");
        check_status("liveTitle too-small buffer",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_PIP_BOY, "Pip-Boy",
                         "Pip-Boy 3000 Green", buf, 10),
                     LP_INVALID_ARGUMENT);
        check_status("liveTitle NULL layout",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_PIP_BOY, nullptr,
                         "Pip-Boy 3000 Green", buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("liveTitle NONE",
                     lp_appearance_live_preview_title(
                         LP_NAV_CHROME_NONE, "Pip-Boy",
                         "Pip-Boy 3000 Green", buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- live preview card: second badge ----------------- */
    {
        LpAppearancePreviewBadge b{};
        check_status("liveBadge PIP_BOY CRT ON rc",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_PIP_BOY, 1, 0, &b),
                     LP_OK);
        checks++;
        const int on_ok = b.kind == LP_APPEARANCE_BADGE_CRT &&
                          b.role == LP_APPEARANCE_BADGE_OK &&
                          std::strcmp(b.text, "CRT ON") == 0;
        std::printf("  [%s] liveBadge PIP_BOY CRT ON / role OK\n",
                    on_ok ? "ok" : "FAIL");
        if (!on_ok) failures++;
        check_status("liveBadge PIP_BOY CRT OFF rc",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_PIP_BOY, 0, 0, &b),
                     LP_OK);
        checks++;
        const int off_ok = b.kind == LP_APPEARANCE_BADGE_CRT &&
                           b.role == LP_APPEARANCE_BADGE_MUTED &&
                           std::strcmp(b.text, "CRT OFF") == 0;
        std::printf("  [%s] liveBadge PIP_BOY CRT OFF / role MUTED\n",
                    off_ok ? "ok" : "FAIL");
        if (!off_ok) failures++;
        check_status("liveBadge LCARS Daylight rc",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 1, 1, &b),
                     LP_OK);
        checks++;
        const int day_ok =
            b.kind == LP_APPEARANCE_BADGE_DAYLIGHT_DARK &&
            b.role == LP_APPEARANCE_BADGE_INFO &&
            std::strcmp(b.text, "Daylight") == 0;
        std::printf("  [%s] liveBadge non-PipBoy Daylight / role INFO\n",
                    day_ok ? "ok" : "FAIL");
        if (!day_ok) failures++;
        check_status("liveBadge STARGATE Dark rc",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_STARGATE_COMMAND, 0, 0, &b),
                     LP_OK);
        checks++;
        const int dark_ok =
            b.kind == LP_APPEARANCE_BADGE_DAYLIGHT_DARK &&
            b.role == LP_APPEARANCE_BADGE_INFO &&
            std::strcmp(b.text, "Dark") == 0;
        std::printf("  [%s] liveBadge non-PipBoy Dark / role INFO\n",
                    dark_ok ? "ok" : "FAIL");
        if (!dark_ok) failures++;
        check_status("liveBadge NULL out",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_PIP_BOY, 1, 0, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("liveBadge NONE",
                     lp_appearance_live_preview_second_badge(
                         LP_NAV_CHROME_NONE, 1, 0, &b),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- live preview card: CRT overlay ------------------ */
    check_int("crtOverlay PIP_BOY+on is 1",
              lp_appearance_live_preview_crt_overlay(
                  LP_NAV_CHROME_PIP_BOY, 1),
              1);
    check_int("crtOverlay PIP_BOY+off is 0",
              lp_appearance_live_preview_crt_overlay(
                  LP_NAV_CHROME_PIP_BOY, 0),
              0);
    check_int("crtOverlay LIQUID_GLASS+on is 0",
              lp_appearance_live_preview_crt_overlay(
                  LP_NAV_CHROME_LIQUID_GLASS, 1),
              0);

    /* ---- featured combos: catalogue ---------------------- */
    check_int("featuredComboCount is 12",
              lp_appearance_featured_combo_count(), 12);
    {
        /* Cycle 370 (Android 853f4c00, D-C370-7): 12 combos
         * in LayoutPacks.kt head source order. */
        static const char* kIds[12] = {
            "liquid_glass_light", "pipboy_3000", "mojave_amber",
            "metro_zune_hd", "winamp_classic_combo", "win95_desktop",
            "frutiger_aero_glass", "psp_xmb_wave", "mac_aqua_gel",
            "stargate_atlantis", "m3_expressive_dark", "lcars_tng",
        };
        static const char* kLabels[12] = {
            "Liquid Glass", "Pip-Boy 3000", "Mojave Amber",
            "Zune Metro", "Winamp 2.x", "Windows 95",
            "Frutiger Aero", "PSP XMB", "Mac OS Aqua",
            "Stargate Atlantis", "M3 Expressive", "LCARS TNG",
        };
        static const char* kLayouts[12] = {
            "liquid_glass", "pipboy", "pipboy",
            "metro", "winamp", "win95",
            "frutiger_aero", "psp_xmb", "mac_aqua",
            "stargate", "m3_expressive", "lcars",
        };
        static const char* kPalettes[12] = {
            "liquid_glass", "pipboy_green", "pipboy_amber",
            "metro_zune", "winamp_classic", "win95_classic",
            "aero_aurora", "xmb_wave", "aqua_pinstripe",
            "stargate_atlantis", "material_design_dark", "lcars_tng",
        };
        LpAppearanceFeaturedCombo combo{};
        for (int i = 0; i < 12; i++) {
            std::snprintf(name, sizeof(name),
                          "featuredCombo[%d] rc", i);
            check_status(name, lp_appearance_featured_combo_at(i, &combo),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "featuredCombo[%d] id", i);
            check_str(name, combo.id, kIds[i]);
            std::snprintf(name, sizeof(name),
                          "featuredCombo[%d] label", i);
            check_str(name, combo.label, kLabels[i]);
            std::snprintf(name, sizeof(name),
                          "featuredCombo[%d] layout_key", i);
            check_str(name, combo.layout_key, kLayouts[i]);
            std::snprintf(name, sizeof(name),
                          "featuredCombo[%d] palette_key", i);
            check_str(name, combo.palette_key, kPalettes[i]);
        }
        check_status("featuredCombo index -1",
                     lp_appearance_featured_combo_at(-1, &combo),
                     LP_INVALID_ARGUMENT);
        check_status("featuredCombo index 12",
                     lp_appearance_featured_combo_at(12, &combo),
                     LP_INVALID_ARGUMENT);
        check_status("featuredCombo NULL out",
                     lp_appearance_featured_combo_at(0, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- featured combos: selection rule ----------------- */
    {
        int32_t sel = -1;
        check_status("comboSelected match rc",
                     lp_appearance_featured_combo_is_selected(
                         1, "pipboy", "pipboy_green", &sel),
                     LP_OK);
        check_int("comboSelected match is 1", sel, 1);
        check_status("comboSelected layout mismatch rc",
                     lp_appearance_featured_combo_is_selected(
                         1, "stargate", "pipboy_green", &sel),
                     LP_OK);
        check_int("comboSelected layout mismatch is 0", sel, 0);
        check_status("comboSelected palette mismatch rc",
                     lp_appearance_featured_combo_is_selected(
                         1, "pipboy", "pipboy_amber", &sel),
                     LP_OK);
        check_int("comboSelected palette mismatch is 0", sel, 0);
        check_status("comboSelected both mismatch rc",
                     lp_appearance_featured_combo_is_selected(
                         5, "pipboy", "pipboy_green", &sel),
                     LP_OK);
        check_int("comboSelected both mismatch is 0", sel, 0);
        check_status("comboSelected index 12",
                     lp_appearance_featured_combo_is_selected(
                         12, "pipboy", "pipboy_green", &sel),
                     LP_INVALID_ARGUMENT);
        check_status("comboSelected NULL layout",
                     lp_appearance_featured_combo_is_selected(
                         1, nullptr, "pipboy_green", &sel),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- layout-pack section title / subtitle ------------ */
    check_status("sectionTitle (12) rc",
                 lp_appearance_layout_pack_section_title(12, buf,
                                                         sizeof(buf)),
                 LP_OK);
    check_str("sectionTitle (12)", buf, "Layout Pack (12)");
    check_status("sectionTitle (1) rc",
                 lp_appearance_layout_pack_section_title(1, buf,
                                                         sizeof(buf)),
                 LP_OK);
    check_str("sectionTitle (1)", buf, "Layout Pack (1)");
    check_status("sectionTitle count 0",
                 lp_appearance_layout_pack_section_title(0, buf,
                                                         sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("sectionTitle NULL out",
                 lp_appearance_layout_pack_section_title(12, nullptr,
                                                         sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("sectionTitle too-small buffer",
                 lp_appearance_layout_pack_section_title(12, buf, 8),
                 LP_INVALID_ARGUMENT);
    check_status("sectionSubtitle (41) rc",
                 lp_appearance_layout_pack_section_subtitle(
                     41, buf, sizeof(buf)),
                 LP_OK);
    check_str("sectionSubtitle (41)", buf,
              "Structural geometry, framing, typography and navigation "
              "chrome \xe2\x80\x94 pairs independently with any of the "
              "41 colour presets.");
    check_status("sectionSubtitle (51) rc",
                 lp_appearance_layout_pack_section_subtitle(
                     51, buf, sizeof(buf)),
                 LP_OK);
    check_str("sectionSubtitle (51)", buf,
              "Structural geometry, framing, typography and navigation "
              "chrome \xe2\x80\x94 pairs independently with any of the "
              "51 colour presets.");
    check_status("sectionSubtitle (56) rc",
                 lp_appearance_layout_pack_section_subtitle(
                     56, buf, sizeof(buf)),
                 LP_OK);
    check_str("sectionSubtitle (56)", buf,
              "Structural geometry, framing, typography and navigation "
              "chrome \xe2\x80\x94 pairs independently with any of the "
              "56 colour presets.");
    check_status("sectionSubtitle count 0",
                 lp_appearance_layout_pack_section_subtitle(
                     0, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("sectionSubtitle too-small buffer",
                 lp_appearance_layout_pack_section_subtitle(
                     41, buf, 10),
                 LP_INVALID_ARGUMENT);

    /* ---- CRT switch row: visibility + strings + state ---- */
    check_int("crtSwitch PIP_BOY+handler is 1",
              lp_appearance_crt_switch_visible(LP_NAV_CHROME_PIP_BOY, 1),
              1);
    check_int("crtSwitch PIP_BOY no handler is 0",
              lp_appearance_crt_switch_visible(LP_NAV_CHROME_PIP_BOY, 0),
              0);
    check_int("crtSwitch STARGATE+handler is 0",
              lp_appearance_crt_switch_visible(
                  LP_NAV_CHROME_STARGATE_COMMAND, 1),
              0);
    check_str("crtSwitch title verbatim",
              LP_APPEARANCE_CRT_SWITCH_TITLE,
              "CRT scanlines & phosphor vignette");
    check_str("crtSwitch summary verbatim",
              LP_APPEARANCE_CRT_SWITCH_SUMMARY,
              "Subtle retro CRT texture over Pip-Boy chrome");
    check_str("crtSwitch test tag verbatim",
              LP_APPEARANCE_CRT_SWITCH_TEST_TAG,
              "appearance_crt_scanlines_switch");
    {
        LpAppearanceCrtState st{-1};
        check_int("crtState unset is_enabled 0",
                  lp_appearance_crt_is_enabled(&st), 0);
        check_status("crtSet 1 rc", lp_appearance_crt_set(&st, 1), LP_OK);
        check_int("crtState set 1 is_enabled 1",
                  lp_appearance_crt_is_enabled(&st), 1);
        check_status("crtSet 0 rc", lp_appearance_crt_set(&st, 0), LP_OK);
        check_int("crtState set 0 is_enabled 0",
                  lp_appearance_crt_is_enabled(&st), 0);
        check_status("crtSet 2 invalid",
                     lp_appearance_crt_set(&st, 2), LP_INVALID_ARGUMENT);
        check_status("crtSet NULL state",
                     lp_appearance_crt_set(nullptr, 1),
                     LP_INVALID_ARGUMENT);
        check_int("crtState NULL is_enabled 0",
                  lp_appearance_crt_is_enabled(nullptr), 0);
    }

    /* ---- D-C350-8 CLOSED (cycle 355): palette parity in the picker ----
     * The 10 new palettes + family() sets land here as
     * VERIFIED CONSUMPTION of the cycle-337 theme
     * catalogue: colour values live in lp_theme_* (the
     * c337 harness pins all 230 token values) and are
     * NOT duplicated in this file. What this section
     * pins is the picker's side: its count is 56, the 12
     * featured-combo palettes resolve in the picker
     * catalogue with their families + labels + swatch
     * tokens, the 10 new palettes' identity is present,
     * and the full 56-key family partition matches the
     * trunk family() rule with zero drift. by_key falls
     * back to a default on an unknown key and still
     * returns 0, so every "resolves" check below pairs
     * the rc with a key round-trip — the round-trip is
     * the proof, not the rc. */
    check_int("pickerPaletteCount LP_APPEARANCE_PALETTE_COUNT is 56",
              LP_APPEARANCE_PALETTE_COUNT, 56);
    check_int("pickerPaletteCount equals LP_THEME_PALETTE_COUNT",
              LP_APPEARANCE_PALETTE_COUNT, LP_THEME_PALETTE_COUNT);
    {
        int count = -1;
        check_int("pickerPaletteCount lp_theme_palette_count rc",
                  lp_theme_palette_count(&count), 0);
        check_int("pickerPaletteCount lp_theme_palette_count is 56",
                  count, 56);
    }
    check_status("sectionSubtitle (LP_APPEARANCE_PALETTE_COUNT) rc",
                 lp_appearance_layout_pack_section_subtitle(
                     LP_APPEARANCE_PALETTE_COUNT, buf, sizeof(buf)),
                 LP_OK);
    check_str("sectionSubtitle Linux count is 56 colour presets.", buf,
              "Structural geometry, framing, typography and navigation "
              "chrome \xe2\x80\x94 pairs independently with any of the "
              "56 colour presets.");

    /* ---- D-C350-8: the 10 new palettes' identity ------------ */
    for (int i = 0; i < 10; i++) {
        const PickerNewPalette& e = kPickerNew[i];
        LpPaletteDef def{};
        std::snprintf(name, sizeof(name), "pickerNew[%d] by_key rc", i);
        check_int(name, lp_theme_palette_by_key(e.key, &def), 0);
        std::snprintf(name, sizeof(name), "pickerNew %s key round-trip",
                      e.key);
        check_str(name, def.key, e.key);
        std::snprintf(name, sizeof(name), "pickerNew %s name", e.key);
        check_str(name, def.name, e.name);
        std::snprintf(name, sizeof(name), "pickerNew %s light flag",
                      e.key);
        check_int(name, def.light, e.light);
        std::snprintf(name, sizeof(name), "pickerNew %s family", e.key);
        check_int(name, (int32_t)def.family, (int32_t)e.family);
    }

    /* ---- D-C350-8: featured-combo palettes resolve ---------- */
    {
        static const char* kComboPalettes[12] = {
            "liquid_glass", "pipboy_green", "pipboy_amber",
            "metro_zune", "winamp_classic", "win95_classic",
            "aero_aurora", "xmb_wave", "aqua_pinstripe",
            "stargate_atlantis", "material_design_dark", "lcars_tng",
        };
        static const char* kComboLayouts[12] = {
            "liquid_glass", "pipboy", "pipboy",
            "metro", "winamp", "win95",
            "frutiger_aero", "psp_xmb", "mac_aqua",
            "stargate", "m3_expressive", "lcars",
        };
        for (int i = 0; i < 12; i++) {
            LpLayoutPack layout{};
            LpPaletteDef pal{};
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] layout resolves rc", i);
            check_int(name,
                      lp_theme_layout_by_key(kComboLayouts[i], &layout),
                      0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] layout key", i);
            check_str(name, layout.key, kComboLayouts[i]);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] palette resolves rc", i);
            check_int(name,
                      lp_theme_palette_by_key(kComboPalettes[i], &pal),
                      0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] palette key", i);
            check_str(name, pal.key, kComboPalettes[i]);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] palette family", i);
            check_int(name, (int32_t)pal.family,
                      (int32_t)kComboFamily[i]);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] family label rc", i);
            check_int(name,
                      lp_preset_group_label(kComboFamily[i], buf,
                                            sizeof(buf)),
                      0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo[%d] family label", i);
            check_str(name, buf, kComboFamilyLabel[i]);
        }
        /* Live-card title uses the catalogue name: combo 0's
         * palette name is "Pip-Boy 3000 Green" (the name the
         * c350 liveTitle check hardcodes) — the picker must
         * read it from the catalogue, not a second copy. */
        {
            LpPaletteDef green{};
            check_int("pickerCombo liveTitle palette by_key rc",
                      lp_theme_palette_by_key("pipboy_green", &green),
                      0);
            check_status("pickerCombo liveTitle rc",
                         lp_appearance_live_preview_title(
                             LP_NAV_CHROME_PIP_BOY, "Pip-Boy",
                             green.name, buf, sizeof(buf)),
                         LP_OK);
            check_str("pickerCombo liveTitle uses catalogue name",
                      buf, "[ Pip-Boy \xc2\xb7 Pip-Boy 3000 Green ]");
        }
        /* Swatch tokens for the two NEW palettes that ride
         * the featured-combo strip (3 dots: bg/pri/sec). */
        for (int i = 0; i < 2; i++) {
            const PickerSwatch& s = kComboSwatch[i];
            uint32_t v = 0;
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.bg rc", s.key);
            check_int(name,
                      lp_theme_palette_token(s.key, "bg", &v), 0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.bg", s.key);
            check_argb(name, v, s.bg);
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.pri rc", s.key);
            check_int(name,
                      lp_theme_palette_token(s.key, "pri", &v), 0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.pri", s.key);
            check_argb(name, v, s.pri);
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.sec rc", s.key);
            check_int(name,
                      lp_theme_palette_token(s.key, "sec", &v), 0);
            std::snprintf(name, sizeof(name),
                          "pickerCombo swatch %s.sec", s.key);
            check_argb(name, v, s.sec);
        }
    }

    /* ---- D-C350-8: family-set zero-drift cross-check -------- */
    {
        int term = 0, cons = 0, metal = 0, day = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            std::snprintf(name, sizeof(name),
                          "pickerFamily by_index %d rc", i);
            check_int(name, lp_theme_palette_by_index(i, &p), 0);
            std::snprintf(name, sizeof(name),
                          "pickerFamily %s matches trunk rule", p.key);
            check_int(name, (int32_t)p.family,
                      (int32_t)picker_family_for(p.key, p.light));
            switch (p.family) {
                case LP_PALETTE_FAMILY_TERMINAL_NEON: term++; break;
                case LP_PALETTE_FAMILY_CONSOLE_AMBER: cons++; break;
                case LP_PALETTE_FAMILY_METAL_JEWEL: metal++; break;
                case LP_PALETTE_FAMILY_DAYLIGHT: day++; break;
                default: failures++; break;
            }
        }
        check_int("pickerFamily TERMINAL_NEON count is 17", term, 17);
        check_int("pickerFamily TERMINAL_NEON is LP_PRESET_GROUP_COUNT_TERMINAL_NEON",
                  term, LP_PRESET_GROUP_COUNT_TERMINAL_NEON);
        check_int("pickerFamily CONSOLE_AMBER count is 13", cons, 13);
        check_int("pickerFamily CONSOLE_AMBER is LP_PRESET_GROUP_COUNT_CONSOLE_AMBER",
                  cons, LP_PRESET_GROUP_COUNT_CONSOLE_AMBER);
        check_int("pickerFamily METAL_JEWEL count is 13", metal, 13);
        check_int("pickerFamily METAL_JEWEL is LP_PRESET_GROUP_COUNT_METAL_JEWEL",
                  metal, LP_PRESET_GROUP_COUNT_METAL_JEWEL);
        check_int("pickerFamily DAYLIGHT count is 13", day, 13);
        check_int("pickerFamily DAYLIGHT is LP_PRESET_GROUP_COUNT_DAYLIGHT",
                  day, LP_PRESET_GROUP_COUNT_DAYLIGHT);
        check_int("pickerFamily groups sum to 56",
                  term + cons + metal + day, 56);
        {
            static const LpPaletteFamily kFams[5] = {
                LP_PALETTE_FAMILY_ALL,
                LP_PALETTE_FAMILY_TERMINAL_NEON,
                LP_PALETTE_FAMILY_CONSOLE_AMBER,
                LP_PALETTE_FAMILY_METAL_JEWEL,
                LP_PALETTE_FAMILY_DAYLIGHT,
            };
            static const int kFamCounts[5] = { 56, 17, 13, 13, 13 };
            for (int i = 0; i < 5; i++) {
                int c = -1;
                std::snprintf(name, sizeof(name),
                              "pickerFamily lp_preset_group_count[%d] rc",
                              i);
                check_int(name, lp_preset_group_count(kFams[i], &c), 0);
                std::snprintf(name, sizeof(name),
                              "pickerFamily lp_preset_group_count[%d] is %d",
                              i, kFamCounts[i]);
                check_int(name, c, kFamCounts[i]);
            }
        }
    }

    /* ---- V-910.1 non-regression (cycle 348) ---------------- */
    {
        LpNavChromeCorners bar{};
        LpNavChromeCorners feed{};
        check_status("V-910.1 LCARS chat bar shape rc",
                     lp_nav_chrome_chat_bar_shape(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 16.0f, 22.0f,
                         &bar),
                     LP_OK);
        checks++;
        const int bar_ok = bar.is_rectangle == 0 &&
                           std::fabs(bar.top_start_dp - 20.0f) < 1e-5f &&
                           std::fabs(bar.top_end_dp - 10.0f) < 1e-5f &&
                           std::fabs(bar.bottom_start_dp - 20.0f) < 1e-5f &&
                           std::fabs(bar.bottom_end_dp - 10.0f) < 1e-5f;
        std::printf("  [%s] V-910.1 LCARS chat input shape 20/10/20/10\n",
                    bar_ok ? "ok" : "FAIL");
        if (!bar_ok) failures++;
        check_status("V-910.1 LCARS chat feed shape rc",
                     lp_nav_chrome_chat_feed_shape(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 16.0f, 22.0f,
                         &feed),
                     LP_OK);
        checks++;
        const int feed_ok = feed.is_rectangle == 0 &&
                            std::fabs(feed.top_start_dp - 16.0f) < 1e-5f &&
                            std::fabs(feed.top_end_dp - 8.0f) < 1e-5f &&
                            std::fabs(feed.bottom_start_dp - 8.0f) < 1e-5f &&
                            std::fabs(feed.bottom_end_dp - 8.0f) < 1e-5f;
        std::printf("  [%s] V-910.1 LCARS chat feed shape 16/8/8/8\n",
                    feed_ok ? "ok" : "FAIL");
        if (!feed_ok) failures++;
    }

    std::printf("appearancepicker_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
