/*
 * morescreens_harness — non-Qt check of the mirror-cycle-352
 * R4 MoreScreens More-hub rework 4-pack style branches contract
 * (Dec 9, 2026: Kaleaon/Linkpoint-Android remote commit
 * a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1af32c09f2a428309244150adcc2b96224;
 * remote Android main d7557524, v2.0.0.106 "Linkpoint 2.0.4",
 * LIVE). Depends on R1 (cycle 349, remote 92e37cb5), R2
 * (cycle 350, remote 2ae9d3d5) and the cycle-343 presence
 * contract.
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * SHA-1-verified blobs fetched fresh this cycle via the GitHub
 * API (git blob sha recomputed locally, all MATCH):
 *  MoreScreens.kt head 4af3a13174960ac511ec1173c9be0203259113f9
 *    (63,386 B, 1294 lines) vs parent
 *    74613d7bafe38a77a1e54ac8d8372d81c9adc744 (43,455 B,
 *    897 lines); diff +431/-34, every hunk in the
 *    imports, the MoreSection / MoreScreen enums, the More hub
 *    list (head :228-:528) or the settings appearance panel's
 *    CRT args (head :808-:817). The Android parity spec does
 *    NOT exist — this harness pins the diff directly, as
 *    cycles 347/348/349/350/351 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - MoreSection: AVATAR_CREATION "Avatar & Creation",
 *    WORLD_SOCIAL "World & Social", VIEWER_SYSTEM
 *    "Viewer & System"; 3 / 7 / 2 entries, source order.
 *  - MoreScreen: 17 entries in source order with verbatim
 *    label / shortTitle / subtitle, icon, section and
 *    isQuickTile; the four quick tiles are INVENTORY,
 *    OUTFITS, GROUPS, GRID_SEARCH; DEVELOPER_SETTINGS is
 *    section-null and the only entry NOT in the hub list
 *    (parent showInMoreList = false, D-C352-9); test tags
 *    "more_item_<name>", grid tag "more_quick_tiles",
 *    profile tag "more_item_my_profile".
 *  - Hub style tables, one `when (navChrome)` per element:
 *    profile / tile / section corner radii (PIP_BOY 3/2/3,
 *    STARGATE_COMMAND 4/4/4, LIQUID_GLASS 26/20/22,
 *    M3_EXPRESSIVE 24/18/20; every other chrome the
 *    Material theme shape, pinned as is_theme_shape);
 *    surfaces (profile BG / SC / SCH a0.78 / SCH, tile BG /
 *    SCL / SC a0.74 / SC, section BG / SCL / SCL a0.72 /
 *    SCL; else SCH / SC / SCL at alpha 1); card border
 *    (1.25 dp PRIMARY a0.70 / 1.25 dp PRIMARY a0.48 /
 *    1 dp ON_SURFACE a0.20 / 1 dp OUTLINE_VARIANT a0.7;
 *    else present iff layout.borderWidth > 0, width =
 *    borderWidth, OUTLINE_VARIANT a1.0).
 *  - Profile card: avatar box 44 dp / icon 28 dp, corner
 *    4 dp for PIP_BOY / STARGATE_COMMAND else CircleShape,
 *    bg PRIMARY_CONTAINER, icon tint PRIMARY for PIP_BOY
 *    else ON_PRIMARY_CONTAINER; title colour PRIMARY for
 *    PIP_BOY else ON_SURFACE; chevron PRIMARY for PIP_BOY /
 *    STARGATE_COMMAND else ON_SURFACE_VARIANT; resident
 *    title "[ LABEL ]" uppercased (ASCII) for PIP_BOY else
 *    verbatim; subtitle "My profile · Bio, picks,
 *    classifieds & notes".
 *  - Quick tiles: 2-column grid, minHeight 68 dp, icon box
 *    36 dp / icon 20 dp, box corner 12 dp for LIQUID_GLASS
 *    / M3_EXPRESSIVE else shapes.small, bg PRIMARY a0.16
 *    for PIP_BOY else PRIMARY_CONTAINER a0.72, icon tint
 *    PRIMARY for PIP_BOY else ON_PRIMARY_CONTAINER.
 *  - Section rows: minHeight 56 dp, icon 22 dp, chevron
 *    20 dp at alpha 0.7, divider alpha 0.55 from 48 dp;
 *    hub padding 12 dp, hub spacing = max(listSpacing,
 *    10 dp), tile-grid spacing 8 dp, section-item
 *    spacing 6 dp.
 *  - Presence (D-C352-11): dot role ONLINE PRIMARY / AWAY
 *    TERTIARY / BUSY ERROR; display label is the cycle-343
 *    status label, uppercased iff layout.uppercaseHeaders.
 *  - CRT seam (D-C352-4): R4 wires the existing R2 toggle
 *    into the settings appearance panel — no new CRT state;
 *    the R2 lp_appearance_crt_set / is_enabled /
 *    lp_appearance_crt_switch_visible behaviour is
 *    re-pinned here as non-regression, and the stub still
 *    starts UNSET (-1).
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - Invalid chrome: NONE (0) / 99 — the LpStatus helpers
 *    return LP_INVALID_ARGUMENT, the float helper returns
 *    LP_THEME_VALUE_UNPINNED (-1.0f); unknown screens /
 *    sections are LP_INVALID_ARGUMENT / -1.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    grep over MoreScreens_verified.diff for dispatch /
 *    movement / forward / joystick / setMovement returns
 *    exactly one hit, the CONTROLS subtitle string
 *    "Movement pad, camera & shortcuts" (a label, not a
 *    reference); no dispatch symbol is declared or
 *    touched; fwd and turn stay SEPARATE parameters in
 *    lp_movement_dispatch. R4 adds NO style-change call
 *    site (D-C352-5): setLayout / setPalette are
 *    pre-existing context, and the only new host verb is
 *    the CRT toggle — so the NEUTRAL reset needs no call
 *    on this path.
 *  - R4 does NOT need the 10 missing palettes (D-C352-1 /
 *    D-C350-8): all ten keys grep zero hits in the diff,
 *    and no ARGB hex appears in the added lines.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are NO counted session verbs in this section:
 * the hub reads host.session.presenceConfig (cycle 343),
 * host.activeAccountLabel() (cycle 341) and
 * host.crtEffectsEnabled (R2) — all pre-existing
 * contracts; the base session verbs for those reads wait
 * on the export (R5).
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

/* Screen metadata, source order (MoreScreens.kt :96-:186). */
static const char* const kScreenName[LP_MORE_SCREEN_COUNT] = {
    "INVENTORY", "OUTFITS", "GROUPS", "GRID_SEARCH",
    "GESTURES", "ASSET_UPLOAD", "CONTROLS", "AREA_SEARCH",
    "OBJECTS", "PARCEL", "SOUND", "CONTACTS", "BLOCKED",
    "CALENDAR", "SETTINGS", "DIAGNOSTICS", "DEVELOPER_SETTINGS",
};

