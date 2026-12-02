/*
 * payment_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-77 surface (Dec 2, 2026): confirmed L$ payment
 * modal, PayPriceReply support, and tappable balance notices
 * (Android remote main a5a82c21, Merge PR #3), against the
 * labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The pure helpers are computed for real by the stub,
 * transcribed function-for-function from the trunk blobs:
 * LindenPaymentModal.kt (0c47ef92), LindenPaymentModalTest.kt
 * (6ce57e76), Models.kt payment model (9f8312b0) and
 * LindenPaymentTest.kt (bd189228) at Android a5a82c21 — read
 * at that commit, NEVER at remote head c665434c (PR #10's
 * merge left duplicate `names`/`requestedNames` in
 * ViewerSession.kt and the trunk core does not compile
 * there). Sections P1–P10 reproduce the trunk vectors
 * vector-for-vector; P11 pins the description sanitizer;
 * P12 pins that every session verb fails honestly as
 * LP_NOT_LINKED until the base exports the ABI — except
 * lp_payment_submit, which refuses an unconfirmed draft
 * with LP_ILLEGAL_STATE even against the stub, so the
 * confirm gate itself is testable without a session.
 * Against the real linkpoint-base.so the same binary shape
 * exercises the real surface; the live legs are specified
 * in docs/PAYMENT-PARAMETERS.md.
 *
 * Vectors reproduced from the trunk tests:
 * vendor llSetPayPrice(PAY_HIDE, [75, PAY_HIDE, 150,
 * PAY_DEFAULT]) -> [75, 150, 20], custom hidden (P2);
 * tip jar llSetPayPrice(25, [25, 50, 100, 250]) ->
 * [25, 50, 100, 250], custom visible, prefilled "25" (P3);
 * resident -> [1, 5, 10, 20] + custom, initial "" (P1);
 * core vectors [50, 100, PAY_HIDE, PAY_DEFAULT] ->
 * [50, 100, 20], all-PAY_DEFAULT -> [1, 5, 10, 20],
 * all-PAY_HIDE -> locked (P4); sanitize "-12.5 L$" ->
 * "125" (P5); empty draft / valid preset ENTRY vs CONFIRM
 * / zero / over-balance 501 vs 500 (P8–P9).
 *
 * Traps this harness pins (do not "fix" them):
 * PAY_DEFAULT (-2) resolves to DEFAULT_BUTTONS at the SAME
 * index ([75, PAY_HIDE, 150, PAY_DEFAULT] -> 20 comes from
 * index 3, not from a fallback list); PAY_HIDE (-1) on
 * DefaultPayPrice hides custom input but the object stays
 * payable while any preset is visible; a NULL pay price
 * yields ZERO presets (loading state — never invented
 * buttons) and skips the payability checks in validate;
 * the validate order is the contract (self-transfer first,
 * then object payability, then empty/invalid, then balance
 * unknown, then over-balance); a Valid draft in ENTRY may
 * NOT transmit — only CONFIRM + Valid sends
 * MoneyTransferRequest; the description budget is 254
 * UTF-8 bytes excluding the NUL, cut on code-point
 * boundaries; there is NO single-tap payObject symbol in
 * this ABI (the trunk removed it in PR #3).
 */

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

static int presets_are(const int32_t* got, int32_t count,
                       const int32_t* want, int32_t want_count) {
    if (count != want_count) return 0;
    for (int32_t i = 0; i < count; ++i) {
        if (got[i] != want[i]) return 0;
    }
    return 1;
}

static LpObjectPayPrice make_price(int32_t def,
                                   const int32_t* buttons,
                                   int32_t count) {
    LpObjectPayPrice p;
    std::memset(&p, 0, sizeof(p));
    /* 36-char UUID + the memset's NUL at [36]; memcpy avoids the
     * -Wstringop-truncation warning strncpy earns here. */
    std::memcpy(p.object_uuid, "11111111-2222-3333-4444-555555555555", 36);
    p.default_pay_price = def;
    p.button_count = count;
    for (int32_t i = 0; i < count && i < LP_PAY_MAX_BUTTONS; ++i) {
        p.raw_buttons[i] = buttons[i];
    }
    return p;
}

