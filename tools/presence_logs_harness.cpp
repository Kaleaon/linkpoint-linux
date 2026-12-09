/*
 * presence_logs_harness — non-Qt check of the mirror-cycle-343
 * Presence & Logs UI contract (Dec 9, 2026: Kaleaon/Linkpoint-Android
 * remote commit a60b1d1c "feat(viewer): add new UI layout packs and
 * movement preferences", parent cea65f1a; remote Android main
 * d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins PresenceAndLogsUi.kt blob
 * 71e9341289f48547fdc7451ec39af423a06b73b0 (32,749 B / 767 lines)
 * — fetched fresh via the GitHub API and SHA-verified this cycle —
 * plus the presence half of core/tools/PresenceAndAo.kt blob
 * 983ef37b09264cc763f6e77f8c6354d93495f57d (lines 1..96), the
 * ViewerHost presence / logs verbs (ViewerHost.kt blob a5451036,
 * the cycle-342 fetch), and the trunk Messages.kt ImDialog object
 * (blob d32489fc, 100,567 B / 2,377 lines). The pure companions
 * (status labels, fromKey, config defaults, active auto-reply
 * text, anim swap, export filename, share subject, account key /
 * label, confirm / status / empty texts, auto-reply policy,
 * record reversal) are computed FOR REAL by the stub; every
 * counted session verb fails honestly as LP_NOT_LINKED.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - PresenceStatus labels: ONLINE "Online", AWAY "Away", BUSY
 *    "Busy (Do Not Disturb)"; short labels "Online" / "Away" /
 *    "Busy". fromKey matches the enum NAME case-insensitively
 *    (ASCII fold), default ONLINE.
 *  - PresenceConfig defaults: ONLINE, DEFAULT_AWAY_MESSAGE /
 *    DEFAULT_BUSY_MESSAGE verbatim, busyAutoDeclineTp true.
 *    activeAutoReplyText: ONLINE -> none; AWAY/BUSY -> trimmed
 *    message, blank -> the default.
 *  - Anim swap: stop the previous status anim, then start the new
 *    one; same status -> no updates; ONLINE has no anim.
 *    AWAY_ANIM_ID fd037134-85d4-f241-72c6-4f42164fedee,
 *    BUSY_ANIM_ID efcf670c-2d18-8128-973a-034ebc806b67.
 *  - Auto-reply policy: 600,000 ms cooldown, 256 senders, oldest
 *    evicted; suppressed when ONLINE / not a standard agent IM /
 *    from a group / zero-UUID or self sender / inside [0,
 *    cooldown); a negative (nowMs - prev) DOES reply (clock
 *    skew); malformed sender id counts as the zero UUID.
 *  - Export filename: "linkpoint_chat_<safe>.txt", safe =
 *    [^A-Za-z0-9._-] -> "_" (one "_" per UTF-8 code point),
 *    blank -> "linkpoint". Share subject: "Linkpoint Chat Log —
 *    <label>". Account key "<grid>_<name>" (blank grid "agni",
 *    blank name "resident"); account label self / remembered /
 *    "Resident".
 *  - Sheet empty states, clear-confirm text, "Saved N log
 *    lines.", echo "[Auto-Reply · <shortLabel>] <text>".
 *  - ImDialog: BUSY_AUTO_RESPONSE 20, DENY_LURE 24, LURE_USER 22,
 *    MESSAGE_FROM_AGENT 0.
 *  - D-C343-6: lp_presence_switch_account never auto-logs in on
 *    Linux (no password stored) — the verb fails honestly as
 *    LP_NOT_LINKED and the pre-filled landing is documented, not
 *    executed here.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got ? got : "(null)");
        std::printf("      want: %s\n", want ? want : "(null)");
        failures++;
    }
}

static void check_status(const char* name, LpStatus got, LpStatus want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_int(const char* name, long long got, long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n", got);
        std::printf("      want: %lld\n", want);
        failures++;
    }
}

/* Distinct valid UUIDs for policy tests: index -> 36-char string. */
static void test_uuid(int i, char* out, size_t out_len) {
    std::snprintf(out, out_len, "%08x-1111-4111-8111-%012x",
                  (unsigned)i, (unsigned)i);
}

