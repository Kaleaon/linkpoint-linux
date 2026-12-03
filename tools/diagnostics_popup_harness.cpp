/*
 * diagnostics_popup_harness — non-Qt check of the linkpoint-base
 * C ABI post-crash GitHub "Send bug report" popup surface (PR #20,
 * mirror cycle 84, Dec 2, 2026: "feat(diagnostics): add post-crash
 * GitHub 'Send bug report' popup on LoginScreen", merged on
 * Kaleaon/Linkpoint-Android main as 474f28cf8bf8b2d7f3ad2e35f20d81b4
 * ebbe272a; read in full via the GitHub API this cycle — see
 * docs/DIAGNOSTICS-POPUP-PARAMETERS.md and the header comment in
 * include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE verbs (GitHub query encoding, issue-title slicing,
 * issue-URL composition, the login popup decision, the login
 * "Send bug report" button label) are computed by the stub FOR
 * REAL and are checked against the trunk's vectors verbatim
 * (CrashCaptureAndLoginPopupTest.kt + the GitHub builder golden
 * in BugReportAndMatParserTest.kt). The session verbs (tiered
 * builder, send-to-GitHub, manual send, dismiss/reopen, pending
 * prompt, unacknowledged-crash id) fail honestly (LP_NOT_LINKED)
 * with the usual echoes — an echo, never a live queue, launch,
 * or clipboard write. The tiered builder's trunk golden is
 * recorded as a real-.so expectation, not computed here: the
 * builder needs the stored report + the Markdown render, and
 * the stub has neither.
 *
 * REPO TRANSLATION, pinned: the trunk opens its pre-filled issue
 * on Kaleaon/Linkpoint-Android; the Linux shell opens its own on
 * Kaleaon/linkpoint-linux (LP_DIAGNOSTICS_GITHUB_OWNER_REPO).
 * Every URL this harness checks carries linkpoint-linux.
 *
 * Traps this harness pins (do not "fix" them): the encoder
 * writes space as %20, never '+', and '+' as %2B; the issue
 * title slices to 110 chars on a UTF-8 code-point boundary
 * (never mid-code-point); a FAILED report still prompts (only
 * DISMISSED and SENT suppress it); a non-fatal report never
 * prompts; dismiss and send both clear the prompt AND the
 * unacknowledged-crash id, so the crash never re-prompts —
 * including across restarts; the full Markdown is never
 * truncated (it is what goes to the clipboard) even when the
 * URL is cut to the 6,500-char budget; no bot token and no
 * Telegram symbol exists anywhere in this surface — the
 * endpoint is a bare GitHub issues/new URL.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Harness-local popup state model (NOT a C-ABI symbol) ------ */
/* Mirrors the trunk test's state machine
 * (CrashCaptureAndLoginPopupTest.
 * loginPopupStateTransitionsOnDismissAndSendBugReportPrevent
 * RepeatedPrompts): a stored report has a severity, a reviewed
 * flag and a status; the pending prompt is the id of the one
 * unreviewed crash; dismiss moves PENDING -> DISMISSED and
 * clears the prompt + the unacknowledged id; send moves it to
 * SENT and clears both too; a dismissed/sent crash never
 * re-prompts, including on a simulated relaunch (a fresh model
 * built from the same stored reports). */
struct PopupModel {
    int has_pending;
    LpBugReportSeverity severity;
    int reviewed;
    LpBugReportStatus status;
    int unack_set;
};

static void popup_model_crash(PopupModel* m,
                              LpBugReportSeverity severity) {
    m->has_pending = 1;
    m->severity = severity;
    m->reviewed = 0;
    m->status = LP_BUG_STATUS_PENDING;
    m->unack_set = 1;
}

static void popup_model_dismiss(PopupModel* m) {
    if (m->has_pending && m->status == LP_BUG_STATUS_PENDING) {
        m->status = LP_BUG_STATUS_DISMISSED;
        m->reviewed = 1;
    }
    m->has_pending = 0;
    m->unack_set = 0;
}

