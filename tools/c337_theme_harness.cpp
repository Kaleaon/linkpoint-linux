/*
 * c337_theme_harness — non-Qt check of the cycle-337 theme
 * extension (mirror cycle 337, Dec 8, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c
 * "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1a; remote Android main now
 * d7557524, a docs-only README commit for release
 * v2.0.0.106 "Linkpoint 2.0.4", LIVE). THEME DATA ONLY —
 * the rest of a60b1d1c (movement preferences,
 * VirtualTouchJoystick, AO/presence, ChatLogStore,
 * SavedAccountProfiles, shopping tools, QuickPrefsDrawer,
 * login changes, WorldScreen rework, core ViewerSession
 * changes) is NOT mirrored here; queued follow-ups for
 * cycles 338+.
 *
 * This harness pins the 10 new palettes (indices 41..50,
 * trunk order) with all 230 token values verbatim from
 * Palettes.kt at a60b1d1c (mechanically transcribed,
 * never hand-typed), the 4 new layout packs with their
 * full geometry verbatim from LayoutPacks.kt at a60b1d1c,
 * the group counts 16/12/12/11 at c337 (17/13/13/13
 * at cycle 370), daylight ⟺ light over
 * all 51, the catalogue shape (51 palettes, 13 packs,
 * 663 combinations at c337 — maintained forward by later
 * cycles: 56 / 17 / 952 at cycle 370), the 6
 * FEATURED_COMBOS resolving
 * against the catalogue, and the WCAG AA pri bars on the
 * 10 new raw pri values.
 *
 * Families follow the trunk's full 51-key FAMILIES table
 * in LayoutPacks.kt at a60b1d1c (TERMINAL 16 / CONSOLE
 * 12 / METAL 12 / DAYLIGHT 11 at c337; 17 / 13 / 13 / 13
 * at cycle 370): pipboy_green /
 * pipboy_blue / pipboy_white / synthwave / cyber_ice ->
 * TERMINAL_NEON; pipboy_amber / lcars_picard /
 * stargate_destiny -> CONSOLE_AMBER; liquid_sky /
 * pipboy_manual -> DAYLIGHT (both light, so the
 * daylight ⟺ light rule holds over all 51 at c337
 * (over all 56 at cycle 370);
 * METAL_JEWEL gains nothing, stays 12.
 *
 * Packs: only pipboy has a design entry
 * (layout-variations.json: TABS / SHARP / COMFORTABLE,
 * "Share Tech Mono"); stargate / liquid_glass /
 * m3_expressive have NO design entry yet, so their
 * nav-model / corner / density / font-name fields are
 * TRUNK-MAPPED from the pack's own geometry and its
 * closest sibling pack (D-L-THEME-11) — stargate: TABS /
 * ROUNDED / COMPACT, "Sans Serif"; liquid_glass: TABS /
 * ROUNDED / STANDARD, "SF Pro" (modern_glass's sibling);
 * m3_expressive: TABS / ROUNDED / STANDARD, "Roboto"
 * (material3's sibling). Geometry is pinned (from the
 * trunk), only the design classification is mapped.
 *
 * The stub table is the contract half: the real .so must
 * reproduce these numbers; the vectors are its
 * conformance suite. Same standing as the other
 * harnesses: a LINK CHECK ONLY. No Qt 6 build, no live
 * leg claimed.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them): D243
 * values are still absent from the new Palettes.kt (D243
 * NOT landed — no D243 marker in either fetched file);
 * the cycle-234 "remaining palette queue" guess was
 * WRONG — only pipboy_amber matches the actual landing
 * keys ("pipboy" is a layout-pack key, not a palette);
 * the old 41 palettes are UNCHANGED by a60b1d1c (zero
 * removed lines in the Palettes.kt diff); Android counts
 * 12 packs x 51 palettes = 612 combinations, Linux
 * counts 13 x 51 = 663 at c337 (17 x 56 = 952 at cycle
 * 370) — the trunk's orbital / compact
 * packs stay out of this contract (cycle-80 note, no
 * design counterpart); lcars_picard bg is pure black
 * (0xFF000000) like lcars_tng; liquid_sky is the weakest
 * new pri bar at 5.04:1 (still AA text).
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

struct ExpectedC337 {
    const char* key;
    const char* name;
    int light;
    LpPaletteFamily family;
    uint32_t tokens[LP_THEME_TOKEN_COUNT];
};

/* The 10 cycle-337 palettes, trunk order (indices 41..50).
 * Token values mechanically transcribed from Palettes.kt
 * at a60b1d1c. */
