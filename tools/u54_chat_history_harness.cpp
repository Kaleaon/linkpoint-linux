/*
 * u54_chat_history_harness — non-Qt check of the linkpoint-base C ABI
 * cross-device chat-history surface (U-54, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_chat_history_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. Against the stub every session call must
 * report base_not_linked (LP_NOT_LINKED) — that is the expected
 * result and proves the header, the request shapes and the link
 * all work. The six pure helpers are computed for real by the
 * stub, and the harness pins them against the core's own test
 * vectors (ChatHistoryTest, base e014f7cc): the agent/friend
 * UUID pair Uuid(11, 22) / Uuid(55, 66), the UUIDv1 message ids
 * (newest 2026-11-30T11:00:00Z), the tricky CSV row (a comma in
 * the name, a comma + quotes + newline in the message), the
 * receipt/local/sent clock windows only as named constants (the
 * windows themselves live in the core's sameOccurrence, which
 * the shell never re-implements). The text getters echo the
 * defined empty form — the archive header line only — and the
 * latest-key getter echoes the empty string (the zero key
 * formats as ""); the harness checks those fills match while
 * insisting the return code is failure, so a caller that
 * ignored rc would still show an empty history — but no caller
 * may treat them as live values.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/): the grid offers neither history cap,
 * so the store stays empty, the stitched view stays empty, an
 * explicit lp_chat_history_request is a no-op, and no
 * PersistentChat URL is requested — the caps-absent leg, exactly
 * as the core's live leg proved it.
 *
 * Deliberately NOT probed here: no TimeUuidKey parse/format
 * (core-internal key math — the shell passes msg_id strings);
 * no sameOccurrence / filterDuplicates / merge / interleave
 * (core-internal — the shell reads the already-stitched view);
 * no fetchList / fetchPage (transport-only inside the core);
 * no CSV-record parser (the shell hands whole archive text to
 * lp_chat_history_apply_csv); no plaintext-log reconciliation
 * (the core has none, by design); no group/adhoc history.
 * Two over-long checks are unreachable by construction and are
 * NOT attempted: LpChatHistoryRow.from_name holds at most 256
 * bytes and .message at most 1024, so a longer value cannot be
 * stored in the struct — the stub still guards the lengths, but
 * the harness pins the boundary instead (256 / 1024 serialize).
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Core test vectors (ChatHistoryTest, base e014f7cc). */
static const char* kAgent = "00000000-000b-0000-0000-000000000016";
static const char* kFriend = "00000000-0037-0000-0000-000000000042";
static const char* kConversation =
    "00000000-000b-0000-0000-000000000016_"
    "00000000-0037-0000-0000-000000000042";