static int validate_simple(int32_t amount, int32_t has_amount,
                           int32_t balance, int32_t has_balance,
                           int32_t is_resident,
                           const char* target, const char* self,
                           const LpObjectPayPrice* price,
                           int32_t using_custom,
                           LpPaymentValidation* out) {
    const int32_t* amount_p = has_amount ? &amount : nullptr;
    const int32_t* balance_p = has_balance ? &balance : nullptr;
    return lp_payment_validate(amount_p, has_amount ? 0 : 1, balance_p,
                               is_resident, target, self, price,
                               using_custom, out, nullptr, nullptr);
}

int main() {
    int32_t v32 = 0;
    int32_t presets[8];
    int32_t count = -1;
    char buf[512];
    char small[16];
    LpPaymentValidation validation = LP_PAYMENT_VALID;
    int32_t avail = -1;
    int32_t req = -1;
    LpPaymentSubmitResult submit_result;

    const char* self_uuid = "aaaaaaaa-1111-2222-3333-444444444444";
    const char* target_uuid = "bbbbbbbb-2222-3333-4444-555555555555";

    /* ---- P1: resident defaults + no-reply loading state -------- */
    std::printf("P1 resident defaults\n");
    static const int32_t kResident[4] = {1, 5, 10, 20};
    check("default presets are [1, 5, 10, 20]",
          lp_payment_default_presets(presets, 8, &count) == 1 &&
          presets_are(presets, count, kResident, 4));
    check("resident custom input visible",
          lp_payment_custom_allowed(1, nullptr) == 1);
    check("resident suggested custom is none",
          lp_payment_suggested_custom(1, nullptr, &v32) == 0);
    check("no PayPriceReply yet -> zero presets (loading)",
          lp_payment_visible_presets(nullptr, presets, 8, &count) == 1 &&
          count == 0);
    check("no PayPriceReply yet -> custom hidden (loading)",
          lp_payment_custom_allowed(0, nullptr) == 0);
    check("no PayPriceReply yet -> no suggestion",
          lp_payment_suggested_custom(0, nullptr, &v32) == 0);
    check("wire numbers pinned",
          LP_PAYMENT_MSG_REQUEST_PAY_PRICE == 161 &&
          LP_PAYMENT_MSG_PAY_PRICE_REPLY == 162 &&
          LP_PAYMENT_MSG_MONEY_TRANSFER_REQUEST == 311 &&
          LP_PAYMENT_MSG_MONEY_BALANCE_REQUEST == 313 &&
          LP_PAYMENT_MSG_MONEY_BALANCE_REPLY == 314);
    check("transaction types pinned",
          LP_PAYMENT_TRANS_GIFT == 5001 &&
          LP_PAYMENT_TRANS_PAY_OBJECT == 5008);
    check("sentinels + budgets pinned",
          LP_PAY_HIDE == -1 && LP_PAY_DEFAULT == -2 &&
          LP_PAY_MAX_BUTTONS == 4 &&
          LP_PAYMENT_MAX_DESCRIPTION_BYTES == 254 &&
          LP_PAYMENT_MAX_NOTICES == 100);

    /* ---- P2: vendor (LindenPaymentModalTest) ------------------- */
    std::printf("P2 vendor llSetPayPrice(PAY_HIDE, [75, PAY_HIDE, 150, PAY_DEFAULT])\n");
    static const int32_t kVendorRaw[4] = {75, LP_PAY_HIDE, 150, LP_PAY_DEFAULT};
    static const int32_t kVendorWant[3] = {75, 150, 20};
    LpObjectPayPrice vendor = make_price(LP_PAY_HIDE, kVendorRaw, 4);
    check("visible presets are [75, 150, 20]",
          lp_payment_visible_presets(&vendor, presets, 8, &count) == 1 &&
          presets_are(presets, count, kVendorWant, 3));
    check("vendor custom input hidden",
          lp_payment_custom_allowed(0, &vendor) == 0);
    check("vendor suggested custom is none",
          lp_payment_suggested_custom(0, &vendor, &v32) == 0);
    check("vendor is payable (presets visible)",
          lp_payment_is_payable(&vendor) == 1);

    /* ---- P3: tip jar (LindenPaymentModalTest) ------------------ */
    std::printf("P3 tip jar llSetPayPrice(25, [25, 50, 100, 250])\n");
    static const int32_t kTipRaw[4] = {25, 50, 100, 250};
    static const int32_t kTipWant[4] = {25, 50, 100, 250};
    LpObjectPayPrice tipjar = make_price(25, kTipRaw, 4);
    check("visible presets are [25, 50, 100, 250]",
          lp_payment_visible_presets(&tipjar, presets, 8, &count) == 1 &&
          presets_are(presets, count, kTipWant, 4));
    check("tip jar custom input visible",
          lp_payment_custom_allowed(0, &tipjar) == 1);
    check("tip jar suggested custom is 25",
          lp_payment_suggested_custom(0, &tipjar, &v32) == 1 && v32 == 25);
    check("tip jar is payable",
          lp_payment_is_payable(&tipjar) == 1);

    /* ---- P4: core vectors (LindenPaymentTest) ------------------ */
    std::printf("P4 core vectors\n");
    static const int32_t kCoreRaw[4] = {50, 100, LP_PAY_HIDE, LP_PAY_DEFAULT};
    static const int32_t kCoreWant[3] = {50, 100, 20};
    LpObjectPayPrice core_vendor = make_price(LP_PAY_HIDE, kCoreRaw, 4);
    check("[50, 100, PAY_HIDE, PAY_DEFAULT] -> [50, 100, 20]",
          lp_payment_visible_presets(&core_vendor, presets, 8, &count) == 1 &&
          presets_are(presets, count, kCoreWant, 3));
    check("core vendor custom hidden, payable",
          lp_payment_custom_allowed(0, &core_vendor) == 0 &&
          lp_payment_is_payable(&core_vendor) == 1);
    static const int32_t kDefRaw[4] = {LP_PAY_DEFAULT, LP_PAY_DEFAULT,
                                       LP_PAY_DEFAULT, LP_PAY_DEFAULT};
    LpObjectPayPrice defaults = make_price(LP_PAY_DEFAULT, kDefRaw, 4);
    check("all-PAY_DEFAULT -> [1, 5, 10, 20]",
          lp_payment_visible_presets(&defaults, presets, 8, &count) == 1 &&
          presets_are(presets, count, kResident, 4));
    check("all-PAY_DEFAULT custom allowed, no suggestion, payable",
          lp_payment_custom_allowed(0, &defaults) == 1 &&
          lp_payment_suggested_custom(0, &defaults, &v32) == 0 &&
          lp_payment_is_payable(&defaults) == 1);
    static const int32_t kLockRaw[4] = {LP_PAY_HIDE, LP_PAY_HIDE,
                                        LP_PAY_HIDE, LP_PAY_HIDE};
    LpObjectPayPrice locked = make_price(LP_PAY_HIDE, kLockRaw, 4);
    check("all-PAY_HIDE -> no presets",
          lp_payment_visible_presets(&locked, presets, 8, &count) == 1 &&
          count == 0);
    check("locked object not payable",
          lp_payment_is_payable(&locked) == 0 &&
          lp_payment_custom_allowed(0, &locked) == 0);
    check("null price -> is_payable -1",
          lp_payment_is_payable(nullptr) == -1);
    check("null out -> visible_presets -1",
          lp_payment_visible_presets(&vendor, nullptr, 8, &count) == -1);
    check("short capacity -> default_presets -1",
          lp_payment_default_presets(presets, 2, &count) == -1);

    /* ---- P5: sanitize digits ----------------------------------- */
    std::printf("P5 sanitize digits\n");
    check("\"-12.5 L$\" -> \"125\"",
          lp_payment_sanitize_digits("-12.5 L$", buf, sizeof(buf)) == 1 &&
          str_is(buf, "125"));
    check("10 digits truncate to 9",
          lp_payment_sanitize_digits("1234567890", buf, sizeof(buf)) == 1 &&
          str_is(buf, "123456789"));
    check("no digits -> empty",
          lp_payment_sanitize_digits("L$ --", buf, sizeof(buf)) == 1 &&
          str_is(buf, ""));
    check("empty -> empty",
          lp_payment_sanitize_digits("", buf, sizeof(buf)) == 1 &&
          str_is(buf, ""));
    check("null raw -> -1",
          lp_payment_sanitize_digits(nullptr, buf, sizeof(buf)) == -1);
    check("small buffer still NUL-terminates",
          lp_payment_sanitize_digits("123456789", small, sizeof(small)) == 1 &&
          std::strlen(small) < sizeof(small));

    /* ---- P6: parse positive amount ----------------------------- */
    std::printf("P6 parse positive amount\n");
    check("\"125\" -> 125",
          lp_payment_parse_positive_amount("125", &v32) == 1 && v32 == 125);
    check("\" 42 \" trims -> 42",
          lp_payment_parse_positive_amount(" 42 ", &v32) == 1 && v32 == 42);
    check("\"0\" -> no amount",
          lp_payment_parse_positive_amount("0", &v32) == 0);
    check("\"-5\" -> no amount",
          lp_payment_parse_positive_amount("-5", &v32) == 0);
    check("\"12.5\" -> no amount",
          lp_payment_parse_positive_amount("12.5", &v32) == 0);
    check("\"9999999999\" overflows int32 -> no amount",
          lp_payment_parse_positive_amount("9999999999", &v32) == 0);
    check("empty -> no amount",
          lp_payment_parse_positive_amount("", &v32) == 0);
    check("null raw -> no amount",
          lp_payment_parse_positive_amount(nullptr, &v32) == 0);
    check("null out -> -1",
          lp_payment_parse_positive_amount("125", nullptr) == -1);

    /* ---- P7: draft amount (custom wins over preset) ------------ */
    std::printf("P7 draft amount\n");
    check("preset 50 + empty custom -> 50",
          lp_payment_draft_amount(50, "", &v32) == 1 && v32 == 50);
    check("no preset + custom \"125\" -> 125",
          lp_payment_draft_amount(-1, "125", &v32) == 1 && v32 == 125);
    check("preset 50 + custom \"125\" -> 125 (custom wins)",
          lp_payment_draft_amount(50, "125", &v32) == 1 && v32 == 125);
    check("no preset + empty custom -> no amount",
          lp_payment_draft_amount(-1, "", &v32) == 0);
    check("preset 50 + custom \"0\" -> no amount",
          lp_payment_draft_amount(50, "0", &v32) == 0);
    check("null custom reads as empty",
          lp_payment_draft_amount(50, nullptr, &v32) == 1 && v32 == 50);
    check("null out -> -1",
          lp_payment_draft_amount(50, "", nullptr) == -1);

    /* ---- P8: validate, trunk order ----------------------------- */
    std::printf("P8 validate\n");
    check("empty draft -> EmptyAmount",
          validate_simple(0, 0, 500, 1, 1, target_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_EMPTY_AMOUNT);
    check("valid preset 50 vs balance 500 -> Valid",
          validate_simple(50, 1, 500, 1, 1, target_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_VALID);
    check("zero amount -> InvalidAmount",
          validate_simple(0, 1, 500, 1, 1, target_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_INVALID_AMOUNT);
    check("over-balance 501 vs 500 -> InsufficientBalance(500, 501)",
          [&] {
              int32_t amt = 501;
              int32_t bal = 500;
              return lp_payment_validate(&amt, 0, &bal, 1, target_uuid,
                                         self_uuid, nullptr, 1, &validation,
                                         &avail, &req) == 1 &&
                     validation == LP_PAYMENT_INSUFFICIENT_BALANCE &&
                     avail == 500 && req == 501;
          }());
    check("self-transfer -> SelfTransferNotAllowed",
          validate_simple(10, 1, 500, 1, 1, self_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_SELF_TRANSFER);
    check("self-transfer beats over-balance (order)",
          validate_simple(999, 1, 500, 1, 1, self_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_SELF_TRANSFER);
    check("unknown balance -> BalanceUnavailable",
          validate_simple(10, 1, 0, 0, 1, target_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_BALANCE_UNAVAILABLE);
    check("locked object -> ObjectNotPayable",
          validate_simple(10, 1, 500, 1, 0, target_uuid, self_uuid, &locked,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_OBJECT_NOT_PAYABLE);
    check("vendor custom while hidden -> CustomAmountHidden",
          validate_simple(10, 1, 500, 1, 0, target_uuid, self_uuid, &vendor,
                          1, &validation) == 1 &&
          validation == LP_PAYMENT_CUSTOM_HIDDEN);
    check("vendor preset while custom hidden -> Valid",
          validate_simple(75, 1, 500, 1, 0, target_uuid, self_uuid, &vendor,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_VALID);
    check("object with no reply yet skips payability -> Valid",
          validate_simple(10, 1, 500, 1, 0, target_uuid, self_uuid, nullptr,
                          0, &validation) == 1 &&
          validation == LP_PAYMENT_VALID);
    check("non-numeric custom -> InvalidAmount (not Empty)",
          [&] {
              int32_t bal = 500;
              return lp_payment_validate(nullptr, 0, &bal, 1, target_uuid,
                                         self_uuid, nullptr, 1, &validation,
                                         nullptr, nullptr) == 1 &&
                     validation == LP_PAYMENT_INVALID_AMOUNT;
          }());
    check("null out_validation -> -1",
          validate_simple(10, 1, 500, 1, 1, target_uuid, self_uuid, nullptr,
                          0, nullptr) == -1);

    /* ---- P9: confirm gates ------------------------------------- */
    std::printf("P9 confirm gates\n");
    check("ENTRY + Valid may advance",
          lp_payment_can_advance(LP_PAYMENT_STEP_ENTRY,
                                 LP_PAYMENT_VALID) == 1);
    check("ENTRY + Empty may not advance",
          lp_payment_can_advance(LP_PAYMENT_STEP_ENTRY,
                                 LP_PAYMENT_EMPTY_AMOUNT) == 0);
    check("CONFIRM + Valid may not advance (already there)",
          lp_payment_can_advance(LP_PAYMENT_STEP_CONFIRM,
                                 LP_PAYMENT_VALID) == 0);
    check("ENTRY + Valid may NOT transmit (single-tap guard)",
          lp_payment_can_transmit(LP_PAYMENT_STEP_ENTRY,
                                  LP_PAYMENT_VALID) == 0);
    check("CONFIRM + Valid may transmit",
          lp_payment_can_transmit(LP_PAYMENT_STEP_CONFIRM,
                                  LP_PAYMENT_VALID) == 1);
    check("CONFIRM + Invalid may not transmit",
          lp_payment_can_transmit(LP_PAYMENT_STEP_CONFIRM,
                                  LP_PAYMENT_INVALID_AMOUNT) == 0);
    check("CONFIRM + Insufficient may not transmit",
          lp_payment_can_transmit(LP_PAYMENT_STEP_CONFIRM,
                                  LP_PAYMENT_INSUFFICIENT_BALANCE) == 0);

    /* ---- P10: validation messages ------------------------------ */
    std::printf("P10 validation messages\n");
    check("Valid -> no message",
          lp_payment_validation_message(LP_PAYMENT_VALID, 0, 0, buf,
                                        sizeof(buf)) == 0 &&
          str_is(buf, ""));
    check("EmptyAmount -> no message",
          lp_payment_validation_message(LP_PAYMENT_EMPTY_AMOUNT, 0, 0, buf,
                                        sizeof(buf)) == 0 &&
          str_is(buf, ""));
    check("InvalidAmount -> whole-number line",
          lp_payment_validation_message(LP_PAYMENT_INVALID_AMOUNT, 0, 0,
                                        buf, sizeof(buf)) == 1 &&
          str_is(buf, "Enter a whole-number amount of at least L$ 1."));
    check("BalanceUnavailable -> waiting line",
          lp_payment_validation_message(LP_PAYMENT_BALANCE_UNAVAILABLE, 0,
                                        0, buf, sizeof(buf)) == 1 &&
          std::strstr(buf, "Waiting for your L$ balance") != nullptr);
    check("InsufficientBalance(500, 501) names both amounts",
          lp_payment_validation_message(LP_PAYMENT_INSUFFICIENT_BALANCE,
                                        500, 501, buf, sizeof(buf)) == 1 &&
          std::strstr(buf, "L$ 501") != nullptr &&
          std::strstr(buf, "L$ 500") != nullptr);
    check("SelfTransfer -> cannot-send-to-yourself line",
          lp_payment_validation_message(LP_PAYMENT_SELF_TRANSFER, 0, 0,
                                        buf, sizeof(buf)) == 1 &&
          std::strstr(buf, "yourself") != nullptr);
    check("CustomHidden -> vendor-only-presets line",
          lp_payment_validation_message(LP_PAYMENT_CUSTOM_HIDDEN, 0, 0,
                                        buf, sizeof(buf)) == 1 &&
          std::strstr(buf, "preset") != nullptr);
    check("ObjectNotPayable -> disabled-options line",
          lp_payment_validation_message(LP_PAYMENT_OBJECT_NOT_PAYABLE, 0,
                                        0, buf, sizeof(buf)) == 1 &&
          std::strstr(buf, "disabled") != nullptr);
    check("null out -> -1",
          lp_payment_validation_message(LP_PAYMENT_VALID, 0, 0, nullptr,
                                        0) == -1);

    /* ---- P11: description sanitizer ---------------------------- */
    std::printf("P11 description sanitizer\n");
    check("trims surrounding whitespace",
          lp_payment_sanitize_description("  thanks!  ", buf,
                                          sizeof(buf)) == 1 &&
          str_is(buf, "thanks!"));
    check("blank -> empty",
          lp_payment_sanitize_description("   ", buf, sizeof(buf)) == 1 &&
          str_is(buf, ""));
    {
        char long_ascii[301];
        std::memset(long_ascii, 'a', 300);
        long_ascii[300] = '\0';
        check("300 ASCII chars truncate to 254 bytes",
              lp_payment_sanitize_description(long_ascii, buf,
                                              sizeof(buf)) == 1 &&
              std::strlen(buf) == 254);
    }
    {
        /* 200 x U+00E9 (2 bytes each) = 400 bytes -> 127 chars = 254 bytes */
        char wide[401];
        size_t w = 0;
        for (int i = 0; i < 200; ++i) {
            wide[w++] = static_cast<char>(0xC3);
            wide[w++] = static_cast<char>(0xA9);
        }
        wide[w] = '\0';
        check("multi-byte cut lands on a code-point boundary (254 bytes)",
              lp_payment_sanitize_description(wide, buf, sizeof(buf)) == 1 &&
              std::strlen(buf) == 254 &&
              static_cast<unsigned char>(buf[252]) == 0xC3 &&
              static_cast<unsigned char>(buf[253]) == 0xA9);
    }
    {
        /* 85 x U+20AC (3 bytes each) = 255 bytes -> 84 chars = 252 bytes */
        char euro[256];
        size_t w = 0;
        for (int i = 0; i < 85; ++i) {
            euro[w++] = static_cast<char>(0xE2);
            euro[w++] = static_cast<char>(0x82);
            euro[w++] = static_cast<char>(0xAC);
        }
        euro[w] = '\0';
        check("3-byte chars: 85 euros truncate to 84 (252 bytes)",
              lp_payment_sanitize_description(euro, buf, sizeof(buf)) == 1 &&
              std::strlen(buf) == 252);
    }
    check("null description -> -1",
          lp_payment_sanitize_description(nullptr, buf, sizeof(buf)) == -1);

    /* ---- P12: session verbs fail honestly ---------------------- */
    std::printf("P12 session verbs\n");
    LpObjectPayPrice out_price;
    check("request_price -> LP_NOT_LINKED",
          lp_payment_request_price(target_uuid, nullptr, 0,
                                   &out_price) == LP_NOT_LINKED);
    check("submit confirmed -> LP_NOT_LINKED (no live leg)",
          lp_payment_submit(target_uuid, "Friendly Pal", 50, 1, nullptr,
                            "thanks", 0, 1,
                            &submit_result) == LP_NOT_LINKED);
    check("submit UNCONFIRMED -> LP_ILLEGAL_STATE (gate, sends nothing)",
          lp_payment_submit(target_uuid, "Friendly Pal", 50, 1, nullptr,
                            "thanks", 0, 0,
                            &submit_result) == LP_ILLEGAL_STATE);
    check("submit null target -> LP_INVALID_ARGUMENT",
          lp_payment_submit(nullptr, "Friendly Pal", 50, 1, nullptr, "",
                            0, 1, &submit_result) == LP_INVALID_ARGUMENT);
    check("refresh_balance -> LP_NOT_LINKED",
          lp_payment_refresh_balance() == LP_NOT_LINKED);
    check("balance -> LP_NOT_LINKED (no stable default)",
          lp_payment_balance(&v32) == LP_NOT_LINKED);
    check("notices_count -> LP_NOT_LINKED",
          lp_payment_notices_count(&v32) == LP_NOT_LINKED);
    LpPaymentNotice out_notice;
    check("notice_at -> LP_NOT_LINKED",
          lp_payment_notice_at(0, &out_notice) == LP_NOT_LINKED);
    check("notice_open -> LP_NOT_LINKED",
          lp_payment_notice_open() == LP_NOT_LINKED);

    std::printf("payment: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
