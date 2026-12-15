/*
 * chatlog_harness — non-Qt check of the mirror-cycle-340 ChatLogStore
 * contract (Dec 8, 2026: Kaleaon/Linkpoint-Android remote commit
 * a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1a; remote Android main d7557524,
 * v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins ChatLogStore.kt blob
 * 5e2ffc127fba47783de2d6144c3b14450d3e5b0a (6,392 B / 168 lines) —
 * fetched fresh via the GitHub API and SHA-verified this cycle. The
 * pure companions (sanitizeKey, encode/decodeRecord, channels,
 * filter, formatPlainTextExport) are computed FOR REAL by the stub;
 * the session/file verbs (append / load_all / clear) fail honestly
 * as LP_NOT_LINKED.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - sanitizeKey: trim (chars <= U+0020), lowercase, [^a-z0-9._-]
 *    -> "_", blank -> "default". Non-ASCII bytes become "_" either
 *    way (D-C340-1: the C fold is ASCII-only, the result identical).
 *  - esc order: backslash first, then TAB, then LF, CR stripped;
 *    unesc drops the backslash for any other \X and keeps a
 *    trailing lone backslash as-is.
 *  - decode drops blank lines, <6 fields, and bad timestamps
 *    (non-numeric, empty, overflowing); >6 fields decode with the
 *    message = field 6 and the extras ignored; outgoing is
 *    (field 5 == "1") and nothing else.
 *  - channels(): ("all","All") first, distinct non-blank keys in
 *    first-seen order, label falls back to the key; a record whose
 *    channelKey IS "all" renames the first entry's label (the
 *    faithful LinkedHashMap quirk).
 *  - filter(): query trimmed + case-folded, substring match over
 *    message / sender / channelLabel; channelKey "all" passes all,
 *    any other key must match exactly.
 *  - formatPlainTextExport(): "# Linkpoint Chat Log — <account>
 *    (<channel>)\n# Entries: N\n\n" + "[yyyy-MM-dd HH:mm:ss]
 *    [<channelLabel>] <You|sender>: <msg>\n" per record, local
 *    timezone, blank sender -> "Unknown", message written RAW
 *    (a stored newline/CR stays in the export text).
 *  - Retention constants: 4 MiB file cap, keep the last 8,000
 *    lines (the trim itself is a base-side file verb, NOT run
 *    here — the constants are pinned, the trim is specified).
 *  - U-54 is a DIFFERENT surface (server-side history via caps);
 *    no lp_chat_history_* name is touched here.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <ctime>

#include "linkpoint_base.h"
#include "linkpoint_linux/ChatLogExportTransfer.h"
#include <string>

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

static void check_rec(const char* name, const LpChatLogRecord* got,
                      int64_t ts, const char* key, const char* label,
                      const char* sender, int outgoing,
                      const char* message) {
    checks++;
    int ok = got != nullptr && got->timestamp_ms == ts &&
             std::strcmp(got->channel_key, key) == 0 &&
             std::strcmp(got->channel_label, label) == 0 &&
             std::strcmp(got->sender_name, sender) == 0 &&
             got->outgoing == outgoing &&
             std::strcmp(got->message, message) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        if (got == nullptr) {
            std::printf("      got: (null record)\n");
        } else {
            std::printf("      got: ts=%lld key=[%s] label=[%s] sender=[%s] out=%d msg=[%s]\n",
                        (long long)got->timestamp_ms, got->channel_key,
                        got->channel_label, got->sender_name,
                        (int)got->outgoing, got->message);
        }
        std::printf("      want: ts=%lld key=[%s] label=[%s] sender=[%s] out=%d msg=[%s]\n",
                    (long long)ts, key, label, sender, outgoing, message);
        failures++;
    }
}

static void make_rec(LpChatLogRecord* r, int64_t ts, const char* key,
                     const char* label, const char* sender, int outgoing,
                     const char* message) {
    std::memset(r, 0, sizeof(*r));
    r->timestamp_ms = ts;
    std::strncpy(r->channel_key, key, sizeof(r->channel_key) - 1);
    std::strncpy(r->channel_label, label, sizeof(r->channel_label) - 1);
    std::strncpy(r->sender_name, sender, sizeof(r->sender_name) - 1);
    r->outgoing = outgoing;
    std::strncpy(r->message, message, sizeof(r->message) - 1);
}

/* Same rule as the stub: local timezone, "yyyy-MM-dd HH:mm:ss". */
static void expected_ts(int64_t timestamp_ms, char* buf, size_t len) {
    int64_t secs = timestamp_ms >= 0
        ? timestamp_ms / 1000
        : -((-timestamp_ms + 999) / 1000);
    std::time_t t = (std::time_t)secs;
    std::tm* tmp = std::localtime(&t);
    std::strftime(buf, len, "%Y-%m-%d %H:%M:%S", tmp);
}