static const ExpectedC337 kC337[10] = {
    { "pipboy_green", "Pip-Boy 3000 Green", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF040D06u, 0xFF08180Cu, 0xFF112B18u, 0xFFC8FFD9u, 0xFF8CD9A5u, 0xFF20FF6Bu, 0xFF040D06u, 0xFF125429u, 0xFFD8FFE4u, 0xFF38E89Au, 0xFF040D06u, 0xFF80FF5Cu, 0xFF38E89Au, 0xFF040D06u, 0xFF56F0B5u, 0xFF29663Cu, 0xFF20FF6Bu, 0xFFFF6B6Bu, 0xFFFFD166u, 0xFF0D2E18u, 0xFF071A0Du, 0xFF0A2112u, 0xFF040D06u } },
    { "pipboy_amber", "Pip-Boy Mojave Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF100A03u, 0xFF1B1206u, 0xFF2E1F0Bu, 0xFFFFECD1u, 0xFFD9B684u, 0xFFFFB642u, 0xFF100A03u, 0xFF70480Eu, 0xFFFFF2DBu, 0xFFFF9642u, 0xFF100A03u, 0xFFFFE07Du, 0xFFFFB642u, 0xFF100A03u, 0xFFFFD07Au, 0xFF6B4E23u, 0xFFFFD066u, 0xFFFF7070u, 0xFFFFB642u, 0xFF36230Bu, 0xFF1F1406u, 0xFF241708u, 0xFF100A03u } },
    { "pipboy_blue", "Pip-Boy Vault Blue", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF040C14u, 0xFF081726u, 0xFF112A40u, 0xFFD8F5FFu, 0xFF95C9E0u, 0xFF4CE0FFu, 0xFF040C14u, 0xFF10526Bu, 0xFFE3F8FFu, 0xFF6DA8FFu, 0xFF040C14u, 0xFF5CFFE0u, 0xFF4CE0FFu, 0xFF040C14u, 0xFF5CFFE0u, 0xFF275878u, 0xFF5CFFE0u, 0xFFFF7085u, 0xFFFFD166u, 0xFF0F324Du, 0xFF071A2Bu, 0xFF0A2033u, 0xFF040C14u } },
    { "pipboy_white", "Pip-Boy Monochrome", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF060807u, 0xFF0F1412u, 0xFF1D2622u, 0xFFF2FAF5u, 0xFFB4C7BEu, 0xFFE6F2EBu, 0xFF060807u, 0xFF3D4F47u, 0xFFF2FAF5u, 0xFF9AD9C2u, 0xFF060807u, 0xFFC2D6CCu, 0xFF9AD9C2u, 0xFF060807u, 0xFF9AD9C2u, 0xFF495E55u, 0xFF8BE8B5u, 0xFFFF7585u, 0xFFFFD97Du, 0xFF1E2925u, 0xFF111714u, 0xFF151C19u, 0xFF060807u } },
    { "synthwave", "Synthwave Arcade", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF0B0618u, 0xFF150D2Bu, 0xFF251847u, 0xFFF7EBFFu, 0xFFC8B2E6u, 0xFFFF4FD8u, 0xFF0B0618u, 0xFF751D62u, 0xFFFFEBFAu, 0xFF38F2FFu, 0xFF0B0618u, 0xFFFFB84Du, 0xFF38F2FFu, 0xFF0B0618u, 0xFF38F2FFu, 0xFF4B387Au, 0xFF4DF2C2u, 0xFFFF6B7Au, 0xFFFFD166u, 0xFF36175Eu, 0xFF190C33u, 0xFF1D1038u, 0xFF0B0618u } },
    { "cyber_ice", "Cyber Ice", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF050D12u, 0xFF0B1A24u, 0xFF152E3Du, 0xFFE8FAFFu, 0xFFA3CFE0u, 0xFF5CEEFFu, 0xFF050D12u, 0xFF125466u, 0xFFE8FAFFu, 0xFF66FFCCu, 0xFF050D12u, 0xFF8AB8FFu, 0xFF66FFCCu, 0xFF050D12u, 0xFF8AB8FFu, 0xFF2C556Bu, 0xFF66FFCCu, 0xFFFF7088u, 0xFFFFD478u, 0xFF133A4Fu, 0xFF091E2Bu, 0xFF0C2230u, 0xFF050D12u } },
    { "lcars_picard", "LCARS — Picard", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF000000u, 0xFF0D0A14u, 0xFF221933u, 0xFFFFECE0u, 0xFFD8B8C8u, 0xFFFF9C59u, 0xFF000000u, 0xFF8C481Bu, 0xFFFFF2E8u, 0xFF8EA4FFu, 0xFF000000u, 0xFFE86A8Au, 0xFF8EA4FFu, 0xFF000000u, 0xFF8EA4FFu, 0xFF594270u, 0xFFFFB86Cu, 0xFFFF6675u, 0xFFFFC966u, 0xFF2B1C42u, 0xFF140D21u, 0xFF171024u, 0xFF000000u } },
    { "stargate_destiny", "Stargate Destiny", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF0A0E14u, 0xFF131A24u, 0xFF222E3Du, 0xFFEDF3FAu, 0xFFB3C2D4u, 0xFFE0B46Cu, 0xFF0A0E14u, 0xFF6B4F24u, 0xFFFFF5E6u, 0xFF74D4F0u, 0xFF0A0E14u, 0xFFD99A6Cu, 0xFF74D4F0u, 0xFF0A0E14u, 0xFF74D4F0u, 0xFF42556Bu, 0xFF7BD9A8u, 0xFFFF7575u, 0xFFF2BE63u, 0xFF1F2D40u, 0xFF101824u, 0xFF141D29u, 0xFF0A0E14u } },
    { "pipboy_manual", "Pip-Boy Field Manual", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFF5F2E6u, 0xFFFCFBF5u, 0xFFE6E2CEu, 0xFF1B2B20u, 0xFF44594Bu, 0xFF166B3Bu, 0xFFFFFFFFu, 0xFFC5E8D2u, 0xFF102B1Bu, 0xFF1F688Au, 0xFFFFFFFFu, 0xFF8A5A12u, 0xFF1F688Au, 0xFFFFFFFFu, 0xFF1F688Au, 0xFFB8B39Cu, 0xFF166B3Bu, 0xFFB81D24u, 0xFF8A5600u, 0xFFD9D5C0u, 0xFFEDEAD9u, 0xFFE2DEC9u, 0xFFD1CCB4u } },
    { "liquid_sky", "Liquid Sky Daylight", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFF2F7FCu, 0xFFFFFFFFu, 0xFFE2ECF7u, 0xFF10243Bu, 0xFF3E5570u, 0xFF0E66D4u, 0xFFFFFFFFu, 0xFFD4E7FFu, 0xFF0B2547u, 0xFF147A74u, 0xFFFFFFFFu, 0xFF8F4A9Eu, 0xFF0E66D4u, 0xFFFFFFFFu, 0xFF147A74u, 0xFFB4C6D9u, 0xFF147A58u, 0xFFC41E3Au, 0xFF8C5300u, 0xFFC7DEF5u, 0xFFE8F2FCu, 0xFFDEEBF7u, 0xFFC7DBEDu } },
};

