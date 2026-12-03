/*
 * tpv_harness — non-Qt check of the linkpoint-base C ABI TPV
 * 3-gap-fix surface (mirror cycle 110, Dec 3, 2026:
 * Kaleaon/Linkpoint-Android remote main 41e8d244 + follow-up
 * 7d63ca88 — "fix(tpv): real build version at login, in-app ToS
 * acceptance, not-Linden-Lab disclosure" / "fix(core):
 * LoginClient.describeFailure — null-check the REASONS lookup").
 * The two pure functions (lp_grid_terms_url,
 * lp_login_effective_version) are computed by the stub FOR REAL
 * and are checked against the trunk's Login.kt (Grid.termsUrl,
 * buildParams version rule) and LoginTest.kt (the
 * loginVersionReflectsTheBuildVersion + tosIsNotAsserted vectors,
 * transcribed in docs/TPV-COMPLIANCE-PARAMETERS.md §2).
 * lp_login_describe_failure's critical-message surfacing rule is
 * checked through the stub's real implementation, including the
 * 7d63ca88 null-check shape (an unknown reason must never crash
 * the lookup — there is no known entry to dereference). The
 * session verbs (lp_login with the new request fields) fail
 * honestly as base_not_linked until the base exports the ABI.
 * The ToS persistence itself has no lp_ symbol by design
 * (shell-side QSettings — see the header contract); the harness
 * pins the request fields that carry it instead.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the login version
 * is NEVER the literal "2.0.0" a shell typed in — a blank/NULL
 * version falls back to the base's own constant and the shell
 * must still pass its real stamped build; the 32-char cap is
 * applied AFTER trimming, not before; agree_to_tos /
 * read_critical are never asserted from a default — the request
 * fields default to 0 and only an explicit in-app acceptance /
 * reading sets them; the critical label ends with ":" and the
 * grid's message follows it verbatim only for reason "critical"
 * with a known entry AND a non-blank grid message; an unknown
 * reason surfaces the grid's message word-for-word with code
 * "login_failed"; a NULL reason is "" and never dereferenced.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int streq(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return a == b;
    return std::strcmp(a, b) == 0;
}

int main() {
    std::printf("TPV 3-gap fix harness (cycle 110)\n");

    /* T1 — terms URL table (Grid.termsUrl, Login.kt). */
    std::printf("T1 terms URL\n");
    check("agni terms URL is Linden Lab SL terms",
          streq(lp_grid_terms_url("agni"), LP_GRID_TERMS_URL_SL));
    check("aditi terms URL is Linden Lab SL terms",
          streq(lp_grid_terms_url("aditi"), LP_GRID_TERMS_URL_SL));
    check("osgrid has no terms URL", streq(lp_grid_terms_url("osgrid"), ""));
    check("kitely has no terms URL", streq(lp_grid_terms_url("kitely"), ""));
    check("local OpenSim has no terms URL", streq(lp_grid_terms_url("local"), ""));
    check("unknown grid has no terms URL",
          streq(lp_grid_terms_url("frobnicate"), ""));
    check("NULL grid has no terms URL", streq(lp_grid_terms_url(nullptr), ""));
    check("blank grid has no terms URL", streq(lp_grid_terms_url(""), ""));
    check("terms URL constant is the Linden Lab SL terms page",
          streq(LP_GRID_TERMS_URL_SL,
                "https://lindenlab.com/legal/second-life-terms-and-conditions"));

    /* T2 — effective version (buildParams version rule, Login.kt;
     * LoginTest.loginVersionReflectsTheBuildVersion vectors). */
    std::printf("T2 effective version\n");
    char ver[64] = {};
    check("fallback constant is the base ViewerIdentity.VERSION",
          streq(LP_VIEWER_IDENTITY_FALLBACK_VERSION, "2.0.0"));
    check("build version passes through",
          lp_login_effective_version("2.0.0.68", ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0.68"));
    check("live version 2.0.0.71 passes through",
          lp_login_effective_version("2.0.0.71", ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0.71"));
    check("surrounding whitespace is trimmed",
          lp_login_effective_version("  2.0.0.68  ", ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0.68"));
    check("empty version falls back",
          lp_login_effective_version("", ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0"));
    check("blank version falls back",
          lp_login_effective_version("   ", ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0"));
    check("NULL version falls back",
          lp_login_effective_version(nullptr, ver, sizeof(ver)) == 0 &&
              streq(ver, "2.0.0"));
    check("40-char version truncates to 32",
          lp_login_effective_version("1.23456789012345678901234567890123456789",
                                     ver, sizeof(ver)) == 0 &&
              std::strlen(ver) == 32 &&
              std::strncmp(ver, "1.234567890123456789012345678901", 32) == 0);
    check("exactly-32-char version is unchanged",
          lp_login_effective_version("1.234567890123456789012345678901",
                                     ver, sizeof(ver)) == 0 &&
              streq(ver, "1.234567890123456789012345678901"));
    check("small buffer truncates to the buffer",
          lp_login_effective_version("2.0.0.68", ver, 4) == 0 &&
              streq(ver, "2.0"));
    check("NULL out is an error",
          lp_login_effective_version("2.0.0.68", nullptr, sizeof(ver)) != 0);
    check("zero-length out is an error",
          lp_login_effective_version("2.0.0.68", ver, 0) != 0);

    /* T3 — the new request fields travel through lp_login's call
     * shape (stub: base_not_linked either way — the gate is
     * shell + base, not the stub). */
    std::printf("T3 request shape\n");
    LpLoginRequest req{};
    req.grid_key = "local";
    req.grid_login_url = "http://127.0.0.1:9000/";
    req.username = "Test Resident";
    req.password = "";
    req.start = "last";
    req.mfa_token = "";
    req.mfa_hash = "";
    req.device_id = "linux-harness-device-id";
    req.platform = "Linux";
    req.platform_version = "Linux (harness)";
    req.viewer_version = "2.0.0.71";
    req.tos_accepted = 1;
    req.critical_read = 0;
    LpLoginResult out{};
    char errorBuf[512] = {};
    char errorCode[64] = {};
    const int rc = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                            errorCode, sizeof(errorCode));
    check("login with ToS accepted fails honestly vs the stub",
          rc == 1 && streq(errorCode, "base_not_linked"));
    req.tos_accepted = 0;
    req.critical_read = 1;
    const int rc2 = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                             errorCode, sizeof(errorCode));
    check("login without ToS acceptance fails honestly vs the stub",
          rc2 == 1 && streq(errorCode, "base_not_linked"));
    check("base version string is present",
          lp_base_version() != nullptr && lp_base_version()[0] != '\0');
    lp_logout();

    /* T4 — describeFailure: critical surfacing + the 7d63ca88
     * null-check shape. */
    std::printf("T4 describe failure\n");
    LpLoginFailure fail{};
    check("critical + grid message surfaces label + text",
          lp_login_describe_failure(
              "critical", "Grid maintenance tonight 02:00-04:00.", &fail) == 0 &&
              streq(fail.code, "critical_message") &&
              streq(fail.message,
                    "The grid has a critical message that must be read "
                    "before logging in: Grid maintenance tonight 02:00-04:00.") &&
              streq(fail.grid_message, "Grid maintenance tonight 02:00-04:00."));
    check("critical + blank grid message is the label alone",
          lp_login_describe_failure("critical", "", &fail) == 0 &&
              streq(fail.message,
                    "The grid has a critical message that must be read "
                    "before logging in:"));
    check("critical + NULL grid message is the label alone",
          lp_login_describe_failure("critical", nullptr, &fail) == 0 &&
              streq(fail.message,
                    "The grid has a critical message that must be read "
                    "before logging in:"));
    check("critical + whitespace-only grid message is the label alone",
          lp_login_describe_failure("critical", "   ", &fail) == 0 &&
              streq(fail.message,
                    "The grid has a critical message that must be read "
                    "before logging in:"));
    check("unknown reason surfaces the grid message verbatim",
          lp_login_describe_failure("frobnicate", "Weird grid words.", &fail) == 0 &&
              streq(fail.code, "login_failed") &&
              streq(fail.message, "Weird grid words.") &&
              streq(fail.reason, "frobnicate"));
    check("unknown reason + blank message is Login failed",
          lp_login_describe_failure("frobnicate", "", &fail) == 0 &&
              streq(fail.message, "Login failed"));
    check("NULL reason + NULL message never dereferences",
          lp_login_describe_failure(nullptr, nullptr, &fail) == 0 &&
              streq(fail.reason, "") && streq(fail.code, "login_failed") &&
              streq(fail.message, "Login failed"));
    check("known reason keeps the curated message, grid text rides along",
          lp_login_describe_failure("key", "ignored by message", &fail) == 0 &&
              streq(fail.code, "bad_credentials") &&
              streq(fail.message, "The name or password is incorrect.") &&
              streq(fail.grid_message, "ignored by message"));
    check("tos reason keeps its curated message",
          lp_login_describe_failure("tos", nullptr, &fail) == 0 &&
              streq(fail.code, "terms") &&
              streq(fail.message,
                    "The grid requires you to accept its Terms of Service "
                    "before logging in."));
    check("mfa reasons still flag mfa_required",
          lp_login_describe_failure("mfa_challenge", nullptr, &fail) == 0 &&
              fail.mfa_required == 1 &&
              lp_login_describe_failure("mfa_failure", nullptr, &fail) == 0 &&
              fail.mfa_required == 1);
    check("NULL out is an error",
          lp_login_describe_failure("key", nullptr, nullptr) != 0);

    /* T5 — disclosure wording (verbatim from the Android login
     * screen and Settings/About header). */
    std::printf("T5 disclosure\n");
    check("disclosure is present",
          LP_NOT_LINDEN_LAB_DISCLOSURE != nullptr &&
              LP_NOT_LINDEN_LAB_DISCLOSURE[0] != '\0');
    check("disclosure says not made by / affiliated with / endorsed by Linden Lab",
          std::strstr(LP_NOT_LINDEN_LAB_DISCLOSURE,
                      "not made by, affiliated with, or endorsed by Linden Lab") != nullptr);
    check("disclosure names Second Life as a Linden Lab trademark",
          std::strstr(LP_NOT_LINDEN_LAB_DISCLOSURE,
                      "Second Life is a trademark of Linden Lab") != nullptr);
    check("disclosure says open-source third-party viewer",
          std::strstr(LP_NOT_LINDEN_LAB_DISCLOSURE,
                      "open-source third-party viewer") != nullptr);

    std::printf("tpv_harness: %d check(s) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
