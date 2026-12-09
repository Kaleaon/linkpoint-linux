/*
 * c370_theme_harness — non-Qt check of the cycle-370 theme-data
 * extension (mirror cycle 370, Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit 853f4c00
 * "feat(materials): enable depth culling and correct sky dome
 * clipping", parent d7557524; remote Android main now
 * fe51689d, a README-only marker on top; v2.0.0.107 LIVE).
 * THEME DATA ONLY — the materials/renderer half of the same
 * commit is cycle 369; the rest of the UI-shell half
 * (ClassicAppShells / LiquidGlassShaders /
 * SkinNativeControls + the screen deltas: DesignPackShells,
 * LoginScreen, MoreScreens, PeopleScreens, Root,
 * SettingsThemeStyle, WorldChatBar, WorldDiagnosticsPanel,
 * AccessibleControls, ThemedToolChrome, AdaptiveSplitCockpit,
 * ViewerHost) is DESIGN-GATED and is NOT mirrored here.
 *
 * This harness pins the 5 new palettes (indices 51..55,
 * trunk order) with all 115 token values verbatim from
 * Palettes.kt at 853f4c00 (mechanically transcribed,
 * never hand-typed), the 4 new layout packs appended in
 * trunk order (indices 13..16) plus the frutiger_aero
 * MERGE into the design row at index 2, the group counts
 * 17/13/13/13, daylight ⟺ light over all 56, the catalogue
 * shape (56 palettes, 17 packs, 952 combinations — exactly
 * Android's 17 x 56), the 12 FEATURED_COMBOS resolving
 * against the catalogue, the WCAG AA pri bars on the 5 new
 * raw pri values, the glass-effects predicate over all 18
 * chrome values, the glass toggle key + default, and the
 * navchrome-resolver gap for the 5 new chromes (D-C370-8).
 *
 * Families follow the trunk's full 56-key FAMILIES table
 * in LayoutPacks.kt at 853f4c00 (TERMINAL 17 / CONSOLE
 * 13 / METAL 13 / DAYLIGHT 13): winamp_classic ->
 * TERMINAL_NEON (explicit); aero_aurora -> CONSOLE_AMBER
 * (explicit); xmb_wave -> METAL_JEWEL (the else branch);
 * win95_classic / aqua_pinstripe -> DAYLIGHT (both light,
 * so the daylight ⟺ light rule holds over all 56).
 *
 * Packs: frutiger_aero does NOT append — its key already
 * IS the design pack at catalogue index 2, so the trunk
 * landing FILLS that placeholder (D-C370-2): design
 * classification stays design-pinned (TABS / ROUNDED /
 * COMFORTABLE, "Nunito Sans"), geometry goes trunk-verbatim
 * (10/14/18 dp corners, 1 dp border, 10 dp spacing, 0.2
 * tracking), geometry_pinned 0 -> 1, nav_chrome NONE ->
 * FRUTIGER_AERO. The merge records a real trunk-vs-design
 * divergence: the design pins corner endpoints 12/18 dp
 * ("12-18px curved corners") while the trunk ships
 * cornerSmall 10 (large matches at 18) — the merged row
 * carries trunk geometry. The other four packs have NO
 * design entry, so their nav-model / corner / density /
 * font-name fields are TRUNK-MAPPED (D-C370-2): nav TABS;
 * corner SHARP iff max corner <= 4 dp else ROUNDED;
 * density COMPACT iff spacing <= 10 dp else STANDARD;
 * fonts "Monospace" / "Sans Serif" from the FontFamily
 * class. Geometry is pinned (from the trunk), only the
 * design classification is mapped.
 *
 * Glass (Prefs.kt + Theme.kt at 853f4c00): the toggle is
 * Prefs glassEffectsEnabled, key "glass_effects_enabled",
 * default true; Theme.kt LocalGlassEffectsEnabled defaults
 * true and LinkpointTheme takes a glassEffectsEnabled
 * param defaulting true. The C side carries the key, the
 * default, and the supportsGlassEffects() predicate as
 * pure data — NO session verb (D-C370-5); the shell owns
 * the persisted bit in theme.json.
 *
 * The stub table is the contract half: the real .so must
 * reproduce these numbers; the vectors are its
 * conformance suite. Same standing as the other
 * harnesses: a LINK CHECK ONLY. No Qt 6 build, no live
 * leg claimed.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them): the
 * LIQUID_GLASS subtitle change is recorded in the params
 * doc, not in any C symbol (no C symbol carries
 * subtitles); the navchrome resolvers (lp_nav_chrome_*
 * family) do NOT accept the 5 new chromes yet — their
 * validity bound is still COMPACT_DOCK (12) and they
 * return LP_INVALID_ARGUMENT for 13..17, because the
 * per-chrome panel/border/header/chip values live in
 * ThemedToolChrome.kt, whose port is design-gated
 * (D-C370-8); the trunk's orbital / compact packs stay
 * out of this contract (cycle-80 note, no design
 * counterpart); aqua_pinstripe is the weakest new pri
 * bar at 5.58:1 (still AA text); win95_classic pri is
 * dark navy on light silver (9.09:1) — the only new
 * dark-on-light pri.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_argb(const char* name, uint32_t got, uint32_t want) {
    checks++;
    const int ok = (got == want);
    std::printf("  [%s] %s (got 0x%08X, want 0x%08X)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

static int token(const char* pal, const char* tok, uint32_t* out) {
    return lp_theme_palette_token(pal, tok, out);
}

static const char* kTokens[LP_THEME_TOKEN_COUNT] = {
    "bg", "surf", "surf2", "ink", "ink2", "pri", "onpri", "priC",
    "onpriC", "sec", "onsec", "sec2", "bdg", "onbdg", "info", "outv",
    "ok", "err", "warn", "sky1", "sky2", "gnd", "gnd2"
};

struct ExpectedC370 {
    const char* key;
    const char* name;
    int light;
    LpPaletteFamily family;
    uint32_t tokens[LP_THEME_TOKEN_COUNT];
};

/* The 5 cycle-370 palettes, trunk order (indices 51..55).
 * Token values mechanically transcribed from Palettes.kt
 * at 853f4c00. */