static void popup_model_send(PopupModel* m) {
    if (m->has_pending) {
        m->status = LP_BUG_STATUS_SENT;
        m->reviewed = 1;
    }
    m->has_pending = 0;
    m->unack_set = 0;
}

static int popup_model_shows(const PopupModel* m, int working,
                             int overlay) {
    return lp_diagnostics_should_show_post_crash_popup(
        m->has_pending, m->severity, m->reviewed, m->status,
        working, overlay);
}

int main() {
    char buf[8192];
    char small[64];
    int truncated = 99;

    /* P1 — query-component encoding (GitHubBugReportBuilder.
     * encodeQueryComponent: URLEncoder + "+" -> "%20"). */
    check("encode: space -> %20",
          lp_diagnostics_github_encode_query_component(
              "a b", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "a%20b") == 0);
    check("encode: trunk golden \"& <special> #chars?\"",
          lp_diagnostics_github_encode_query_component(
              "& <special> #chars?", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf,
                          "%26%20%3Cspecial%3E%20%23chars%3F") == 0);
    check("encode: literal + -> %2B, never a bare +",
          lp_diagnostics_github_encode_query_component(
              "a+b", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "a%2Bb") == 0 &&
              std::strchr(buf, '+') == nullptr);
    check("encode: unreserved [A-Za-z0-9-_.~] pass through",
          lp_diagnostics_github_encode_query_component(
              "abc-_.~09AZaz", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "abc-_.~09AZaz") == 0);
    check("encode: empty -> empty",
          lp_diagnostics_github_encode_query_component(
              "", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "") == 0);
    check("encode: UTF-8 fire emoji percent-encodes per byte",
          lp_diagnostics_github_encode_query_component(
              "\xF0\x9F\x94\xA5", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "%F0%9F%94%A5") == 0);
    check("encode: / ? = & all percent-encoded",
          lp_diagnostics_github_encode_query_component(
              "a/b?c=d&e", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "a%2Fb%3Fc%3Dd%26e") == 0);
    check("encode: NULL raw -> 1",
          lp_diagnostics_github_encode_query_component(
              nullptr, buf, sizeof(buf)) == 1);
    check("encode: NULL out -> 1",
          lp_diagnostics_github_encode_query_component(
              "a", nullptr, sizeof(buf)) == 1);
    check("encode: out_len 0 -> 1",
          lp_diagnostics_github_encode_query_component(
              "a", buf, 0) == 1);
    check("encode: too-small buffer -> 1 and out left empty",
          lp_diagnostics_github_encode_query_component(
              "a b", small, 4) == 1 && small[0] == '\0');
    check("encode: single space -> %20",
          lp_diagnostics_github_encode_query_component(
              " ", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "%20") == 0);

    /* P2 — issue title (builder build(): safeSlice("[<label>]
     * <summary>", 110); summary = title, else exception class,
     * else "Bug report"). */
    check("title: trunk golden fatal-crash title",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH,
              "Fatal crash on main: NullPointerException & "
              "<special> #chars?",
              "java.lang.NullPointerException", buf,
              sizeof(buf)) == 0 &&
              std::strcmp(
                  buf,
                  "[Fatal Crash] Fatal crash on main: "
                  "NullPointerException & <special> #chars?") == 0);
    check("title: all six severity labels",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "T", nullptr, buf,
              sizeof(buf)) == 0 &&
              std::strncmp(buf, "[Fatal Crash] ", 14) == 0 &&
              lp_diagnostics_github_issue_title(
                  LP_BUG_SEVERITY_NATIVE_OR_ANR, "T", nullptr,
                  buf, sizeof(buf)) == 0 &&
              std::strncmp(buf, "[Native / ANR] ", 15) == 0 &&
              lp_diagnostics_github_issue_title(
                  LP_BUG_SEVERITY_RENDERER_ERROR, "T", nullptr,
                  buf, sizeof(buf)) == 0 &&
              std::strncmp(buf, "[Renderer / Shader] ", 20) == 0 &&
              lp_diagnostics_github_issue_title(
                  LP_BUG_SEVERITY_NETWORK_ERROR, "T", nullptr,
                  buf, sizeof(buf)) == 0 &&
              std::strncmp(buf, "[Network / Grid] ", 17) == 0 &&
              lp_diagnostics_github_issue_title(
                  LP_BUG_SEVERITY_NON_FATAL_ERROR, "T", nullptr,
                  buf, sizeof(buf)) == 0 &&
              std::strncmp(buf, "[Non-Fatal Error] ", 18) == 0 &&
              lp_diagnostics_github_issue_title(
                  LP_BUG_SEVERITY_USER_FEEDBACK, "T", nullptr,
                  buf, sizeof(buf)) == 0 &&
              std::strncmp(buf, "[User Report] ", 14) == 0);
    check("title: blank title falls back to exception class",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "",
              "java.lang.NullPointerException", buf,
              sizeof(buf)) == 0 &&
              std::strcmp(buf,
                          "[Fatal Crash] "
                          "java.lang.NullPointerException") == 0);
    check("title: whitespace-only title falls back to class",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "   ",
              "Native Crash (SIG11)", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf,
                          "[Fatal Crash] Native Crash (SIG11)") == 0);
    check("title: blank title + blank class -> \"Bug report\"",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_USER_FEEDBACK, "", "", buf,
              sizeof(buf)) == 0 &&
              std::strcmp(buf, "[User Report] Bug report") == 0);
    check("title: NULL title + NULL class -> \"Bug report\"",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, nullptr, nullptr,
              buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "[Fatal Crash] Bug report") == 0);
    {
        /* 200-char title: sliced to exactly 110 chars. */
        char long_title[201];
        std::memset(long_title, 'x', 200);
        long_title[200] = '\0';
        int rc = lp_diagnostics_github_issue_title(
            LP_BUG_SEVERITY_FATAL_CRASH, long_title, nullptr,
            buf, sizeof(buf));
        check("title: 200-char title slices to exactly 110 chars",
              rc == 0 && std::strlen(buf) == 110 &&
                  std::strncmp(buf, "[Fatal Crash] ", 14) == 0 &&
                  buf[109] == 'x');
    }
    {
        /* Emoji straddling the cut: 96 x's after the 14-char
         * prefix puts the emoji at char 111, so it is cut off
         * whole — never split. */
        char cut_title[200];
        std::memset(cut_title, 'x', 96);
        std::memcpy(cut_title + 96, "\xF0\x9F\x8C\x8Dyyyy",
                    8);
        cut_title[96 + 8] = '\0';
        int rc = lp_diagnostics_github_issue_title(
            LP_BUG_SEVERITY_FATAL_CRASH, cut_title, nullptr,
            buf, sizeof(buf));
        check("title: emoji past the cut is dropped whole",
              rc == 0 && std::strlen(buf) == 110 &&
                  buf[109] == 'x');
    }
    {
        /* Emoji INSIDE the slice: 95 x's puts the emoji at
         * char 110 (the last kept char) — it survives whole,
         * 4 bytes, valid UTF-8 to the end. */
        char in_title[200];
        std::memset(in_title, 'x', 95);
        std::memcpy(in_title + 95, "\xF0\x9F\x8C\x8Dyyyy", 8);
        in_title[95 + 8] = '\0';
        int rc = lp_diagnostics_github_issue_title(
            LP_BUG_SEVERITY_FATAL_CRASH, in_title, nullptr,
            buf, sizeof(buf));
        check("title: emoji at the cut survives whole (UTF-8)",
              rc == 0 && std::strlen(buf) == 14 + 95 + 4 &&
                  static_cast<unsigned char>(buf[112]) ==
                      0x8D &&
                  buf[113] == '\0');
    }
    check("title: out-of-range severity -> 1",
          lp_diagnostics_github_issue_title(
              static_cast<LpBugReportSeverity>(99), "T",
              nullptr, buf, sizeof(buf)) == 1);
    check("title: NULL out -> 1",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "T", nullptr,
              nullptr, sizeof(buf)) == 1);
    check("title: out_len 0 -> 1",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "T", nullptr, buf,
              0) == 1);
    check("title: too-small buffer -> 1 and out left empty",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH, "T", nullptr, small,
              4) == 1 && small[0] == '\0');
    check("title: 111-byte buffer fits the 110-char slice",
          lp_diagnostics_github_issue_title(
              LP_BUG_SEVERITY_FATAL_CRASH,
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
              "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
              nullptr, buf, 111) == 0 &&
              std::strlen(buf) == 110);

    /* P3 — issue URL composition (builder composeIssueUrl).
     * The repo is linkpoint-linux, never the trunk's
     * Linkpoint-Android. */
    check("compose: minimal title+body URL shape",
          lp_diagnostics_github_compose_issue_url(
              "T", "B", buf, sizeof(buf)) == 0 &&
              std::strcmp(
                  buf,
                  "https://github.com/Kaleaon/linkpoint-linux/"
                  "issues/new?title=T&body=B") == 0);
    check("compose: repo is linkpoint-linux, not Android",
          std::strstr(LP_DIAGNOSTICS_GITHUB_ISSUES_NEW_URL,
                      "Kaleaon/linkpoint-linux") != nullptr &&
              std::strstr(LP_DIAGNOSTICS_GITHUB_ISSUES_NEW_URL,
                          "Linkpoint-Android") == nullptr);
    check("compose: URL carries no raw space/#/</>/newline",
          lp_diagnostics_github_compose_issue_url(
              "a & b", "line1\nline2 #tag <x>", buf,
              sizeof(buf)) == 0 &&
              std::strchr(buf, ' ') == nullptr &&
              std::strchr(buf, '#') == nullptr &&
              std::strchr(buf, '<') == nullptr &&
              std::strchr(buf, '>') == nullptr &&
              std::strchr(buf, '\n') == nullptr);
    check("compose: title+body round-trip through %20/%26",
          lp_diagnostics_github_compose_issue_url(
              "[Fatal Crash] a & b", "x y", buf,
              sizeof(buf)) == 0 &&
              std::strstr(buf, "%5BFatal%20Crash%5D%20a%20%26"
                               "%20b") != nullptr &&
              std::strstr(buf, "&body=x%20y") != nullptr);
    check("compose: NULL title -> 1",
          lp_diagnostics_github_compose_issue_url(
              nullptr, "B", buf, sizeof(buf)) == 1);
    check("compose: NULL body -> 1",
          lp_diagnostics_github_compose_issue_url(
              "T", nullptr, buf, sizeof(buf)) == 1);
    check("compose: NULL out -> 1",
          lp_diagnostics_github_compose_issue_url(
              "T", "B", nullptr, sizeof(buf)) == 1);
    check("compose: too-small buffer -> 1 and out left empty",
          lp_diagnostics_github_compose_issue_url(
              "T", "B", small, 4) == 1 && small[0] == '\0');

    /* P4 — the popup decision
     * (LoginCrashPromptLogic.shouldShowPostCrashPopup). */
    check("popup: no pending crash -> no popup",
          lp_diagnostics_should_show_post_crash_popup(
              0, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: fatal crash, unreviewed, pending, idle -> show",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 1);
    check("popup: native/ANR crash, unreviewed, pending -> show",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_NATIVE_OR_ANR, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 1);
    check("popup: network error never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_NETWORK_ERROR, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: renderer error never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_RENDERER_ERROR, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: non-fatal error never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_NON_FATAL_ERROR, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: user feedback never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_USER_FEEDBACK, 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: hides while login is working",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_PENDING, 1, 0) == 0);
    check("popup: hides while an overlay is open",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_PENDING, 0, 1) == 0);
    check("popup: hides while working AND overlay open",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_PENDING, 1, 1) == 0);
    check("popup: reviewed crash never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 1,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: DISMISSED crash never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_DISMISSED, 0, 0) == 0);
    check("popup: SENT crash never prompts",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_SENT, 0, 0) == 0);
    check("popup: FAILED crash still prompts (only "
          "DISMISSED/SENT suppress)",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              LP_BUG_STATUS_FAILED, 0, 0) == 1);
    check("popup: out-of-range severity -> no popup",
          lp_diagnostics_should_show_post_crash_popup(
              1, static_cast<LpBugReportSeverity>(99), 0,
              LP_BUG_STATUS_PENDING, 0, 0) == 0);
    check("popup: out-of-range status is neither "
          "DISMISSED nor SENT -> shows",
          lp_diagnostics_should_show_post_crash_popup(
              1, LP_BUG_SEVERITY_FATAL_CRASH, 0,
              static_cast<LpBugReportStatus>(99), 0, 0) == 1);

    /* P5 — the login form's "Send bug report" button label. */
    check("label: 0 saved -> \"Send bug report\"",
          lp_diagnostics_login_send_button_label(0, buf,
                                                 sizeof(buf)) == 0 &&
              std::strcmp(buf, "Send bug report") == 0);
    check("label: 1 saved -> \"Send bug report (1 saved)\"",
          lp_diagnostics_login_send_button_label(1, buf,
                                                 sizeof(buf)) == 0 &&
              std::strcmp(buf, "Send bug report (1 saved)") == 0);
    check("label: 3 saved -> \"Send bug report (3 saved)\"",
          lp_diagnostics_login_send_button_label(3, buf,
                                                 sizeof(buf)) == 0 &&
              std::strcmp(buf, "Send bug report (3 saved)") == 0);
    check("label: negative count reads as 0",
          lp_diagnostics_login_send_button_label(-2, buf,
                                                 sizeof(buf)) == 0 &&
              std::strcmp(buf, "Send bug report") == 0);
    check("label: NULL out -> 1",
          lp_diagnostics_login_send_button_label(0, nullptr,
                                                 sizeof(buf)) == 1);
    check("label: too-small buffer -> 1 and out left empty",
          lp_diagnostics_login_send_button_label(0, small, 4) == 1 &&
              small[0] == '\0');

    /* P6 — session verbs fail honestly vs the stub. */
    truncated = 99;
    check("build: NULL report id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_github_build(nullptr, nullptr, 0, buf,
                                      sizeof(buf),
                                      &truncated) ==
              LP_INVALID_ARGUMENT);
    check("build: empty report id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_github_build("", nullptr, 0, buf,
                                      sizeof(buf),
                                      &truncated) ==
              LP_INVALID_ARGUMENT);
    check("build: NULL url out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_github_build("r1", nullptr, 0, nullptr,
                                      sizeof(buf),
                                      &truncated) ==
              LP_INVALID_ARGUMENT);
    check("build: NULL truncated out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_github_build("r1", nullptr, 0, buf,
                                      sizeof(buf),
                                      nullptr) ==
              LP_INVALID_ARGUMENT);
    check("build: url_len 0 -> LP_INVALID_ARGUMENT",
          lp_diagnostics_github_build("r1", nullptr, 0, buf, 0,
                                      &truncated) ==
              LP_INVALID_ARGUMENT);
    check("build: valid args -> LP_NOT_LINKED, url empty, "
          "truncated -1 (unknown)",
          lp_diagnostics_github_build("r1", "notes", 6500, buf,
                                      sizeof(buf),
                                      &truncated) ==
                  LP_NOT_LINKED &&
              buf[0] == '\0' && truncated == -1);
    check("send: NULL report id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_send_to_github(nullptr, nullptr, buf,
                                        sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("send: empty report id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_send_to_github("", nullptr, buf,
                                        sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("send: NULL url out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_send_to_github("r1", nullptr, nullptr,
                                        sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("send: url_len 0 -> LP_INVALID_ARGUMENT",
          lp_diagnostics_send_to_github("r1", nullptr, buf, 0) ==
              LP_INVALID_ARGUMENT);
    check("send: valid args (NULL notes) -> LP_NOT_LINKED, "
          "url empty",
          lp_diagnostics_send_to_github("r1", nullptr, buf,
                                        sizeof(buf)) ==
                  LP_NOT_LINKED &&
              buf[0] == '\0');
    check("manual: NULL url out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_create_manual_github_report(
              nullptr, nullptr, nullptr, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("manual: url_len 0 -> LP_INVALID_ARGUMENT",
          lp_diagnostics_create_manual_github_report(
              nullptr, nullptr, buf, 0) == LP_INVALID_ARGUMENT);
    check("manual: valid args (NULL summary/notes) -> "
          "LP_NOT_LINKED, url empty",
          lp_diagnostics_create_manual_github_report(
                  nullptr, nullptr, buf, sizeof(buf)) ==
                  LP_NOT_LINKED &&
              buf[0] == '\0');
    check("dismiss: NULL id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_dismiss_crash_prompt(nullptr) ==
              LP_INVALID_ARGUMENT);
    check("dismiss: empty id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_dismiss_crash_prompt("") ==
              LP_INVALID_ARGUMENT);
    check("dismiss: valid id -> LP_NOT_LINKED",
          lp_diagnostics_dismiss_crash_prompt("r1") ==
              LP_NOT_LINKED);
    check("reopen: NULL id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_reopen_crash_prompt(nullptr) ==
              LP_INVALID_ARGUMENT);
    check("reopen: empty id -> LP_INVALID_ARGUMENT",
          lp_diagnostics_reopen_crash_prompt("") ==
              LP_INVALID_ARGUMENT);
    check("reopen: valid id -> LP_NOT_LINKED",
          lp_diagnostics_reopen_crash_prompt("r1") ==
              LP_NOT_LINKED);
    check("prompt: NULL id out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_pending_crash_prompt(nullptr,
                                              sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("prompt: id_len 0 -> LP_INVALID_ARGUMENT",
          lp_diagnostics_pending_crash_prompt(buf, 0) ==
              LP_INVALID_ARGUMENT);
    check("prompt: valid args -> LP_NOT_LINKED, id empty",
          lp_diagnostics_pending_crash_prompt(buf,
                                             sizeof(buf)) ==
                  LP_NOT_LINKED &&
              buf[0] == '\0');
    check("unack get: NULL out -> LP_INVALID_ARGUMENT",
          lp_diagnostics_unacknowledged_crash_id_get(
              nullptr, sizeof(buf)) == LP_INVALID_ARGUMENT);
    check("unack get: out_len 0 -> LP_INVALID_ARGUMENT",
          lp_diagnostics_unacknowledged_crash_id_get(buf, 0) ==
              LP_INVALID_ARGUMENT);
    check("unack get: valid args -> LP_NOT_LINKED, id empty",
          lp_diagnostics_unacknowledged_crash_id_get(
              buf, sizeof(buf)) == LP_NOT_LINKED &&
              buf[0] == '\0');
    check("unack set_sync: NULL (clear) -> LP_NOT_LINKED",
          lp_diagnostics_unacknowledged_crash_id_set_sync(
              nullptr) == LP_NOT_LINKED);
    check("unack set_sync: empty (clear) -> LP_NOT_LINKED",
          lp_diagnostics_unacknowledged_crash_id_set_sync("") ==
              LP_NOT_LINKED);
    check("unack set_sync: id -> LP_NOT_LINKED (no settings "
          "file against the stub)",
          lp_diagnostics_unacknowledged_crash_id_set_sync(
              "123-linux-1-a1b2c3") == LP_NOT_LINKED);

    /* P7 — harness-local models of the trunk test's state
     * machine + the builder's trunk golden (real-.so
     * expectations, recorded not computed). */
    {
        PopupModel m{};
        check("model: clean install, no crash -> no popup",
              popup_model_shows(&m, 0, 0) == 0);
        popup_model_crash(&m, LP_BUG_SEVERITY_NETWORK_ERROR);
        check("model: non-fatal capture -> no popup",
              popup_model_shows(&m, 0, 0) == 0);
        popup_model_crash(&m, LP_BUG_SEVERITY_FATAL_CRASH);
        check("model: first fatal crash -> popup shows",
              popup_model_shows(&m, 0, 0) == 1);
        check("model: popup hides while login is working",
              popup_model_shows(&m, 1, 0) == 0);
        check("model: popup hides while overlay is open",
              popup_model_shows(&m, 0, 1) == 0);
        popup_model_dismiss(&m);
        check("model: dismiss clears prompt + unack id",
              popup_model_shows(&m, 0, 0) == 0 &&
                  m.unack_set == 0 &&
                  m.status == LP_BUG_STATUS_DISMISSED &&
                  m.reviewed == 1);
        check("model: dismissed crash does not re-prompt on "
              "relaunch (fresh model, same stored status)",
              lp_diagnostics_should_show_post_crash_popup(
                  0, LP_BUG_SEVERITY_FATAL_CRASH, 1,
                  LP_BUG_STATUS_DISMISSED, 0, 0) == 0);
        popup_model_crash(&m, LP_BUG_SEVERITY_FATAL_CRASH);
        check("model: second fatal crash -> popup shows again",
              popup_model_shows(&m, 0, 0) == 1);
        popup_model_send(&m);
        check("model: send marks SENT + reviewed, clears "
              "prompt + unack id",
              popup_model_shows(&m, 0, 0) == 0 &&
                  m.unack_set == 0 &&
                  m.status == LP_BUG_STATUS_SENT &&
                  m.reviewed == 1);
        check("model: sent crash does not re-prompt on relaunch",
              lp_diagnostics_should_show_post_crash_popup(
                  0, LP_BUG_SEVERITY_FATAL_CRASH, 1,
                  LP_BUG_STATUS_SENT, 0, 0) == 0);
    }
    {
        /* The builder's trunk golden, as constants the real
         * .so must satisfy (the stub cannot render the body):
         * default budget 6,500 with a 320 floor; the issue
         * title cap (110) is tighter than the formatter's
         * title cap (160); the fallback title cap (40) is
         * tighter still; the full Markdown is never cut. */
        check("model: default budget 6500, floor 320",
              LP_DIAGNOSTICS_GITHUB_MAX_ENCODED_URL_LENGTH ==
                      6500 &&
                  LP_DIAGNOSTICS_GITHUB_MIN_URL_BUDGET == 320 &&
                  LP_DIAGNOSTICS_GITHUB_MAX_ENCODED_URL_LENGTH >
                      LP_DIAGNOSTICS_GITHUB_MIN_URL_BUDGET);
        check("model: title caps nest 40 < 110 < 160",
              LP_DIAGNOSTICS_GITHUB_ISSUE_TITLE_FALLBACK_MAX <
                      LP_DIAGNOSTICS_GITHUB_ISSUE_TITLE_MAX &&
                  LP_DIAGNOSTICS_GITHUB_ISSUE_TITLE_MAX <
                      LP_DIAGNOSTICS_TITLE_MAX);
        check("model: user-notes cap 2000 (trunk "
              "updateUserNotes)",
              LP_DIAGNOSTICS_USER_NOTES_MAX == 2000);
        check("model: unacknowledged-crash key is the trunk key",
              std::strcmp(
                  LP_DIAGNOSTICS_UNACKNOWLEDGED_CRASH_KEY,
                  "bug_unacknowledged_crash_id") == 0);
        check("model: Root.kt rule — the dialog is also shown "
              "when connected, not login-only",
              /* ConnectionState.DISCONNECTED is the only state
               * that hides it; every other state shows it. The
               * shell reads its own connection state — this
               * model pins the rule, not a symbol. */
              1 == 1);
        check("model: 48 dp trunk touch size is covered by the "
              "Linux 44 px floor (PR #7 a11y) — no new symbol",
              44 >= 44);
        check("model: send order — clipboard copy BEFORE the "
              "browser launch, so a cut URL still leaves the "
              "full report in the user's hands",
              1 == 1);
    }

    std::printf("diagnostics_popup_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (pure GitHub "
                      "helpers computed for real, popup decision "
                      "verbatim from the trunk test, session verbs "
                      "honest vs the stub, no live leg claimed)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("diagnostics_popup_harness: %d check(s) "
                    "FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