int main() {
    char buf[1024];
    char buf2[1024];
    LpPresenceConfig cfg;

    std::printf("presence labels\n");
    check_status("label ONLINE", lp_presence_status_label(
        LP_PRESENCE_ONLINE, buf, sizeof(buf)), LP_OK);
    check_str("label ONLINE text", buf, "Online");
    check_status("label AWAY", lp_presence_status_label(
        LP_PRESENCE_AWAY, buf, sizeof(buf)), LP_OK);
    check_str("label AWAY text", buf, "Away");
    check_status("label BUSY", lp_presence_status_label(
        LP_PRESENCE_BUSY, buf, sizeof(buf)), LP_OK);
    check_str("label BUSY text", buf, "Busy (Do Not Disturb)");
    check_status("short ONLINE", lp_presence_status_short_label(
        LP_PRESENCE_ONLINE, buf, sizeof(buf)), LP_OK);
    check_str("short ONLINE text", buf, "Online");
    check_status("short AWAY", lp_presence_status_short_label(
        LP_PRESENCE_AWAY, buf, sizeof(buf)), LP_OK);
    check_str("short AWAY text", buf, "Away");
    check_status("short BUSY", lp_presence_status_short_label(
        LP_PRESENCE_BUSY, buf, sizeof(buf)), LP_OK);
    check_str("short BUSY text", buf, "Busy");
    check_status("label unknown status",
        lp_presence_status_label((LpPresenceStatus)99, buf,
                                 sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("short unknown status",
        lp_presence_status_short_label((LpPresenceStatus)99, buf,
                                       sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("label tiny buffer",
        lp_presence_status_label(LP_PRESENCE_BUSY, buf, 4),
        LP_INVALID_ARGUMENT);
    check_status("label NULL out",
        lp_presence_status_label(LP_PRESENCE_ONLINE, nullptr, 16),
        LP_INVALID_ARGUMENT);

    std::printf("presence fromKey\n");
    check_int("fromKey online",
        lp_presence_status_from_key("online"), LP_PRESENCE_ONLINE);
    check_int("fromKey AWAY",
        lp_presence_status_from_key("AWAY"), LP_PRESENCE_AWAY);
    check_int("fromKey Busy",
        lp_presence_status_from_key("Busy"), LP_PRESENCE_BUSY);
    check_int("fromKey ' busy '",
        lp_presence_status_from_key(" busy "), LP_PRESENCE_BUSY);
    check_int("fromKey onlIne",
        lp_presence_status_from_key("onlIne"), LP_PRESENCE_ONLINE);
    check_int("fromKey empty",
        lp_presence_status_from_key(""), LP_PRESENCE_ONLINE);
    check_int("fromKey bogus",
        lp_presence_status_from_key("bogus"), LP_PRESENCE_ONLINE);
    check_int("fromKey NULL",
        lp_presence_status_from_key(nullptr), LP_PRESENCE_ONLINE);

    std::printf("presence config defaults\n");
    check_status("defaults ok",
        lp_presence_config_defaults(&cfg), LP_OK);
    check_int("defaults status", cfg.status, LP_PRESENCE_ONLINE);
    check_str("defaults away", cfg.away_message,
              "I am currently away from my device and will reply when I return.");
    check_str("defaults busy", cfg.busy_message,
              "I am in Busy mode right now and cannot respond to messages.");
    check_int("defaults decline", cfg.busy_auto_decline_tp, 1);
    check_status("defaults NULL",
        lp_presence_config_defaults(nullptr), LP_INVALID_ARGUMENT);

    std::printf("active auto-reply text\n");
    check_int("ONLINE -> none",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), 0);
    cfg.status = LP_PRESENCE_AWAY;
    std::snprintf(cfg.away_message, sizeof(cfg.away_message),
                  "  back soon  ");
    check_int("AWAY custom",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), 1);
    check_str("AWAY custom trimmed", buf, "back soon");
    std::snprintf(cfg.away_message, sizeof(cfg.away_message), "   ");
    check_int("AWAY blank -> default",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), 1);
    check_str("AWAY blank text", buf,
              "I am currently away from my device and will reply when I return.");
    cfg.status = LP_PRESENCE_BUSY;
    std::snprintf(cfg.busy_message, sizeof(cfg.busy_message),
                  "do not disturb");
    check_int("BUSY custom",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), 1);
    check_str("BUSY custom text", buf, "do not disturb");
    cfg.busy_message[0] = '\0';
    check_int("BUSY blank -> default",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), 1);
    check_str("BUSY blank text", buf,
              "I am in Busy mode right now and cannot respond to messages.");
    cfg.status = (LpPresenceStatus)99;
    check_int("unknown status -> -1",
        lp_presence_active_auto_reply_text(&cfg, buf, sizeof(buf)), -1);
    check_int("NULL config -> -1",
        lp_presence_active_auto_reply_text(nullptr, buf, sizeof(buf)),
        -1);
    check_status("defaults ok again",
        lp_presence_config_defaults(&cfg), LP_OK);
    cfg.status = LP_PRESENCE_AWAY;
    check_int("tiny out -> -1",
        lp_presence_active_auto_reply_text(&cfg, buf, 4), -1);
    /* cfg is AWAY here; restore BUSY for the echo tests. */
    cfg.status = LP_PRESENCE_BUSY;

    std::printf("auto-reply echo text\n");
    check_status("echo BUSY",
        lp_presence_auto_reply_echo_text(LP_PRESENCE_BUSY, "hello",
                                         buf, sizeof(buf)),
        LP_OK);
    check_str("echo BUSY text", buf, "[Auto-Reply \xC2\xB7 Busy] hello");
    check_status("echo ONLINE",
        lp_presence_auto_reply_echo_text(LP_PRESENCE_ONLINE, "hi",
                                         buf, sizeof(buf)),
        LP_OK);
    check_str("echo ONLINE text", buf, "[Auto-Reply \xC2\xB7 Online] hi");
    check_status("echo AWAY",
        lp_presence_auto_reply_echo_text(LP_PRESENCE_AWAY, "back soon",
                                         buf, sizeof(buf)),
        LP_OK);
    check_str("echo AWAY text", buf,
              "[Auto-Reply \xC2\xB7 Away] back soon");
    check_status("echo NULL text",
        lp_presence_auto_reply_echo_text(LP_PRESENCE_BUSY, nullptr,
                                         buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);

    std::printf("anim swap\n");
    LpPresenceAnimUpdate updates[2];
    check_int("ONLINE->AWAY count",
        lp_presence_anim_updates(LP_PRESENCE_ONLINE,
                                 LP_PRESENCE_AWAY, updates, 2),
        1);
    check_str("ONLINE->AWAY id", updates[0].anim_id,
              "fd037134-85d4-f241-72c6-4f42164fedee");
    check_int("ONLINE->AWAY start", updates[0].start, 1);
    check_int("AWAY->BUSY count",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_BUSY, updates, 2),
        2);
    check_str("AWAY->BUSY stop id", updates[0].anim_id,
              "fd037134-85d4-f241-72c6-4f42164fedee");
    check_int("AWAY->BUSY stop", updates[0].start, 0);
    check_str("AWAY->BUSY start id", updates[1].anim_id,
              "efcf670c-2d18-8128-973a-034ebc806b67");
    check_int("AWAY->BUSY start", updates[1].start, 1);
    check_int("BUSY->ONLINE count",
        lp_presence_anim_updates(LP_PRESENCE_BUSY,
                                 LP_PRESENCE_ONLINE, updates, 2),
        1);
    check_str("BUSY->ONLINE id", updates[0].anim_id,
              "efcf670c-2d18-8128-973a-034ebc806b67");
    check_int("BUSY->ONLINE stop", updates[0].start, 0);
    check_int("AWAY->AWAY count",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_AWAY, updates, 2),
        0);
    check_int("ONLINE->ONLINE count",
        lp_presence_anim_updates(LP_PRESENCE_ONLINE,
                                 LP_PRESENCE_ONLINE, updates, 2),
        0);
    check_int("BUSY->AWAY count",
        lp_presence_anim_updates(LP_PRESENCE_BUSY,
                                 LP_PRESENCE_AWAY, updates, 2),
        2);
    check_int("ONLINE->BUSY count",
        lp_presence_anim_updates(LP_PRESENCE_ONLINE,
                                 LP_PRESENCE_BUSY, updates, 2),
        1);
    check_int("capacity 1 truncates to stop",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_BUSY, updates, 1),
        1);
    check_int("capacity 1 keeps the stop",
        updates[0].start, 0);
    check_int("capacity 0",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_BUSY, updates, 0),
        0);
    check_int("NULL out cap 1 -> -1",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_BUSY, nullptr, 1),
        -1);
    check_int("capacity -1 -> -1",
        lp_presence_anim_updates(LP_PRESENCE_AWAY,
                                 LP_PRESENCE_BUSY, updates, -1),
        -1);

    std::printf("export filename\n");
    check_status("filename Resident",
        lp_presence_export_filename("Resident", buf, sizeof(buf)),
        LP_OK);
    check_str("filename Resident text", buf,
              "linkpoint_chat_Resident.txt");
    check_status("filename Juergen",
        lp_presence_export_filename("J\xC3\xBCrgen", buf, sizeof(buf)),
        LP_OK);
    check_str("filename Juergen text", buf,
              "linkpoint_chat_J_rgen.txt");
    check_status("filename blank",
        lp_presence_export_filename("", buf, sizeof(buf)), LP_OK);
    check_str("filename blank text", buf,
              "linkpoint_chat_linkpoint.txt");
    check_status("filename NULL label",
        lp_presence_export_filename(nullptr, buf, sizeof(buf)), LP_OK);
    check_str("filename NULL text", buf,
              "linkpoint_chat_linkpoint.txt");
    check_status("filename A B/C",
        lp_presence_export_filename("A B/C", buf, sizeof(buf)), LP_OK);
    check_str("filename A B/C text", buf, "linkpoint_chat_A_B_C.txt");
    check_status("filename safe chars kept",
        lp_presence_export_filename("a.b-c_d", buf, sizeof(buf)),
        LP_OK);
    check_str("filename safe text", buf, "linkpoint_chat_a.b-c_d.txt");

    std::printf("share subject\n");
    check_status("subject Resident",
        lp_presence_share_subject("Resident", buf, sizeof(buf)), LP_OK);
    check_str("subject Resident text", buf,
              "Linkpoint Chat Log \xE2\x80\x94 Resident");
    check_status("subject NULL",
        lp_presence_share_subject(nullptr, buf, sizeof(buf)), LP_OK);
    check_str("subject NULL text", buf, "Linkpoint Chat Log \xE2\x80\x94 ");

    std::printf("account key and label\n");
    check_status("key agni/Joe",
        lp_presence_account_key("agni", "Joe", buf, sizeof(buf)),
        LP_OK);
    check_str("key agni/Joe text", buf, "agni_Joe");
    check_status("key blank/blank",
        lp_presence_account_key("", "", buf, sizeof(buf)), LP_OK);
    check_str("key blank text", buf, "agni_resident");
    check_status("key NULL/NULL",
        lp_presence_account_key(nullptr, nullptr, buf, sizeof(buf)),
        LP_OK);
    check_str("key NULL text", buf, "agni_resident");
    check_status("key osgrid/blank",
        lp_presence_account_key("osgrid", "", buf, sizeof(buf)),
        LP_OK);
    check_str("key osgrid text", buf, "osgrid_resident");
    check_status("key ws grid",
        lp_presence_account_key("   ", "Joe", buf, sizeof(buf)),
        LP_OK);
    check_str("key ws grid text", buf, "agni_Joe");
    check_status("label self",
        lp_presence_account_label("Joe", "Bob", buf, sizeof(buf)),
        LP_OK);
    check_str("label self text", buf, "Joe");
    check_status("label remembered",
        lp_presence_account_label("", "Bob", buf, sizeof(buf)), LP_OK);
    check_str("label remembered text", buf, "Bob");
    check_status("label blank/blank",
        lp_presence_account_label("", "", buf, sizeof(buf)), LP_OK);
    check_str("label blank text", buf, "Resident");
    check_status("label NULL/NULL",
        lp_presence_account_label(nullptr, nullptr, buf,
                                  sizeof(buf)),
        LP_OK);
    check_str("label NULL text", buf, "Resident");
    check_status("label ws/ws",
        lp_presence_account_label("  ", "  ", buf, sizeof(buf)),
        LP_OK);
    check_str("label ws text", buf, "Resident");

    std::printf("sheet texts\n");
    check_status("clear confirm",
        lp_presence_clear_confirm_text("Resident", buf, sizeof(buf)),
        LP_OK);
    check_str("clear confirm text", buf,
              "Delete all stored local chat, IM, and group transcripts for Resident? This cannot be undone.");
    check_status("saved 0",
        lp_presence_saved_status_text(0, buf, sizeof(buf)), LP_OK);
    check_str("saved 0 text", buf, "Saved 0 log lines.");
    check_status("saved 5",
        lp_presence_saved_status_text(5, buf, sizeof(buf)), LP_OK);
    check_str("saved 5 text", buf, "Saved 5 log lines.");
    check_status("saved -1",
        lp_presence_saved_status_text(-1, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("empty no records",
        lp_presence_sheet_empty_text(0, buf, sizeof(buf)), LP_OK);
    check_str("empty no records text", buf,
              "No saved chat transcripts yet for this account.");
    check_status("empty filtered out",
        lp_presence_sheet_empty_text(1, buf, sizeof(buf)), LP_OK);
    check_str("empty filtered text", buf,
              "No log entries match your current filter.");
    check_status("empty NULL out",
        lp_presence_sheet_empty_text(0, nullptr, 16),
        LP_INVALID_ARGUMENT);

    std::printf("dialog constants\n");
    check_int("BUSY_AUTO_RESPONSE", LP_IM_DIALOG_BUSY_AUTO_RESPONSE,
              20);
    check_int("DENY_LURE", LP_IM_DIALOG_DENY_LURE, 24);
    check_int("LURE_USER", LP_IM_DIALOG_LURE_USER, 22);
    check_int("MESSAGE_FROM_AGENT", LP_IM_DIALOG_MESSAGE_FROM_AGENT,
              0);
    check_int("cooldown ms", LP_PRESENCE_AUTO_REPLY_COOLDOWN_MS,
              600000);
    check_int("max senders", LP_PRESENCE_MAX_TRACKED_SENDERS, 256);

    std::printf("auto-reply policy\n");
    LpPresenceAutoReplyPolicy* policy =
        lp_presence_auto_reply_policy_create();
    check("policy created", policy != nullptr);
    char sender[64], self_id[64], other[64];
    test_uuid(1, sender, sizeof(sender));
    test_uuid(2, self_id, sizeof(self_id));
    test_uuid(3, other, sizeof(other));
    /* ONLINE: no reply, nothing recorded. */
    check_status("policy defaults ok",
        lp_presence_config_defaults(&cfg), LP_OK);
    check_int("ONLINE evaluate -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, sender,
                                        self_id, 0, 1, 1000,
                                        buf, sizeof(buf)),
        0);
    cfg.status = LP_PRESENCE_AWAY;
    check_int("AWAY first reply -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, sender,
                                        self_id, 0, 1, 1000,
                                        buf, sizeof(buf)),
        1);
    check_str("AWAY first reply text", buf,
              "I am currently away from my device and will reply when I return.");
    check_int("same sender inside cooldown -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, sender,
                                        self_id, 0, 1, 1000 + 599999,
                                        buf, sizeof(buf)),
        0);
    check_int("same sender at cooldown edge -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, sender,
                                        self_id, 0, 1, 1000 + 600000,
                                        buf, sizeof(buf)),
        1);
    check_int("other sender -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, other,
                                        self_id, 0, 1, 2000,
                                        buf, sizeof(buf)),
        1);
    check_int("from group -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, other,
                                        self_id, 1, 1, 3000,
                                        buf, sizeof(buf)),
        0);
    check_int("not standard agent IM -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, other,
                                        self_id, 0, 0, 3000,
                                        buf, sizeof(buf)),
        0);
    check_int("self sender -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, self_id,
                                        self_id, 0, 1, 3000,
                                        buf, sizeof(buf)),
        0);
    check_int("zero sender -> 0",
        lp_presence_auto_reply_evaluate(
            policy, &cfg, "00000000-0000-0000-0000-000000000000",
            self_id, 0, 1, 3000, buf, sizeof(buf)),
        0);
    check_int("malformed sender -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, "xyz",
                                        self_id, 0, 1, 3000,
                                        buf, sizeof(buf)),
        0);
    /* Clock skew: a reply recorded at 5000, then nowMs 4000. */
    char skew[64];
    test_uuid(4, skew, sizeof(skew));
    check_int("skew first -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, skew,
                                        self_id, 0, 1, 5000,
                                        buf, sizeof(buf)),
        1);
    check_int("skew earlier nowMs -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, skew,
                                        self_id, 0, 1, 4000,
                                        buf, sizeof(buf)),
        1);
    /* Tiny buffer: -1 and nothing recorded for that sender. */
    char fresh[64];
    test_uuid(5, fresh, sizeof(fresh));
    check_int("tiny out -> -1",
        lp_presence_auto_reply_evaluate(policy, &cfg, fresh,
                                        self_id, 0, 1, 6000,
                                        buf, 8),
        -1);
    check_int("retry after tiny out -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, fresh,
                                        self_id, 0, 1, 6000,
                                        buf, sizeof(buf)),
        1);
    check_int("NULL policy -> -1",
        lp_presence_auto_reply_evaluate(nullptr, &cfg, sender,
                                        self_id, 0, 1, 7000,
                                        buf, sizeof(buf)),
        -1);
    check_int("NULL config -> -1",
        lp_presence_auto_reply_evaluate(policy, nullptr, sender,
                                        self_id, 0, 1, 7000,
                                        buf, sizeof(buf)),
        -1);
    check_int("NULL self id allowed",
        lp_presence_auto_reply_evaluate(policy, &cfg, other,
                                        nullptr, 0, 1,
                                        2000 + 600000,
                                        buf, sizeof(buf)),
        1);
    /* Clear: the first sender may reply again immediately. */
    lp_presence_auto_reply_policy_clear(policy);
    check_int("after clear -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, sender,
                                        self_id, 0, 1, 8000,
                                        buf, sizeof(buf)),
        1);
    /* 256-sender cap: fill, add one more, first sender evicted.
     * Fill UUIDs are offset by 1000 so none collides with the
     * small-index senders (or self_id) used above. */
    lp_presence_auto_reply_policy_clear(policy);
    for (int i = 1; i <= 256; i++) {
        char id[64];
        test_uuid(1000 + i, id, sizeof(id));
        int rc = lp_presence_auto_reply_evaluate(
            policy, &cfg, id, self_id, 0, 1, 10000 + i,
            buf2, sizeof(buf2));
        if (rc != 1) {
            check("cap fill reply", 0);
            break;
        }
    }
    char id257[64];
    test_uuid(1257, id257, sizeof(id257));
    check_int("257th sender -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, id257,
                                        self_id, 0, 1, 20000,
                                        buf, sizeof(buf)),
        1);
    char id2[64];
    test_uuid(1002, id2, sizeof(id2));
    check_int("second sender still tracked -> 0",
        lp_presence_auto_reply_evaluate(policy, &cfg, id2,
                                        self_id, 0, 1, 10102,
                                        buf, sizeof(buf)),
        0);
    char id1[64];
    test_uuid(1001, id1, sizeof(id1));
    check_int("evicted first sender replies again -> 1",
        lp_presence_auto_reply_evaluate(policy, &cfg, id1,
                                        self_id, 0, 1, 20001,
                                        buf, sizeof(buf)),
        1);
    lp_presence_auto_reply_policy_destroy(policy);
    lp_presence_auto_reply_policy_destroy(nullptr);
    lp_presence_auto_reply_policy_clear(nullptr);

    std::printf("chatlog reverse\n");
    LpChatLogRecord recs[3];
    std::memset(recs, 0, sizeof(recs));
    recs[0].timestamp_ms = 1;
    std::snprintf(recs[0].sender_name, sizeof(recs[0].sender_name),
                  "first");
    recs[1].timestamp_ms = 2;
    std::snprintf(recs[1].sender_name, sizeof(recs[1].sender_name),
                  "second");
    recs[2].timestamp_ms = 3;
    std::snprintf(recs[2].sender_name, sizeof(recs[2].sender_name),
                  "third");
    check_status("reverse 3",
        lp_chatlog_reverse(recs, 3), LP_OK);
    check_str("reverse first is third", recs[0].sender_name, "third");
    check_str("reverse middle stays", recs[1].sender_name, "second");
    check_str("reverse last is first", recs[2].sender_name, "first");
    check_status("reverse 1",
        lp_chatlog_reverse(recs, 1), LP_OK);
    check_str("reverse 1 keeps", recs[0].sender_name, "third");
    check_status("reverse 0",
        lp_chatlog_reverse(recs, 0), LP_OK);
    check_status("reverse NULL count 3",
        lp_chatlog_reverse(nullptr, 3), LP_INVALID_ARGUMENT);
    check_status("reverse negative",
        lp_chatlog_reverse(recs, -1), LP_INVALID_ARGUMENT);
    check_status("reverse NULL count 0",
        lp_chatlog_reverse(nullptr, 0), LP_OK);

    std::printf("counted session verbs (honest LP_NOT_LINKED)\n");
    LpPresenceConfig live;
    check_status("get_config NOT_LINKED",
        lp_presence_get_config(&live), LP_NOT_LINKED);
    check_int("get_config echoes ONLINE", live.status,
              LP_PRESENCE_ONLINE);
    check_int("get_config echoes decline", live.busy_auto_decline_tp,
              1);
    check_status("get_config NULL",
        lp_presence_get_config(nullptr), LP_INVALID_ARGUMENT);
    check_status("set_status AWAY NOT_LINKED",
        lp_presence_set_status(LP_PRESENCE_AWAY), LP_NOT_LINKED);
    check_status("set_status unknown",
        lp_presence_set_status((LpPresenceStatus)99),
        LP_INVALID_ARGUMENT);
    check_status("update_settings NOT_LINKED",
        lp_presence_update_settings("away", "busy", 1),
        LP_NOT_LINKED);
    check_status("update_settings NULL away",
        lp_presence_update_settings(nullptr, "busy", 1),
        LP_INVALID_ARGUMENT);
    int logs_enabled = 0;
    check_status("get_logs_enabled NOT_LINKED",
        lp_presence_get_logs_enabled(&logs_enabled), LP_NOT_LINKED);
    check_int("get_logs_enabled echoes 1", logs_enabled, 1);
    check_status("get_logs_enabled NULL",
        lp_presence_get_logs_enabled(nullptr), LP_INVALID_ARGUMENT);
    check_status("set_logs_enabled NOT_LINKED",
        lp_presence_set_logs_enabled(0), LP_NOT_LINKED);
    LpSavedAccountProfile profile;
    std::memset(&profile, 0, sizeof(profile));
    check_status("switch_account NOT_LINKED",
        lp_presence_switch_account(&profile), LP_NOT_LINKED);
    check_status("switch_account NULL",
        lp_presence_switch_account(nullptr), LP_INVALID_ARGUMENT);
    check_status("remove_account NOT_LINKED",
        lp_presence_remove_account(&profile), LP_NOT_LINKED);
    check_status("remove_account NULL",
        lp_presence_remove_account(nullptr), LP_INVALID_ARGUMENT);

    std::printf("presence_logs: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
