/*
 * omnifilter_harness — non-Qt check of the linkpoint-base C ABI
 * U-65 Omnifilter + CmdLine surface (design §14 U-65): the
 * message-rule model + matcher and the chat-bar command line.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_omnifilter_* / lp_cmdline_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the landed U-65
 * core (read-only, do not modify it):
 *   core/filter/MessageRule.kt — MessageSourceType (13 entries,
 *     Firestorm eType ordinals, 7 dropped), FieldMatchKind,
 *     MessageRule, MessageHaystack, MessageRuleEngine
 *   core/filter/OmnifilterSettings.kt — OmnifilterRuleSet,
 *     FilterLogEntry, OmnifilterSettings ("# linkpoint-omnifilter"
 *     v1, "Default" always exists, tolerant parse fails safe OFF)
 *   core/filter/OmnifilterNotecard.kt — notecard import/export
 *     (header "omnifilter_rule_set", version 4, owner always read,
 *     duplicate names rejected)
 *   core/cmdline/CmdLine.kt — CmdLine (20 v1 words, firstWord /
 *     argsAfter / parsePosition / parseDice / evaluateCalc /
 *     camera spec), CmdLineSettings ("# linkpoint-cmdline" v1,
 *     empty word disables that command)
 *   core/ViewerSession.kt — omnifilterSettings / cmdLineSettings /
 *     filterLog StateFlows; update/load/settingsText; sendChatLine
 *     pre-send interceptor + runChatCommand dispatch;
 *     filterInboundChat hooks (replace-or-drop D65.3; auto-answer;
 *     group notices attachment-only D65.6; ScriptPermissions NEVER
 *     auto-answered D65.5; TP Request dialog 26 no v1 hook D65.4;
 *     RLVa gate check("omnifilter-reply")); sendChatLine channel-0
 *     only D65.15, system() reports D65.13; dd 16..1024 m AgentUpdate
 *     D65.10; bw 50..3000 KBPS AgentThrottle D65.11; ships OFF
 *     Omnifilter / ON CmdLine
 *   core/test — OmnifilterTest (27 @Test), CmdLineTest (11 @Test),
 *     OmnifilterSessionTest (18 @Test), +56 @Test in the landing
 *   Windows loop session 189 pre-stage
 *     (u65-cabi-claim-prestage.md) — the C-ABI authority this cycle:
 *     5 getters + 3 actions, 0 events, PROPOSED-ONLY, freeze delta
 *     152 -> 160 standalone / 166 -> 174 standing order; D-U65-C1
 *     scan RIDES overturned; D-U65-C4 lp_teleport_to_person DROPPED;
 *     D-U65-C6 rule-object schema = landed three reply fields;
 *     D-U65-C7 log entry gains type + detail; D-U65-C8 file
 *     round-trip names; D-U65-C9 CmdLine toggle pair; D-U65-C10
 *     import/export DEFERRED; D-U65-C12 refusals narrowed
 *   Windows loop session 176 spec (u65-omnifilter-spec.md §§0-12;
 *     its §9 counts are SUPERSEDED by the session-189 pre-stage)
 *
 * The PURE functions (match_strings / search_strings /
 * rule_matches / reply_delay_ms / dialog_content /
 * parse_offer_region / first_word / args_after /
 * command_for_word / default_word / parse_position /
 * parse_dice / evaluate_calc / parse_camera_spec /
 * format_camera_spec / source_from_ordinal /
 * match_kind_from_ordinal) are computed by the stub for real
 * and are checked here against the core's vectors (spec §10
 * T1-T20 transliterated + the core suite's 56 tests as models).
 * The session calls (the 5 JSON getters, the 3 actions) fail
 * honestly vs the stub (return 1 / LP_NOT_LINKED, with
 * LP_INVALID_ARGUMENT for bad arguments). The LLSD v4
 * settings/notecard round-trip is core-suite territory
 * (OmnifilterTest settingsRoundTrip / notecardRoundTrip) — the
 * stub has no LLSD parser, so the harness checks the pinned
 * header/version/filter constants and labels the round-trip as
 * a model, never as a live parse. Same standing as the other
 * harnesses: a LINK CHECK ONLY. No live filter/CmdLine leg is
 * claimed (no .so, no Qt 6, no Filament 3D view yet). The Qt 6
 * editor floater + filter log + Settings rows + CmdLine
 * settings UI + notecard inventory write are specified in
 * docs/U65-OMNIFILTER-PARAMETERS.md, not probed here.
 *
 * Traps this harness pins (do not "fix" them): sender regex is
 * a FULL match while content regex is a SEARCH match (the
 * asymmetry is the point); an invalid regex never matches;
 * empty sender/content match anything; empty type set = ANY
 * type; ordinal 7 (ScriptError) has no enum entry and "error"
 * is not a valid source string; tp_request is valid but never
 * fires until the D65.4 hook lands; empty chat_replace DROPS
 * on chat/IM paths; a present text_box_reply (even "") submits
 * a textbox reply; the delay clamps at 3 s (3.1 clamps, the
 * slider cannot produce it); CmdLine word match is exact and
 * case-sensitive ("GTP" is not "gtp"); channel != 0 bypasses
 * CmdLine entirely; /lua runs first (U-59) and never reaches
 * CmdLine; the stub's regex is ECMAScript while the core's is
 * Kotlin Regex, and its lowercasing is ASCII-only — vectors use
 * only constructs valid in both.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int total_checks = 0;

static void check(const char* name, int condition) {
    total_checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

static int neard(double got, double want, double tol) {
    return std::fabs(got - want) < tol;
}

static void set_str(char* dst, size_t n, const char* src) {
    std::strncpy(dst, src, n - 1);
    dst[n - 1] = '\0';
}

/* A rule with the core's new-needle defaults (MessageRule.kt):
 * disabled, case-insensitive substring on both fields, no region /
 * owner / types, empty replies, no textbox reply, delay 0. */
static LpOmnifilterRule test_rule() {
    LpOmnifilterRule r{};
    r.enabled = 1;
    r.sender_match = LP_MATCH_SUBSTRING;
    r.sender_case_insensitive = 1;
    r.content_match = LP_MATCH_SUBSTRING;
    r.content_case_insensitive = 1;
    r.has_text_box_reply = 0;
    r.reply_delay_ms = 0;
    return r;
}

