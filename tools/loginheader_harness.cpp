/*
 * loginheader_harness — non-Qt check of the mirror-cycle-358
 * LoginScreen NavChrome login headers + form containers +
 * CRT overlay mount contract (Dec 9, 2026: Kaleaon/
 * Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1af32c09f2a428309244150adcc2b96224; remote Android
 * main d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 * Depends on R1 (cycle 349), R2 (cycle 350), R3 (cycle
 * 351), R4 (cycle 352) and R5 (cycle 353): the NavChrome
 * enum (cycle 337, completed cycle 348), the chrome ->
 * shell dispatch + CRT reconciliation (cycle 353,
 * D-C353-4) and the movement dispatch (cycle 346,
 * LpMovementInput / lp_movement_dispatch) are consumed
 * here, not re-landed.
 *
 * Pinned from the a60b1d1c blobs re-fetched FRESH via
 * gh_fetch.py this cycle (git blob sha recomputed
 * locally, both MATCH): LoginScreen.kt head
 * 1c75ea8fae77a5dd0171a593657753d2eeff7c86 (56,521 B,
 * 1,219 lines) vs parent blob
 * 68699d1aee00c4f686b38b6fef40ae5dcfc69e51 (46,412 B,
 * 1,014 lines). The file diff is +205 / -0, of which
 * this cycle lands +150 (headers +87, containers +60,
 * CRT mount +3); the saved-accounts chip row (+50) is
 * cycle 341's and is NOT re-landed (D-C358-4). The
 * Android parity spec does NOT exist — this harness
 * pins the source directly, as cycles 347-357 did.
 *
 * What this harness pins (do NOT "fix" these — they are
 * the landed behaviour):
 *  - Headers (LoginScreen.kt :275-:417): the `when
 *    (layout.navChrome)` four new arms — PIP_BOY :330
 *    ("[ LINKPOINT OS // SIGN IN ]" primary + "CRT:ON"
 *    / "CRT:OFF" secondary badge + 1.5 dp divider
 *    primary alpha 0.72, Column spacedBy 6 dp,
 *    "login_header_pipboy"); STARGATE_COMMAND :356
 *    (7-chevron Row, centre 6 dp / others 4 dp,
 *    primary at idx 0/3/6, secondary alpha 0.55,
 *    "SGC DIALING CONSOLE // GRID LINK" primary,
 *    "login_header_stargate"); LIQUID_GLASS :388
 *    (999 dp pill, primaryContainer alpha 0.52, 1 dp
 *    border onSurface alpha 0.18, "Liquid Glass ·
 *    Grid Access" onPrimaryContainer, pad 12/4,
 *    "login_header_liquid_glass"); M3_EXPRESSIVE :403
 *    (999 dp pill, primaryContainer full, "EXPRESSIVE
 *    VIEWER" onPrimaryContainer, pad 12/4,
 *    "login_header_m3_expressive"). The else arm
 *    (:417) is `else -> Unit` — the 8 legacy chromes
 *    keep their existing header (D-C358-1).
 *  - Containers (LoginScreen.kt :819-:916): the `when
 *    (layout.navChrome)` wrapping formContent — PIP_BOY
 *    :843 (3 dp radius, background / onBackground,
 *    1.5 dp border primary alpha 0.78, pad 20 dp);
 *    STARGATE_COMMAND :858 (4 dp, surfaceContainerLow
 *    / onSurface, 1.5 dp border primary alpha 0.60,
 *    pad 20 dp); LIQUID_GLASS :873 (28 dp, surface
 *    alpha 0.86 / onSurface, 1 dp border onSurface
 *    alpha 0.22, pad 22 dp); M3_EXPRESSIVE :888
 *    (24 dp, surfaceContainerLow / onSurface, 1 dp
 *    border outlineVariant alpha 0.75, pad 22 dp).
 *    Inner Column spacing is 12 dp on all four packs.
 *    The else arm (:903) is the pre-existing legacy
 *    Surface — its geometry is unpinned (D-C358-1).
 *  - CRT mount (LoginScreen.kt :1085-:1087): `if
 *    (layout.navChrome == NavChrome.PIP_BOY)
 *    CrtScanlineOverlay(enabled = crtEnabled)` —
 *    Pip-Boy ONLY, crtEnabled from :96, default TRUE
 *    at every layer (D-C353-4 / D-C358-3). UNSET (-1)
 *    reads as OFF in the pure helpers.
 *  - D-C358-10: the Stargate HEADER chevron strip
 *    (7 boxes, 6 dp centre / 4 dp others) is NOT the
 *    R5 shell chevron strip (height 10 dp) — different
 *    geometry, different surface.
 *  - V-910.1 non-regression: the LCARS chat-bar input
 *    shape is 20/10/20/10 and the feed shape is
 *    16/8/8/8 (cycle 348) — this piece has no
 *    input/feed shape of its own and must not disturb
 *    those values.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this
 *    contract: grep over LoginScreen-head.kt for
 *    setMovement / lp_movement / joystick returns zero
 *    hits; no dispatch symbol is declared or touched;
 *    LpMovementInput keeps fwd and turn as SEPARATE
 *    int32 fields (pinned below by struct assignment,
 *    no stub call); this piece adds NO style-change
 *    call site, so the D-C350-6 NEUTRAL-reset rule is
 *    restated, not re-landed: no reset is owed.
 *  - OUT OF SCOPE (D-C358-7): login button, MFA flow,
 *    checkboxes, footer, error handling, start-location
 *    control — no symbol for any of them.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are ZERO counted session verbs in this section —
 * the header / container / CRT mount are pure geometry
 * read from the chrome + the crt state the shell
 * already holds.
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
    const int ok = d > -1e-4f && d < 1e-4f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_int(const char* name, int got, int want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", got);
        std::printf("      want: %d\n", want);
        failures++;
    }
}

static void check_string(const char* name, const char* got,
                         const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got ? got : "(null)");
        std::printf("      want: %s\n", want ? want : "(null)");
        failures++;
    }
}

int main() {
    /* ---- Pack kind table (LoginScreen.kt :330/:356/:388/:403,
     * :843/:858/:873/:888; D-C358-1) ---- */
    {
        struct Case { LpLayoutNavChrome chrome; LpLoginPackKind kind; };
        static const Case kCases[] = {
            {LP_NAV_CHROME_NONE, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_BOTTOM_DOCK, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_BOTTOM_TERMINAL, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_LCARS_SPLIT_FRAME, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_TOP_PIVOT, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_LEFT_RAIL, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_BOTTOM_EDITORIAL, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_PIP_BOY, LP_LOGIN_PACK_PIP_BOY},
            {LP_NAV_CHROME_STARGATE_COMMAND,
             LP_LOGIN_PACK_STARGATE_COMMAND},
            {LP_NAV_CHROME_LIQUID_GLASS, LP_LOGIN_PACK_LIQUID_GLASS},
            {LP_NAV_CHROME_M3_EXPRESSIVE, LP_LOGIN_PACK_M3_EXPRESSIVE},
            {LP_NAV_CHROME_ORBITAL_HUD, LP_LOGIN_PACK_NONE},
            {LP_NAV_CHROME_COMPACT_DOCK, LP_LOGIN_PACK_NONE},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[64];
            std::snprintf(name, sizeof(name), "pack kind chrome %d",
                          (int)kCases[i].chrome);
            check_int(name,
                      (int)lp_login_pack_kind_for_chrome(
                          kCases[i].chrome),
                      (int)kCases[i].kind);
        }
        check_int("pack kind unknown 99 -> NONE",
                  (int)lp_login_pack_kind_for_chrome(
                      (LpLayoutNavChrome)99),
                  (int)LP_LOGIN_PACK_NONE);
        check_int("pack kind -1 -> NONE",
                  (int)lp_login_pack_kind_for_chrome(
                      (LpLayoutNavChrome)-1),
                  (int)LP_LOGIN_PACK_NONE);
    }

    /* ---- Header: PIP_BOY, crt on (LoginScreen.kt :330-:355) ---- */
    {
        LpLoginHeader h{};
        check_status("header pipboy crt=1 rc",
                     lp_login_header_for_pack(LP_NAV_CHROME_PIP_BOY, 1,
                                              &h),
                     LP_OK);
        check_int("header pipboy kind", (int)h.kind,
                  (int)LP_LOGIN_PACK_PIP_BOY);
        check_string("header pipboy title", h.title,
                     LP_LOGIN_HEADER_TITLE_PIP_BOY);
        check_int("header pipboy title role", (int)h.title_role,
                  (int)LP_LOGIN_COLOR_PRIMARY);
        check_string("header pipboy badge CRT:ON", h.badge,
                     LP_LOGIN_HEADER_CRT_BADGE_ON);
        check_int("header pipboy badge role", (int)h.badge_role,
                  (int)LP_LOGIN_COLOR_SECONDARY);
        check_float("header pipboy divider thickness",
                    h.divider_thickness_dp,
                    LP_LOGIN_HEADER_DIVIDER_THICKNESS_DP);
        check_float("header pipboy divider alpha", h.divider_alpha,
                    LP_LOGIN_HEADER_DIVIDER_ALPHA);
        check_int("header pipboy divider role", (int)h.divider_role,
                  (int)LP_LOGIN_COLOR_PRIMARY);
        check_float("header pipboy spacing", h.header_spacing_dp,
                    LP_LOGIN_HEADER_SPACING_DP);
        check_string("header pipboy testTag", h.test_tag,
                     LP_LOGIN_HEADER_TAG_PIP_BOY);
        check_int("header pipboy chevron count", (int)h.chevron_count,
                  0);
    }

    /* ---- Header: PIP_BOY badge off / UNSET (D-C358-3) ---- */
    {
        LpLoginHeader h{};
        check_status("header pipboy crt=0 rc",
                     lp_login_header_for_pack(LP_NAV_CHROME_PIP_BOY, 0,
                                              &h),
                     LP_OK);
        check_string("header pipboy badge CRT:OFF crt=0", h.badge,
                     LP_LOGIN_HEADER_CRT_BADGE_OFF);
        check_status("header pipboy crt=-1 rc",
                     lp_login_header_for_pack(LP_NAV_CHROME_PIP_BOY,
                                              -1, &h),
                     LP_OK);
        check_string("header pipboy badge CRT:OFF crt=-1 UNSET",
                     h.badge, LP_LOGIN_HEADER_CRT_BADGE_OFF);
    }

    /* ---- Header: STARGATE_COMMAND (LoginScreen.kt :356-:387) ---- */
    {
        LpLoginHeader h{};
        check_status("header stargate rc",
                     lp_login_header_for_pack(
                         LP_NAV_CHROME_STARGATE_COMMAND, 1, &h),
                     LP_OK);
        check_int("header stargate kind", (int)h.kind,
                  (int)LP_LOGIN_PACK_STARGATE_COMMAND);
        check_string("header stargate title", h.title,
                     LP_LOGIN_HEADER_TITLE_STARGATE);
        check_int("header stargate title role", (int)h.title_role,
                  (int)LP_LOGIN_COLOR_PRIMARY);
        check_int("header stargate chevron count",
                  (int)h.chevron_count,
                  LP_LOGIN_HEADER_CHEVRON_COUNT);
        check_float("header stargate chevron centre height",
                    h.chevron_center_height_dp,
                    LP_LOGIN_HEADER_CHEVRON_CENTER_HEIGHT_DP);
        check_float("header stargate chevron height",
                    h.chevron_height_dp,
                    LP_LOGIN_HEADER_CHEVRON_HEIGHT_DP);
        check_int("header stargate chevron primary mask",
                  (int)h.chevron_primary_mask,
                  LP_LOGIN_HEADER_CHEVRON_PRIMARY_MASK);
        check_float("header stargate chevron secondary alpha",
                    h.chevron_secondary_alpha,
                    LP_LOGIN_HEADER_CHEVRON_SECONDARY_ALPHA);
        check_float("header stargate spacing", h.header_spacing_dp,
                    LP_LOGIN_HEADER_SPACING_DP);
        check_string("header stargate testTag", h.test_tag,
                     LP_LOGIN_HEADER_TAG_STARGATE);
    }

    /* ---- Header: LIQUID_GLASS (LoginScreen.kt :388-:402) ---- */
    {
        LpLoginHeader h{};
        check_status("header liquid glass rc",
                     lp_login_header_for_pack(
                         LP_NAV_CHROME_LIQUID_GLASS, 1, &h),
                     LP_OK);
        check_int("header liquid glass kind", (int)h.kind,
                  (int)LP_LOGIN_PACK_LIQUID_GLASS);
        check_string("header liquid glass title", h.title,
                     LP_LOGIN_HEADER_TITLE_LIQUID_GLASS);
        check_int("header liquid glass title role",
                  (int)h.title_role,
                  (int)LP_LOGIN_COLOR_ON_PRIMARY_CONTAINER);
        check_float("header liquid glass pill radius",
                    h.pill_radius_dp,
                    LP_LOGIN_HEADER_PILL_RADIUS_DP);
        check_float("header liquid glass pill fill alpha",
                    h.pill_fill_alpha,
                    LP_LOGIN_HEADER_PILL_FILL_ALPHA_LIQUID_GLASS);
        check_int("header liquid glass pill fill role",
                  (int)h.pill_fill_role,
                  (int)LP_LOGIN_COLOR_PRIMARY_CONTAINER);
        check_float("header liquid glass pill border thickness",
                    h.pill_border_thickness_dp,
                    LP_LOGIN_HEADER_PILL_BORDER_THICKNESS_DP);
        check_float("header liquid glass pill border alpha",
                    h.pill_border_alpha,
                    LP_LOGIN_HEADER_PILL_BORDER_ALPHA_LIQUID_GLASS);
        check_int("header liquid glass pill border role",
                  (int)h.pill_border_role,
                  (int)LP_LOGIN_COLOR_ON_SURFACE);
        check_float("header liquid glass text pad h",
                    h.text_pad_h_dp, LP_LOGIN_HEADER_TEXT_PAD_H_DP);
        check_float("header liquid glass text pad v",
                    h.text_pad_v_dp, LP_LOGIN_HEADER_TEXT_PAD_V_DP);
        check_string("header liquid glass testTag", h.test_tag,
                     LP_LOGIN_HEADER_TAG_LIQUID_GLASS);
    }

    /* ---- Header: M3_EXPRESSIVE (LoginScreen.kt :403-:416) ---- */
    {
        LpLoginHeader h{};
        check_status("header m3 rc",
                     lp_login_header_for_pack(
                         LP_NAV_CHROME_M3_EXPRESSIVE, 1, &h),
                     LP_OK);
        check_int("header m3 kind", (int)h.kind,
                  (int)LP_LOGIN_PACK_M3_EXPRESSIVE);
        check_string("header m3 title", h.title,
                     LP_LOGIN_HEADER_TITLE_M3_EXPRESSIVE);
        check_int("header m3 title role", (int)h.title_role,
                  (int)LP_LOGIN_COLOR_ON_PRIMARY_CONTAINER);
        check_float("header m3 pill radius", h.pill_radius_dp,
                    LP_LOGIN_HEADER_PILL_RADIUS_DP);
        check_float("header m3 pill fill alpha", h.pill_fill_alpha,
                    LP_LOGIN_HEADER_PILL_FILL_ALPHA_M3);
        check_int("header m3 pill fill role", (int)h.pill_fill_role,
                  (int)LP_LOGIN_COLOR_PRIMARY_CONTAINER);
        check_float("header m3 pill border thickness",
                    h.pill_border_thickness_dp, 0.0f);
        check_float("header m3 pill border alpha",
                    h.pill_border_alpha, 0.0f);
        check_float("header m3 text pad h", h.text_pad_h_dp,
                    LP_LOGIN_HEADER_TEXT_PAD_H_DP);
        check_float("header m3 text pad v", h.text_pad_v_dp,
                    LP_LOGIN_HEADER_TEXT_PAD_V_DP);
        check_string("header m3 testTag", h.test_tag,
                     LP_LOGIN_HEADER_TAG_M3_EXPRESSIVE);
    }

    /* ---- Header: legacy chromes keep existing header (:417,
     * D-C358-1) ---- */
    {
        static const LpLayoutNavChrome kLegacy[] = {
            LP_NAV_CHROME_LCARS_SPLIT_FRAME,
            LP_NAV_CHROME_BOTTOM_DOCK,
            LP_NAV_CHROME_NONE,
        };
        for (size_t i = 0; i < sizeof(kLegacy) / sizeof(kLegacy[0]);
             ++i) {
            LpLoginHeader h{};
            char name[64];
            std::snprintf(name, sizeof(name),
                          "header legacy chrome %d rc",
                          (int)kLegacy[i]);
            check_status(name,
                         lp_login_header_for_pack(kLegacy[i], 1, &h),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "header legacy chrome %d kind NONE",
                          (int)kLegacy[i]);
            check_int(name, (int)h.kind, (int)LP_LOGIN_PACK_NONE);
            std::snprintf(name, sizeof(name),
                          "header legacy chrome %d title empty",
                          (int)kLegacy[i]);
            check_string(name, h.title, "");
            std::snprintf(name, sizeof(name),
                          "header legacy chrome %d testTag empty",
                          (int)kLegacy[i]);
            check_string(name, h.test_tag, "");
        }
    }

    /* ---- Header errors ---- */
    {
        LpLoginHeader h{};
        check_status("header NULL out rc",
                     lp_login_header_for_pack(LP_NAV_CHROME_PIP_BOY, 1,
                                              nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("header unknown 99 rc",
                     lp_login_header_for_pack((LpLayoutNavChrome)99,
                                              1, &h),
                     LP_INVALID_ARGUMENT);
        check_status("header chrome -5 rc",
                     lp_login_header_for_pack((LpLayoutNavChrome)-5,
                                              1, &h),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Container: PIP_BOY (LoginScreen.kt :843-:857) ---- */
    {
        LpLoginContainer c{};
        check_status("container pipboy rc",
                     lp_login_container_for_pack(
                         LP_NAV_CHROME_PIP_BOY, &c),
                     LP_OK);
        check_int("container pipboy kind", (int)c.kind,
                  (int)LP_LOGIN_PACK_PIP_BOY);
        check_float("container pipboy radius", c.corner_radius_dp,
                    3.0f);
        check_float("container pipboy border thickness",
                    c.border_thickness_dp, 1.5f);
        check_float("container pipboy border alpha",
                    c.border_alpha, 0.78f);
        check_int("container pipboy border role",
                  (int)c.border_role, (int)LP_LOGIN_COLOR_PRIMARY);
        check_int("container pipboy surface role",
                  (int)c.surface_role,
                  (int)LP_LOGIN_COLOR_BACKGROUND);
        check_float("container pipboy surface alpha",
                    c.surface_alpha, 1.0f);
        check_int("container pipboy content role",
                  (int)c.content_role,
                  (int)LP_LOGIN_COLOR_ON_BACKGROUND);
        check_float("container pipboy padding", c.padding_dp, 20.0f);
        check_float("container pipboy inner spacing",
                    c.inner_spacing_dp,
                    LP_LOGIN_CONTAINER_INNER_SPACING_DP);
    }

    /* ---- Container: STARGATE_COMMAND (:858-:872) ---- */
    {
        LpLoginContainer c{};
        check_status("container stargate rc",
                     lp_login_container_for_pack(
                         LP_NAV_CHROME_STARGATE_COMMAND, &c),
                     LP_OK);
        check_int("container stargate kind", (int)c.kind,
                  (int)LP_LOGIN_PACK_STARGATE_COMMAND);
        check_float("container stargate radius",
                    c.corner_radius_dp, 4.0f);
        check_float("container stargate border thickness",
                    c.border_thickness_dp, 1.5f);
        check_float("container stargate border alpha",
                    c.border_alpha, 0.60f);
        check_int("container stargate border role",
                  (int)c.border_role, (int)LP_LOGIN_COLOR_PRIMARY);
        check_int("container stargate surface role",
                  (int)c.surface_role,
                  (int)LP_LOGIN_COLOR_SURFACE_CONTAINER_LOW);
        check_float("container stargate surface alpha",
                    c.surface_alpha, 1.0f);
        check_int("container stargate content role",
                  (int)c.content_role,
                  (int)LP_LOGIN_COLOR_ON_SURFACE);
        check_float("container stargate padding", c.padding_dp,
                    20.0f);
        check_float("container stargate inner spacing",
                    c.inner_spacing_dp,
                    LP_LOGIN_CONTAINER_INNER_SPACING_DP);
    }

    /* ---- Container: LIQUID_GLASS (:873-:887) ---- */
    {
        LpLoginContainer c{};
        check_status("container liquid glass rc",
                     lp_login_container_for_pack(
                         LP_NAV_CHROME_LIQUID_GLASS, &c),
                     LP_OK);
        check_int("container liquid glass kind", (int)c.kind,
                  (int)LP_LOGIN_PACK_LIQUID_GLASS);
        check_float("container liquid glass radius",
                    c.corner_radius_dp, 28.0f);
        check_float("container liquid glass border thickness",
                    c.border_thickness_dp, 1.0f);
        check_float("container liquid glass border alpha",
                    c.border_alpha, 0.22f);
        check_int("container liquid glass border role",
                  (int)c.border_role,
                  (int)LP_LOGIN_COLOR_ON_SURFACE);
        check_int("container liquid glass surface role",
                  (int)c.surface_role,
                  (int)LP_LOGIN_COLOR_SURFACE);
        check_float("container liquid glass surface alpha",
                    c.surface_alpha, 0.86f);
        check_int("container liquid glass content role",
                  (int)c.content_role,
                  (int)LP_LOGIN_COLOR_ON_SURFACE);
        check_float("container liquid glass padding", c.padding_dp,
                    22.0f);
        check_float("container liquid glass inner spacing",
                    c.inner_spacing_dp,
                    LP_LOGIN_CONTAINER_INNER_SPACING_DP);
    }

    /* ---- Container: M3_EXPRESSIVE (:888-:902) ---- */
    {
        LpLoginContainer c{};
        check_status("container m3 rc",
                     lp_login_container_for_pack(
                         LP_NAV_CHROME_M3_EXPRESSIVE, &c),
                     LP_OK);
        check_int("container m3 kind", (int)c.kind,
                  (int)LP_LOGIN_PACK_M3_EXPRESSIVE);
        check_float("container m3 radius", c.corner_radius_dp,
                    24.0f);
        check_float("container m3 border thickness",
                    c.border_thickness_dp, 1.0f);
        check_float("container m3 border alpha", c.border_alpha,
                    0.75f);
        check_int("container m3 border role", (int)c.border_role,
                  (int)LP_LOGIN_COLOR_OUTLINE_VARIANT);
        check_int("container m3 surface role", (int)c.surface_role,
                  (int)LP_LOGIN_COLOR_SURFACE_CONTAINER_LOW);
        check_float("container m3 surface alpha", c.surface_alpha,
                    1.0f);
        check_int("container m3 content role", (int)c.content_role,
                  (int)LP_LOGIN_COLOR_ON_SURFACE);
        check_float("container m3 padding", c.padding_dp, 22.0f);
        check_float("container m3 inner spacing",
                    c.inner_spacing_dp,
                    LP_LOGIN_CONTAINER_INNER_SPACING_DP);
    }

    /* ---- Container: legacy chromes (:903 else arm, D-C358-1) ---- */
    {
        static const LpLayoutNavChrome kLegacy[] = {
            LP_NAV_CHROME_LCARS_SPLIT_FRAME,
            LP_NAV_CHROME_NONE,
        };
        for (size_t i = 0; i < sizeof(kLegacy) / sizeof(kLegacy[0]);
             ++i) {
            LpLoginContainer c{};
            char name[64];
            std::snprintf(name, sizeof(name),
                          "container legacy chrome %d rc",
                          (int)kLegacy[i]);
            check_status(name,
                         lp_login_container_for_pack(kLegacy[i], &c),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "container legacy chrome %d kind NONE",
                          (int)kLegacy[i]);
            check_int(name, (int)c.kind, (int)LP_LOGIN_PACK_NONE);
            std::snprintf(name, sizeof(name),
                          "container legacy chrome %d radius 0",
                          (int)kLegacy[i]);
            check_float(name, c.corner_radius_dp, 0.0f);
            std::snprintf(name, sizeof(name),
                          "container legacy chrome %d padding 0",
                          (int)kLegacy[i]);
            check_float(name, c.padding_dp, 0.0f);
            std::snprintf(name, sizeof(name),
                          "container legacy chrome %d spacing 0",
                          (int)kLegacy[i]);
            check_float(name, c.inner_spacing_dp, 0.0f);
        }
    }

    /* ---- Container errors ---- */
    {
        LpLoginContainer c{};
        check_status("container NULL out rc",
                     lp_login_container_for_pack(
                         LP_NAV_CHROME_PIP_BOY, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("container unknown 99 rc",
                     lp_login_container_for_pack(
                         (LpLayoutNavChrome)99, &c),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- CRT mount (LoginScreen.kt :1085-:1087, D-C358-3) ---- */
    {
        check_int("crt mount pipboy crt=1",
                  lp_login_crt_overlay_enabled(
                      LP_NAV_CHROME_PIP_BOY, 1),
                  1);
        check_int("crt mount pipboy crt=0",
                  lp_login_crt_overlay_enabled(
                      LP_NAV_CHROME_PIP_BOY, 0),
                  0);
        check_int("crt mount pipboy crt=-1 UNSET",
                  lp_login_crt_overlay_enabled(
                      LP_NAV_CHROME_PIP_BOY, -1),
                  0);
        static const LpLayoutNavChrome kOther[] = {
            LP_NAV_CHROME_NONE, LP_NAV_CHROME_BOTTOM_DOCK,
            LP_NAV_CHROME_BOTTOM_TERMINAL,
            LP_NAV_CHROME_LCARS_SPLIT_FRAME,
            LP_NAV_CHROME_TOP_PIVOT, LP_NAV_CHROME_LEFT_RAIL,
            LP_NAV_CHROME_BOTTOM_EDITORIAL,
            LP_NAV_CHROME_STARGATE_COMMAND,
            LP_NAV_CHROME_LIQUID_GLASS,
            LP_NAV_CHROME_M3_EXPRESSIVE,
            LP_NAV_CHROME_ORBITAL_HUD, LP_NAV_CHROME_COMPACT_DOCK,
        };
        for (size_t i = 0; i < sizeof(kOther) / sizeof(kOther[0]);
             ++i) {
            char name[64];
            std::snprintf(name, sizeof(name),
                          "crt mount chrome %d crt=1 -> 0",
                          (int)kOther[i]);
            check_int(name,
                      lp_login_crt_overlay_enabled(kOther[i], 1),
                      0);
        }
        check_int("crt mount unknown 99 crt=1 -> 0",
                  lp_login_crt_overlay_enabled(
                      (LpLayoutNavChrome)99, 1),
                  0);
        /* Cross-check: the login mount predicate agrees
         * with the R5 shell predicate
         * (lp_designpackshells_crt_overlay_active) for
         * every chrome x crt state in {-1, 0, 1}. */
        static const LpLayoutNavChrome kAll[] = {
            LP_NAV_CHROME_NONE, LP_NAV_CHROME_BOTTOM_DOCK,
            LP_NAV_CHROME_BOTTOM_TERMINAL,
            LP_NAV_CHROME_LCARS_SPLIT_FRAME,
            LP_NAV_CHROME_TOP_PIVOT, LP_NAV_CHROME_LEFT_RAIL,
            LP_NAV_CHROME_BOTTOM_EDITORIAL, LP_NAV_CHROME_PIP_BOY,
            LP_NAV_CHROME_STARGATE_COMMAND,
            LP_NAV_CHROME_LIQUID_GLASS,
            LP_NAV_CHROME_M3_EXPRESSIVE, LP_NAV_CHROME_ORBITAL_HUD,
            LP_NAV_CHROME_COMPACT_DOCK,
        };
        static const int32_t kCrt[] = {-1, 0, 1};
        for (size_t i = 0; i < sizeof(kAll) / sizeof(kAll[0]); ++i) {
            for (size_t j = 0; j < sizeof(kCrt) / sizeof(kCrt[0]);
                 ++j) {
                char name[80];
                std::snprintf(name, sizeof(name),
                              "crt agree chrome %d crt %d",
                              (int)kAll[i], (int)kCrt[j]);
                check_int(name,
                          lp_login_crt_overlay_enabled(kAll[i],
                                                       kCrt[j]),
                          lp_designpackshells_crt_overlay_active(
                              kAll[i], kCrt[j]));
            }
        }
        /* Host default stays 1 (D-C353-4 / D-C358-3). */
        check_int("crt host default 1",
                  lp_designpackshells_crt_host_default(), 1);
        check_int("crt effective -1 -> 0",
                  lp_designpackshells_crt_effective(-1), 0);
        check_int("crt effective 1 -> 1",
                  lp_designpackshells_crt_effective(1), 1);
    }

    /* ---- Forward/back untouched (D-C358-5) ---- */
    {
        /* LpMovementInput keeps fwd and turn as SEPARATE
         * int32 fields: setting fwd must not touch turn.
         * Struct assignment only — no stub call, no
         * dispatch. */
        LpMovementInput input{};
        input.fwd = 1;
        input.turn = 0;
        check_int("movement input fwd separate", (int)input.fwd, 1);
        check_int("movement input turn separate", (int)input.turn,
                  0);
        input.fwd = -1;
        input.turn = 1;
        check_int("movement input fwd -1 separate",
                  (int)input.fwd, -1);
        check_int("movement input turn 1 separate",
                  (int)input.turn, 1);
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

    std::printf("loginheader_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
