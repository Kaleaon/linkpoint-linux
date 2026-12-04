/*
 * world_hud_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-78 surface (Dec 2, 2026): World HUD accessibility
 * + input focus (Android remote main 8c719052f, Merge PR #17),
 * against the labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The pure helpers are computed for real by the stub,
 * transcribed function-for-function from the trunk blobs at
 * that merge — WorldInput.kt (branch commit 06b3d3e9),
 * HudRenderer.kt, WorldScreen.kt, ControlsSettingsScreen.kt,
 * WorldRenderer.kt, WorldSurfaceView.kt (new), and the
 * WorldInputTest.kt vectors — read at the merge, NEVER at
 * remote head 2a87598e (PR #10's merge left duplicate
 * `names`/`requestedNames` in ViewerSession.kt and the
 * trunk core does not compile there). Sections W1–W11 and
 * W13–W16 reproduce the trunk behaviour vector-for-vector
 * (spec S1–S18 / V1–V18 in mirror78-android-spec.md);
 * W12 + W17 pin that every session verb fails honestly as
 * LP_NOT_LINKED until the base exports the ABI.
 * Against the real linkpoint-base.so the same binary shape
 * exercises the real surface; the live legs are specified
 * in docs/WORLD-HUD-A11Y-PARAMETERS.md.
 *
 * Vectors reproduced from the trunk:
 * W3 defaults: W+Up forward, Shift+A strafe-left, Esc reset
 * camera, Ctrl+= zoom in, Space interact, Enter focus chat,
 * Ctrl+Alt+H zen HUD, Ctrl+F quick menu; gamepad A jump,
 * B crouch, X interact, Y fly, R1 mouselook, L1 voice mute,
 * Start quick menu, Select zen HUD, D-pad move, LT/RT zoom;
 * Sit/Stand unbound (mirror cycle 123: 738b1860 replaced
 * the old 11-entry default map with the 16-entry
 * SL_STANDARD preset — DPAD_DOWN sit/stand is struck).
 * W4 shapeAxis: raw 0 / at deadzone / 0.5 / -1 / 1 at dz 0.15
 * (0, 0, ~0.1696, -1, 1); W5 resolve: Shift+A -> STRAFE_LEFT
 * (exact-chord-first, before bare A -> TURN_LEFT), Ctrl+R ->
 * TOGGLE_RUN, unbound key -> -1, gamepad 96 -> JUMP_FLY_UP.
 * W6 conflicts: W conflicts with MOVE_FORWARD when probed
 * for MOVE_BACKWARD; withKeyBinding replaces it; dedup.
 * W7 serialize/parse round-trip + clamps (deadzone 0.01 ->
 * 0.02, sensitivity 9 -> 3.0, turnSpeed 0.1 -> 0.5).
 * W8 node labels: name+hover differ -> "Name: Hover
 * (Root, Link 2)"; hover only -> "Hover (HUD)"; name only
 * -> "Name (HUD)"; neither, single -> "Root Button
 * (Link 1)"; neither, multi -> "Root Button (Root,
 * Link 3)"; same name/hover (case-insensitive) -> hover
 * alone. W9 bounds: 10x10 rect at (100,100) in 800x600 ->
 * 48x48 centred (81,81) at the 48 dp floor; 100x100 rect
 * unchanged; rect at the left edge clamps to 0. W10 sort:
 * (top/24, left, -priority). W11 step constants 350 /
 * 0.28 / 1.4 / 500 ms / 24 px / HUD scale [0.4, 1.9] /
 * pan +/-1.5. W13 virtual ids: HUD 0x1_0000_0000|id vs
 * scene 0x2_0000_0000|id, full 32-bit local id, no mask
 * collision. W14 scene labels: named avatar at 12.3 m,
 * unnamed avatar fallback, named object with hover,
 * unnamed unscripted fallback. W15 tap rule: <=24 px
 * and <500 ms, or exploration waives duration only.
 * W16 HUD scale/offset clamps. W17 HUD hit priority
 * ([c79]): root idx 0 -> front_view_z alone, any child
 * prim idx > 0 -> front_view_z + 10.0, so child prims
 * outrank the root within a row and in hit resolution.
 * W12 also covers the scene-node + invalidate session
 * verbs failing honestly.
 *
 * Traps this harness pins (do not "fix" them): the resolve
 * order is declaration order with exact-chord-first (Shift+A
 * must never resolve to TURN_LEFT); a gamepad code of 0
 * never conflicts and never resolves; parse starts from
 * the defaults, so a partial file keeps defaults for the
 * lines it omits; deadzone/sensitivity/turnSpeed clamp,
 * they never reject; an empty k.ACTION line unbinds the
 * action; the node label suffix is "(Link 1)" only when
 * there is no name AND no hover text AND one placement;
 * the minimum target is ONE 48 dp floor for HUD and world
 * nodes alike (T1 — the trunk's 36 px HUD / 48 px scene
 * split is not copied); virtual ids use the full 32-bit
 * local id, never the trunk's 28-bit mask (T2); plain Tab
 * can never be bound to a world action (T13); touch
 * strafe is a recorded gap, not a D-pad feature (T3);
 * hit priority is NOT "link 1 first" — the cycle-78
 * reading was backwards ([c79]): non-root prims carry
 * +10 and outrank the root, front_view_z only breaks
 * ties among same-link prims.
 */

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    ++checks;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

static int float_near(float got, float want, float eps) {
    return std::fabs(got - want) <= eps;
}

static LpWorldKeyChord chord(int32_t code, int32_t shift = 0,
                             int32_t ctrl = 0, int32_t alt = 0) {
    LpWorldKeyChord c;
    c.key_code = code;
    c.shift = shift;
    c.ctrl = ctrl;
    c.alt = alt;
    return c;
}

static int chord_eq(const LpWorldKeyChord& a, const LpWorldKeyChord& b) {
    return a.key_code == b.key_code && a.shift == b.shift &&
           a.ctrl == b.ctrl && a.alt == b.alt;
}