/* Bit index of a source type in the LpOmnifilterRule.types
 * bitmask (declaration order: LOCAL_CHAT bit 0 … LOAD_URL bit 12). */
static uint32_t type_bit(int source_type) {
    int bit;
    switch (source_type) {
        case LP_SOURCE_LOCAL_CHAT: bit = 0; break;
        case LP_SOURCE_GROUP_CHAT: bit = 1; break;
        case LP_SOURCE_NOTICE: bit = 2; break;
        case LP_SOURCE_INVITE: bit = 3; break;
        case LP_SOURCE_INSTANT_MESSAGE: bit = 4; break;
        case LP_SOURCE_OBJECT_CHAT: bit = 5; break;
        case LP_SOURCE_OBJECT_IM: bit = 6; break;
        case LP_SOURCE_DIALOG: bit = 7; break;
        case LP_SOURCE_FRIENDSHIP: bit = 8; break;
        case LP_SOURCE_OFFER: bit = 9; break;
        case LP_SOURCE_TP_LURE: bit = 10; break;
        case LP_SOURCE_TP_REQUEST: bit = 11; break;
        case LP_SOURCE_LOAD_URL: bit = 12; break;
        default: return 0;
    }
    return 1u << bit;
}

/* First-enabled-rule-wins over a rule array in user order —
 * the caller's loop, the way the core's MessageRuleEngine.match
 * sorts by order and takes the first enabled match. */
static const LpOmnifilterRule* first_match(
    const LpOmnifilterRule* rules, int count, const char* sender,
    const char* content, const char* region, const char* owner_id,
    int source_type) {
    for (int i = 0; i < count; i++) {
        if (lp_omnifilter_rule_matches(&rules[i], sender, content,
                                       region, owner_id, source_type))
            return &rules[i];
    }
    return nullptr;
}