static const ExpectedC370 kC370[5] = {
    { "winamp_classic", "Winamp Classic LED", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF0B0E12u, 0xFF1A1F29u, 0xFF28303Eu, 0xFFE8FFF0u, 0xFFA9C7B6u, 0xFF42FF68u, 0xFF07140Au, 0xFF1A572Au, 0xFFE8FFF0u, 0xFF6EC6FFu, 0xFF07121Cu, 0xFFFFC857u, 0xFF6EC6FFu, 0xFF07121Cu, 0xFF6EC6FFu, 0xFF53637Du, 0xFF42FF68u, 0xFFFF6B72u, 0xFFFFC857u, 0xFF1E2B3Du, 0xFF111822u, 0xFF151C26u, 0xFF0B0E12u } },
    { "aero_aurora", "Aero Aurora Glass", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF071522u, 0xFF0F2438u, 0xFF193752u, 0xFFEAF8FFu, 0xFFA7CFE6u, 0xFF56DCFFu, 0xFF041420u, 0xFF135578u, 0xFFEAF8FFu, 0xFF6CEB9Bu, 0xFF051A0Fu, 0xFFFFD166u, 0xFF56DCFFu, 0xFF041420u, 0xFF56DCFFu, 0xFF3F6E91u, 0xFF6CEB9Bu, 0xFFFF7582u, 0xFFFFD166u, 0xFF134E6Fu, 0xFF09253Bu, 0xFF0C2A40u, 0xFF071522u } },
    { "xmb_wave", "XMB Midnight Wave", 0, LP_PALETTE_FAMILY_METAL_JEWEL, { 0xFF0B1121u, 0xFF131D36u, 0xFF1F2E52u, 0xFFF0F5FFu, 0xFFB3C3E6u, 0xFF7FD4FFu, 0xFF081426u, 0xFF1D4D7Au, 0xFFF0F5FFu, 0xFFC0B0FFu, 0xFF110D26u, 0xFF6CE6B8u, 0xFF7FD4FFu, 0xFF081426u, 0xFF7FD4FFu, 0xFF49608Fu, 0xFF6CE6B8u, 0xFFFF7A8Cu, 0xFFFFD275u, 0xFF1F386Eu, 0xFF101C3Bu, 0xFF142140u, 0xFF0B1121u } },
    { "win95_classic", "Windows 95 Classic", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFDCE0E4u, 0xFFEAECEFu, 0xFFC9CFD6u, 0xFF0B0E12u, 0xFF333942u, 0xFF0B2C8Au, 0xFFFFFFFFu, 0xFFC8D6F5u, 0xFF071A52u, 0xFF005C61u, 0xFFFFFFFFu, 0xFF7A4400u, 0xFF0B2C8Au, 0xFFFFFFFFu, 0xFF005C61u, 0xFF68707Au, 0xFF0F6636u, 0xFFAD1622u, 0xFF7A4400u, 0xFF287D7Du, 0xFF195E5Eu, 0xFFD2D7DCu, 0xFFB8BFC7u } },
    { "aqua_pinstripe", "Mac OS Aqua Pinstripe", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFEDF1F7u, 0xFFF8FAFDu, 0xFFDEE5F0u, 0xFF141B26u, 0xFF3E4B5Eu, 0xFF095CC2u, 0xFFFFFFFFu, 0xFFD1E5FFu, 0xFF092347u, 0xFF3E5673u, 0xFFFFFFFFu, 0xFF13706Bu, 0xFF095CC2u, 0xFFFFFFFFu, 0xFF13706Bu, 0xFF7D8C9Fu, 0xFF126E44u, 0xFFB81D2Bu, 0xFF8C4E00u, 0xFFC4DCF7u, 0xFFE3EEF9u, 0xFFE2E8F0u, 0xFFCED7E3u } },
};

