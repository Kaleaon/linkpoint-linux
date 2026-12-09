/*
 * worldscreen_chrome_harness — non-Qt check of the mirror-cycle-347
 * WorldScreen chrome contract, W5–W9 (Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * Pinned from WorldScreen.kt blob
 * 005e11213901af53a959f0ea54829bea25f1cc4b (112,775 B, 2,179
 * lines, at d7557524 — fetched fresh this cycle via the
 * GitHub API, git blob sha recomputed locally and matched)
 * + the cycle-346 scope survey (session 905) + the dispatch
 * parity spec (mirror-worldscreen-dispatch-parity-spec.md).
 * The Android parity spec for the chrome half
 * (mirror-worldscreen-chrome-parity-spec.md) does NOT exist
 * — this harness pins the blob text directly.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - W5 cockpit: 4 essentials Voice / Quick / AO / Tools in
 *    row order; AO chip label "AO · <slot shortLabel>" when
 *    enabled, plain "AO" otherwise; Tools chip active rule
 *    (secondaryToolActive); XR Recenter/Exit only while
 *    stereo is on; Stand only while seated; Beacon only
 *    while a beacon is active; Zen stands alone TopEnd.
 *  - W5 tools drawer: "World Tools", FlowRow, TopStart, top
 *    112 dp, max 380 dp; Photo / Gestures / Search / Camera /
 *    Quick-Touch always shown, RLVa only when enabled,
 *    Inspect 3D only when developerMode AND NOT diagnostic
 *    pick mode.
 *  - W6 pad: BottomStart Box, padding 12 dp (was 16);
 *    JOYSTICK mounts the 136 dp joystick, else the DPad
 *    column; corner toggle swaps styles AND resets the
 *    joystick state to NEUTRAL — on EVERY style-change path
 *    (§10.5 fix: the QuickPrefs path did not reset it on
 *    Android); pad hidden while the IME is visible, dimmed
 *    to 0.45 alpha while hardware input is active.
 *  - W7 Cam/Hover: "Cam" toggle expands the area; closing
 *    Cam hides the hover popover; zoom ±1.4 m (out +, in −);
 *    hover chip "<base> %+.2fm" only when |hover| > 0.004 m
 *    (NO space — the popover title reuses the "%+.2f m"
 *    format); popover 240–300 dp, steps ±0.01 m; Fly chip +
 *    Up/Down only while flying; HUD scale ±0.15 only when a
 *    HUD is worn.
 *  - W8 drawer mounts: QUICK_PREFS and AO are TopStart, top
 *    112 dp, max 420 dp; TOOLS_MENU is TopStart, top 112 dp,
 *    max 380 dp. The mounts specify against the cycle-344
 *    (QuickPrefs) and cycle-339 (AO) contracts — NOT
 *    re-landed here.
 *  - W9 chat-bar focus: onMessageSent calls
 *    requestViewportFocus(clearComposeFocus = false) —
 *    clear 0, request 1.
 *  - The pure companions (labels, visibility rules, drawer
 *    mounts, pad gate/alpha, style-toggle + NEUTRAL reset,
 *    Cam/Hover transitions, zoom/hover steps, focus rule)
 *    are computed FOR REAL by the stub; every counted
 *    session verb fails honestly as LP_NOT_LINKED.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    W5–W9 touch no dispatch symbol; fwd and turn stay
 *    SEPARATE parameters in lp_movement_dispatch, and the
 *    W6 NEUTRAL reset exists so a stale joystick state
 *    cannot keep driving fwd/turn after a style flip.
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

static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got != nullptr ? got : "(null)");
        std::printf("      want: %s\n",
                    want != nullptr ? want : "(null)");
        failures++;
    }
}

static LpTouchJoystickState stick_with(int32_t fwd, int32_t strafe,
                                       float turn, int32_t detent,
                                       int32_t active, float nx,
                                       float ny) {
    LpTouchJoystickState st;
    st.forward_dir = fwd;
    st.strafe_dir = strafe;
    st.turn_rate = turn;
    st.run_detent = detent;
    st.active = active;
    st.norm_x = nx;
    st.norm_y = ny;
    return st;
}

static LpWorldChromeCamHoverState cam_with(int32_t expanded,
                                           int32_t popover,
                                           float hover,
                                           int32_t flying,
                                           int32_t hud) {
    LpWorldChromeCamHoverState st;
    st.cam_expanded = expanded;
    st.hover_popover = popover;
    st.hover_height_m = hover;
    st.flying = flying;
    st.hud_worn = hud;
    return st;
}

int main() {
    /* Constants (WorldScreen.kt:2173-2179 + drawer/pad geometry). */
    check_int("drawer top 112",
              (long long)LP_WORLD_CHROME_DRAWER_TOP_DP, 112);
    check_int("drawer max quickprefs 420",
              (long long)LP_WORLD_CHROME_DRAWER_MAX_WIDTH_QUICKPREFS_DP,
              420);
    check_int("drawer max ao 420",
              (long long)LP_WORLD_CHROME_DRAWER_MAX_WIDTH_AO_DP, 420);
    check_int("drawer max tools 380",
              (long long)LP_WORLD_CHROME_DRAWER_MAX_WIDTH_TOOLS_DP, 380);
    check_int("pad padding 12",
              (long long)LP_WORLD_CHROME_PAD_PADDING_DP, 12);
    check_int("hover popover min 240",
              (long long)LP_WORLD_CHROME_HOVER_POPOVER_MIN_DP, 240);
    check_int("hover popover max 300",
              (long long)LP_WORLD_CHROME_HOVER_POPOVER_MAX_DP, 300);
    check_int("chip min height 48",
              (long long)LP_WORLD_CHROME_CHIP_MIN_HEIGHT_DP, 48);
    check_float("camera zoom step 1.4",
                LP_WORLD_CHROME_CAMERA_ZOOM_STEP_METERS, 1.4f);
    check_float("hover step 0.01",
                LP_WORLD_CHROME_HOVER_STEP_M, 0.01f);
    check_float("hover chip threshold 0.004",
                LP_WORLD_CHROME_HOVER_CHIP_THRESHOLD_M, 0.004f);
    check_float("pad dim alpha 0.45",
                LP_WORLD_CHROME_PAD_DIM_ALPHA, 0.45f);
    check_float("hud scale step 0.15 (reused)",
                LP_WORLD_HUD_SCALE_STEP, 0.15f);

    /* W5 AO chip label. */
    {
        char buf[128];
        check_status("ao label enabled",
                     lp_world_chrome_ao_label(1, "Sitting", buf,
                                              sizeof(buf)),
                     LP_OK);
        check_str("ao label enabled text", buf, "AO · Sitting");
        check_status("ao label disabled",
                     lp_world_chrome_ao_label(0, "Sitting", buf,
                                              sizeof(buf)),
                     LP_OK);
        check_str("ao label disabled text", buf, "AO");
        check_status("ao label enabled empty slot",
                     lp_world_chrome_ao_label(1, "", buf, sizeof(buf)),
                     LP_OK);
        check_str("ao label enabled empty text", buf, "AO");
        check_status("ao label NULL label",
                     lp_world_chrome_ao_label(1, nullptr, buf,
                                              sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("ao label NULL out",
                     lp_world_chrome_ao_label(1, "Sitting", nullptr, 0),
                     LP_INVALID_ARGUMENT);
        char tiny[8];
        check_status("ao label too small",
                     lp_world_chrome_ao_label(1, "Sitting", tiny,
                                              sizeof(tiny)),
                     LP_INVALID_ARGUMENT);
    }

    /* W5 Tools chip active rule (secondaryToolActive). */
    check_int("tools active TOOLS_MENU",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_TOOLS_MENU, 0, 0, 0, 0),
              1);
    check_int("tools active PHOTOTOOLS",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_PHOTOTOOLS, 0, 0, 0, 0),
              1);
    check_int("tools active AREA_SEARCH",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_AREA_SEARCH, 0, 0, 0, 0),
              1);
    check_int("tools active GESTURES",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_GESTURES, 0, 0, 0, 0),
              1);
    check_int("tools active RLVA_AUDIT",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_RLVA_AUDIT, 0, 0, 0, 0),
              1);
    check_int("tools active DIAGNOSTICS",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_DIAGNOSTICS, 0, 0, 0, 0),
              1);
    check_int("tools inactive NONE all zero",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_NONE, 0, 0, 0, 0),
              0);
    check_int("tools active quick touch",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_NONE, 1, 0, 0, 0),
              1);
    check_int("tools active rlva restrictions",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_NONE, 0, 1, 3, 0),
              1);
    check_int("tools inactive rlva no restrictions",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_NONE, 0, 1, 0, 0),
              0);
    check_int("tools active filter overrides",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_NONE, 0, 0, 0, 1),
              1);
    check_int("tools inactive QUICK_PREFS",
              lp_world_chrome_tools_chip_active(
                  LP_WORLD_CHROME_TOOL_QUICK_PREFS, 0, 0, 0, 0),
              0);

    /* W5 tools-drawer item visibility. */
    check_int("tools item photo",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_PHOTO, 0, 0, 0),
              1);
    check_int("tools item gestures",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_GESTURES, 0, 0, 0),
              1);
    check_int("tools item search",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_SEARCH, 0, 0, 0),
              1);
    check_int("tools item camera",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_CAMERA_MODE, 0, 0, 0),
              1);
    check_int("tools item quick touch",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_QUICK_TOUCH, 0, 0, 0),
              1);
    check_int("tools item rlva enabled",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_RLVA, 1, 0, 0),
              1);
    check_int("tools item rlva disabled",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_RLVA, 0, 0, 0),
              0);
    check_int("tools item inspect dev",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_INSPECT_3D, 0, 1, 0),
              1);
    check_int("tools item inspect pick mode",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_INSPECT_3D, 0, 1, 1),
              0);
    check_int("tools item inspect not dev",
              lp_world_chrome_tools_item_visible(
                  LP_WORLD_CHROME_TOOLS_INSPECT_3D, 0, 0, 0),
              0);
    check_int("tools item unknown",
              lp_world_chrome_tools_item_visible(
                  (LpWorldChromeToolsItem)99, 1, 1, 0),
              0);

    /* W8 drawer mounts. */
    {
        LpWorldChromeDrawerMount m;
        check_status("mount quickprefs",
                     lp_world_chrome_drawer_mount(
                         LP_WORLD_CHROME_DRAWER_QUICK_PREFS, &m),
                     LP_OK);
        check_int("mount quickprefs align",
                  (long long)m.align,
                  (long long)LP_WORLD_CHROME_ALIGN_TOP_START);
        check_int("mount quickprefs top", (long long)m.top_dp, 112);
        check_int("mount quickprefs max", (long long)m.max_width_dp,
                  420);
        check_status("mount ao",
                     lp_world_chrome_drawer_mount(
                         LP_WORLD_CHROME_DRAWER_AO, &m),
                     LP_OK);
        check_int("mount ao top", (long long)m.top_dp, 112);
        check_int("mount ao max", (long long)m.max_width_dp, 420);
        check_status("mount tools",
                     lp_world_chrome_drawer_mount(
                         LP_WORLD_CHROME_DRAWER_TOOLS_MENU, &m),
                     LP_OK);
        check_int("mount tools top", (long long)m.top_dp, 112);
        check_int("mount tools max", (long long)m.max_width_dp, 380);
        check_status("mount unknown",
                     lp_world_chrome_drawer_mount(
                         (LpWorldChromeDrawerKind)99, &m),
                     LP_INVALID_ARGUMENT);
        check_status("mount NULL",
                     lp_world_chrome_drawer_mount(
                         LP_WORLD_CHROME_DRAWER_AO, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* W6 pad gate + dimming. */
    check_int("pad visible ime 0", lp_world_chrome_pad_visible(0), 1);
    check_int("pad hidden ime 1", lp_world_chrome_pad_visible(1), 0);
    check_float("pad alpha hw keyboard",
                lp_world_chrome_pad_alpha(1, 1, 0), 0.45f);
    check_float("pad alpha hw gamepad",
                lp_world_chrome_pad_alpha(1, 0, 1), 0.45f);
    check_float("pad alpha hw no input",
                lp_world_chrome_pad_alpha(1, 0, 0), 1.0f);
    check_float("pad alpha no hw",
                lp_world_chrome_pad_alpha(0, 1, 1), 1.0f);

    /* W6 style toggle + NEUTRAL reset (§10.5 fix). */
    check_int("style toggle dpad",
              (long long)lp_world_chrome_style_toggle_next(
                  LP_MOVEMENT_CONTROL_STYLE_DPAD),
              (long long)LP_MOVEMENT_CONTROL_STYLE_JOYSTICK);
    check_int("style toggle joystick",
              (long long)lp_world_chrome_style_toggle_next(
                  LP_MOVEMENT_CONTROL_STYLE_JOYSTICK),
              (long long)LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check_int("style toggle unknown",
              (long long)lp_world_chrome_style_toggle_next(
                  (LpMovementControlStyle)99),
              (long long)LP_MOVEMENT_CONTROL_STYLE_DPAD);
    {
        const LpTouchJoystickState live =
            stick_with(1, -1, 0.6f, 1, 1, 0.5f, -0.8f);
        LpTouchJoystickState out;
        check_status("joystick reset OK",
                     lp_world_chrome_joystick_reset_for_style_change(
                         &live, &out),
                     LP_OK);
        check_int("joystick reset fwd", (long long)out.forward_dir, 0);
        check_int("joystick reset strafe", (long long)out.strafe_dir,
                  0);
        check_float("joystick reset turn", out.turn_rate, 0.0f);
        check_int("joystick reset detent", (long long)out.run_detent,
                  0);
        check_int("joystick reset active", (long long)out.active, 0);
        check_float("joystick reset norm_x", out.norm_x, 0.0f);
        check_float("joystick reset norm_y", out.norm_y, 0.0f);
        check_status("joystick reset NULL state",
                     lp_world_chrome_joystick_reset_for_style_change(
                         nullptr, &out),
                     LP_INVALID_ARGUMENT);
        check_status("joystick reset NULL out",
                     lp_world_chrome_joystick_reset_for_style_change(
                         &live, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* W7 Cam toggle: closing hides the hover popover. */
    {
        LpWorldChromeCamHoverState next;
        const LpWorldChromeCamHoverState open =
            cam_with(1, 1, 0.25f, 1, 1);
        check_status("cam toggle close OK",
                     lp_world_chrome_cam_toggle_next(&open, &next),
                     LP_OK);
        check_int("cam toggle close expanded",
                  (long long)next.cam_expanded, 0);
        check_int("cam toggle close popover",
                  (long long)next.hover_popover, 0);
        check_float("cam toggle close hover kept",
                    next.hover_height_m, 0.25f);
        check_int("cam toggle close flying kept",
                  (long long)next.flying, 1);
        const LpWorldChromeCamHoverState closed =
            cam_with(0, 0, -0.10f, 0, 0);
        check_status("cam toggle open OK",
                     lp_world_chrome_cam_toggle_next(&closed, &next),
                     LP_OK);
        check_int("cam toggle open expanded",
                  (long long)next.cam_expanded, 1);
        check_int("cam toggle open popover",
                  (long long)next.hover_popover, 0);
        check_float("cam toggle open hover kept",
                    next.hover_height_m, -0.10f);
        check_status("cam toggle NULL state",
                     lp_world_chrome_cam_toggle_next(nullptr, &next),
                     LP_INVALID_ARGUMENT);
        check_status("cam toggle NULL out",
                     lp_world_chrome_cam_toggle_next(&open, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* W7 hover chip label: "%+.2fm", no space, |hover| > 0.004. */
    {
        char buf[128];
        check_status("hover chip zero",
                     lp_world_chrome_hover_chip_label("Hover", 0.0f,
                                                      buf, sizeof(buf)),
                     LP_OK);
        check_str("hover chip zero text", buf, "Hover");
        check_status("hover chip at threshold",
                     lp_world_chrome_hover_chip_label("Hover", 0.004f,
                                                      buf, sizeof(buf)),
                     LP_OK);
        check_str("hover chip threshold text", buf, "Hover");
        check_status("hover chip positive",
                     lp_world_chrome_hover_chip_label("Hover", 0.02f,
                                                      buf, sizeof(buf)),
                     LP_OK);
        check_str("hover chip positive text", buf, "Hover +0.02m");
        check_status("hover chip negative",
                     lp_world_chrome_hover_chip_label("Hover", -0.05f,
                                                      buf, sizeof(buf)),
                     LP_OK);
        check_str("hover chip negative text", buf, "Hover -0.05m");
        check_status("hover chip NULL base",
                     lp_world_chrome_hover_chip_label(nullptr, 0.02f,
                                                      buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("hover chip NULL out",
                     lp_world_chrome_hover_chip_label("Hover", 0.02f,
                                                      nullptr, 0),
                     LP_INVALID_ARGUMENT);
    }

    /* W7 hover step ±0.01 m. */
    check_float("hover step up", lp_world_chrome_hover_step(0.10f, 1),
                0.11f);
    check_float("hover step down",
                lp_world_chrome_hover_step(0.10f, -1), 0.09f);
    check_float("hover step zero",
                lp_world_chrome_hover_step(0.10f, 0), 0.10f);
    check_float("hover step bad dir",
                lp_world_chrome_hover_step(0.10f, 2), 0.10f);
    check_float("hover step negative",
                lp_world_chrome_hover_step(-0.05f, 1), -0.04f);

    /* W7 zoom step: +1.4 out, -1.4 in. */
    check_float("zoom step out",
                lp_world_chrome_zoom_step_meters(1), 1.4f);
    check_float("zoom step in",
                lp_world_chrome_zoom_step_meters(-1), -1.4f);
    check_float("zoom step zero",
                lp_world_chrome_zoom_step_meters(0), 0.0f);
    check_float("zoom step bad dir",
                lp_world_chrome_zoom_step_meters(2), 0.0f);
    check_float("zoom step bad dir neg",
                lp_world_chrome_zoom_step_meters(-2), 0.0f);

    /* W7 Cam chip selected + popover gate. */
    check_int("cam chip expanded",
              lp_world_chrome_cam_chip_selected(1, 0.0f), 1);
    check_int("cam chip hover set",
              lp_world_chrome_cam_chip_selected(0, 0.005f), 1);
    check_int("cam chip at threshold",
              lp_world_chrome_cam_chip_selected(0, 0.004f), 0);
    check_int("cam chip hover negative",
              lp_world_chrome_cam_chip_selected(0, -0.005f), 1);
    check_int("popover both",
              lp_world_chrome_hover_popover_visible(1, 1), 1);
    check_int("popover cam closed",
              lp_world_chrome_hover_popover_visible(0, 1), 0);
    check_int("popover hover closed",
              lp_world_chrome_hover_popover_visible(1, 0), 0);
    check_int("popover neither",
              lp_world_chrome_hover_popover_visible(0, 0), 0);

    /* W7 Fly / HUD gates. */
    check_int("fly controls flying",
              lp_world_chrome_fly_controls_visible(1), 1);
    check_int("fly controls grounded",
              lp_world_chrome_fly_controls_visible(0), 0);
    check_int("hud scale worn",
              lp_world_chrome_hud_scale_visible(1), 1);
    check_int("hud scale none",
              lp_world_chrome_hud_scale_visible(0), 0);

    /* W9 chat-bar focus rule. */
    {
        int32_t clear = -1;
        int32_t request = -1;
        check_status("chat after send OK",
                     lp_world_chrome_chat_after_send(&clear, &request),
                     LP_OK);
        check_int("chat after send clear 0", (long long)clear, 0);
        check_int("chat after send request 1", (long long)request, 1);
        check_status("chat after send NULL clear",
                     lp_world_chrome_chat_after_send(nullptr, &request),
                     LP_INVALID_ARGUMENT);
        check_status("chat after send NULL request",
                     lp_world_chrome_chat_after_send(&clear, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* Counted session verbs: fail honestly as LP_NOT_LINKED. */
    check_status("set style dpad NOT_LINKED",
                 lp_world_chrome_set_movement_style(
                     LP_MOVEMENT_CONTROL_STYLE_DPAD),
                 LP_NOT_LINKED);
    check_status("set style joystick NOT_LINKED",
                 lp_world_chrome_set_movement_style(
                     LP_MOVEMENT_CONTROL_STYLE_JOYSTICK),
                 LP_NOT_LINKED);
    check_status("set style unknown",
                 lp_world_chrome_set_movement_style(
                     (LpMovementControlStyle)99),
                 LP_INVALID_ARGUMENT);
    check_status("clear beacon NOT_LINKED",
                 lp_world_chrome_clear_beacon(), LP_NOT_LINKED);
    check_status("recenter xr NOT_LINKED",
                 lp_world_chrome_recenter_xr(), LP_NOT_LINKED);
    check_status("exit stereo NOT_LINKED",
                 lp_world_chrome_exit_stereo(), LP_NOT_LINKED);
    check_status("toggle zen NOT_LINKED",
                 lp_world_chrome_toggle_zen(), LP_NOT_LINKED);
    check_status("camera zoom out NOT_LINKED",
                 lp_world_chrome_camera_zoom(1), LP_NOT_LINKED);
    check_status("camera zoom in NOT_LINKED",
                 lp_world_chrome_camera_zoom(-1), LP_NOT_LINKED);
    check_status("camera zoom zero",
                 lp_world_chrome_camera_zoom(0), LP_INVALID_ARGUMENT);
    check_status("camera zoom bad",
                 lp_world_chrome_camera_zoom(2), LP_INVALID_ARGUMENT);
    check_status("hud scale up NOT_LINKED",
                 lp_world_chrome_adjust_hud_scale(1), LP_NOT_LINKED);
    check_status("hud scale down NOT_LINKED",
                 lp_world_chrome_adjust_hud_scale(-1), LP_NOT_LINKED);
    check_status("hud scale zero",
                 lp_world_chrome_adjust_hud_scale(0),
                 LP_INVALID_ARGUMENT);
    check_status("reset hud layout NOT_LINKED",
                 lp_world_chrome_reset_hud_layout(), LP_NOT_LINKED);
    check_status("message sent NOT_LINKED",
                 lp_world_chrome_message_sent(), LP_NOT_LINKED);

    std::printf("worldscreen_chrome: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
