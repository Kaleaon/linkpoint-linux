/*
 * layout_theme_harness — non-Qt check of the linkpoint-base
 * C ABI layout packs + theme support surface (mirror cycle
 * 35, Dec 1, 2026: layout packs + theme support, LANDED in
 * Kaleaon/Linkpoint-Android remote main 4c7ea6f7, commit
 * 4c7ea6f73a94d781532fb3c6ffbe5cf1c49133b4, read in full via
 * the GitHub API route this cycle; catalogue authority is
 * linkpoint-design design §7 + docs/layout-variations.json
 * (9 design packs + 4 cycle-337 trunk packs) + Palettes.kt
 * (56 palettes at 853f4c00 —
 * 24 at 4c7ea6f7, +6 in the cycle-80 extension below,
 * +11 design D220 in mirror cycle 234, +10 in mirror
 * cycle 337, +5 in mirror cycle 370, ported from
 * src/theme/palettes.js)).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_theme_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns. The PURE verbs (contrast
 * math, catalogue lookups, palette tokens) are computed by
 * the stub FOR REAL from ColorContrast.kt / LayoutPacks.kt
 * / Palettes.kt and are checked against goldens computed
 * in Python float64 from the same trunk sources (WCAG
 * luminance / ratio vectors, ensure / ensure-against-both /
 * best-on-color vectors, the full 23x41 token table via
 * FNV-1a 64). The session verbs (layout_get/set,
 * palette_get/set, selection_json, reset_defaults) fail
 * honestly (LP_NOT_LINKED) with the usual echoes (the
 * getters echo the defaults modern_glass / ink) — an
 * echo, never a live selection.
 *
 * The scheme-builder MODEL (Theme.kt
 * buildLinkpointColorScheme / buildLinkpointExtraColors,
 * transcribed here as a labelled local model) replays the
 * Android builder over all 17 layouts x 56 palettes = 952
 * combinations and asserts the Android test's matrix
 * (ThemeAndLayoutTest: 19 text pairs >= 4.45, 8 chrome
 * pairs >= 2.95, LCARS void rule, no M3 default-purple
 * bleed). A model passing proves the harness's reading of
 * Theme.kt, not a live core — the real builder lives in
 * the base / Qt shell, and no live leg is claimed (no
 * .so, no Qt 6, no Filament 3D view yet).
 *
 * NOTE (cycle 81): the 1440e2c4 trio LANDED here — status tokens
 * (ok/warn/info/badge) are now enforced against bg + surf + surf2
 * via lp_theme_status_token (the exact statusToken chain), the
 * onColorFor matched on-colour rule lives in
 * lp_theme_on_color_for (checked in pr7_a11y_harness.cpp), and
 * the V4 test vectors run in the matrix below. The 6 new
 * palettes are checked by the same model as the original 24.
 * The cycle-80 note above (trio NOT modelled) is superseded.
 *
 * Traps this harness pins (do not "fix" them): the
 * Android trunk ships only 6 of the 9 design packs
 * (polished, terminal, lcars, metro, rule_rail, press) —
 * frutiger_aero, material3 and cyberpunk are design-
 * canonical but UNLANDED there, so their geometry is
 * LP_THEME_VALUE_UNPINNED and geometry_pinned == 0;
 * Android's renamed keys (polished, rule_rail) map to
 * design ids (modern_glass, art_deco) and never appear
 * in the contract; the shipped palette count is 56, not
 * the registry's 37 — the trunk now ships all 56 keys in
 * its FAMILIES table (cycle 370); unknown keys fall back at READ
 * time (modern_glass / ink), exactly as Android's byKey;
 * test thresholds 4.45 / 2.95 are float tolerance, not a
 * weaker rule — enforcement stays 4.5 / 3.0; colour
 * goldens are compared within 1 LSB per channel (the
 * Python reference rounds in float64, the stub in
 * float, matching Kotlin Float/Double exactly). The
 * trunk's 2 post-1440e2c4 layout packs (orbital,
 * compact) are Android-only with no design counterpart
 * and are NOT in this contract's design-order table —
 * adding them needs a design decision, not an edit here.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Colour goldens are compared within 1 LSB per channel:
 * the Python reference rounds in float64, the stub in
 * float (Kotlin Float), so a last-bit wobble is expected
 * and is not a failure. */
static int argb_close(uint32_t got, uint32_t want) {
    for (int shift = 0; shift < 32; shift += 8) {
        int g = (int)((got >> shift) & 0xFF);
        int w = (int)((want >> shift) & 0xFF);
        int d = g - w;
        if (d < 0) d = -d;
        if (d > 1) return 0;
    }
    return 1;
}

