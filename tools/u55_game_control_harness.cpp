/*
 * u55_game_control_harness — non-Qt check of the linkpoint-base C ABI
 * game-controller / joystick surface (U-55, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_game_control_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. Against the stub every session call must
 * report base_not_linked (LP_NOT_LINKED; the int getters return
 * -1) — that is the expected result and proves the header, the
 * request shapes and the link all work. The nine pure helpers are
 * computed for real by the stub, and the harness pins them against
 * the core's own test vectors (GameControlTest, base a87bd38f):
 * the calibration table (dead zone 2048, offset, multiplier,
 * clamps), the trigger fan-out/merge pair, the run hysteresis
 * (0.9 engage / 0.7 release), and the verbatim default mode
 * mappings (Avatar / Mouselook / Cursor / Flycam / Captive).
 * The state getters fill the defined empty form — mode AVATAR,
 * all zeros — and the harness checks those fills match while
 * insisting the return code is failure, so a caller that ignored
 * rc would still show an empty state — but no caller may treat
 * them as live values. The three SHELL-LOCAL rumble functions
 * return LP_NOT_LINKED with no gamepad device in this VM, and
 * the toggles getter echoes the shell default (all OFF, opt-in).
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/): the grid's feature map lacks
 * GameControlEnabled, so the gate reads false, no GameControlData
 * is ever sent, and a controller feed moves the avatar through
 * AgentUpdate flags only — the caps-absent leg, exactly as the
 * core's live leg proved it.
 *
 * Deliberately NOT probed here: no GameControlData send symbol
 * (the session's maybeSendGameControlData is private — the shell
 * drives sends through feed/mode/cursor verbs); no poll-send
 * symbol (the deadline is the engine's); no wire packing (the
 * 38-byte empty body is core-internal — the harness cannot see
 * the packet through this ABI); no LEAP/camera symbol (turn/look
 * amplitudes ride on LpGameControlActions; bodyYaw is not
 * integrated from yaw amplitude, F55.4); no LSL game_control
 * event (server-side); no GameControlInput High 32 send
 * (deprecated, never sent); no rumble strength/duration (unpinned
 * — one brief pulse per trigger until a device needs more).
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* A valid canonical UUID (the core live leg's agent id shape). */
static const char* kTargetId = "00000000-000b-0000-0000-000000000016";

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* The constants are the core's own, verbatim. */
    check("axis count is 6", LP_GAME_CONTROL_AXIS_COUNT == 6);
    check("button count is 32", LP_GAME_CONTROL_BUTTON_COUNT == 32);
    check("max axis value is 32767",
          LP_GAME_CONTROL_MAX_AXIS_VALUE == 32767);
    check("min axis value is -32768",
          LP_GAME_CONTROL_MIN_AXIS_VALUE == -32768);
    check("axis threshold is 4096",
          LP_GAME_CONTROL_AXIS_THRESHOLD == 4096);
    check("default dead zone is 2048",
          LP_GAME_CONTROL_DEFAULT_DEAD_ZONE == 2048);
    check("max dead zone is 16384",
          LP_GAME_CONTROL_MAX_DEAD_ZONE == 16384);
    check("max axis offset is 16384",
          LP_GAME_CONTROL_MAX_AXIS_OFFSET == 16384);
    check("run engage fraction is 0.9",
          LP_GAME_CONTROL_RUN_ENGAGE_FRACTION == 0.9f);
    check("run release fraction is 0.7",
          LP_GAME_CONTROL_RUN_RELEASE_FRACTION == 0.7f);
    check("default server frame rate is 45 Hz",
          LP_GAME_CONTROL_DEFAULT_SERVER_FRAME_RATE_HZ == 45.0f);
    check("min server frame rate is 1 Hz",
          LP_GAME_CONTROL_MIN_SERVER_FRAME_RATE_HZ == 1.0f);
    check("first resend period is 100 ms",
          LP_GAME_CONTROL_FIRST_RESEND_PERIOD_MS == 100L);
    check("resend expansion rate is 4",
          LP_GAME_CONTROL_RESEND_EXPANSION_RATE == 4L);
    check("GameControlData is High 33",
          LP_MSG_GAME_CONTROL_DATA_HIGH == 33);
    check("AgentRequestSit is High 6",
          LP_MSG_AGENT_REQUEST_SIT_HIGH == 6);
    check("GameControlInput (deprecated) is High 32",
          LP_MSG_GAME_CONTROL_INPUT_HIGH == 32);

    /* The 32-bit AgentControl table (GameControlTest:
     * agentControlTableIsComplete), verbatim from
     * indra_constants.h:290-357. */
    check("AT_POS is 0x1", LP_AGENT_CONTROL_AT_POS == 0x1L);
    check("AT_NEG is 0x2", LP_AGENT_CONTROL_AT_NEG == 0x2L);
    check("PITCH_POS is 0x40",
          LP_AGENT_CONTROL_PITCH_POS == 0x40L);
    check("PITCH_NEG is 0x80",
          LP_AGENT_CONTROL_PITCH_NEG == 0x80L);
    check("YAW_POS is 0x100", LP_AGENT_CONTROL_YAW_POS == 0x100L);
    check("YAW_NEG is 0x200", LP_AGENT_CONTROL_YAW_NEG == 0x200L);
    check("FAST_AT is 0x400", LP_AGENT_CONTROL_FAST_AT == 0x400L);
    check("STOP is 0x4000", LP_AGENT_CONTROL_STOP == 0x4000L);
    check("STAND_UP is 0x10000",
          LP_AGENT_CONTROL_STAND_UP == 0x10000L);
    check("SIT_ON_GROUND is 0x20000",
          LP_AGENT_CONTROL_SIT_ON_GROUND == 0x20000L);
    check("MOUSELOOK is 0x40000",
          LP_AGENT_CONTROL_MOUSELOOK == 0x40000L);
    check("NUDGE_AT_POS is 0x80000 (bit 19, not ALWAYS_RUN)",
          LP_AGENT_CONTROL_NUDGE_AT_POS == 0x80000L);
    check("TURN_LEFT is 0x2000000",
          LP_AGENT_CONTROL_TURN_LEFT == 0x2000000L);
    check("TURN_RIGHT is 0x4000000",
          LP_AGENT_CONTROL_TURN_RIGHT == 0x4000000L);
    check("LBUTTON_DOWN is 0x10000000",
          LP_AGENT_CONTROL_LBUTTON_DOWN == 0x10000000L);
    check("LBUTTON_UP is 0x20000000",
          LP_AGENT_CONTROL_LBUTTON_UP == 0x20000000L);
    check("ML_LBUTTON_DOWN is 0x40000000",
          LP_AGENT_CONTROL_ML_LBUTTON_DOWN == 0x40000000L);
    check("ML_LBUTTON_UP is 0x80000000",
          LP_AGENT_CONTROL_ML_LBUTTON_UP == 0x80000000L);
