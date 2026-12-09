/*
 * joystick_harness — non-Qt check of the cycle-338 movement
 * preferences + virtual touch joystick extension (mirror cycle
 * 338, Dec 8, 2026: Kaleaon/Linkpoint-Android remote commit
 * a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1a; remote Android main d7557524,
 * v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins VirtualJoystickMath.resolve verbatim from
 * VirtualTouchJoystick.kt blob f45ae911 (10,999 B, 266 lines),
 * the two enums from SavedAccountProfiles.kt blob 9863ad16
 * (lines 5-28), and the prefs keys / accessors from Prefs.kt
 * blob 10a46f9e (lines 561-568) — all fetched via the GitHub
 * API this cycle and saved in scratch-c338-linux/. The pure
 * helpers are computed FOR REAL by the stub; the session verbs
 * fail honestly as LP_NOT_LINKED (getters echo the trunk
 * defaults DPAD / TURN, never a caller value).
 *
 * Traps this harness pins (do NOT "fix" them): the maxRadius
 * guard returns NEUTRAL with active FALSE (the deadzone
 * branch returns NEUTRAL with active TRUE — the two neutrals
 * differ); normY is NEGATED screen Y (up = positive
 * forward); TURN shaping divides by (1 - deadzone) with a
 * 0.01 floor and flips sign (drag right = negative turn =
 * right/CW); a pure sideways turn at full deflection does NOT
 * detent (runDetent needs a direction); STRAFE left is +1
 * and TURN left is a POSITIVE turnRate (both "left" but
 * different fields); fromKey matches the enum NAME only —
 * the display label ("D-Pad", "Turn Left / Right") is NOT a
 * key and falls back to the default; the scope doc's "267
 * lines" is off by one (the blob decodes to 266).
 *
 * SPDX-License-Identifier: MIT
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want) {
    return std::fabs(got - want) < 1e-4f;
}

static void check_state(const char* name,
                        const LpTouchJoystickState& s,
                        int fwd, int strafe, float turn, int run,
                        int active, float nx, float ny) {
    check(name, s.forward_dir == fwd && s.strafe_dir == strafe &&
                nearf(s.turn_rate, turn) && s.run_detent == run &&
                s.active == active && nearf(s.norm_x, nx) &&
                nearf(s.norm_y, ny));
}

/* maxRadius for the 136dp composable: 136 * 0.34 = 46.24. */
static const float kMaxR =
    static_cast<float>(LP_JOYSTICK_DIAMETER_DP) *
    LP_JOYSTICK_MAX_RADIUS_FRACTION;

