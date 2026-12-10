/*
 * mfa_hardening_harness — non-Qt check of the mirror-cycle-418
 * MFA hardening contract (Dec 10, 2026: Android PR64 e46dd861;
 * contract as briefed by the mirror coordinator). Pure
 * resolvers computed FOR REAL by the stub over Unicode
 * codepoints; no session/persistence verb (D-C418-1).
 * UTF-8 vectors below are written as explicit byte escapes
 * so the codepoints under test are unambiguous.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}
static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n      want: %s\n",
                    got ? got : "(null)", want);
        failures++;
    }
}

/* UTF-8 encodings of the contract's named codepoints. */
static const char* kNbsp = "\xC2\xA0";        /* U+00A0 */
static const char* kFigure = "\xE2\x80\x87";  /* U+2007 */
static const char* kNarrow = "\xE2\x80\xAF";  /* U+202F */
static const char* kEnDash = "\xE2\x80\x93";  /* U+2013 */
static const char* kMinus = "\xE2\x88\x92";   /* U+2212 */

static std::string sanitize(const char* in) {
    char buf[256];
    lp_mfa_sanitize_token(in, buf, sizeof buf);
    return buf;
}
static std::string filter(const char* in) {
    char buf[256];
    lp_mfa_filter_input(in, buf, sizeof buf);
    return buf;
}