static void check_argb(const char* name, uint32_t got, uint32_t want) {
    checks++;
    int ok = argb_close(got, want);
    std::printf("  [%s] %s (got 0x%08X, want 0x%08X)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

static void check_double(const char* name, double got, double want, double tol) {
    checks++;
    int ok = std::fabs(got - want) <= tol;
    std::printf("  [%s] %s (got %.6f, want %.6f)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

/* Token keys in the test's required-token order. */
static const char* kTokens[LP_THEME_TOKEN_COUNT] = {
    "bg", "surf", "surf2", "ink", "ink2", "pri", "onpri", "priC",
    "onpriC", "sec", "onsec", "sec2", "bdg", "onbdg", "info", "outv",
    "ok", "err", "warn", "sky1", "sky2", "gnd", "gnd2",
};

/* Expected layout catalogue — second transcription from
 * LayoutPacks.kt (6 landed packs + 4 cycle-337 trunk
 * packs, exact dp values) +
 * docs/layout-variations.json (9 design ids, nav models,
 * corner/density profiles, fonts). The 3 unlanded packs
 * carry LP_THEME_VALUE_UNPINNED geometry. The 4 new
 * packs are trunk data: pipboy is design-pinned, the
 * other three are trunk-mapped (D-L-THEME-11). */
struct ExpectedPack {
    const char* key;
    const char* name;
    LpLayoutNavModel nav;
    LpLayoutCornerProfile corner;
    LpLayoutDensity density;
    LpLayoutNavChrome chrome;
    LpThemeFontClass dfont_class;
    LpThemeFontClass bfont_class;
    const char* dfont;
    const char* bfont;
    float cs, cm, cl, border;
    int void_bg;
    int upper;
    float spacing;
    float tracking;
    LpThemeHeadlineWeight headline;
    int pinned;
};

static const ExpectedPack kExpectedPacks[LP_THEME_LAYOUT_PACK_COUNT] = {
    { "metro", "Metro", LP_NAV_MODEL_TILES, LP_CORNER_SHARP,
      LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_TOP_PIVOT,
      LP_FONT_SANS, LP_FONT_SANS, "Segoe UI", "Segoe UI",
      0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 12.0f, -0.25f,
      LP_HEADLINE_LIGHT, 1 },
    { "lcars", "LCARS", LP_NAV_MODEL_SWEEP, LP_CORNER_PILLED,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_LCARS_SPLIT_FRAME,
      LP_FONT_SANS, LP_FONT_SANS, "Antonio", "Nunito Sans",
      12.0f, 20.0f, 28.0f, 0.0f, 1, 1, 8.0f, 1.5f,
      LP_HEADLINE_BOLD, 1 },
    /* Cycle-370 merge (Android 853f4c00, mirror cycle
     * 370, D-C370-2): the trunk LANDED frutiger_aero, so
     * this design placeholder is now the trunk pack —
     * geometry verbatim from LayoutPacks.kt (10/14/18 dp
     * corners, 1 dp border, 10 dp spacing, 0.2 tracking),
     * nav_chrome FRUTIGER_AERO, geometry_pinned 0 -> 1.
     * Design classification stays design-pinned (TABS /
     * ROUNDED / COMFORTABLE, "Nunito Sans"). DIVERGENCE
     * RECORDED: the design pins corner endpoints 12/18
     * ("12-18px curved corners") while the trunk ships
     * cornerSmall 10 (large matches at 18); the row
     * carries trunk geometry. */
    { "frutiger_aero", "Frutiger Aero", LP_NAV_MODEL_TABS,
      LP_CORNER_ROUNDED, LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_FRUTIGER_AERO,
      LP_FONT_SANS, LP_FONT_SANS, "Nunito Sans", "Nunito Sans",
      10.0f, 14.0f, 18.0f, 1.0f,
      0, 0, 10.0f, 0.2f,
      LP_HEADLINE_SEMIBOLD, 1 },
    { "art_deco", "Art Deco", LP_NAV_MODEL_RAIL, LP_CORNER_SHARP,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_LEFT_RAIL,
      LP_FONT_SANS, LP_FONT_SANS, "Jost", "Jost",
      4.0f, 6.0f, 8.0f, 1.0f, 0, 1, 10.0f, 1.4f,
      LP_HEADLINE_SEMIBOLD, 1 },
    { "terminal", "Terminal", LP_NAV_MODEL_TABS, LP_CORNER_SHARP,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_BOTTOM_TERMINAL,
      LP_FONT_MONO, LP_FONT_MONO, "JetBrains Mono", "JetBrains Mono",
      2.0f, 2.0f, 4.0f, 1.0f, 0, 1, 8.0f, 1.2f,
      LP_HEADLINE_BOLD, 1 },
    { "modern_glass", "Modern Glass", LP_NAV_MODEL_TABS,
      LP_CORNER_ROUNDED, LP_DENSITY_STANDARD, LP_NAV_CHROME_BOTTOM_DOCK,
      LP_FONT_SANS, LP_FONT_SANS, "SF Pro", "SF Pro",
      10.0f, 16.0f, 22.0f, 1.0f, 0, 0, 12.0f, 0.25f,
      LP_HEADLINE_SEMIBOLD, 1 },
    { "material3", "Material3", LP_NAV_MODEL_TABS,
      LP_CORNER_ROUNDED, LP_DENSITY_STANDARD, LP_NAV_CHROME_NONE,
      LP_FONT_SANS, LP_FONT_SANS, "Roboto", "Roboto",
      LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      0, 0, LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      LP_HEADLINE_SEMIBOLD, 0 },
    { "cyberpunk", "Cyberpunk", LP_NAV_MODEL_RAIL, LP_CORNER_SHARP,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_NONE,
      LP_FONT_MONO, LP_FONT_MONO, "JetBrains Mono", "JetBrains Mono",
      LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      0, 0, LP_THEME_VALUE_UNPINNED, LP_THEME_VALUE_UNPINNED,
      LP_HEADLINE_SEMIBOLD, 0 },
    { "press", "Press", LP_NAV_MODEL_TABS, LP_CORNER_SHARP,
      LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_BOTTOM_EDITORIAL,
      LP_FONT_SERIF, LP_FONT_SANS, "Source Serif 4", "Jost",
      0.0f, 2.0f, 4.0f, 1.0f, 0, 0, 12.0f, 0.4f,
      LP_HEADLINE_SEMIBOLD, 1 },
    /* Cycle-337 extension (Android a60b1d1c, mirror cycle
     * 337): 4 new trunk packs, trunk order. Geometry
     * verbatim from LayoutPacks.kt; pipboy's nav/corner/
     * density/fonts are design-pinned
     * (layout-variations.json); stargate / liquid_glass /
     * m3_expressive are trunk-mapped (D-L-THEME-11). */
    { "pipboy", "Pip-Boy", LP_NAV_MODEL_TABS, LP_CORNER_SHARP,
      LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_PIP_BOY,
      LP_FONT_MONO, LP_FONT_MONO, "Share Tech Mono", "Share Tech Mono",
      2.0f, 3.0f, 4.0f, 1.5f, 0, 1, 8.0f, 1.3f,
      LP_HEADLINE_BOLD, 1 },
    { "stargate", "Stargate Command", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_STARGATE_COMMAND,
      LP_FONT_SANS, LP_FONT_SANS, "Sans Serif", "Sans Serif",
      4.0f, 6.0f, 10.0f, 1.25f, 0, 1, 10.0f, 1.4f,
      LP_HEADLINE_BOLD, 1 },
    { "liquid_glass", "Liquid Glass", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED,
      LP_DENSITY_STANDARD, LP_NAV_CHROME_LIQUID_GLASS,
      LP_FONT_SANS, LP_FONT_SANS, "SF Pro", "SF Pro",
      16.0f, 22.0f, 28.0f, 1.0f, 0, 0, 12.0f, 0.15f,
      LP_HEADLINE_SEMIBOLD, 1 },
    { "m3_expressive", "Material 3 Expressive", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED,
      LP_DENSITY_STANDARD, LP_NAV_CHROME_M3_EXPRESSIVE,
      LP_FONT_SANS, LP_FONT_SANS, "Roboto", "Roboto",
      12.0f, 20.0f, 28.0f, 1.0f, 0, 0, 12.0f, 0.1f,
      LP_HEADLINE_BOLD, 1 },
    /* Cycle-370 extension (Android 853f4c00, mirror cycle
     * 370): 4 new trunk packs, appended in trunk order
     * (frutiger_aero is the design row above, landed by
     * the trunk — D-C370-2, NOT appended). Geometry
     * verbatim from LayoutPacks.kt; nav / corner /
     * density / fonts are trunk-mapped (D-C370-2). */
    { "winamp", "Winamp Classic", LP_NAV_MODEL_TABS, LP_CORNER_SHARP,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_WINAMP_CLASSIC,
      LP_FONT_MONO, LP_FONT_MONO, "Monospace", "Monospace",
      0.0f, 1.0f, 2.0f, 1.5f, 0, 1, 8.0f, 1.1f,
      LP_HEADLINE_BOLD, 1 },
    { "win95", "Windows 95", LP_NAV_MODEL_TABS, LP_CORNER_SHARP,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_WIN95_CLASSIC,
      LP_FONT_SANS, LP_FONT_SANS, "Sans Serif", "Sans Serif",
      0.0f, 0.0f, 0.0f, 1.5f, 0, 0, 8.0f, 0.0f,
      LP_HEADLINE_BOLD, 1 },
    { "psp_xmb", "PSP XMB", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_PSP_XMB,
      LP_FONT_SANS, LP_FONT_SANS, "Sans Serif", "Sans Serif",
      8.0f, 12.0f, 16.0f, 0.75f, 0, 0, 10.0f, 0.45f,
      LP_HEADLINE_LIGHT, 1 },
    { "mac_aqua", "Mac OS Aqua", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED,
      LP_DENSITY_COMPACT, LP_NAV_CHROME_MAC_AQUA,
      LP_FONT_SANS, LP_FONT_SANS, "Sans Serif", "Sans Serif",
      8.0f, 12.0f, 16.0f, 1.0f, 0, 0, 10.0f, 0.15f,
      LP_HEADLINE_SEMIBOLD, 1 },
};

/* Expected palette catalogue — trunk order (Palettes.kt),
 * keys + light flags + families (D-L-THEME-8). */
struct ExpectedPalette {
    const char* key;
    const char* name;
    int light;
    LpPaletteFamily family;
};

static const ExpectedPalette kExpectedPalettes[LP_THEME_PALETTE_COUNT] = {
    { "ink", "Ink Terminal", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "lcars", "LCARS Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "metro", "Windows Phone Metro", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "aero", "Frutiger Aero", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "navy", "Navy Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "paper", "Paper & Ink", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "deco", "Art Deco", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "noir", "Neo-Noir Neon", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "emerald", "Emerald Silver", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "amber", "Midnight Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "crimson", "Obsidian Crimson", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "nouveau", "Art Nouveau", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "aurora", "Aurora Glass Night", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "burgundy", "Burgundy Rose Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "calm", "Calm Clinical", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "charcoal", "Charcoal Champagne", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "deep", "Deep Purple Platinum", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "forest", "Forest Copper", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "rose", "Rose Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "royalb", "Royal Bronze", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "royals", "Royal Silver", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "slatec", "Slate Cyan", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "slateg", "Slate Gunmetal", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "solarpunk", "Solarpunk Civic", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    /* Cycle-80 extension (Android 9caf359c, after 1440e2c4). */
    { "cyberv", "Cyber Violet", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "phosphor", "Phosphor Matrix", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "obsidian_copper", "Obsidian Copper", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "celestial", "Celestial Sapphire", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "frost", "Nordic Frost", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "parchment", "Parchment Warm", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    /* D220 extension (design W11, Android 9e8e10e9, mirror
     * cycle 234): 11 new trunk palettes, mkPal order.
     * Families per the design FAMILIES table (s500
     * correction); metro renamed "Windows Phone Metro"
     * above; forest / royalb / slateg families corrected
     * above (s500 finding, Android 9e8e10e9). */
    { "cobalt", "Linkpoint Cobalt", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "gold", "Linkpoint Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "lcars_tng", "LCARS — TNG", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "metro_cyan", "Metro Cyan", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "metro_zune", "Metro Zune Orange", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "stargate_atlantis", "Stargate Atlantis", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "stargate_sg1", "Stargate SG-1", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "material_design", "Material Design 3", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "material_design_dark", "Material Design 3 Dark", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "liquid_glass", "Liquid Glass", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "liquid_glass_dark", "Liquid Glass Dark", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    /* Cycle-337 extension (Android a60b1d1c, mirror cycle
     * 337): 10 new trunk palettes, trunk order. Families
     * per the trunk's full 51-key FAMILIES table
     * (D-L-THEME-11). */
    { "pipboy_green", "Pip-Boy 3000 Green", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "pipboy_amber", "Pip-Boy Mojave Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "pipboy_blue", "Pip-Boy Vault Blue", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "pipboy_white", "Pip-Boy Monochrome", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "synthwave", "Synthwave Arcade", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "cyber_ice", "Cyber Ice", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "lcars_picard", "LCARS — Picard", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "stargate_destiny", "Stargate Destiny", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "pipboy_manual", "Pip-Boy Field Manual", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "liquid_sky", "Liquid Sky Daylight", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    /* Cycle-370 extension (Android 853f4c00, mirror cycle
     * 370): 5 new trunk palettes, trunk order. Families
     * per the trunk's full 56-key FAMILIES table
     * (D-C370-3). */
    { "winamp_classic", "Winamp Classic LED", 0, LP_PALETTE_FAMILY_TERMINAL_NEON },
    { "aero_aurora", "Aero Aurora Glass", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER },
    { "xmb_wave", "XMB Midnight Wave", 0, LP_PALETTE_FAMILY_METAL_JEWEL },
    { "win95_classic", "Windows 95 Classic", 1, LP_PALETTE_FAMILY_DAYLIGHT },
    { "aqua_pinstripe", "Mac OS Aqua Pinstripe", 1, LP_PALETTE_FAMILY_DAYLIGHT },
};

static int token(const char* palette_key, const char* token_key, uint32_t* out) {
    return lp_theme_palette_token(palette_key, token_key, out);
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants ------------------------------------------- */
    check("constants: 17 layout packs", LP_THEME_LAYOUT_PACK_COUNT == 17);
    check("constants: 56 palettes", LP_THEME_PALETTE_COUNT == 56);
    check("constants: 952 combinations (17 x 56 — exactly Android's)",
          LP_THEME_COMBINATION_COUNT == 952 &&
              LP_THEME_COMBINATION_COUNT ==
                  LP_THEME_LAYOUT_PACK_COUNT * LP_THEME_PALETTE_COUNT);
    check("constants: 23 tokens", LP_THEME_TOKEN_COUNT == 23);
    check("constants: WCAG AA text 4.5 / chrome 3.0",
          LP_THEME_WCAG_AA_TEXT == 4.5 && LP_THEME_WCAG_AA_CHROME == 3.0);
    check("constants: test thresholds 4.45 / 2.95 (tolerance, not a weaker rule)",
          LP_THEME_TEST_TEXT_MIN == 4.45 && LP_THEME_TEST_CHROME_MIN == 2.95);
    check("constants: search 16 steps, prefer-light < 0.35",
          LP_THEME_CONTRAST_SEARCH_STEPS == 16 &&
              LP_THEME_PREFER_LIGHT_LUM_MAX == 0.35);
    check("constants: defaults modern_glass / ink",
          std::strcmp(LP_THEME_DEFAULT_LAYOUT, "modern_glass") == 0 &&
              std::strcmp(LP_THEME_DEFAULT_PALETTE, "ink") == 0);
    check("constants: prefs keys layout / palette",
          std::strcmp(LP_THEME_PREFS_LAYOUT_KEY, "layout") == 0 &&
              std::strcmp(LP_THEME_PREFS_PALETTE_KEY, "palette") == 0);
    check("constants: config theme.json v1",
          std::strcmp(LP_THEME_CONFIG_FILENAME, "theme.json") == 0 &&
              LP_THEME_CONFIG_VERSION == 1);
    check("constants: void colours (Theme.kt forceVoid)",
          LP_THEME_VOID_BG == 0xFF000000u &&
              LP_THEME_VOID_SURF == 0xFF0E0E14u &&
              LP_THEME_VOID_SURF2 == 0xFF1A1A24u &&
              LP_THEME_VOID_INK == 0xFFF4F6FAu &&
              LP_THEME_VOID_INK2 == 0xFFC2C9D6u);
    check("constants: blend fractions (Theme.kt)",
          LP_THEME_BLEND_PRIC_VOID == 0.72f &&
              LP_THEME_BLEND_SEC_CONT_LIGHT == 0.76f &&
              LP_THEME_BLEND_SEC_CONT_DARK == 0.65f &&
              LP_THEME_BLEND_TERT_CONT_LIGHT == 0.78f &&
              LP_THEME_BLEND_TERT_CONT_DARK == 0.68f &&
              LP_THEME_BLEND_ERR_CONT_LIGHT == 0.84f &&
              LP_THEME_BLEND_ERR_CONT_DARK == 0.72f &&
              LP_THEME_BLEND_OUTV_VOID == 0.55f &&
              LP_THEME_BLEND_SURF_LOW == 0.55f &&
              LP_THEME_BLEND_SURF_HIGHEST_LIGHT == 0.08f &&
              LP_THEME_BLEND_SURF_HIGHEST_DARK == 0.10f &&
              LP_THEME_BLEND_SURF_DIM_LIGHT == 0.06f);
    check("constants: unpinned sentinel is -1.0",
          LP_THEME_VALUE_UNPINNED == -1.0f);

    /* ---- Layout catalogue ------------------------------------ */
    {
        int n = -1;
        check("layout count is 17",
              lp_theme_layout_count(&n) == 0 && n == 17);
        check("layout count rejects NULL",
              lp_theme_layout_count(nullptr) != 0);
        int seen_chrome[18] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        for (int i = 0; i < LP_THEME_LAYOUT_PACK_COUNT; i++) {
            LpLayoutPack got;
            char tag[96];
            std::snprintf(tag, sizeof(tag), "layout[%d] by_index ok", i);
            check(tag, lp_theme_layout_by_index(i, &got) == 0);
            const ExpectedPack& e = kExpectedPacks[i];
            std::snprintf(tag, sizeof(tag), "layout[%d] key %s", i, e.key);
            check(tag, std::strcmp(got.key, e.key) == 0);
            std::snprintf(tag, sizeof(tag), "layout %s name", e.key);
            check(tag, std::strcmp(got.name, e.name) == 0);
            std::snprintf(tag, sizeof(tag), "layout %s nav model", e.key);
            check(tag, got.nav_model == e.nav);
            std::snprintf(tag, sizeof(tag), "layout %s corner profile", e.key);
            check(tag, got.corner_profile == e.corner);
            std::snprintf(tag, sizeof(tag), "layout %s density", e.key);
            check(tag, got.density == e.density);
            std::snprintf(tag, sizeof(tag), "layout %s nav chrome", e.key);
            check(tag, got.nav_chrome == e.chrome);
            if (got.nav_chrome != LP_NAV_CHROME_NONE)
                seen_chrome[got.nav_chrome]++;
            std::snprintf(tag, sizeof(tag), "layout %s font classes", e.key);
            check(tag, got.display_font_class == e.dfont_class &&
                          got.body_font_class == e.bfont_class);
            std::snprintf(tag, sizeof(tag), "layout %s font names", e.key);
            check(tag, std::strcmp(got.display_font, e.dfont) == 0 &&
                          std::strcmp(got.body_font, e.bfont) == 0);
            std::snprintf(tag, sizeof(tag), "layout %s corners", e.key);
            check(tag, got.corner_small_dp == e.cs &&
                          got.corner_medium_dp == e.cm &&
                          got.corner_large_dp == e.cl);
            std::snprintf(tag, sizeof(tag), "layout %s border", e.key);
            check(tag, got.border_width_dp == e.border);
            std::snprintf(tag, sizeof(tag), "layout %s void/upper flags", e.key);
            check(tag, got.use_void_background == e.void_bg &&
                          got.uppercase_headers == e.upper);
            std::snprintf(tag, sizeof(tag), "layout %s spacing/tracking", e.key);
            check(tag, got.spacing_unit_dp == e.spacing &&
                          got.header_letter_spacing == e.tracking);
            std::snprintf(tag, sizeof(tag), "layout %s headline weight", e.key);
            check(tag, got.headline_weight == e.headline);
            std::snprintf(tag, sizeof(tag), "layout %s geometry_pinned", e.key);
            check(tag, got.geometry_pinned == e.pinned);
            /* by_key round-trip for every pack. */
            LpLayoutPack by_key;
            std::snprintf(tag, sizeof(tag), "layout %s by_key round-trip", e.key);
            check(tag, lp_theme_layout_by_key(e.key, &by_key) == 0 &&
                          std::strcmp(by_key.key, e.key) == 0);
        }
        check("layout: 15 distinct landed chrome values, 2 NONE (unlanded)",
              seen_chrome[LP_NAV_CHROME_BOTTOM_DOCK] == 1 &&
                  seen_chrome[LP_NAV_CHROME_BOTTOM_TERMINAL] == 1 &&
                  seen_chrome[LP_NAV_CHROME_LCARS_SPLIT_FRAME] == 1 &&
                  seen_chrome[LP_NAV_CHROME_TOP_PIVOT] == 1 &&
                  seen_chrome[LP_NAV_CHROME_LEFT_RAIL] == 1 &&
                  seen_chrome[LP_NAV_CHROME_BOTTOM_EDITORIAL] == 1 &&
                  seen_chrome[LP_NAV_CHROME_PIP_BOY] == 1 &&
                  seen_chrome[LP_NAV_CHROME_STARGATE_COMMAND] == 1 &&
                  seen_chrome[LP_NAV_CHROME_LIQUID_GLASS] == 1 &&
                  seen_chrome[LP_NAV_CHROME_M3_EXPRESSIVE] == 1 &&
                  seen_chrome[LP_NAV_CHROME_WINAMP_CLASSIC] == 1 &&
                  seen_chrome[LP_NAV_CHROME_WIN95_CLASSIC] == 1 &&
                  seen_chrome[LP_NAV_CHROME_FRUTIGER_AERO] == 1 &&
                  seen_chrome[LP_NAV_CHROME_PSP_XMB] == 1 &&
                  seen_chrome[LP_NAV_CHROME_MAC_AQUA] == 1);
        check("layout: exactly one void pack (lcars)",
              [&] {
                  int voids = 0;
                  for (int i = 0; i < LP_THEME_LAYOUT_PACK_COUNT; i++) {
                      LpLayoutPack p;
                      if (lp_theme_layout_by_index(i, &p) == 0 && p.use_void_background)
                          voids++;
                  }
                  return voids == 1;
              }());
        check("layout: exactly two unpinned packs (material3, cyberpunk)",
              [&] {
                  int unpinned = 0;
                  for (int i = 0; i < LP_THEME_LAYOUT_PACK_COUNT; i++) {
                      LpLayoutPack p;
                      if (lp_theme_layout_by_index(i, &p) == 0 && !p.geometry_pinned)
                          unpinned++;
                  }
                  return unpinned == 2;
              }());
        LpLayoutPack dflt;
        check("layout: unknown key falls back to modern_glass (Android byKey)",
              lp_theme_layout_by_key("nonexistent", &dflt) == 0 &&
                  std::strcmp(dflt.key, "modern_glass") == 0);
        check("layout: NULL key rejected (unknown key falls back, NULL does not)",
              lp_theme_layout_by_key(nullptr, &dflt) != 0);
        check("layout: Android key 'polished' is NOT a design key (falls back)",
              lp_theme_layout_by_key("polished", &dflt) == 0 &&
                  std::strcmp(dflt.key, "modern_glass") == 0);
        check("layout: Android key 'rule_rail' is NOT a design key (falls back)",
              lp_theme_layout_by_key("rule_rail", &dflt) == 0 &&
                  std::strcmp(dflt.key, "modern_glass") == 0);
        LpLayoutPack oob;
        check("layout: by_index -1 / 17 rejected",
              lp_theme_layout_by_index(-1, &oob) != 0 &&
                  lp_theme_layout_by_index(17, &oob) != 0);
        check("layout: by_index NULL out rejected",
              lp_theme_layout_by_index(0, nullptr) != 0);
        check("layout: by_key NULL out rejected",
              lp_theme_layout_by_key("metro", nullptr) != 0);
    }
    /* ---- Palette catalogue ----------------------------------- */
    {
        int n = -1;
        check("palette count is 56",
              lp_theme_palette_count(&n) == 0 && n == 56);
        check("palette count rejects NULL",
              lp_theme_palette_count(nullptr) != 0);
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef got;
            char tag[96];
            const ExpectedPalette& e = kExpectedPalettes[i];
            std::snprintf(tag, sizeof(tag), "palette[%d] by_index ok", i);
            check(tag, lp_theme_palette_by_index(i, &got) == 0);
            std::snprintf(tag, sizeof(tag), "palette[%d] key %s", i, e.key);
            check(tag, std::strcmp(got.key, e.key) == 0);
            std::snprintf(tag, sizeof(tag), "palette %s name", e.key);
            check(tag, std::strcmp(got.name, e.name) == 0);
            std::snprintf(tag, sizeof(tag), "palette %s light flag", e.key);
            check(tag, got.light == e.light);
            std::snprintf(tag, sizeof(tag), "palette %s family", e.key);
            check(tag, got.family == e.family);
            std::snprintf(tag, sizeof(tag), "palette %s note present", e.key);
            check(tag, got.note[0] != '\0');
            /* by_key round-trip + family() rule for every palette. */
            LpPaletteDef by_key;
            std::snprintf(tag, sizeof(tag), "palette %s by_key round-trip", e.key);
            check(tag, lp_theme_palette_by_key(e.key, &by_key) == 0 &&
                          std::strcmp(by_key.key, e.key) == 0);
            LpPaletteFamily fam = LP_PALETTE_FAMILY_ALL;
            std::snprintf(tag, sizeof(tag), "palette %s family() rule", e.key);
            check(tag, lp_theme_palette_family(e.key, &fam) == 0 && fam == e.family);
        }
        check("palette: 13 daylight palettes, all light (family partition)",
              [&] {
                  int day = 0, day_light = 0;
                  for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
                      LpPaletteDef p;
                      if (lp_theme_palette_by_index(i, &p) != 0) return false;
                      if (p.family == LP_PALETTE_FAMILY_DAYLIGHT) {
                          day++;
                          if (p.light) day_light++;
                      } else if (p.light) {
                          return false;
                      }
                  }
                  return day == 13 && day_light == 13;
              }());
        check("palette: families partition 17 / 13 / 13 / 13 (cycle 370, FAMILIES table)",
              [&] {
                  int counts[5] = {0, 0, 0, 0, 0};
                  for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
                      LpPaletteDef p;
                      if (lp_theme_palette_by_index(i, &p) != 0) return false;
                      counts[p.family]++;
                  }
                  return counts[LP_PALETTE_FAMILY_TERMINAL_NEON] == 17 &&
                         counts[LP_PALETTE_FAMILY_CONSOLE_AMBER] == 13 &&
                         counts[LP_PALETTE_FAMILY_METAL_JEWEL] == 13 &&
                         counts[LP_PALETTE_FAMILY_DAYLIGHT] == 13;
              }());
        LpPaletteDef dflt;
        check("palette: unknown key falls back to ink (Android byKey)",
              lp_theme_palette_by_key("nonexistent", &dflt) == 0 &&
                  std::strcmp(dflt.key, "ink") == 0);
        check("palette: NULL key rejected",
              lp_theme_palette_by_key(nullptr, &dflt) != 0);
        LpPaletteDef oob;
        check("palette: by_index -1 / 56 rejected",
              lp_theme_palette_by_index(-1, &oob) != 0 &&
                  lp_theme_palette_by_index(56, &oob) != 0);
        check("palette: by_index NULL out rejected",
              lp_theme_palette_by_index(0, nullptr) != 0);
        check("palette: family NULL out rejected",
              lp_theme_palette_family("ink", nullptr) != 0);
        check("palette: family unknown key falls back to ink's family",
              [&] {
                  LpPaletteFamily f = LP_PALETTE_FAMILY_ALL;
                  return lp_theme_palette_family("nope", &f) == 0 &&
                         f == LP_PALETTE_FAMILY_TERMINAL_NEON;
              }());
    }

    /* ---- Token keys + token table ---------------------------- */
    {
        int n = -1;
        check("token count is 23",
              lp_theme_token_count(&n) == 0 && n == 23);
        check("token count rejects NULL",
              lp_theme_token_count(nullptr) != 0);
        for (int i = 0; i < LP_THEME_TOKEN_COUNT; i++) {
            char got[32] = {0};
            char tag[96];
            std::snprintf(tag, sizeof(tag), "token[%d] == %s", i, kTokens[i]);
            check(tag, lp_theme_token_key(i, got, sizeof(got)) == 0 &&
                          std::strcmp(got, kTokens[i]) == 0);
        }
        check("token: index -1 / 23 rejected",
              lp_theme_token_key(-1, nullptr, 0) != 0 &&
                  lp_theme_token_key(23, nullptr, 0) != 0);
        char small[2];
        check("token: short buffer rejected",
              lp_theme_token_key(0, small, sizeof(small)) != 0);
        check("token: NULL out rejected",
              lp_theme_token_key(0, nullptr, 16) != 0);
        /* Spot checks, transcribed from Palettes.kt at 4c7ea6f7
         * (first 24) and at 9caf359c (cycle-80 extension);
         * solarpunk pri updated by D206 (Android d8dc1da7,
         * mirror cycle 157: 0xFF38B56A -> 0xFF1D7B43). */
        struct Spot { const char* pal; const char* tok; uint32_t want; };
        static const Spot spots[] = {
            { "ink", "bg", 0xFF0A1112u }, { "ink", "pri", 0xFF6CFF9A },
            { "ink", "ink", 0xFFD7F5E6 }, { "ink", "sky1", 0xFF1C4A5C },
            { "lcars", "bg", 0xFF120C1C }, { "lcars", "pri", 0xFFF2A65A },
            { "lcars", "sec", 0xFFA485F7 }, { "metro", "bg", 0xFF001A33 },
            { "metro", "pri", 0xFF00AEEF }, { "aero", "bg", 0xFFEAF7FF },
            { "aero", "err", 0xFFBA1A1A }, { "paper", "bg", 0xFFF0F0EB },
            { "paper", "pri", 0xFF2C2C2C }, { "deco", "pri", 0xFFD4AF37 },
            { "deco", "err", 0xFFFFB4AB }, { "noir", "pri", 0xFFAA43FF },
            { "crimson", "pri", 0xFFDC143C }, { "solarpunk", "bg", 0xFFF2FBF4 },
            { "solarpunk", "pri", 0xFF1D7B43 }, { "slateg", "pri", 0xFF8F9CA8 },
            { "cyberv", "bg", 0xFF0A0914u }, { "cyberv", "pri", 0xFFD278FF },
            { "phosphor", "bg", 0xFF061009u }, { "phosphor", "pri", 0xFF67FF7D },
            { "obsidian_copper", "bg", 0xFF0E0C0Cu }, { "obsidian_copper", "pri", 0xFFE59866 },
            { "celestial", "bg", 0xFF08111Eu }, { "celestial", "pri", 0xFF6EC1FF },
            { "frost", "bg", 0xFFEEF4FAu }, { "frost", "pri", 0xFF1D63B8 },
            { "parchment", "bg", 0xFFF8F3E8u }, { "parchment", "pri", 0xFF9A4A28 },
        };
        for (size_t i = 0; i < sizeof(spots) / sizeof(spots[0]); i++) {
            uint32_t got = 0;
            char tag[96];
            std::snprintf(tag, sizeof(tag), "token %s.%s",
                          spots[i].pal, spots[i].tok);
            check_argb(tag, (token(spots[i].pal, spots[i].tok, &got) == 0)
                                 ? got
                                 : 0xDEADBEEFu,
                       spots[i].want);
        }
        /* Full-table hash: FNV-1a 64 over "key|token|%08X\n"
         * rows, computed in Python from Palettes.kt.
         * D206 (Android d8dc1da7, mirror cycle 157) moved
         * it from 0x64C7E3554BD236A4 to 0x66882463A5C819BC.
         * D220 (Android 9e8e10e9, mirror cycle 234) moves
         * it to 0xBC0721A7588D15D7 (943 values). Cycle 337
         * (Android a60b1d1c, mirror cycle 337) moves it
         * to 0x63492BFF2B08B4F0 (1173 values). Cycle 370
         * (Android 853f4c00, mirror cycle 370) moves it
         * to 0x9E31326531A9496B (1288 values). */
        uint64_t h = 0xcbf29ce484222325ULL;
        int hash_ok = 1;
        for (int pi = 0; pi < LP_THEME_PALETTE_COUNT; pi++) {
            LpPaletteDef p;
            if (lp_theme_palette_by_index(pi, &p) != 0) { hash_ok = 0; break; }
            for (int ti = 0; ti < LP_THEME_TOKEN_COUNT; ti++) {
                uint32_t v = 0;
                if (token(p.key, kTokens[ti], &v) != 0) { hash_ok = 0; break; }
                char row[64];
                int n = std::snprintf(row, sizeof(row), "%s|%s|%08X\n",
                                      p.key, kTokens[ti], v);
                for (int k = 0; k < n; k++) {
                    h ^= (uint64_t)(unsigned char)row[k];
                    h *= 0x100000001b3ULL;
                }
            }
            if (!hash_ok) break;
        }
        check("token table: FNV-1a 64 over all 1288 values matches Palettes.kt",
              hash_ok && h == 0x9E31326531A9496BULL);
        uint32_t v = 0;
        check("token: unknown palette falls back to ink's token",
              token("nope", "bg", &v) == 0 && v == 0xFF0A1112u);
        check("token: unknown token key rejected",
              token("ink", "nope", &v) != 0);
        check("token: NULL args rejected",
              token(nullptr, "bg", &v) != 0 &&
                  token("ink", nullptr, &v) != 0 &&
                  token("ink", "bg", nullptr) != 0);
    }

    /* ---- Pure contrast math (Python float64 goldens) --------- */
    {
        double lum = -1.0;
        check_double("luminance black 0.0",
                     (lp_theme_relative_luminance(0xFF000000u, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.0, 1e-9);
        check_double("luminance white 1.0",
                     (lp_theme_relative_luminance(0xFFFFFFFFu, &lum) == 0)
                         ? lum
                         : -1.0,
                     1.0, 1e-9);
        check_double("luminance ink pri 0.770412",
                     (lp_theme_relative_luminance(0xFF6CFF9Au, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.770412, 1e-6);
        check_double("luminance ink bg 0.005091",
                     (lp_theme_relative_luminance(0xFF0A1112u, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.005091, 1e-6);
        check_double("luminance lcars pri 0.468879",
                     (lp_theme_relative_luminance(0xFFF2A65Au, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.468879, 1e-6);
        check_double("luminance metro pri 0.365041",
                     (lp_theme_relative_luminance(0xFF00AEEFu, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.365041, 1e-6);
        check_double("luminance navy pri 0.449328",
                     (lp_theme_relative_luminance(0xFFD4AF37u, &lum) == 0)
                         ? lum
                         : -1.0,
                     0.449328, 1e-6);
        check("luminance rejects NULL",
              lp_theme_relative_luminance(0xFF000000u, nullptr) != 0);
        double r = -1.0;
        check_double("contrast black/white 21.0",
                     (lp_theme_contrast_ratio(0xFF000000u, 0xFFFFFFFFu, &r) == 0)
                         ? r
                         : -1.0,
                     21.0, 1e-9);
        check_double("contrast ink pri/bg 14.891949",
                     (lp_theme_contrast_ratio(0xFF6CFF9Au, 0xFF0A1112u, &r) == 0)
                         ? r
                         : -1.0,
                     14.891949, 1e-4);
        check_double("contrast lcars pri/bg 9.476574",
                     (lp_theme_contrast_ratio(0xFFF2A65Au, 0xFF120C1Cu, &r) == 0)
                         ? r
                         : -1.0,
                     9.476574, 1e-4);
        check_double("contrast metro pri/bg 6.943033",
                     (lp_theme_contrast_ratio(0xFF00AEEFu, 0xFF001A33u, &r) == 0)
                         ? r
                         : -1.0,
                     6.943033, 1e-4);
        check_double("contrast navy pri/bg 9.403290",
                     (lp_theme_contrast_ratio(0xFFD4AF37u, 0xFF0B0A0Au, &r) == 0)
                         ? r
                         : -1.0,
                     9.403290, 1e-4);
        check("contrast rejects NULL",
              lp_theme_contrast_ratio(0, 0, nullptr) != 0);
        check("contrast is symmetric",
              [&] {
                  double a = 0, b = 0;
                  return lp_theme_contrast_ratio(0xFF6CFF9Au, 0xFF0A1112u, &a) == 0 &&
                         lp_theme_contrast_ratio(0xFF0A1112u, 0xFF6CFF9Au, &b) == 0 &&
                         std::fabs(a - b) < 1e-12;
              }());
        uint32_t out = 0;
        check_argb("blend pri->bg 0.72 (void priC rule)",
                   (lp_theme_blend(0xFF6CFF9Au, 0xFF0A1112u, 0.72f, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF255438u);
        check_argb("blend black->white 0.5",
                   (lp_theme_blend(0xFF000000u, 0xFFFFFFFFu, 0.5f, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF808080u);
        check_argb("blend clamps fraction above 1",
                   (lp_theme_blend(0xFF000000u, 0xFFFFFFFFu, 2.0f, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFFFFFFFFu);
        check_argb("blend clamps fraction below 0",
                   (lp_theme_blend(0xFF000000u, 0xFFFFFFFFu, -1.0f, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF000000u);
        check("blend rejects NULL",
              lp_theme_blend(0, 0, 0.5f, nullptr) != 0);
        /* ensureMinContrast vectors. */
        check_argb("ensure: pri already meets 4.5 on ink bg (unchanged)",
                   (lp_theme_ensure_min_contrast(0xFF6CFF9Au, 0xFF0A1112u, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF6CFF9Au);
        check_argb("ensure: nouveau warn already meets 4.5 on bg (unchanged)",
                   (lp_theme_ensure_min_contrast(0xFF8A5A00u, 0xFFF6F0E6u, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF8A5A00u);
        check_argb("ensure: dark sec lightened toward white on ink bg",
                   (lp_theme_ensure_min_contrast(0xFF3E4E5Eu, 0xFF0A1112u, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF717D88u);
        check_argb("ensure: light ink2 darkened toward black on aero bg",
                   (lp_theme_ensure_min_contrast(0xFFB8CAD6u, 0xFFEAF7FFu, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF687279u);
        check_argb("ensure: mid-grey on itself -> max-contrast black",
                   (lp_theme_ensure_min_contrast(0xFF808080u, 0xFF808080u, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF171717u);
        check_argb("ensure-against-both: ink already meets 4.5 on bg+surf",
                   (lp_theme_ensure_min_contrast_against_both(0xFFD7F5E6u, 0xFF0A1112u, 0xFF101A1Cu, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFFD7F5E6u);
        check_argb("ensure-against-both: pri already meets 3.0 chrome on bg+surf",
                   (lp_theme_ensure_min_contrast_against_both(0xFF6CFF9Au, 0xFF0A1112u, 0xFF101A1Cu, 3.0, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF6CFF9Au);
        check_argb("ensure-against-both: dark sec lightened for bg+surf",
                   (lp_theme_ensure_min_contrast_against_both(0xFF3E4E5Eu, 0xFF0A1112u, 0xFF101A1Cu, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF76828Du);
        check_argb("ensure-against-both: metro sec already meets 3.0 chrome",
                   (lp_theme_ensure_min_contrast_against_both(0xFF2D89EFu, 0xFF001A33u, 0xFF002448u, 3.0, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF2D89EFu);
        check("ensure rejects NULL",
              lp_theme_ensure_min_contrast(0, 0, 4.5, nullptr) != 0);
        check("ensure-against-both rejects NULL",
              lp_theme_ensure_min_contrast_against_both(0, 0, 0, 4.5, nullptr) != 0);
        /* ensure results must actually meet the ratio (property, not just golden). */
        check("ensure property: moved sec meets 4.45 (test tolerance) on ink bg",
              [&] {
                  uint32_t o = 0;
                  double rr = 0;
                  return lp_theme_ensure_min_contrast(0xFF3E4E5Eu, 0xFF0A1112u, 4.5, &o) == 0 &&
                         lp_theme_contrast_ratio(o, 0xFF0A1112u, &rr) == 0 &&
                         rr >= LP_THEME_TEST_TEXT_MIN;
              }());
        check("ensure-against-both property: moved sec meets 4.45 on bg AND surf",
              [&] {
                  uint32_t o = 0;
                  double r1 = 0, r2 = 0;
                  return lp_theme_ensure_min_contrast_against_both(0xFF3E4E5Eu, 0xFF0A1112u, 0xFF101A1Cu, 4.5, &o) == 0 &&
                         lp_theme_contrast_ratio(o, 0xFF0A1112u, &r1) == 0 &&
                         lp_theme_contrast_ratio(o, 0xFF101A1Cu, &r2) == 0 &&
                         r1 >= LP_THEME_TEST_TEXT_MIN && r2 >= LP_THEME_TEST_TEXT_MIN;
              }());
        /* bestOnColor vectors. */
        check_argb("best: preferred passes on pri (onpri)",
                   (lp_theme_best_on_color(0xFF6CFF9Au, 0xFF0A1112u, 0xFFD7F5E6u, 1, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF0A1112u);
        check_argb("best: preferred fails, alternate passes (ink2 on ink bg)",
                   (lp_theme_best_on_color(0xFF0A1112u, 0xFF1B2A2Du, 0xFFD7F5E6u, 1, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFFD7F5E6u);
        check_argb("best: preferred already passes on priC (unchanged)",
                   (lp_theme_best_on_color(0xFF1F6640u, 0xFFD7F5E6u, 0, 0, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFFD7F5E6u);
        check_argb("best: both fail on surf -> ensure moves it",
                   (lp_theme_best_on_color(0xFF101A1Cu, 0xFF1B2A2Du, 0, 0, 4.5, &out) == 0)
                       ? out
                       : 0xDEADBEEFu,
                   0xFF7A8284u);
        check("best rejects NULL",
              lp_theme_best_on_color(0, 0, 0, 0, 4.5, nullptr) != 0);
    }
    /* ---- Session selection (fail honestly) ------------------- */
    {
        char buf[64] = {0};
        check("session: layout_get echoes modern_glass, LP_NOT_LINKED",
              lp_theme_layout_get(buf, sizeof(buf)) == LP_NOT_LINKED &&
                  std::strcmp(buf, "modern_glass") == 0);
        check("session: layout_get rejects NULL / empty buffer",
              lp_theme_layout_get(nullptr, 64) == LP_INVALID_ARGUMENT &&
                  lp_theme_layout_get(buf, 0) == LP_INVALID_ARGUMENT);
        check("session: layout_get rejects short buffer",
              lp_theme_layout_get(buf, 4) == LP_INVALID_ARGUMENT);
        check("session: layout_set accepts a known key, LP_NOT_LINKED",
              lp_theme_layout_set("metro") == LP_NOT_LINKED);
        check("session: layout_set accepts an unlanded design key, LP_NOT_LINKED",
              lp_theme_layout_set("frutiger_aero") == LP_NOT_LINKED);
        check("session: layout_set rejects NULL / empty",
              lp_theme_layout_set(nullptr) == LP_INVALID_ARGUMENT &&
                  lp_theme_layout_set("") == LP_INVALID_ARGUMENT);
        check("session: palette_get echoes ink, LP_NOT_LINKED",
              lp_theme_palette_get(buf, sizeof(buf)) == LP_NOT_LINKED &&
                  std::strcmp(buf, "ink") == 0);
        check("session: palette_get rejects NULL / short buffer",
              lp_theme_palette_get(nullptr, 64) == LP_INVALID_ARGUMENT &&
                  lp_theme_palette_get(buf, 2) == LP_INVALID_ARGUMENT);
        check("session: palette_set accepts a known key, LP_NOT_LINKED",
              lp_theme_palette_set("lcars") == LP_NOT_LINKED);
        check("session: palette_set rejects NULL / empty",
              lp_theme_palette_set(nullptr) == LP_INVALID_ARGUMENT &&
                  lp_theme_palette_set("") == LP_INVALID_ARGUMENT);
        char json[128] = {0};
        check("session: selection_json echoes the defaults, returns 1",
              lp_theme_selection_json(json, sizeof(json)) == 1 &&
                  std::strcmp(json, "{\"layout\": \"modern_glass\", \"palette\": \"ink\"}") == 0);
        check("session: selection_json rejects NULL / short buffer",
              lp_theme_selection_json(nullptr, 128) != 0 &&
                  lp_theme_selection_json(json, 8) != 0);
        check("session: reset_defaults returns LP_NOT_LINKED",
              lp_theme_reset_defaults() == LP_NOT_LINKED);
    }

    /* ---- Scheme-builder model (Theme.kt, labelled model) ----- */
    /* Transcription of buildLinkpointColorScheme /
     * buildLinkpointExtraColors, using the stub's pure verbs.
     * Only the slots the Android test asserts are modelled;
     * surface-container levels, scrim and outlineVariant are
     * carried by the params doc, not by this model. */
    struct ModelScheme {
        uint32_t bg, surf, surf2, ink, ink2, pri, on_pri, pric, on_pric;
        uint32_t sec, on_sec, sec_c, on_sec_c, tert, on_tert, tert_c, on_tert_c;
        uint32_t err, on_err, err_c, on_err_c, outv;
        uint32_t ok, warn, info, badge, on_badge, on_ok, on_warn, on_info;
        int is_light;
    };
    auto build_scheme = [](const char* palette_key, const LpLayoutPack& layout,
                           ModelScheme* s) -> int {
        uint32_t t[LP_THEME_TOKEN_COUNT];
        for (int i = 0; i < LP_THEME_TOKEN_COUNT; i++) {
            if (token(palette_key, kTokens[i], &t[i]) != 0) return 1;
        }
        auto tk = [&](const char* k) -> uint32_t {
            for (int i = 0; i < LP_THEME_TOKEN_COUNT; i++)
                if (std::strcmp(kTokens[i], k) == 0) return t[i];
            return 0;
        };
        LpPaletteDef pal;
        if (lp_theme_palette_by_key(palette_key, &pal) != 0) return 1;
        const int force_void = layout.use_void_background;
        const int eff_light = pal.light && !force_void;
        uint32_t bg = force_void ? LP_THEME_VOID_BG : tk("bg");
        uint32_t surf = force_void ? LP_THEME_VOID_SURF : tk("surf");
        uint32_t surf2 = force_void ? LP_THEME_VOID_SURF2 : tk("surf2");
        uint32_t raw_ink = (force_void && pal.light) ? LP_THEME_VOID_INK : tk("ink");
        uint32_t raw_ink2 = (force_void && pal.light) ? LP_THEME_VOID_INK2 : tk("ink2");
        uint32_t ink = 0, ink2 = 0, pri = 0, on_pri = 0, pric = 0, on_pric = 0;
        uint32_t sec = 0, on_sec = 0, sec_c = 0, on_sec_c = 0;
        uint32_t tert = 0, on_tert = 0, tert_c = 0, on_tert_c = 0;
        uint32_t err = 0, on_err = 0, err_c = 0, on_err_c = 0, outv = 0;
        uint32_t ok = 0, warn = 0, info = 0, badge = 0;
        uint32_t on_badge = 0, on_ok = 0, on_warn = 0, on_info = 0;
        if (lp_theme_ensure_min_contrast_against_both(raw_ink, bg, surf, LP_THEME_WCAG_AA_TEXT, &ink) != 0) return 1;
        if (lp_theme_ensure_min_contrast_against_both(raw_ink2, bg, surf, LP_THEME_WCAG_AA_TEXT, &ink2) != 0) return 1;
        if (lp_theme_ensure_min_contrast_against_both(tk("pri"), bg, surf, LP_THEME_WCAG_AA_CHROME, &pri) != 0) return 1;
        if (lp_theme_best_on_color(pri, tk("onpri"), ink, 1, LP_THEME_WCAG_AA_TEXT, &on_pri) != 0) return 1;
        if (force_void && pal.light) {
            if (lp_theme_blend(pri, bg, LP_THEME_BLEND_PRIC_VOID, &pric) != 0) return 1;
        } else {
            pric = tk("priC");
        }
        if (lp_theme_best_on_color(pric, tk("onpriC"), ink, 1, LP_THEME_WCAG_AA_TEXT, &on_pric) != 0) return 1;
        if (lp_theme_ensure_min_contrast_against_both(tk("sec"), bg, surf, LP_THEME_WCAG_AA_CHROME, &sec) != 0) return 1;
        if (lp_theme_best_on_color(sec, tk("onsec"), ink, 1, LP_THEME_WCAG_AA_TEXT, &on_sec) != 0) return 1;
        if (eff_light) {
            if (lp_theme_blend(sec, surf, LP_THEME_BLEND_SEC_CONT_LIGHT, &sec_c) != 0) return 1;
        } else {
            if (lp_theme_blend(sec, surf2, LP_THEME_BLEND_SEC_CONT_DARK, &sec_c) != 0) return 1;
        }
        if (lp_theme_best_on_color(sec_c, ink, bg, 1, LP_THEME_WCAG_AA_TEXT, &on_sec_c) != 0) return 1;
        if (lp_theme_ensure_min_contrast_against_both(tk("sec2"), bg, surf, LP_THEME_WCAG_AA_CHROME, &tert) != 0) return 1;
        if (lp_theme_best_on_color(tert, bg, ink, 1, LP_THEME_WCAG_AA_TEXT, &on_tert) != 0) return 1;
        if (eff_light) {
            if (lp_theme_blend(tert, surf, LP_THEME_BLEND_TERT_CONT_LIGHT, &tert_c) != 0) return 1;
        } else {
            if (lp_theme_blend(tert, surf2, LP_THEME_BLEND_TERT_CONT_DARK, &tert_c) != 0) return 1;
        }
        if (lp_theme_best_on_color(tert_c, ink, bg, 1, LP_THEME_WCAG_AA_TEXT, &on_tert_c) != 0) return 1;
        if (lp_theme_ensure_min_contrast_against_both(tk("err"), bg, surf, LP_THEME_WCAG_AA_TEXT, &err) != 0) return 1;
        if (lp_theme_best_on_color(err, eff_light ? 0xFFFFFFFFu : bg, ink, 1, LP_THEME_WCAG_AA_TEXT, &on_err) != 0) return 1;
        if (eff_light) {
            if (lp_theme_blend(err, 0xFFFFFFFFu, LP_THEME_BLEND_ERR_CONT_LIGHT, &err_c) != 0) return 1;
        } else {
            if (lp_theme_blend(err, bg, LP_THEME_BLEND_ERR_CONT_DARK, &err_c) != 0) return 1;
        }
        if (lp_theme_best_on_color(err_c, ink, err, 1, LP_THEME_WCAG_AA_TEXT, &on_err_c) != 0) return 1;
        if (force_void) {
            if (lp_theme_blend(pri, surf2, LP_THEME_BLEND_OUTV_VOID, &outv) != 0) return 1;
        } else {
            outv = tk("outv");
        }
        /* 1440e2c4 statusToken chain: ensure against bg + surf,
         * then against the elevated panel container surf2 (==
         * surfaceContainerHigh) — lp_theme_status_token. */
        if (lp_theme_status_token(tk("ok"), bg, surf, surf2, &ok) != 0) return 1;
        if (lp_theme_status_token(tk("warn"), bg, surf, surf2, &warn) != 0) return 1;
        if (lp_theme_status_token(tk("info"), bg, surf, surf2, &info) != 0) return 1;
        if (lp_theme_status_token(tk("bdg"), bg, surf, surf2, &badge) != 0) return 1;
        if (lp_theme_best_on_color(badge, tk("onbdg"), ink, 1, LP_THEME_WCAG_AA_TEXT, &on_badge) != 0) return 1;
        if (lp_theme_best_on_color(ok, bg, ink, 1, LP_THEME_WCAG_AA_TEXT, &on_ok) != 0) return 1;
        if (lp_theme_best_on_color(warn, bg, ink, 1, LP_THEME_WCAG_AA_TEXT, &on_warn) != 0) return 1;
        if (lp_theme_best_on_color(info, bg, ink, 1, LP_THEME_WCAG_AA_TEXT, &on_info) != 0) return 1;
        *s = ModelScheme{bg, surf, surf2, ink, ink2, pri, on_pri, pric, on_pric,
                         sec, on_sec, sec_c, on_sec_c, tert, on_tert, tert_c, on_tert_c,
                         err, on_err, err_c, on_err_c, outv,
                         ok, warn, info, badge, on_badge, on_ok, on_warn, on_info,
                         eff_light};
        return 0;
    };

    {
        /* One combo, spot-checked field-for-field against the
         * Python reference model (ink x modern_glass): the
         * builder must reproduce Theme.kt's slot values. */
        LpLayoutPack layout;
        ModelScheme s{};
        check("model: ink x modern_glass builds",
              lp_theme_layout_by_key("modern_glass", &layout) == 0 &&
                  build_scheme("ink", layout, &s) == 0);
        check_argb("model: ink x modern_glass bg", s.bg, 0xFF0A1112u);
        check_argb("model: ink x modern_glass surf", s.surf, 0xFF101A1Cu);
        check_argb("model: ink x modern_glass ink (unchanged)", s.ink, 0xFFD7F5E6u);
        check_argb("model: ink x modern_glass pri", s.pri, 0xFF6CFF9Au);
        check_argb("model: ink x modern_glass onPri", s.on_pri, 0xFF0A1112u);
        check_argb("model: ink x modern_glass priC", s.pric, 0xFF1F6640u);
        check_argb("model: ink x modern_glass onPriC", s.on_pric, 0xFFD7F5E6u);
        check_argb("model: ink x modern_glass sec (moved to meet 3.0 chrome; raw ratio 2.23)",
                   s.sec, 0xFF586673u);
        check_argb("model: ink x modern_glass onSec", s.on_sec, 0xFFD7F5E6u);
        check("model: ink x modern_glass is dark", s.is_light == 0);

        /* LCARS void rule, spot-checked on a light palette:
         * aero x lcars forces pure-black bg + dark polarity. */
        LpLayoutPack lcars;
        ModelScheme v{};
        check("model: aero x lcars builds",
              lp_theme_layout_by_key("lcars", &lcars) == 0 &&
                  build_scheme("aero", lcars, &v) == 0);
        check_argb("model: aero x lcars bg is pure black (void)", v.bg, 0xFF000000u);
        check_argb("model: aero x lcars surf is void surf", v.surf, 0xFF0E0E14u);
        check_argb("model: aero x lcars surf2 is void surf2", v.surf2, 0xFF1A1A24u);
        check_argb("model: aero x lcars ink is void ink override", v.ink, 0xFFF4F6FAu);
        check("model: aero x lcars forces dark polarity", v.is_light == 0);
    }

    {
        /* The full matrix: every palette x layout pair meets
         * the Android test's thresholds (19 text >= 4.45,
         * 8 chrome >= 2.95), the void rule holds, and no
         * slot leaks the M3 default purple. The V4 vectors
         * (1440e2c4 decFeatureChromePairingsMeetContrastAcross
         * Matrix) run here too: secondary/tertiary vs bg+surf,
         * status tokens vs surf2, chip pairings at 90% alpha,
         * translucent-surface text, void accents vs black —
         * plus the PR #7 logo lockup (title/subtitle vs bg and
         * surf, >= 4.45) over all 952 combinations. Failures
         * print per-combination; the count below is the headline. */
        int matrix_checks = 0;
        int matrix_failures = 0;
        double worst_text = 99.0;
        double worst_chrome = 99.0;
        for (int pi = 0; pi < LP_THEME_PALETTE_COUNT; pi++) {
            LpPaletteDef pal;
            if (lp_theme_palette_by_index(pi, &pal) != 0) { matrix_failures++; continue; }
            for (int li = 0; li < LP_THEME_LAYOUT_PACK_COUNT; li++) {
                LpLayoutPack layout;
                if (lp_theme_layout_by_index(li, &layout) != 0) { matrix_failures++; continue; }
                ModelScheme s{};
                if (build_scheme(pal.key, layout, &s) != 0) {
                    std::printf("  [FAIL] matrix %s x %s did not build\n", pal.key, layout.key);
                    matrix_failures++;
                    continue;
                }
                auto ratio_of = [](uint32_t a, uint32_t b, double* r) {
                    return lp_theme_contrast_ratio(a, b, r) == 0;
                };
                /* Void rule + polarity. */
                matrix_checks++;
                if (layout.use_void_background) {
                    if (s.bg != 0xFF000000u || s.is_light) {
                        std::printf("  [FAIL] matrix %s x %s void rule\n", pal.key, layout.key);
                        matrix_failures++;
                    }
                } else if (s.is_light != pal.light) {
                    std::printf("  [FAIL] matrix %s x %s polarity\n", pal.key, layout.key);
                    matrix_failures++;
                }
                /* No M3 default purple bleed — except the two
                 * deliberate M3 baselines (D220, decision B,
                 * Android 9e8e10e9): material_design /
                 * material_design_dark ARE the M3 baseline by
                 * design, so an exact match is intended, not a
                 * leak. The check still guards the other 54
                 * palettes. */
                matrix_checks++;
                const int is_m3_baseline =
                    std::strcmp(pal.key, "material_design") == 0 ||
                    std::strcmp(pal.key, "material_design_dark") == 0;
                if (!is_m3_baseline &&
                    (s.pri == 0xFF6750A4u || s.pri == 0xFFD0BCFFu ||
                     s.sec_c == 0xFFE8DEF8u || s.sec_c == 0xFF4A4458u)) {
                    std::printf("  [FAIL] matrix %s x %s M3 purple bleed\n", pal.key, layout.key);
                    matrix_failures++;
                }
                /* Text pairs (fg, bg). */
                struct Pair { uint32_t fg, bg; const char* label; };
                const Pair text_pairs[] = {
                    { s.ink, s.bg, "onBackground" }, { s.ink, s.surf, "onSurface" },
                    { s.ink2, s.bg, "onSurfaceVariant/bg" }, { s.ink2, s.surf, "onSurfaceVariant/surf" },
                    { s.on_pri, s.pri, "onPrimary" }, { s.on_pric, s.pric, "onPrimaryContainer" },
                    { s.on_sec, s.sec, "onSecondary" }, { s.on_sec_c, s.sec_c, "onSecondaryContainer" },
                    { s.on_tert, s.tert, "onTertiary" }, { s.on_tert_c, s.tert_c, "onTertiaryContainer" },
                    { s.err, s.bg, "error/bg" }, { s.err, s.surf, "error/surf" },
                    { s.on_err, s.err, "onError" }, { s.on_err_c, s.err_c, "onErrorContainer" },
                    { s.bg, s.ink, "inverseOnSurface" },
                    { s.on_badge, s.badge, "onBadge" }, { s.on_ok, s.ok, "onOk" },
                    { s.on_warn, s.warn, "onWarn" }, { s.on_info, s.info, "onInfo" },
                };
                for (size_t k = 0; k < sizeof(text_pairs) / sizeof(text_pairs[0]); k++) {
                    double r = 0;
                    matrix_checks++;
                    if (!ratio_of(text_pairs[k].fg, text_pairs[k].bg, &r) || r < LP_THEME_TEST_TEXT_MIN) {
                        std::printf("  [FAIL] matrix %s x %s text %s %.2f\n",
                                    pal.key, layout.key, text_pairs[k].label, r);
                        matrix_failures++;
                    }
                    if (r < worst_text) worst_text = r;
                }
                /* Chrome pairs (fg, bg). */
                const Pair chrome_pairs[] = {
                    { s.pri, s.bg, "primary/bg" }, { s.pri, s.surf, "primary/surf" },
                    { s.ok, s.bg, "ok/bg" }, { s.ok, s.surf, "ok/surf" },
                    { s.warn, s.bg, "warn/bg" }, { s.warn, s.surf, "warn/surf" },
                    { s.info, s.bg, "info/bg" }, { s.info, s.surf, "info/surf" },
                };
                for (size_t k = 0; k < sizeof(chrome_pairs) / sizeof(chrome_pairs[0]); k++) {
                    double r = 0;
                    matrix_checks++;
                    if (!ratio_of(chrome_pairs[k].fg, chrome_pairs[k].bg, &r) || r < LP_THEME_TEST_CHROME_MIN) {
                        std::printf("  [FAIL] matrix %s x %s chrome %s %.2f\n",
                                    pal.key, layout.key, chrome_pairs[k].label, r);
                        matrix_failures++;
                    }
                    if (r < worst_chrome) worst_chrome = r;
                }
                /* V4 (1440e2c4): accent text, status tokens on the
                 * elevated panel container, chip pairings at 90%
                 * alpha over the dock, translucent-surface text,
                 * void accents vs pure black. surf2 IS
                 * surfaceContainerHigh here. */
                const Pair v4_chrome_pairs[] = {
                    { s.sec, s.bg, "V4 secondary/bg" }, { s.sec, s.surf, "V4 secondary/surf" },
                    { s.tert, s.bg, "V4 tertiary/bg" }, { s.tert, s.surf, "V4 tertiary/surf" },
                    { s.ok, s.surf2, "V4 ok/surf2" }, { s.warn, s.surf2, "V4 warn/surf2" },
                    { s.info, s.surf2, "V4 info/surf2" }, { s.badge, s.surf2, "V4 badge/surf2" },
                };
                for (size_t k = 0; k < sizeof(v4_chrome_pairs) / sizeof(v4_chrome_pairs[0]); k++) {
                    double r = 0;
                    matrix_checks++;
                    if (!ratio_of(v4_chrome_pairs[k].fg, v4_chrome_pairs[k].bg, &r) || r < LP_THEME_TEST_CHROME_MIN) {
                        std::printf("  [FAIL] matrix %s x %s chrome %s %.2f\n",
                                    pal.key, layout.key, v4_chrome_pairs[k].label, r);
                        matrix_failures++;
                    }
                    if (r < worst_chrome) worst_chrome = r;
                }
                {
                    /* Chip pairings: matched on-colour vs the
                     * accent at 90% alpha over the dock (surf2).
                     * lerp(surf2, accent, 0.90) == blend(surf2,
                     * accent, 0.90). */
                    struct ChipPair { uint32_t fg, accent; const char* label; };
                    const ChipPair chip_pairs[] = {
                        { s.on_sec, s.sec, "V4 chip onSecondary" },
                        { s.on_tert, s.tert, "V4 chip onTertiary" },
                        { s.on_err, s.err, "V4 chip onError" },
                        { s.on_warn, s.warn, "V4 chip onWarn" },
                    };
                    for (size_t k = 0; k < sizeof(chip_pairs) / sizeof(chip_pairs[0]); k++) {
                        uint32_t dock = 0;
                        double r = 0;
                        matrix_checks++;
                        if (lp_theme_blend(s.surf2, chip_pairs[k].accent,
                                           LP_THEME_CHIP_ALPHA, &dock) != 0 ||
                            !ratio_of(chip_pairs[k].fg, dock, &r) ||
                            r < LP_THEME_TEST_CHROME_MIN) {
                            std::printf("  [FAIL] matrix %s x %s chrome %s %.2f\n",
                                        pal.key, layout.key, chip_pairs[k].label, r);
                            matrix_failures++;
                        }
                        if (r < worst_chrome) worst_chrome = r;
                    }
                }
                {
                    /* Translucent-surface text (>= 4.45): HUD
                     * telemetry strip (surface 78% over bg),
                     * picker selected tile (primaryContainer 35%
                     * over surface), buy drawer (secondaryContainer
                     * 60% over surface), incident strip
                     * (errorContainer 35% over surface). */
                    struct TransPair { uint32_t back_a, back_b; float alpha; const char* label; };
                    const TransPair trans_pairs[] = {
                        { s.bg, s.surf, LP_THEME_HUD_TELEMETRY_ALPHA, "V4 hud telemetry strip" },
                        { s.surf, s.pric, LP_THEME_PICKER_TILE_ALPHA, "V4 picker selected tile" },
                        { s.surf, s.sec_c, LP_THEME_BUY_DRAWER_ALPHA, "V4 buy confirm drawer" },
                        { s.surf, s.err_c, LP_THEME_INCIDENT_STRIP_ALPHA, "V4 incident strip" },
                    };
                    for (size_t k = 0; k < sizeof(trans_pairs) / sizeof(trans_pairs[0]); k++) {
                        uint32_t back = 0;
                        double r = 0;
                        matrix_checks++;
                        if (lp_theme_blend(trans_pairs[k].back_a,
                                           trans_pairs[k].back_b,
                                           trans_pairs[k].alpha, &back) != 0 ||
                            !ratio_of(s.ink, back, &r) ||
                            r < LP_THEME_TEST_TEXT_MIN) {
                            std::printf("  [FAIL] matrix %s x %s text %s %.2f\n",
                                        pal.key, layout.key, trans_pairs[k].label, r);
                            matrix_failures++;
                        }
                        if (r < worst_text) worst_text = r;
                    }
                }
                if (layout.use_void_background) {
                    /* LCARS void: accent labels sit directly on
                     * pure-black void. */
                    const Pair void_pairs[] = {
                        { s.pri, 0xFF000000u, "V4 lcars primary vs void" },
                        { s.sec, 0xFF000000u, "V4 lcars secondary vs void" },
                        { s.tert, 0xFF000000u, "V4 lcars tertiary vs void" },
                        { s.err, 0xFF000000u, "V4 lcars error vs void" },
                    };
                    for (size_t k = 0; k < sizeof(void_pairs) / sizeof(void_pairs[0]); k++) {
                        double r = 0;
                        matrix_checks++;
                        if (!ratio_of(void_pairs[k].fg, void_pairs[k].bg, &r) || r < LP_THEME_TEST_CHROME_MIN) {
                            std::printf("  [FAIL] matrix %s x %s chrome %s %.2f\n",
                                        pal.key, layout.key, void_pairs[k].label, r);
                            matrix_failures++;
                        }
                        if (r < worst_chrome) worst_chrome = r;
                    }
                }
                {
                    /* PR #7 logo lockup: title/subtitle colours
                     * (ink/ink2 enforced to 4.5 vs bg+surf) hold
                     * >= 4.45 vs bg and surf, every combination. */
                    uint32_t title_c = 0, subtitle_c = 0;
                    if (lp_logo_lockup_text_colours(s.ink, s.ink2, s.bg, s.surf,
                                                    &title_c, &subtitle_c) != 0) {
                        matrix_checks++;
                        std::printf("  [FAIL] matrix %s x %s logo lockup did not build\n",
                                    pal.key, layout.key);
                        matrix_failures++;
                    } else {
                        const Pair lpairs[] = {
                            { title_c, s.bg, "PR7 logo title/bg" },
                            { title_c, s.surf, "PR7 logo title/surf" },
                            { subtitle_c, s.bg, "PR7 logo subtitle/bg" },
                            { subtitle_c, s.surf, "PR7 logo subtitle/surf" },
                        };
                        for (size_t k = 0; k < sizeof(lpairs) / sizeof(lpairs[0]); k++) {
                            double r = 0;
                            matrix_checks++;
                            if (!ratio_of(lpairs[k].fg, lpairs[k].bg, &r) || r < LP_THEME_TEST_TEXT_MIN) {
                                std::printf("  [FAIL] matrix %s x %s text %s %.2f\n",
                                            pal.key, layout.key, lpairs[k].label, r);
                                matrix_failures++;
                            }
                            if (r < worst_text) worst_text = r;
                        }
                    }
                }
            }
        }
        std::printf("  matrix: %d pair checks over 952 combinations, %d failures\n",
                    matrix_checks, matrix_failures);
        std::printf("  matrix: worst text ratio %.3f (floor 4.45), worst chrome ratio %.3f (floor 2.95)\n",
                    worst_text, worst_chrome);
        checks += matrix_checks;
        failures += matrix_failures;
        check("matrix: worst text ratio >= 4.45", worst_text >= 4.45);
        check("matrix: worst chrome ratio >= 2.95", worst_chrome >= 2.95);
    }

    std::printf("layout_theme_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (contrast goldens "
                                "from ColorContrast.kt, catalogue + token "
                                "table from LayoutPacks.kt / Palettes.kt, "
                                "952-combination matrix per ThemeAndLayoutTest, "
                                "session verbs honest vs the stub, no live "
                                "leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("layout_theme_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