/* The 4 cycle-337 layout packs, trunk order (indices 9..12).
 * Geometry verbatim from LayoutPacks.kt at a60b1d1c. */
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

static const ExpectedPack kC337Packs[4] = {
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
};

/* The 6 FEATURED_COMBOS from LayoutPacks.kt at a60b1d1c
 * (Appearance Studio curated pairings). No C symbol
 * carries them; this harness pins that every referenced
 * layout + palette key resolves in the catalogue. */
struct FeaturedCombo {
    const char* id;
    const char* label;
    const char* layout_key;
    const char* palette_key;
};

static const FeaturedCombo kFeatured[6] = {
    { "pipboy_3000", "Pip-Boy 3000", "pipboy", "pipboy_green" },
    { "mojave_amber", "Mojave Amber", "pipboy", "pipboy_amber" },
    { "stargate_atlantis", "Stargate Atlantis", "stargate", "stargate_atlantis" },
    { "liquid_glass_light", "Liquid Glass", "liquid_glass", "liquid_glass" },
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
    std::snprintf(tag, sizeof(tag), "C337 pri/bg %s >= 4.5", pal);
    checks++;
    std::printf("  [%s] %s (ratio %.4f, want %.2f)\n",
                ok ? "ok" : "FAIL", tag, ratio, want);
    if (!ok) failures++;
}