static const char* const kLabel[LP_MORE_SCREEN_COUNT] = {
    "Inventory",
    "Outfits, wear & shape",
    "Groups",
    "Grid search",
    "Gestures",
    "Upload local assets",
    "Controls & keybindings",
    "Area search",
    "Nearby objects",
    "Land & parcel admin",
    "Sound, voice & media",
    "Contacts",
    "Blocked & muted",
    "Calendar event (.ics)",
    "Settings & appearance",
    "Diagnostics & bug reports",
    "Developer settings",
};

static const char* const kShortTitle[LP_MORE_SCREEN_COUNT] = {
    "Inventory",
    "Outfits",
    "Groups",
    "Grid Search",
    "Gestures",
    "Upload local assets",
    "Controls & keybindings",
    "Area search",
    "Nearby objects",
    "Land & parcel admin",
    "Sound, voice & media",
    "Contacts",
    "Blocked & muted",
    "Calendar event (.ics)",
    "Settings & appearance",
    "Diagnostics & bug reports",
    "Developer settings",
};

static const char* const kSubtitle[LP_MORE_SCREEN_COUNT] = {
    "Folders, wearables & items",
    "Looks, attachments & shape",
    "Notices, roles & tags",
    "Places, people & events",
    "Trigger animations, sounds & text",
    "Import textures, sounds & animations",
    "Movement pad, camera & shortcuts",
    "Find objects across the region",
    "Inspect, touch, sit or edit prims",
    "Parcel info, media & access tools",
    "Audio mix, parcel stream & WebRTC",
    "Saved resident notes & links",
    "Manage muted residents & objects",
    "Create & export in-world invites",
    "Themes, layout packs & graphics",
    "Connection health, logs & reports",
    "",
};

static const LpMoreIcon kIcon[LP_MORE_SCREEN_COUNT] = {
    LP_MORE_ICON_INVENTORY2,
    LP_MORE_ICON_CHECKROOM,
    LP_MORE_ICON_GROUPS,
    LP_MORE_ICON_SEARCH,
    LP_MORE_ICON_RECORD_VOICE_OVER,
    LP_MORE_ICON_CLOUD_UPLOAD,
    LP_MORE_ICON_GAMEPAD,
    LP_MORE_ICON_RADAR,
    LP_MORE_ICON_VIEW_IN_AR,
    LP_MORE_ICON_LANDSCAPE,
    LP_MORE_ICON_VOLUME_UP,
    LP_MORE_ICON_CONTACTS,
    LP_MORE_ICON_BLOCK,
    LP_MORE_ICON_EVENT,
    LP_MORE_ICON_SETTINGS,
    LP_MORE_ICON_BUG_REPORT,
    LP_MORE_ICON_BUILD,
};

static const LpMoreSection kSection[LP_MORE_SCREEN_COUNT] = {
    LP_MORE_SECTION_NONE,
    LP_MORE_SECTION_NONE,
    LP_MORE_SECTION_NONE,
    LP_MORE_SECTION_NONE,
    LP_MORE_SECTION_AVATAR_CREATION,
    LP_MORE_SECTION_AVATAR_CREATION,
    LP_MORE_SECTION_AVATAR_CREATION,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_WORLD_SOCIAL,
    LP_MORE_SECTION_VIEWER_SYSTEM,
    LP_MORE_SECTION_VIEWER_SYSTEM,
    LP_MORE_SECTION_NONE,
};

