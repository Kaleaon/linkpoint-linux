/*
 * worldscreen_dispatch_harness — non-Qt check of the mirror-cycle-346
 * WorldScreen movement-dispatch contract, W1–W4 (Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * Pinned from the c346 patches in the Apple goal's
 * hidden_files/test-vectors/ (c346-WorldScreen.patch, 1,582 lines;
 * c346-WorldInput.patch, 71 lines — extracted by the session-905
 * scope survey from the cea65f1a...a60b1d1c compare) + the survey
 * itself (cycle346-worldscreen-scope.md) + WorldScreen.kt blob
 * 005e11213901af53a959f0ea54829bea25f1cc4b (112,775 B, pinned in
 * cycle 344) + trunk ViewerSession.kt blob f43ea556 (setMovement
 * :5914). The Android parity spec (mirror-worldscreen-dispatch-
 * parity-spec.md) does NOT exist — this harness pins the patch
 * text directly.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - W1 dispatch decision, verbatim: stateChanged || (hasInput &&
 *    (accum >= 96 || yawChanged)) || (!hasInput && yawChanged &&
 *    autoPilot is Idle). Yaw thresholds 0.02 rad with input,
 *    0.04 without; the accumulator resets to 0 on dispatch and
 *    grows by stepMs (16/33) otherwise; the last_* snapshot takes
 *    the dispatched values.
 *  - W1 resolution order: hardware axes win over touch/stick/step
 *    when non-zero; strafe now comes from the stick (was
 *    hardware-only); fast is stick.runDetent when the stick is
 *    active, else true.
 *  - W2 pulse map: MOVE_FORWARD/BACKWARD -> fwd +/-1,
 *    STRAFE_LEFT/RIGHT -> strafe +1/-1, TURN_LEFT/RIGHT -> turn
 *    +/-1 with the 0.08 rad orbit step, JUMP_FLY_UP/CROUCH_FLY_DOWN
 *    -> vertical +/-1; every pulse lasts 160 ms; buffer 32.
 *  - W2 companion fix: releaseAllHoldingKey returns whether
 *    anything was released; a modifier-changed ACTION_UP still
 *    releases the held action bound to that physical key.
 *  - W3 focus gate: request only when the viewport is visible
 *    AND no overlay is open AND no text input is focused AND no
 *    HUD is focused.
 *  - W4 DPad hold gate: a press lasting >= 220 ms suppresses
 *    the onClick; a press with no recorded start never
 *    suppresses.
 *  - The pure companions (dispatch decision, pulse map, DPad
 *    gate, focus gate, axis/fast resolution) are computed FOR
 *    REAL by the stub; every counted session verb fails honestly
 *    as LP_NOT_LINKED.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract: this
 *    header had no lp_set_movement verb before this cycle, Linux
 *    has no world viewport / DPad / forward-back buttons, and
 *    keyboard input rides the U-55 game-control engine. The
 *    fwd and turn channels are separate parameters here, so the
 *    Android failure mode (forward/back dispatching as turn)
 *    cannot be expressed through this contract.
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

static LpMovementInput input(int32_t fwd, int32_t strafe, int32_t up,
                             int32_t turn, int32_t fly,
                             int32_t mouselook, int32_t fast) {
    LpMovementInput in;
    in.fwd = fwd;
    in.strafe = strafe;
    in.up = up;
    in.turn = turn;
    in.fly = fly;
    in.mouselook = mouselook;
    in.fast = fast;
    return in;
}

static LpMovementDispatchState state_with(
    int32_t fwd, int32_t strafe, int32_t up, int32_t turn,
    int32_t fly, int32_t mouselook, float yaw, int64_t accum) {
    LpMovementDispatchState st;
    st.last_fwd = fwd;
    st.last_strafe = strafe;
    st.last_up = up;
    st.last_turn = turn;
    st.last_fly = fly;
    st.last_mouselook = mouselook;
    st.last_yaw = yaw;
    st.move_refresh_accum_ms = accum;
    return st;
}

int main() {
    /* Constants (WorldScreen.kt tail). */
    check_int("cadence 96", (long long)LP_DISPATCH_CADENCE_MS, 96);
    check_float("yaw threshold input 0.02",
                LP_DISPATCH_YAW_THRESHOLD_INPUT, 0.02f);
    check_float("yaw threshold idle 0.04",
                LP_DISPATCH_YAW_THRESHOLD_IDLE, 0.04f);
    check_int("key tap pulse 160", (long long)LP_KEY_TAP_PULSE_MS, 160);
    check_float("key tap turn 0.08", LP_KEY_TAP_TURN_RAD, 0.08f);
    check_int("step nudge 350", (long long)LP_STEP_NUDGE_MS, 350);
    check_float("step turn 0.28", LP_STEP_TURN_RAD, 0.28f);
    check_int("dpad hold 220", (long long)LP_DPAD_HOLD_THRESHOLD_MS,
              220);
    check_int("pulse buffer 32",
              (long long)LP_MOVEMENT_PULSE_BUFFER_CAPACITY, 32);

    /* Defaults. */
    {
        LpMovementDispatchState st;
        check_status("defaults OK",
                     lp_movement_dispatch_state_defaults(&st), LP_OK);
        check_int("defaults last_fwd 0", st.last_fwd, 0);
        check_int("defaults last_mouselook 0", st.last_mouselook, 0);
        check_int("defaults accum 0", st.move_refresh_accum_ms, 0);
        check_status("defaults NULL",
                     lp_movement_dispatch_state_defaults(nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* Axis resolution: hardware wins when non-zero. */
    check_int("resolve hw 1 touch 0", lp_movement_resolve_axis(1, 0), 1);
    check_int("resolve hw 0 touch -1",
              lp_movement_resolve_axis(0, -1), -1);
    check_int("resolve hw -1 touch 1",
              lp_movement_resolve_axis(-1, 1), -1);
    check_int("resolve hw 0 touch 0", lp_movement_resolve_axis(0, 0), 0);
    check_int("resolve hw 1 touch -1",
              lp_movement_resolve_axis(1, -1), 1);

    /* fast: stick.runDetent when active, else true. */
    check_int("run_fast inactive detent 0",
              lp_movement_run_fast(0, 0), 1);
    check_int("run_fast inactive detent 1",
              lp_movement_run_fast(0, 1), 1);
    check_int("run_fast active detent 1", lp_movement_run_fast(1, 1), 1);
    check_int("run_fast active detent 0", lp_movement_run_fast(1, 0), 0);
    check_int("run_fast active detent 2", lp_movement_run_fast(1, 2), 0);

    /* has_input. */
    check_int("has_input NULL", lp_movement_has_input(nullptr), 0);
    {
        const LpMovementInput idle = input(0, 0, 0, 0, 0, 0, 1);
        check_int("has_input idle", lp_movement_has_input(&idle), 0);
        const LpMovementInput f = input(1, 0, 0, 0, 0, 0, 1);
        check_int("has_input fwd", lp_movement_has_input(&f), 1);
        const LpMovementInput s = input(0, -1, 0, 0, 0, 0, 1);
        check_int("has_input strafe", lp_movement_has_input(&s), 1);
        const LpMovementInput u = input(0, 0, 1, 0, 0, 0, 1);
        check_int("has_input up", lp_movement_has_input(&u), 1);
        const LpMovementInput t = input(0, 0, 0, 1, 0, 0, 1);
        check_int("has_input turn", lp_movement_has_input(&t), 1);
    }

    /* Yaw gate: strict >, 0.02 with input, 0.04 without. */
    check_int("yaw input 0.021", lp_movement_yaw_changed(0.021f, 0.0f, 1),
              1);
    check_int("yaw input 0.019", lp_movement_yaw_changed(0.019f, 0.0f, 1),
              0);
    check_int("yaw input 0.02 exact",
              lp_movement_yaw_changed(0.02f, 0.0f, 1), 0);
    check_int("yaw idle 0.041", lp_movement_yaw_changed(0.041f, 0.0f, 0),
              1);
    check_int("yaw idle 0.039", lp_movement_yaw_changed(0.039f, 0.0f, 0),
              0);
    check_int("yaw idle 0.04 exact",
              lp_movement_yaw_changed(0.04f, 0.0f, 0), 0);
    check_int("yaw input -0.03", lp_movement_yaw_changed(-0.03f, 0.0f, 1),
              1);

    /* Dispatch decision. */
    {
        /* 1. State change: fwd 0 -> 1 dispatches at once. */
        LpMovementDispatchState last =
            state_with(0, 0, 0, 0, 0, 0, 0.0f, 0);
        const LpMovementInput cur = input(1, 0, 0, 0, 0, 0, 1);
        LpMovementDispatchState next;
        check_int("dispatch state change",
                  lp_movement_should_dispatch(&last, &cur, 0.0f, 0, 16,
                                              &next),
                  1);
        check_int("dispatch state change lasts fwd", next.last_fwd, 1);
        check_int("dispatch state change accum reset",
                  next.move_refresh_accum_ms, 0);
        check_float("dispatch state change yaw", next.last_yaw, 0.0f);
        /* 2. No change, no input, accum 16 < 96: hold. */
        const LpMovementInput idle = input(0, 0, 0, 0, 0, 0, 1);
        check_int("dispatch idle hold",
                  lp_movement_should_dispatch(&last, &idle, 0.0f, 1, 16,
                                              &next),
                  0);
        check_int("dispatch idle hold accum 16",
                  next.move_refresh_accum_ms, 16);
        check_int("dispatch idle hold lasts kept", next.last_fwd, 0);
        /* 3. Input held, accum 80 + 16 = 96: refresh fires. */
        LpMovementDispatchState held =
            state_with(1, 0, 0, 0, 0, 0, 0.0f, 80);
        check_int("dispatch held refresh 96",
                  lp_movement_should_dispatch(&held, &cur, 0.0f, 0, 16,
                                              &next),
                  1);
        check_int("dispatch held refresh accum reset",
                  next.move_refresh_accum_ms, 0);
        /* 4. Input held, accum 79 + 16 = 95: not yet. */
        held = state_with(1, 0, 0, 0, 0, 0, 0.0f, 79);
        check_int("dispatch held refresh 95",
                  lp_movement_should_dispatch(&held, &cur, 0.0f, 0, 16,
                                              &next),
                  0);
        check_int("dispatch held refresh 95 accum",
                  next.move_refresh_accum_ms, 95);
        /* 5. No input, yaw +0.05, AutoPilot Idle: dispatch. */
        check_int("dispatch idle yaw idle-ap",
                  lp_movement_should_dispatch(&last, &idle, 0.05f, 1, 16,
                                              &next),
                  1);
        /* 6. No input, yaw +0.05, AutoPilot NOT Idle: hold. */
        check_int("dispatch idle yaw busy-ap",
                  lp_movement_should_dispatch(&last, &idle, 0.05f, 0, 16,
                                              &next),
                  0);
        /* 7. No input, yaw +0.03 (< 0.04), Idle: hold. */
        check_int("dispatch idle yaw under threshold",
                  lp_movement_should_dispatch(&last, &idle, 0.03f, 1, 16,
                                              &next),
                  0);
        /* 8. Input held, yaw +0.03 (> 0.02): dispatch. */
        check_int("dispatch held yaw 0.03",
                  lp_movement_should_dispatch(&held, &cur, 0.03f, 0, 16,
                                              &next),
                  1);
        /* 9. Fly change dispatches. */
        const LpMovementInput fly = input(0, 0, 0, 0, 1, 0, 1);
        check_int("dispatch fly change",
                  lp_movement_should_dispatch(&last, &fly, 0.0f, 0, 16,
                                              &next),
                  1);
        /* 10. Mouselook change dispatches. */
        const LpMovementInput ml = input(0, 0, 0, 0, 0, 1, 1);
        check_int("dispatch mouselook change",
                  lp_movement_should_dispatch(&last, &ml, 0.0f, 0, 16,
                                              &next),
                  1);
        /* 11. NULL guards. */
        check_int("dispatch NULL last",
                  lp_movement_should_dispatch(nullptr, &cur, 0.0f, 0, 16,
                                              &next),
                  -1);
        check_int("dispatch NULL cur",
                  lp_movement_should_dispatch(&last, nullptr, 0.0f, 0,
                                              16, &next),
                  -1);
        check_int("dispatch NULL next",
                  lp_movement_should_dispatch(&last, &cur, 0.0f, 0, 16,
                                              nullptr),
                  -1);
        /* 12. Accumulator threads across two quiet ticks. */
        LpMovementDispatchState t1 =
            state_with(0, 0, 0, 0, 0, 0, 0.0f, 0);
        LpMovementDispatchState t2;
        check_int("dispatch thread tick 1",
                  lp_movement_should_dispatch(&t1, &idle, 0.0f, 1, 16,
                                              &t2),
                  0);
        check_int("dispatch thread tick 2",
                  lp_movement_should_dispatch(&t2, &idle, 0.0f, 1, 16,
                                              &next),
                  0);
        check_int("dispatch thread accum 32",
                  next.move_refresh_accum_ms, 32);
    }

    /* Pulse map (W2). */
    {
        LpMovementPulse p;
        check_status("pulse fwd", lp_movement_pulse_for_action(
                         LP_WORLD_MOVE_FORWARD, &p), LP_OK);
        check_int("pulse fwd channel", p.channel,
                  LP_MOVEMENT_PULSE_FWD);
        check_int("pulse fwd dir", p.dir, 1);
        check_int("pulse fwd ms", p.duration_ms, 160);
        check_status("pulse back", lp_movement_pulse_for_action(
                         LP_WORLD_MOVE_BACKWARD, &p), LP_OK);
        check_int("pulse back channel", p.channel,
                  LP_MOVEMENT_PULSE_FWD);
        check_int("pulse back dir", p.dir, -1);
        check_status("pulse strafe L", lp_movement_pulse_for_action(
                         LP_WORLD_STRAFE_LEFT, &p), LP_OK);
        check_int("pulse strafe L channel", p.channel,
                  LP_MOVEMENT_PULSE_STRAFE);
        check_int("pulse strafe L dir", p.dir, 1);
        check_status("pulse strafe R", lp_movement_pulse_for_action(
                         LP_WORLD_STRAFE_RIGHT, &p), LP_OK);
        check_int("pulse strafe R dir", p.dir, -1);
        check_status("pulse turn L", lp_movement_pulse_for_action(
                         LP_WORLD_TURN_LEFT, &p), LP_OK);
        check_int("pulse turn L channel", p.channel,
                  LP_MOVEMENT_PULSE_TURN);
        check_int("pulse turn L dir", p.dir, 1);
        check_float("pulse turn L orbit", p.orbit_step_rad, 0.08f);
        check_status("pulse turn R", lp_movement_pulse_for_action(
                         LP_WORLD_TURN_RIGHT, &p), LP_OK);
        check_int("pulse turn R dir", p.dir, -1);
        check_float("pulse turn R orbit", p.orbit_step_rad, 0.08f);
        check_status("pulse jump", lp_movement_pulse_for_action(
                         LP_WORLD_JUMP_FLY_UP, &p), LP_OK);
        check_int("pulse jump channel", p.channel,
                  LP_MOVEMENT_PULSE_VERTICAL);
        check_int("pulse jump dir", p.dir, 1);
        check_float("pulse jump orbit 0", p.orbit_step_rad, 0.0f);
        check_status("pulse crouch", lp_movement_pulse_for_action(
                         LP_WORLD_CROUCH_FLY_DOWN, &p), LP_OK);
        check_int("pulse crouch dir", p.dir, -1);
        check_int("pulse crouch ms", p.duration_ms, 160);
        check_status("pulse toggle fly not a pulse",
                     lp_movement_pulse_for_action(LP_WORLD_TOGGLE_FLY,
                                                  &p),
                     LP_INVALID_ARGUMENT);
        check_status("pulse toggle run not a pulse",
                     lp_movement_pulse_for_action(LP_WORLD_TOGGLE_RUN,
                                                  &p),
                     LP_INVALID_ARGUMENT);
        check_status("pulse count not a pulse",
                     lp_movement_pulse_for_action(
                         LP_WORLD_ACTION_COUNT, &p),
                     LP_INVALID_ARGUMENT);
        check_status("pulse NULL out",
                     lp_movement_pulse_for_action(
                         LP_WORLD_MOVE_FORWARD, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* DPad hold gate (W4). */
    check_int("dpad 219ms fires", lp_dpad_click_suppressed(1000, 1219),
              0);
    check_int("dpad 220ms suppressed",
              lp_dpad_click_suppressed(1000, 1220), 1);
    check_int("dpad 500ms suppressed",
              lp_dpad_click_suppressed(1000, 1500), 1);
    check_int("dpad no start fires", lp_dpad_click_suppressed(0, 1220),
              0);
    check_int("dpad negative start fires",
              lp_dpad_click_suppressed(-5, 1220), 0);
    check_int("dpad click before start fires",
              lp_dpad_click_suppressed(1000, 900), 0);
    check_int("dpad duration 220",
              lp_dpad_press_duration(1000, 1220), 220);
    check_int("dpad duration no start",
              lp_dpad_press_duration(0, 1220), 0);

    /* Viewport focus gate (W3). */
    check_int("focus all clear",
              lp_viewport_focus_should_request(1, 0, 0, 0), 1);
    check_int("focus invisible",
              lp_viewport_focus_should_request(0, 0, 0, 0), 0);
    check_int("focus overlay open",
              lp_viewport_focus_should_request(1, 1, 0, 0), 0);
    check_int("focus text input",
              lp_viewport_focus_should_request(1, 0, 1, 0), 0);
    check_int("focus hud focused",
              lp_viewport_focus_should_request(1, 0, 0, 1), 0);
    check_int("focus all blocked",
              lp_viewport_focus_should_request(0, 1, 1, 1), 0);

    /* Counted session verbs — all fail honestly as NOT_LINKED. */
    {
        const LpMovementInput good = input(1, 0, 0, 0, 0, 0, 1);
        const LpMovementInput bad_fwd = input(2, 0, 0, 0, 0, 0, 1);
        const LpMovementInput bad_strafe = input(0, -2, 0, 0, 0, 0, 1);
        const LpMovementInput bad_turn = input(0, 0, 0, 2, 0, 0, 1);
        const LpMovementInput bad_fly = input(0, 0, 0, 0, 2, 0, 1);
        const LpMovementInput bad_fast = input(0, 0, 0, 0, 0, 0, 2);
        check_status("dispatch NULL",
                     lp_movement_dispatch(nullptr, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch fwd 2",
                     lp_movement_dispatch(&bad_fwd, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch strafe -2",
                     lp_movement_dispatch(&bad_strafe, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch turn 2",
                     lp_movement_dispatch(&bad_turn, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch fly 2",
                     lp_movement_dispatch(&bad_fly, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch fast 2",
                     lp_movement_dispatch(&bad_fast, 0.0f, 0),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch from_autopilot 1",
                     lp_movement_dispatch(&good, 0.0f, 1),
                     LP_INVALID_ARGUMENT);
        check_status("dispatch valid NOT_LINKED",
                     lp_movement_dispatch(&good, 0.5f, 0),
                     LP_NOT_LINKED);
        check_status("dispatch valid negative yaw NOT_LINKED",
                     lp_movement_dispatch(&good, -1.2f, 0),
                     LP_NOT_LINKED);
        check_status("pulse fwd NOT_LINKED",
                     lp_movement_pulse(LP_WORLD_MOVE_FORWARD),
                     LP_NOT_LINKED);
        check_status("pulse turn L NOT_LINKED",
                     lp_movement_pulse(LP_WORLD_TURN_LEFT),
                     LP_NOT_LINKED);
        check_status("pulse toggle fly",
                     lp_movement_pulse(LP_WORLD_TOGGLE_FLY),
                     LP_INVALID_ARGUMENT);
        check_status("pulse count",
                     lp_movement_pulse(LP_WORLD_ACTION_COUNT),
                     LP_INVALID_ARGUMENT);
        check_status("release key NOT_LINKED",
                     lp_movement_release_holding_key(87),
                     LP_NOT_LINKED);
        check_status("focus 0 NOT_LINKED",
                     lp_viewport_request_focus(0), LP_NOT_LINKED);
        check_status("focus 1 NOT_LINKED",
                     lp_viewport_request_focus(1), LP_NOT_LINKED);
        check_status("focus 2",
                     lp_viewport_request_focus(2), LP_INVALID_ARGUMENT);
        LpMovementAutoPilotState ap;
        check_status("autopilot NULL",
                     lp_movement_autopilot_state(nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("autopilot NOT_LINKED",
                     lp_movement_autopilot_state(&ap), LP_NOT_LINKED);
        LpLocomotionState loco;
        check_status("locomotion NULL",
                     lp_movement_locomotion_snapshot(nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("locomotion NOT_LINKED",
                     lp_movement_locomotion_snapshot(&loco),
                     LP_NOT_LINKED);
    }

    std::printf("worldscreen_dispatch: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
