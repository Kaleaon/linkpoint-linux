/*
 * designpackshells_harness — non-Qt check of the mirror-cycle-353
 * R5 DesignPackShells + Root 4-shell dispatch + CRT riders contract
 * (Dec 9, 2026: Kaleaon/Linkpoint-Android remote commit
 * a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1af32c09f2a428309244150adcc2b96224;
 * remote Android main d7557524, v2.0.0.106 "Linkpoint 2.0.4",
 * LIVE). Depends on R1 (cycle 349, remote 92e37cb5), R2
 * (cycle 350, remote 2ae9d3d5), R3 (cycle 351, remote 061d619)
 * and R4 (cycle 352, remote 33e1a0b6).
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * SHA-1-verified blobs (git blob sha recomputed locally, all
 * MATCH): DesignPackShells.kt head
 * 81229d7db40b39538e3f6b672070401302a99d48 (991 lines, NEW
 * file) and Root.kt head
 * 18fa1635f1171abffbc2b5e452f6180025ac969a (2401 lines) vs
 * parent 11a3bd14b40b4e5e97cb753623b5e0200623df77 (2102
 * lines); diff +340/-41, saved as goal
 * hidden_files/scratch-c353-linux/Root.diff. The Android
 * parity spec does NOT exist — this harness pins the diff
 * directly, as cycles 347/348/349/350/351/352 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Dispatch: `when (layout.navChrome)` in Root.kt (head
 *    :308-:510) has 12 arms; the 4 new R5 arms (PIP_BOY ->
 *    PipBoyConsoleShell, STARGATE_COMMAND ->
 *    StargateCommandShell, LIQUID_GLASS -> LiquidGlassShell,
 *    M3_EXPRESSIVE -> M3ExpressiveShell) take the identical
 *    12-argument call shape as the 8 pre-existing arms.
 *    Wide breakpoint: maxWidth >= 680 dp (Root.kt head :303).
 *  - Shells 9-12 (DesignPackShells.kt): Pip-Boy rail 118 dp
 *    / 48 dp tabs / 2 dp corners / "[ PIP-OS ]" header /
 *    notched top tabs (56 dp min width, 48 dp min height) /
 *    telemetry bar TAB/BAL/STAT; Stargate 7-chevron strip
 *    (10 dp high, 6 dp gaps, 4 dp tip), 96 dp rail, 52 dp
 *    tabs, 4 dp corners, "CHEVRON N" subtitle, dock tabs
 *    52 dp with 9 sp labels; Liquid Glass 84 dp rail,
 *    28 dp corners, surfaceContainerHigh alpha 0.84/0.86/
 *    0.88, rail tabs 52 dp / 20 dp pill / 20 dp icons,
 *    dock tabs 48 dp / 22 dp pill / 19 dp icons / 10 sp
 *    labels, labels NOT uppercased; M3 Expressive has no
 *    fixed rail width / tab min-height in source
 *    (NavigationRail defaults — unpinned, -1.0f).
 *  - CRT overlay (CrtScanlineOverlay :44): step 3 dp,
 *    stroke 1 dp; light line 0.045 / glow 0.03 /
 *    vignette 0.06; dark line 0.14 / glow 0.045 /
 *    vignette 0.22; gradient stops 0.0/0.68/1.0, centre
 *    (0.5w, 0.45h), radius max(w,h)*0.78. PIP_BOY only.
 *  - CRT reconciliation (D-C353-4): host default-true
 *    (Prefs `crt_effects_enabled` default true, ViewerHost
 *    seeds its flow from prefs, theme + composition-local
 *    defaults true); the stub reads UNSET (-1) as OFF
 *    until the host verb runs; the host verb
 *    (ViewerHost.setCrtEffectsEnabled) is the ONE counted
 *    session verb here and fails honestly as LP_NOT_LINKED
 *    against the stub.
 *  - Account Hub (Root.kt diff): three anchors (balance
 *    pill / appearance / account hub); teleport
 *    Back/Forward RELOCATE from the top bar into the hub
 *    sheet with testTags, enablement and callbacks
 *    unchanged; hub sheet "account_hub_sheet"; presence
 *    chips "account_hub_presence_<status>"; presence dot
 *    ONLINE PRIMARY / AWAY TERTIARY / BUSY ERROR
 *    (cycle-343 rule, reused via lp_more_presence_dot_role).
 *  - Surface slots (D-C353-10): a shell has only the
 *    slots its source declares; telemetry bar + top tabs
 *    + CRT overlay are Pip-Boy-only; the chevron strip
 *    has NO testTag in source, so it has geometry but
 *    no slot; Pip-Boy has NO dock slot.
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    grep over both R5 files for dispatch / movement /
 *    forward / joystick / setMovement returns zero
 *    movement-dispatch hits; the only forward/back hits
 *    are teleport-history Back/Forward, which relocate
 *    with behaviour unchanged; no dispatch symbol is
 *    declared or touched; fwd and turn stay SEPARATE
 *    parameters in lp_movement_dispatch. R5 adds NO
 *    style-change call site (D-C353-5): setLayout /
 *    setPalette are pre-existing context.
 *  - R5 does NOT need the 10 missing palettes (D-C353-1 /
 *    D-C350-8): all ten keys grep zero hits in both R5
 *    files, and no ARGB hex appears in the added lines.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There is ONE counted session verb in this section:
 * lp_designpackshells_crt_set_host (ViewerHost.
 * setCrtEffectsEnabled) — LP_NOT_LINKED in the stub.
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
    /* ---- Dispatch: chrome -> shell (Root.kt head :308-:510) ---- */
    {
        struct Case { LpLayoutNavChrome chrome; LpDesignPackShell shell; };
        static const Case kCases[] = {
            {LP_NAV_CHROME_LCARS_SPLIT_FRAME,
             LP_DESIGNPACKSHELL_LCARS_SPLIT_FRAME},
            {LP_NAV_CHROME_TOP_PIVOT, LP_DESIGNPACKSHELL_METRO_PIVOT},
            {LP_NAV_CHROME_LEFT_RAIL, LP_DESIGNPACKSHELL_RULE_AND_RAIL},
            {LP_NAV_CHROME_BOTTOM_TERMINAL,
             LP_DESIGNPACKSHELL_TERMINAL_WIREFRAME},
            {LP_NAV_CHROME_BOTTOM_EDITORIAL,
             LP_DESIGNPACKSHELL_PRESS_EDITORIAL},
            {LP_NAV_CHROME_BOTTOM_DOCK,
             LP_DESIGNPACKSHELL_POLISHED_GLASS},
            {LP_NAV_CHROME_ORBITAL_HUD, LP_DESIGNPACKSHELL_ORBITAL_HUD},
            {LP_NAV_CHROME_COMPACT_DOCK,
             LP_DESIGNPACKSHELL_COMPACT_DOCK},
            {LP_NAV_CHROME_PIP_BOY, LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE},
            {LP_NAV_CHROME_STARGATE_COMMAND,
             LP_DESIGNPACKSHELL_STARGATE_COMMAND},
            {LP_NAV_CHROME_LIQUID_GLASS,
             LP_DESIGNPACKSHELL_LIQUID_GLASS},
            {LP_NAV_CHROME_M3_EXPRESSIVE,
             LP_DESIGNPACKSHELL_M3_EXPRESSIVE},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name),
                          "dispatch chrome %d -> shell %d",
                          (int)kCases[i].chrome, (int)kCases[i].shell);
            check_int(name,
                      (int)lp_designpackshells_shell_for_chrome(
                          kCases[i].chrome),
                      (int)kCases[i].shell);
        }
        check_int("dispatch NONE chrome -> NONE shell",
                  (int)lp_designpackshells_shell_for_chrome(
                      LP_NAV_CHROME_NONE),
                  (int)LP_DESIGNPACKSHELL_NONE);
        check_int("dispatch unknown chrome 99 -> NONE shell",
                  (int)lp_designpackshells_shell_for_chrome(
                      (LpLayoutNavChrome)99),
                  (int)LP_DESIGNPACKSHELL_NONE);
    }

    /* ---- Shell names ---- */
    {
        struct Case { LpDesignPackShell shell; const char* name; };
        static const Case kCases[] = {
            {LP_DESIGNPACKSHELL_LCARS_SPLIT_FRAME,
             "LcarsSplitFrameShell"},
            {LP_DESIGNPACKSHELL_METRO_PIVOT, "MetroPivotShell"},
            {LP_DESIGNPACKSHELL_RULE_AND_RAIL, "RuleAndRailShell"},
            {LP_DESIGNPACKSHELL_TERMINAL_WIREFRAME,
             "TerminalWireframeShell"},
            {LP_DESIGNPACKSHELL_PRESS_EDITORIAL, "PressEditorialShell"},
            {LP_DESIGNPACKSHELL_POLISHED_GLASS, "PolishedGlassShell"},
            {LP_DESIGNPACKSHELL_ORBITAL_HUD, "OrbitalHudShell"},
            {LP_DESIGNPACKSHELL_COMPACT_DOCK, "CompactDockShell"},
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE, "PipBoyConsoleShell"},
            {LP_DESIGNPACKSHELL_STARGATE_COMMAND,
             "StargateCommandShell"},
            {LP_DESIGNPACKSHELL_LIQUID_GLASS, "LiquidGlassShell"},
            {LP_DESIGNPACKSHELL_M3_EXPRESSIVE, "M3ExpressiveShell"},
        };
        char buf[64];
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name), "shell name %s rc",
                          kCases[i].name);
            check_status(name,
                         lp_designpackshells_shell_name(
                             kCases[i].shell, buf, sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name), "shell name %s",
                          kCases[i].name);
            check_string(name, buf, kCases[i].name);
        }
        check_status("shell name NONE rc",
                     lp_designpackshells_shell_name(
                         LP_DESIGNPACKSHELL_NONE, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("shell name too-small buffer rc",
                     lp_designpackshells_shell_name(
                         LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE, buf, 4),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Surface slots (D-C353-10) ---- */
    {
        char buf[64];
        struct Case {
            LpDesignPackShell shell;
            LpDesignPackShellSlot slot;
            const char* tag;
        };
        static const Case kCases[] = {
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
             LP_DESIGNPACKSHELL_SLOT_ROOT, "shell_pipboy_root"},
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
             LP_DESIGNPACKSHELL_SLOT_RAIL, "shell_pipboy_rail"},
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
             LP_DESIGNPACKSHELL_SLOT_TOP_TABS,
             "shell_pipboy_top_tabs"},
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
             LP_DESIGNPACKSHELL_SLOT_TELEMETRY_BAR,
             "shell_pipboy_telemetry_bar"},
            {LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
             LP_DESIGNPACKSHELL_SLOT_CRT_OVERLAY,
             "pipboy_crt_scanline_overlay"},
            {LP_DESIGNPACKSHELL_STARGATE_COMMAND,
             LP_DESIGNPACKSHELL_SLOT_ROOT, "shell_stargate_root"},
            {LP_DESIGNPACKSHELL_STARGATE_COMMAND,
             LP_DESIGNPACKSHELL_SLOT_RAIL, "shell_stargate_rail"},
            {LP_DESIGNPACKSHELL_STARGATE_COMMAND,
             LP_DESIGNPACKSHELL_SLOT_DOCK, "shell_stargate_dock"},
            {LP_DESIGNPACKSHELL_LIQUID_GLASS,
             LP_DESIGNPACKSHELL_SLOT_ROOT, "shell_liquid_glass_root"},
            {LP_DESIGNPACKSHELL_LIQUID_GLASS,
             LP_DESIGNPACKSHELL_SLOT_RAIL, "shell_liquid_glass_rail"},
            {LP_DESIGNPACKSHELL_LIQUID_GLASS,
             LP_DESIGNPACKSHELL_SLOT_DOCK, "shell_liquid_glass_dock"},
            {LP_DESIGNPACKSHELL_M3_EXPRESSIVE,
             LP_DESIGNPACKSHELL_SLOT_ROOT, "shell_m3_expressive_root"},
            {LP_DESIGNPACKSHELL_M3_EXPRESSIVE,
             LP_DESIGNPACKSHELL_SLOT_RAIL, "shell_m3_expressive_rail"},
            {LP_DESIGNPACKSHELL_M3_EXPRESSIVE,
             LP_DESIGNPACKSHELL_SLOT_DOCK, "shell_m3_expressive_dock"},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name), "slot tag %s rc",
                          kCases[i].tag);
            check_status(name,
                         lp_designpackshells_slot_test_tag(
                             kCases[i].shell, kCases[i].slot, buf,
                             sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name), "slot tag %s",
                          kCases[i].tag);
            check_string(name, buf, kCases[i].tag);
        }
        /* Pip-Boy has NO dock slot (D-C353-10). */
        check_status("slot Pip-Boy dock invalid",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE,
                         LP_DESIGNPACKSHELL_SLOT_DOCK, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        /* Top tabs / telemetry / CRT overlay are Pip-Boy-only. */
        check_status("slot Stargate top_tabs invalid",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_STARGATE_COMMAND,
                         LP_DESIGNPACKSHELL_SLOT_TOP_TABS, buf,
                         sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("slot Liquid Glass telemetry invalid",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_LIQUID_GLASS,
                         LP_DESIGNPACKSHELL_SLOT_TELEMETRY_BAR, buf,
                         sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("slot M3 CRT overlay invalid",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_M3_EXPRESSIVE,
                         LP_DESIGNPACKSHELL_SLOT_CRT_OVERLAY, buf,
                         sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        /* Pre-existing shells' tags are out of R5 scope. */
        check_status("slot LCARS root invalid (out of scope)",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_LCARS_SPLIT_FRAME,
                         LP_DESIGNPACKSHELL_SLOT_ROOT, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("slot NONE invalid",
                     lp_designpackshells_slot_test_tag(
                         LP_DESIGNPACKSHELL_NONE,
                         LP_DESIGNPACKSHELL_SLOT_ROOT, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Geometry (DesignPackShells.kt source values) ---- */
    {
        LpDesignPackShellGeometry g{};
        check_status("geometry Pip-Boy rc",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE, &g),
                     LP_OK);
        check_float("geometry Pip-Boy rail 118", g.rail_width_dp, 118.0f);
        check_float("geometry Pip-Boy rail tab 48",
                    g.rail_tab_min_height_dp, 48.0f);
        check_float("geometry Pip-Boy corner 2", g.tab_corner_dp, 2.0f);
        check_float("geometry Pip-Boy dock tab unpinned",
                    g.dock_tab_min_height_dp, -1.0f);
        check_float("geometry Pip-Boy dock label unpinned",
                    g.dock_label_sp, -1.0f);
        check_status("geometry Stargate rc",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_STARGATE_COMMAND, &g),
                     LP_OK);
        check_float("geometry Stargate rail 96", g.rail_width_dp, 96.0f);
        check_float("geometry Stargate rail tab 52",
                    g.rail_tab_min_height_dp, 52.0f);
        check_float("geometry Stargate corner 4", g.tab_corner_dp, 4.0f);
        check_float("geometry Stargate dock tab 52",
                    g.dock_tab_min_height_dp, 52.0f);
        check_float("geometry Stargate dock label 9",
                    g.dock_label_sp, 9.0f);
        check_status("geometry Liquid Glass rc",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_LIQUID_GLASS, &g),
                     LP_OK);
        check_float("geometry Liquid Glass rail 84",
                    g.rail_width_dp, 84.0f);
        check_float("geometry Liquid Glass rail tab 52",
                    g.rail_tab_min_height_dp, 52.0f);
        check_float("geometry Liquid Glass corner 20",
                    g.tab_corner_dp, 20.0f);
        check_float("geometry Liquid Glass dock tab 48",
                    g.dock_tab_min_height_dp, 48.0f);
        check_float("geometry Liquid Glass dock label 10",
                    g.dock_label_sp, 10.0f);
        check_status("geometry M3 rc",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_M3_EXPRESSIVE, &g),
                     LP_OK);
        check_float("geometry M3 rail unpinned", g.rail_width_dp, -1.0f);
        check_float("geometry M3 rail tab unpinned",
                    g.rail_tab_min_height_dp, -1.0f);
        check_float("geometry M3 corner unpinned", g.tab_corner_dp, -1.0f);
        check_float("geometry M3 dock tab unpinned",
                    g.dock_tab_min_height_dp, -1.0f);
        check_float("geometry M3 dock label unpinned",
                    g.dock_label_sp, -1.0f);
        check_status("geometry LCARS invalid (out of scope)",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_LCARS_SPLIT_FRAME, &g),
                     LP_INVALID_ARGUMENT);
        check_status("geometry NULL invalid",
                     lp_designpackshells_geometry(
                         LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Wide breakpoint ---- */
    check_float("wide breakpoint 680",
                lp_designpackshells_wide_breakpoint_dp(), 680.0f);

    /* ---- CRT overlay active (Pip-Boy only) ---- */
    {
        check_int("CRT overlay PIP_BOY UNSET -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_PIP_BOY, -1),
                  0);
        check_int("CRT overlay PIP_BOY off -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_PIP_BOY, 0),
                  0);
        check_int("CRT overlay PIP_BOY on -> 1",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_PIP_BOY, 1),
                  1);
        check_int("CRT overlay STARGATE on -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_STARGATE_COMMAND, 1),
                  0);
        check_int("CRT overlay LIQUID_GLASS on -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_LIQUID_GLASS, 1),
                  0);
        check_int("CRT overlay M3 on -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_M3_EXPRESSIVE, 1),
                  0);
        check_int("CRT overlay LCARS on -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_LCARS_SPLIT_FRAME, 1),
                  0);
        check_int("CRT overlay NONE on -> 0",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_NONE, 1),
                  0);
        /* Same rule as the R2 live-preview predicate for the
         * real states 0/1. For UNSET (-1) they DIVERGE
         * (D-C353-12, pinned below, not hidden): the R2
         * predicate reads any nonzero as ON, while this
         * helper, the R3 radar helpers and
         * lp_appearance_crt_is_enabled read UNSET as OFF. */
        for (int state = 0; state <= 1; ++state) {
            char name[64];
            std::snprintf(name, sizeof(name),
                          "CRT overlay == R2 preview predicate state %d",
                          state);
            check_int(name,
                      lp_designpackshells_crt_overlay_active(
                          LP_NAV_CHROME_PIP_BOY, state),
                      lp_appearance_live_preview_crt_overlay(
                          LP_NAV_CHROME_PIP_BOY, state));
        }
        check_int("CRT overlay R5 UNSET -> 0 (D-C353-12)",
                  lp_designpackshells_crt_overlay_active(
                      LP_NAV_CHROME_PIP_BOY, -1),
                  0);
        check_int("CRT overlay R2 predicate UNSET -> 1 (D-C353-12)",
                  lp_appearance_live_preview_crt_overlay(
                      LP_NAV_CHROME_PIP_BOY, -1),
                  1);
        /* R2 switch visibility non-regression. */
        check_int("R2 CRT switch PIP_BOY+handler -> 1",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_PIP_BOY, 1),
                  1);
        check_int("R2 CRT switch PIP_BOY no handler -> 0",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_PIP_BOY, 0),
                  0);
        check_int("R2 CRT switch LCARS+handler -> 0",
                  lp_appearance_crt_switch_visible(
                      LP_NAV_CHROME_LCARS_SPLIT_FRAME, 1),
                  0);
    }

    /* ---- CRT overlay params ---- */
    {
        LpDesignPackCrtOverlay p{};
        check_status("CRT overlay params rc",
                     lp_designpackshells_crt_overlay_params(1, &p),
                     LP_OK);
        check_float("CRT line alpha light 0.045", p.line_alpha_light,
                    0.045f);
        check_float("CRT line alpha dark 0.14", p.line_alpha_dark, 0.14f);
        check_float("CRT glow alpha light 0.03", p.glow_alpha_light,
                    0.03f);
        check_float("CRT glow alpha dark 0.045", p.glow_alpha_dark,
                    0.045f);
        check_float("CRT vignette alpha light 0.06",
                    p.vignette_alpha_light, 0.06f);
        check_float("CRT vignette alpha dark 0.22",
                    p.vignette_alpha_dark, 0.22f);
        check_float("CRT step 3 dp", p.step_dp, 3.0f);
        check_float("CRT stroke 1 dp", p.stroke_dp, 1.0f);
        check_float("CRT gradient stop mid 0.68", p.gradient_stop_mid,
                    0.68f);
        check_float("CRT gradient centre x 0.5", p.gradient_center_x,
                    0.5f);
        check_float("CRT gradient centre y 0.45", p.gradient_center_y,
                    0.45f);
        check_float("CRT gradient radius fraction 0.78",
                    p.gradient_radius_fraction, 0.78f);
        check_status("CRT overlay params NULL invalid",
                     lp_designpackshells_crt_overlay_params(1, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- CRT reconciliation (D-C353-4) ---- */
    {
        check_int("CRT host default is true",
                  lp_designpackshells_crt_host_default(), 1);
        check_int("CRT effective UNSET -> 0",
                  lp_designpackshells_crt_effective(-1), 0);
        check_int("CRT effective 0 -> 0",
                  lp_designpackshells_crt_effective(0), 0);
        check_int("CRT effective 1 -> 1",
                  lp_designpackshells_crt_effective(1), 1);
        /* The ONE counted session verb: fails honestly. */
        check_status("CRT set host on -> NOT_LINKED",
                     lp_designpackshells_crt_set_host(1),
                     LP_NOT_LINKED);
        check_status("CRT set host off -> NOT_LINKED",
                     lp_designpackshells_crt_set_host(0),
                     LP_NOT_LINKED);
        check_status("CRT set host 2 invalid",
                     lp_designpackshells_crt_set_host(2),
                     LP_INVALID_ARGUMENT);
        check_status("CRT set host -1 invalid",
                     lp_designpackshells_crt_set_host(-1),
                     LP_INVALID_ARGUMENT);
        /* R2 struct toggle non-regression (D-C353-8). */
        LpAppearanceCrtState st{};
        st.enabled = -1;
        check_int("R2 CRT state UNSET reads off",
                  lp_appearance_crt_is_enabled(&st), 0);
        check_status("R2 CRT set on rc",
                     lp_appearance_crt_set(&st, 1), LP_OK);
        check_int("R2 CRT state on reads on",
                  lp_appearance_crt_is_enabled(&st), 1);
        check_status("R2 CRT set off rc",
                     lp_appearance_crt_set(&st, 0), LP_OK);
        check_int("R2 CRT state off reads off",
                  lp_appearance_crt_is_enabled(&st), 0);
        check_status("R2 CRT set 2 invalid",
                     lp_appearance_crt_set(&st, 2),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Stargate chevron strip ---- */
    {
        LpDesignPackChevronStrip s{};
        check_status("chevron strip rc",
                     lp_designpackshells_chevron_strip(
                         LP_DESIGNPACKSHELL_STARGATE_COMMAND, &s),
                     LP_OK);
        check_int("chevron count 7", (int)s.count, 7);
        check_float("chevron height 10", s.height_dp, 10.0f);
        check_float("chevron gap 6", s.gap_dp, 6.0f);
        check_float("chevron tip 4", s.tip_dp, 4.0f);
        check_status("chevron strip Pip-Boy invalid",
                     lp_designpackshells_chevron_strip(
                         LP_DESIGNPACKSHELL_PIP_BOY_CONSOLE, &s),
                     LP_INVALID_ARGUMENT);
        check_status("chevron strip NULL invalid",
                     lp_designpackshells_chevron_strip(
                         LP_DESIGNPACKSHELL_STARGATE_COMMAND, nullptr),
                     LP_INVALID_ARGUMENT);
        check_int("chevron active ordinal -1 -> 0",
                  lp_designpackshells_chevron_active_index(-1), 0);
        check_int("chevron active ordinal 0 -> 0",
                  lp_designpackshells_chevron_active_index(0), 0);
        check_int("chevron active ordinal 3 -> 3",
                  lp_designpackshells_chevron_active_index(3), 3);
        check_int("chevron active ordinal 6 -> 6",
                  lp_designpackshells_chevron_active_index(6), 6);
        check_int("chevron active ordinal 7 -> 6",
                  lp_designpackshells_chevron_active_index(7), 6);
        check_int("chevron active ordinal 12 -> 6",
                  lp_designpackshells_chevron_active_index(12), 6);
        LpNavChromeColorRole role{};
        float alpha = 0.0f;
        check_status("chevron colour locked rc",
                     lp_designpackshells_chevron_color(3, 3, &role,
                                                       &alpha),
                     LP_OK);
        check_int("chevron colour locked PRIMARY",
                  (int)role, (int)LP_NAV_COLOR_PRIMARY);
        check_float("chevron colour locked alpha 1.0", alpha, 1.0f);
        check_status("chevron colour engaged rc",
                     lp_designpackshells_chevron_color(1, 3, &role,
                                                       &alpha),
                     LP_OK);
        check_int("chevron colour engaged SECONDARY",
                  (int)role, (int)LP_NAV_COLOR_SECONDARY);
        check_float("chevron colour engaged alpha 0.7", alpha, 0.7f);
        check_status("chevron colour future rc",
                     lp_designpackshells_chevron_color(5, 3, &role,
                                                       &alpha),
                     LP_OK);
        check_int("chevron colour future OUTLINE_VARIANT",
                  (int)role, (int)LP_NAV_COLOR_OUTLINE_VARIANT);
        check_float("chevron colour future alpha 0.45", alpha, 0.45f);
        check_status("chevron colour locked-at-0 rc",
                     lp_designpackshells_chevron_color(0, 0, &role,
                                                       &alpha),
                     LP_OK);
        check_int("chevron colour locked-at-0 PRIMARY",
                  (int)role, (int)LP_NAV_COLOR_PRIMARY);
        check_status("chevron colour index 7 invalid",
                     lp_designpackshells_chevron_color(7, 3, &role,
                                                       &alpha),
                     LP_INVALID_ARGUMENT);
        check_status("chevron colour active 7 invalid",
                     lp_designpackshells_chevron_color(3, 7, &role,
                                                       &alpha),
                     LP_INVALID_ARGUMENT);
        check_status("chevron colour NULL role invalid",
                     lp_designpackshells_chevron_color(3, 3, nullptr,
                                                       &alpha),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Pip-Boy telemetry cells ---- */
    {
        char buf[16];
        static const char* kLabels[] = {"TAB", "BAL", "STAT"};
        for (int i = 0; i < LP_DESIGNPACKSHELLS_TELEMETRY_CELL_COUNT;
             ++i) {
            char name[64];
            std::snprintf(name, sizeof(name),
                          "telemetry cell %d rc", i);
            check_status(name,
                         lp_designpackshells_telemetry_cell_label(
                             i, buf, sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "telemetry cell %d label", i);
            check_string(name, buf, kLabels[i]);
        }
        check_status("telemetry cell 3 invalid",
                     lp_designpackshells_telemetry_cell_label(
                         3, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("telemetry cell -1 invalid",
                     lp_designpackshells_telemetry_cell_label(
                         -1, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Account Hub (D-C353-11) ---- */
    {
        check_int("hub teleport history hidden (0,0)",
                  lp_designpackshells_teleport_history_visible(0, 0),
                  0);
        check_int("hub teleport history shown (1,0)",
                  lp_designpackshells_teleport_history_visible(1, 0),
                  1);
        check_int("hub teleport history shown (0,1)",
                  lp_designpackshells_teleport_history_visible(0, 1),
                  1);
        check_int("hub teleport history shown (1,1)",
                  lp_designpackshells_teleport_history_visible(1, 1),
                  1);
        char buf[64];
        struct Case { LpPresenceStatus status; const char* tag; };
        static const Case kCases[] = {
            {LP_PRESENCE_ONLINE, "account_hub_presence_online"},
            {LP_PRESENCE_AWAY, "account_hub_presence_away"},
            {LP_PRESENCE_BUSY, "account_hub_presence_busy"},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name), "hub presence tag %s rc",
                          kCases[i].tag);
            check_status(name,
                         lp_designpackshells_hub_presence_tag(
                             kCases[i].status, buf, sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name), "hub presence tag %s",
                          kCases[i].tag);
            check_string(name, buf, kCases[i].tag);
        }
        check_status("hub presence tag unknown invalid",
                     lp_designpackshells_hub_presence_tag(
                         (LpPresenceStatus)99, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        /* Pinned tag #defines. */
        check_string("hub sheet tag", LP_DESIGNPACKSHELLS_HUB_SHEET_TAG,
                     "account_hub_sheet");
        check_string("hub button tag",
                     LP_DESIGNPACKSHELLS_HUB_BUTTON_TAG,
                     "topbar_account_hub_button");
        check_string("hub autoreply tag",
                     LP_DESIGNPACKSHELLS_HUB_AUTOREPLY_TAG,
                     "account_hub_autoreply_button");
        check_string("hub alt switcher tag",
                     LP_DESIGNPACKSHELLS_HUB_ALT_SWITCHER_TAG,
                     "topbar_alt_switcher_button");
        check_string("hub presence tag prefix",
                     LP_DESIGNPACKSHELLS_HUB_PRESENCE_TAG_PREFIX,
                     "account_hub_presence_");
        /* Relocated-but-preserved tags. */
        check_string("relocated teleport back tag",
                     LP_DESIGNPACKSHELLS_TAG_TELEPORT_BACK,
                     "topbar_teleport_back_button");
        check_string("relocated teleport forward tag",
                     LP_DESIGNPACKSHELLS_TAG_TELEPORT_FORWARD,
                     "topbar_teleport_forward_button");
        check_string("relocated my profile tag",
                     LP_DESIGNPACKSHELLS_TAG_MY_PROFILE,
                     "topbar_my_profile_button");
        check_string("relocated logout tag",
                     LP_DESIGNPACKSHELLS_TAG_LOGOUT,
                     "topbar_logout_button");
        check_string("relocated appearance tag",
                     LP_DESIGNPACKSHELLS_TAG_APPEARANCE,
                     "topbar_appearance_button");
        /* Presence dot role reuse (cycle-343 rule). */
        LpMoreColorRole dot{};
        check_status("hub dot ONLINE rc",
                     lp_more_presence_dot_role(LP_PRESENCE_ONLINE,
                                               &dot),
                     LP_OK);
        check_int("hub dot ONLINE PRIMARY",
                  (int)dot, (int)LP_MORE_COLOR_PRIMARY);
        check_status("hub dot AWAY rc",
                     lp_more_presence_dot_role(LP_PRESENCE_AWAY, &dot),
                     LP_OK);
        check_int("hub dot AWAY TERTIARY",
                  (int)dot, (int)LP_MORE_COLOR_TERTIARY);
        check_status("hub dot BUSY rc",
                     lp_more_presence_dot_role(LP_PRESENCE_BUSY, &dot),
                     LP_OK);
        check_int("hub dot BUSY ERROR",
                  (int)dot, (int)LP_MORE_COLOR_ERROR);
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

    std::printf("designpackshells_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