static const int32_t kQuickTile[LP_MORE_SCREEN_COUNT] = {
    1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

static const int32_t kInList[LP_MORE_SCREEN_COUNT] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
};

static const char* const kTestTag[LP_MORE_SCREEN_COUNT] = {
    "more_item_inventory",
    "more_item_outfits",
    "more_item_groups",
    "more_item_grid_search",
    "more_item_gestures",
    "more_item_asset_upload",
    "more_item_controls",
    "more_item_area_search",
    "more_item_objects",
    "more_item_parcel",
    "more_item_sound",
    "more_item_contacts",
    "more_item_blocked",
    "more_item_calendar",
    "more_item_settings",
    "more_item_diagnostics",
    "more_item_developer_settings",
};

/* Hub tables per chrome index (kChromes order). -1.0f radius
 * = the Material theme shape (else arm). Roles use the
 * LpMoreColorRole values. */
static const float kShapeProfile[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    3.0f, 4.0f, 26.0f, 24.0f, -1.0f, -1.0f,
};
static const float kShapeTile[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    2.0f, 4.0f, 20.0f, 18.0f, -1.0f, -1.0f,
};
static const float kShapeSection[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    3.0f, 4.0f, 22.0f, 20.0f, -1.0f, -1.0f,
};
static const int32_t kShapeIsTheme[12] = {
    1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1,
};

static const LpMoreColorRole kSurfProfileRole[12] = {
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_BACKGROUND,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
    LP_MORE_COLOR_SURFACE_CONTAINER_HIGH,
};
static const float kSurfProfileAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 0.78f, 1.0f, 1.0f, 1.0f,
};
static const LpMoreColorRole kSurfTileRole[12] = {
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_BACKGROUND,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
    LP_MORE_COLOR_SURFACE_CONTAINER,
};
static const float kSurfTileAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 0.74f, 1.0f, 1.0f, 1.0f,
};
static const LpMoreColorRole kSurfSectionRole[12] = {
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_BACKGROUND,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
    LP_MORE_COLOR_SURFACE_CONTAINER_LOW,
};
static const float kSurfSectionAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 0.72f, 1.0f, 1.0f, 1.0f,
};

/* Border: present/width/role/alpha per chrome for the four
 * new packs; the else arm is driven by borderWidth. */
static const float kBorderWidth[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    1.25f, 1.25f, 1.0f, 1.0f, -1.0f, -1.0f,
};
static const LpMoreColorRole kBorderRole[12] = {
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
    LP_MORE_COLOR_OUTLINE_VARIANT,
};
static const float kBorderAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    0.70f, 0.48f, 0.20f, 0.7f, 1.0f, 1.0f,
};

static const int32_t kAvatarIsCircle[12] = {
    1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1,
};
static const float kAvatarCorner[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    4.0f, 4.0f, -1.0f, -1.0f, -1.0f, -1.0f,
};
static const LpMoreColorRole kAvatarIconRole[12] = {
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
    LP_MORE_COLOR_ON_PRIMARY_CONTAINER,
};
static const LpMoreColorRole kAvatarTitleRole[12] = {
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
    LP_MORE_COLOR_ON_SURFACE,
};
static const LpMoreColorRole kAvatarChevronRole[12] = {
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_PRIMARY,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
    LP_MORE_COLOR_ON_SURFACE_VARIANT,
};

static const int32_t kTileBoxIsTheme[12] = {
    1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1,
};
static const float kTileBoxCorner[12] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
    12.0f, 12.0f, -1.0f, -1.0f,
};