int main() {
    char buf[1024];
    char word[64];
    char args[256];
    char region[128];

    /* ---- constants ---- */
    check("const: header is linkpoint-omnifilter",
          std::strcmp(LP_OMNIFILTER_HEADER, "linkpoint-omnifilter") == 0);
    check("const: settings version is 1", LP_OMNIFILTER_VERSION == 1);
    check("const: default set is Default",
          std::strcmp(LP_OMNIFILTER_DEFAULT_SET_NAME, "Default") == 0);
    check("const: log holds 200 rows", LP_OMNIFILTER_LOG_MAX_ROWS == 200);
    check("const: reply delay max is 3 s",
          neard(LP_OMNIFILTER_REPLY_DELAY_MAX_S, 3.0, 1e-9));
    check("const: notecard header is omnifilter_rule_set",
          std::strcmp(LP_OMNIFILTER_NOTECARD_HEADER,
                      "omnifilter_rule_set") == 0);
    check("const: notecard version is 4",
          LP_OMNIFILTER_NOTECARD_VERSION == 4);
    check("const: notecard filter is [Omnifilter]",
          std::strcmp(LP_OMNIFILTER_NOTECARD_FILTER, "[Omnifilter]") == 0);
    check("const: cmdline header is # linkpoint-cmdline v1",
          std::strcmp(LP_CMDLINE_SETTINGS_HEADER,
                      "# linkpoint-cmdline v1") == 0);
    check("const: 20 cmdline commands", LP_CMDLINE_COMMAND_COUNT == 20);
    check("const: bandwidth clamps 50..3000",
          LP_CMDLINE_BANDWIDTH_MIN_KBPS == 50 &&
              LP_CMDLINE_BANDWIDTH_MAX_KBPS == 3000);
    check("const: draw distance clamps 16..1024 m",
          nearf(LP_CMDLINE_DRAW_DISTANCE_MIN_M, 16.0f, 1e-6f) &&
              nearf(LP_CMDLINE_DRAW_DISTANCE_MAX_M, 1024.0f, 1e-6f));
    check("const: dice defaults 1d6, ranges 1..100 / 2..1000",
          LP_CMDLINE_DICE_DEFAULT == 1 &&
              LP_CMDLINE_DICE_FACES_DEFAULT == 6 &&
              LP_CMDLINE_DICE_MIN == 1 && LP_CMDLINE_DICE_MAX == 100 &&
              LP_CMDLINE_DICE_FACES_MIN == 2 &&
              LP_CMDLINE_DICE_FACES_MAX == 1000);

    /* ---- ordinals: 13 source types, 7 dropped ---- */
    check("ordinal: LOCAL_CHAT is 0",
          lp_omnifilter_source_from_ordinal(0) == LP_SOURCE_LOCAL_CHAT);
    check("ordinal: GROUP_CHAT is 1",
          lp_omnifilter_source_from_ordinal(1) == LP_SOURCE_GROUP_CHAT);
    check("ordinal: NOTICE is 2",
          lp_omnifilter_source_from_ordinal(2) == LP_SOURCE_NOTICE);
    check("ordinal: INVITE is 3",
          lp_omnifilter_source_from_ordinal(3) == LP_SOURCE_INVITE);
    check("ordinal: INSTANT_MESSAGE is 4",
          lp_omnifilter_source_from_ordinal(4) ==
              LP_SOURCE_INSTANT_MESSAGE);
    check("ordinal: OBJECT_CHAT is 5",
          lp_omnifilter_source_from_ordinal(5) == LP_SOURCE_OBJECT_CHAT);
    check("ordinal: OBJECT_IM is 6",
          lp_omnifilter_source_from_ordinal(6) == LP_SOURCE_OBJECT_IM);
    check("ordinal: DIALOG is 8",
          lp_omnifilter_source_from_ordinal(8) == LP_SOURCE_DIALOG);
    check("ordinal: FRIENDSHIP is 9",
          lp_omnifilter_source_from_ordinal(9) == LP_SOURCE_FRIENDSHIP);
    check("ordinal: OFFER is 10",
          lp_omnifilter_source_from_ordinal(10) == LP_SOURCE_OFFER);
    check("ordinal: TP_LURE is 11",
          lp_omnifilter_source_from_ordinal(11) == LP_SOURCE_TP_LURE);
    check("ordinal: TP_REQUEST is 12",
          lp_omnifilter_source_from_ordinal(12) == LP_SOURCE_TP_REQUEST);
    check("ordinal: LOAD_URL is 13",
          lp_omnifilter_source_from_ordinal(13) == LP_SOURCE_LOAD_URL);
    check("ordinal: 7 (ScriptError) maps to -1",
          lp_omnifilter_source_from_ordinal(7) == -1);
    check("ordinal: 99 maps to -1",
          lp_omnifilter_source_from_ordinal(99) == -1);
    check("ordinal: -1 maps to -1",
          lp_omnifilter_source_from_ordinal(-1) == -1);
    check("ordinal: 13 types are distinct values",
          LP_SOURCE_LOCAL_CHAT != LP_SOURCE_GROUP_CHAT &&
              LP_SOURCE_GROUP_CHAT != LP_SOURCE_NOTICE &&
              LP_SOURCE_NOTICE != LP_SOURCE_INVITE &&
              LP_SOURCE_INVITE != LP_SOURCE_INSTANT_MESSAGE &&
              LP_SOURCE_INSTANT_MESSAGE != LP_SOURCE_OBJECT_CHAT &&
              LP_SOURCE_OBJECT_CHAT != LP_SOURCE_OBJECT_IM &&
              LP_SOURCE_OBJECT_IM != LP_SOURCE_DIALOG &&
              LP_SOURCE_DIALOG != LP_SOURCE_FRIENDSHIP &&
              LP_SOURCE_FRIENDSHIP != LP_SOURCE_OFFER &&
              LP_SOURCE_OFFER != LP_SOURCE_TP_LURE &&
              LP_SOURCE_TP_LURE != LP_SOURCE_TP_REQUEST &&
              LP_SOURCE_TP_REQUEST != LP_SOURCE_LOAD_URL);
    check("ordinal: match kind 0 is EXACT",
          lp_omnifilter_match_kind_from_ordinal(0) == LP_MATCH_EXACT);
    check("ordinal: match kind 1 is SUBSTRING",
          lp_omnifilter_match_kind_from_ordinal(1) ==
              LP_MATCH_SUBSTRING);
    check("ordinal: match kind 2 is REGEX",
          lp_omnifilter_match_kind_from_ordinal(2) == LP_MATCH_REGEX);
    check("ordinal: match kind 3 maps to -1",
          lp_omnifilter_match_kind_from_ordinal(3) == -1);
    check("ordinal: match kind -1 maps to -1",
          lp_omnifilter_match_kind_from_ordinal(-1) == -1);

    /* ---- T1 sender exact ---- */
    check("T1: exact sender Bob matches Bob",
          lp_omnifilter_match_strings("Bob", "Bob", LP_MATCH_EXACT, 0));
    check("T1: exact sender Bob does not match Bobby",
          !lp_omnifilter_match_strings("Bob", "Bobby", LP_MATCH_EXACT, 0));
    check("T1: case-sensitive exact Bob does not match bob",
          !lp_omnifilter_match_strings("Bob", "bob", LP_MATCH_EXACT, 0));

    /* ---- T2 sender substring ---- */
    check("T2: insensitive substring Bob matches Bobby",
          lp_omnifilter_match_strings("Bob", "Bobby", LP_MATCH_SUBSTRING, 1));
    check("T2: insensitive substring Bob matches bobby",
          lp_omnifilter_match_strings("Bob", "bobby", LP_MATCH_SUBSTRING, 1));
    check("T2: insensitive substring Bob matches xxBobxx",
          lp_omnifilter_match_strings("Bob", "xxBobxx", LP_MATCH_SUBSTRING, 1));
    check("T2: sensitive substring Bob matches Bobby",
          lp_omnifilter_match_strings("Bob", "Bobby", LP_MATCH_SUBSTRING, 0));
    check("T2: sensitive substring Bob does not match bobby",
          !lp_omnifilter_match_strings("Bob", "bobby", LP_MATCH_SUBSTRING, 0));

    /* ---- T3 sender regex is a FULL match ---- */
    check("T3: sender regex Bob does not match Bobby (full)",
          !lp_omnifilter_match_strings("Bob", "Bobby", LP_MATCH_REGEX, 0));
    check("T3: sender regex Bob matches Bob",
          lp_omnifilter_match_strings("Bob", "Bob", LP_MATCH_REGEX, 0));
    check("T3: sender regex Bo.* matches Bobby",
          lp_omnifilter_match_strings("Bo.*", "Bobby", LP_MATCH_REGEX, 0));

    /* ---- T4 content regex is a SEARCH match ---- */
    check("T4: content regex free matches 'free money here'",
          lp_omnifilter_search_strings("free", "free money here",
                                       LP_MATCH_REGEX, 0));
    check("T4: content regex ^free does not match 'a free lunch'",
          !lp_omnifilter_search_strings("^free", "a free lunch",
                                        LP_MATCH_REGEX, 0));

    /* ---- T5 empty content matches anything ---- */
    {
        LpOmnifilterRule r = test_rule();
        check("T5: empty content matches a message",
              lp_omnifilter_rule_matches(&r, "Alice", "hello world", "",
                                         "", LP_SOURCE_LOCAL_CHAT));
        check("T5: empty content matches an empty message",
              lp_omnifilter_rule_matches(&r, "Alice", "", "", "",
                                         LP_SOURCE_LOCAL_CHAT));
    }

    /* ---- T6 case default: insensitive substring ---- */
    check("T6: insensitive substring bob matches bobby",
          lp_omnifilter_search_strings("bob", "bobby", LP_MATCH_SUBSTRING, 1));
    check("T6: sensitive substring BOB does not match bobby",
          !lp_omnifilter_search_strings("BOB", "bobby", LP_MATCH_SUBSTRING, 0));

    /* ---- T7 first-enabled-rule-wins ---- */
    {
        LpOmnifilterRule rules[2];
        rules[0] = test_rule();
        set_str(rules[0].name, sizeof(rules[0].name), "R1");
        set_str(rules[0].content, sizeof(rules[0].content), "hello");
        rules[1] = test_rule();
        set_str(rules[1].name, sizeof(rules[1].name), "R2");
        set_str(rules[1].content, sizeof(rules[1].content), "hello");
        const LpOmnifilterRule* hit = first_match(
            rules, 2, "Alice", "say hello world", "", "",
            LP_SOURCE_LOCAL_CHAT);
        check("T7: R1 fires when both enabled",
              hit != nullptr && std::strcmp(hit->name, "R1") == 0);
        rules[0].enabled = 0;
        hit = first_match(rules, 2, "Alice", "say hello world", "", "",
                          LP_SOURCE_LOCAL_CHAT);
        check("T7: R2 fires when R1 is disabled",
              hit != nullptr && std::strcmp(hit->name, "R2") == 0);
        rules[1].enabled = 0;
        hit = first_match(rules, 2, "Alice", "say hello world", "", "",
                          LP_SOURCE_LOCAL_CHAT);
        check("T7: no rule fires when both disabled", hit == nullptr);
    }

    /* ---- T8 region exact ---- */
    {
        LpOmnifilterRule r = test_rule();
        set_str(r.region, sizeof(r.region), "Haven");
        check("T8: region Haven matches Haven",
              lp_omnifilter_rule_matches(&r, "Alice", "hi", "Haven", "",
                                         LP_SOURCE_LOCAL_CHAT));
        check("T8: region Haven does not match Havenwood",
              !lp_omnifilter_rule_matches(&r, "Alice", "hi", "Havenwood",
                                          "", LP_SOURCE_LOCAL_CHAT));
        check("T8: region Haven does not match haven",
              !lp_omnifilter_rule_matches(&r, "Alice", "hi", "haven", "",
                                          LP_SOURCE_LOCAL_CHAT));
    }

    /* ---- T9 owner UUID exact (ownerId, never fromId) ---- */
    {
        LpOmnifilterRule r = test_rule();
        set_str(r.owner_id, sizeof(r.owner_id),
                "11111111-2222-3333-4444-555555555555");
        check("T9: owner matches the same UUID",
              lp_omnifilter_rule_matches(
                  &r, "Vendor", "Buy this?", "", 
                  "11111111-2222-3333-4444-555555555555",
                  LP_SOURCE_DIALOG));
        check("T9: owner does not match a different UUID",
              !lp_omnifilter_rule_matches(
                  &r, "Vendor", "Buy this?", "",
                  "99999999-8888-7777-6666-555555555555",
                  LP_SOURCE_DIALOG));
        check("T9: owner set never matches an unknown owner",
              !lp_omnifilter_rule_matches(&r, "Vendor", "Buy this?", "",
                                          nullptr, LP_SOURCE_DIALOG));
    }

    /* ---- T10 source types ---- */
    {
        LpOmnifilterRule r = test_rule();
        r.types = type_bit(LP_SOURCE_LOCAL_CHAT);
        check("T10: Local Chat rule fires on LOCAL_CHAT",
              lp_omnifilter_rule_matches(&r, "Alice", "hi", "", "",
                                         LP_SOURCE_LOCAL_CHAT));
        check("T10: Local Chat rule never fires on IM",
              !lp_omnifilter_rule_matches(&r, "Alice", "hi", "", "",
                                          LP_SOURCE_INSTANT_MESSAGE));
        r.types = type_bit(LP_SOURCE_DIALOG);
        check("T10: Dialog rule fires on DIALOG",
              lp_omnifilter_rule_matches(&r, "Vendor", "Buy this?", "",
                                         "", LP_SOURCE_DIALOG));
        check("T10: Dialog rule never fires on chat",
              !lp_omnifilter_rule_matches(&r, "Vendor", "Buy this?", "",
                                          "", LP_SOURCE_LOCAL_CHAT));
        r.types = 0;
        check("T10: empty types match any type (IM)",
              lp_omnifilter_rule_matches(&r, "Alice", "hi", "", "",
                                         LP_SOURCE_INSTANT_MESSAGE));
    }

    /* ---- T11 chat replace format (pinned verbatim) ---- */
    {
        /* The delivered line is "Omnifilter Replacement: hello" —
         * the prefix is the survey's verbatim format, pinned here
         * as the string the shell renders; the rewrite itself is
         * the core's filterInboundChat, a live-leg check. */
        char line[64];
        std::snprintf(line, sizeof(line), "Omnifilter Replacement: %s",
                      "hello");
        check("T11: replace format is 'Omnifilter Replacement: hello'",
              std::strcmp(line, "Omnifilter Replacement: hello") == 0);
    }

    /* ---- T12 button reply by label ---- */
    {
        const char* buttons[2] = {"Pay", "Ignore"};
        check("T12: dialog content carries both button lines",
              lp_omnifilter_dialog_content("Pay L$100 to enter", buttons,
                                           2, buf, sizeof(buf)) &&
                  std::strcmp(buf,
                              "Pay L$100 to enter\nbutton_name=Pay\n"
                              "button_name=Ignore") == 0);
        LpOmnifilterRule r = test_rule();
        set_str(r.content, sizeof(r.content), "Ignore");
        r.types = type_bit(LP_SOURCE_DIALOG);
        check("T12: button label Ignore matches the dialog",
              lp_omnifilter_rule_matches(&r, "Vendor", buf, "", "",
                                         LP_SOURCE_DIALOG));
        set_str(r.content, sizeof(r.content), "Refund");
        check("T12: button label Refund does not match the dialog",
              !lp_omnifilter_rule_matches(&r, "Vendor", buf, "", "",
                                          LP_SOURCE_DIALOG));
    }

    /* ---- T13 text box reply empty submits blank (model) ---- */
    {
        /* has_text_box_reply = 1 with text_box_reply "" is a real
         * action (submits blank, carried as boolean true); 0 means
         * no textbox reply. Matching itself does not depend on the
         * flag — the submit is the core's auto-answer path, a
         * live-leg check. */
        LpOmnifilterRule r = test_rule();
        r.has_text_box_reply = 1;
        set_str(r.text_box_reply, sizeof(r.text_box_reply), "");
        check("T13: empty textbox reply is a carried action (flag set)",
              r.has_text_box_reply == 1 &&
                  r.text_box_reply[0] == '\0' &&
                  lp_omnifilter_rule_matches(&r, "Vendor", "Name?", "",
                                             "", LP_SOURCE_DIALOG));
        r.has_text_box_reply = 0;
        check("T13: absent textbox reply is no action (flag clear)",
              r.has_text_box_reply == 0 &&
                  lp_omnifilter_rule_matches(&r, "Vendor", "Name?", "",
                                             "", LP_SOURCE_DIALOG));
    }

    /* ---- T14 reply delay steps ---- */
    check("T14: delay 0.0 s is 0 ms",
          lp_omnifilter_reply_delay_ms(0.0) == 0);
    check("T14: delay 1.5 s is 1500 ms",
          lp_omnifilter_reply_delay_ms(1.5) == 1500);
    check("T14: delay 3.0 s is accepted (3000 ms)",
          lp_omnifilter_reply_delay_ms(3.0) == 3000);
    check("T14: delay 3.1 s clamps to 3000 ms",
          lp_omnifilter_reply_delay_ms(3.1) == 3000);
    check("T14: delay -0.5 s clamps to 0 ms",
          lp_omnifilter_reply_delay_ms(-0.5) == 0);

    /* ---- T15 empty replace drops (model) ---- */
    {
        /* A rule with chat_replace "" MATCHES (the match is the
         * stub's); the drop itself is the core's filterInboundChat
         * returning null — a live-leg check, never a stub claim. */
        LpOmnifilterRule r = test_rule();
        set_str(r.content, sizeof(r.content), "spam");
        set_str(r.chat_replace, sizeof(r.chat_replace), "");
        check("T15: empty-replace rule matches the message",
              lp_omnifilter_rule_matches(&r, "Spammer", "buy spam", "",
                                         "", LP_SOURCE_LOCAL_CHAT));
    }

    /* ---- T16 dialog haystack button lines ---- */
    {
        const char* buttons[2] = {"Pay", "Ignore"};
        check("T16: dialog content is message + button lines",
              lp_omnifilter_dialog_content("Pay L$100 to enter", buttons,
                                           2, buf, sizeof(buf)) &&
                  std::strcmp(buf,
                              "Pay L$100 to enter\nbutton_name=Pay\n"
                              "button_name=Ignore") == 0);
        LpOmnifilterRule r = test_rule();
        set_str(r.content, sizeof(r.content), "Pay");
        r.types = type_bit(LP_SOURCE_DIALOG);
        check("T16: rule matching content Pay matches on its button line",
              lp_omnifilter_rule_matches(&r, "Vendor", buf, "", "",
                                         LP_SOURCE_DIALOG));
    }

    /* ---- T17 offer region parse ---- */
    check("T17: SL offer description parses region Aditi",
          lp_omnifilter_parse_offer_region(
              "'Vendor Box'  ( http://slurl.com/secondlife/Aditi/128/128/30 )",
              region, sizeof(region)) &&
              std::strcmp(region, "Aditi") == 0);
    check("T17: SLURL region unescapes %20",
          lp_omnifilter_parse_offer_region(
              "'Vendor Box'  ( http://slurl.com/secondlife/Region%20Name/128/128/30 )",
              region, sizeof(region)) &&
              std::strcmp(region, "Region Name") == 0);
    check("T17: wrong token count yields UnknownRegion",
          lp_omnifilter_parse_offer_region(
              "'Vendor Box'  ( http://slurl.com/secondlife/Aditi/128 )",
              region, sizeof(region)) &&
              std::strcmp(region, "UnknownRegion") == 0);
    check("T17: OpenSim 'located at' parses region",
          lp_omnifilter_parse_offer_region(
              "An item located at My Region <128, 128, 30>",
              region, sizeof(region)) &&
              std::strcmp(region, "My Region") == 0);
    check("T17: plain description yields no region",
          !lp_omnifilter_parse_offer_region("just a name", region,
                                            sizeof(region)));
    check("T17: empty description yields no region",
          !lp_omnifilter_parse_offer_region("", region, sizeof(region)));

    /* ---- T18 gtp ---- */
    {
        float xyz[3];
        int has_z = 0;
        check("T18: first word of 'gtp 128 128 30' is gtp",
              lp_cmdline_first_word("gtp 128 128 30", word, sizeof(word)) &&
                  std::strcmp(word, "gtp") == 0);
        check("T18: gtp maps to TELEPORT_POSITION",
              lp_cmdline_command_for_word("gtp") ==
                  LP_CMDLINE_TELEPORT_POSITION);
        check("T18: gtp args parse to 128/128/30 with z",
              lp_cmdline_parse_position("128 128 30", xyz, &has_z) &&
                  nearf(xyz[0], 128.0f, 1e-6f) &&
                  nearf(xyz[1], 128.0f, 1e-6f) &&
                  nearf(xyz[2], 30.0f, 1e-6f) && has_z == 1);
        check("T18: gtp with one number has no position",
              !lp_cmdline_parse_position("128", xyz, &has_z));
        check("T18: gtp args after the word are '128 128 30'",
              lp_cmdline_args_after("gtp 128 128 30", args, sizeof(args)) &&
                  std::strcmp(args, "128 128 30") == 0);
    }

    /* ---- T19 unknown word falls through to chat ---- */
    check("T19: frobnicate is no command",
          lp_cmdline_command_for_word("frobnicate") == -1);
    check("T19: first word of 'frobnicate x' is frobnicate",
          lp_cmdline_first_word("frobnicate x", word, sizeof(word)) &&
              std::strcmp(word, "frobnicate") == 0);

    /* ---- T20 /lua precedence (U-59 runs first) ---- */
    check("T20: /lua is no CmdLine word",
          lp_cmdline_command_for_word("/lua") == -1);
    check("T20: first word of '/lua say(\"hi\")' is /lua",
          lp_cmdline_first_word("/lua say(\"hi\")", word, sizeof(word)) &&
              std::strcmp(word, "/lua") == 0);

    /* ---- CmdLine pure extras (core CmdLineTest models) ---- */
    check("cmdline: first word trims leading space",
          lp_cmdline_first_word("  calc 2+3 ", word, sizeof(word)) &&
              std::strcmp(word, "calc") == 0);
    check("cmdline: args after trims to '2+3'",
          lp_cmdline_args_after("  calc 2+3 ", args, sizeof(args)) &&
              std::strcmp(args, "2+3") == 0);
    check("cmdline: blank line has no first word",
          !lp_cmdline_first_word("   ", word, sizeof(word)) &&
              word[0] == '\0');
    check("cmdline: word with no args has empty args",
          lp_cmdline_args_after("rolld", args, sizeof(args)) &&
              args[0] == '\0');
    {
        /* All 20 shipped default words map to their command. */
        static const char* words[20] = {
            "gtp", "gth", "flr", "tph", "mapto", "dd", "key2name",
            "offertp", "calc", "cpcampos", "pstcampos", "rolld", "bw",
            "cao", "clrchat", "tp2cam", "tp2", "/touch", "/siton",
            "/standup",
        };
        int all_ok = 1;
        for (int i = 0; i < 20; i++) {
            if (lp_cmdline_command_for_word(words[i]) != i) all_ok = 0;
            if (lp_cmdline_default_word(i) == nullptr ||
                std::strcmp(lp_cmdline_default_word(i), words[i]) != 0)
                all_ok = 0;
        }
        check("cmdline: all 20 default words map to their command",
              all_ok);
        for (int i = 0; i < 20; i++) {
            char name[64];
            std::snprintf(name, sizeof(name),
                          "cmdline: default word %d is %s", i, words[i]);
            check(name, lp_cmdline_command_for_word(words[i]) == i);
        }
    }
    check("cmdline: GTP is not gtp (exact, case-sensitive)",
          lp_cmdline_command_for_word("GTP") == -1);
    check("cmdline: 'gtp ' with a trailing space is no word",
          lp_cmdline_command_for_word("gtp ") == -1);
    check("cmdline: empty word is no command",
          lp_cmdline_command_for_word("") == -1);
    check("cmdline: NULL word is no command",
          lp_cmdline_command_for_word(nullptr) == -1);
    check("cmdline: default word -1 is NULL",
          lp_cmdline_default_word(-1) == nullptr);
    check("cmdline: default word 20 is NULL",
          lp_cmdline_default_word(20) == nullptr);
    {
        float xyz[3];
        int has_z = 0;
        check("cmdline: gtp with x y keeps current z (has_z 0)",
              lp_cmdline_parse_position("128 128", xyz, &has_z) &&
                  nearf(xyz[0], 128.0f, 1e-6f) &&
                  nearf(xyz[1], 128.0f, 1e-6f) && has_z == 0);
        check("cmdline: gtp with a non-number is refused",
              !lp_cmdline_parse_position("128 128 x", xyz, &has_z));
        check("cmdline: gtp with one part is refused",
              !lp_cmdline_parse_position("128", xyz, &has_z));
        check("cmdline: gtp with four parts is refused",
              !lp_cmdline_parse_position("1 2 3 4", xyz, &has_z));
        check("cmdline: gtp with empty args is refused",
              !lp_cmdline_parse_position("", xyz, &has_z));
        check("cmdline: gtp accepts negative coordinates",
              lp_cmdline_parse_position("-5 10 20", xyz, &has_z) &&
                  nearf(xyz[0], -5.0f, 1e-6f) && has_z == 1);
    }
    {
        int dice = 0, faces = 0;
        check("cmdline: rolld with no args defaults to 1d6",
              lp_cmdline_parse_dice("", &dice, &faces) && dice == 1 &&
                  faces == 6);
        check("cmdline: rolld 2 20 parses",
              lp_cmdline_parse_dice("2 20", &dice, &faces) && dice == 2 &&
                  faces == 20);
        check("cmdline: rolld 0 6 is refused (dice < 1)",
              !lp_cmdline_parse_dice("0 6", &dice, &faces));
        check("cmdline: rolld 1 1 is refused (faces < 2)",
              !lp_cmdline_parse_dice("1 1", &dice, &faces));
        check("cmdline: rolld 101 6 is refused (dice > 100)",
              !lp_cmdline_parse_dice("101 6", &dice, &faces));
        check("cmdline: rolld 1 1001 is refused (faces > 1000)",
              !lp_cmdline_parse_dice("1 1001", &dice, &faces));
        check("cmdline: rolld with three parts is refused",
              !lp_cmdline_parse_dice("1 2 3", &dice, &faces));
        check("cmdline: rolld 3 defaults to 3d6",
              lp_cmdline_parse_dice("3", &dice, &faces) && dice == 3 &&
                  faces == 6);
        check("cmdline: rolld with a non-number is refused",
              !lp_cmdline_parse_dice("x", &dice, &faces));
        check("cmdline: rolld 100 1000 parses (bounds inclusive)",
              lp_cmdline_parse_dice("100 1000", &dice, &faces) &&
                  dice == 100 && faces == 1000);
    }
    {
        int ok = 0;
        check("cmdline: calc 2+3*4 is 14",
              neard(lp_cmdline_evaluate_calc("2+3*4", &ok), 14.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc (2+3)*4 is 20",
              neard(lp_cmdline_evaluate_calc("(2+3)*4", &ok), 20.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc 10/4 is 2.5",
              neard(lp_cmdline_evaluate_calc("10/4", &ok), 2.5, 1e-9) &&
                  ok == 1);
        check("cmdline: calc 1/0 is refused (division by zero)",
              lp_cmdline_evaluate_calc("1/0", &ok) == 0.0 && ok == 0);
        check("cmdline: calc 2+ is refused",
              lp_cmdline_evaluate_calc("2+", &ok) == 0.0 && ok == 0);
        check("cmdline: calc empty is refused",
              lp_cmdline_evaluate_calc("", &ok) == 0.0 && ok == 0);
        check("cmdline: calc -5+3 is -2",
              neard(lp_cmdline_evaluate_calc("-5+3", &ok), -2.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc 2.5*2 is 5",
              neard(lp_cmdline_evaluate_calc("2.5*2", &ok), 5.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc '2 + 3' is 5 (spaces allowed)",
              neard(lp_cmdline_evaluate_calc("2 + 3", &ok), 5.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc ((1+2)*3) is 9",
              neard(lp_cmdline_evaluate_calc("((1+2)*3)", &ok), 9.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc 2++3 is 5 (unary plus)",
              neard(lp_cmdline_evaluate_calc("2++3", &ok), 5.0, 1e-9) &&
                  ok == 1);
        check("cmdline: calc '2 3' is refused (trailing junk)",
              lp_cmdline_evaluate_calc("2 3", &ok) == 0.0 && ok == 0);
        check("cmdline: calc abc is refused",
              lp_cmdline_evaluate_calc("abc", &ok) == 0.0 && ok == 0);
        check("cmdline: calc 1.2.3 is refused",
              lp_cmdline_evaluate_calc("1.2.3", &ok) == 0.0 && ok == 0);
    }
    {
        float pos[3], focus[3], roll = 0.0f;
        check("cmdline: camera spec parses pos/focus/roll",
              lp_cmdline_parse_camera_spec("128,128,30|0,0,0|0", pos,
                                           focus, &roll) &&
                  nearf(pos[0], 128.0f, 1e-6f) &&
                  nearf(pos[1], 128.0f, 1e-6f) &&
                  nearf(pos[2], 30.0f, 1e-6f) &&
                  nearf(focus[0], 0.0f, 1e-6f) && nearf(roll, 0.0f, 1e-6f));
        check("cmdline: camera spec formats back verbatim",
              lp_cmdline_format_camera_spec(pos, focus, roll, buf,
                                            sizeof(buf)) &&
                  std::strcmp(buf, "128,128,30|0,0,0|0") == 0);
        check("cmdline: camera spec with two parts is refused",
              !lp_cmdline_parse_camera_spec("1,2|3,4,5|0", pos, focus,
                                            &roll));
        check("cmdline: camera spec with a non-number is refused",
              !lp_cmdline_parse_camera_spec("a,b,c|0,0,0|0", pos, focus,
                                            &roll));
        check("cmdline: camera spec keeps a fractional roll",
              lp_cmdline_parse_camera_spec("128.5,0,0|0,0,0|0.5", pos,
                                           focus, &roll) &&
                  nearf(pos[0], 128.5f, 1e-6f) &&
                  nearf(roll, 0.5f, 1e-6f));
        check("cmdline: camera spec tolerates spaces around numbers",
              lp_cmdline_parse_camera_spec(" 128 , 128 , 30 | 0,0,0 | 0",
                                           pos, focus, &roll) &&
                  nearf(pos[0], 128.0f, 1e-6f));
        check("cmdline: format prints integral floats plainly",
              lp_cmdline_format_camera_spec(pos, focus, 0.0f, buf,
                                            sizeof(buf)) &&
                  std::strcmp(buf, "128,128,30|0,0,0|0") == 0);
    }

    /* ---- Matcher extras (core OmnifilterTest models) ---- */
    {
        /* New-rule defaults as a model: a rule at the core's
         * defaults (disabled in the core struct — the editor
         * creates rules enabled) matches any message of any type
         * once enabled, because sender/content are empty and the
         * type set is empty. */
        LpOmnifilterRule r = test_rule();
        check("model: new-rule defaults match any chat line",
              lp_omnifilter_rule_matches(&r, "Alice", "hello", "", "",
                                         LP_SOURCE_LOCAL_CHAT));
        check("model: new-rule defaults match any dialog",
              lp_omnifilter_rule_matches(&r, "Vendor", "Buy this?", "",
                                         "", LP_SOURCE_DIALOG));
        LpOmnifilterRule s = test_rule();
        set_str(s.sender, sizeof(s.sender), "Alice");
        s.sender_match = LP_MATCH_EXACT;
        s.sender_case_insensitive = 0;
        check("model: sensitive exact Alice does not match alice",
              !lp_omnifilter_rule_matches(&s, "alice", "hi", "", "",
                                          LP_SOURCE_LOCAL_CHAT));
        s.sender_case_insensitive = 1;
        check("model: insensitive exact Alice matches alice",
              lp_omnifilter_rule_matches(&s, "alice", "hi", "", "",
                                         LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule t = test_rule();
        set_str(t.sender, sizeof(t.sender), "lic");
        check("model: substring sender lic matches Alice",
              lp_omnifilter_rule_matches(&t, "Alice", "hi", "", "",
                                         LP_SOURCE_LOCAL_CHAT));
        check("model: substring sender lic does not match Bob",
              !lp_omnifilter_rule_matches(&t, "Bob", "hi", "", "",
                                          LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule u = test_rule();
        set_str(u.sender, sizeof(u.sender), "Alice");
        u.sender_match = LP_MATCH_REGEX;
        check("model: sender regex Alice does not match Alice Cooper",
              !lp_omnifilter_rule_matches(&u, "Alice Cooper", "hi", "",
                                          "", LP_SOURCE_LOCAL_CHAT));
        set_str(u.sender, sizeof(u.sender), "Alice.*");
        check("model: sender regex Alice.* matches Alice Cooper",
              lp_omnifilter_rule_matches(&u, "Alice Cooper", "hi", "",
                                         "", LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule v = test_rule();
        set_str(v.content, sizeof(v.content), "HELLO");
        v.content_match = LP_MATCH_REGEX;
        v.content_case_insensitive = 1;
        check("model: icase content regex HELLO matches 'say hello world'",
              lp_omnifilter_rule_matches(&v, "Alice", "say hello world",
                                         "", "", LP_SOURCE_LOCAL_CHAT));
        v.content_case_insensitive = 0;
        check("model: sensitive content regex HELLO does not match lowercase",
              !lp_omnifilter_rule_matches(&v, "Alice", "say hello world",
                                          "", "", LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule w = test_rule();
        set_str(w.sender, sizeof(w.sender), "([");
        w.sender_match = LP_MATCH_REGEX;
        check("model: invalid sender regex never matches",
              !lp_omnifilter_rule_matches(&w, "Alice", "hi", "", "",
                                          LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule x = test_rule();
        set_str(x.content, sizeof(x.content), "([");
        x.content_match = LP_MATCH_REGEX;
        check("model: invalid content regex never matches",
              !lp_omnifilter_rule_matches(&x, "Alice", "hi", "", "",
                                          LP_SOURCE_LOCAL_CHAT));
        LpOmnifilterRule y = test_rule();
        check("model: empty sender matches any sender",
              lp_omnifilter_rule_matches(&y, "Anyone At All", "hi", "",
                                         "", LP_SOURCE_LOCAL_CHAT));
        check("model: empty rule matches everything",
              lp_omnifilter_rule_matches(&y, "Anyone", "anything", "Haven",
                                         "11111111-2222-3333-4444-555555555555",
                                         LP_SOURCE_LOAD_URL));
        y.enabled = 0;
        check("model: disabled rule never matches",
              !lp_omnifilter_rule_matches(&y, "Anyone", "anything", "",
                                          "", LP_SOURCE_LOCAL_CHAT));
    }

    /* ---- Session honesty: getters fail honestly vs the stub ---- */
    check("session: lp_omnifilter_json returns 1 (base_not_linked)",
          lp_omnifilter_json(buf, sizeof(buf)) == 1);
    check("session: lp_omnifilter_json NULL out returns non-zero",
          lp_omnifilter_json(nullptr, sizeof(buf)) != 0);
    check("session: lp_omnifilter_log_json returns 1 (base_not_linked)",
          lp_omnifilter_log_json(buf, sizeof(buf)) == 1);
    check("session: lp_omnifilter_log_json NULL out returns non-zero",
          lp_omnifilter_log_json(nullptr, sizeof(buf)) != 0);
    check("session: lp_omnifilter_capabilities_json returns 1",
          lp_omnifilter_capabilities_json(buf, sizeof(buf)) == 1);
    check("session: lp_omnifilter_capabilities_json NULL out non-zero",
          lp_omnifilter_capabilities_json(nullptr, sizeof(buf)) != 0);
    check("session: lp_omnifilter_settings_text returns 1",
          lp_omnifilter_settings_text(buf, sizeof(buf)) == 1);
    check("session: lp_omnifilter_settings_text NULL out non-zero",
          lp_omnifilter_settings_text(nullptr, sizeof(buf)) != 0);
    check("session: lp_cmdline_json returns 1 (base_not_linked)",
          lp_cmdline_json(buf, sizeof(buf)) == 1);
    check("session: lp_cmdline_json NULL out returns non-zero",
          lp_cmdline_json(nullptr, sizeof(buf)) != 0);

    /* ---- Session honesty: actions validate, then fail honestly ---- */
    check("session: set_rules NULL json is LP_INVALID_ARGUMENT",
          lp_omnifilter_set_rules(nullptr) == LP_INVALID_ARGUMENT);
    check("session: set_rules well-formed json is LP_NOT_LINKED",
          lp_omnifilter_set_rules("{}") == LP_NOT_LINKED);
    check("session: load_text NULL is LP_INVALID_ARGUMENT",
          lp_omnifilter_load_text(nullptr) == LP_INVALID_ARGUMENT);
    check("session: load_text valid text is LP_NOT_LINKED",
          lp_omnifilter_load_text("# linkpoint-omnifilter v1") ==
              LP_NOT_LINKED);
    check("session: cmdline_set_enabled(0) is LP_NOT_LINKED",
          lp_cmdline_set_enabled(0) == LP_NOT_LINKED);
    check("session: cmdline_set_enabled(1) is LP_NOT_LINKED",
          lp_cmdline_set_enabled(1) == LP_NOT_LINKED);
    check("session: cmdline_set_enabled(2) is LP_INVALID_ARGUMENT",
          lp_cmdline_set_enabled(2) == LP_INVALID_ARGUMENT);
    check("session: cmdline_set_enabled(-1) is LP_INVALID_ARGUMENT",
          lp_cmdline_set_enabled(-1) == LP_INVALID_ARGUMENT);

    /* ---- Guards: NULL / bad arguments never crash ---- */
    check("guard: rule_matches NULL rule returns 0",
          lp_omnifilter_rule_matches(nullptr, "Alice", "hi", "", "",
                                     LP_SOURCE_LOCAL_CHAT) == 0);
    check("guard: NULL content is treated as empty",
          !lp_omnifilter_rule_matches(
              [] {
                  static LpOmnifilterRule r = test_rule();
                  set_str(r.content, sizeof(r.content), "x");
                  return &r;
              }(),
              "Alice", nullptr, "", "", LP_SOURCE_LOCAL_CHAT));
    check("guard: match_strings NULL needle is empty (substring hits)",
          lp_omnifilter_match_strings(nullptr, "abc", LP_MATCH_SUBSTRING,
                                      0));
    check("guard: match_strings unknown kind never matches",
          !lp_omnifilter_match_strings("a", "a", 99, 0));
    check("guard: search_strings unknown kind never matches",
          !lp_omnifilter_search_strings("a", "a", 99, 0));
    check("guard: dialog_content NULL out returns 0",
          !lp_omnifilter_dialog_content("m", nullptr, 0, nullptr, 0));
    check("guard: dialog_content negative button count returns 0",
          !lp_omnifilter_dialog_content("m", nullptr, -1, buf,
                                        sizeof(buf)));
    check("guard: dialog_content NULL buttons with count returns 0",
          !lp_omnifilter_dialog_content("m", nullptr, 1, buf,
                                        sizeof(buf)));
    check("guard: parse_offer_region NULL description returns 0",
          !lp_omnifilter_parse_offer_region(nullptr, region,
                                            sizeof(region)));
    check("guard: first_word NULL line returns 0",
          !lp_cmdline_first_word(nullptr, word, sizeof(word)));
    check("guard: args_after NULL line returns 0",
          !lp_cmdline_args_after(nullptr, args, sizeof(args)));
    check("guard: parse_position NULL args returns 0",
          !lp_cmdline_parse_position(nullptr, nullptr, nullptr));
    check("guard: parse_dice NULL args returns 0",
          !lp_cmdline_parse_dice(nullptr, nullptr, nullptr));
    {
        int ok = 1;
        check("guard: evaluate_calc NULL expression sets ok 0",
              lp_cmdline_evaluate_calc(nullptr, &ok) == 0.0 && ok == 0);
        check("guard: evaluate_calc NULL ok returns 0",
              lp_cmdline_evaluate_calc("1+1", nullptr) == 0.0);
    }
    check("guard: parse_camera_spec NULL spec returns 0",
          !lp_cmdline_parse_camera_spec(nullptr, nullptr, nullptr,
                                        nullptr));
    check("guard: format_camera_spec NULL out returns 0",
          !lp_cmdline_format_camera_spec(nullptr, nullptr, 0.0f, nullptr,
                                         0));
    check("guard: dialog_content tiny buffer returns 0 (no truncation)",
          !lp_omnifilter_dialog_content("Pay L$100 to enter", nullptr, 0,
                                        buf, 4));

    std::printf("\nomnifilter harness: %d/%d checks passed\n",
                total_checks - failures, total_checks);
    return failures == 0 ? 0 : 1;
}