/* The 4 cycle-370 layout packs appended in trunk order
 * (indices 13..16). Geometry verbatim from
 * LayoutPacks.kt at 853f4c00. */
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

static const ExpectedPack kC370Packs[4] = {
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

/* The 12 FEATURED_COMBOS from LayoutPacks.kt at 853f4c00
 * (head source order: liquid_glass_light moved first).
 * No C symbol carries them in the theme contract; this
 * harness pins that every referenced layout + palette
 * key resolves in the catalogue. The appearancepicker
 * table carries them (D-C370-7) and pins the order. */
struct FeaturedCombo {
    const char* id;
    const char* label;
    const char* layout_key;
    const char* palette_key;
};

static const FeaturedCombo kFeatured[12] = {
    { "liquid_glass_light", "Liquid Glass", "liquid_glass", "liquid_glass" },
    { "pipboy_3000", "Pip-Boy 3000", "pipboy", "pipboy_green" },
    { "mojave_amber", "Mojave Amber", "pipboy", "pipboy_amber" },
    { "metro_zune_hd", "Zune Metro", "metro", "metro_zune" },
    { "winamp_classic_combo", "Winamp 2.x", "winamp", "winamp_classic" },
    { "win95_desktop", "Windows 95", "win95", "win95_classic" },
    { "frutiger_aero_glass", "Frutiger Aero", "frutiger_aero", "aero_aurora" },
    { "psp_xmb_wave", "PSP XMB", "psp_xmb", "xmb_wave" },
    { "mac_aqua_gel", "Mac OS Aqua", "mac_aqua", "aqua_pinstripe" },
    { "stargate_atlantis", "Stargate Atlantis", "stargate", "stargate_atlantis" },
    { "m3_expressive_dark", "M3 Expressive", "m3_expressive", "material_design_dark" },
    { "lcars_tng", "LCARS TNG", "lcars", "lcars_tng" },
};

/* ---- Contrast bar: raw pri vs bg >= 4.5 (WCAG AA text) ------ */
static void check_pri_bar(const char* pal, double want) {
    uint32_t pri = 0, bg = 0;
    double ratio = -1.0;
    const int ok = (token(pal, "pri", &pri) == 0) &&
                   (token(pal, "bg", &bg) == 0) &&
                   (lp_theme_contrast_ratio(pri, bg, &ratio) == 0) &&
                   (ratio >= 4.5) && (ratio - want < 0.05) &&
                   (want - ratio < 0.05);
    char tag[96];
    std::snprintf(tag, sizeof(tag), "C370 pri/bg %s >= 4.5", pal);
    checks++;
    std::printf("  [%s] %s (ratio %.4f, want %.2f)\n",
                ok ? "ok" : "FAIL", tag, ratio, want);
    if (!ok) failures++;
}

int main() {
    /* ---- Catalogue shape ------------------------------------- */
    {
        int count = -1;
        check("C370 palette count is 56 (51 + 5)",
              lp_theme_palette_count(&count) == 0 && count == 56);
        check("C370 layout count is 17 (13 + 4 appended; frutiger_aero merged, not appended)",
              lp_theme_layout_count(&count) == 0 && count == 17);
        check("C370 combinations are 952 (17 x 56 — exactly Android's)",
              LP_THEME_COMBINATION_COUNT == 952 &&
                  LP_THEME_COMBINATION_COUNT ==
                      LP_THEME_LAYOUT_PACK_COUNT * LP_THEME_PALETTE_COUNT);
    }

    /* ---- Identity + all 115 token values --------------------- */
    for (int i = 0; i < 5; i++) {
        const ExpectedC370& e = kC370[i];
        LpPaletteDef by_key{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C370 by_key %s ok", e.key);
        check(tag, lp_theme_palette_by_key(e.key, &by_key) == 0);
        std::snprintf(tag, sizeof(tag), "C370 %s name", e.key);
        check(tag, std::strcmp(by_key.name, e.name) == 0);
        std::snprintf(tag, sizeof(tag), "C370 %s light flag", e.key);
        check(tag, by_key.light == e.light);
        std::snprintf(tag, sizeof(tag), "C370 %s family (FAMILIES table)", e.key);
        check(tag, by_key.family == e.family);
        LpPaletteFamily fam = LP_PALETTE_FAMILY_ALL;
        std::snprintf(tag, sizeof(tag), "C370 %s lp_theme_palette_family", e.key);
        check(tag, lp_theme_palette_family(e.key, &fam) == 0 && fam == e.family);
        LpPaletteDef by_index{};
        std::snprintf(tag, sizeof(tag), "C370 by_index %d is %s", 51 + i, e.key);
        check(tag, lp_theme_palette_by_index(51 + i, &by_index) == 0 &&
                     std::strcmp(by_index.key, e.key) == 0);
        std::snprintf(tag, sizeof(tag), "C370 %s note present", e.key);
        check(tag, by_key.note[0] != '\0');
        for (int ti = 0; ti < LP_THEME_TOKEN_COUNT; ti++) {
            uint32_t got = 0;
            std::snprintf(tag, sizeof(tag), "C370 %s.%s", e.key, kTokens[ti]);
            if (token(e.key, kTokens[ti], &got) != 0) got = 0xDEADBEEFu;
            check_argb(tag, got, e.tokens[ti]);
        }
    }

    /* ---- The frutiger_aero merge (index 2) ------------------- */
    {
        LpLayoutPack got{};
        check("C370 by_index 2 is still frutiger_aero (merged, not duplicated)",
              lp_theme_layout_by_index(2, &got) == 0 &&
                  std::strcmp(got.key, "frutiger_aero") == 0);
        check("C370 frutiger_aero nav chrome is FRUTIGER_AERO (was NONE)",
              got.nav_chrome == LP_NAV_CHROME_FRUTIGER_AERO);
        check("C370 frutiger_aero geometry_pinned is 1 (was 0)",
              got.geometry_pinned == 1);
        check("C370 frutiger_aero corners are trunk 10/14/18 (design pinned 12/18; small diverges, recorded)",
              got.corner_small_dp == 10.0f &&
                  got.corner_medium_dp == 14.0f &&
                  got.corner_large_dp == 18.0f);
        check("C370 frutiger_aero border/spacing/tracking are trunk 1/10/0.2",
              got.border_width_dp == 1.0f &&
                  got.spacing_unit_dp == 10.0f &&
                  got.header_letter_spacing == 0.2f);
        check("C370 frutiger_aero design classification kept (TABS/ROUNDED/COMFORTABLE/Nunito Sans)",
              got.nav_model == LP_NAV_MODEL_TABS &&
                  got.corner_profile == LP_CORNER_ROUNDED &&
                  got.density == LP_DENSITY_COMFORTABLE &&
                  std::strcmp(got.display_font, "Nunito Sans") == 0 &&
                  std::strcmp(got.body_font, "Nunito Sans") == 0);
        check("C370 frutiger_aero headline is SEMIBOLD, void 0, upper 0",
              got.headline_weight == LP_HEADLINE_SEMIBOLD &&
                  got.use_void_background == 0 &&
                  got.uppercase_headers == 0);
        LpLayoutPack by_key{};
        check("C370 frutiger_aero by_key round-trip returns the merged row",
              lp_theme_layout_by_key("frutiger_aero", &by_key) == 0 &&
                  by_key.nav_chrome == LP_NAV_CHROME_FRUTIGER_AERO &&
                  by_key.geometry_pinned == 1);
        /* Unpinned packs are now exactly two (material3, cyberpunk). */
        check("C370 exactly two unpinned packs remain (material3, cyberpunk)",
              [&] {
                  int unpinned = 0;
                  for (int i = 0; i < LP_THEME_LAYOUT_PACK_COUNT; i++) {
                      LpLayoutPack p;
                      if (lp_theme_layout_by_index(i, &p) == 0 && !p.geometry_pinned)
                          unpinned++;
                  }
                  return unpinned == 2;
              }());
    }

    /* ---- The 4 appended layout packs ------------------------- */
    for (int i = 0; i < 4; i++) {
        const ExpectedPack& e = kC370Packs[i];
        LpLayoutPack got{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C370 layout by_index %d is %s", 13 + i, e.key);
        check(tag, lp_theme_layout_by_index(13 + i, &got) == 0 &&
                     std::strcmp(got.key, e.key) == 0);
        std::snprintf(tag, sizeof(tag), "C370 layout %s name", e.key);
        check(tag, std::strcmp(got.name, e.name) == 0);
        std::snprintf(tag, sizeof(tag), "C370 layout %s nav model", e.key);
        check(tag, got.nav_model == e.nav);
        std::snprintf(tag, sizeof(tag), "C370 layout %s corner profile", e.key);
        check(tag, got.corner_profile == e.corner);
        std::snprintf(tag, sizeof(tag), "C370 layout %s density", e.key);
        check(tag, got.density == e.density);
        std::snprintf(tag, sizeof(tag), "C370 layout %s nav chrome", e.key);
        check(tag, got.nav_chrome == e.chrome);
        std::snprintf(tag, sizeof(tag), "C370 layout %s font classes", e.key);
        check(tag, got.display_font_class == e.dfont_class &&
                      got.body_font_class == e.bfont_class);
        std::snprintf(tag, sizeof(tag), "C370 layout %s font names", e.key);
        check(tag, std::strcmp(got.display_font, e.dfont) == 0 &&
                      std::strcmp(got.body_font, e.bfont) == 0);
        std::snprintf(tag, sizeof(tag), "C370 layout %s corners", e.key);
        check(tag, got.corner_small_dp == e.cs &&
                      got.corner_medium_dp == e.cm &&
                      got.corner_large_dp == e.cl);
        std::snprintf(tag, sizeof(tag), "C370 layout %s border", e.key);
        check(tag, got.border_width_dp == e.border);
        std::snprintf(tag, sizeof(tag), "C370 layout %s void/upper flags", e.key);
        check(tag, got.use_void_background == e.void_bg &&
                      got.uppercase_headers == e.upper);
        std::snprintf(tag, sizeof(tag), "C370 layout %s spacing/tracking", e.key);
        check(tag, got.spacing_unit_dp == e.spacing &&
                      got.header_letter_spacing == e.tracking);
        std::snprintf(tag, sizeof(tag), "C370 layout %s headline weight", e.key);
        check(tag, got.headline_weight == e.headline);
        std::snprintf(tag, sizeof(tag), "C370 layout %s geometry_pinned", e.key);
        check(tag, got.geometry_pinned == e.pinned);
        LpLayoutPack by_key{};
        std::snprintf(tag, sizeof(tag), "C370 layout %s by_key round-trip", e.key);
        check(tag, lp_theme_layout_by_key(e.key, &by_key) == 0 &&
                      std::strcmp(by_key.key, e.key) == 0);
    }
    /* The old 13 packs are untouched: index 12 is still m3_expressive. */
    {
        LpLayoutPack p{};
        check("C370 index 12 is still m3_expressive (old packs untouched)",
              lp_theme_layout_by_index(12, &p) == 0 &&
                  std::strcmp(p.key, "m3_expressive") == 0);
        check("C370 by_index 17 rejected",
              lp_theme_layout_by_index(17, &p) != 0);
        check("C370 by_index -1 rejected",
              lp_theme_layout_by_index(-1, &p) != 0);
        /* liquid_glass geometry unchanged by the subtitle change. */
        LpLayoutPack lg{};
        check("C370 liquid_glass geometry unchanged (subtitle-only change)",
              lp_theme_layout_by_key("liquid_glass", &lg) == 0 &&
                  std::strcmp(lg.name, "Liquid Glass") == 0 &&
                  lg.nav_chrome == LP_NAV_CHROME_LIQUID_GLASS &&
                  lg.corner_small_dp == 16.0f &&
                  lg.corner_medium_dp == 22.0f &&
                  lg.corner_large_dp == 28.0f);
    }

    /* ---- FEATURED_COMBOS resolve ----------------------------- */
    for (int i = 0; i < 12; i++) {
        const FeaturedCombo& c = kFeatured[i];
        LpLayoutPack layout{};
        LpPaletteDef pal{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C370 featured %s layout %s resolves",
                      c.id, c.layout_key);
        check(tag, lp_theme_layout_by_key(c.layout_key, &layout) == 0 &&
                      std::strcmp(layout.key, c.layout_key) == 0);
        std::snprintf(tag, sizeof(tag), "C370 featured %s palette %s resolves",
                      c.id, c.palette_key);
        check(tag, lp_theme_palette_by_key(c.palette_key, &pal) == 0 &&
                      std::strcmp(pal.key, c.palette_key) == 0);
    }

    /* ---- WCAG AA bars on the 5 new raw pri values ------------ */
    check_pri_bar("winamp_classic", 14.49);
    check_pri_bar("aero_aurora", 11.48);
    check_pri_bar("xmb_wave", 11.43);
    check_pri_bar("win95_classic", 9.09);
    check_pri_bar("aqua_pinstripe", 5.58);

    /* ---- Group counts: 17 / 13 / 13 / 13 -------------------- */
    {
        int term = 0, cons = 0, metal = 0, day = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            if (lp_theme_palette_by_index(i, &p) != 0) { failures++; continue; }
            switch (p.family) {
                case LP_PALETTE_FAMILY_TERMINAL_NEON: term++; break;
                case LP_PALETTE_FAMILY_CONSOLE_AMBER: cons++; break;
                case LP_PALETTE_FAMILY_METAL_JEWEL: metal++; break;
                case LP_PALETTE_FAMILY_DAYLIGHT: day++; break;
                default: failures++; break;
            }
        }
        check("C370 group TERMINAL_NEON is 17", term == 17);
        check("C370 group CONSOLE_AMBER is 13", cons == 13);
        check("C370 group METAL_JEWEL is 13", metal == 13);
        check("C370 group DAYLIGHT is 13", day == 13);
        check("C370 groups sum to 56",
              term + cons + metal + day == 56);
    }

    /* ---- daylight ⟺ light, both ways, over all 56 ------------ */
    {
        int bad = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            if (lp_theme_palette_by_index(i, &p) != 0) { bad++; continue; }
            if ((p.family == LP_PALETTE_FAMILY_DAYLIGHT) != (p.light != 0)) bad++;
        }
        check("C370 daylight ⟺ light over all 56 palettes", bad == 0);
    }

    /* ---- Old 51 palettes unchanged --------------------------- */
    {
        LpPaletteDef p{};
        check("C370 old palette 0 is still ink",
              lp_theme_palette_by_index(0, &p) == 0 &&
                  std::strcmp(p.key, "ink") == 0);
        check("C370 old palette 50 is still liquid_sky",
              lp_theme_palette_by_index(50, &p) == 0 &&
                  std::strcmp(p.key, "liquid_sky") == 0);
        uint32_t v = 0;
        check("C370 cobalt tokens unchanged (D220 spot)",
              token("cobalt", "pri", &v) == 0 && v == 0xFF38BDF8u);
        check("C370 pipboy_green tokens unchanged (C337 spot)",
              token("pipboy_green", "pri", &v) == 0 && v == 0xFF20FF6Bu);
    }

    /* ---- Glass-effects predicate over all 18 chromes --------- */
    {
        struct GlassRow { LpLayoutNavChrome chrome; int want; const char* name; };
        static const GlassRow rows[] = {
            { LP_NAV_CHROME_NONE, 0, "NONE" },
            { LP_NAV_CHROME_BOTTOM_DOCK, 1, "BOTTOM_DOCK" },
            { LP_NAV_CHROME_BOTTOM_TERMINAL, 0, "BOTTOM_TERMINAL" },
            { LP_NAV_CHROME_LCARS_SPLIT_FRAME, 0, "LCARS_SPLIT_FRAME" },
            { LP_NAV_CHROME_TOP_PIVOT, 0, "TOP_PIVOT" },
            { LP_NAV_CHROME_LEFT_RAIL, 0, "LEFT_RAIL" },
            { LP_NAV_CHROME_BOTTOM_EDITORIAL, 0, "BOTTOM_EDITORIAL" },
            { LP_NAV_CHROME_ORBITAL_HUD, 1, "ORBITAL_HUD" },
            { LP_NAV_CHROME_COMPACT_DOCK, 0, "COMPACT_DOCK" },
            { LP_NAV_CHROME_PIP_BOY, 0, "PIP_BOY" },
            { LP_NAV_CHROME_STARGATE_COMMAND, 0, "STARGATE_COMMAND" },
            { LP_NAV_CHROME_LIQUID_GLASS, 1, "LIQUID_GLASS" },
            { LP_NAV_CHROME_M3_EXPRESSIVE, 0, "M3_EXPRESSIVE" },
            { LP_NAV_CHROME_WINAMP_CLASSIC, 0, "WINAMP_CLASSIC" },
            { LP_NAV_CHROME_WIN95_CLASSIC, 0, "WIN95_CLASSIC" },
            { LP_NAV_CHROME_FRUTIGER_AERO, 1, "FRUTIGER_AERO" },
            { LP_NAV_CHROME_PSP_XMB, 1, "PSP_XMB" },
            { LP_NAV_CHROME_MAC_AQUA, 1, "MAC_AQUA" },
        };
        for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
            char tag[96];
            std::snprintf(tag, sizeof(tag), "C370 glass %s is %d",
                          rows[i].name, rows[i].want);
            check(tag, lp_nav_chrome_supports_glass_effects(rows[i].chrome) ==
                          rows[i].want);
        }
        check("C370 glass out-of-range chrome 99 is 0",
              lp_nav_chrome_supports_glass_effects(
                  (LpLayoutNavChrome)99) == 0);
        check("C370 glass negative chrome -1 is 0",
              lp_nav_chrome_supports_glass_effects(
                  (LpLayoutNavChrome)-1) == 0);
    }

    /* ---- Glass toggle key + default (pure data, no verb) ----- */
    check("C370 glass prefs key is glass_effects_enabled",
          std::strcmp(LP_THEME_PREFS_GLASS_EFFECTS_KEY,
                      "glass_effects_enabled") == 0);
    check("C370 glass default is on (1)",
          LP_THEME_GLASS_EFFECTS_DEFAULT == 1);

    /* ---- Navchrome-resolver gap (D-C370-8) ------------------- */
    {
        LpNavChromeCorners corners{};
        LpNavChromeContainer container{};
        const LpLayoutNavChrome news[] = {
            LP_NAV_CHROME_WINAMP_CLASSIC, LP_NAV_CHROME_WIN95_CLASSIC,
            LP_NAV_CHROME_FRUTIGER_AERO, LP_NAV_CHROME_PSP_XMB,
            LP_NAV_CHROME_MAC_AQUA,
        };
        for (int i = 0; i < 5; i++) {
            char tag[96];
            std::snprintf(tag, sizeof(tag),
                          "C370 panel_shape rejects new chrome %d (D-C370-8)",
                          (int)news[i]);
            check(tag, lp_nav_chrome_panel_shape(news[i], 12.0f, 16.0f,
                                                 &corners) != LP_OK);
            std::snprintf(tag, sizeof(tag),
                          "C370 panel_container rejects new chrome %d (D-C370-8)",
                          (int)news[i]);
            check(tag, lp_nav_chrome_panel_container(news[i], &container) !=
                          LP_OK);
        }
        /* Regression anchor: the old chromes still resolve. */
        check("C370 panel_shape still accepts LIQUID_GLASS",
              lp_nav_chrome_panel_shape(LP_NAV_CHROME_LIQUID_GLASS,
                                        22.0f, 28.0f, &corners) == LP_OK);
    }

    /* ---- Fallbacks intact ------------------------------------ */
    {
        uint32_t v = 0;
        check("C370 unknown palette falls back to ink's token",
              token("nope", "bg", &v) == 0 && v == 0xFF0A1112u);
        check("C370 unknown token key rejected",
              token("winamp_classic", "nope", &v) != 0);
        LpPaletteDef oob{};
        check("C370 by_index 56 rejected",
              lp_theme_palette_by_index(56, &oob) != 0);
    }

    std::printf("c370_theme_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (115 cycle-370 "
                                "token values from Palettes.kt at "
                                "853f4c00, 4 appended layout packs + the "
                                "frutiger_aero merge from LayoutPacks.kt, "
                                "groups 17/13/13/13, daylight-light rule "
                                "over 56, 12 featured combos resolve, "
                                "glass predicate + toggle defaults, "
                                "navchrome-resolver gap pinned, no live "
                                "leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("c370_theme_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