int main(void) {
    char buf[128];
    char tiny[4];

    /* ---- Screen order + metadata ----------------------- */
    for (int32_t i = 0; i < LP_MORE_SCREEN_COUNT; i++) {
        LpMoreScreen got = (LpMoreScreen)(-1);
        char name[64];
        std::snprintf(name, sizeof(name), "screen_at %d == %s",
                      (int)i, kScreenName[i]);
        check_status(name, lp_more_screen_at(i, &got),
                     LP_OK);
        checks++;
        const int ok = got == (LpMoreScreen)i;
        std::printf("  [%s] screen_at %d value\n",
                    ok ? "ok" : "FAIL", (int)i);
        if (!ok) failures++;
    }
    check_status("screen_at -1 invalid",
                 lp_more_screen_at(-1, nullptr), LP_INVALID_ARGUMENT);
    {
        LpMoreScreen got = (LpMoreScreen)(-1);
        check_status("screen_at 17 invalid",
                     lp_more_screen_at(17, &got),
                     LP_INVALID_ARGUMENT);
    }
    check_status("screen_at NULL out invalid",
                 lp_more_screen_at(0, nullptr),
                 LP_INVALID_ARGUMENT);

    for (int32_t i = 0; i < LP_MORE_SCREEN_COUNT; i++) {
        const LpMoreScreen s = (LpMoreScreen)i;
        char name[96];
        std::snprintf(name, sizeof(name), "label %s",
                      kScreenName[i]);
        check_status(name, lp_more_screen_label(s, buf, sizeof(buf)),
                     LP_OK);
        check_str(name, buf, kLabel[i]);
        std::snprintf(name, sizeof(name), "short_title %s",
                      kScreenName[i]);
        check_status(name,
                     lp_more_screen_short_title(s, buf, sizeof(buf)),
                     LP_OK);
        check_str(name, buf, kShortTitle[i]);
        std::snprintf(name, sizeof(name), "subtitle %s",
                      kScreenName[i]);
        check_status(name,
                     lp_more_screen_subtitle(s, buf, sizeof(buf)),
                     LP_OK);
        check_str(name, buf, kSubtitle[i]);
        LpMoreIcon icon = (LpMoreIcon)(-1);
        std::snprintf(name, sizeof(name), "icon %s rc",
                      kScreenName[i]);
        check_status(name, lp_more_screen_icon(s, &icon), LP_OK);
        check_int(name, (int32_t)icon, (int32_t)kIcon[i]);
        LpMoreSection sec = (LpMoreSection)(-1);
        std::snprintf(name, sizeof(name), "section %s rc",
                      kScreenName[i]);
        check_status(name, lp_more_screen_section(s, &sec), LP_OK);
        check_int(name, (int32_t)sec, (int32_t)kSection[i]);
        std::snprintf(name, sizeof(name), "is_quick_tile %s",
                      kScreenName[i]);
        check_int(name, lp_more_screen_is_quick_tile(s),
                  kQuickTile[i]);
        std::snprintf(name, sizeof(name), "in_more_list %s",
                      kScreenName[i]);
        check_int(name, lp_more_screen_in_more_list(s),
                  kInList[i]);
        std::snprintf(name, sizeof(name), "test_tag %s",
                      kScreenName[i]);
        check_status(name,
                     lp_more_screen_test_tag(s, buf, sizeof(buf)),
                     LP_OK);
        check_str(name, buf, kTestTag[i]);
    }
    check_status("label unknown screen invalid",
                 lp_more_screen_label((LpMoreScreen)99, buf,
                                      sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("label NULL out invalid",
                 lp_more_screen_label(LP_MORE_SCREEN_INVENTORY,
                                      nullptr, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("label too-small buffer invalid",
                 lp_more_screen_label(LP_MORE_SCREEN_DIAGNOSTICS,
                                      tiny, sizeof(tiny)),
                 LP_INVALID_ARGUMENT);
    check_status("icon unknown screen invalid",
                 lp_more_screen_icon((LpMoreScreen)99, nullptr),
                 LP_INVALID_ARGUMENT);
    check_status("section unknown screen invalid",
                 lp_more_screen_section((LpMoreScreen)99, nullptr),
                 LP_INVALID_ARGUMENT);
    check_int("is_quick_tile unknown == -1",
              lp_more_screen_is_quick_tile((LpMoreScreen)99), -1);
    check_int("in_more_list unknown == -1",
              lp_more_screen_in_more_list((LpMoreScreen)99), -1);
    check_status("test_tag too-small buffer invalid",
                 lp_more_screen_test_tag(
                     LP_MORE_SCREEN_DEVELOPER_SETTINGS,
                     tiny, sizeof(tiny)),
                 LP_INVALID_ARGUMENT);

    /* ---- Sections -------------------------------------- */
    check_status("section title AVATAR_CREATION rc",
                 lp_more_section_title(
                     LP_MORE_SECTION_AVATAR_CREATION, buf,
                     sizeof(buf)),
                 LP_OK);
    check_str("section title AVATAR_CREATION",
              buf, "Avatar & Creation");
    check_status("section title WORLD_SOCIAL rc",
                 lp_more_section_title(
                     LP_MORE_SECTION_WORLD_SOCIAL, buf, sizeof(buf)),
                 LP_OK);
    check_str("section title WORLD_SOCIAL", buf, "World & Social");
    check_status("section title VIEWER_SYSTEM rc",
                 lp_more_section_title(
                     LP_MORE_SECTION_VIEWER_SYSTEM, buf, sizeof(buf)),
                 LP_OK);
    check_str("section title VIEWER_SYSTEM", buf, "Viewer & System");
    check_status("section title NONE invalid",
                 lp_more_section_title(LP_MORE_SECTION_NONE, buf,
                                       sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    {
        int32_t n = -1;
        check_status("section count AVATAR_CREATION rc",
                     lp_more_section_screen_count(
                         LP_MORE_SECTION_AVATAR_CREATION, &n),
                     LP_OK);
        check_int("section count AVATAR_CREATION", n, 3);
        check_status("section count WORLD_SOCIAL rc",
                     lp_more_section_screen_count(
                         LP_MORE_SECTION_WORLD_SOCIAL, &n),
                     LP_OK);
        check_int("section count WORLD_SOCIAL", n, 7);
        check_status("section count VIEWER_SYSTEM rc",
                     lp_more_section_screen_count(
                         LP_MORE_SECTION_VIEWER_SYSTEM, &n),
                     LP_OK);
        check_int("section count VIEWER_SYSTEM", n, 2);
        check_status("section count NONE invalid",
                     lp_more_section_screen_count(
                         LP_MORE_SECTION_NONE, &n),
                     LP_INVALID_ARGUMENT);
    }
    {
        static const LpMoreScreen kAvatar[3] = {
            LP_MORE_SCREEN_GESTURES,
            LP_MORE_SCREEN_ASSET_UPLOAD,
            LP_MORE_SCREEN_CONTROLS,
        };
        static const LpMoreScreen kWorld[7] = {
            LP_MORE_SCREEN_AREA_SEARCH,
            LP_MORE_SCREEN_OBJECTS,
            LP_MORE_SCREEN_PARCEL,
            LP_MORE_SCREEN_SOUND,
            LP_MORE_SCREEN_CONTACTS,
            LP_MORE_SCREEN_BLOCKED,
            LP_MORE_SCREEN_CALENDAR,
        };
        static const LpMoreScreen kViewer[2] = {
            LP_MORE_SCREEN_SETTINGS,
            LP_MORE_SCREEN_DIAGNOSTICS,
        };
        for (int32_t i = 0; i < 3; i++) {
            LpMoreScreen got = (LpMoreScreen)(-1);
            check_status("section_at AVATAR_CREATION rc",
                         lp_more_section_screen_at(
                             LP_MORE_SECTION_AVATAR_CREATION, i,
                             &got),
                         LP_OK);
            check_int("section_at AVATAR_CREATION value",
                      (int32_t)got, (int32_t)kAvatar[i]);
        }
        for (int32_t i = 0; i < 7; i++) {
            LpMoreScreen got = (LpMoreScreen)(-1);
            check_status("section_at WORLD_SOCIAL rc",
                         lp_more_section_screen_at(
                             LP_MORE_SECTION_WORLD_SOCIAL, i, &got),
                         LP_OK);
            check_int("section_at WORLD_SOCIAL value",
                      (int32_t)got, (int32_t)kWorld[i]);
        }
        for (int32_t i = 0; i < 2; i++) {
            LpMoreScreen got = (LpMoreScreen)(-1);
            check_status("section_at VIEWER_SYSTEM rc",
                         lp_more_section_screen_at(
                             LP_MORE_SECTION_VIEWER_SYSTEM, i, &got),
                         LP_OK);
            check_int("section_at VIEWER_SYSTEM value",
                      (int32_t)got, (int32_t)kViewer[i]);
        }
        LpMoreScreen got = (LpMoreScreen)(-1);
        check_status("section_at AVATAR_CREATION 3 invalid",
                     lp_more_section_screen_at(
                         LP_MORE_SECTION_AVATAR_CREATION, 3, &got),
                     LP_INVALID_ARGUMENT);
        check_status("section_at WORLD_SOCIAL 7 invalid",
                     lp_more_section_screen_at(
                         LP_MORE_SECTION_WORLD_SOCIAL, 7, &got),
                     LP_INVALID_ARGUMENT);
        check_status("section_at VIEWER_SYSTEM 2 invalid",
                     lp_more_section_screen_at(
                         LP_MORE_SECTION_VIEWER_SYSTEM, 2, &got),
                     LP_INVALID_ARGUMENT);
        check_status("section_at NONE invalid",
                     lp_more_section_screen_at(
                         LP_MORE_SECTION_NONE, 0, &got),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Hub shape / surface / border ------------------ */
    for (int i = 0; i < 12; i++) {
        const LpLayoutNavChrome c = kChromes[i];
        const char* cn = chrome_name(c);
        char name[96];
        LpMoreHubShape shape{};
        std::snprintf(name, sizeof(name), "hub shape %s rc", cn);
        check_status(name, lp_more_hub_shape(c, &shape), LP_OK);
        std::snprintf(name, sizeof(name),
                      "hub shape %s profile radius", cn);
        check_float(name, shape.profile.radius_dp, kShapeProfile[i]);
        std::snprintf(name, sizeof(name),
                      "hub shape %s profile is_theme", cn);
        check_int(name, shape.profile.is_theme_shape,
                  kShapeIsTheme[i]);
        std::snprintf(name, sizeof(name),
                      "hub shape %s tile radius", cn);
        check_float(name, shape.tile.radius_dp, kShapeTile[i]);
        std::snprintf(name, sizeof(name),
                      "hub shape %s tile is_theme", cn);
        check_int(name, shape.tile.is_theme_shape,
                  kShapeIsTheme[i]);
        std::snprintf(name, sizeof(name),
                      "hub shape %s section radius", cn);
        check_float(name, shape.section.radius_dp,
                    kShapeSection[i]);
        std::snprintf(name, sizeof(name),
                      "hub shape %s section is_theme", cn);
        check_int(name, shape.section.is_theme_shape,
                  kShapeIsTheme[i]);

        LpMoreHubSurface surf{};
        std::snprintf(name, sizeof(name), "hub surface %s rc", cn);
        check_status(name, lp_more_hub_surface(c, &surf), LP_OK);
        std::snprintf(name, sizeof(name),
                      "hub surface %s profile role", cn);
        check_int(name, (int32_t)surf.profile.role,
                  (int32_t)kSurfProfileRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub surface %s profile alpha", cn);
        check_float(name, surf.profile.alpha, kSurfProfileAlpha[i]);
        std::snprintf(name, sizeof(name),
                      "hub surface %s tile role", cn);
        check_int(name, (int32_t)surf.tile.role,
                  (int32_t)kSurfTileRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub surface %s tile alpha", cn);
        check_float(name, surf.tile.alpha, kSurfTileAlpha[i]);
        std::snprintf(name, sizeof(name),
                      "hub surface %s section role", cn);
        check_int(name, (int32_t)surf.section.role,
                  (int32_t)kSurfSectionRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub surface %s section alpha", cn);
        check_float(name, surf.section.alpha,
                    kSurfSectionAlpha[i]);

        LpMoreHubBorder border{};
        std::snprintf(name, sizeof(name), "hub border %s rc", cn);
        check_status(name,
                     lp_more_hub_border(c, 2.5f, &border), LP_OK);
        std::snprintf(name, sizeof(name),
                      "hub border %s present bw=2.5", cn);
        check_int(name, border.present, 1);
        std::snprintf(name, sizeof(name),
                      "hub border %s width bw=2.5", cn);
        check_float(name, border.width_dp,
                    kBorderWidth[i] < 0.0f ? 2.5f : kBorderWidth[i]);
        std::snprintf(name, sizeof(name),
                      "hub border %s role", cn);
        check_int(name, (int32_t)border.role,
                  (int32_t)kBorderRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub border %s alpha", cn);
        check_float(name, border.alpha, kBorderAlpha[i]);
        /* else arm with borderWidth 0: no border. */
        if (kBorderWidth[i] < 0.0f) {
            std::snprintf(name, sizeof(name),
                          "hub border %s present bw=0", cn);
            check_status(name,
                         lp_more_hub_border(c, 0.0f, &border), LP_OK);
            check_int(name, border.present, 0);
            std::snprintf(name, sizeof(name),
                          "hub border %s width bw=0", cn);
            check_float(name, border.width_dp, 0.0f);
        }

        LpMoreHubAvatar avatar{};
        std::snprintf(name, sizeof(name), "hub avatar %s rc", cn);
        check_status(name, lp_more_hub_avatar(c, &avatar), LP_OK);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s box dp", cn);
        check_float(name, avatar.box_dp, 44.0f);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s icon dp", cn);
        check_float(name, avatar.icon_dp, 28.0f);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s box is_circle", cn);
        check_int(name, avatar.box_is_circle, kAvatarIsCircle[i]);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s box corner", cn);
        check_float(name, avatar.box_corner_dp, kAvatarCorner[i]);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s box role", cn);
        check_int(name, (int32_t)avatar.box_role,
                  (int32_t)LP_MORE_COLOR_PRIMARY_CONTAINER);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s icon role", cn);
        check_int(name, (int32_t)avatar.icon_role,
                  (int32_t)kAvatarIconRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s title role", cn);
        check_int(name, (int32_t)avatar.title_role,
                  (int32_t)kAvatarTitleRole[i]);
        std::snprintf(name, sizeof(name),
                      "hub avatar %s chevron role", cn);
        check_int(name, (int32_t)avatar.chevron_role,
                  (int32_t)kAvatarChevronRole[i]);

        LpMoreHubTile tile{};
        std::snprintf(name, sizeof(name), "hub tile %s rc", cn);
        check_status(name, lp_more_hub_tile(c, &tile), LP_OK);
        std::snprintf(name, sizeof(name),
                      "hub tile %s min height", cn);
        check_float(name, tile.min_height_dp, 68.0f);
        std::snprintf(name, sizeof(name),
                      "hub tile %s icon box dp", cn);
        check_float(name, tile.icon_box_dp, 36.0f);
        std::snprintf(name, sizeof(name),
                      "hub tile %s icon dp", cn);
        check_float(name, tile.icon_dp, 20.0f);
        std::snprintf(name, sizeof(name),
                      "hub tile %s icon box is_theme", cn);
        check_int(name, tile.icon_box_is_theme, kTileBoxIsTheme[i]);
        std::snprintf(name, sizeof(name),
                      "hub tile %s icon box corner", cn);
        check_float(name, tile.icon_box_corner_dp,
                    kTileBoxCorner[i]);
        std::snprintf(name, sizeof(name),
                      "hub tile %s bg role", cn);
        check_int(name, (int32_t)tile.bg.role,
                  (int32_t)(i == 6 ? LP_MORE_COLOR_PRIMARY
                                   : LP_MORE_COLOR_PRIMARY_CONTAINER));
        std::snprintf(name, sizeof(name),
                      "hub tile %s bg alpha", cn);
        check_float(name, tile.bg.alpha,
                    i == 6 ? 0.16f : 0.72f);
        std::snprintf(name, sizeof(name),
                      "hub tile %s icon role", cn);
        check_int(name, (int32_t)tile.icon_role,
                  (int32_t)(i == 6 ? LP_MORE_COLOR_PRIMARY
                                   : LP_MORE_COLOR_ON_PRIMARY_CONTAINER));
    }
    {
        LpMoreHubShape shape{};
        check_status("hub shape NONE invalid",
                     lp_more_hub_shape(LP_NAV_CHROME_NONE, &shape),
                     LP_INVALID_ARGUMENT);
        check_status("hub shape 99 invalid",
                     lp_more_hub_shape((LpLayoutNavChrome)99, &shape),
                     LP_INVALID_ARGUMENT);
        LpMoreHubSurface surf{};
        check_status("hub surface NONE invalid",
                     lp_more_hub_surface(LP_NAV_CHROME_NONE, &surf),
                     LP_INVALID_ARGUMENT);
        LpMoreHubBorder border{};
        check_status("hub border NONE invalid",
                     lp_more_hub_border(LP_NAV_CHROME_NONE, 2.5f,
                                        &border),
                     LP_INVALID_ARGUMENT);
        check_status("hub border NaN invalid",
                     lp_more_hub_border(LP_NAV_CHROME_PIP_BOY,
                                        std::nan(""),
                                        &border),
                     LP_INVALID_ARGUMENT);
        LpMoreHubAvatar avatar{};
        check_status("hub avatar NONE invalid",
                     lp_more_hub_avatar(LP_NAV_CHROME_NONE, &avatar),
                     LP_INVALID_ARGUMENT);
        LpMoreHubTile tile{};
        check_status("hub tile NONE invalid",
                     lp_more_hub_tile(LP_NAV_CHROME_NONE, &tile),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Section row + spacing + defines --------------- */
    {
        LpMoreHubSectionRow row{};
        check_status("section row rc",
                     lp_more_hub_section_row(&row), LP_OK);
        check_float("section row min height", row.min_height_dp,
                    56.0f);
        check_float("section row icon dp", row.icon_dp, 22.0f);
        check_float("section row chevron dp", row.chevron_dp,
                    20.0f);
        check_float("section row chevron alpha",
                    row.chevron_alpha, 0.7f);
        check_float("section row divider alpha",
                    row.divider_alpha, 0.55f);
        check_float("section row divider start",
                    row.divider_start_dp, 48.0f);
        check_status("section row NULL invalid",
                     lp_more_hub_section_row(nullptr),
                     LP_INVALID_ARGUMENT);
    }
    check_float("hub spacing 6 -> 10",
                lp_more_hub_spacing(6.0f), 10.0f);
    check_float("hub spacing 10 -> 10",
                lp_more_hub_spacing(10.0f), 10.0f);
    check_float("hub spacing 12 -> 12",
                lp_more_hub_spacing(12.0f), 12.0f);
    check_float("hub spacing 0 -> 10",
                lp_more_hub_spacing(0.0f), 10.0f);
    check_float("hub spacing -3 -> 10",
                lp_more_hub_spacing(-3.0f), 10.0f);
    check_float("hub spacing NaN -> UNPINNED",
                lp_more_hub_spacing(std::nan("")),
                LP_THEME_VALUE_UNPINNED);
    check_float("hub padding dp", LP_MORE_HUB_PADDING_DP, 12.0f);
    check_float("hub min spacing dp", LP_MORE_HUB_MIN_SPACING_DP,
                10.0f);
    check_float("hub tile grid spacing dp",
                LP_MORE_HUB_TILE_GRID_SPACING_DP, 8.0f);
    check_float("hub section item spacing dp",
                LP_MORE_HUB_SECTION_ITEM_SPACING_DP, 6.0f);
    check_str("quick tiles test tag", LP_MORE_QUICK_TILES_TAG,
              "more_quick_tiles");
    check_str("profile test tag", LP_MORE_PROFILE_TAG,
              "more_item_my_profile");

    /* ---- Presence dot + profile title + labels --------- */
    {
        LpMoreColorRole role = (LpMoreColorRole)(-1);
        check_status("presence dot ONLINE rc",
                     lp_more_presence_dot_role(LP_PRESENCE_ONLINE,
                                               &role),
                     LP_OK);
        check_int("presence dot ONLINE", (int32_t)role,
                  (int32_t)LP_MORE_COLOR_PRIMARY);
        check_status("presence dot AWAY rc",
                     lp_more_presence_dot_role(LP_PRESENCE_AWAY,
                                               &role),
                     LP_OK);
        check_int("presence dot AWAY", (int32_t)role,
                  (int32_t)LP_MORE_COLOR_TERTIARY);
        check_status("presence dot BUSY rc",
                     lp_more_presence_dot_role(LP_PRESENCE_BUSY,
                                               &role),
                     LP_OK);
        check_int("presence dot BUSY", (int32_t)role,
                  (int32_t)LP_MORE_COLOR_ERROR);
        check_status("presence dot unknown invalid",
                     lp_more_presence_dot_role(
                         (LpPresenceStatus)99, &role),
                     LP_INVALID_ARGUMENT);
    }
    check_status("profile title PIP_BOY rc",
                 lp_more_profile_title("Test Resident",
                                       LP_NAV_CHROME_PIP_BOY,
                                       buf, sizeof(buf)),
                 LP_OK);
    check_str("profile title PIP_BOY", buf, "[ TEST RESIDENT ]");
    check_status("profile title PIP_BOY digits rc",
                 lp_more_profile_title("a1b",
                                       LP_NAV_CHROME_PIP_BOY,
                                       buf, sizeof(buf)),
                 LP_OK);
    check_str("profile title PIP_BOY digits", buf, "[ A1B ]");
    check_status("profile title M3 rc",
                 lp_more_profile_title("Test Resident",
                                       LP_NAV_CHROME_M3_EXPRESSIVE,
                                       buf, sizeof(buf)),
                 LP_OK);
    check_str("profile title M3 verbatim", buf, "Test Resident");
    check_status("profile title NULL label invalid",
                 lp_more_profile_title(nullptr,
                                       LP_NAV_CHROME_PIP_BOY,
                                       buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("profile title too-small invalid",
                 lp_more_profile_title("Test Resident",
                                       LP_NAV_CHROME_PIP_BOY,
                                       tiny, sizeof(tiny)),
                 LP_INVALID_ARGUMENT);
    check_status("profile title NONE invalid",
                 lp_more_profile_title("Test Resident",
                                       LP_NAV_CHROME_NONE,
                                       buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("profile subtitle rc",
                 lp_more_profile_subtitle(buf, sizeof(buf)), LP_OK);
    check_str("profile subtitle", buf,
              "My profile · Bio, picks, classifieds & notes");
    check_status("profile subtitle too-small invalid",
                 lp_more_profile_subtitle(tiny, sizeof(tiny)),
                 LP_INVALID_ARGUMENT);
    {
        /* Base labels (cycle 343) behind the display form. */
        check_status("presence base label ONLINE rc",
                     lp_presence_status_label(LP_PRESENCE_ONLINE,
                                              buf, sizeof(buf)),
                     LP_OK);
        check_str("presence base label ONLINE", buf, "Online");
        check_status("presence base label AWAY rc",
                     lp_presence_status_label(LP_PRESENCE_AWAY,
                                              buf, sizeof(buf)),
                     LP_OK);
        check_str("presence base label AWAY", buf, "Away");
        check_status("presence base label BUSY rc",
                     lp_presence_status_label(LP_PRESENCE_BUSY,
                                              buf, sizeof(buf)),
                     LP_OK);
        check_str("presence base label BUSY", buf,
                  "Busy (Do Not Disturb)");
    }
    check_status("presence display ONLINE lower rc",
                 lp_more_presence_display_label(
                     LP_PRESENCE_ONLINE, 0, buf, sizeof(buf)),
                 LP_OK);
    check_str("presence display ONLINE lower", buf, "Online");
    check_status("presence display ONLINE upper rc",
                 lp_more_presence_display_label(
                     LP_PRESENCE_ONLINE, 1, buf, sizeof(buf)),
                 LP_OK);
    check_str("presence display ONLINE upper", buf, "ONLINE");
    check_status("presence display AWAY upper rc",
                 lp_more_presence_display_label(
                     LP_PRESENCE_AWAY, 1, buf, sizeof(buf)),
                 LP_OK);
    check_str("presence display AWAY upper", buf, "AWAY");
    check_status("presence display BUSY lower rc",
                 lp_more_presence_display_label(
                     LP_PRESENCE_BUSY, 0, buf, sizeof(buf)),
                 LP_OK);
    check_str("presence display BUSY lower", buf,
              "Busy (Do Not Disturb)");
    check_status("presence display BUSY upper rc",
                 lp_more_presence_display_label(
                     LP_PRESENCE_BUSY, 1, buf, sizeof(buf)),
                 LP_OK);
    check_str("presence display BUSY upper", buf,
              "BUSY (DO NOT DISTURB)");
    check_status("presence display unknown invalid",
                 lp_more_presence_display_label(
                     (LpPresenceStatus)99, 0, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("presence display too-small invalid",
                 lp_more_presence_display_label(
                     LP_PRESENCE_BUSY, 0, tiny, sizeof(tiny)),
                 LP_INVALID_ARGUMENT);

    /* ---- CRT non-regression (R2 state, D-C352-4) ------- */
    {
        LpAppearanceCrtState state{};
        state.enabled = -1; /* UNSET, as the stub starts it */
        check_int("CRT UNSET is_enabled == 0",
                  lp_appearance_crt_is_enabled(&state), 0);
        check_status("CRT set 1 rc",
                     lp_appearance_crt_set(&state, 1), LP_OK);
        check_int("CRT set 1 is_enabled == 1",
                  lp_appearance_crt_is_enabled(&state), 1);
        check_status("CRT set 0 rc",
                     lp_appearance_crt_set(&state, 0), LP_OK);
        check_int("CRT set 0 is_enabled == 0",
                  lp_appearance_crt_is_enabled(&state), 0);
        check_status("CRT set 2 invalid",
                     lp_appearance_crt_set(&state, 2),
                     LP_INVALID_ARGUMENT);
        check_status("CRT set NULL invalid",
                     lp_appearance_crt_set(nullptr, 1),
                     LP_INVALID_ARGUMENT);
        check_int("CRT is_enabled NULL == 0",
                  lp_appearance_crt_is_enabled(nullptr), 0);
        check_int("CRT switch visible PIP_BOY+handler",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_PIP_BOY, 1),
                  1);
        check_int("CRT switch hidden PIP_BOY no handler",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_PIP_BOY, 0),
                  0);
        check_int("CRT switch hidden M3+handler",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_M3_EXPRESSIVE, 1),
                  0);
        check_int("CRT switch hidden BOTTOM_DOCK+handler",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_BOTTOM_DOCK, 1),
                  0);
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

    std::printf("morescreens_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
