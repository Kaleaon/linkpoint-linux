/*
 * gamepad_harness — non-Qt check of the linkpoint-base C ABI
 * GAMEPAD CONTROLLER MAPPING VISUALIZER surface (mirror cycle
 * 123, Dec 3, 2026: Linkpoint-Android remote main 738b1860,
 * "feat: add gamepad controller mapping visualizer", parent
 * c3c5a6e0, tree 8755f001; CI #55 + Publish #76 success,
 * v2.0.0.76 LIVE; WorldInput.kt +320/-40,
 * ControllerMappingDiagram.kt NEW +1063,
 * ControlsSettingsScreen.kt +246/-149, MoreScreens.kt +32/-4,
 * GamepadVisualMappingTest.kt NEW +120). The pure model
 * (presets, catalog, labels, rebind/unbind, v=2
 * serialization, stick-mode axes) is computed by the stub
 * FOR REAL and is checked against the trunk's
 * GamepadVisualMappingTest vectors, transcribed
 * number-for-number below. The real .so must reproduce the
 * same numbers; these vectors are its conformance suite.
 * The live-state verbs fail honestly as LP_NOT_LINKED.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them): the trunk
 * REPLACED its 11-entry default gamepad map with the
 * 16-entry SL_STANDARD preset in this commit — D-pad move
 * (19/20/21/22) and LT/RT zoom (104/105) are bound now,
 * Sit/Stand lost DPAD_DOWN (unbound in SL_STANDARD, L1
 * only in SL_CAMERA_ORBIT); a config that matches no
 * preset reports -1 ("Custom"), including after a single
 * rebind or an unbind; binding button B to an action
 * clears B from its previous owner first; button 0 is a
 * no-op returning the config unchanged; serialization is
 * v=2 with a leftStickMode line (v=1 files still parse,
 * defaulting to SL_STRAFE; an unknown leftStickMode value
 * keeps the current mode); the D-pad codes (19-22) are NOT
 * in the isGamepadButtonCode 96..110 range — they reach
 * the gamepad path via the device source, not the code;
 * BUTTON_C (98) / BUTTON_Z (101) / BUTTON_MODE (110) count
 * as button codes but have no diagram hotspot; the
 * catalog's SL hints describe the SL_STANDARD defaults,
 * not the current binding; deactivating the mapper clears
 * the live state; a press in the mapper never consumes UI
 * navigation.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static LpWorldInputConfig defaults(void) {
    LpWorldInputConfig cfg;
    std::memset(&cfg, 0, sizeof(cfg));
    LpStatus rc = lp_world_input_config_defaults(&cfg);
    check("defaults returns LP_OK", rc == LP_OK);
    return cfg;
}

int main(void) {
    LpWorldInputConfig cfg = defaults();
    LpWorldInputConfig cfg2;
    std::memset(&cfg2, 0, sizeof(cfg2));
    LpStatus rc;
    int32_t iv = -9;
    char buf[4096];
    char label[128];

    std::printf("T1 SL_STANDARD defaults (GamepadVisualMappingTest #1)\n");
    rc = lp_world_input_matching_gamepad_preset(&cfg, &iv);
    check("defaults match SL_STANDARD",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_STANDARD);
    check("left-stick mode is SL_STRAFE",
          cfg.left_stick_mode == LP_LEFT_STICK_SL_STRAFE);
    check("A = JUMP_FLY_UP",
          cfg.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A);
    check("B = CROUCH_FLY_DOWN",
          cfg.gamepad[LP_WORLD_CROUCH_FLY_DOWN] == LP_WORLD_PAD_B);
    check("X = INTERACT_RETICLE",
          cfg.gamepad[LP_WORLD_INTERACT_RETICLE] == LP_WORLD_PAD_X);
    check("Y = TOGGLE_FLY",
          cfg.gamepad[LP_WORLD_TOGGLE_FLY] == LP_WORLD_PAD_Y);
    check("R1 = TOGGLE_MOUSELOOK",
          cfg.gamepad[LP_WORLD_TOGGLE_MOUSELOOK] == LP_WORLD_PAD_R1);
    check("L2 = ZOOM_OUT",
          cfg.gamepad[LP_WORLD_ZOOM_OUT] == LP_WORLD_PAD_L2);
    check("R2 = ZOOM_IN",
          cfg.gamepad[LP_WORLD_ZOOM_IN] == LP_WORLD_PAD_R2);
    check("R3 = RESET_CAMERA",
          cfg.gamepad[LP_WORLD_RESET_CAMERA] == LP_WORLD_PAD_THUMBR);
    check("D-Pad Up = MOVE_FORWARD",
          cfg.gamepad[LP_WORLD_MOVE_FORWARD] == LP_WORLD_PAD_DPAD_UP);
    check("D-Pad Down = MOVE_BACKWARD",
          cfg.gamepad[LP_WORLD_MOVE_BACKWARD] == LP_WORLD_PAD_DPAD_DOWN);
    check("D-Pad Left = TURN_LEFT",
          cfg.gamepad[LP_WORLD_TURN_LEFT] == LP_WORLD_PAD_DPAD_LEFT);
    check("D-Pad Right = TURN_RIGHT",
          cfg.gamepad[LP_WORLD_TURN_RIGHT] == LP_WORLD_PAD_DPAD_RIGHT);
    check("L1 = TOGGLE_VOICE_MUTE",
          cfg.gamepad[LP_WORLD_TOGGLE_VOICE_MUTE] == LP_WORLD_PAD_L1);
    check("L3 = TOGGLE_RUN",
          cfg.gamepad[LP_WORLD_TOGGLE_RUN] == LP_WORLD_PAD_THUMBL);
    check("Start = OPEN_QUICK_MENU",
          cfg.gamepad[LP_WORLD_OPEN_QUICK_MENU] == LP_WORLD_PAD_START);
    check("Select = TOGGLE_ZEN_HUD",
          cfg.gamepad[LP_WORLD_TOGGLE_ZEN_HUD] == LP_WORLD_PAD_SELECT);
    check("SIT_OR_STAND unbound in SL_STANDARD",
          cfg.gamepad[LP_WORLD_SIT_OR_STAND] == 0);
    check("ORBIT_* unbound in SL_STANDARD",
          cfg.gamepad[LP_WORLD_ORBIT_UP] == 0 &&
          cfg.gamepad[LP_WORLD_ORBIT_DOWN] == 0 &&
          cfg.gamepad[LP_WORLD_ORBIT_LEFT] == 0 &&
          cfg.gamepad[LP_WORLD_ORBIT_RIGHT] == 0);

    std::printf("T2 rebind / unbind (GamepadVisualMappingTest #2)\n");
    rc = lp_world_input_resolve_gamepad(&cfg, LP_WORLD_PAD_A, &iv);
    check("Pad A resolves JUMP_FLY_UP",
          rc == LP_OK && iv == LP_WORLD_JUMP_FLY_UP);
    rc = lp_world_input_resolve_gamepad(&cfg, LP_WORLD_PAD_Y, &iv);
    check("Pad Y resolves TOGGLE_FLY",
          rc == LP_OK && iv == LP_WORLD_TOGGLE_FLY);
    rc = lp_world_input_with_gamepad_button_mapped(
        &cfg, LP_WORLD_PAD_Y, LP_WORLD_JUMP_FLY_UP, &cfg2);
    check("rebind Pad Y to JUMP_FLY_UP",
          rc == LP_OK &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_Y);
    check("previous owner TOGGLE_FLY loses Pad Y",
          cfg2.gamepad[LP_WORLD_TOGGLE_FLY] == 0);
    rc = lp_world_input_matching_gamepad_preset(&cfg2, &iv);
    check("rebound config matches no preset (Custom)",
          rc == LP_OK && iv == -1);
    rc = lp_world_input_with_gamepad_button_mapped(
        &cfg2, LP_WORLD_PAD_Y, -1, &cfg2);
    check("unbind Pad Y explicitly",
          rc == LP_OK);
    rc = lp_world_input_resolve_gamepad(&cfg2, LP_WORLD_PAD_Y, &iv);
    check("Pad Y resolves nothing after unbind",
          rc == LP_OK && iv == -1);
    check("JUMP_FLY_UP is 0 after unbind",
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == 0);
    rc = lp_world_input_with_gamepad_button_mapped(
        &cfg, 0, LP_WORLD_JUMP_FLY_UP, &cfg2);
    check("button 0 is a no-op (config unchanged)",
          rc == LP_OK &&
          cfg2.gamepad[LP_WORLD_JUMP_FLY_UP] == LP_WORLD_PAD_A);
    rc = lp_world_input_matching_gamepad_preset(&cfg2, &iv);
    check("button-0 no-op still matches SL_STANDARD",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_STANDARD);
    rc = lp_world_input_with_gamepad_button_mapped(
        &cfg, LP_WORLD_PAD_A, 99, &cfg2);
    check("out-of-range action rejected",
          rc == LP_INVALID_ARGUMENT);
    rc = lp_world_input_with_gamepad_preset(
        &cfg2, LP_GAMEPAD_PRESET_SL_STANDARD, &cfg2);
    check("re-applying SL_STANDARD restores the preset",
          rc == LP_OK);
    rc = lp_world_input_matching_gamepad_preset(&cfg2, &iv);
    check("restored config matches SL_STANDARD again",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_STANDARD);

    std::printf("T3 presets + left-stick round-trip (GamepadVisualMappingTest #3)\n");
    rc = lp_world_input_with_gamepad_preset(
        &cfg, LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT, &cfg2);
    check("apply SL_CAMERA_ORBIT",
          rc == LP_OK);
    rc = lp_world_input_matching_gamepad_preset(&cfg2, &iv);
    check("flycam config matches SL_CAMERA_ORBIT",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT);
    check("flycam left-stick mode is SL_TURN",
          cfg2.left_stick_mode == LP_LEFT_STICK_SL_TURN);
    check("flycam D-Pad Left = ORBIT_LEFT",
          cfg2.gamepad[LP_WORLD_ORBIT_LEFT] == LP_WORLD_PAD_DPAD_LEFT);
    check("flycam D-Pad Right = ORBIT_RIGHT",
          cfg2.gamepad[LP_WORLD_ORBIT_RIGHT] == LP_WORLD_PAD_DPAD_RIGHT);
    rc = lp_world_input_config_serialize(&cfg2, buf, sizeof(buf));
    check("flycam serializes", rc == LP_OK);
    LpWorldInputConfig parsed;
    std::memset(&parsed, 0, sizeof(parsed));
    rc = lp_world_input_config_parse(buf, &parsed);
    check("parse keeps SL_TURN",
          rc == LP_OK &&
          parsed.left_stick_mode == LP_LEFT_STICK_SL_TURN);
    rc = lp_world_input_matching_gamepad_preset(&parsed, &iv);
    check("parsed flycam matches SL_CAMERA_ORBIT",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT);
    check("parsed D-Pad Up = ORBIT_UP",
          parsed.gamepad[LP_WORLD_ORBIT_UP] == LP_WORLD_PAD_DPAD_UP);
    check("parsed L1 = SIT_OR_STAND",
          parsed.gamepad[LP_WORLD_SIT_OR_STAND] == LP_WORLD_PAD_L1);
    rc = lp_world_input_config_serialize(&cfg, buf, sizeof(buf));
    check("SL_STANDARD serializes", rc == LP_OK);
    rc = lp_world_input_config_parse(buf, &parsed);
    check("parsed SL_STANDARD round-trips",
          rc == LP_OK &&
          parsed.left_stick_mode == LP_LEFT_STICK_SL_STRAFE);
    rc = lp_world_input_matching_gamepad_preset(&parsed, &iv);
    check("parsed SL_STANDARD matches SL_STANDARD",
          rc == LP_OK && iv == LP_GAMEPAD_PRESET_SL_STANDARD);
    rc = lp_world_input_config_parse(
        "v=1\ndeadzone=0.15\nleftStickMode=SL_TURN\n", &parsed);
    check("v=1-style text with leftStickMode parses",
          rc == LP_OK &&
          parsed.left_stick_mode == LP_LEFT_STICK_SL_TURN);
    rc = lp_world_input_config_parse(
        "v=1\ndeadzone=0.15\n", &parsed);
    check("v=1 text without leftStickMode keeps SL_STRAFE",
          rc == LP_OK &&
          parsed.left_stick_mode == LP_LEFT_STICK_SL_STRAFE);
    rc = lp_world_input_config_parse(
        "leftStickMode=SL_TURN\nleftStickMode=BOGUS\n", &parsed);
    check("unknown leftStickMode keeps the current mode",
          rc == LP_OK &&
          parsed.left_stick_mode == LP_LEFT_STICK_SL_TURN);

    std::printf("T4 catalog (GamepadVisualMappingTest #4)\n");
    check("catalog holds 16 physical controls",
          lp_gamepad_catalog_count() == 16);
    {
        int32_t seen[16];
        int32_t distinct = 1;
        for (int32_t i = 0; i < 16; ++i) {
            LpGamepadButtonSpec spec;
            std::memset(&spec, 0, sizeof(spec));
            if (lp_gamepad_catalog_at(i, &spec) != LP_OK) {
                distinct = 0;
                break;
            }
            for (int32_t j = 0; j < i; ++j) {
                if (seen[j] == spec.code) distinct = 0;
            }
            seen[i] = spec.code;
        }
        check("all 16 catalog codes are distinct", distinct == 1);
    }
    {
        int32_t ok = 1;
        for (int32_t i = 0; i < 16; ++i) {
            LpGamepadButtonSpec spec;
            std::memset(&spec, 0, sizeof(spec));
            if (lp_gamepad_catalog_at(i, &spec) != LP_OK) {
                ok = 0;
                break;
            }
            if (spec.short_glyph[0] == '\0' ||
                spec.full_name[0] == '\0' ||
                spec.sl_hint[0] == '\0') {
                ok = 0;
            }
        }
        check("every entry has glyph + full name + SL hint", ok == 1);
    }
    {
        int32_t ok = 1;
        for (int32_t i = 0; i < 16; ++i) {
            LpGamepadButtonSpec a, b;
            std::memset(&a, 0, sizeof(a));
            std::memset(&b, 0, sizeof(b));
            if (lp_gamepad_catalog_at(i, &a) != LP_OK ||
                lp_gamepad_catalog_by_code(a.code, &b) != LP_OK ||
                b.code != a.code ||
                std::strcmp(b.full_name, a.full_name) != 0) {
                ok = 0;
            }
        }
        check("by_code round-trips every catalog entry", ok == 1);
    }
    {
        LpGamepadButtonSpec spec;
        std::memset(&spec, 0, sizeof(spec));
        check("catalog_at(-1) rejected",
              lp_gamepad_catalog_at(-1, &spec) == LP_INVALID_ARGUMENT);
        check("catalog_at(16) rejected",
              lp_gamepad_catalog_at(16, &spec) == LP_INVALID_ARGUMENT);
        check("catalog_by_code(0) rejected",
              lp_gamepad_catalog_by_code(0, &spec) == LP_INVALID_ARGUMENT);
        check("catalog_by_code(98 BUTTON_C) has no hotspot",
              lp_gamepad_catalog_by_code(98, &spec) == LP_INVALID_ARGUMENT);
        check("catalog_by_code(999) rejected",
              lp_gamepad_catalog_by_code(999, &spec) == LP_INVALID_ARGUMENT);
    }
    {
        LpGamepadButtonSpec spec;
        std::memset(&spec, 0, sizeof(spec));
        rc = lp_gamepad_catalog_at(0, &spec);
        check("index 0 is LT",
              rc == LP_OK && spec.code == LP_WORLD_PAD_L2 &&
              std::strcmp(spec.short_glyph, "LT") == 0);
        rc = lp_gamepad_catalog_at(4, &spec);
        check("index 4 is D-Pad Up",
              rc == LP_OK && spec.code == LP_WORLD_PAD_DPAD_UP &&
              std::strcmp(spec.full_name, "D-Pad Up") == 0);
        rc = lp_gamepad_catalog_at(8, &spec);
        check("index 8 is Y / Triangle",
              rc == LP_OK && spec.code == LP_WORLD_PAD_Y &&
              std::strcmp(spec.full_name, "Y / Triangle") == 0);
        rc = lp_gamepad_catalog_at(15, &spec);
        check("index 15 is R3",
              rc == LP_OK && spec.code == LP_WORLD_PAD_THUMBR &&
              std::strcmp(spec.short_glyph, "R3") == 0);
    }
    {
        LpGamepadButtonSpec spec;
        std::memset(&spec, 0, sizeof(spec));
        rc = lp_gamepad_catalog_at(0, &spec);
        check("index 0 zone is SHOULDERS",
              rc == LP_OK && spec.zone == LP_GAMEPAD_ZONE_SHOULDERS);
        rc = lp_gamepad_catalog_at(4, &spec);
        check("index 4 zone is DPAD",
              rc == LP_OK && spec.zone == LP_GAMEPAD_ZONE_DPAD);
        rc = lp_gamepad_catalog_at(8, &spec);
        check("index 8 zone is FACE",
              rc == LP_OK && spec.zone == LP_GAMEPAD_ZONE_FACE);
        rc = lp_gamepad_catalog_at(12, &spec);
        check("index 12 zone is CENTER",
              rc == LP_OK && spec.zone == LP_GAMEPAD_ZONE_CENTER);
        rc = lp_gamepad_catalog_at(14, &spec);
        check("index 14 zone is STICKS",
              rc == LP_OK && spec.zone == LP_GAMEPAD_ZONE_STICKS);
    }

    std::printf("T5 live telemetry verbs fail honestly (GamepadVisualMappingTest #5)\n");
    check("visual_mapper_set_active fails LP_NOT_LINKED",
          lp_gamepad_visual_mapper_set_active(1) == LP_NOT_LINKED);
    {
        LpGamepadLiveState live;
        std::memset(&live, 0, sizeof(live));
        check("live_get fails LP_NOT_LINKED",
              lp_gamepad_live_get(&live) == LP_NOT_LINKED);
    }
    check("dispatch_direct fails LP_NOT_LINKED",
          lp_gamepad_dispatch_direct(LP_WORLD_PAD_A, 1, 1, &iv) ==
              LP_NOT_LINKED);
    {
        LpGamepadLiveState empty;
        std::memset(&empty, 0, sizeof(empty));
        check("empty live state: nothing pressed, no last button",
              empty.pressed_count == 0 && empty.has_last_button == 0 &&
              empty.left_stick_x == 0.0f && empty.left_trigger == 0.0f);
    }

    std::printf("T6 labels + diagram accessibility (GamepadVisualMappingTest #6)\n");
    {
        int32_t ok = 1;
        for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
            rc = lp_gamepad_short_action_label(a, label, sizeof(label));
            if (rc != LP_OK || label[0] == '\0') ok = 0;
        }
        check("every action has a non-empty short label", ok == 1);
    }
    rc = lp_gamepad_short_action_label(-1, label, sizeof(label));
    check("null action labels \"Unbound\"",
          rc == LP_OK && std::strcmp(label, "Unbound") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_JUMP_FLY_UP, label,
                                       sizeof(label));
    check("JUMP_FLY_UP short label is \"Jump / Up\"",
          rc == LP_OK && std::strcmp(label, "Jump / Up") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_TOGGLE_MOUSELOOK,
                                       label, sizeof(label));
    check("TOGGLE_MOUSELOOK short label is \"Mouselook\"",
          rc == LP_OK && std::strcmp(label, "Mouselook") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_RESET_CAMERA, label,
                                       sizeof(label));
    check("RESET_CAMERA short label is \"Reset Cam\"",
          rc == LP_OK && std::strcmp(label, "Reset Cam") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_INTERACT_RETICLE,
                                       label, sizeof(label));
    check("INTERACT_RETICLE short label is \"Interact\"",
          rc == LP_OK && std::strcmp(label, "Interact") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_TOGGLE_VOICE_MUTE,
                                       label, sizeof(label));
    check("TOGGLE_VOICE_MUTE short label is \"Voice Mic\"",
          rc == LP_OK && std::strcmp(label, "Voice Mic") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_FOCUS_CHAT, label,
                                       sizeof(label));
    check("FOCUS_CHAT short label is \"Local Chat\"",
          rc == LP_OK && std::strcmp(label, "Local Chat") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_TOGGLE_ZEN_HUD,
                                       label, sizeof(label));
    check("TOGGLE_ZEN_HUD short label is \"Hide HUD\"",
          rc == LP_OK && std::strcmp(label, "Hide HUD") == 0);
    rc = lp_gamepad_short_action_label(LP_WORLD_OPEN_QUICK_MENU,
                                       label, sizeof(label));
    check("OPEN_QUICK_MENU short label is \"Quick Menu\"",
          rc == LP_OK && std::strcmp(label, "Quick Menu") == 0);
    rc = lp_gamepad_button_label(0, label, sizeof(label));
    check("button 0 labels \"Unbound\"",
          rc == LP_OK && std::strcmp(label, "Unbound") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_DPAD_UP, label,
                                 sizeof(label));
    check("D-Pad Up labels \"D-Pad Up\"",
          rc == LP_OK && std::strcmp(label, "D-Pad Up") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_A, label, sizeof(label));
    check("Pad A labels \"Pad A\"",
          rc == LP_OK && std::strcmp(label, "Pad A") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_L1, label, sizeof(label));
    check("L1 labels \"L1 / LB\"",
          rc == LP_OK && std::strcmp(label, "L1 / LB") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_L2, label, sizeof(label));
    check("L2 labels \"L2 / LT\"",
          rc == LP_OK && std::strcmp(label, "L2 / LT") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_THUMBL, label,
                                 sizeof(label));
    check("L3 labels \"L3 (Left Stick)\"",
          rc == LP_OK && std::strcmp(label, "L3 (Left Stick)") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_THUMBR, label,
                                 sizeof(label));
    check("R3 labels \"R3 (Right Stick)\"",
          rc == LP_OK && std::strcmp(label, "R3 (Right Stick)") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_START, label,
                                 sizeof(label));
    check("Start labels \"Start / Menu\"",
          rc == LP_OK && std::strcmp(label, "Start / Menu") == 0);
    rc = lp_gamepad_button_label(LP_WORLD_PAD_SELECT, label,
                                 sizeof(label));
    check("Select labels \"Select / View\"",
          rc == LP_OK && std::strcmp(label, "Select / View") == 0);
    rc = lp_gamepad_left_stick_summary(LP_LEFT_STICK_SL_STRAFE,
                                       label, sizeof(label));
    check("SL_STRAFE summary is \"Move & Strafe\"",
          rc == LP_OK && std::strcmp(label, "Move & Strafe") == 0);
    rc = lp_gamepad_left_stick_summary(LP_LEFT_STICK_SL_TURN,
                                       label, sizeof(label));
    check("SL_TURN summary is \"Move & Turn\"",
          rc == LP_OK && std::strcmp(label, "Move & Turn") == 0);
    rc = lp_gamepad_right_stick_summary(0, 0, label, sizeof(label));
    check("right stick summary is \"Camera Rotate\"",
          rc == LP_OK && std::strcmp(label, "Camera Rotate") == 0);
    rc = lp_gamepad_right_stick_summary(1, 0, label, sizeof(label));
    check("invert X appends \" (Inv X)\"",
          rc == LP_OK &&
          std::strcmp(label, "Camera Rotate (Inv X)") == 0);
    rc = lp_gamepad_right_stick_summary(0, 1, label, sizeof(label));
    check("invert Y appends \" (Inv Y)\"",
          rc == LP_OK &&
          std::strcmp(label, "Camera Rotate (Inv Y)") == 0);
    rc = lp_gamepad_right_stick_summary(1, 1, label, sizeof(label));
    check("invert X+Y appends \" (Inv X Y)\"",
          rc == LP_OK &&
          std::strcmp(label, "Camera Rotate (Inv X Y)") == 0);
    rc = lp_gamepad_preset_label(LP_GAMEPAD_PRESET_SL_STANDARD,
                                 label, sizeof(label));
    check("SL_STANDARD label is \"SL Standard\"",
          rc == LP_OK && std::strcmp(label, "SL Standard") == 0);
    rc = lp_gamepad_preset_label(LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT,
                                 label, sizeof(label));
    check("SL_CAMERA_ORBIT label is \"SL Camera & Flycam\"",
          rc == LP_OK &&
          std::strcmp(label, "SL Camera & Flycam") == 0);
    {
        char sum[256];
        rc = lp_gamepad_preset_summary(
            LP_GAMEPAD_PRESET_SL_STANDARD, sum, sizeof(sum));
        int32_t ok = rc == LP_OK && sum[0] != '\0';
        rc = lp_gamepad_preset_summary(
            LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT, sum, sizeof(sum));
        ok = ok && rc == LP_OK && sum[0] != '\0';
        check("both preset summaries are non-empty", ok == 1);
    }
    check("invalid preset label rejected",
          lp_gamepad_preset_label(
              static_cast<LpGamepadPreset>(2), label,
              sizeof(label)) == LP_INVALID_ARGUMENT);

    std::printf("T7 left-stick axes + dispatch predicate\n");
    {
        float fwd = -9.0f, strafe = -9.0f, turn = -9.0f;
        rc = lp_world_input_left_stick_axes(
            LP_LEFT_STICK_SL_STRAFE, 0.5f, -0.25f, &fwd, &strafe,
            &turn);
        check("STRAFE: fwd is -left_y",
              rc == LP_OK && nearf(fwd, 0.25f, 0.001f));
        check("STRAFE: strafe is -left_x",
              nearf(strafe, -0.5f, 0.001f));
        check("STRAFE: turn is 0",
              nearf(turn, 0.0f, 0.001f));
        rc = lp_world_input_left_stick_axes(
            LP_LEFT_STICK_SL_TURN, 0.5f, -0.25f, &fwd, &strafe,
            &turn);
        check("TURN: fwd is -left_y",
              rc == LP_OK && nearf(fwd, 0.25f, 0.001f));
        check("TURN: strafe is 0",
              nearf(strafe, 0.0f, 0.001f));
        check("TURN: turn is -left_x",
              nearf(turn, -0.5f, 0.001f));
        rc = lp_world_input_left_stick_axes(
            LP_LEFT_STICK_SL_STRAFE, 0.0f, 0.0f, &fwd, &strafe,
            &turn);
        check("zero stick gives zero axes",
              rc == LP_OK && fwd == 0.0f && strafe == 0.0f &&
              turn == 0.0f);
        check("invalid stick mode rejected",
              lp_world_input_left_stick_axes(
                  static_cast<LpLeftStickMode>(5), 0.5f, -0.25f,
                  &fwd, &strafe, &turn) == LP_INVALID_ARGUMENT);
    }
    check("96 (BUTTON_A) is a button code",
          lp_gamepad_is_button_code(96) == 1);
    check("99 (BUTTON_X) is a button code",
          lp_gamepad_is_button_code(99) == 1);
    check("98 (BUTTON_C) is a button code, no hotspot",
          lp_gamepad_is_button_code(98) == 1);
    check("101 (BUTTON_Z) is a button code, no hotspot",
          lp_gamepad_is_button_code(101) == 1);
    check("110 (BUTTON_MODE) is a button code",
          lp_gamepad_is_button_code(110) == 1);
    check("19 (D-Pad Up) is NOT a button code by the predicate",
          lp_gamepad_is_button_code(19) == 0);
    check("0 is not a button code",
          lp_gamepad_is_button_code(0) == 0);
    check("111 is not a button code",
          lp_gamepad_is_button_code(111) == 0);

    std::printf("T8 serialize v=2 details\n");
    rc = lp_world_input_config_serialize(&cfg, buf, sizeof(buf));
    check("defaults serialize with v=2 header",
          rc == LP_OK && std::strncmp(buf, "v=2\n", 4) == 0);
    check("serialized leftStickMode line",
          std::strstr(buf, "leftStickMode=SL_STRAFE\n") != nullptr);
    /* O7-a slice 1 (D-O7-3, mirror cycle 138): the rename
     * TOGGLE_ZEN_HUD (14 chars) -> TOGGLE_HUD (10 chars)
     * shortens both the k. and g. lines by 4 each, so the
     * serialised defaults are 1279 - 8 = 1271 bytes. */
    check("serialized defaults length is 1271",
          std::strlen(buf) == 1271);
    check("serialize into a 64-byte buffer rejected",
          lp_world_input_config_serialize(&cfg, buf, 64) ==
              LP_INVALID_ARGUMENT);
    check("serialize with NULL config rejected",
          lp_world_input_config_serialize(nullptr, buf,
                                          sizeof(buf)) ==
              LP_INVALID_ARGUMENT);

    std::printf("gamepad: %d checks, %d failures\n", checks, failures);
    return failures != 0 ? 1 : 0;
}