int main() {
    char buf[8192];
    char small[8];

    /* ---- Constants (verbatim from the companion object). ---- */
    check("channel_all_is_all",
          std::strcmp(LP_CHATLOG_CHANNEL_ALL, "all") == 0);
    check("channel_local_is_local",
          std::strcmp(LP_CHATLOG_CHANNEL_LOCAL, "local") == 0);
    check("max_log_bytes_is_4mib",
          LP_CHATLOG_MAX_LOG_BYTES == 4L * 1024L * 1024L);
    check("max_retained_lines_is_8000",
          LP_CHATLOG_MAX_RETAINED_LINES == 8000);

    /* ---- sanitizeKey ---- */
    check_status("sanitize space to underscore",
                 lp_chatlog_sanitize_key("Test User", buf, sizeof(buf)),
                 LP_OK);
    check_str("sanitize Test User", buf, "test_user");
    check_status("sanitize trims and lowercases",
                 lp_chatlog_sanitize_key("  Alice@Example.COM  ", buf,
                                         sizeof(buf)),
                 LP_OK);
    check_str("sanitize Alice@Example.COM", buf, "alice_example.com");
    lp_chatlog_sanitize_key("", buf, sizeof(buf));
    check_str("sanitize empty -> default", buf, "default");
    lp_chatlog_sanitize_key("   \t\n ", buf, sizeof(buf));
    check_str("sanitize blank -> default", buf, "default");
    lp_chatlog_sanitize_key("a/b\\c:d", buf, sizeof(buf));
    check_str("sanitize separators", buf, "a_b_c_d");
    lp_chatlog_sanitize_key("UPPER_name-1.2", buf, sizeof(buf));
    check_str("sanitize keeps . _ -", buf, "upper_name-1.2");
    lp_chatlog_sanitize_key("Jürgen", buf, sizeof(buf));
    check_str("sanitize non-ascii -> underscore", buf, "j_rgen");
    lp_chatlog_sanitize_key("a€b", buf, sizeof(buf));
    check_str("sanitize 3-byte char is one underscore", buf, "a_b");
    lp_chatlog_sanitize_key("a\xF0\x9F\x98\x80" "b", buf, sizeof(buf));
    check_str("sanitize 4-byte char is one underscore", buf, "a_b");
    lp_chatlog_sanitize_key("a\tb\nc", buf, sizeof(buf));
    check_str("sanitize tab/newline", buf, "a_b_c");
    lp_chatlog_sanitize_key("x.y_z-w", buf, sizeof(buf));
    check_str("sanitize already safe", buf, "x.y_z-w");
    lp_chatlog_sanitize_key("!!!", buf, sizeof(buf));
    check_str("sanitize !!! -> ___", buf, "___");
    check_status("sanitize null raw",
                 lp_chatlog_sanitize_key(nullptr, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("sanitize null out",
                 lp_chatlog_sanitize_key("abc", nullptr, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("sanitize zero len",
                 lp_chatlog_sanitize_key("abc", buf, 0),
                 LP_INVALID_ARGUMENT);
    check_status("sanitize too small buffer",
                 lp_chatlog_sanitize_key("abcdefghij", small, sizeof(small)),
                 LP_INVALID_ARGUMENT);
    check_status("sanitize exact fit ok",
                 lp_chatlog_sanitize_key("abcdefghij", buf, 11), LP_OK);

    /* ---- Fixtures ---- */
    LpChatLogRecord r1, r2, r3, r4;
    make_rec(&r1, 1712345678901LL, "local", "Local Chat",
             "Alice Example", 0, "Hello, world!");
    make_rec(&r2, 1712345679000LL, "group-abc", "Builders Group",
             "Bob", 0, "Check the new build\twith tab");
    make_rec(&r3, 1712345680000LL, "local", "Local Chat",
             "", 1, "  trimmed? no — message with \\ backslash\nand newline\r\n");
    make_rec(&r4, 0LL, "local", "Local Chat", "Carol", 0, "");

    /* ---- encodeRecord ---- */
    check_status("encode r1", lp_chatlog_encode_record(&r1, buf, sizeof(buf)),
                 LP_OK);
    check_str("encode r1 exact", buf,
              "1712345678901\tlocal\tLocal Chat\tAlice Example\t0\tHello, world!");
    check_status("encode r2", lp_chatlog_encode_record(&r2, buf, sizeof(buf)),
                 LP_OK);
    check_str("encode r2 escapes tab", buf,
              "1712345679000\tgroup-abc\tBuilders Group\tBob\t0\tCheck the new build\\twith tab");
    check_status("encode r3", lp_chatlog_encode_record(&r3, buf, sizeof(buf)),
                 LP_OK);
    check_str("encode r3 escapes and strips CR, keeps spaces", buf,
              "1712345680000\tlocal\tLocal Chat\t\t1\t  trimmed? no — message with \\\\ backslash\\nand newline\\n");
    check_status("encode r4 empty message",
                 lp_chatlog_encode_record(&r4, buf, sizeof(buf)), LP_OK);
    check_str("encode r4 ends with tab", buf,
              "0\tlocal\tLocal Chat\tCarol\t0\t");
    check_status("encode null record",
                 lp_chatlog_encode_record(nullptr, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("encode null out",
                 lp_chatlog_encode_record(&r1, nullptr, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("encode too small buffer",
                 lp_chatlog_encode_record(&r1, small, sizeof(small)),
                 LP_INVALID_ARGUMENT);

    /* ---- decodeRecord: round-trips ---- */
    LpChatLogRecord d;
    char line[8192];
    lp_chatlog_encode_record(&r1, line, sizeof(line));
    check("decode r1 round-trip", lp_chatlog_decode_record(line, &d) == 1);
    check_rec("decode r1 fields", &d, 1712345678901LL, "local",
              "Local Chat", "Alice Example", 0, "Hello, world!");
    lp_chatlog_encode_record(&r2, line, sizeof(line));
    check("decode r2 round-trip", lp_chatlog_decode_record(line, &d) == 1);
    check_rec("decode r2 tab restored", &d, 1712345679000LL, "group-abc",
              "Builders Group", "Bob", 0, "Check the new build\twith tab");
    lp_chatlog_encode_record(&r3, line, sizeof(line));
    check("decode r3 round-trip", lp_chatlog_decode_record(line, &d) == 1);
    check_rec("decode r3 CR stripped, spaces kept", &d, 1712345680000LL,
              "local", "Local Chat", "", 1,
              "  trimmed? no — message with \\ backslash\nand newline\n");
    lp_chatlog_encode_record(&r4, line, sizeof(line));
    check("decode r4 round-trip", lp_chatlog_decode_record(line, &d) == 1);
    check_rec("decode r4 empty message", &d, 0LL, "local", "Local Chat",
              "Carol", 0, "");

    /* ---- decodeRecord: drops ---- */
    check("decode blank line dropped",
          lp_chatlog_decode_record("", &d) == 0);
    check("decode whitespace line dropped",
          lp_chatlog_decode_record("  \t ", &d) == 0);
    check("decode 5 fields dropped",
          lp_chatlog_decode_record("1\t2\t3\t4\t5", &d) == 0);
    check("decode bad timestamp dropped",
          lp_chatlog_decode_record("abc\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 0);
    check("decode empty timestamp dropped",
          lp_chatlog_decode_record("\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 0);
    check("decode overflow timestamp dropped",
          lp_chatlog_decode_record("9999999999999999999999\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 0);
    check("decode spaced timestamp dropped",
          lp_chatlog_decode_record(" 100\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 0);
    check("decode null line", lp_chatlog_decode_record(nullptr, &d) == -1);
    check("decode null out",
          lp_chatlog_decode_record("1\t2\t3\t4\t5\t6", nullptr) == -1);

    /* ---- decodeRecord: tolerance ---- */
    check("decode extra fields ok",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t0\tHi\textra\tmore", &d) == 1);
    check_rec("decode extra fields message is field 6", &d, 100LL,
              "local", "Local Chat", "Alice", 0, "Hi");
    check("decode outgoing 2 is false",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t2\tHi", &d) == 1 &&
          d.outgoing == 0);
    check("decode outgoing yes is false",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\tyes\tHi", &d) == 1 &&
          d.outgoing == 0);
    check("decode outgoing empty is false",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t\tHi", &d) == 1 &&
          d.outgoing == 0);
    check("decode negative timestamp",
          lp_chatlog_decode_record("-1000\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 1 &&
          d.timestamp_ms == -1000LL);
    check("decode plus timestamp",
          lp_chatlog_decode_record("+1000\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 1 &&
          d.timestamp_ms == 1000LL);
    check("decode leading-zero timestamp",
          lp_chatlog_decode_record("01000\tlocal\tLocal Chat\tAlice\t0\tHi", &d) == 1 &&
          d.timestamp_ms == 1000LL);
    check("decode unknown escape drops backslash",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t0\ta\\qb", &d) == 1);
    check_str("decode unknown escape result", d.message, "aqb");
    check("decode backslash-r drops backslash",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t0\ta\\rb", &d) == 1);
    check_str("decode backslash-r result", d.message, "arb");
    check("decode trailing lone backslash kept",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t0\tabc\\", &d) == 1);
    check_str("decode trailing backslash result", d.message, "abc\\");
    check("decode raw CR passes through",
          lp_chatlog_decode_record("100\tlocal\tLocal Chat\tAlice\t0\ta\rb", &d) == 1);
    check_str("decode raw CR result", d.message, "a\rb");

    /* ---- decodeRecord: over-long field truncates to the buffer ---- */
    {
        char bigline[8192];
        std::memset(bigline, 'x', sizeof(bigline) - 1);
        bigline[sizeof(bigline) - 1] = '\0';
        char prefix[] = "100\tlocal\tLocal Chat\tAlice\t0\t";
        char fullline[9000];
        std::strcpy(fullline, prefix);
        std::strcat(fullline, bigline);
        check("decode over-long message ok",
              lp_chatlog_decode_record(fullline, &d) == 1);
        check("decode over-long message truncated to 4095",
              std::strlen(d.message) == LP_CHATLOG_MESSAGE_MAX - 1);
    }

    /* ---- channels() ---- */
    LpChatLogRecord recs4[4] = {r1, r2, r3, r4};
    LpChatLogChannel chans[8];
    check("channels count is 3",
          lp_chatlog_channels(recs4, 4, chans, 8) == 3);
    check_str("channels [0] key", chans[0].key, "all");
    check_str("channels [0] label", chans[0].label, "All");
    check_str("channels [1] key", chans[1].key, "local");
    check_str("channels [1] label", chans[1].label, "Local Chat");
    check_str("channels [2] key", chans[2].key, "group-abc");
    check_str("channels [2] label", chans[2].label, "Builders Group");
    check("channels query mode",
          lp_chatlog_channels(recs4, 4, nullptr, 0) == 3);
    check("channels empty is All only",
          lp_chatlog_channels(nullptr, 0, chans, 8) == 1);
    check_str("channels empty label", chans[0].label, "All");
    check("channels too small capacity",
          lp_chatlog_channels(recs4, 4, chans, 2) == -1);
    check("channels negative count",
          lp_chatlog_channels(recs4, -1, chans, 8) == -1);
    check("channels null records with count",
          lp_chatlog_channels(nullptr, 4, chans, 8) == -1);
    {
        /* Label falls back to the key; blank keys are skipped. */
        LpChatLogRecord a, b, c;
        make_rec(&a, 1LL, "im-1", "", "Zed", 0, "hi");
        make_rec(&b, 2LL, "", "No Key", "Zed", 0, "hi");
        make_rec(&c, 3LL, "im-1", "Renamed", "Zed", 0, "hi");
        LpChatLogRecord three[3] = {a, b, c};
        check("channels fallback+rename count",
              lp_chatlog_channels(three, 3, chans, 8) == 2);
        check_str("channels fallback label", chans[1].label, "Renamed");
        check_str("channels fallback key", chans[1].key, "im-1");
    }
    {
        /* The "all"-key quirk: a record with channelKey "all"
         * renames the first entry's label, position unchanged. */
        LpChatLogRecord a;
        make_rec(&a, 1LL, "all", "Everything", "Zed", 0, "hi");
        check("channels all-key rename count",
              lp_chatlog_channels(&a, 1, chans, 8) == 1);
        check_str("channels all-key renamed label", chans[0].label,
                  "Everything");
        check_str("channels all-key key stays all", chans[0].key, "all");
    }

    /* ---- filter() ---- */
    LpChatLogRecord out[4];
    check("filter hello", lp_chatlog_filter(recs4, 4, "hello", "all", out, 4) == 1);
    check_rec("filter hello is r1", &out[0], 1712345678901LL, "local",
              "Local Chat", "Alice Example", 0, "Hello, world!");
    check("filter ALICE folded+trimmed",
          lp_chatlog_filter(recs4, 4, "  ALICE  ", "all", out, 4) == 1);
    check("filter local label matches 3",
          lp_chatlog_filter(recs4, 4, "local", "all", out, 4) == 3);
    check("filter empty query local channel",
          lp_chatlog_filter(recs4, 4, "", "local", out, 4) == 3);
    check("filter empty query all channels",
          lp_chatlog_filter(recs4, 4, "   ", "all", out, 4) == 4);
    check("filter build in group channel",
          lp_chatlog_filter(recs4, 4, "build", "group-abc", out, 4) == 1);
    check("filter build not in local channel",
          lp_chatlog_filter(recs4, 4, "build", "local", out, 4) == 0);
    check("filter no match",
          lp_chatlog_filter(recs4, 4, "zzz", "all", out, 4) == 0);
    check("filter query mode",
          lp_chatlog_filter(recs4, 4, "local", "all", nullptr, 0) == 3);
    check("filter too small capacity",
          lp_chatlog_filter(recs4, 4, "", "all", out, 2) == -1);
    check("filter null query",
          lp_chatlog_filter(recs4, 4, nullptr, "all", out, 4) == -1);
    check("filter null channel key",
          lp_chatlog_filter(recs4, 4, "", nullptr, out, 4) == -1);
    check("filter empty query returns all 4",
          lp_chatlog_filter(recs4, 4, "", "all", out, 4) == 4);
    check("filter negative count is -1",
          lp_chatlog_filter(recs4, -1, "", "all", out, 4) == -1);
    check("filter tab in message searchable",
          lp_chatlog_filter(recs4, 4, "with tab", "all", out, 4) == 1);

    /* ---- formatPlainTextExport() ---- */
    char ts1[32], ts3[32];
    expected_ts(1712345678901LL, ts1, sizeof(ts1));
    expected_ts(1712345680000LL, ts3, sizeof(ts3));
    {
        LpChatLogRecord two[2] = {r1, r3};
        check_status("export two records",
                     lp_chatlog_format_plain_text_export(
                         two, 2, "Alice Example", "All Channels",
                         buf, sizeof(buf)),
                     LP_OK);
        char want[8192];
        std::snprintf(want, sizeof(want),
                      "# Linkpoint Chat Log \xE2\x80\x94 Alice Example (All Channels)\n"
                      "# Entries: 2\n\n"
                      "[%s] [Local Chat] Alice Example: Hello, world!\n"
                      "[%s] [Local Chat] You:   trimmed? no — message with \\ backslash\nand newline\r\n\n",
                      ts1, ts3);
        check_str("export two records exact", buf, want);
    }
    {
        check_status("export empty records",
                     lp_chatlog_format_plain_text_export(
                         nullptr, 0, "Bob", "Local Chat",
                         buf, sizeof(buf)),
                     LP_OK);
        check_str("export empty exact", buf,
                  "# Linkpoint Chat Log \xE2\x80\x94 Bob (Local Chat)\n# Entries: 0\n\n");
    }
    {
        /* Blank sender renders "Unknown"; custom channel label. */
        LpChatLogRecord u;
        make_rec(&u, 1712345678901LL, "local", "Local Chat", "", 0, "Hi");
        check_status("export unknown sender",
                     lp_chatlog_format_plain_text_export(
                         &u, 1, "Carol", "Local Chat", buf, sizeof(buf)),
                     LP_OK);
        char want[1024];
        std::snprintf(want, sizeof(want),
                      "# Linkpoint Chat Log \xE2\x80\x94 Carol (Local Chat)\n"
                      "# Entries: 1\n\n"
                      "[%s] [Local Chat] Unknown: Hi\n",
                      ts1);
        check_str("export unknown sender exact", buf, want);
    }
    check_status("export null account label",
                 lp_chatlog_format_plain_text_export(
                     &r1, 1, nullptr, "All Channels", buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("export null channel label",
                 lp_chatlog_format_plain_text_export(
                     &r1, 1, "Alice", nullptr, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("export null out",
                 lp_chatlog_format_plain_text_export(
                     &r1, 1, "Alice", "All Channels", nullptr, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("export too small buffer",
                 lp_chatlog_format_plain_text_export(
                     &r1, 1, "Alice", "All Channels", small, sizeof(small)),
                 LP_INVALID_ARGUMENT);
    check_status("export negative count",
                 lp_chatlog_format_plain_text_export(
                     &r1, -1, "Alice", "All Channels", buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("export null records with count",
                 lp_chatlog_format_plain_text_export(
                     nullptr, 1, "Alice", "All Channels", buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);

    /* ---- Session/file verbs: honest LP_NOT_LINKED ---- */
    check_status("append valid args not linked",
                 lp_chatlog_append("/tmp/c340-root", "alice", &r1),
                 LP_NOT_LINKED);
    check_status("append null root",
                 lp_chatlog_append(nullptr, "alice", &r1),
                 LP_INVALID_ARGUMENT);
    check_status("append null key",
                 lp_chatlog_append("/tmp/c340-root", nullptr, &r1),
                 LP_INVALID_ARGUMENT);
    check_status("append null record",
                 lp_chatlog_append("/tmp/c340-root", "alice", nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpChatLogRecord loaded[4];
        int32_t loaded_count = -7;
        check_status("load_all valid args not linked",
                     lp_chatlog_load_all("/tmp/c340-root", "alice",
                                         loaded, 4, &loaded_count),
                     LP_NOT_LINKED);
        check("load_all leaves out_count untouched",
              loaded_count == -7);
        check_status("load_all null root",
                     lp_chatlog_load_all(nullptr, "alice", loaded, 4,
                                         &loaded_count),
                     LP_INVALID_ARGUMENT);
        check_status("load_all null out",
                     lp_chatlog_load_all("/tmp/c340-root", "alice",
                                         nullptr, 4, &loaded_count),
                     LP_INVALID_ARGUMENT);
        check_status("load_all null out_count",
                     lp_chatlog_load_all("/tmp/c340-root", "alice",
                                         loaded, 4, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("load_all negative capacity",
                     lp_chatlog_load_all("/tmp/c340-root", "alice",
                                         loaded, -1, &loaded_count),
                     LP_INVALID_ARGUMENT);
    }
    check_status("clear valid args not linked",
                 lp_chatlog_clear("/tmp/c340-root", "alice"),
                 LP_NOT_LINKED);
    check_status("clear null root",
                 lp_chatlog_clear(nullptr, "alice"),
                 LP_INVALID_ARGUMENT);
    check_status("clear null key",
                 lp_chatlog_clear("/tmp/c340-root", nullptr),
                 LP_INVALID_ARGUMENT);


    /* ---- C623 export representations (Apple 9984e75e) ---- */
    {
        using namespace linkpoint::chatlogexport;
        auto reps = representations();
        check("c623 two representations", reps.size() == 2);
        check("c623 data first", reps[0] == Representation::PlainTextData);
        check("c623 string second", reps[1] == Representation::PlainTextString);
        check("c623 representation count const", kRepresentationCount == 2);
        check("c623 cycle const", kCycle == 623);
        check_str("c623 mime data", mimeFor(reps[0]), "text/plain;charset=utf-8");
        check_str("c623 mime string", mimeFor(reps[1]), "text/plain;charset=utf-8");
        check("c623 exported only no import", !offersImport());
        check("c623 save prefers data", preferredFor(Destination::SaveDialog) == Representation::PlainTextData);
        check("c623 clipboard prefers string", preferredFor(Destination::Clipboard) == Representation::PlainTextString);
        check("c623 drag prefers data", preferredFor(Destination::DragOut) == Representation::PlainTextData);
        check("c623 save single rep", !carriesBoth(Destination::SaveDialog));
        check("c623 clipboard carries both", carriesBoth(Destination::Clipboard));
        check("c623 drag carries both", carriesBoth(Destination::DragOut));
        check("c623 drag no uri-list", !dragUsesUriList());
        check("c623 drag no temp file", !dragWritesTempFile());
        check("c623 filename basic", suggestedFileName("Alice Resident") == "linkpoint-chat-log-alice_resident.txt");
        check("c623 filename trim+case", suggestedFileName("  Bob.SMITH-2 ") == "linkpoint-chat-log-bob.smith-2.txt");
        check("c623 filename blank default", suggestedFileName("   ") == "linkpoint-chat-log-default.txt");
        check("c623 filename empty default", suggestedFileName("") == "linkpoint-chat-log-default.txt");
        check("c623 sanitize slash", sanitizeAccount("a/b\\c:d") == "a_b_c_d");
        check("c623 extension", std::string(kFileExtension) == ".txt");
        Snapshot snap{3, "Alice", "Local Chat"};
        check("c623 snapshot not empty", !snap.empty());
        check("c623 snapshot count", snap.recordCount == 3);
        Snapshot emptySnap{0, "Alice", "All Channels"};
        check("c623 empty snapshot flagged", emptySnap.empty());
        LazyExport lazy(snap);
        check("c623 lazy not formatted at build", !lazy.formatted());
        check("c623 lazy format count zero", lazy.formatCount() == 0);
        int calls = 0;
        auto fmt = [&](const Snapshot& sn) {
            ++calls;
            return std::string("# Linkpoint Chat Log \xE2\x80\x94 ") +
                   sn.accountLabel + " (" + sn.channelLabel +
                   ")\n# Entries: 3\n\n[2026-12-15 08:00:00] [Local] You: hi\n";
        };
        const std::string& dataBytes = lazy.bytes(fmt);
        check("c623 first request formats", lazy.formatted() && calls == 1);
        const std::string& stringBytes = lazy.bytes(fmt);
        check("c623 second rep shares bytes", &dataBytes == &stringBytes);
        check("c623 formatted once only", lazy.formatCount() == 1 && calls == 1);
        check("c623 byte length is utf8", lazy.byteLength() == dataBytes.size() && dataBytes.size() > 60);
        check("c623 no BOM", !lazy.hasBom());
        check("c623 LF only", !lazy.hasCrLf());
        check("c623 header present", dataBytes.rfind("# Linkpoint Chat Log", 0) == 0);
        LazyExport emptyLazy(emptySnap);
        const std::string& eb = emptyLazy.bytes([](const Snapshot&) {
            return std::string("# Linkpoint Chat Log\n# Entries: 0\n\n");
        });
        check("c623 empty exports header only", eb.find("# Entries: 0") != std::string::npos);
        check("c623 empty still flagged", emptyLazy.snapshot().empty());
        check("c623 self-check ok", exportTransferOk());
        /* ABI surface */
        int64_t v = 0; const char* str = nullptr; int32_t d = 0;
        check_status("c623 abi constant cycle", lp_c623_chatexport_constant(1, &v), LP_OK);
        check("c623 abi constant value", v == 623);
        check_status("c623 abi constant reps", lp_c623_chatexport_constant(2, &v), LP_OK);
        check("c623 abi reps value", v == 2);
        check_status("c623 abi constant bad index", lp_c623_chatexport_constant(99, &v), LP_INVALID_ARGUMENT);
        check_status("c623 abi constant null out", lp_c623_chatexport_constant(0, nullptr), LP_INVALID_ARGUMENT);
        check_status("c623 abi string header", lp_c623_chatexport_string(0, &str), LP_OK);
        check_str("c623 abi string value", str, "include/linkpoint_linux/ChatLogExportTransfer.h");
        check_status("c623 abi string bad", lp_c623_chatexport_string(9, &str), LP_INVALID_ARGUMENT);
        check_status("c623 abi decision ok", lp_c623_chatexport_decision(0, &d), LP_OK);
        check("c623 abi decision value", d == 1);
        check_status("c623 abi decision lazy", lp_c623_chatexport_decision(1, &d), LP_OK);
        check("c623 abi lazy value", d == 1);
        check_status("c623 abi decision bad", lp_c623_chatexport_decision(9, &d), LP_INVALID_ARGUMENT);
        check_status("c623 abi plan all", lp_c623_chatexport_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
        check("c623 abi plan value", d == 1);
        check_status("c623 abi plan null", lp_c623_chatexport_plan(1,1,1,1,1,1,1,1,1,1,nullptr), LP_INVALID_ARGUMENT);
    }

    std::printf("chatlog_harness: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