int main() {
    /* ---- Catalogue shape ------------------------------------- */
    {
        int count = -1;
        check("C337 palette count is 56 (41 + 10 + 5 cycle 370)",
              lp_theme_palette_count(&count) == 0 && count == 56);
        check("C337 layout count is 17 (9 + 4 + 4 appended; frutiger_aero merged)",
              lp_theme_layout_count(&count) == 0 && count == 17);
        check("C337 combinations are 952 (17 x 56)",
              LP_THEME_COMBINATION_COUNT == 952 &&
                  LP_THEME_COMBINATION_COUNT ==
                      LP_THEME_LAYOUT_PACK_COUNT * LP_THEME_PALETTE_COUNT);
    }

    /* ---- Identity + all 230 token values --------------------- */
    for (int i = 0; i < 10; i++) {
        const ExpectedC337& e = kC337[i];
        LpPaletteDef by_key{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C337 by_key %s ok", e.key);
        check(tag, lp_theme_palette_by_key(e.key, &by_key) == 0);
        std::snprintf(tag, sizeof(tag), "C337 %s name", e.key);
        check(tag, std::strcmp(by_key.name, e.name) == 0);
        std::snprintf(tag, sizeof(tag), "C337 %s light flag", e.key);
        check(tag, by_key.light == e.light);
        std::snprintf(tag, sizeof(tag), "C337 %s family (FAMILIES table)", e.key);
        check(tag, by_key.family == e.family);
        LpPaletteFamily fam = LP_PALETTE_FAMILY_ALL;
        std::snprintf(tag, sizeof(tag), "C337 %s lp_theme_palette_family", e.key);
        check(tag, lp_theme_palette_family(e.key, &fam) == 0 && fam == e.family);
        LpPaletteDef by_index{};
        std::snprintf(tag, sizeof(tag), "C337 by_index %d is %s", 41 + i, e.key);
        check(tag, lp_theme_palette_by_index(41 + i, &by_index) == 0 &&
                     std::strcmp(by_index.key, e.key) == 0);
        std::snprintf(tag, sizeof(tag), "C337 %s note present", e.key);
        check(tag, by_key.note[0] != '\0');
        for (int ti = 0; ti < LP_THEME_TOKEN_COUNT; ti++) {
            uint32_t got = 0;
            std::snprintf(tag, sizeof(tag), "C337 %s.%s", e.key, kTokens[ti]);
            if (token(e.key, kTokens[ti], &got) != 0) got = 0xDEADBEEFu;
            check_argb(tag, got, e.tokens[ti]);
        }
    }

    /* ---- The 4 new layout packs ------------------------------ */
    for (int i = 0; i < 4; i++) {
        const ExpectedPack& e = kC337Packs[i];
        LpLayoutPack got{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C337 layout by_index %d is %s", 9 + i, e.key);
        check(tag, lp_theme_layout_by_index(9 + i, &got) == 0 &&
                     std::strcmp(got.key, e.key) == 0);
        std::snprintf(tag, sizeof(tag), "C337 layout %s name", e.key);
        check(tag, std::strcmp(got.name, e.name) == 0);
        std::snprintf(tag, sizeof(tag), "C337 layout %s nav model", e.key);
        check(tag, got.nav_model == e.nav);
        std::snprintf(tag, sizeof(tag), "C337 layout %s corner profile", e.key);
        check(tag, got.corner_profile == e.corner);
        std::snprintf(tag, sizeof(tag), "C337 layout %s density", e.key);
        check(tag, got.density == e.density);
        std::snprintf(tag, sizeof(tag), "C337 layout %s nav chrome", e.key);
        check(tag, got.nav_chrome == e.chrome);
        std::snprintf(tag, sizeof(tag), "C337 layout %s font classes", e.key);
        check(tag, got.display_font_class == e.dfont_class &&
                      got.body_font_class == e.bfont_class);
        std::snprintf(tag, sizeof(tag), "C337 layout %s font names", e.key);
        check(tag, std::strcmp(got.display_font, e.dfont) == 0 &&
                      std::strcmp(got.body_font, e.bfont) == 0);
        std::snprintf(tag, sizeof(tag), "C337 layout %s corners", e.key);
        check(tag, got.corner_small_dp == e.cs &&
                      got.corner_medium_dp == e.cm &&
                      got.corner_large_dp == e.cl);
        std::snprintf(tag, sizeof(tag), "C337 layout %s border", e.key);
        check(tag, got.border_width_dp == e.border);
        std::snprintf(tag, sizeof(tag), "C337 layout %s void/upper flags", e.key);
        check(tag, got.use_void_background == e.void_bg &&
                      got.uppercase_headers == e.upper);
        std::snprintf(tag, sizeof(tag), "C337 layout %s spacing/tracking", e.key);
        check(tag, got.spacing_unit_dp == e.spacing &&
                      got.header_letter_spacing == e.tracking);
        std::snprintf(tag, sizeof(tag), "C337 layout %s headline weight", e.key);
        check(tag, got.headline_weight == e.headline);
        std::snprintf(tag, sizeof(tag), "C337 layout %s geometry_pinned", e.key);
        check(tag, got.geometry_pinned == e.pinned);
        LpLayoutPack by_key{};
        std::snprintf(tag, sizeof(tag), "C337 layout %s by_key round-trip", e.key);
        check(tag, lp_theme_layout_by_key(e.key, &by_key) == 0 &&
                      std::strcmp(by_key.key, e.key) == 0);
    }
    /* The old 9 packs are untouched: index 8 is still press. */
    {
        LpLayoutPack p{};
        check("C337 index 8 is still press (old packs untouched)",
              lp_theme_layout_by_index(8, &p) == 0 &&
                  std::strcmp(p.key, "press") == 0);
        check("C337 by_index 17 rejected",
              lp_theme_layout_by_index(17, &p) != 0);
    }

    /* ---- FEATURED_COMBOS resolve ----------------------------- */
    for (int i = 0; i < 6; i++) {
        const FeaturedCombo& c = kFeatured[i];
        LpLayoutPack layout{};
        LpPaletteDef pal{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "C337 featured %s layout %s resolves",
                      c.id, c.layout_key);
        check(tag, lp_theme_layout_by_key(c.layout_key, &layout) == 0 &&
                      std::strcmp(layout.key, c.layout_key) == 0);
        std::snprintf(tag, sizeof(tag), "C337 featured %s palette %s resolves",
                      c.id, c.palette_key);
        check(tag, lp_theme_palette_by_key(c.palette_key, &pal) == 0 &&
                      std::strcmp(pal.key, c.palette_key) == 0);
    }

    /* ---- WCAG AA bars on the 10 new raw pri values ---------- */
    check_pri_bar("pipboy_green", 14.62);
    check_pri_bar("pipboy_amber", 11.27);
    check_pri_bar("pipboy_blue", 12.56);
    check_pri_bar("pipboy_white", 17.47);
    check_pri_bar("synthwave", 6.99);
    check_pri_bar("cyber_ice", 14.10);
    check_pri_bar("lcars_picard", 10.15);
    check_pri_bar("stargate_destiny", 10.05);
    check_pri_bar("pipboy_manual", 5.85);
    check_pri_bar("liquid_sky", 5.04);

    /* ---- Group counts: 17 / 13 / 13 / 13 (cycle 370) ---------- */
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
        check("C337 group TERMINAL_NEON is 17", term == 17);
        check("C337 group CONSOLE_AMBER is 13", cons == 13);
        check("C337 group METAL_JEWEL is 13", metal == 13);
        check("C337 group DAYLIGHT is 13", day == 13);
        check("C337 groups sum to 56",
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
        check("C337 daylight ⟺ light over all 56 palettes", bad == 0);
    }

    /* ---- Old 41 palettes unchanged --------------------------- */
    {
        LpPaletteDef p{};
        check("C337 old palette 0 is still ink",
              lp_theme_palette_by_index(0, &p) == 0 &&
                  std::strcmp(p.key, "ink") == 0);
        check("C337 old palette 40 is still liquid_glass_dark",
              lp_theme_palette_by_index(40, &p) == 0 &&
                  std::strcmp(p.key, "liquid_glass_dark") == 0);
        uint32_t v = 0;
        check("C337 cobalt tokens unchanged (D220 spot)",
              token("cobalt", "pri", &v) == 0 && v == 0xFF38BDF8u);
        check("C337 lcars_picard bg is pure black (like lcars_tng)",
              token("lcars_picard", "bg", &v) == 0 && v == 0xFF000000u);
    }

    /* ---- Fallbacks intact ------------------------------------ */
    {
        uint32_t v = 0;
        check("C337 unknown palette falls back to ink's token",
              token("nope", "bg", &v) == 0 && v == 0xFF0A1112u);
        check("C337 unknown token key rejected",
              token("pipboy_green", "nope", &v) != 0);
        LpPaletteDef oob{};
        check("C337 by_index 56 rejected",
              lp_theme_palette_by_index(56, &oob) != 0);
    }

    std::printf("c337_theme_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (230 cycle-337 "
                                "token values from Palettes.kt at "
                                "a60b1d1c, 4 new layout packs from "
                                "LayoutPacks.kt, groups 17/13/13/13, "
                                "daylight-light rule over 56, 6 featured "
                                "combos resolve (12 in the catalogue at "
                                "cycle 370), no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("c337_theme_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
