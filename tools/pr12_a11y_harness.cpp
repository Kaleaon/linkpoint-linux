/*
 * pr12_a11y_harness — non-Qt check of the linkpoint-base C ABI
 * PR #12 ACCESSIBLE FORM CONTROLS + LIVE-REGION SEMANTICS surface
 * (mirror cycle 90, Dec 3, 2026: Android merge 6f17fea9,
 * "feat(a11y): add accessible form controls and live-region
 * semantics across Compose UI", PR #12, 19 files, +1815/-651;
 * the full diff was read via the GitHub API this cycle, see
 * docs/PR12-A11Y-FORM-CONTROLS-PARAMETERS.md and the header
 * comment in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE helpers (slider formatting, milestone state,
 * progress fraction, milestone colours, chat authorship /
 * header / body / row / coalesced text) are computed by the
 * stub FOR REAL and are checked against the trunk's vectors
 * verbatim (AccessibleControls.kt + AccessibleControlsTest.kt
 * at 6f17fea9). The session verbs (announce, text-input
 * focus, coalescer) fail honestly (LP_NOT_LINKED) with the
 * usual echoes — an echo, never a live AT-SPI session, Qt
 * widget, or Filament engine. The trunk test's coalescer
 * vectors (suppress scrollback, ignore outgoing + muted,
 * burst coalescing) are real-.so checks, not probed here.
 *
 * Traps this harness pins (do not "fix" them): slider
 * rounding is Kotlin's roundToInt (half UP toward +inf:
 * -28.5 -> -28), NOT C roundf (half away from zero:
 * -28.5 -> -29); PERCENT takes a NORMALIZED value (0..1),
 * every other unit takes the domain value directly; there
 * is NO ARC slider unit (the brief's "integer/ARC" is the
 * trunk's INTEGER); the Linux target floor is 44 px, NOT
 * the trunk's 48 dp — 48 dp is carried for reference only;
 * milestone-colour ratios are asserted at the trunk test's
 * slack (>= 4.45 text / >= 2.95 icon+border) because
 * 8-bit quantisation can land a hair under 4.5 / 3.0;
 * the 240-combination claim is trunk-measured, never
 * carried as Linux-measured; a coalescer's FIRST ingest
 * announces nothing (scrollback baseline), and its
 * session verbs fail honestly until the base exports
 * the ABI.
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

static void check_str(const char* name, const char* got,
                      const char* expected) {
    int ok = got != nullptr && expected != nullptr &&
             std::strcmp(got, expected) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                expected != nullptr ? expected : "<null>");
    if (!ok) failures++;
}

static int feq(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

int main(void) {
    char buf[1024];
    int rc = 0;

    /* ---- F1 constants: trunk row 48 dp, Linux floor 44 px -------- */
    check("F1 row minimum is the trunk 48 dp",
          LP_A11Y_MIN_ROW_HEIGHT_DP == 48);
    check("F1 Linux target floor is 44 px (not 48)",
          LP_A11Y_MIN_TARGET_PX == 44);
    check("F1 chat throttle is 1500 ms",
          LP_A11Y_CHAT_ANNOUNCE_THROTTLE_MS == 1500L);
    check("F1 roles are 0..4 switch/checkbox/radio/button/slider",
          LP_A11Y_ROLE_SWITCH == 0 && LP_A11Y_ROLE_CHECKBOX == 1 &&
          LP_A11Y_ROLE_RADIO == 2 && LP_A11Y_ROLE_BUTTON == 3 &&
          LP_A11Y_ROLE_SLIDER == 4);
    check("F1 live regions none/polite/assertive are 0/1/2",
          LP_A11Y_LIVE_NONE == 0 && LP_A11Y_LIVE_POLITE == 1 &&
          LP_A11Y_LIVE_ASSERTIVE == 2);
    check("F1 slider units are 0..6 with INTEGER last, no ARC",
          LP_SLIDER_UNIT_PERCENT == 0 && LP_SLIDER_UNIT_DEGREES == 1 &&
          LP_SLIDER_UNIT_MEGABYTES == 2 &&
          LP_SLIDER_UNIT_MILLIMETERS == 3 &&
          LP_SLIDER_UNIT_METERS == 4 &&
          LP_SLIDER_UNIT_MULTIPLIER == 5 &&
          LP_SLIDER_UNIT_INTEGER == 6);
    check("F1 contrast floors reuse the theme constants",
          LP_THEME_WCAG_AA_TEXT == 4.5 &&
          LP_THEME_WCAG_AA_CHROME == 3.0);

    /* ---- F2 slider formatting: the trunk test's 10 vectors -------- */
    rc = lp_a11y_format_slider_value(0.75f, LP_SLIDER_UNIT_PERCENT,
                                     buf, sizeof(buf));
    check("F2 percent 0.75 -> rc LP_OK", rc == LP_OK);
    check_str("F2 percent 0.75 -> \"75%\"", buf, "75%");
    lp_a11y_format_slider_value(0.0f, LP_SLIDER_UNIT_PERCENT,
                                buf, sizeof(buf));
    check_str("F2 percent 0 -> \"0%\"", buf, "0%");
    lp_a11y_format_slider_value(1.0f, LP_SLIDER_UNIT_PERCENT,
                                buf, sizeof(buf));
    check_str("F2 percent 1 -> \"100%\"", buf, "100%");
    lp_a11y_format_slider_value(15.2f, LP_SLIDER_UNIT_DEGREES,
                                buf, sizeof(buf));
    check_str("F2 degrees 15.2 -> \"15\xC2\xB0\"", buf, "15\xC2\xB0");
    lp_a11y_format_slider_value(-28.1f, LP_SLIDER_UNIT_DEGREES,
                                buf, sizeof(buf));
    check_str("F2 degrees -28.1 -> \"-28\xC2\xB0\"", buf, "-28\xC2\xB0");
    lp_a11y_format_slider_value(256.0f, LP_SLIDER_UNIT_MEGABYTES,
                                buf, sizeof(buf));
    check_str("F2 megabytes 256 -> \"256 MB\"", buf, "256 MB");
    lp_a11y_format_slider_value(64.0f, LP_SLIDER_UNIT_MILLIMETERS,
                                buf, sizeof(buf));
    check_str("F2 millimeters 64 -> \"64.0 mm\"", buf, "64.0 mm");
    lp_a11y_format_slider_value(4.5f, LP_SLIDER_UNIT_METERS,
                                buf, sizeof(buf));
    check_str("F2 meters 4.5 -> \"4.5 m\"", buf, "4.5 m");
    lp_a11y_format_slider_value(1.25f, LP_SLIDER_UNIT_MULTIPLIER,
                                buf, sizeof(buf));
    check_str("F2 multiplier 1.25 -> \"1.25x\"", buf, "1.25x");
    lp_a11y_format_slider_value(120000.0f, LP_SLIDER_UNIT_INTEGER,
                                buf, sizeof(buf));
    check_str("F2 integer 120000 -> \"120000\"", buf, "120000");

    /* ---- F3 Kotlin rounding rule (halves) + error cases ---------- */
    lp_a11y_format_slider_value(-28.5f, LP_SLIDER_UNIT_DEGREES,
                                buf, sizeof(buf));
    check_str("F3 degrees -28.5 -> \"-28\xC2\xB0\" (Kotlin half-up)",
              buf, "-28\xC2\xB0");
    lp_a11y_format_slider_value(0.025f, LP_SLIDER_UNIT_PERCENT,
                                buf, sizeof(buf));
    check_str("F3 percent 0.025 -> \"3%\" (2.5 rounds up)", buf, "3%");
    lp_a11y_format_slider_value(-0.5f, LP_SLIDER_UNIT_DEGREES,
                                buf, sizeof(buf));
    check_str("F3 degrees -0.5 -> \"0\xC2\xB0\" (Kotlin half-up)",
              buf, "0\xC2\xB0");
    check("F3 unknown unit -> LP_INVALID_ARGUMENT",
          lp_a11y_format_slider_value(1.0f, 99, buf, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("F3 NULL out -> LP_INVALID_ARGUMENT",
          lp_a11y_format_slider_value(1.0f, LP_SLIDER_UNIT_PERCENT,
                                      nullptr, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("F3 tiny buffer -> LP_INVALID_ARGUMENT",
          lp_a11y_format_slider_value(120000.0f,
                                      LP_SLIDER_UNIT_INTEGER,
                                      buf, 4) == LP_INVALID_ARGUMENT);

    /* ---- F4 milestone states: the trunk test's vectors ------------ */
    const int kThresholds[4] = {10, 45, 75, 100};
    check("F4 0%: milestone 0 In progress",
          lp_a11y_milestone_state(0, kThresholds, 4, 0, 0) ==
              LP_A11Y_MILESTONE_IN_PROGRESS);
    check("F4 0%: milestone 1 Pending",
          lp_a11y_milestone_state(1, kThresholds, 4, 0, 0) ==
              LP_A11Y_MILESTONE_PENDING);
    check("F4 50%: milestone 0 Completed",
          lp_a11y_milestone_state(0, kThresholds, 4, 50, 0) ==
              LP_A11Y_MILESTONE_COMPLETED);
    check("F4 50%: milestone 1 In progress",
          lp_a11y_milestone_state(1, kThresholds, 4, 50, 0) ==
              LP_A11Y_MILESTONE_IN_PROGRESS);
    check("F4 50%: milestone 2 Pending",
          lp_a11y_milestone_state(2, kThresholds, 4, 50, 0) ==
              LP_A11Y_MILESTONE_PENDING);
    check("F4 50%: milestone 3 Pending",
          lp_a11y_milestone_state(3, kThresholds, 4, 50, 0) ==
              LP_A11Y_MILESTONE_PENDING);
    check("F4 50% failed: milestone 0 stays Completed",
          lp_a11y_milestone_state(0, kThresholds, 4, 50, 1) ==
              LP_A11Y_MILESTONE_COMPLETED);
    check("F4 50% failed: active milestone 1 Failed",
          lp_a11y_milestone_state(1, kThresholds, 4, 50, 1) ==
              LP_A11Y_MILESTONE_FAILED);
    check("F4 50% failed: milestone 2 stays Pending",
          lp_a11y_milestone_state(2, kThresholds, 4, 50, 1) ==
              LP_A11Y_MILESTONE_PENDING);
    int all_completed = 1;
    for (int i = 0; i < 4; i++) {
        if (lp_a11y_milestone_state(i, kThresholds, 4, 100, 0) !=
            LP_A11Y_MILESTONE_COMPLETED)
            all_completed = 0;
    }
    check("F4 100%: every milestone Completed", all_completed);
    check("F4 empty thresholds -> Pending",
          lp_a11y_milestone_state(0, kThresholds, 0, 50, 0) ==
              LP_A11Y_MILESTONE_PENDING);
    check("F4 empty thresholds + failed -> Failed",
          lp_a11y_milestone_state(0, kThresholds, 0, 50, 1) ==
              LP_A11Y_MILESTONE_FAILED);
    check("F4 out-of-range index -> Pending",
          lp_a11y_milestone_state(4, kThresholds, 4, 50, 0) ==
              LP_A11Y_MILESTONE_PENDING);
    check("F4 out-of-range index + failed -> Failed",
          lp_a11y_milestone_state(9, kThresholds, 4, 50, 1) ==
              LP_A11Y_MILESTONE_FAILED);
    check("F4 NULL thresholds with count > 0 -> -1",
          lp_a11y_milestone_state(0, nullptr, 4, 50, 0) == -1);
    check("F4 negative count -> -1",
          lp_a11y_milestone_state(0, kThresholds, -1, 50, 0) == -1);
    check_str("F4 name Completed",
              lp_a11y_milestone_state_name(
                  LP_A11Y_MILESTONE_COMPLETED), "Completed");
    check_str("F4 name In progress",
              lp_a11y_milestone_state_name(
                  LP_A11Y_MILESTONE_IN_PROGRESS), "In progress");
    check_str("F4 name Pending",
              lp_a11y_milestone_state_name(
                  LP_A11Y_MILESTONE_PENDING), "Pending");
    check_str("F4 name Failed",
              lp_a11y_milestone_state_name(
                  LP_A11Y_MILESTONE_FAILED), "Failed");
    check("F4 unknown state name -> NULL",
          lp_a11y_milestone_state_name(99) == nullptr);

    /* ---- F5 determinate progress fraction ------------------------- */
    check("F5 percent 50 -> 0.5",
          feq(lp_a11y_progress_fraction(50), 0.5f, 0.0001f));
    check("F5 percent 0 -> 0.0",
          feq(lp_a11y_progress_fraction(0), 0.0f, 0.0001f));
    check("F5 percent 100 -> 1.0",
          feq(lp_a11y_progress_fraction(100), 1.0f, 0.0001f));
    check("F5 percent -5 clamps to 0.0",
          feq(lp_a11y_progress_fraction(-5), 0.0f, 0.0001f));
    check("F5 percent 150 clamps to 1.0",
          feq(lp_a11y_progress_fraction(150), 1.0f, 0.0001f));

    /* ---- F6 milestone colours: composition + contrast floors ------ */
    const uint32_t kSurface = 0xFFFFFFFFu;
    const uint32_t kSurfaceVariant = 0xFFE0E0E0u;
    const uint32_t kOnSurface = 0xFF000000u;
    const uint32_t kOnSurfaceVariant = 0xFF555555u;
    const uint32_t kPrimary = 0xFF0000FFu;
    const uint32_t kError = 0xFFB00020u;
    const uint32_t kOutlineVariant = 0xFF888888u;
    LpA11yMilestoneColors colors;
    double ratio = 0.0;
    rc = lp_a11y_milestone_colors(0, 0, kSurface, kSurfaceVariant,
                                  kOnSurface, kOnSurfaceVariant,
                                  kPrimary, kError, kOutlineVariant,
                                  &colors);
    check("F6 unreached colours -> LP_OK", rc == LP_OK);
    check("F6 unreached item background is transparent",
          colors.item_background == 0x00000000u);
    check("F6 unreached effective background is the surface",
          colors.effective_background == kSurface);
    lp_theme_contrast_ratio(colors.text_tint,
                            colors.effective_background, &ratio);
    check("F6 unreached text contrast >= 4.45 (trunk slack)",
          ratio >= 4.45);
    lp_theme_contrast_ratio(colors.icon_tint,
                            colors.effective_background, &ratio);
    check("F6 unreached icon contrast >= 2.95 (trunk slack)",
          ratio >= 2.95);
    lp_theme_contrast_ratio(colors.border_color, kSurface, &ratio);
    check("F6 unreached border vs surface >= 2.95",
          ratio >= 2.95);
    lp_theme_contrast_ratio(colors.border_color,
                            colors.effective_background, &ratio);
    check("F6 unreached border vs effective bg >= 2.95",
          ratio >= 2.95);

    uint32_t expected_blend = 0;
    lp_theme_blend(kSurface, kSurfaceVariant, 0.5f, &expected_blend);
    rc = lp_a11y_milestone_colors(1, 0, kSurface, kSurfaceVariant,
                                  kOnSurface, kOnSurfaceVariant,
                                  kPrimary, kError, kOutlineVariant,
                                  &colors);
    check("F6 reached colours -> LP_OK", rc == LP_OK);
    check("F6 reached item background carries 0x80 alpha",
          (colors.item_background >> 24) == 0x80u);
    check("F6 reached item background keeps the variant rgb",
          (colors.item_background & 0x00FFFFFFu) ==
              (kSurfaceVariant & 0x00FFFFFFu));
    check("F6 reached effective bg is the 0.5 blend",
          colors.effective_background == expected_blend);
    lp_theme_contrast_ratio(colors.text_tint,
                            colors.effective_background, &ratio);
    check("F6 reached text contrast >= 4.45 (trunk slack)",
          ratio >= 4.45);
    lp_theme_contrast_ratio(colors.icon_tint,
                            colors.effective_background, &ratio);
    check("F6 reached icon contrast >= 2.95 (trunk slack)",
          ratio >= 2.95);
    lp_theme_contrast_ratio(colors.border_color, kSurface, &ratio);
    check("F6 reached border vs surface >= 2.95", ratio >= 2.95);
    lp_theme_contrast_ratio(colors.border_color,
                            colors.effective_background, &ratio);
    check("F6 reached border vs effective bg >= 2.95",
          ratio >= 2.95);

    rc = lp_a11y_milestone_colors(1, 1, kSurface, kSurfaceVariant,
                                  kOnSurface, kOnSurfaceVariant,
                                  kPrimary, kError, kOutlineVariant,
                                  &colors);
    check("F6 reached+failed colours -> LP_OK", rc == LP_OK);
    check("F6 reached+failed item background carries 0x80 alpha",
          (colors.item_background >> 24) == 0x80u);
    lp_theme_contrast_ratio(colors.text_tint,
                            colors.effective_background, &ratio);
    check("F6 reached+failed text contrast >= 4.45",
          ratio >= 4.45);
    lp_theme_contrast_ratio(colors.icon_tint,
                            colors.effective_background, &ratio);
    check("F6 reached+failed icon contrast >= 2.95",
          ratio >= 2.95);
    lp_theme_contrast_ratio(colors.border_color, kSurface, &ratio);
    check("F6 reached+failed border vs surface >= 2.95",
          ratio >= 2.95);
    check("F6 NULL out -> LP_INVALID_ARGUMENT",
          lp_a11y_milestone_colors(0, 0, kSurface, kSurfaceVariant,
                                   kOnSurface, kOnSurfaceVariant,
                                   kPrimary, kError, kOutlineVariant,
                                   nullptr) == LP_INVALID_ARGUMENT);

    /* ---- F7 chat authorship / header / body / row ----------------- */
    rc = lp_a11y_chat_authorship_prefix(1, buf, sizeof(buf));
    check("F7 outgoing prefix rc LP_OK", rc == LP_OK);
    check_str("F7 outgoing prefix is \"You\"", buf, "You");
    lp_a11y_chat_authorship_prefix(0, buf, sizeof(buf));
    check_str("F7 incoming prefix is \"Incoming\"", buf, "Incoming");
    rc = lp_a11y_format_chat_sender_header(1, "Alex Resident",
                                           buf, sizeof(buf));
    check("F7 sender header rc LP_OK", rc == LP_OK);
    check_str("F7 outgoing header", buf,
              "You \xC2\xB7 Alex Resident");
    lp_a11y_format_chat_sender_header(0, "Sam Builder",
                                      buf, sizeof(buf));
    check_str("F7 incoming header", buf,
              "Incoming \xC2\xB7 Sam Builder");
    lp_a11y_format_chat_sender_header(1, "", buf, sizeof(buf));
    check_str("F7 blank sender -> bare prefix", buf, "You");
    lp_a11y_format_chat_sender_header(1, "you", buf, sizeof(buf));
    check_str("F7 sender equal to prefix (ignore-case) -> bare",
              buf, "You");
    lp_a11y_format_chat_sender_header(0, "INCOMING", buf, sizeof(buf));
    check_str("F7 sender equal to prefix upper-case -> bare",
              buf, "Incoming");
    lp_a11y_format_chat_body_text(LP_A11Y_CHAT_LOCAL, 2, "Welcome!",
                                  buf, sizeof(buf));
    check_str("F7 LOCAL shout body", buf, "(shouts) Welcome!");
    lp_a11y_format_chat_body_text(LP_A11Y_CHAT_LOCAL, 0, "psst",
                                  buf, sizeof(buf));
    check_str("F7 LOCAL whisper body", buf, "(whispers) psst");
    lp_a11y_format_chat_body_text(LP_A11Y_CHAT_LOCAL, 1, "Hello",
                                  buf, sizeof(buf));
    check_str("F7 LOCAL say body is unchanged", buf, "Hello");
    lp_a11y_format_chat_body_text(LP_A11Y_CHAT_IM, 0, "Want to TP?",
                                  buf, sizeof(buf));
    check_str("F7 IM body is unchanged", buf, "Want to TP?");
    rc = lp_a11y_format_chat_row_announcement(
        0, LP_A11Y_CHAT_LOCAL, "Sam Builder", 2, "Welcome!",
        "12:30 PM", buf, sizeof(buf));
    check("F7 row announcement rc LP_OK", rc == LP_OK);
    check_str("F7 row announcement", buf,
              "Incoming \xC2\xB7 Sam Builder, 12:30 PM: "
              "(shouts) Welcome!");
    check("F7 header NULL from_name -> LP_INVALID_ARGUMENT",
          lp_a11y_format_chat_sender_header(0, nullptr, buf,
                                           sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("F7 body NULL text -> LP_INVALID_ARGUMENT",
          lp_a11y_format_chat_body_text(LP_A11Y_CHAT_LOCAL, 1,
                                        nullptr, buf,
                                        sizeof(buf)) ==
              LP_INVALID_ARGUMENT);

    /* ---- F8 coalesced announcement text --------------------------- */
    LpChatEntry empty_list[1];
    rc = lp_a11y_format_coalesced_chat_announcement(empty_list, 0,
                                                    buf, sizeof(buf));
    check("F8 empty list -> LP_OK + empty string",
          rc == LP_OK && buf[0] == '\0');
    LpChatEntry single_im;
    std::memset(&single_im, 0, sizeof(single_im));
    single_im.id = 13;
    single_im.kind = LP_A11Y_CHAT_IM;
    std::strncpy(single_im.from_name, "Alice",
                 sizeof(single_im.from_name) - 1);
    std::strncpy(single_im.text, "Want to TP?",
                 sizeof(single_im.text) - 1);
    rc = lp_a11y_format_coalesced_chat_announcement(&single_im, 1,
                                                    buf, sizeof(buf));
    check("F8 single IM rc LP_OK", rc == LP_OK);
    check_str("F8 single IM", buf,
              "Incoming message from Alice: Want to TP?");
    LpChatEntry single_system = single_im;
    single_system.kind = LP_A11Y_CHAT_SYSTEM;
    std::strncpy(single_system.text, "Grid restart in 5 minutes",
                 sizeof(single_system.text) - 1);
    lp_a11y_format_coalesced_chat_announcement(&single_system, 1,
                                              buf, sizeof(buf));
    check_str("F8 single SYSTEM", buf,
              "System notice: Grid restart in 5 minutes");
    LpChatEntry single_local = single_im;
    single_local.kind = LP_A11Y_CHAT_LOCAL;
    single_local.chat_type = 2;
    std::strncpy(single_local.from_name, "Bob",
                 sizeof(single_local.from_name) - 1);
    std::strncpy(single_local.text, "Second line",
                 sizeof(single_local.text) - 1);
    lp_a11y_format_coalesced_chat_announcement(&single_local, 1,
                                              buf, sizeof(buf));
    check_str("F8 single LOCAL shout keeps the voice prefix", buf,
              "Incoming from Bob: (shouts) Second line");
    LpChatEntry burst[2];
    std::memset(burst, 0, sizeof(burst));
    burst[0].id = 14;
    burst[0].kind = LP_A11Y_CHAT_LOCAL;
    burst[0].chat_type = 1; /* say: the trunk test's ChatEntry
                               default is NOT whisper (0) */
    std::strncpy(burst[0].from_name, "Bob",
                 sizeof(burst[0].from_name) - 1);
    std::strncpy(burst[0].text, "First line",
                 sizeof(burst[0].text) - 1);
    burst[1].id = 15;
    burst[1].kind = LP_A11Y_CHAT_LOCAL;
    burst[1].chat_type = 1; /* say, as above */
    std::strncpy(burst[1].from_name, "Bob",
                 sizeof(burst[1].from_name) - 1);
    std::strncpy(burst[1].text, "Second line",
                 sizeof(burst[1].text) - 1);
    rc = lp_a11y_format_coalesced_chat_announcement(burst, 2,
                                                    buf, sizeof(buf));
    check("F8 burst rc LP_OK", rc == LP_OK);
    check_str("F8 burst of 2", buf,
              "2 new messages. Latest from Bob: Second line");
    LpChatEntry blank_sender = single_im;
    blank_sender.from_name[0] = '\0';
    lp_a11y_format_coalesced_chat_announcement(&blank_sender, 1,
                                              buf, sizeof(buf));
    check_str("F8 blank sender -> \"Unknown\"", buf,
              "Incoming message from Unknown: Want to TP?");
    check("F8 NULL entries with count > 0 -> LP_INVALID_ARGUMENT",
          lp_a11y_format_coalesced_chat_announcement(
              nullptr, 2, buf, sizeof(buf)) == LP_INVALID_ARGUMENT);
    check("F8 negative count -> LP_INVALID_ARGUMENT",
          lp_a11y_format_coalesced_chat_announcement(
              burst, -1, buf, sizeof(buf)) == LP_INVALID_ARGUMENT);

    /* ---- F9 session verbs fail honestly (base_not_linked) --------- */
    LpChatAnnouncementCoalescer* coalescer =
        lp_a11y_coalescer_create(LP_A11Y_CHAT_ANNOUNCE_THROTTLE_MS);
    check("F9 coalescer create -> NULL (stub)", coalescer == nullptr);
    lp_a11y_coalescer_destroy(nullptr); /* no-op, must not crash */
    check("F9 coalescer destroy(NULL) is a no-op", 1);
    check("F9 coalescer ingest -> LP_NOT_LINKED",
          lp_a11y_coalescer_ingest(nullptr, burst, 2, nullptr, 0) ==
              LP_NOT_LINKED);
    check("F9 coalescer remaining delay -> -1",
          lp_a11y_coalescer_remaining_delay_ms(nullptr, 2600L) == -1);
    check("F9 coalescer flush -> LP_NOT_LINKED",
          lp_a11y_coalescer_flush(nullptr, 3500L, 1, buf,
                                  sizeof(buf)) == LP_NOT_LINKED);
    check("F9 coalescer has_pending -> 0",
          lp_a11y_coalescer_has_pending(nullptr) == 0);
    check("F9 announce polite -> LP_NOT_LINKED",
          lp_a11y_announce(LP_A11Y_LIVE_POLITE, "3 results found") ==
              LP_NOT_LINKED);
    check("F9 announce assertive -> LP_NOT_LINKED",
          lp_a11y_announce(LP_A11Y_LIVE_ASSERTIVE,
                           "Script permission request") ==
              LP_NOT_LINKED);
    check("F9 text-input focus set -> LP_NOT_LINKED",
          lp_a11y_text_input_focus_set(1) == LP_NOT_LINKED);
    check("F9 text-input focus cleanup -> LP_NOT_LINKED",
          lp_a11y_text_input_focus_cleanup() == LP_NOT_LINKED);

    std::printf("pr12_a11y_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