int main() {
    check_int("token cap constant", LP_MFA_TOKEN_MAX, 32);

    /* (1) sanitizeMfaToken: whitespace + named spaces,
     * '-' + U+2010..U+2015 + U+2212 stripped, cap 32. */
    check_str("sanitize plain", sanitize("123456").c_str(),
              "123456");
    check_str("sanitize grouped spaces",
              sanitize("123 456").c_str(), "123456");
    check_str("sanitize grouped dashes",
              sanitize("123-456").c_str(), "123456");
    check_str("sanitize tabs/newlines",
              sanitize("\t123\n456\r").c_str(), "123456");
    check_str("sanitize NBSP",
              sanitize((std::string("123") + kNbsp + "456")
                           .c_str()).c_str(),
              "123456");
    check_str("sanitize figure space",
              sanitize((std::string("123") + kFigure + "456")
                           .c_str()).c_str(),
              "123456");
    check_str("sanitize narrow NBSP",
              sanitize((std::string("123") + kNarrow + "456")
                           .c_str()).c_str(),
              "123456");
    check_str("sanitize en dash",
              sanitize((std::string("123") + kEnDash + "456")
                           .c_str()).c_str(),
              "123456");
    check_str("sanitize minus sign",
              sanitize((std::string("123") + kMinus + "456")
                           .c_str()).c_str(),
              "123456");
    /* Every dash U+2010..U+2015 (E2 80 90..95). */
    for (int i = 0; i <= 5; i++) {
        char dash[4] = {(char)0xE2, (char)0x80,
                        (char)(0x90 + i), '\0'};
        char name[64];
        std::snprintf(name, sizeof name,
                      "sanitize dash U+201%d", i);
        check_str(name,
                  sanitize((std::string("12") + dash + "34")
                               .c_str()).c_str(),
                  "1234");
    }
    check_str("sanitize keeps alnum mix",
              sanitize("ab12 CD34").c_str(), "ab12CD34");
    check_str("sanitize empty", sanitize("").c_str(), "");
    check_str("sanitize only separators",
              sanitize((std::string(" - ") + kNbsp + kEnDash)
                           .c_str()).c_str(),
              "");
    check_str("sanitize null is empty",
              sanitize(nullptr).c_str(), "");
    {
        std::string long40(40, '7');
        check_int("sanitize cap 32",
                  (long long)sanitize(long40.c_str()).size(),
                  32);
        std::string spaced;
        for (int i = 0; i < 40; i++) spaced += "7 ";
        check_int("sanitize cap counts kept only",
                  (long long)sanitize(spaced.c_str()).size(),
                  32);
    }
    {
        char buf[8];
        check_int("sanitize null buf invalid",
                  lp_mfa_sanitize_token("123", nullptr, 8),
                  LP_INVALID_ARGUMENT);
        check_int("sanitize zero buf invalid",
                  lp_mfa_sanitize_token("123", buf, 0),
                  LP_INVALID_ARGUMENT);
        /* Buffer too small: truncated, never split. */
        lp_mfa_sanitize_token("123456", buf, 4);
        check_str("sanitize small buf truncates", buf, "123");
    }
    /* Invalid UTF-8 dropped, not passed through. */
    check_str("sanitize invalid utf8 dropped",
              sanitize("12\xFF\xFE" "34").c_str(), "1234");
    check_str("sanitize overlong dropped",
              sanitize("12\xC0\xAF" "34").c_str(), "1234");

    /* (5a) input filter: alnum / space / dash, cap 32. */
    check_str("filter plain", filter("123456").c_str(),
              "123456");
    check_str("filter keeps grouping",
              filter("123 456-789").c_str(), "123 456-789");
    check_str("filter keeps NBSP",
              filter((std::string("123") + kNbsp + "456")
                         .c_str()).c_str(),
              (std::string("123") + kNbsp + "456").c_str());
    check_str("filter keeps en dash",
              filter((std::string("123") + kEnDash + "456")
                         .c_str()).c_str(),
              (std::string("123") + kEnDash + "456").c_str());
    check_str("filter keeps minus",
              filter((std::string("123") + kMinus + "456")
                         .c_str()).c_str(),
              (std::string("123") + kMinus + "456").c_str());
    check_str("filter drops punctuation",
              filter("12.34_56!@#").c_str(), "123456");
    check_str("filter drops tab/newline",
              filter("12\t34\n56").c_str(), "123456");
    check_str("filter keeps latin letter",
              filter("caf\xC3\xA9" "1").c_str(),
              "caf\xC3\xA9" "1");
    check_str("filter drops currency symbol",
              filter("12\xE2\x82\xAC" "34").c_str(), "1234");
    check_str("filter empty", filter("").c_str(), "");
    check_str("filter null empty", filter(nullptr).c_str(),
              "");
    {
        std::string long40(40, '9');
        check_int("filter cap 32",
                  (long long)filter(long40.c_str()).size(), 32);
        char buf[8];
        check_int("filter null buf invalid",
                  lp_mfa_filter_input("1", nullptr, 8),
                  LP_INVALID_ARGUMENT);
        (void)buf;
    }
    /* Filter then sanitize round-trips a pasted code. */
    check_str("filter+sanitize pasted code",
              sanitize(filter((std::string("123") + kNbsp +
                               "456" + kEnDash + "789")
                                  .c_str()).c_str())
                  .c_str(),
              "123456789");

    /* (2) failure reason -> error_code fallback;
     * mfa_hash trimmed empty -> null. */
    {
        char buf[128];
        int32_t has = -1;
        check_int("reason ok",
                  lp_mfa_failure_reason("mfa_failure",
                                        "mfa_failed", buf,
                                        sizeof buf, &has),
                  LP_OK);
        check_str("reason wins over error_code", buf,
                  "mfa_failure");
        check_int("reason has", has, 1);
        lp_mfa_failure_reason(nullptr, "mfa_failed", buf,
                              sizeof buf, &has);
        check_str("error_code fallback", buf, "mfa_failed");
        check_int("fallback has", has, 1);
        lp_mfa_failure_reason("", "bad_credentials", buf,
                              sizeof buf, &has);
        check_str("empty reason falls back", buf,
                  "bad_credentials");
        lp_mfa_failure_reason("   ", "terms", buf,
                              sizeof buf, &has);
        check_str("blank reason falls back", buf, "terms");
        lp_mfa_failure_reason("  mfa_challenge  ", nullptr,
                              buf, sizeof buf, &has);
        check_str("reason trimmed", buf, "mfa_challenge");
        lp_mfa_failure_reason(nullptr, nullptr, buf,
                              sizeof buf, &has);
        check_str("no reason empty buf", buf, "");
        check_int("no reason has=0", has, 0);
        lp_mfa_failure_reason(" ", "", buf, sizeof buf, &has);
        check_int("blank both has=0", has, 0);
        check_int("reason null has invalid",
                  lp_mfa_failure_reason("x", nullptr, buf,
                                        sizeof buf, nullptr),
                  LP_INVALID_ARGUMENT);
    }
    {
        char buf[128];
        int32_t has = -1;
        lp_mfa_normalize_hash("  abc123  ", buf, sizeof buf,
                              &has);
        check_str("hash trimmed", buf, "abc123");
        check_int("hash has", has, 1);
        lp_mfa_normalize_hash("", buf, sizeof buf, &has);
        check_int("empty hash null", has, 0);
        check_str("empty hash buf", buf, "");
        lp_mfa_normalize_hash("   ", buf, sizeof buf, &has);
        check_int("blank hash null", has, 0);
        lp_mfa_normalize_hash(nullptr, buf, sizeof buf, &has);
        check_int("null hash null", has, 0);
        lp_mfa_normalize_hash(
            (std::string(kNbsp) + "hash" + kNarrow).c_str(),
            buf, sizeof buf, &has);
        check_str("hash unicode-space trimmed", buf, "hash");
        check_int("hash null has invalid",
                  lp_mfa_normalize_hash("x", buf, sizeof buf,
                                        nullptr),
                  LP_INVALID_ARGUMENT);
    }

    /* (3) rejectedCode. */
    check_int("rejected by code",
              lp_mfa_rejected_code("mfa_failed", nullptr, ""),
              1);
    check_int("rejected by reason",
              lp_mfa_rejected_code(nullptr, "mfa_failure", ""),
              1);
    check_int("rejected by token",
              lp_mfa_rejected_code(nullptr, nullptr, "123456"),
              1);
    check_int("rejected by separator-only token (raw)",
              lp_mfa_rejected_code(nullptr, nullptr, " - "),
              1);
    check_int("not rejected empty",
              lp_mfa_rejected_code(nullptr, nullptr, ""), 0);
    check_int("not rejected other code",
              lp_mfa_rejected_code("bad_credentials",
                                   "bad_password", ""),
              0);
    check_int("not rejected mfa_required",
              lp_mfa_rejected_code("mfa_required",
                                   "mfa_challenge", ""),
              0);
    check_int("rejected code trimmed",
              lp_mfa_rejected_code(" mfa_failed ", nullptr,
                                   ""),
              1);

    /* (4) remember=false clears stored MFA hash. */
    {
        char buf[128];
        int32_t has = -1, clear = -1;
        lp_mfa_remember_resolve(0, "storedhash", buf,
                                sizeof buf, &has, &clear);
        check_int("remember off clears", clear, 1);
        check_int("remember off no hash", has, 0);
        check_str("remember off buf empty", buf, "");
        lp_mfa_remember_resolve(0, nullptr, buf, sizeof buf,
                                &has, &clear);
        check_int("remember off clears even if none", clear,
                  1);
        lp_mfa_remember_resolve(1, "  storedhash ", buf,
                                sizeof buf, &has, &clear);
        check_int("remember on keeps", clear, 0);
        check_int("remember on has", has, 1);
        check_str("remember on hash trimmed", buf,
                  "storedhash");
        lp_mfa_remember_resolve(1, "  ", buf, sizeof buf,
                                &has, &clear);
        check_int("remember on blank hash null", has, 0);
        check_int("remember on blank no clear", clear, 0);
        check_int("remember null clear invalid",
                  lp_mfa_remember_resolve(1, "x", buf,
                                          sizeof buf, &has,
                                          nullptr),
                  LP_INVALID_ARGUMENT);
    }

    /* (5b) field visibility. */
    check_int("visible needs_mfa",
              lp_mfa_field_visible(1, "osgrid", ""), 1);
    check_int("visible agni",
              lp_mfa_field_visible(0, "agni", ""), 1);
    check_int("visible aditi",
              lp_mfa_field_visible(0, "aditi", ""), 1);
    check_int("visible AGNI case-insensitive",
              lp_mfa_field_visible(0, "AGNI", ""), 1);
    check_int("visible ' aditi ' trimmed",
              lp_mfa_field_visible(0, " aditi ", ""), 1);
    check_int("visible input non-empty",
              lp_mfa_field_visible(0, "osgrid", "12"), 1);
    check_int("hidden osgrid empty",
              lp_mfa_field_visible(0, "osgrid", ""), 0);
    check_int("hidden null grid empty",
              lp_mfa_field_visible(0, nullptr, nullptr), 0);
    check_int("hidden kitely empty",
              lp_mfa_field_visible(0, "kitely", ""), 0);

    /* (5c) canSubmit gate. */
    {
        LpMfaLoginGate gate{};
        gate.working = 0;
        gate.name = "Joe Resident";
        gate.password = "secret";
        gate.tos_accepted = 1;
        gate.start_is_custom = 0;
        gate.start_destination = "";
        gate.needs_mfa = 0;
        gate.mfa_input = "";
        int32_t blockers = -1, can = -1;
        check_int("gate ok",
                  lp_mfa_can_submit(&gate, &blockers, &can),
                  LP_OK);
        check_int("gate clean can submit", can, 1);
        check_int("gate clean no blockers", blockers, 0);

        LpMfaLoginGate g = gate;
        g.working = 1;
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate working blocks", can, 0);
        check_int("gate working bit", blockers,
                  LP_MFA_BLOCK_WORKING);
        g = gate; g.name = "   ";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate blank name bit", blockers,
                  LP_MFA_BLOCK_BLANK_NAME);
        g = gate; g.name = nullptr;
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate null name bit", blockers,
                  LP_MFA_BLOCK_BLANK_NAME);
        g = gate; g.password = "";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate empty password bit", blockers,
                  LP_MFA_BLOCK_EMPTY_PASSWORD);
        g = gate; g.password = " ";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate space password allowed", can, 1);
        g = gate; g.tos_accepted = 0;
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate no tos bit", blockers,
                  LP_MFA_BLOCK_NO_TOS);
        g = gate; g.start_is_custom = 1;
        g.start_destination = "  ";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate custom no dest bit", blockers,
                  LP_MFA_BLOCK_CUSTOM_START_NO_DEST);
        g = gate; g.start_is_custom = 1;
        g.start_destination = "Ahern";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate custom with dest ok", can, 1);
        g = gate; g.needs_mfa = 1; g.mfa_input = "";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate needs mfa empty bit", blockers,
                  LP_MFA_BLOCK_NEEDS_MFA_EMPTY_TOKEN);
        g = gate; g.needs_mfa = 1; g.mfa_input = " - ";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate needs mfa separators-only bit",
                  blockers,
                  LP_MFA_BLOCK_NEEDS_MFA_EMPTY_TOKEN);
        g = gate; g.needs_mfa = 1;
        char mfa_buf[64];
        std::snprintf(mfa_buf, sizeof mfa_buf, "123%s456",
                      kNbsp);
        g.mfa_input = mfa_buf;
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate needs mfa NBSP code ok", can, 1);
        g = gate; g.mfa_input = "";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate no needs_mfa empty token ok", can, 1);
        g = gate; g.working = 1; g.tos_accepted = 0;
        g.password = "";
        lp_mfa_can_submit(&g, &blockers, &can);
        check_int("gate blockers combine", blockers,
                  LP_MFA_BLOCK_WORKING |
                      LP_MFA_BLOCK_EMPTY_PASSWORD |
                      LP_MFA_BLOCK_NO_TOS);
        check_int("gate null invalid",
                  lp_mfa_can_submit(nullptr, &blockers, &can),
                  LP_INVALID_ARGUMENT);
    }

    /* (6) account change clears MFA + prompt;
     * error = rejected && sanitized empty; label. */
    {
        LpMfaAccountChange out{};
        check_int("change ok",
                  lp_mfa_account_change_resolve(
                      "Joe Resident", "Other Resident", 1,
                      "123456", &out),
                  LP_OK);
        check_int("changed flag", out.account_changed, 1);
        check_int("changed clears input", out.clear_mfa_input,
                  1);
        check_int("changed clears prompt",
                  out.clear_mfa_prompt, 1);
        check_str("changed input empty", out.mfa_input, "");
        check_int("changed error cleared", out.error_shown,
                  0);

        lp_mfa_account_change_resolve("Joe Resident",
                                      "Joe Resident", 1, "",
                                      &out);
        check_int("unchanged flag", out.account_changed, 0);
        check_int("unchanged no clear input",
                  out.clear_mfa_input, 0);
        check_int("unchanged no clear prompt",
                  out.clear_mfa_prompt, 0);
        check_int("error rejected+empty", out.error_shown, 1);

        lp_mfa_account_change_resolve("Joe Resident",
                                      "Joe Resident", 1,
                                      "123456", &out);
        check_int("no error rejected+code present",
                  out.error_shown, 0);
        check_str("unchanged keeps input", out.mfa_input,
                  "123456");

        lp_mfa_account_change_resolve("Joe Resident",
                                      "Joe Resident", 0, "",
                                      &out);
        check_int("no error not rejected", out.error_shown,
                  0);

        lp_mfa_account_change_resolve("Joe Resident",
                                      "Joe Resident", 1, " - ",
                                      &out);
        check_int("error rejected+separators only",
                  out.error_shown, 1);

        lp_mfa_account_change_resolve(" Joe Resident ",
                                      "Joe Resident", 0, "12",
                                      &out);
        check_int("trimmed same account unchanged",
                  out.account_changed, 0);

        lp_mfa_account_change_resolve(nullptr, "Joe Resident",
                                      0, "", &out);
        check_int("null to account is change",
                  out.account_changed, 1);

        check_int("change null out invalid",
                  lp_mfa_account_change_resolve("a", "b", 0,
                                                "", nullptr),
                  LP_INVALID_ARGUMENT);
    }
    check_str("verify label when field shown",
              lp_mfa_submit_label(1), "Verify & Log in");
    check_str("login label when field hidden",
              lp_mfa_submit_label(0), "Log in");
    check_str("verify label via agni visibility",
              lp_mfa_submit_label(
                  lp_mfa_field_visible(0, "agni", "")),
              "Verify & Log in");

    std::printf("mfa_hardening_harness: %d checks, %d "
                "failures\n", checks, failures);
    return failures ? 1 : 0;
}