int main() {
    char buf[4096];
    LpStatus rc;
    int32_t iv = -99;
    LpWorldInputConfig cfg;
    LpWorldInputConfig cfg2;

    std::printf("W1 action table (24 actions, categories, hold flags)\n");
    check("action count is 24",
          LP_WORLD_ACTION_COUNT == 24);
    rc = lp_world_action_label(LP_WORLD_MOVE_FORWARD, buf, sizeof(buf));
    check("MOVE_FORWARD label", rc == LP_OK && str_is(buf, "Move Forward"));
    rc = lp_world_action_label(LP_WORLD_TOGGLE_ZEN_HUD, buf, sizeof(buf));
    check("TOGGLE_ZEN_HUD label",
          rc == LP_OK && str_is(buf, "Hide / Show HUD"));
    rc = lp_world_action_label(LP_WORLD_OPEN_QUICK_MENU, buf, sizeof(buf));
    check("OPEN_QUICK_MENU label",
          rc == LP_OK && str_is(buf, "Open Quick Menu"));
    LpWorldActionCategory cat = LP_WORLD_CAT_MOVEMENT;
    rc = lp_world_action_category(LP_WORLD_ORBIT_UP, &cat);
    check("ORBIT_UP is CAMERA", rc == LP_OK && cat == LP_WORLD_CAT_CAMERA);
    rc = lp_world_action_category(LP_WORLD_SIT_OR_STAND, &cat);
    check("SIT_OR_STAND is INTERACTION",
          rc == LP_OK && cat == LP_WORLD_CAT_INTERACTION);
    rc = lp_world_action_category(LP_WORLD_FOCUS_CHAT, &cat);
    check("FOCUS_CHAT is INTERFACE",
          rc == LP_OK && cat == LP_WORLD_CAT_INTERFACE);
    rc = lp_world_action_is_hold(LP_WORLD_MOVE_FORWARD, &iv);
    check("MOVE_FORWARD is hold", rc == LP_OK && iv == 1);
    rc = lp_world_action_is_hold(LP_WORLD_ZOOM_IN, &iv);
    check("ZOOM_IN is hold", rc == LP_OK && iv == 1);
    rc = lp_world_action_is_hold(LP_WORLD_ORBIT_LEFT, &iv);
    check("ORBIT_LEFT is hold", rc == LP_OK && iv == 1);
    rc = lp_world_action_is_hold(LP_WORLD_TOGGLE_FLY, &iv);
    check("TOGGLE_FLY is one-shot", rc == LP_OK && iv == 0);
    rc = lp_world_action_is_hold(LP_WORLD_INTERACT_RETICLE, &iv);
    check("INTERACT_RETICLE is one-shot", rc == LP_OK && iv == 0);
    rc = lp_world_action_is_hold(LP_WORLD_FOCUS_CHAT, &iv);
    check("FOCUS_CHAT is one-shot", rc == LP_OK && iv == 0);
    rc = lp_world_action_label(
        static_cast<LpWorldAction>(LP_WORLD_ACTION_COUNT), buf, sizeof(buf));
    check("out-of-range action rejected", rc == LP_INVALID_ARGUMENT);
    /* Count hold vs one-shot across the table: 14 hold, 10 one-shot. */
    int holds = 0;
    for (int a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        int32_t h = 0;
        if (lp_world_action_is_hold(static_cast<LpWorldAction>(a), &h) == LP_OK && h) {
            ++holds;
        }
    }
    check("14 hold / 10 one-shot", holds == 14);

    std::printf("W2 chord label / serialize / parse\n");
    LpWorldKeyChord c = chord(LP_WORLD_KEY_W);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("W label", rc == LP_OK && str_is(buf, "W"));
    c = chord(LP_WORLD_KEY_A, 1);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("Shift+A label", rc == LP_OK && str_is(buf, "Shift+A"));
    c = chord(LP_WORLD_KEY_R, 0, 1);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("Ctrl+R label", rc == LP_OK && str_is(buf, "Ctrl+R"));
    c = chord(LP_WORLD_KEY_S, 1, 1);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("Ctrl+Shift+S label",
          rc == LP_OK && str_is(buf, "Ctrl+Shift+S"));
    c = chord(LP_WORLD_KEY_H, 0, 1, 1);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("Ctrl+Alt+H label",
          rc == LP_OK && str_is(buf, "Ctrl+Alt+H"));
    c = chord(LP_WORLD_KEY_UP, 0, 0, 1);
    rc = lp_world_chord_label(&c, buf, sizeof(buf));
    check("Alt+Up label", rc == LP_OK && str_is(buf, "Alt+Up"));
    rc = lp_world_key_label(LP_WORLD_KEY_PAGEDOWN, buf, sizeof(buf));
    check("PgDn label", rc == LP_OK && str_is(buf, "PgDn"));
    rc = lp_world_key_label(LP_WORLD_PAD_A, buf, sizeof(buf));
    check("Pad A label", rc == LP_OK && str_is(buf, "Pad A"));
    rc = lp_world_key_label(LP_WORLD_PAD_L1, buf, sizeof(buf));
    check("L1 / LB label", rc == LP_OK && str_is(buf, "L1 / LB"));
    rc = lp_world_key_label(LP_WORLD_KEY_ESCAPE, buf, sizeof(buf));
    check("Esc label", rc == LP_OK && str_is(buf, "Esc"));
    rc = lp_world_key_label(LP_WORLD_KEY_EQUAL, buf, sizeof(buf));
    check("= label", rc == LP_OK && str_is(buf, "="));
    c = chord(LP_WORLD_KEY_S, 1, 1);
    rc = lp_world_chord_serialize(&c, buf, sizeof(buf));
    check("serialize Ctrl+Shift+S",
          rc == LP_OK && str_is(buf, "83:1:1:0"));
    LpWorldKeyChord parsed;
    rc = lp_world_chord_parse("83:1:1:0", &parsed);
    check("parse 83:1:1:0 round-trips",
          rc == LP_OK && chord_eq(parsed, c));
    rc = lp_world_chord_parse("83:1:1", &parsed);
    check("parse rejects 3 fields", rc == LP_INVALID_ARGUMENT);
    rc = lp_world_chord_parse("83:2:0:0", &parsed);
    check("parse rejects flag 2", rc == LP_INVALID_ARGUMENT);
    rc = lp_world_chord_parse("xx:0:0:0", &parsed);
    check("parse rejects non-numeric code", rc == LP_INVALID_ARGUMENT);
    check("matches exact chord",
          lp_world_chord_matches(&c, LP_WORLD_KEY_S, 1, 1, 0) == 1);
    check("matches rejects missing shift",
          lp_world_chord_matches(&c, LP_WORLD_KEY_S, 0, 1, 0) == 0);
    check("matches rejects wrong code",
          lp_world_chord_matches(&c, LP_WORLD_KEY_A, 1, 1, 0) == 0);

    std::printf("W3 default config (Standard SL desktop keys)\n");
    rc = lp_world_input_config_defaults(&cfg);
    check("defaults load", rc == LP_OK);
    check("forward is W + Up",
          cfg.key_counts[LP_WORLD_MOVE_FORWARD] == 2 &&
          chord_eq(cfg.key_chords[LP_WORLD_MOVE_FORWARD][0],
                   chord(LP_WORLD_KEY_W)) &&
          chord_eq(cfg.key_chords[LP_WORLD_MOVE_FORWARD][1],
                   chord(LP_WORLD_KEY_UP)));
    check("strafe-left is Shift+A + Shift+Left",
          cfg.key_counts[LP_WORLD_STRAFE_LEFT] == 2 &&
          chord_eq(cfg.key_chords[LP_WORLD_STRAFE_LEFT][0],
                   chord(LP_WORLD_KEY_A, 1)) &&
          chord_eq(cfg.key_chords[LP_WORLD_STRAFE_LEFT][1],
                   chord(LP_WORLD_KEY_LEFT, 1)));
    check("reset camera is Esc",
          cfg.key_counts[LP_WORLD_RESET_CAMERA] == 1 &&
          chord_eq(cfg.key_chords[LP_WORLD_RESET_CAMERA][0],
                   chord(LP_WORLD_KEY_ESCAPE)));
    check("zoom in is Ctrl+=",
          chord_eq(cfg.key_chords[LP_WORLD_ZOOM_IN][0],
                   chord(LP_WORLD_KEY_EQUAL, 0, 1)));
    check("zoom out is Ctrl+-",
          chord_eq(cfg.key_chords[LP_WORLD_ZOOM_OUT][0],
                   chord(LP_WORLD_KEY_MINUS, 0, 1)));
    check("orbit up is Alt+Up",
          chord_eq(cfg.key_chords[LP_WORLD_ORBIT_UP][0],
                   chord(LP_WORLD_KEY_UP, 0, 0, 1)));
    check("interact is Space",
          chord_eq(cfg.key_chords[LP_WORLD_INTERACT_RETICLE][0],
                   chord(LP_WORLD_KEY_SPACE)));
    check("sit/stand is Ctrl+Shift+S",
          chord_eq(cfg.key_chords[LP_WORLD_SIT_OR_STAND][0],
                   chord(LP_WORLD_KEY_S, 1, 1)));
    check("voice mute is Alt+V",
          chord_eq(cfg.key_chords[LP_WORLD_TOGGLE_VOICE_MUTE][0],
                   chord(LP_WORLD_KEY_V, 0, 0, 1)));
    check("focus chat is Enter",
          chord_eq(cfg.key_chords[LP_WORLD_FOCUS_CHAT][0],
                   chord(LP_WORLD_KEY_RETURN)));
    check("zen HUD is Ctrl+Alt+H",
          chord_eq(cfg.key_chords[LP_WORLD_TOGGLE_ZEN_HUD][0],
                   chord(LP_WORLD_KEY_H, 0, 1, 1)));
    check("quick menu is Ctrl+F",
          chord_eq(cfg.key_chords[LP_WORLD_OPEN_QUICK_MENU][0],
                   chord(LP_WORLD_KEY_F, 0, 1)));
    check("fly toggle is F + Home",
          cfg.key_counts[LP_WORLD_TOGGLE_FLY] == 2 &&
          chord_eq(cfg.key_chords[LP_WORLD_TOGGLE_FLY][1],
                   chord(LP_WORLD_KEY_HOME)));
    check("gamepad A jump / B crouch / X interact / Y fly",
          cfg.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A &&
          cfg.gamepad[LP_WORLD_CROUCH_FLY_DOWN] == LP_WORLD_PAD_B &&
          cfg.gamepad[LP_WORLD_INTERACT_RETICLE] == LP_WORLD_PAD_X &&
          cfg.gamepad[LP_WORLD_TOGGLE_FLY] == LP_WORLD_PAD_Y);
    check("gamepad R1 mouselook / L1 voice mute / Start menu",
          cfg.gamepad[LP_WORLD_TOGGLE_MOUSELOOK] == LP_WORLD_PAD_R1 &&
          cfg.gamepad[LP_WORLD_TOGGLE_VOICE_MUTE] == LP_WORLD_PAD_L1 &&
          cfg.gamepad[LP_WORLD_OPEN_QUICK_MENU] == LP_WORLD_PAD_START);
    check("gamepad Select zen HUD; Sit/Stand unbound (SL_STANDARD)",
          cfg.gamepad[LP_WORLD_TOGGLE_ZEN_HUD] == LP_WORLD_PAD_SELECT &&
          cfg.gamepad[LP_WORLD_SIT_OR_STAND] == 0);
    check("gamepad D-pad moves + LT/RT zoom bound (SL_STANDARD)",
          cfg.gamepad[LP_WORLD_MOVE_FORWARD] == LP_WORLD_PAD_DPAD_UP &&
          cfg.gamepad[LP_WORLD_MOVE_BACKWARD] == LP_WORLD_PAD_DPAD_DOWN &&
          cfg.gamepad[LP_WORLD_TURN_LEFT] == LP_WORLD_PAD_DPAD_LEFT &&
          cfg.gamepad[LP_WORLD_TURN_RIGHT] == LP_WORLD_PAD_DPAD_RIGHT &&
          cfg.gamepad[LP_WORLD_ZOOM_IN] == LP_WORLD_PAD_R2 &&
          cfg.gamepad[LP_WORLD_ZOOM_OUT] == LP_WORLD_PAD_L2);
    check("gamepad unbound where the preset leaves it unbound",
          cfg.gamepad[LP_WORLD_ORBIT_UP] == 0 &&
          cfg.gamepad[LP_WORLD_STRAFE_LEFT] == 0 &&
          cfg.gamepad[LP_WORLD_FOCUS_CHAT] == 0);
    check("scalar defaults 0.15 / 1.0 / 2.1, both enabled",
          float_near(cfg.stick_deadzone, 0.15f, 0.001f) &&
          float_near(cfg.look_sensitivity, 1.0f, 0.001f) &&
          float_near(cfg.turn_speed_rad_per_sec, 2.1f, 0.001f) &&
          cfg.invert_look_y == 0 && cfg.invert_look_x == 0 &&
          cfg.keyboard_enabled == 1 && cfg.gamepad_enabled == 1);

    std::printf("W4 shapeAxis (radial deadzone + quadratic)\n");
    check("shapeAxis(0) == 0",
          float_near(lp_world_input_shape_axis(0.0f, 0.15f), 0.0f, 0.0001f));
    check("shapeAxis at deadzone == 0",
          float_near(lp_world_input_shape_axis(0.15f, 0.15f), 0.0f, 0.0001f));
    check("shapeAxis(0.5, 0.15) ~= 0.1696",
          float_near(lp_world_input_shape_axis(0.5f, 0.15f), 0.1696f, 0.001f));
    check("shapeAxis(1) == 1",
          float_near(lp_world_input_shape_axis(1.0f, 0.15f), 1.0f, 0.0001f));
    check("shapeAxis(-1) == -1",
          float_near(lp_world_input_shape_axis(-1.0f, 0.15f), -1.0f, 0.0001f));
    check("shapeAxis(-0.5) ~= -0.1696",
          float_near(lp_world_input_shape_axis(-0.5f, 0.15f), -0.1696f, 0.001f));
    check("shapeAxis(0.05) inside deadzone == 0",
          float_near(lp_world_input_shape_axis(0.05f, 0.15f), 0.0f, 0.0001f));

    std::printf("W5 resolve (exact-chord-first)\n");
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_A, 1, 0, 0, &iv);
    check("Shift+A resolves STRAFE_LEFT, not TURN_LEFT",
          rc == LP_OK && iv == LP_WORLD_STRAFE_LEFT);
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_A, 0, 0, 0, &iv);
    check("bare A resolves TURN_LEFT",
          rc == LP_OK && iv == LP_WORLD_TURN_LEFT);
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_R, 0, 1, 0, &iv);
    check("Ctrl+R resolves TOGGLE_RUN",
          rc == LP_OK && iv == LP_WORLD_TOGGLE_RUN);
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_R, 0, 0, 0, &iv);
    check("bare R resolves nothing",
          rc == LP_OK && iv == -1);
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_UP, 0, 0, 1, &iv);
    check("Alt+Up resolves ORBIT_UP",
          rc == LP_OK && iv == LP_WORLD_ORBIT_UP);
    rc = lp_world_input_resolve_keyboard(&cfg, LP_WORLD_KEY_UP, 0, 0, 0, &iv);
    check("bare Up resolves MOVE_FORWARD (secondary)",
          rc == LP_OK && iv == LP_WORLD_MOVE_FORWARD);
    rc = lp_world_input_resolve_gamepad(&cfg, LP_WORLD_PAD_A, &iv);
    check("Pad A resolves JUMP_FLY_UP",
          rc == LP_OK && iv == LP_WORLD_JUMP_FLY_UP);
    rc = lp_world_input_resolve_gamepad(&cfg, 0, &iv);
    check("button 0 never resolves",
          rc == LP_OK && iv == -1);
    rc = lp_world_input_resolve_gamepad(&cfg, LP_WORLD_PAD_L2, &iv);
    check("Pad L2 resolves ZOOM_OUT (SL_STANDARD)",
          rc == LP_OK && iv == LP_WORLD_ZOOM_OUT);

    std::printf("W6 conflicts + with_*_binding\n");
    c = chord(LP_WORLD_KEY_W);
    rc = lp_world_input_find_key_conflict(&cfg, LP_WORLD_MOVE_BACKWARD, &c, &iv);
    check("W conflicts with MOVE_FORWARD",
          rc == LP_OK && iv == LP_WORLD_MOVE_FORWARD);
    rc = lp_world_input_find_key_conflict(&cfg, LP_WORLD_MOVE_FORWARD, &c, &iv);
    check("own action is not a conflict",
          rc == LP_OK && iv == -1);
    rc = lp_world_input_find_gamepad_conflict(&cfg, LP_WORLD_TOGGLE_FLY,
                                             LP_WORLD_PAD_A, &iv);
    check("Pad A conflicts with JUMP_FLY_UP",
          rc == LP_OK && iv == LP_WORLD_JUMP_FLY_UP);
    rc = lp_world_input_find_gamepad_conflict(&cfg, LP_WORLD_TOGGLE_FLY, 0, &iv);
    check("button 0 never conflicts",
          rc == LP_OK && iv == -1);
    c = chord(LP_WORLD_KEY_W);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_MOVE_BACKWARD, &c,
                                         0, 1, &cfg2);
    check("rebind W to BACKWARD replaces FORWARD",
          rc == LP_OK &&
          chord_eq(cfg2.key_chords[LP_WORLD_MOVE_BACKWARD][0], c) &&
          cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 1 &&
          chord_eq(cfg2.key_chords[LP_WORLD_MOVE_FORWARD][0],
                   chord(LP_WORLD_KEY_UP)));
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_MOVE_FORWARD, nullptr,
                                         1, 1, &cfg2);
    check("removing secondary slot leaves W only",
          rc == LP_OK &&
          cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 1 &&
          chord_eq(cfg2.key_chords[LP_WORLD_MOVE_FORWARD][0],
                   chord(LP_WORLD_KEY_W)));
    c = chord(LP_WORLD_KEY_W);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_MOVE_FORWARD, &c,
                                         1, 1, &cfg2);
    check("binding a duplicate chord dedups to one slot",
          rc == LP_OK && cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 1);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_MOVE_FORWARD, &c,
                                         2, 1, &cfg2);
    check("slot 2 rejected", rc == LP_INVALID_ARGUMENT);
    rc = lp_world_input_with_gamepad_binding(&cfg, LP_WORLD_TOGGLE_FLY,
                                            LP_WORLD_PAD_A, 1, &cfg2);
    check("rebind Pad A to FLY clears JUMP",
          rc == LP_OK &&
          cfg2.gamepad[LP_WORLD_TOGGLE_FLY] == LP_WORLD_PAD_A &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == 0);
    rc = lp_world_input_with_gamepad_binding(&cfg, LP_WORLD_TOGGLE_FLY,
                                            LP_WORLD_PAD_A, 0, &cfg2);
    check("without replace, JUMP keeps Pad A",
          rc == LP_OK &&
          cfg2.gamepad[LP_WORLD_TOGGLE_FLY] == LP_WORLD_PAD_A &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A);
    c = chord(LP_WORLD_KEY_TAB);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_TOGGLE_FLY, &c,
                                         0, 1, &cfg2);
    check("plain Tab can never be bound (T13)",
          rc == LP_ILLEGAL_STATE);
    c = chord(LP_WORLD_KEY_TAB, 1);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_TOGGLE_FLY, &c,
                                         0, 1, &cfg2);
    check("Shift+Tab can never be bound (focus exit)",
          rc == LP_ILLEGAL_STATE);
    c = chord(LP_WORLD_KEY_TAB, 0, 1);
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_TOGGLE_FLY, &c,
                                         0, 1, &cfg2);
    check("Ctrl+Tab may be bound (not traversal)",
          rc == LP_OK &&
          chord_eq(cfg2.key_chords[LP_WORLD_TOGGLE_FLY][0], c));
    rc = lp_world_input_with_key_binding(&cfg, LP_WORLD_TOGGLE_FLY,
                                         nullptr, 0, 1, &cfg2);
    check("removing a binding with NULL chord is allowed",
          rc == LP_OK && cfg2.key_counts[LP_WORLD_TOGGLE_FLY] == 1);

    std::printf("W7 config serialize / parse round-trip + clamps\n");
    rc = lp_world_input_config_serialize(&cfg, buf, sizeof(buf));
    check("defaults serialize with v=2 header",
          rc == LP_OK && std::strncmp(buf, "v=2\n", 4) == 0);
    check("serialized leftStickMode line (v=2)",
          std::strstr(buf, "leftStickMode=SL_STRAFE\n") != nullptr);
    check("serialized deadzone line",
          std::strstr(buf, "deadzone=0.15\n") != nullptr);
    check("serialized k.MOVE_FORWARD line",
          std::strstr(buf, "k.MOVE_FORWARD=87:0:0:0,16777235:0:0:0\n") != nullptr);
    check("serialized g.JUMP_FLY_UP line",
          std::strstr(buf, "g.JUMP_FLY_UP=96\n") != nullptr);
    rc = lp_world_input_config_parse(buf, &cfg2);
    check("parse(serialized defaults) round-trips",
          rc == LP_OK &&
          cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 2 &&
          chord_eq(cfg2.key_chords[LP_WORLD_MOVE_FORWARD][0],
                   chord(LP_WORLD_KEY_W)) &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A &&
          cfg2.left_stick_mode == LP_LEFT_STICK_SL_STRAFE &&
          float_near(cfg2.stick_deadzone, 0.15f, 0.001f) &&
          float_near(cfg2.turn_speed_rad_per_sec, 2.1f, 0.001f));
    rc = lp_world_input_config_parse(nullptr, &cfg2);
    check("parse(NULL) returns defaults",
          rc == LP_OK &&
          cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 2 &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A);
    rc = lp_world_input_config_parse(
        "deadzone=0.01\nsensitivity=9.0\nturnSpeed=0.1\n"
        "invertY=true\nkb=false\n"
        "k.MOVE_FORWARD=\n"
        "g.TOGGLE_FLY=100\n"
        "k.BOGUS_ACTION=87:0:0:0\n",
        &cfg2);
    check("clamps: deadzone 0.01->0.02, sens 9->3.0, turn 0.1->0.5",
          rc == LP_OK &&
          float_near(cfg2.stick_deadzone, 0.02f, 0.001f) &&
          float_near(cfg2.look_sensitivity, 3.0f, 0.001f) &&
          float_near(cfg2.turn_speed_rad_per_sec, 0.5f, 0.001f));
    check("invertY/kb applied, empty k. line unbinds, g. applied",
          cfg2.invert_look_y == 1 && cfg2.keyboard_enabled == 0 &&
          cfg2.key_counts[LP_WORLD_MOVE_FORWARD] == 0 &&
          cfg2.gamepad[LP_WORLD_TOGGLE_FLY] == 100);
    check("partial file keeps defaults for omitted lines",
          cfg2.key_counts[LP_WORLD_MOVE_BACKWARD] == 2 &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A &&
          cfg2.invert_look_x == 0 && cfg2.gamepad_enabled == 1);
    LpWorldAxesState axes;
    std::memset(&axes, 0, sizeof(axes));
    check("zero axes have no motion",
          lp_world_axes_has_motion(&axes) == 0);
    axes.move_forward = 0.5f;
    check("0.5 forward has motion",
          lp_world_axes_has_motion(&axes) == 1);
    axes.move_forward = 0.005f;
    check("0.005 forward is below the 0.01 epsilon",
          lp_world_axes_has_motion(&axes) == 0);
    axes.move_forward = 0.0f;
    axes.zoom_delta = -0.02f;
    check("-0.02 zoom has motion",
          lp_world_axes_has_motion(&axes) == 1);

    std::printf("W8 HUD node labels\n");
    rc = lp_world_hud_node_label("Teleport Pad", "Touch to teleport",
                                 "HUD Top", 3, 2, buf, sizeof(buf));
    check("name + differing hover, multi-link",
          rc == LP_OK &&
          str_is(buf, "Teleport Pad: Touch to teleport (HUD Top, Link 2)"));
    rc = lp_world_hud_node_label(nullptr, "Touch to teleport",
                                 "HUD Top", 1, 1, buf, sizeof(buf));
    check("hover only, single link",
          rc == LP_OK && str_is(buf, "Touch to teleport (HUD)"));
    rc = lp_world_hud_node_label("Teleport Pad", nullptr,
                                 "HUD Top", 1, 1, buf, sizeof(buf));
    check("name only, single link",
          rc == LP_OK && str_is(buf, "Teleport Pad (HUD)"));
    rc = lp_world_hud_node_label(nullptr, nullptr,
                                 "HUD Top", 1, 1, buf, sizeof(buf));
    check("neither, single link",
          rc == LP_OK && str_is(buf, "HUD Top Button (Link 1)"));
    rc = lp_world_hud_node_label(nullptr, nullptr,
                                 "HUD Top", 4, 3, buf, sizeof(buf));
    check("neither, multi-link",
          rc == LP_OK && str_is(buf, "HUD Top Button (HUD Top, Link 3)"));
    rc = lp_world_hud_node_label("Teleport Pad", "teleport pad",
                                 "HUD Top", 1, 1, buf, sizeof(buf));
    check("same name/hover (case-insensitive) -> hover alone",
          rc == LP_OK && str_is(buf, "teleport pad (HUD)"));
    rc = lp_world_hud_node_label("  ", "   ",
                                 nullptr, 1, 1, buf, sizeof(buf));
    check("blank name/hover + null root -> HUD Button (Link 1)",
          rc == LP_OK && str_is(buf, "HUD Button (Link 1)"));

    std::printf("W9 HUD bounds expansion (48 dp minimum target)\n");
    int32_t l = -1, t = -1, r = -1, b = -1;
    rc = lp_world_hud_expand_bounds(100, 100, 110, 110, 48, 800, 600,
                                    &l, &t, &r, &b);
    check("10x10 rect expands to 48x48 around centre",
          rc == LP_OK && l == 81 && t == 81 && r == 129 && b == 129);
    rc = lp_world_hud_expand_bounds(100, 100, 200, 200, 48, 800, 600,
                                    &l, &t, &r, &b);
    check("100x100 rect unchanged",
          rc == LP_OK && l == 100 && t == 100 && r == 200 && b == 200);
    rc = lp_world_hud_expand_bounds(0, 300, 5, 305, 48, 800, 600,
                                    &l, &t, &r, &b);
    check("rect at left edge clamps to 0",
          rc == LP_OK && l == 0 && r == 48 && t == 279 && b == 327);
    rc = lp_world_hud_expand_bounds(790, 100, 795, 105, 48, 800, 600,
                                    &l, &t, &r, &b);
    check("rect at right edge clamps to view",
          rc == LP_OK && l == 752 && r == 800);
    rc = lp_world_hud_expand_bounds(10, 10, 12, 12, 48, 20, 20,
                                    &l, &t, &r, &b);
    check("tiny view: target larger than view clamps to view",
          rc == LP_OK && r - l == 20 && b - t == 20);
    rc = lp_world_hud_expand_bounds(0, 0, 10, 10, 48, 0, 600,
                                    &l, &t, &r, &b);
    check("degenerate view rejected", rc == LP_INVALID_ARGUMENT);

    std::printf("W10 HUD node sort (top/24, left, -priority)\n");
    LpWorldHudNode nodes[4];
    std::memset(nodes, 0, sizeof(nodes));
    nodes[0].top = 100; nodes[0].left = 50; nodes[0].hit_priority = 5.0f;
    nodes[1].top = 10;  nodes[1].left = 200; nodes[1].hit_priority = 1.0f;
    nodes[2].top = 30;  nodes[2].left = 10; nodes[2].hit_priority = 9.0f;
    nodes[3].top = 12;  nodes[3].left = 40; nodes[3].hit_priority = 3.0f;
    rc = lp_world_hud_nodes_sort(nodes, 4);
    check("sort order is top/24, then left, then -priority",
          rc == LP_OK &&
          nodes[0].top == 12 && nodes[1].top == 10 &&
          nodes[2].top == 30 && nodes[3].top == 100);
    /* Same top/24 row (top 10 vs 12 -> row 0): left breaks the tie. */
    nodes[0].top = 10; nodes[0].left = 200; nodes[0].hit_priority = 1.0f;
    nodes[1].top = 12; nodes[1].left = 40; nodes[1].hit_priority = 3.0f;
    rc = lp_world_hud_nodes_sort(nodes, 2);
    check("same row orders by left",
          rc == LP_OK && nodes[0].left == 40 && nodes[1].left == 200);
    nodes[0].top = 10; nodes[0].left = 40; nodes[0].hit_priority = 1.0f;
    nodes[1].top = 12; nodes[1].left = 40; nodes[1].hit_priority = 9.0f;
    rc = lp_world_hud_nodes_sort(nodes, 2);
    check("same row+left orders by -priority (front-most first)",
          rc == LP_OK && nodes[0].hit_priority == 9.0f);
    rc = lp_world_hud_nodes_sort(nullptr, 0);
    check("sort of zero nodes is ok", rc == LP_OK);
    rc = lp_world_hud_nodes_sort(nodes, -1);
    check("negative count rejected", rc == LP_INVALID_ARGUMENT);

    std::printf("W11 step constants\n");
    check("STEP_NUDGE_MS is 350", LP_WORLD_HUD_STEP_NUDGE_MS == 350);
    check("STEP_TURN_RAD is 0.28",
          float_near(LP_WORLD_HUD_STEP_TURN_RAD, 0.28f, 0.0001f));
    check("ZOOM_STEP_METERS is 1.4",
          float_near(LP_WORLD_HUD_ZOOM_STEP_METERS, 1.4f, 0.0001f));
    check("MIN_TARGET_DP is 48 (one floor, T1)",
          LP_WORLD_MIN_TARGET_DP == 48);
    check("MAX_HOVER_CHARS is 64", LP_WORLD_HUD_MAX_HOVER_CHARS == 64);
    check("SCENE_MAX_HOVER_CHARS is 48",
          LP_WORLD_SCENE_MAX_HOVER_CHARS == 48);
    check("ortho near/far 0.1/10.0",
          float_near(LP_WORLD_HUD_ORTHO_NEAR, 0.1f, 0.0001f) &&
          float_near(LP_WORLD_HUD_ORTHO_FAR, 10.0f, 0.0001f));
    check("hardware recency window 10000 ms", LP_WORLD_HARDWARE_MS == 10000);
    check("axes epsilon 0.01",
          float_near(LP_WORLD_AXES_EPSILON, 0.01f, 0.0001f));
    check("TAP_MAX_MS 500 / TAP_SLOP_PX 24",
          LP_WORLD_TAP_MAX_MS == 500 && LP_WORLD_TAP_SLOP_PX == 24);
    check("HUD scale [0.4, 1.9], step 0.15, pan +/-1.5",
          float_near(LP_WORLD_HUD_SCALE_MIN, 0.4f, 0.0001f) &&
          float_near(LP_WORLD_HUD_SCALE_MAX, 1.9f, 0.0001f) &&
          float_near(LP_WORLD_HUD_SCALE_STEP, 0.15f, 0.0001f) &&
          float_near(LP_WORLD_HUD_OFFSET_MAX, 1.5f, 0.0001f));
    check("camera distance [1.5, 80] m",
          float_near(LP_WORLD_CAMERA_DIST_MIN_M, 1.5f, 0.0001f) &&
          float_near(LP_WORLD_CAMERA_DIST_MAX_M, 80.0f, 0.0001f));
    check("orbit 0.006 yaw / 0.004 pitch per px, pitch [-0.2, 1.45]",
          float_near(LP_WORLD_ORBIT_YAW_PER_PX, 0.006f, 0.0001f) &&
          float_near(LP_WORLD_ORBIT_PITCH_PER_PX, 0.004f, 0.0001f) &&
          float_near(LP_WORLD_ORBIT_PITCH_MIN, -0.2f, 0.0001f) &&
          float_near(LP_WORLD_ORBIT_PITCH_MAX, 1.45f, 0.0001f));
    check("scene budgets: 20 nodes / 64 m / 1000 ms / 750 ms",
          LP_WORLD_MAX_SCENE_NODES == 20 &&
          float_near(LP_WORLD_MAX_SCENE_DISTANCE_M, 64.0f, 0.0001f) &&
          LP_WORLD_SCENE_RESELECT_MS == 1000 &&
          LP_WORLD_NODE_CACHE_TTL_MS == 750);
    check("viewport spoken name",
          str_is(LP_WORLD_VIEWPORT_NAME, "3D World Viewport"));

    std::printf("W12 session verbs fail honestly (base_not_linked)\n");
    LpWorldInputGates gates;
    LpWorldAxesState out_axes;
    int32_t consumed = -1;
    int32_t activated = -1;
    int32_t handled = -1;
    int32_t count = -1;
    LpWorldHudNode node;
    LpWorldCapturedInput captured;
    check("get_gates base_not_linked",
          lp_world_input_get_gates(&gates) == LP_NOT_LINKED);
    check("set_world_active base_not_linked",
          lp_world_input_set_world_active(1) == LP_NOT_LINKED);
    check("set_text_input_focused base_not_linked",
          lp_world_input_set_text_input_focused(1) == LP_NOT_LINKED);
    check("set_viewport_focused base_not_linked",
          lp_world_input_set_viewport_focused(1) == LP_NOT_LINKED);
    check("set_overlay_open base_not_linked",
          lp_world_input_set_overlay_open(1) == LP_NOT_LINKED);
    check("clear_held base_not_linked",
          lp_world_input_clear_held() == LP_NOT_LINKED);
    check("get_axes base_not_linked",
          lp_world_input_get_axes(&out_axes) == LP_NOT_LINKED);
    check("dispatch_key base_not_linked",
          lp_world_input_dispatch_key(LP_WORLD_KEY_W, 1, 0, 0, 0, 0,
                                      &consumed) == LP_NOT_LINKED);
    check("get_config base_not_linked",
          lp_world_input_get_config(&cfg2) == LP_NOT_LINKED);
    check("set_config base_not_linked",
          lp_world_input_set_config(&cfg) == LP_NOT_LINKED);
    check("capture_start base_not_linked",
          lp_world_input_capture_start() == LP_NOT_LINKED);
    check("capture_take base_not_linked",
          lp_world_input_capture_take(&captured) == LP_NOT_LINKED);
    check("capture_cancel base_not_linked",
          lp_world_input_capture_cancel() == LP_NOT_LINKED);
    check("capture_set_dialog_button_focused base_not_linked",
          lp_world_input_capture_set_dialog_button_focused(1) == LP_NOT_LINKED);
    check("hud_set_viewport base_not_linked",
          lp_world_hud_set_viewport(800, 600) == LP_NOT_LINKED);
    check("hud_virtual_nodes_count base_not_linked",
          lp_world_hud_virtual_nodes_count(&count) == LP_NOT_LINKED);
    check("hud_virtual_node_at base_not_linked",
          lp_world_hud_virtual_node_at(0, &node) == LP_NOT_LINKED);
    check("hud_activate_virtual_prim base_not_linked",
          lp_world_hud_activate_virtual_prim(1, 400.0f, 300.0f, 800, 600,
                                             &activated) == LP_NOT_LINKED);
    check("hud_on_tap base_not_linked",
          lp_world_hud_on_tap(400.0f, 300.0f, 800, 600,
                              &handled) == LP_NOT_LINKED);
    check("hud_invalidate_nodes base_not_linked",
          lp_world_hud_invalidate_nodes() == LP_NOT_LINKED);
    LpWorldSceneNode scene_node;
    check("scene_nodes_count base_not_linked",
          lp_world_scene_nodes_count(&count) == LP_NOT_LINKED);
    check("scene_node_at base_not_linked",
          lp_world_scene_node_at(0, &scene_node) == LP_NOT_LINKED);
    check("scene_activate_virtual_prim base_not_linked",
          lp_world_scene_activate_virtual_prim(1, 400.0f, 300.0f, 800, 600,
                                               &activated) == LP_NOT_LINKED);
    /* The stub never wrote through the out-pointers above. */
    check("stub left consumed untouched", consumed == -1);
    check("stub left activated untouched", activated == -1);
    check("stub left handled untouched", handled == -1);
    check("stub left count untouched", count == -1);

    std::printf("W13 virtual ids (collision-free, S2/T2)\n");
    int64_t vid = -1;
    int64_t svid = -1;
    rc = lp_world_hud_virtual_id(101, &vid);
    check("hudVirtualId(101) = 0x1_0000_0000|101",
          rc == LP_OK && vid == 0x100000065LL);
    rc = lp_world_scene_virtual_id(101, &svid);
    check("sceneVirtualId(101) = 0x2_0000_0000|101",
          rc == LP_OK && svid == 0x200000065LL);
    check("HUD and scene ids for the same object never collide",
          vid != svid);
    check("both ids are positive", vid > 0 && svid > 0);
    check("kind of HUD id is 0",
          lp_world_virtual_id_kind(vid) == 0);
    check("kind of scene id is 1",
          lp_world_virtual_id_kind(svid) == 1);
    check("kind of a bare local id is -1",
          lp_world_virtual_id_kind(101) == -1);
    check("local id round-trips out of a HUD id",
          lp_world_virtual_id_local(vid) == 101);
    check("local id round-trips out of a scene id",
          lp_world_virtual_id_local(svid) == 101);
    check("local id of a bare id is -1",
          lp_world_virtual_id_local(101) == -1);
    /* The trunk's 28-bit mask would collide these two; the
     * contract's full 32-bit local id must not. */
    int64_t big_hud = -1, big_hud2 = -1;
    rc = lp_world_hud_virtual_id(0x10000001LL, &big_hud);
    check("large local id 0x10000001 accepted",
          rc == LP_OK && big_hud == 0x110000001LL);
    rc = lp_world_hud_virtual_id(0x00000001LL, &big_hud2);
    check("0x10000001 and 0x00000001 give distinct HUD ids",
          rc == LP_OK && big_hud != big_hud2);
    rc = lp_world_hud_virtual_id(0x100000000LL, &vid);
    check("local id above 32 bits rejected",
          rc == LP_INVALID_ARGUMENT);
    rc = lp_world_hud_virtual_id(-1, &vid);
    check("negative local id rejected", rc == LP_INVALID_ARGUMENT);

    std::printf("W14 scene node labels (S4/V5)\n");
    char role[32];
    rc = lp_world_scene_node_label("Ari", nullptr, 1, 0, 12.3f, 42,
                                   buf, sizeof(buf), role, sizeof(role));
    check("named avatar at 12.3 m",
          rc == LP_OK &&
          str_is(buf, "Ari, Resident, 12.3 meters") &&
          str_is(role, "Resident"));
    rc = lp_world_scene_node_label(nullptr, nullptr, 1, 0, 5.0f, 77,
                                   buf, sizeof(buf), role, sizeof(role));
    check("unnamed avatar fallback",
          rc == LP_OK && str_is(buf, "Resident #77") &&
          str_is(role, "Resident"));
    rc = lp_world_scene_node_label("Teleport Pad", "Touch to teleport",
                                   0, 1, 3.0f, 101,
                                   buf, sizeof(buf), role, sizeof(role));
    check("named scripted object with hover",
          rc == LP_OK &&
          str_is(buf, "Teleport Pad: Touch to teleport, "
                       "Interactive object, 3.0 meters") &&
          str_is(role, "Interactive object"));
    rc = lp_world_scene_node_label("Signpost", nullptr, 0, 0, 20.0f, 55,
                                   buf, sizeof(buf), role, sizeof(role));
    check("named unscripted object is still Interactive",
          rc == LP_OK &&
          str_is(buf, "Signpost, Interactive object, 20.0 meters") &&
          str_is(role, "Interactive object"));
    rc = lp_world_scene_node_label(nullptr, nullptr, 0, 0, 8.5f, 99,
                                   buf, sizeof(buf), role, sizeof(role));
    check("unnamed unscripted prim fallback",
          rc == LP_OK &&
          str_is(buf, "Object #99, Object, 8.5 meters") &&
          str_is(role, "Object"));
    rc = lp_world_scene_node_label(nullptr, "Glow", 0, 0, 8.5f, 99,
                                   buf, sizeof(buf), role, sizeof(role));
    check("hover-only object is Interactive",
          rc == LP_OK &&
          str_is(buf, "Glow, Interactive object, 8.5 meters") &&
          str_is(role, "Interactive object"));

    std::printf("W15 tap rule (S10/T6)\n");
    check("travel 10 px, 200 ms -> tap",
          lp_world_touch_is_tap(10, 200, 0) == 1);
    check("travel 24 px, 499 ms -> tap (boundary)",
          lp_world_touch_is_tap(24, 499, 0) == 1);
    check("travel 25 px -> drag, not tap",
          lp_world_touch_is_tap(25, 100, 0) == 0);
    check("travel 10 px, 500 ms -> not a tap",
          lp_world_touch_is_tap(10, 500, 0) == 0);
    check("exploration waives duration (long press, no drag)",
          lp_world_touch_is_tap(10, 5000, 1) == 1);
    check("exploration does NOT waive the slop test",
          lp_world_touch_is_tap(25, 5000, 1) == 0);

    std::printf("W16 HUD geometry clamps (S18)\n");
    check("scale 2.5 clamps to 1.9",
          float_near(lp_world_hud_clamp_scale(2.5f), 1.9f, 0.0001f));
    check("scale 0.1 clamps to 0.4",
          float_near(lp_world_hud_clamp_scale(0.1f), 0.4f, 0.0001f));
    check("scale 1.0 passes through",
          float_near(lp_world_hud_clamp_scale(1.0f), 1.0f, 0.0001f));
    check("scale +0.15 step from 1.9 stays 1.9",
          float_near(lp_world_hud_clamp_scale(1.9f + 0.15f), 1.9f, 0.0001f));
    check("offset 2.0 clamps to 1.5",
          float_near(lp_world_hud_clamp_offset(2.0f), 1.5f, 0.0001f));
    check("offset -2.0 clamps to -1.5",
          float_near(lp_world_hud_clamp_offset(-2.0f), -1.5f, 0.0001f));
    check("offset 0.5 passes through",
          float_near(lp_world_hud_clamp_offset(0.5f), 0.5f, 0.0001f));

    std::printf("W17 HUD hit priority (+10 non-root rule, [c79])\n");
    float pri = -1.0f;
    check("non-root bonus constant is 10.0",
          float_near(LP_WORLD_HUD_NON_ROOT_PRIORITY_BONUS, 10.0f, 0.0001f));
    rc = lp_world_hud_hit_priority(0, 0.5f, &pri);
    check("root (idx 0) priority is front_view_z alone",
          rc == LP_OK && float_near(pri, 0.5f, 0.0001f));
    rc = lp_world_hud_hit_priority(1, 0.5f, &pri);
    check("child (idx 1) priority is front_view_z + 10",
          rc == LP_OK && float_near(pri, 10.5f, 0.0001f));
    rc = lp_world_hud_hit_priority(2, 0.0f, &pri);
    check("child (idx 2) with zero depth is 10.0, still above any root",
          rc == LP_OK && float_near(pri, 10.0f, 0.0001f));
    rc = lp_world_hud_hit_priority(0, 0.0f, &pri);
    check("root with zero depth is 0.0",
          rc == LP_OK && float_near(pri, 0.0f, 0.0001f));
    rc = lp_world_hud_hit_priority(-1, 0.5f, &pri);
    check("negative link index rejected",
          rc == LP_INVALID_ARGUMENT);
    rc = lp_world_hud_hit_priority(1, 0.5f, nullptr);
    check("NULL out pointer rejected",
          rc == LP_INVALID_ARGUMENT);
    /* Direction end-to-end: same row + left, the child
     * sorts ahead of the root even when the root is
     * front-most (root front 0.9, child front 0.1). */
    LpWorldHudNode dir_nodes[2];
    std::memset(dir_nodes, 0, sizeof(dir_nodes));
    dir_nodes[0].top = 10; dir_nodes[0].left = 40;
    lp_world_hud_hit_priority(0, 0.9f, &dir_nodes[0].hit_priority);
    dir_nodes[1].top = 12; dir_nodes[1].left = 40;
    lp_world_hud_hit_priority(1, 0.1f, &dir_nodes[1].hit_priority);
    rc = lp_world_hud_nodes_sort(dir_nodes, 2);
    check("child outranks root in sort despite lower front_view_z",
          rc == LP_OK && float_near(dir_nodes[0].hit_priority, 10.1f, 0.0001f) &&
          float_near(dir_nodes[1].hit_priority, 0.9f, 0.0001f));

    std::printf("world_hud_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
