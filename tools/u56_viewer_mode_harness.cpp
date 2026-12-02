/*
 * u56_viewer_mode_harness — non-Qt check of the linkpoint-base C ABI
 * simplified / onboarding mode (U-56, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_viewer_mode_* pure helper and session verb plus
 * lp_login_first_login in include/linkpoint_base.h against the
 * labelled stub and reports what each returns. The pure helpers
 * compute for real (parse / name / defaults / fresh / serialize /
 * parse_state); the session verbs fail honestly with
 * LP_NOT_LINKED until the base exports the ABI.
 *
 * Vectors are the base's own, pinned in
 * core/src/commonMain/kotlin/app/linkpoint/core/mode/ViewerMode.kt
 * (182 lines, remote base main f251ca87) and its tests
 * (ViewerModeTest 9 + ModeSessionTest 5 + the LoginTest
 * firstLoginFlagParsesTolerantly addition): parse fail-open to
 * Extended, fresh-install default Simplified, defaults bundle
 * values per mode, serialize/parse round-trip + corrupt-file
 * behaviour, agentUpdate far 64 / 128 across flips, first-run
 * clear-on-login, first_login vs first-run separation. The C
 * harness adds: the exact serialized text, the NULL-argument
 * guards, the too-small-buffer guard, the inline-comment trap
 * (the base strips no inline comments), and the session verbs'
 * honest failure + viewer-default echo.
 *
 * Deliberately NOT probed here: no camera-model symbol exists
 * (the first-person DEFAULT camera mode is U-61's work; the
 * bundle's camera tuning is data the shell applies through its
 * own U-61 surface); no menu-trim / XUI symbol exists (the
 * shell-side trim is Qt 6 consumption in
 * docs/U56-SIMPLIFIED-MODE-PARAMETERS.md); no restart symbol
 * (Scenegate: mode change takes effect at startup — carried
 * as the shell default, not a base verb); no settings-store
 * symbol (the per-account file is shell-owned, D56.5); no
 * draw-distance-override symbol here (the override lives on
 * the U-57 surface); no first-run setter (the flag is only
 * ever cleared, by connect()).
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/): fresh install Simplified, first-run
 * cleared on login, AgentUpdate far 64 m in Simplified, 128 m
 * after a flip to Extended, 64 m back, per-account file text
 * round-trips. OpenSim does NOT send first_login, so that
 * parse half rests on the base's unit + session tests, not on
 * a live grid that sends it.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want) {
    return std::fabs(got - want) < 0.001f;
}

static int near3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0]) && nearf(got[1], want[1]) &&
           nearf(got[2], want[2]);
}

int main() {
    std::printf("simplified / onboarding mode (U-56) — stub check\n");

    /* Constants. */
    check("simplified far is 64.0f (D56.1, chosen not Scenegate)",
          nearf(LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS, 64.0f));
    check("extended far is 128.0f (today's agentUpdate default)",
          nearf(LP_VIEWER_MODE_EXTENDED_FAR_METERS, 128.0f));
    check("file header is linkpoint-viewer-mode v1",
          std::strcmp(LP_VIEWER_MODE_FILE_HEADER,
                      "# linkpoint-viewer-mode v1") == 0);

    /* Parse — fail OPEN to Extended (D56.2). */
    check("parse simplified -> Simplified",
          lp_viewer_mode_parse("simplified") ==
              LP_VIEWER_MODE_SIMPLIFIED);
    check("parse Simplified (case) -> Simplified",
          lp_viewer_mode_parse("Simplified") ==
              LP_VIEWER_MODE_SIMPLIFIED);
    check("parse SIMPLIFIED (case) -> Simplified",
          lp_viewer_mode_parse("SIMPLIFIED") ==
              LP_VIEWER_MODE_SIMPLIFIED);
    check("parse '  simplified  ' (trim) -> Simplified",
          lp_viewer_mode_parse("  simplified  ") ==
              LP_VIEWER_MODE_SIMPLIFIED);
    check("parse '\\tsimplified\\n' (trim) -> Simplified",
          lp_viewer_mode_parse("\tsimplified\n") ==
              LP_VIEWER_MODE_SIMPLIFIED);
    check("parse extended -> Extended",
          lp_viewer_mode_parse("extended") ==
              LP_VIEWER_MODE_EXTENDED);
    check("parse Extended (case) -> Extended",
          lp_viewer_mode_parse("Extended") ==
              LP_VIEWER_MODE_EXTENDED);
    check("parse empty -> Extended (fail-open)",
          lp_viewer_mode_parse("") == LP_VIEWER_MODE_EXTENDED);
    check("parse NULL -> Extended (fail-open)",
          lp_viewer_mode_parse(nullptr) == LP_VIEWER_MODE_EXTENDED);
    check("parse 'simple' -> Extended (fail-open)",
          lp_viewer_mode_parse("simple") == LP_VIEWER_MODE_EXTENDED);
    check("parse 'basic' -> Extended (fail-open)",
          lp_viewer_mode_parse("basic") == LP_VIEWER_MODE_EXTENDED);
    check("parse 'simplifiedx' -> Extended (fail-open)",
          lp_viewer_mode_parse("simplifiedx") ==
              LP_VIEWER_MODE_EXTENDED);
    check("parse ' simplified mode' -> Extended (fail-open)",
          lp_viewer_mode_parse(" simplified mode") ==
              LP_VIEWER_MODE_EXTENDED);

    /* Stored names. */
    check("name Simplified is 'simplified'",
          std::strcmp(lp_viewer_mode_name(LP_VIEWER_MODE_SIMPLIFIED),
                      "simplified") == 0);
    check("name Extended is 'extended'",
          std::strcmp(lp_viewer_mode_name(LP_VIEWER_MODE_EXTENDED),
                      "extended") == 0);

    /* Defaults bundle (D56.1 + D56.4). */
    LpModeDefaults d{};
    check("defaults Simplified rc 0",
          lp_viewer_mode_defaults(LP_VIEWER_MODE_SIMPLIFIED, &d) == 0);
    check("defaults Simplified far 64",
          nearf(d.draw_distance_meters, 64.0f));
    check("defaults Simplified first-person avatar visible",
          d.first_person_avatar_visible == 1);
    const float kSimOff[3] = {-2.0f, 0.0f, -0.4f};
    check("defaults Simplified rear offset (-2.0, 0, -0.4)",
          near3(d.camera_offset_rear_view, kSimOff));
    check("defaults Simplified offset scale 1.3",
          nearf(d.camera_offset_scale, 1.3f));
    check("defaults Extended rc 0",
          lp_viewer_mode_defaults(LP_VIEWER_MODE_EXTENDED, &d) == 0);
    check("defaults Extended far 128",
          nearf(d.draw_distance_meters, 128.0f));
    check("defaults Extended first-person avatar hidden",
          d.first_person_avatar_visible == 0);
    const float kExtOff[3] = {-3.0f, 0.0f, 0.75f};
    check("defaults Extended rear offset (-3.0, 0, 0.75)",
          near3(d.camera_offset_rear_view, kExtOff));
    check("defaults Extended offset scale 1.0",
          nearf(d.camera_offset_scale, 1.0f));
    check("defaults NULL out rc 1",
          lp_viewer_mode_defaults(LP_VIEWER_MODE_SIMPLIFIED,
                                  nullptr) == 1);
    check("defaults unknown mode rc 1",
          lp_viewer_mode_defaults(static_cast<LpViewerMode>(99),
                                  &d) == 1);

    /* Fresh default (D56.2 — parse != default). */
    LpViewerModeState fresh{};
    check("fresh rc 0", lp_viewer_mode_state_fresh(&fresh) == 0);
    check("fresh mode is Simplified",
          fresh.mode == LP_VIEWER_MODE_SIMPLIFIED);
    check("fresh first_run is true", fresh.first_run == 1);
    check("fresh NULL out rc 1",
          lp_viewer_mode_state_fresh(nullptr) == 1);

    /* Serialize — exact text (D56.5). */
    char text[128];
    check("serialize fresh rc 0",
          lp_viewer_mode_serialize(&fresh, text, sizeof(text)) == 0);
    check("serialize fresh exact text",
          std::strcmp(text, "# linkpoint-viewer-mode v1\n"
                            "mode=simplified\n"
                            "first_run=true\n") == 0);
    LpViewerModeState ext{LP_VIEWER_MODE_EXTENDED, 0};
    check("serialize extended/false rc 0",
          lp_viewer_mode_serialize(&ext, text, sizeof(text)) == 0);
    check("serialize extended/false exact text",
          std::strcmp(text, "# linkpoint-viewer-mode v1\n"
                            "mode=extended\n"
                            "first_run=false\n") == 0);
    check("serialize NULL state rc 1",
          lp_viewer_mode_serialize(nullptr, text, sizeof(text)) == 1);
    check("serialize NULL out rc 1",
          lp_viewer_mode_serialize(&fresh, nullptr,
                                   sizeof(text)) == 1);
    char small[8] = "XXXXXXX";
    check("serialize too-small buffer rc 2",
          lp_viewer_mode_serialize(&fresh, small, sizeof(small)) == 2);
    check("serialize too-small buffer leaves out untouched",
          std::strcmp(small, "XXXXXXX") == 0);

    /* Parse state — round-trip + corrupt-file behaviour. */
    LpViewerModeState st{};
    check("parse fresh text rc 0",
          lp_viewer_mode_parse_state(
              "# linkpoint-viewer-mode v1\nmode=simplified\n"
              "first_run=true\n", &st) == 0);
    check("parse fresh text round-trips",
          st.mode == LP_VIEWER_MODE_SIMPLIFIED && st.first_run == 1);
    check("parse extended/false text rc 0",
          lp_viewer_mode_parse_state(
              "# linkpoint-viewer-mode v1\nmode=extended\n"
              "first_run=false\n", &st) == 0);
    check("parse extended/false text round-trips",
          st.mode == LP_VIEWER_MODE_EXTENDED && st.first_run == 0);
    check("parse comments/blank/unknown lines ignored",
          lp_viewer_mode_parse_state(
              "# a comment\n\nmode=simplified\n# another\n"
              "unknown_key=zzz\nfirst_run=false\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_SIMPLIFIED &&
              st.first_run == 0);
    check("parse unknown mode fails open to Extended",
          lp_viewer_mode_parse_state("mode=basic\nfirst_run=false\n",
                                     &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED &&
              st.first_run == 0);
    check("parse empty mode value fails open to Extended",
          lp_viewer_mode_parse_state("mode=\nfirst_run=false\n",
                                     &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED &&
              st.first_run == 0);
    check("parse missing mode line fails open to Extended",
          lp_viewer_mode_parse_state("first_run=false\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED &&
              st.first_run == 0);
    check("parse missing first_run fails safe to true",
          lp_viewer_mode_parse_state("mode=extended\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED &&
              st.first_run == 1);
    check("parse first_run '0' -> false",
          lp_viewer_mode_parse_state("mode=simplified\nfirst_run=0\n",
                                     &st) == 0 &&
              st.mode == LP_VIEWER_MODE_SIMPLIFIED &&
              st.first_run == 0);
    check("parse first_run '1' -> true",
          lp_viewer_mode_parse_state("mode=simplified\nfirst_run=1\n",
                                     &st) == 0 && st.first_run == 1);
    check("parse first_run 'FALSE' (case) -> false",
          lp_viewer_mode_parse_state(
              "mode=simplified\nfirst_run=FALSE\n", &st) == 0 &&
              st.first_run == 0);
    check("parse first_run 'maybe' fails safe to true",
          lp_viewer_mode_parse_state(
              "mode=simplified\nfirst_run=maybe\n", &st) == 0 &&
              st.first_run == 1);
    check("parse 'mode = simplified' (spaces) -> Simplified",
          lp_viewer_mode_parse_state("mode = simplified\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_SIMPLIFIED);
    check("parse line without '=' ignored",
          lp_viewer_mode_parse_state(
              "garbage line\nmode=extended\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED);
    check("parse inline comment NOT stripped (faithful to base)",
          lp_viewer_mode_parse_state(
              "mode=simplified # note\n", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED);
    check("parse NULL text is the fresh default",
          lp_viewer_mode_parse_state(nullptr, &st) == 0 &&
              st.mode == LP_VIEWER_MODE_SIMPLIFIED &&
              st.first_run == 1);
    check("parse empty text is Extended + first_run true",
          lp_viewer_mode_parse_state("", &st) == 0 &&
              st.mode == LP_VIEWER_MODE_EXTENDED &&
              st.first_run == 1);
    check("parse NULL out rc 1",
          lp_viewer_mode_parse_state("mode=simplified\n",
                                     nullptr) == 1);

    /* Far flips 64 / 128 / 64 (the agentUpdate far flow). */
    LpModeDefaults f{};
    lp_viewer_mode_defaults(LP_VIEWER_MODE_SIMPLIFIED, &f);
    check("far Simplified 64", nearf(f.draw_distance_meters, 64.0f));
    lp_viewer_mode_defaults(LP_VIEWER_MODE_EXTENDED, &f);
    check("far Extended 128", nearf(f.draw_distance_meters, 128.0f));
    lp_viewer_mode_defaults(LP_VIEWER_MODE_SIMPLIFIED, &f);
    check("far back to Simplified 64",
          nearf(f.draw_distance_meters, 64.0f));

    /* First-run clear-on-login model (D56.3): the transition
     * itself happens inside connect(); the harness models it —
     * a fresh state, first_run cleared, mode untouched. */
    LpViewerModeState logged_in{};
    lp_viewer_mode_state_fresh(&logged_in);
    check("model: fresh state first_run pending",
          logged_in.first_run == 1);
    logged_in.first_run = 0; /* connect() clears it */
    check("model: clear-on-login keeps Simplified mode",
          logged_in.mode == LP_VIEWER_MODE_SIMPLIFIED &&
              logged_in.first_run == 0);
    char logged_text[128];
    check("model: cleared state serializes first_run=false",
          lp_viewer_mode_serialize(&logged_in, logged_text,
                                   sizeof(logged_text)) == 0 &&
              std::strcmp(logged_text,
                          "# linkpoint-viewer-mode v1\n"
                          "mode=simplified\n"
                          "first_run=false\n") == 0);

    /* first_login vs first-run separation (D56.3): the grid
     * flag is unknown (-1) while the install flag is pending. */
    check("login first_login unknown (-1) while first_run pending",
          lp_login_first_login() == -1 && fresh.first_run == 1);
    check("login first_login is -1 with no session",
          lp_login_first_login() == -1);

    /* Session verbs fail honestly vs the stub. */
    LpViewerModeState got{};
    check("get fills fresh default + LP_NOT_LINKED",
          lp_viewer_mode_get(&got) == LP_NOT_LINKED &&
              got.mode == LP_VIEWER_MODE_SIMPLIFIED &&
              got.first_run == 1);
    check("get NULL out is LP_INVALID_ARGUMENT",
          lp_viewer_mode_get(nullptr) == LP_INVALID_ARGUMENT);
    check("set Simplified is LP_NOT_LINKED",
          lp_viewer_mode_set(LP_VIEWER_MODE_SIMPLIFIED) ==
              LP_NOT_LINKED);
    check("set Extended is LP_NOT_LINKED",
          lp_viewer_mode_set(LP_VIEWER_MODE_EXTENDED) ==
              LP_NOT_LINKED);
    check("set unknown mode is LP_INVALID_ARGUMENT",
          lp_viewer_mode_set(static_cast<LpViewerMode>(99)) ==
              LP_INVALID_ARGUMENT);
    check("load stored text is LP_NOT_LINKED",
          lp_viewer_mode_load("mode=extended\nfirst_run=false\n") ==
              LP_NOT_LINKED);
    check("load NULL (fresh install) is LP_NOT_LINKED",
          lp_viewer_mode_load(nullptr) == LP_NOT_LINKED);
    char session_text[128];
    check("text fills fresh text + LP_NOT_LINKED",
          lp_viewer_mode_text(session_text, sizeof(session_text)) ==
                  LP_NOT_LINKED &&
              std::strcmp(session_text,
                          "# linkpoint-viewer-mode v1\n"
                          "mode=simplified\n"
                          "first_run=true\n") == 0);
    check("text NULL out is LP_INVALID_ARGUMENT",
          lp_viewer_mode_text(nullptr, sizeof(session_text)) ==
              LP_INVALID_ARGUMENT);
    char tiny[8] = "YYYYYYY";
    check("text too-small buffer is LP_INVALID_ARGUMENT",
          lp_viewer_mode_text(tiny, sizeof(tiny)) ==
              LP_INVALID_ARGUMENT);
    check("text too-small buffer leaves out untouched",
          std::strcmp(tiny, "YYYYYYY") == 0);
    float far = 0.0f;
    check("far fills fresh-install 64.0f + LP_NOT_LINKED",
          lp_viewer_mode_far(&far) == LP_NOT_LINKED &&
              nearf(far, 64.0f));
    check("far NULL out is LP_INVALID_ARGUMENT",
          lp_viewer_mode_far(nullptr) == LP_INVALID_ARGUMENT);
    check("clear_first_run is LP_NOT_LINKED",
          lp_viewer_mode_clear_first_run() == LP_NOT_LINKED);

    std::printf("u56 viewer mode: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
