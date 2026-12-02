/*
 * accessibility_harness — non-Qt check of the linkpoint-base C ABI
 * accessibility contract (U-74, mirror cycle 43; design §14, Apple
 * session 347 survey, Windows WinUI 3 shell spec Session 193,
 * base + C-ABI claim pre-stages Sessions 194/195).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Accessibility pack"
 * section): the five-field `# linkpoint-accessibility-settings v1`
 * format (colourblind / high_contrast / text_scale / reduce_motion
 * / captions_mode), the Okabe-Ito cue-swap (ONE mapping for all
 * three presets in v1), the shell-side remap rules (toggleable
 * actions, hold↔toggle resolution, default keys, conflict
 * predicate), the spec §8 capability table, the comfort-FOV and
 * Director-smoothing helpers, and the two counted session verbs
 * lp_accessibility_get_settings / lp_accessibility_set_settings
 * (+2, PROPOSED-ONLY — the C-ABI claim freezes the count).
 *
 * Pure helpers are computed for real by the stub; the two session
 * verbs fail honestly (LP_NOT_LINKED; the getter echoes the
 * DEFAULT serialisation, never a live value). No live leg is
 * claimed — the base has NO exported C ABI yet (no @CName
 * exports, no `.so`), there is no Qt 6 on this VM, and the header
 * remains a documented target contract the base-side export must
 * satisfy. The live legs (L1–L6 in docs/U74-ACCESSIBILITY-
 * PARAMETERS.md) wait on the `.so` link + a live session on the
 * local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): captions are
 * honest-unavailable — there is NO caption verb and no captions
 * toggle anywhere in v1; high contrast is DISABLED in M2 — there
 * is NO high-contrast enable verb and the toggle writes no file
 * while disabled; the remap table is NOT a core-format field (it
 * lives in the shell-owned controller mappings file); unknown
 * enum values fail safe to their defaults, never kept verbatim;
 * the E-3 light fade is NEVER gated by reduce motion.
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles (director pace_delete_keyframe, script-dialogs
 * validation counts), and a live counter cannot drift from the
 * checks actually run.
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

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

static int settings_equal(const LpAccessibilitySettings* a,
                          const LpAccessibilitySettings* b) {
    return a->colourblind == b->colourblind &&
           a->high_contrast == b->high_contrast &&
           a->text_scale == b->text_scale &&
           a->reduce_motion == b->reduce_motion &&
           a->captions_mode == b->captions_mode;
}

static const char* kDefaultsText =
    "# linkpoint-accessibility-settings v1\n"
    "colourblind=off\n"
    "high_contrast=false\n"
    "text_scale=system\n"
    "reduce_motion=false\n"
    "captions_mode=unavailable\n";

static const char* kNonDefaultText =
    "# linkpoint-accessibility-settings v1\n"
    "colourblind=protan\n"
    "high_contrast=true\n"
    "text_scale=extra_large\n"
    "reduce_motion=true\n"
    "captions_mode=unavailable\n";

static LpAccessibilitySettings non_defaults() {
    LpAccessibilitySettings s{};
    s.colourblind = LP_ACCESSIBILITY_COLOURBLIND_PROTAN;
    s.high_contrast = 1;
    s.text_scale = LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE;
    s.reduce_motion = 1;
    s.captions_mode = LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE;
    return s;
}

static int cue_hex_is(int32_t preset, int32_t cue, const char* want) {
    char hex[8] = {};
    if (!lp_accessibility_cue_colour(preset, cue, hex)) return 0;
    return std::strcmp(hex, want) == 0;
}

static int cue_is_zero(int32_t preset, int32_t cue) {
    char hex[8] = {};
    return lp_accessibility_cue_colour(preset, cue, hex) == 0;
}

int main() {
    std::printf("accessibility harness — U-74 contract vs stub\n");

    /* Control: the stub is linked. */
    check("lp_base_version is 0.1.0-stub (stub linked)",
          std::strcmp(lp_base_version(), "0.1.0-stub") == 0);

    /* ---- Defaults + validation ---- */
    {
        LpAccessibilitySettings d{};
        LpAccessibilitySettings bad{};
        check("default_settings returns 0",
              lp_accessibility_default_settings(&d) == 0);
        check("defaults: colourblind off",
              d.colourblind == LP_ACCESSIBILITY_COLOURBLIND_OFF);
        check("defaults: high_contrast false", d.high_contrast == 0);
        check("defaults: text_scale system",
              d.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("defaults: reduce_motion false", d.reduce_motion == 0);
        check("defaults: captions_mode unavailable",
              d.captions_mode == LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE);
        check("defaults are valid",
              lp_accessibility_settings_valid(&d) == 1);
        check("default_settings NULL out returns 1",
              lp_accessibility_default_settings(nullptr) == 1);
        bad = d; bad.colourblind = 4;
        check("colourblind 4 invalid",
              lp_accessibility_settings_valid(&bad) == 0);
        bad = d; bad.text_scale = 3;
        check("text_scale 3 invalid",
              lp_accessibility_settings_valid(&bad) == 0);
        bad = d; bad.captions_mode = 1;
        check("captions_mode 1 invalid (unavailable only in v1)",
              lp_accessibility_settings_valid(&bad) == 0);
        bad = d; bad.high_contrast = 2;
        check("high_contrast 2 invalid",
              lp_accessibility_settings_valid(&bad) == 0);
        bad = d; bad.reduce_motion = -1;
        check("reduce_motion -1 invalid",
              lp_accessibility_settings_valid(&bad) == 0);
        check("NULL settings invalid",
              lp_accessibility_settings_valid(nullptr) == 0);
        /* high_contrast=true IS valid as a value (the field
         * exists); the M2 toggle being disabled only means the
         * shell never writes true while disabled. */
        bad = d; bad.high_contrast = 1;
        check("high_contrast true is a valid value (disabled toggle is a shell rule, not a format rule)",
              lp_accessibility_settings_valid(&bad) == 1);
    }

    /* ---- Text scale (spec §2.1, §10 T2/T3 goldens) ---- */
    check("factor system is 1.0",
          feq(lp_accessibility_text_scale_factor(
                  LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM), 1.0f, 1e-6f));
    check("factor large is 1.25",
          feq(lp_accessibility_text_scale_factor(
                  LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 1.25f, 1e-6f));
    check("factor extra_large is 1.50",
          feq(lp_accessibility_text_scale_factor(
                  LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 1.50f, 1e-6f));
    check("factor out-of-range fails safe to 1.0",
          feq(lp_accessibility_text_scale_factor(7), 1.0f, 1e-6f));
    check("16 pt system stays 16.0",
          feq(lp_accessibility_scaled_pt(
                  16.0f, LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM), 16.0f, 1e-4f));
    check("16 pt large is 20.0 (T2)",
          feq(lp_accessibility_scaled_pt(
                  16.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 20.0f, 1e-4f));
    check("16 pt extra_large is 24.0 (T3)",
          feq(lp_accessibility_scaled_pt(
                  16.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 24.0f, 1e-4f));
    check("chat 14 pt large is 17.5 (T2)",
          feq(lp_accessibility_scaled_pt(
                  14.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 17.5f, 1e-4f));
    check("chat 14 pt extra_large is 21.0 (T3)",
          feq(lp_accessibility_scaled_pt(
                  14.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 21.0f, 1e-4f));
    check("caption 12 pt large is 15.0 (T2)",
          feq(lp_accessibility_scaled_pt(
                  12.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 15.0f, 1e-4f));
    check("caption 12 pt extra_large is 18.0 (T3)",
          feq(lp_accessibility_scaled_pt(
                  12.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 18.0f, 1e-4f));
    check("negative base_pt returns -1.0",
          feq(lp_accessibility_scaled_pt(-1.0f,
                  LP_ACCESSIBILITY_TEXT_SCALE_LARGE), -1.0f, 1e-6f));

    /* ---- Cue-swap colours (spec §3; one mapping for all three
     * presets in v1, D-A11Y-L3). For each cue: protan returns the
     * pinned Okabe-Ito hex, deutan and tritan return the SAME hex,
     * off returns 0 (no remap). */
    check("chat other: protan #0072B2",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OTHER, "#0072B2"));
    check("chat other: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OTHER, "#0072B2"));
    check("chat other: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OTHER, "#0072B2"));
    check("chat other: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_CHAT_OTHER));
    check("chat self: protan #009E73",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_SELF, "#009E73"));
    check("chat self: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_SELF, "#009E73"));
    check("chat self: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_CHAT_SELF, "#009E73"));
    check("chat self: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_CHAT_SELF));
    check("chat object: protan #E69F00",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OBJECT, "#E69F00"));
    check("chat object: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OBJECT, "#E69F00"));
    check("chat object: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_CHAT_OBJECT, "#E69F00"));
    check("chat object: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_CHAT_OBJECT));
    check("chat system: protan returns 0 (italic, never colour)",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                      LP_ACCESSIBILITY_CUE_CHAT_SYSTEM));
    check("chat system: deutan returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                      LP_ACCESSIBILITY_CUE_CHAT_SYSTEM));
    check("chat system: tritan returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                      LP_ACCESSIBILITY_CUE_CHAT_SYSTEM));
    check("chat system: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_CHAT_SYSTEM));
    check("radar friend: protan #009E73",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_RADAR_FRIEND, "#009E73"));
    check("radar friend: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_RADAR_FRIEND, "#009E73"));
    check("radar friend: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_RADAR_FRIEND, "#009E73"));
    check("radar friend: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_RADAR_FRIEND));
    check("radar stranger: protan #D55E00",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_RADAR_STRANGER, "#D55E00"));
    check("radar stranger: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_RADAR_STRANGER, "#D55E00"));
    check("radar stranger: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_RADAR_STRANGER, "#D55E00"));
    check("radar stranger: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_RADAR_STRANGER));
    check("speaking: protan #E69F00",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_SPEAKING, "#E69F00"));
    check("speaking: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_SPEAKING, "#E69F00"));
    check("speaking: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_SPEAKING, "#E69F00"));
    check("speaking: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_SPEAKING));
    check("voice meter: protan #56B4E9",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_VOICE_METER, "#56B4E9"));
    check("voice meter: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_VOICE_METER, "#56B4E9"));
    check("voice meter: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_VOICE_METER, "#56B4E9"));
    check("voice meter: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_VOICE_METER));
    check("name tag: protan #0072B2",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_NAME_TAG, "#0072B2"));
    check("name tag: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_NAME_TAG, "#0072B2"));
    check("name tag: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_NAME_TAG, "#0072B2"));
    check("name tag: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_NAME_TAG));
    check("camera preset: protan #009E73",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                     LP_ACCESSIBILITY_CUE_CAMERA_PRESET, "#009E73"));
    check("camera preset: deutan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                     LP_ACCESSIBILITY_CUE_CAMERA_PRESET, "#009E73"));
    check("camera preset: tritan == protan",
          cue_hex_is(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                     LP_ACCESSIBILITY_CUE_CAMERA_PRESET, "#009E73"));
    check("camera preset: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_CAMERA_PRESET));
    check("minimap: protan returns 0 (no host until U-79)",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                      LP_ACCESSIBILITY_CUE_MINIMAP));
    check("minimap: deutan returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_DEUTAN,
                      LP_ACCESSIBILITY_CUE_MINIMAP));
    check("minimap: tritan returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_TRITAN,
                      LP_ACCESSIBILITY_CUE_MINIMAP));
    check("minimap: off returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_OFF,
                      LP_ACCESSIBILITY_CUE_MINIMAP));
    check("unknown cue returns 0",
          cue_is_zero(LP_ACCESSIBILITY_COLOURBLIND_PROTAN, 99));
    check("unknown preset returns 0",
          cue_is_zero(7, LP_ACCESSIBILITY_CUE_CHAT_OTHER));
    {
        char hex[8] = {};
        check("cue_colour NULL out returns 0",
              lp_accessibility_cue_colour(
                  LP_ACCESSIBILITY_COLOURBLIND_PROTAN,
                  LP_ACCESSIBILITY_CUE_CHAT_OTHER, nullptr) == 0);
        (void)hex;
    }

    /* ---- Parse / serialize (spec §6.1, §10 T14) ---- */
    {
        LpAccessibilitySettings s{};
        LpAccessibilitySettings want{};
        char buf[256] = {};
        /* `want` filled with the defaults first: every default is
         * 0, so a zero-initialised struct already equals it — fill
         * explicitly anyway, so the check means what it says. */
        lp_accessibility_default_settings(&want);
        check("serialize defaults is byte-exact",
              lp_accessibility_serialize(&want, buf, sizeof(buf)) == 1 &&
              std::strcmp(buf, kDefaultsText) == 0);
        want = non_defaults();
        check("serialize non-defaults is byte-exact",
              lp_accessibility_serialize(&want, buf, sizeof(buf)) == 1 &&
              std::strcmp(buf, kNonDefaultText) == 0);
        check("parse defaults text yields defaults",
              lp_accessibility_parse(kDefaultsText, &s) == 1 &&
              [&] {
                  LpAccessibilitySettings d{};
                  lp_accessibility_default_settings(&d);
                  return settings_equal(&s, &d);
              }());
        check("parse non-defaults text yields the five fields",
              lp_accessibility_parse(kNonDefaultText, &s) == 1 &&
              settings_equal(&s, &want));
        check("parse ignores blank lines, comments, unknown keys",
              lp_accessibility_parse(
                  "# a comment\n"
                  "\n"
                  "# linkpoint-accessibility-settings v1\n"
                  "colourblind=deutan\n"
                  "unknown_key=zzz\n"
                  "\n",
                  &s) == 1 &&
              s.colourblind == LP_ACCESSIBILITY_COLOURBLIND_DEUTAN &&
              s.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM &&
              s.high_contrast == 0 && s.reduce_motion == 0 &&
              s.captions_mode ==
                  LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE);
        check("corrupt colourblind=banana fails safe to off",
              lp_accessibility_parse("colourblind=banana\n", &s) == 1 &&
              s.colourblind == LP_ACCESSIBILITY_COLOURBLIND_OFF);
        check("corrupt text_scale=banana fails safe to system",
              lp_accessibility_parse("text_scale=banana\n", &s) == 1 &&
              s.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("corrupt high_contrast=banana fails safe to false",
              lp_accessibility_parse("high_contrast=banana\n", &s) == 1 &&
              s.high_contrast == 0);
        check("corrupt reduce_motion=banana fails safe to false",
              lp_accessibility_parse("reduce_motion=banana\n", &s) == 1 &&
              s.reduce_motion == 0);
        check("corrupt captions_mode=foo fails safe to unavailable",
              lp_accessibility_parse("captions_mode=foo\n", &s) == 1 &&
              s.captions_mode ==
                  LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE);
        check("header-only text parses to defaults",
              lp_accessibility_parse(
                  "# linkpoint-accessibility-settings v1\n", &s) == 1 &&
              [&] {
                  LpAccessibilitySettings d{};
                  lp_accessibility_default_settings(&d);
                  return settings_equal(&s, &d);
              }());
        check("empty text parses to defaults",
              lp_accessibility_parse("", &s) == 1 &&
              [&] {
                  LpAccessibilitySettings d{};
                  lp_accessibility_default_settings(&d);
                  return settings_equal(&s, &d);
              }());
        check("largeType=true line is ignored (migration is shell-side)",
              lp_accessibility_parse(
                  "largeType=true\ncolourblind=off\n", &s) == 1 &&
              s.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("serialize -> parse -> serialize is byte-identical (T14)",
              [&] {
                  LpAccessibilitySettings round{};
                  char b1[256] = {};
                  char b2[256] = {};
                  want = non_defaults();
                  if (!lp_accessibility_serialize(&want, b1, sizeof(b1)))
                      return 0;
                  if (!lp_accessibility_parse(b1, &round)) return 0;
                  if (!lp_accessibility_serialize(&round, b2, sizeof(b2)))
                      return 0;
                  return std::strcmp(b1, b2) == 0 ? 1 : 0;
              }());
        check("serialize NULL settings returns 0",
              lp_accessibility_serialize(nullptr, buf, sizeof(buf)) == 0);
        check("serialize NULL out returns 0",
              lp_accessibility_serialize(&want, nullptr, sizeof(buf)) == 0);
        check("serialize capacity too small returns 0",
              lp_accessibility_serialize(&want, buf, 10) == 0);
        check("parse NULL text returns 0",
              lp_accessibility_parse(nullptr, &s) == 0);
        check("parse NULL out returns 0",
              lp_accessibility_parse(kDefaultsText, nullptr) == 0);
    }

    /* ---- Hold↔toggle (spec §4.3) ---- */
    check("walk forward is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD) == 1);
    check("walk back is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_WALK_BACK) == 1);
    check("fly up is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_FLY_UP) == 1);
    check("fly down is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_FLY_DOWN) == 1);
    check("run is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_RUN) == 1);
    check("mouselook is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_MOUSELOOK) == 1);
    check("camera orbit is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_CAMERA_ORBIT) == 1);
    check("push-to-talk is toggleable",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_PUSH_TO_TALK) == 1);
    check("strafe left is hold-only",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_STRAFE_LEFT) == 0);
    check("strafe right is hold-only",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_STRAFE_RIGHT) == 0);
    check("turn left is hold-only",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_TURN_LEFT) == 0);
    check("turn right is hold-only",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_TURN_RIGHT) == 0);
    check("jump is hold-only (a toggle would latch the avatar into the air)",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_JUMP) == 0);
    check("sit/stand is hold-only",
          lp_accessibility_action_toggleable(
              LP_ACCESSIBILITY_ACTION_SIT_STAND) == 0);
    check("unknown action is hold-only",
          lp_accessibility_action_toggleable(99) == 0);
    check("resolve: toggleable + toggle -> toggle",
          lp_accessibility_resolve_hold_toggle(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD,
              LP_ACCESSIBILITY_TOGGLE) == LP_ACCESSIBILITY_TOGGLE);
    check("resolve: toggleable + hold -> hold",
          lp_accessibility_resolve_hold_toggle(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD,
              LP_ACCESSIBILITY_HOLD) == LP_ACCESSIBILITY_HOLD);
    check("resolve: hold-only + toggle -> hold",
          lp_accessibility_resolve_hold_toggle(
              LP_ACCESSIBILITY_ACTION_JUMP,
              LP_ACCESSIBILITY_TOGGLE) == LP_ACCESSIBILITY_HOLD);
    check("resolve: unknown action + toggle -> hold",
          lp_accessibility_resolve_hold_toggle(
              99, LP_ACCESSIBILITY_TOGGLE) == LP_ACCESSIBILITY_HOLD);
    check("resolve: invalid requested value -> hold",
          lp_accessibility_resolve_hold_toggle(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, 7) ==
              LP_ACCESSIBILITY_HOLD);

    /* ---- Default keys (spec §4.2; D-A11Y-L6) ---- */
    check("default key walk forward is KeyW (fixture-pinned)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_WALK_FORWARD),
                      "KeyW") == 0);
    check("default key walk back is KeyS",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_WALK_BACK),
                      "KeyS") == 0);
    check("default key strafe left is KeyA",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_STRAFE_LEFT),
                      "KeyA") == 0);
    check("default key strafe right is KeyD",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_STRAFE_RIGHT),
                      "KeyD") == 0);
    check("default key turn left is KeyQ",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_TURN_LEFT),
                      "KeyQ") == 0);
    check("default key turn right is KeyE",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_TURN_RIGHT),
                      "KeyE") == 0);
    check("default key jump is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_JUMP), "") == 0);
    check("default key fly up is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_FLY_UP), "") == 0);
    check("default key fly down is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_FLY_DOWN), "") == 0);
    check("default key run is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_RUN), "") == 0);
    check("default key mouselook is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_MOUSELOOK), "") == 0);
    check("default key camera orbit is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_CAMERA_ORBIT), "") == 0);
    check("default key push-to-talk is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_PUSH_TO_TALK), "") == 0);
    check("default key sit/stand is unpinned (empty)",
          std::strcmp(lp_accessibility_default_key(
                          LP_ACCESSIBILITY_ACTION_SIT_STAND), "") == 0);
    check("default key unknown action is empty",
          std::strcmp(lp_accessibility_default_key(99), "") == 0);

    /* ---- Conflicts (spec §4.4) ---- */
    check("same key on two actions conflicts",
          lp_accessibility_binding_conflicts(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, "KeyI",
              LP_ACCESSIBILITY_ACTION_JUMP, "KeyI") == 1);
    check("different keys do not conflict",
          lp_accessibility_binding_conflicts(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, "KeyW",
              LP_ACCESSIBILITY_ACTION_JUMP, "Space") == 0);
    check("same action same key does not conflict",
          lp_accessibility_binding_conflicts(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, "KeyW",
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, "KeyW") == 0);
    check("empty key does not conflict",
          lp_accessibility_binding_conflicts(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, "",
              LP_ACCESSIBILITY_ACTION_JUMP, "Space") == 0);
    check("NULL key does not conflict",
          lp_accessibility_binding_conflicts(
              LP_ACCESSIBILITY_ACTION_WALK_FORWARD, nullptr,
              LP_ACCESSIBILITY_ACTION_JUMP, "Space") == 0);

    /* ---- Capability table (spec §8) ---- */
    check("capability text_scale is live (1)",
          lp_accessibility_capability("accessibility_text_scale") == 1);
    check("capability colourblind is live (1)",
          lp_accessibility_capability("accessibility_colourblind") == 1);
    check("capability high_contrast is disabled (0)",
          lp_accessibility_capability("accessibility_high_contrast") == 0);
    check("capability reduce_motion is live (1)",
          lp_accessibility_capability("accessibility_reduce_motion") == 1);
    check("capability remap is live (1)",
          lp_accessibility_capability("accessibility_remap") == 1);
    check("capability comfort_fov is live as editor (1)",
          lp_accessibility_capability("accessibility_comfort_fov") == 1);
    check("capability captions is never-live (0)",
          lp_accessibility_capability("accessibility_captions") == 0);
    check("capability large_type is struck (-1)",
          lp_accessibility_capability("large_type") == -1);
    check("capability unknown key is -1",
          lp_accessibility_capability("accessibility_nope") == -1);
    check("capability NULL key is -1",
          lp_accessibility_capability(nullptr) == -1);

    /* ---- Comfort FOV (spec §2.5) ---- */
    check("FOV standard is 60.0 degrees",
          feq(lp_accessibility_fov_degrees(
                  LP_ACCESSIBILITY_FOV_STANDARD), 60.0f, 1e-6f));
    check("FOV narrow is -1.0 (unpinned sentinel)",
          feq(lp_accessibility_fov_degrees(
                  LP_ACCESSIBILITY_FOV_NARROW), -1.0f, 1e-6f));
    check("FOV unknown is -1.0",
          feq(lp_accessibility_fov_degrees(7), -1.0f, 1e-6f));

    /* ---- Director smoothing gate (spec §5, §10 T10) ---- */
    check("smoothing off at 60 fps is 0.1052 (T10)",
          feq(lp_accessibility_director_smoothing_factor(
                  0, 1.0f / 60.0f), 0.1052f, 1e-3f));
    check("smoothing on at 60 fps is 0.0 (lock snaps)",
          feq(lp_accessibility_director_smoothing_factor(
                  1, 1.0f / 60.0f), 0.0f, 1e-6f));
    check("smoothing off at dt 0 is 0.0",
          feq(lp_accessibility_director_smoothing_factor(0, 0.0f),
              0.0f, 1e-6f));
    check("smoothing off at 30 fps is 0.1993",
          feq(lp_accessibility_director_smoothing_factor(
                  0, 1.0f / 30.0f), 0.1993f, 1e-3f));
    check("smoothing off at negative dt is 0.0",
          feq(lp_accessibility_director_smoothing_factor(0, -1.0f),
              0.0f, 1e-6f));

    /* ---- Counted session verbs (stub: LP_NOT_LINKED) ---- */
    {
        char out[256] = {};
        size_t required = 0;
        check("get NULL out returns LP_INVALID_ARGUMENT",
              lp_accessibility_get_settings(nullptr, sizeof(out),
                                            &required) ==
                  LP_INVALID_ARGUMENT);
        check("get NULL required returns LP_INVALID_ARGUMENT",
              lp_accessibility_get_settings(out, sizeof(out), nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("get capacity too small returns LP_INVALID_ARGUMENT",
              lp_accessibility_get_settings(out, 10, &required) ==
                  LP_INVALID_ARGUMENT);
        check("get capacity too small still sets required to the needed length",
              required == std::strlen(kDefaultsText));
        check("get with room returns LP_NOT_LINKED (stub, no live session)",
              lp_accessibility_get_settings(out, sizeof(out), &required) ==
                  LP_NOT_LINKED);
        check("get echoes the DEFAULT serialisation (never a live value)",
              std::strcmp(out, kDefaultsText) == 0);
        check("get sets required to the serialised length",
              required == std::strlen(kDefaultsText));
        check("set NULL text returns LP_INVALID_ARGUMENT",
              lp_accessibility_set_settings(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("set empty text returns LP_NOT_LINKED (never refuses on content)",
              lp_accessibility_set_settings("") == LP_NOT_LINKED);
        check("set garbage text returns LP_NOT_LINKED (fail-safe parse is the validation)",
              lp_accessibility_set_settings("colourblind=banana\n") ==
                  LP_NOT_LINKED);
        check("set valid text returns LP_NOT_LINKED (stub never stores)",
              lp_accessibility_set_settings(kNonDefaultText) ==
                  LP_NOT_LINKED);
    }

    std::printf("accessibility harness: %s (%d checks)\n",
                failures == 0 ? "ALL OK" : "FAILURES", checks);
    return failures == 0 ? 0 : 1;
}