int main() {
    const float dz = LP_JOYSTICK_DEFAULT_DEADZONE;
    const float rt = LP_JOYSTICK_DEFAULT_RUN_THRESHOLD;
    const int turn = LP_JOYSTICK_HORIZONTAL_MODE_TURN;
    const int strafe = LP_JOYSTICK_HORIZONTAL_MODE_STRAFE;

    /* ---- Constants + prefs keys ------------------------------ */
    check("C338 deadzone default is 0.18",
          nearf(dz, 0.18f));
    check("C338 run threshold default is 0.82",
          nearf(rt, 0.82f));
    check("C338 diameter is 136dp", LP_JOYSTICK_DIAMETER_DP == 136);
    check("C338 max-radius fraction is 0.34",
          nearf(LP_JOYSTICK_MAX_RADIUS_FRACTION, 0.34f));
    check("C338 outer-ring fraction is 0.46",
          nearf(LP_JOYSTICK_OUTER_RADIUS_FRACTION, 0.46f));
    check("C338 run-ring fraction is 0.82",
          nearf(LP_JOYSTICK_RUN_RING_FRACTION, 0.82f));
    check("C338 knob fraction is 0.40",
          nearf(LP_JOYSTICK_KNOB_RADIUS_FRACTION, 0.40f));
    check("C338 max radius is 46.24px at 136dp",
          nearf(kMaxR, 46.24f));
    check("C338 style prefs key is movement_control_style",
          std::strcmp(LP_MOVEMENT_CONTROL_STYLE_KEY,
                      "movement_control_style") == 0);
    check("C338 mode prefs key is joystick_horizontal_mode",
          std::strcmp(LP_JOYSTICK_HORIZONTAL_MODE_KEY,
                      "joystick_horizontal_mode") == 0);
    check("C338 DPAD is 0, JOYSTICK is 1",
          LP_MOVEMENT_CONTROL_STYLE_DPAD == 0 &&
          LP_MOVEMENT_CONTROL_STYLE_JOYSTICK == 1);
    check("C338 TURN is 0, STRAFE is 1",
          LP_JOYSTICK_HORIZONTAL_MODE_TURN == 0 &&
          LP_JOYSTICK_HORIZONTAL_MODE_STRAFE == 1);

    /* ---- resolve(): centre / deadzone ------------------------ */
    check_state("C338 R1 centre is neutral-active, norms 0",
                lp_joystick_resolve(0.0f, 0.0f, kMaxR, turn, dz, rt),
                0, 0, 0.0f, 0, 1, 0.0f, 0.0f);
    check_state("C338 R3 8px up is inside the deadzone",
                lp_joystick_resolve(0.0f, -8.0f, kMaxR, turn, dz, rt),
                0, 0, 0.0f, 0, 1, 0.0f, 8.0f / kMaxR);
    check_state("C338 R15 8px sideways is inside the deadzone",
                lp_joystick_resolve(8.0f, 0.0f, kMaxR, turn, dz, rt),
                0, 0, 0.0f, 0, 1, 8.0f / kMaxR, 0.0f);

    /* ---- resolve(): forward / back --------------------------- */
    check_state("C338 R2 full up: forward +1, run detent",
                lp_joystick_resolve(0.0f, -46.24f, kMaxR, turn, dz, rt),
                1, 0, 0.0f, 1, 1, 0.0f, 1.0f);
    check_state("C338 R4 9px up: forward +1, no detent",
                lp_joystick_resolve(0.0f, -9.0f, kMaxR, turn, dz, rt),
                1, 0, 0.0f, 0, 1, 0.0f, 9.0f / kMaxR);
    check_state("C338 R5 full back: forward -1, run detent",
                lp_joystick_resolve(0.0f, 46.24f, kMaxR, turn, dz, rt),
                -1, 0, 0.0f, 1, 1, 0.0f, -1.0f);
    check_state("C338 R11 clamped 100px up: normY 1, forward +1",
                lp_joystick_resolve(0.0f, -100.0f, kMaxR, turn, dz, rt),
                1, 0, 0.0f, 1, 1, 0.0f, 1.0f);

    /* ---- resolve(): TURN shaping ----------------------------- */
    {
        const float shaped =
            static_cast<float>((30.0 / 46.24 - 0.18) / 0.82);
        check_state("C338 R6 TURN drag left: turnRate +shaped",
                    lp_joystick_resolve(-30.0f, 0.0f, kMaxR, turn, dz, rt),
                    0, 0, shaped, 0, 1, -30.0f / kMaxR, 0.0f);
        check_state("C338 R7 TURN drag right: turnRate -shaped",
                    lp_joystick_resolve(30.0f, 0.0f, kMaxR, turn, dz, rt),
                    0, 0, -shaped, 0, 1, 30.0f / kMaxR, 0.0f);
        check_state("C338 R13 full TURN left: turnRate +1, NO detent",
                    lp_joystick_resolve(-46.24f, 0.0f, kMaxR, turn, dz, rt),
                    0, 0, 1.0f, 0, 1, -1.0f, 0.0f);
        const float small =
            static_cast<float>((9.0 / 46.24 - 0.18) / 0.82);
        check_state("C338 R15b 9px TURN left: tiny positive turnRate",
                    lp_joystick_resolve(9.0f * -1.0f, 0.0f, kMaxR, turn,
                                        dz, rt),
                    0, 0, small, 0, 1, -9.0f / kMaxR, 0.0f);
    }

    /* ---- resolve(): STRAFE ----------------------------------- */
    check_state("C338 R8 STRAFE drag left: strafeDir +1",
                lp_joystick_resolve(-30.0f, 0.0f, kMaxR, strafe, dz, rt),
                0, 1, 0.0f, 0, 1, -30.0f / kMaxR, 0.0f);
    check_state("C338 R9 STRAFE drag right: strafeDir -1",
                lp_joystick_resolve(30.0f, 0.0f, kMaxR, strafe, dz, rt),
                0, -1, 0.0f, 0, 1, 30.0f / kMaxR, 0.0f);
    check_state("C338 R14 full STRAFE left: strafe +1, detent",
                lp_joystick_resolve(-46.24f, 0.0f, kMaxR, strafe, dz, rt),
                0, 1, 0.0f, 1, 1, -1.0f, 0.0f);

    /* ---- resolve(): diagonal / thresholds / guards ---------- */
    {
        const float shaped =
            static_cast<float>((0.8 - 0.18) / 0.82);
        check_state("C338 R10 diagonal TURN: fwd +1, turn +shaped, detent",
                    lp_joystick_resolve(-40.0f, -30.0f, kMaxR, turn,
                                        dz, rt),
                    1, 0, shaped, 1, 1, -0.8f, 0.6f);
    }
    check_state("C338 R12 maxRadius 0 is the guard neutral (active 0)",
                lp_joystick_resolve(10.0f, -10.0f, 0.0f, turn, dz, rt),
                0, 0, 0.0f, 0, 0, 0.0f, 0.0f);
    check_state("C338 R12b negative maxRadius is the guard neutral",
                lp_joystick_resolve(10.0f, -10.0f, -5.0f, turn, dz, rt),
                0, 0, 0.0f, 0, 0, 0.0f, 0.0f);
    check_state("C338 R16 custom deadzone 0.5: 20px up is neutral",
                lp_joystick_resolve(0.0f, -20.0f, kMaxR, turn, 0.5f, 0.9f),
                0, 0, 0.0f, 0, 1, 0.0f, 20.0f / kMaxR);
    check_state("C338 R16b custom thresholds: 30px up fwd, no detent",
                lp_joystick_resolve(0.0f, -30.0f, kMaxR, turn, 0.5f, 0.9f),
                1, 0, 0.0f, 0, 1, 0.0f, 30.0f / kMaxR);
    {
        const float shaped =
            static_cast<float>((30.0 / 46.24 - 0.18) / 0.82);
        check_state("C338 R17 unknown mode 99 resolves as TURN",
                    lp_joystick_resolve(-30.0f, 0.0f, kMaxR, 99, dz, rt),
                    0, 0, shaped, 0, 1, -30.0f / kMaxR, 0.0f);
    }
    check_state("C338 R18 NaN dx is the guard neutral (active 0)",
                lp_joystick_resolve(
                    std::numeric_limits<float>::quiet_NaN(), 0.0f,
                    kMaxR, turn, dz, rt),
                0, 0, 0.0f, 0, 0, 0.0f, 0.0f);

    /* ---- fromKey / key round-trips --------------------------- */
    check("C338 R19 JOYSTICK fromKey exact",
          lp_movement_style_from_key("JOYSTICK") ==
          LP_MOVEMENT_CONTROL_STYLE_JOYSTICK);
    check("C338 R19 joystick fromKey case-insensitive",
          lp_movement_style_from_key("joystick") ==
          LP_MOVEMENT_CONTROL_STYLE_JOYSTICK);
    check("C338 R19 DpAd fromKey trims + case-insensitive",
          lp_movement_style_from_key("  DpAd\t") ==
          LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check("C338 R19 bogus style key falls back to DPAD",
          lp_movement_style_from_key("bogus") ==
          LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check("C338 R19 NULL style key falls back to DPAD",
          lp_movement_style_from_key(nullptr) ==
          LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check("C338 R19 empty style key falls back to DPAD",
          lp_movement_style_from_key("") ==
          LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check("C338 R19 display label D-Pad is NOT a key",
          lp_movement_style_from_key("D-Pad") ==
          LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check("C338 R19 STRAFE fromKey exact",
          lp_joystick_mode_from_key("STRAFE") ==
          LP_JOYSTICK_HORIZONTAL_MODE_STRAFE);
    check("C338 R19 strafe fromKey case-insensitive",
          lp_joystick_mode_from_key("strafe") ==
          LP_JOYSTICK_HORIZONTAL_MODE_STRAFE);
    check("C338 R19 Turn fromKey trims + case-insensitive",
          lp_joystick_mode_from_key(" Turn ") ==
          LP_JOYSTICK_HORIZONTAL_MODE_TURN);
    check("C338 R19 bogus mode key falls back to TURN",
          lp_joystick_mode_from_key("bogus") ==
          LP_JOYSTICK_HORIZONTAL_MODE_TURN);
    check("C338 R19 NULL mode key falls back to TURN",
          lp_joystick_mode_from_key(nullptr) ==
          LP_JOYSTICK_HORIZONTAL_MODE_TURN);
    check("C338 R19 display label is NOT a mode key",
          lp_joystick_mode_from_key("Turn Left / Right") ==
          LP_JOYSTICK_HORIZONTAL_MODE_TURN);
    check("C338 R20 style key round-trips",
          std::strcmp(lp_movement_style_key(
                          LP_MOVEMENT_CONTROL_STYLE_DPAD),
                      "DPAD") == 0 &&
          std::strcmp(lp_movement_style_key(
                          LP_MOVEMENT_CONTROL_STYLE_JOYSTICK),
                      "JOYSTICK") == 0 &&
          lp_movement_style_key(7) == nullptr &&
          lp_movement_style_from_key(lp_movement_style_key(
              LP_MOVEMENT_CONTROL_STYLE_JOYSTICK)) ==
              LP_MOVEMENT_CONTROL_STYLE_JOYSTICK);
    check("C338 R20 mode key round-trips",
          std::strcmp(lp_joystick_mode_key(
                          LP_JOYSTICK_HORIZONTAL_MODE_TURN),
                      "TURN") == 0 &&
          std::strcmp(lp_joystick_mode_key(
                          LP_JOYSTICK_HORIZONTAL_MODE_STRAFE),
                      "STRAFE") == 0 &&
          lp_joystick_mode_key(-1) == nullptr &&
          lp_joystick_mode_from_key(lp_joystick_mode_key(
              LP_JOYSTICK_HORIZONTAL_MODE_STRAFE)) ==
              LP_JOYSTICK_HORIZONTAL_MODE_STRAFE);

    /* ---- action flags (discrete feed_keyboard path) --------- */
    {
        LpTouchJoystickState s{};
        s.forward_dir = 1;
        check("C338 R21 forward +1 is AT_POS only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_AT_POS));
        s.forward_dir = -1;
        check("C338 R21 forward -1 is AT_NEG only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_AT_NEG));
        s.forward_dir = 0; s.strafe_dir = 1;
        check("C338 R21 strafe +1 is LEFT_POS only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_LEFT_POS));
        s.strafe_dir = -1;
        check("C338 R21 strafe -1 is LEFT_NEG only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_LEFT_NEG));
        s.strafe_dir = 0; s.turn_rate = 0.5f;
        check("C338 R21 positive turnRate is YAW_POS only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_YAW_POS));
        s.turn_rate = -0.5f;
        check("C338 R21 negative turnRate is YAW_NEG only",
              lp_joystick_action_flags(&s) ==
              static_cast<uint64_t>(LP_AGENT_CONTROL_YAW_NEG));
        s.turn_rate = 0.0f; s.forward_dir = 1; s.run_detent = 1;
        check("C338 R21 run detent adds FAST_AT",
              lp_joystick_action_flags(&s) ==
              (static_cast<uint64_t>(LP_AGENT_CONTROL_AT_POS) |
               static_cast<uint64_t>(LP_AGENT_CONTROL_FAST_AT)));
        s.forward_dir = 0; s.run_detent = 0;
        check("C338 R21 NEUTRAL is 0 flags",
              lp_joystick_action_flags(&s) == 0);
        check("C338 R21 NULL state is 0 flags",
              lp_joystick_action_flags(nullptr) == 0);
        s.forward_dir = 2; /* out of range: invents nothing */
        check("C338 R21 out-of-range forwardDir contributes nothing",
              lp_joystick_action_flags(&s) == 0);
    }

    /* ---- feed_axes (analog feed_input path) ----------------- */
    {
        const LpTouchJoystickState diag =
            lp_joystick_resolve(-40.0f, -30.0f, kMaxR, turn, dz, rt);
        float axes[6] = {-9.0f, -9.0f, -9.0f, -9.0f, -9.0f, -9.0f};
        check("C338 R22 TURN axes rc is LP_OK",
              lp_joystick_feed_axes(&diag, turn, axes) == LP_OK);
        check("C338 R22 TURN: LEFT_X 0, LEFT_Y -normY, RIGHT_X -turn",
              nearf(axes[LP_GAME_CONTROL_AXIS_LEFT_X], 0.0f) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_LEFT_Y], -0.6f) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_RIGHT_X],
                    -diag.turn_rate) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_RIGHT_Y], 0.0f) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_LEFT_TRIGGER], 0.0f) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_RIGHT_TRIGGER], 0.0f));
        const LpTouchJoystickState sl =
            lp_joystick_resolve(-30.0f, 0.0f, kMaxR, strafe, dz, rt);
        check("C338 R22b STRAFE: LEFT_X -normX, RIGHT_X 0",
              lp_joystick_feed_axes(&sl, strafe, axes) == LP_OK &&
              nearf(axes[LP_GAME_CONTROL_AXIS_LEFT_X],
                    30.0f / kMaxR) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_LEFT_Y], 0.0f) &&
              nearf(axes[LP_GAME_CONTROL_AXIS_RIGHT_X], 0.0f));
        check("C338 R22c NULL state is INVALID_ARGUMENT",
              lp_joystick_feed_axes(nullptr, turn, axes) ==
              LP_INVALID_ARGUMENT);
        check("C338 R22d NULL axes is INVALID_ARGUMENT",
              lp_joystick_feed_axes(&diag, turn, nullptr) ==
              LP_INVALID_ARGUMENT);
    }

    /* ---- session verbs fail honestly vs the stub ------------ */
    {
        int32_t v = -1;
        check("C338 R23 get_style echoes DPAD + NOT_LINKED",
              lp_movement_get_style(&v) == LP_NOT_LINKED &&
              v == LP_MOVEMENT_CONTROL_STYLE_DPAD);
        check("C338 R23 get_style NULL is INVALID_ARGUMENT",
              lp_movement_get_style(nullptr) == LP_INVALID_ARGUMENT);
        check("C338 R23 set_style JOYSTICK is NOT_LINKED",
              lp_movement_set_style(
                  LP_MOVEMENT_CONTROL_STYLE_JOYSTICK) == LP_NOT_LINKED);
        check("C338 R23 set_style 2 is INVALID_ARGUMENT",
              lp_movement_set_style(2) == LP_INVALID_ARGUMENT);
        v = -1;
        check("C338 R23 get_mode echoes TURN + NOT_LINKED",
              lp_movement_get_mode(&v) == LP_NOT_LINKED &&
              v == LP_JOYSTICK_HORIZONTAL_MODE_TURN);
        check("C338 R23 get_mode NULL is INVALID_ARGUMENT",
              lp_movement_get_mode(nullptr) == LP_INVALID_ARGUMENT);
        check("C338 R23 set_mode STRAFE is NOT_LINKED",
              lp_movement_set_mode(
                  LP_JOYSTICK_HORIZONTAL_MODE_STRAFE) == LP_NOT_LINKED);
        check("C338 R23 set_mode 5 is INVALID_ARGUMENT",
              lp_movement_set_mode(5) == LP_INVALID_ARGUMENT);
    }

    std::printf("joystick_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (resolve() "
                                "vectors R1-R18 verbatim from "
                                "VirtualTouchJoystick.kt blob f45ae911, "
                                "fromKey/key round-trips, discrete + "
                                "analog dispatch mappings onto the "
                                "U-55 game-control channel, session "
                                "verbs fail honestly as NOT_LINKED; "
                                "no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("joystick_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