#ifdef LP_AGENT_CONTROL_ALWAYS_RUN
    check("ALWAYS_RUN is not defined (deleted, F295.1)", 0);
#else
    check("ALWAYS_RUN is not defined (deleted, F295.1)", 1);
#endif

    /* Modes: wire values + semantic slot counts
     * (numSemanticAxesForMode). */
    check("Avatar wire is 0",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_AVATAR) == 0);
    check("Mouselook wire is 1",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_MOUSELOOK) == 1);
    check("Flycam wire is 2",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_FLYCAM) == 2);
    check("Captive wire is 3",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_CAPTIVE) == 3);
    check("Cursor wire is 4",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_CURSOR) == 4);
    check("NONE has no wire value",
          lp_game_control_mode_wire(
              LP_GAME_CONTROL_MODE_NONE) == -1);
    check("Avatar has 5 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_AVATAR) == 5);
    check("Mouselook has 5 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_MOUSELOOK) == 5);
    check("Captive has 5 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_CAPTIVE) == 5);
    check("Flycam has 7 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_FLYCAM) == 7);
    check("Cursor has 6 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_CURSOR) == 6);
    check("NONE has 0 semantic axes",
          lp_game_control_num_semantic_axes(
              LP_GAME_CONTROL_MODE_NONE) == 0);
    check("unknown mode has -1 semantic axes",
          lp_game_control_num_semantic_axes(99) == -1);

    /* Canonical axes, buttons, semantic slots, misc bits. */
    check("LEFT_X is 0",
          LP_GAME_CONTROL_AXIS_LEFT_X == 0);
    check("LEFT_Y is 1",
          LP_GAME_CONTROL_AXIS_LEFT_Y == 1);
    check("RIGHT_X is 2",
          LP_GAME_CONTROL_AXIS_RIGHT_X == 2);
    check("RIGHT_Y is 3",
          LP_GAME_CONTROL_AXIS_RIGHT_Y == 3);
    check("LEFT_TRIGGER is 4",
          LP_GAME_CONTROL_AXIS_LEFT_TRIGGER == 4);
    check("RIGHT_TRIGGER is 5",
          LP_GAME_CONTROL_AXIS_RIGHT_TRIGGER == 5);
    check("SOUTH is 0", LP_GAME_CONTROL_BUTTON_SOUTH == 0);
    check("EAST is 1", LP_GAME_CONTROL_BUTTON_EAST == 1);
    check("WEST is 2", LP_GAME_CONTROL_BUTTON_WEST == 2);
    check("NORTH is 3", LP_GAME_CONTROL_BUTTON_NORTH == 3);
    check("SELECT is 4", LP_GAME_CONTROL_BUTTON_SELECT == 4);
    check("HOME is 5", LP_GAME_CONTROL_BUTTON_HOME == 5);
    check("START is 6", LP_GAME_CONTROL_BUTTON_START == 6);
    check("LEFT_STICK is 7",
          LP_GAME_CONTROL_BUTTON_LEFT_STICK == 7);
    check("RIGHT_STICK is 8",
          LP_GAME_CONTROL_BUTTON_RIGHT_STICK == 8);
    check("LEFT_SHOULDER is 9",
          LP_GAME_CONTROL_BUTTON_LEFT_SHOULDER == 9);
    check("RIGHT_SHOULDER is 10",
          LP_GAME_CONTROL_BUTTON_RIGHT_SHOULDER == 10);
    check("DPAD_UP is 11", LP_GAME_CONTROL_BUTTON_DPAD_UP == 11);
    check("DPAD_DOWN is 12",
          LP_GAME_CONTROL_BUTTON_DPAD_DOWN == 12);
    check("DPAD_LEFT is 13",
          LP_GAME_CONTROL_BUTTON_DPAD_LEFT == 13);
    check("DPAD_RIGHT is 14",
          LP_GAME_CONTROL_BUTTON_DPAD_RIGHT == 14);
    check("MISC1 is 15", LP_GAME_CONTROL_BUTTON_MISC1 == 15);
    check("PADDLE1 is 16", LP_GAME_CONTROL_BUTTON_PADDLE1 == 16);
    check("TOUCHPAD is 20", LP_GAME_CONTROL_BUTTON_TOUCHPAD == 20);
    check("BUTTON_31 is 31",
          LP_GAME_CONTROL_BUTTON_31 == 31);
    check("semantic STRAFE is 0",
          LP_GAME_CONTROL_SEMANTIC_STRAFE == 0);
    check("semantic ADVANCE is 1",
          LP_GAME_CONTROL_SEMANTIC_ADVANCE == 1);
    check("semantic TURN is 2",
          LP_GAME_CONTROL_SEMANTIC_TURN == 2);
    check("semantic LOOK is 3",
          LP_GAME_CONTROL_SEMANTIC_LOOK == 3);
    check("semantic RISE is 4",
          LP_GAME_CONTROL_SEMANTIC_RISE == 4);
    check("semantic TRUCK is 0",
          LP_GAME_CONTROL_SEMANTIC_TRUCK == 0);
    check("semantic DOLLY is 1",
          LP_GAME_CONTROL_SEMANTIC_DOLLY == 1);
    check("semantic PAN is 2",
          LP_GAME_CONTROL_SEMANTIC_PAN == 2);
    check("semantic TILT is 3",
          LP_GAME_CONTROL_SEMANTIC_TILT == 3);
    check("semantic BOOM is 4",
          LP_GAME_CONTROL_SEMANTIC_BOOM == 4);
    check("semantic ROLL is 5",
          LP_GAME_CONTROL_SEMANTIC_ROLL == 5);
    check("semantic ZOOM is 6",
          LP_GAME_CONTROL_SEMANTIC_ZOOM == 6);
    check("semantic CURSOR_DX is 0",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_DX == 0);
    check("semantic CURSOR_DY is 1",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_DY == 1);
    check("semantic CURSOR_PX is 2",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_PX == 2);
    check("semantic CURSOR_PY is 3",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_PY == 3);
    check("semantic CURSOR_NX is 4",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_NX == 4);
    check("semantic CURSOR_NY is 5",
          LP_GAME_CONTROL_SEMANTIC_CURSOR_NY == 5);
    check("misc TOGGLE_FLY is 1",
          LP_GAME_CONTROL_MISC_TOGGLE_FLY == 1);
    check("misc TOGGLE_SIT is 2",
          LP_GAME_CONTROL_MISC_TOGGLE_SIT == 2);
    check("misc TOGGLE_SPEAK is 4",
          LP_GAME_CONTROL_MISC_TOGGLE_SPEAK == 4);
    check("misc TOGGLE_FLYCAM is 8",
          LP_GAME_CONTROL_MISC_TOGGLE_FLYCAM == 8);
    check("misc TOGGLE_MOUSELOOK is 16",
          LP_GAME_CONTROL_MISC_TOGGLE_MOUSELOOK == 16);
    check("misc TOGGLE_MOUSE_CURSOR is 32",
          LP_GAME_CONTROL_MISC_TOGGLE_MOUSE_CURSOR == 32);
    check("misc ESCAPE is 64",
          LP_GAME_CONTROL_MISC_ESCAPE == 64);
    check("mouse LEFT is 1",
          LP_GAME_CONTROL_MOUSE_BUTTON_LEFT == 1);
    check("mouse RIGHT is 2",
          LP_GAME_CONTROL_MOUSE_BUTTON_RIGHT == 2);
    check("flycam misc UNROLL is 1",
          LP_GAME_CONTROL_FLYCAM_MISC_UNROLL == 1);
    check("flycam misc ESCAPE is 2",
          LP_GAME_CONTROL_FLYCAM_MISC_ESCAPE == 2);
    check("flycam modifier ORBIT is 1",
          LP_GAME_CONTROL_FLYCAM_MODIFIER_ORBIT == 1);

    /* Calibration (GameControlTest:
     * calibrationDeadZoneMultiplierOffset). */
    LpGameControlAxisOptions def = {1, 2048, 0};
    check("calibrate(1000) is 0 inside the dead zone",
          lp_game_control_calibrate(&def, 1000) == 0);
    check("calibrate(2047) is 0 at the dead-zone edge",
          lp_game_control_calibrate(&def, 2047) == 0);
    check("calibrate(2048) is 2048 at the dead-zone edge",
          lp_game_control_calibrate(&def, 2048) == 2048);
    check("calibrate(3000) is 3000",
          lp_game_control_calibrate(&def, 3000) == 3000);
    check("calibrate(-3000) is -3000",
          lp_game_control_calibrate(&def, -3000) == -3000);
    LpGameControlAxisOptions off = {1, 2048, 1000};
    check("calibrate offset 1000 + raw 1000 is 0",
          lp_game_control_calibrate(&off, 1000) == 0);
    check("calibrate offset 1000 + raw 2000 is 3000",
          lp_game_control_calibrate(&off, 2000) == 3000);
    LpGameControlAxisOptions inv = {-1, 2048, 0};
    check("calibrate multiplier -1 inverts",
          lp_game_control_calibrate(&inv, 5000) == -5000);
    LpGameControlAxisOptions dbl = {2, 2048, 0};
    check("calibrate multiplier 2 clamps at 32767",
          lp_game_control_calibrate(&dbl, 32767) == 32767);
    check("calibrate multiplier 2 clamps at -32768",
          lp_game_control_calibrate(&dbl, -32768) == -32768);
    LpGameControlAxisOptions zero = {1, 0, 0};
    check("calibrate dead zone 0 passes 1",
          lp_game_control_calibrate(&zero, 1) == 1);
    check("calibrate NULL options is 0",
          lp_game_control_calibrate(nullptr, 5000) == 0);

    /* Trigger fan-out / merge (GameControlTest:
     * triggerPairFanOutAndMerge). */
    int32_t lt = -1, rt = -1;
    LpStatus rc = lp_game_control_fan_out_trigger_pair(-20000, &lt, &rt);
    check("fan-out -20000 is (20000, 0)",
          rc == LP_OK && lt == 20000 && rt == 0);
    rc = lp_game_control_fan_out_trigger_pair(20000, &lt, &rt);
    check("fan-out 20000 is (0, 20000)",
          rc == LP_OK && lt == 0 && rt == 20000);
    rc = lp_game_control_fan_out_trigger_pair(0, &lt, &rt);
    check("fan-out 0 is (0, 0)",
          rc == LP_OK && lt == 0 && rt == 0);
    check("fan-out rejects NULL left",
          lp_game_control_fan_out_trigger_pair(100, nullptr, &rt) ==
              LP_INVALID_ARGUMENT);
    check("merge(10000, 25000) is 15000 (device routing)",
          lp_game_control_merge_triggers(10000, 25000) == 15000);
    check("merge(10000, 0) is -10000",
          lp_game_control_merge_triggers(10000, 0) == -10000);

    /* Run hysteresis (GameControlTest: runHysteresis). */
    check("run: 0 magnitude stays walking",
          lp_game_control_run_update(0, 0) == 0);
    check("run: 28000 (0.855) stays walking",
          lp_game_control_run_update(0, 28000) == 0);
    check("run: 31000 (0.946) engages",
          lp_game_control_run_update(0, 31000) == 1);
    check("run: 25000 (0.763) stays running",
          lp_game_control_run_update(1, 25000) == 1);
    check("run: 23000 (0.702) stays running",
          lp_game_control_run_update(1, 23000) == 1);
    check("run: 22000 (0.671) releases",
          lp_game_control_run_update(1, 22000) == 0);

    /* Default mode mappings, verbatim from the viewer
     * (GameControlTest: defaultMappingsMatchViewer).
     * Axis encoding: 0 = None, 1..6 = axis index + 1,
     * 7 = Triggers. */
    const int32_t av = LP_GAME_CONTROL_MODE_AVATAR;
    check("Avatar Strafe is LEFT_X",
          lp_game_control_default_axis(av, "Strafe left/right") == 1);
    check("Avatar Advance is LEFT_Y",
          lp_game_control_default_axis(av, "Advance forward/back") == 2);
    check("Avatar Turn is RIGHT_X",
          lp_game_control_default_axis(av, "Turn left/right") == 3);
    check("Avatar Look is RIGHT_Y",
          lp_game_control_default_axis(av, "Look up/down") == 4);
    check("Avatar Fly is Triggers",
          lp_game_control_default_axis(av, "Fly up/down") == 7);
    check("Avatar Zoom +/- is None",
          lp_game_control_default_axis(av, "Zoom +/-") == 0);
    check("Avatar Scroll +/- is None",
          lp_game_control_default_axis(av, "Scroll +/-") == 0);
    check("Avatar Jump is SOUTH",
          lp_game_control_default_button(av, "Jump") == 0);
    check("Avatar Crouch is EAST",
          lp_game_control_default_button(av, "Crouch") == 1);
    check("Avatar Toggle sit is WEST",
          lp_game_control_default_button(av, "Toggle sit") == 2);
    check("Avatar Toggle mouse cursor is SELECT",
          lp_game_control_default_button(av, "Toggle mouse cursor") == 4);
    check("Avatar Toggle speak is HOME",
          lp_game_control_default_button(av, "Toggle speak") == 5);
    check("Avatar Toggle mouselook is START",
          lp_game_control_default_button(av, "Toggle mouselook") == 6);
    check("Avatar Toggle flycam is RIGHT_STICK",
          lp_game_control_default_button(av, "Toggle flycam") == 8);
    check("Avatar Advance forward is DPAD_UP",
          lp_game_control_default_button(av, "Advance forward") == 11);
    check("Avatar Advance back is DPAD_DOWN",
          lp_game_control_default_button(av, "Advance back") == 12);
    check("Avatar Strafe left is DPAD_LEFT",
          lp_game_control_default_button(av, "Strafe left") == 13);
    check("Avatar Strafe right is DPAD_RIGHT",
          lp_game_control_default_button(av, "Strafe right") == 14);
    check("Avatar Scroll + is unbound",
          lp_game_control_default_button(av, "Scroll +") == -1);
    check("Avatar Scroll - is unbound",
          lp_game_control_default_button(av, "Scroll -") == -1);
    check("Avatar Strafe is inverted",
          lp_game_control_default_invert(av, "Strafe left/right") == 1);
    check("Avatar Advance is inverted",
          lp_game_control_default_invert(av, "Advance forward/back") == 1);
    check("Avatar Turn is inverted",
          lp_game_control_default_invert(av, "Turn left/right") == 1);
    check("Avatar Look is not inverted",
          lp_game_control_default_invert(av, "Look up/down") == 0);
    check("Avatar Jump is not inverted",
          lp_game_control_default_invert(av, "Jump") == 0);
    const int32_t cap = LP_GAME_CONTROL_MODE_CAPTIVE;
    check("Captive reuses Avatar Strafe (LEFT_X)",
          lp_game_control_default_axis(cap, "Strafe left/right") == 1);
    check("Captive reuses Avatar Jump (SOUTH)",
          lp_game_control_default_button(cap, "Jump") == 0);
    const int32_t ml = LP_GAME_CONTROL_MODE_MOUSELOOK;
    check("Mouselook click left is LEFT_SHOULDER",
          lp_game_control_default_button(ml, "Mouse click left") == 9);
    check("Mouselook click right is RIGHT_SHOULDER",
          lp_game_control_default_button(ml, "Mouse click right") == 10);
    check("Mouselook ESC is unbound",
          lp_game_control_default_button(ml, "ESC") == -1);
    const int32_t cur = LP_GAME_CONTROL_MODE_CURSOR;
    check("Cursor Mouse left/right is LEFT_X",
          lp_game_control_default_axis(cur, "Mouse left/right") == 1);
    check("Cursor Mouse up/down is LEFT_Y",
          lp_game_control_default_axis(cur, "Mouse up/down") == 2);
    check("Cursor Fly is Triggers",
          lp_game_control_default_axis(cur, "Fly up/down") == 7);
    const int32_t fc = LP_GAME_CONTROL_MODE_FLYCAM;
    check("Flycam Truck is LEFT_X",
          lp_game_control_default_axis(fc, "Truck left/right") == 1);
    check("Flycam Dolly is LEFT_Y",
          lp_game_control_default_axis(fc, "Dolly forward/back") == 2);
    check("Flycam Pan is RIGHT_X",
          lp_game_control_default_axis(fc, "Pan left/right") == 3);
    check("Flycam Tilt is RIGHT_Y",
          lp_game_control_default_axis(fc, "Tilt up/down") == 4);
    check("Flycam Boom is Triggers",
          lp_game_control_default_axis(fc, "Boom up/down") == 7);
    check("Flycam Roll is None",
          lp_game_control_default_axis(fc, "Roll CCW/CW") == 0);
    check("Flycam Zoom out is SOUTH",
          lp_game_control_default_button(fc, "Zoom out") == 0);
    check("Flycam Zoom in is NORTH",
          lp_game_control_default_button(fc, "Zoom in") == 3);
    check("Flycam Orbit is RIGHT_SHOULDER",
          lp_game_control_default_button(fc, "Orbit") == 10);
    check("Flycam Roll CCW is unbound (F55.2, code wins)",
          lp_game_control_default_button(fc, "Roll CCW") == -1);
    check("Flycam Roll CW is unbound (F55.2, code wins)",
          lp_game_control_default_button(fc, "Roll CW") == -1);
    check("Flycam Unroll is unbound",
          lp_game_control_default_button(fc, "Unroll") == -1);
    check("Flycam ESC is unbound",
          lp_game_control_default_button(fc, "ESC") == -1);
    check("Flycam Truck is inverted",
          lp_game_control_default_invert(fc, "Truck left/right") == 1);
    check("Flycam Dolly is inverted",
          lp_game_control_default_invert(fc, "Dolly forward/back") == 1);
    check("Flycam Pan is inverted",
          lp_game_control_default_invert(fc, "Pan left/right") == 1);
    check("Flycam Tilt is not inverted",
          lp_game_control_default_invert(fc, "Tilt up/down") == 0);
    check("unknown label axis is -1",
          lp_game_control_default_axis(av, "No such action") == -1);
    check("unknown label button is -1",
          lp_game_control_default_button(av, "No such action") == -1);
    check("unknown label invert is -1",
          lp_game_control_default_invert(av, "No such action") == -1);
    check("unknown mode axis is -1",
          lp_game_control_default_axis(99, "Jump") == -1);
    check("unknown mode button is -1",
          lp_game_control_default_button(99, "Jump") == -1);
    check("unknown mode invert is -1",
          lp_game_control_default_invert(99, "Jump") == -1);

    /* Session verbs — every one fails honestly vs the stub. */
    float axes[6] = {0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t south = 1u << LP_GAME_CONTROL_BUTTON_SOUTH;
    check("feed_input (stick up + SOUTH) fails honestly vs stub",
          lp_game_control_feed_input(axes, south) == LP_NOT_LINKED);
    check("feed_input rejects NULL axes",
          lp_game_control_feed_input(nullptr, 0) ==
              LP_INVALID_ARGUMENT);
    check("feed_keyboard (AT_POS | UP_POS) fails honestly vs stub",
          lp_game_control_feed_keyboard(
              (uint64_t)LP_AGENT_CONTROL_AT_POS |
                  (uint64_t)LP_AGENT_CONTROL_UP_POS,
              0) == LP_NOT_LINKED);
    check("feed_keyboard rejects is_running 2",
          lp_game_control_feed_keyboard(0, 2) ==
              LP_INVALID_ARGUMENT);
    check("set_mode(Avatar) fails honestly vs stub",
          lp_game_control_set_mode(
              LP_GAME_CONTROL_MODE_AVATAR) == LP_NOT_LINKED);
    check("set_mode(NONE) fails honestly vs stub",
          lp_game_control_set_mode(
              LP_GAME_CONTROL_MODE_NONE) == LP_NOT_LINKED);
    check("set_mode(99) is invalid",
          lp_game_control_set_mode(99) == LP_INVALID_ARGUMENT);
    check("mode getter is -1 vs stub (not linked)",
          lp_game_control_mode() == -1);
    check("gate getter is -1 vs stub (not linked)",
          lp_game_control_enabled() == -1);
    check("set_cursor_position fails honestly vs stub",
          lp_game_control_set_cursor_position(400, 300, 800, 600) ==
              LP_NOT_LINKED);
    check("set_cursor_position rejects a negative rect",
          lp_game_control_set_cursor_position(0, 0, -800, 600) ==
              LP_INVALID_ARGUMENT);
    check("set_cursor_buttons fails honestly vs stub",
          lp_game_control_set_cursor_buttons(1, 0) == LP_NOT_LINKED);
    check("set_cursor_buttons rejects button value 2",
          lp_game_control_set_cursor_buttons(2, 0) ==
              LP_INVALID_ARGUMENT);
    check("sit_on_ground fails honestly vs stub",
          lp_game_control_sit_on_ground() == LP_NOT_LINKED);
    check("stand_up fails honestly vs stub",
          lp_game_control_stand_up() == LP_NOT_LINKED);
    check("request_sit_on_object fails honestly vs stub",
          lp_game_control_request_sit_on_object(kTargetId,
                                                 nullptr) ==
              LP_NOT_LINKED);
    float off3[3] = {0.5f, 0.0f, 1.0f};
    check("request_sit_on_object with offset fails honestly",
          lp_game_control_request_sit_on_object(kTargetId, off3) ==
              LP_NOT_LINKED);
    check("request_sit_on_object rejects a bad id",
          lp_game_control_request_sit_on_object("not-a-uuid",
                                                 nullptr) ==
              LP_INVALID_ARGUMENT);
    check("request_sit_on_object rejects NULL id",
          lp_game_control_request_sit_on_object(nullptr, nullptr) ==
              LP_INVALID_ARGUMENT);

    LpGameControlServerState state = {};
    rc = lp_game_control_server_state(&state);
    std::printf("lp_game_control_server_state: rc=%d mode=%d "
                "axes[1]=%d semantic[1]=%d (expect rc 1, "
                "mode 0, all zeros)\n",
                (int)rc, (int)state.mode, (int)state.axes[1],
                (int)state.semantic_axes[1]);
    check("server_state rc is failure vs stub", rc != LP_OK);
    check("server_state echo mode is AVATAR",
          state.mode == LP_GAME_CONTROL_MODE_AVATAR);
    check("server_state echo axes are all zero",
          state.axes[0] == 0 && state.axes[1] == 0 &&
              state.axes[2] == 0 && state.axes[3] == 0 &&
              state.axes[4] == 0 && state.axes[5] == 0);
    check("server_state echo buttons are zero", state.buttons == 0);
    check("server_state echo semantic axes are all zero",
          state.semantic_axes[0] == 0 && state.semantic_axes[1] == 0 &&
              state.semantic_axes[2] == 0 && state.semantic_axes[3] == 0 &&
              state.semantic_axes[4] == 0 && state.semantic_axes[5] == 0 &&
              state.semantic_axes[6] == 0);
    check("server_state echo semantic buttons are zero",
          state.semantic_buttons == 0);
    check("server_state rejects NULL out",
          lp_game_control_server_state(nullptr) ==
              LP_INVALID_ARGUMENT);

    LpGameControlActions actions = {};
    rc = lp_game_control_actions(&actions);
    std::printf("lp_game_control_actions: rc=%d flags=0x%llx "
                "running=%d (expect rc 1, all zeros)\n",
                (int)rc,
                (unsigned long long)actions.control_flags,
                (int)actions.is_running);
    check("actions rc is failure vs stub", rc != LP_OK);
    check("actions echo control_flags are zero",
          actions.control_flags == 0);
    check("actions echo is_running is 0", actions.is_running == 0);
    check("actions echo amplitudes are zero",
          actions.yaw_amplitude == 0.0f &&
              actions.pitch_amplitude == 0.0f &&
              actions.mouse_dx == 0.0f &&
              actions.mouse_dy == 0.0f &&
              actions.zoom_amplitude == 0.0f &&
              actions.scroll_amplitude == 0.0f);
    check("actions echo flycam channels are zero",
          actions.flycam_channels[0] == 0.0f &&
              actions.flycam_channels[6] == 0.0f &&
              actions.flycam_orbit == 0);
    check("actions rejects NULL out",
          lp_game_control_actions(nullptr) == LP_INVALID_ARGUMENT);

    check("set_server_frame_rate(45) fails honestly vs stub",
          lp_game_control_set_server_frame_rate(45.0f) ==
              LP_NOT_LINKED);
    check("set_server_frame_rate(0) fails honestly vs stub "
          "(<= 0 restores the default in the core)",
          lp_game_control_set_server_frame_rate(0.0f) ==
              LP_NOT_LINKED);
    check("set_server_frame_rate(NaN) is invalid",
          lp_game_control_set_server_frame_rate(
              std::numeric_limits<float>::quiet_NaN()) ==
              LP_INVALID_ARGUMENT);
    check("set_send_to_server(1) fails honestly vs stub",
          lp_game_control_set_send_to_server(1) == LP_NOT_LINKED);
    check("set_send_to_server(0) fails honestly vs stub",
          lp_game_control_set_send_to_server(0) == LP_NOT_LINKED);
    check("set_send_to_server(2) is invalid",
          lp_game_control_set_send_to_server(2) ==
              LP_INVALID_ARGUMENT);
    check("send_to_server getter is -1 vs stub (not linked)",
          lp_game_control_send_to_server() == -1);
    check("clear fails honestly vs stub",
          lp_game_control_clear() == LP_NOT_LINKED);
    check("next_packet is -1 vs stub (not linked)",
          lp_game_control_next_packet() == -1);

    /* Rumble (Games extension, SHELL-LOCAL) — no gamepad
     * device in this VM, so every trigger fails honestly
     * and the toggles getter echoes the shell default. */
    check("rumble teleport fails honestly vs stub (no device)",
          lp_game_control_rumble_trigger(
              LP_GAME_CONTROL_RUMBLE_TELEPORT) == LP_NOT_LINKED);
    check("rumble IM arrival fails honestly vs stub (no device)",
          lp_game_control_rumble_trigger(
              LP_GAME_CONTROL_RUMBLE_IM_ARRIVAL) == LP_NOT_LINKED);
    check("rumble collision fails honestly vs stub (no device)",
          lp_game_control_rumble_trigger(
              LP_GAME_CONTROL_RUMBLE_COLLISION) == LP_NOT_LINKED);
    check("rumble rejects action 99",
          lp_game_control_rumble_trigger(99) ==
              LP_INVALID_ARGUMENT);
    LpGameControlRumbleSettings toggles = {1, 0, 1};
    check("rumble set_toggles fails honestly vs stub",
          lp_game_control_rumble_set_toggles(&toggles) ==
              LP_NOT_LINKED);
    LpGameControlRumbleSettings bad = {2, 0, 0};
    check("rumble set_toggles rejects toggle value 2",
          lp_game_control_rumble_set_toggles(&bad) ==
              LP_INVALID_ARGUMENT);
    check("rumble set_toggles rejects NULL",
          lp_game_control_rumble_set_toggles(nullptr) ==
              LP_INVALID_ARGUMENT);
    LpGameControlRumbleSettings got = {-1, -1, -1};
    rc = lp_game_control_rumble_toggles(&got);
    std::printf("lp_game_control_rumble_toggles: rc=%d "
                "teleport=%d im=%d collision=%d (expect rc 1, "
                "all OFF)\n",
                (int)rc, (int)got.teleport, (int)got.im_arrival,
                (int)got.collision);
    check("rumble toggles rc is failure vs stub", rc != LP_OK);
    check("rumble toggles echo the shell default (all OFF)",
          got.teleport == 0 && got.im_arrival == 0 &&
              got.collision == 0);
    check("rumble toggles rejects NULL out",
          lp_game_control_rumble_toggles(nullptr) ==
              LP_INVALID_ARGUMENT);

    std::printf("U-55 surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    if (failures != 0) {
        std::printf("u55_game_control_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("u55_game_control_harness: all stub checks passed\n");
    return 0;
}