static const char* kNewestId = "b3062000-ebbf-11f1-8000-000000000001";
static const char* kCreatedAt = "2026-11-30T11:00:00Z";

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* The constants are the core's own, verbatim. */
    check("page limit is 100", LP_CHAT_HISTORY_PAGE_LIMIT == 100);
    check("list limit is 10000", LP_CHAT_HISTORY_LIST_LIMIT == 10000);
    check("pass bound is 50000 rows",
          LP_CHAT_HISTORY_MAX_PASS_ROWS == 50000);
    check("pass bound is 64 MB",
          LP_CHAT_HISTORY_MAX_PASS_BYTES == 64L * 1024L * 1024L);
    check("request spacing is 2100 ms",
          LP_CHAT_HISTORY_REQUEST_SPACING_MS == 2100L);
    check("HTTP timeout is 30000 ms",
          LP_CHAT_HISTORY_HTTP_TIMEOUT_MS == 30000L);
    check("retry delay is 5000 ms",
          LP_CHAT_HISTORY_RETRY_DELAY_MS == 5000L);
    check("429 gate is 120000 ms",
          LP_CHAT_HISTORY_RATE_LIMIT_DELAY_MS == 120000L);
    check("list interval is 3600000 ms",
          LP_CHAT_HISTORY_LIST_INTERVAL_MS == 3600000L);
    check("activity refresh delay is 15000 ms",
          LP_CHAT_HISTORY_ACTIVITY_REFRESH_DELAY_MS == 15000L);
    check("local clock skew is 59 s",
          LP_CHAT_HISTORY_MAX_LOCAL_CLOCK_SKEW_SEC == 59L);
    check("delivery delay is 60 s",
          LP_CHAT_HISTORY_MAX_DELIVERY_DELAY_SEC == 60L);
    check("service lead is 5 s",
          LP_CHAT_HISTORY_MAX_SERVICE_LEAD_SEC == 5L);
    check("live occurrences are bounded at 500",
          LP_CHAT_HISTORY_MAX_LIVE_OCCURRENCES == 500);

    /* The conversation id is order-independent and is the
     * min-UUID + "_" + max-UUID rule. */
    char conv[80] = {};
    LpStatus rc = lp_chat_history_conversation_id(kAgent, kFriend,
                                                  conv, sizeof(conv));
    std::printf("lp_chat_history_conversation_id(agent, friend) = "
                "%s (expect %s)\n", conv, kConversation);
    check("conversation id rc is LP_OK", rc == LP_OK);
    check("conversation id is min_max", std::strcmp(conv, kConversation) == 0);
    rc = lp_chat_history_conversation_id(kFriend, kAgent,
                                         conv, sizeof(conv));
    check("conversation id is order-independent",
          rc == LP_OK && std::strcmp(conv, kConversation) == 0);
    rc = lp_chat_history_conversation_id(kAgent, kAgent,
                                         conv, sizeof(conv));
    check("conversation id with self is id_id",
          rc == LP_OK &&
          std::strcmp(conv,
                      "00000000-000b-0000-0000-000000000016_"
                      "00000000-000b-0000-0000-000000000016") == 0);
    check("conversation id rejects a short id",
          lp_chat_history_conversation_id("00000000-000b", kFriend,
                                          conv, sizeof(conv)) ==
              LP_INVALID_ARGUMENT);
    check("conversation id rejects uppercase",
          lp_chat_history_conversation_id(
              "00000000-000B-0000-0000-000000000016", kFriend,
              conv, sizeof(conv)) == LP_INVALID_ARGUMENT);
    check("conversation id rejects a 73-byte buffer",
          lp_chat_history_conversation_id(kAgent, kFriend,
                                          conv, 73) ==
              LP_INVALID_ARGUMENT);

    /* The persisted-dialog set is exactly the seven. */
    check("dialog 0 persists",
          lp_chat_history_is_persisted_dialog(0) == 1);
    check("dialog 3 persists",
          lp_chat_history_is_persisted_dialog(3) == 1);
    check("dialog 4 persists",
          lp_chat_history_is_persisted_dialog(4) == 1);
    check("dialog 20 persists",
          lp_chat_history_is_persisted_dialog(20) == 1);
    check("dialog 22 persists",
          lp_chat_history_is_persisted_dialog(22) == 1);
    check("dialog 26 persists",
          lp_chat_history_is_persisted_dialog(26) == 1);
    check("dialog 38 persists",
          lp_chat_history_is_persisted_dialog(38) == 1);
    check("dialog 21 does NOT persist",
          lp_chat_history_is_persisted_dialog(21) == 0);
    check("dialog 1 does NOT persist",
          lp_chat_history_is_persisted_dialog(1) == 0);
    check("dialog 2 does NOT persist",
          lp_chat_history_is_persisted_dialog(2) == 0);
    check("dialog -1 does NOT persist",
          lp_chat_history_is_persisted_dialog(-1) == 0);

    /* CSV quoting: quote only on , " CR LF, doubling quotes. */
    char quoted[64] = {};
    rc = lp_chat_history_csv_quote("hello", quoted, sizeof(quoted));
    check("plain value is unquoted",
          rc == LP_OK && std::strcmp(quoted, "hello") == 0);
    rc = lp_chat_history_csv_quote("a,b", quoted, sizeof(quoted));
    check("comma forces quotes",
          rc == LP_OK && std::strcmp(quoted, "\"a,b\"") == 0);
    rc = lp_chat_history_csv_quote("say \"hi\"", quoted, sizeof(quoted));
    check("quotes are doubled",
          rc == LP_OK &&
          std::strcmp(quoted, "\"say \"\"hi\"\"\"") == 0);
    rc = lp_chat_history_csv_quote("line1\nline2", quoted,
                                   sizeof(quoted));
    check("newline forces quotes",
          rc == LP_OK &&
          std::strcmp(quoted, "\"line1\nline2\"") == 0);
    rc = lp_chat_history_csv_quote("a\rb", quoted, sizeof(quoted));
    check("CR forces quotes",
          rc == LP_OK && std::strcmp(quoted, "\"a\rb\"") == 0);
    rc = lp_chat_history_csv_quote("", quoted, sizeof(quoted));
    check("empty value stays empty",
          rc == LP_OK && std::strcmp(quoted, "") == 0);
    check("quote rejects a too-small buffer",
          lp_chat_history_csv_quote("a,b", quoted, 5) ==
              LP_INVALID_ARGUMENT);

    /* The archive name is chat_service_<uuid>.csv. */
    char name[64] = {};
    rc = lp_chat_history_archive_name(kFriend, name, sizeof(name));
    std::printf("lp_chat_history_archive_name = %s\n", name);
    check("archive name rc is LP_OK", rc == LP_OK);
    check("archive name is chat_service_<uuid>.csv",
          std::strcmp(name,
                      "chat_service_00000000-0037-0000-0000-"
                      "000000000042.csv") == 0);
    check("archive name rejects a bad id",
          lp_chat_history_archive_name("not-a-uuid", name,
                                       sizeof(name)) ==
              LP_INVALID_ARGUMENT);
    check("archive name rejects a 53-byte buffer",
          lp_chat_history_archive_name(kFriend, name, 53) ==
              LP_INVALID_ARGUMENT);

    /* The header line is the archive header, verbatim. */
    char header[128] = {};
    rc = lp_chat_history_csv_header(header, sizeof(header));
    check("header rc is LP_OK", rc == LP_OK);
    check("header is the archive header",
          std::strcmp(header, LP_CHAT_HISTORY_CSV_HEADER) == 0);
    check("header rejects a too-small buffer",
          lp_chat_history_csv_header(header, 10) ==
              LP_INVALID_ARGUMENT);

    /* Row serialisation: the core's tricky row, byte-for-byte,
     * then a plain row, then the validation refusals. */
    LpChatHistoryRow tricky{};
    std::strcpy(tricky.conversation_id, kConversation);
    std::strcpy(tricky.msg_id, kNewestId);
    std::strcpy(tricky.from_id, kFriend);
    std::strcpy(tricky.from_name, "Bud,dy");
    std::strcpy(tricky.message, "hello, \"world\"\nsecond line");
    tricky.dialog = 0;
    std::strcpy(tricky.created_at, kCreatedAt);
    char line[2048] = {};
    rc = lp_chat_history_row_to_csv(&tricky, line, sizeof(line));
    std::printf("lp_chat_history_row_to_csv(tricky) = [%s]\n", line);
    check("tricky row rc is LP_OK", rc == LP_OK);
    check("tricky row is byte-for-byte the core's",
          std::strcmp(line,
                      "00000000-000b-0000-0000-000000000016_"
                      "00000000-0037-0000-0000-000000000042,"
                      "b3062000-ebbf-11f1-8000-000000000001,"
                      "00000000-0037-0000-0000-000000000042,"
                      "\"Bud,dy\",\"hello, \"\"world\"\"\nsecond line\","
                      "0,2026-11-30T11:00:00Z") == 0);
    LpChatHistoryRow plain{};
    std::strcpy(plain.conversation_id, kConversation);
    std::strcpy(plain.msg_id, kNewestId);
    std::strcpy(plain.from_id, kFriend);
    std::strcpy(plain.from_name, "Buddy Friend");
    std::strcpy(plain.message, "hello");
    plain.dialog = 20;
    std::strcpy(plain.created_at, kCreatedAt);
    rc = lp_chat_history_row_to_csv(&plain, line, sizeof(line));
    check("plain row rc is LP_OK", rc == LP_OK);
    check("plain row is unquoted throughout",
          std::strcmp(line,
                      "00000000-000b-0000-0000-000000000016_"
                      "00000000-0037-0000-0000-000000000042,"
                      "b3062000-ebbf-11f1-8000-000000000001,"
                      "00000000-0037-0000-0000-000000000042,"
                      "Buddy Friend,hello,20,2026-11-30T11:00:00Z") == 0);
    LpChatHistoryRow bad = plain;
    bad.dialog = 21;
    check("row rejects dialog 21",
          lp_chat_history_row_to_csv(&bad, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    bad = plain;
    std::strcpy(bad.msg_id, "not-a-uuid");
    check("row rejects a bad msg_id",
          lp_chat_history_row_to_csv(&bad, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    bad = plain;
    std::strcpy(bad.conversation_id, "no-underscore-here");
    check("row rejects a bad conversation id",
          lp_chat_history_row_to_csv(&bad, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    bad = plain;
    std::strcpy(bad.created_at, "2026-02-29T00:00:00Z");
    check("row rejects a non-leap February 29",
          lp_chat_history_row_to_csv(&bad, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    bad = plain;
    std::strcpy(bad.created_at, "2026-11-30T11:00:00.500Z");
    check("row rejects a fractional created_at",
          lp_chat_history_row_to_csv(&bad, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    LpChatHistoryRow boundary = plain;
    std::memset(boundary.from_name, 'x', 256);
    boundary.from_name[256] = '\0';
    check("256-byte name serializes",
          lp_chat_history_row_to_csv(&boundary, line,
                                     sizeof(line)) == LP_OK);
    boundary = plain;
    std::memset(boundary.message, 'y', 1024);
    boundary.message[1024] = '\0';
    check("1024-byte message serializes",
          lp_chat_history_row_to_csv(&boundary, line,
                                     sizeof(line)) == LP_OK);
    check("row rejects a NULL row",
          lp_chat_history_row_to_csv(nullptr, line, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    check("row rejects a NULL out",
          lp_chat_history_row_to_csv(&plain, nullptr, sizeof(line)) ==
              LP_INVALID_ARGUMENT);
    check("row rejects a too-small buffer",
          lp_chat_history_row_to_csv(&plain, line, 10) ==
              LP_INVALID_ARGUMENT);

    /* Every session call fails honestly vs the stub. */
    rc = lp_chat_history_request(kFriend);
    std::printf("lp_chat_history_request: rc=%d (expect 1 vs stub)\n",
                (int)rc);
    check("request rc is failure vs stub", rc != LP_OK);
    check("request rejects a bad id",
          lp_chat_history_request("not-a-uuid") ==
              LP_INVALID_ARGUMENT);
    check("request rejects NULL",
          lp_chat_history_request(nullptr) == LP_INVALID_ARGUMENT);

    char text[4096] = {};
    rc = lp_chat_history_entries(kFriend, 200, text, sizeof(text));
    std::printf("lp_chat_history_entries: rc=%d text=[%s] "
                "(expect rc 1, header-only)\n", (int)rc, text);
    check("entries rc is failure vs stub", rc != LP_OK);
    check("entries echo is the header-only form",
          std::strcmp(text, LP_CHAT_HISTORY_CSV_HEADER) == 0);
    check("entries rejects a bad id",
          lp_chat_history_entries("not-a-uuid", 200, text,
                                  sizeof(text)) == LP_INVALID_ARGUMENT);
    check("entries rejects a negative limit",
          lp_chat_history_entries(kFriend, -1, text, sizeof(text)) ==
              LP_INVALID_ARGUMENT);
    check("entries rejects a NULL out",
          lp_chat_history_entries(kFriend, 200, nullptr,
                                  sizeof(text)) == LP_INVALID_ARGUMENT);

    rc = lp_chat_history_rows(kFriend, text, sizeof(text));
    std::printf("lp_chat_history_rows: rc=%d text=[%s] "
                "(expect rc 1, header-only)\n", (int)rc, text);
    check("rows rc is failure vs stub", rc != LP_OK);
    check("rows echo is the header-only form",
          std::strcmp(text, LP_CHAT_HISTORY_CSV_HEADER) == 0);
    check("rows rejects a bad id",
          lp_chat_history_rows("not-a-uuid", text, sizeof(text)) ==
              LP_INVALID_ARGUMENT);

    check("needs_sync is -1 vs stub (not linked)",
          lp_chat_history_needs_sync(kFriend) == -1);
    check("needs_sync is -1 for a bad id",
          lp_chat_history_needs_sync("not-a-uuid") == -1);
    check("needs_sync is -1 for NULL",
          lp_chat_history_needs_sync(nullptr) == -1);

    char key[64] = {};
    rc = lp_chat_history_latest_key(kFriend, key, sizeof(key));
    std::printf("lp_chat_history_latest_key: rc=%d key=[%s] "
                "(expect rc 1, empty)\n", (int)rc, key);
    check("latest key rc is failure vs stub", rc != LP_OK);
    check("latest key echo is the empty string",
          std::strcmp(key, "") == 0);
    check("latest key rejects a bad id",
          lp_chat_history_latest_key("not-a-uuid", key,
                                     sizeof(key)) ==
              LP_INVALID_ARGUMENT);

    check("set_consent(1) fails honestly vs stub",
          lp_chat_history_set_consent(1) == LP_NOT_LINKED);
    check("set_consent(0) fails honestly vs stub",
          lp_chat_history_set_consent(0) == LP_NOT_LINKED);
    check("set_consent(2) is invalid",
          lp_chat_history_set_consent(2) == LP_INVALID_ARGUMENT);
    check("consent getter is -1 vs stub (not linked)",
          lp_chat_history_consent() == -1);

    check("set_suppressed(1) fails honestly vs stub",
          lp_chat_history_set_suppressed(1) == LP_NOT_LINKED);
    check("set_suppressed(0) fails honestly vs stub",
          lp_chat_history_set_suppressed(0) == LP_NOT_LINKED);
    check("set_suppressed(2) is invalid",
          lp_chat_history_set_suppressed(2) == LP_INVALID_ARGUMENT);

    check("set_cutoff(0) fails honestly vs stub",
          lp_chat_history_set_cutoff(0) == LP_NOT_LINKED);
    check("set_cutoff(ticks) fails honestly vs stub",
          lp_chat_history_set_cutoff(138000000000000000ULL) ==
              LP_NOT_LINKED);

    check("apply_csv fails honestly vs stub",
          lp_chat_history_apply_csv(kFriend,
                                    "conversation_id,msg_id,from_id,"
                                    "from_name,message,dialog,"
                                    "created_at\n") == LP_NOT_LINKED);
    check("apply_csv rejects a bad id",
          lp_chat_history_apply_csv("not-a-uuid", "x") ==
              LP_INVALID_ARGUMENT);
    check("apply_csv rejects NULL text",
          lp_chat_history_apply_csv(kFriend, nullptr) ==
              LP_INVALID_ARGUMENT);

    rc = lp_chat_history_archive_text(kFriend, text, sizeof(text));
    std::printf("lp_chat_history_archive_text: rc=%d text=[%s] "
                "(expect rc 1, header-only)\n", (int)rc, text);
    check("archive text rc is failure vs stub", rc != LP_OK);
    check("archive text echo is the header-only form",
          std::strcmp(text, LP_CHAT_HISTORY_CSV_HEADER) == 0);
    check("archive text rejects a bad id",
          lp_chat_history_archive_text("not-a-uuid", text,
                                       sizeof(text)) ==
              LP_INVALID_ARGUMENT);

    std::printf("U-54 surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    if (failures != 0) {
        std::printf("u54_chat_history_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("u54_chat_history_harness: all stub checks passed\n");
    return 0;
}
