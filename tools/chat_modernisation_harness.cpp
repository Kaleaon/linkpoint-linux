/*
 * chat_modernisation_harness — non-Qt check of the linkpoint-base
 * C ABI chat-modernisation surface (mirror cycle 139, Dec 4, 2026:
 * linkpoint-pc remote main be19cf5b, "Modernization pass 2:
 * ..., chat modernisation (@mentions, group snooze, torn-off
 * IM), ...", local twin c257520 in pc-seed; ChatModern.kt,
 * SelfTest.kt runPass2Checks chat vectors). ONLY slice 2 is
 * mirrored here — O7-a slice 1 landed in cycle 138, and the
 * other bundle slices (inventory favourites, minimap, adaptive
 * quality, font scaling, O4 panels) are queued for later
 * cycles. The vectors below transcribe the PC's runPass2Checks
 * chat checks (mentions, snooze, torn-off) plus the Linux
 * file/parameter half (XDG snooze file, atomic save, safe
 * file name). The pure helpers are computed by the stub FOR
 * REAL; the snooze save/load verbs are local filesystem
 * operations and run for real too. The real .so must reproduce
 * the same numbers; these vectors are its conformance suite.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * a substring inside a longer word never counts ("Kaleaons"
 * is not a mention of "Kaleaon"); the generic last name
 * "Resident" is never a name form ("Resident evil fan here"
 * mentions nobody); a match must end at a token boundary, and
 * '.' IS a word character, so "@kaleaon." does NOT match while
 * "@kaleaon!" does; '@' itself is not a word character, so in
 * "x@kaleaon" the '@' form cannot start but the BARE name after
 * it still matches (span 2..9); the longest form wins
 * ("@Kaleaon Resident" is one span, not "@Kaleaon" plus a
 * leftover); a snooze is
 * live while now < until and dead AT the expiry instant; an
 * indefinite snooze never expires and survives pruning; a
 * duplicate group id in a snooze file keeps its first
 * position and takes the LAST value; a missing snooze file
 * loads as an empty map (fail-open), never an error; the
 * snooze file name sanitises the username (space -> '_');
 * detaching an already-detached partner is a no-op.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static const char* kG1 = "00000000-0000-0000-0000-000000000065";
static const char* kG2 = "00000000-0000-0000-0000-000000000066";
static const char* kA = "00000000-0000-0000-0000-0000000000c9";
static const char* kB = "00000000-0000-0000-0000-0000000000ca";

static size_t find_count(const char* text, const char* full_name) {
    size_t count = 0;
    LpStatus st = lp_chat_find_mentions(text, full_name, nullptr, 0,
                                        &count);
    check("find_mentions returns LP_OK", st == LP_OK);
    return count;
}

static LpChatEntry entry(const char* from, const char* text,
                         int outgoing, int history_ignored) {
    (void)history_ignored;
    LpChatEntry e;
    std::memset(&e, 0, sizeof(e));
    e.id = 1;
    e.kind = 0;
    std::strncpy(e.from_name, from, sizeof(e.from_name) - 1);
    e.outgoing = outgoing;
    std::strncpy(e.text, text, sizeof(e.text) - 1);
    e.timestamp_ms = 0;
    return e;
}

static std::string read_file(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (f == nullptr) return std::string();
    std::string out;
    char chunk[4096];
    size_t n;
    while ((n = std::fread(chunk, 1, sizeof(chunk), f)) > 0) {
        out.append(chunk, n);
    }
    std::fclose(f);
    return out;
}

int main() {
    /* ---- V-CM-1: mention detection, word boundaries -------- */
    {
        LpMentionMatch m[4];
        size_t count = 0;
        LpStatus st = lp_chat_find_mentions(
            "@Kaleaon Resident are you there?", "Kaleaon Resident",
            m, 4, &count);
        check("mentions: @full name matches once, span 0..17",
              st == LP_OK && count == 1 && m[0].start == 0 &&
                  m[0].end_exclusive == 17 &&
                  std::strcmp(m[0].token, "@Kaleaon Resident") == 0);
        st = lp_chat_find_mentions("hey @kaleaon, look",
                                   "Kaleaon Resident", m, 4, &count);
        check("mentions: @first name matches once, span 4..12",
              st == LP_OK && count == 1 && m[0].start == 4 &&
                  m[0].end_exclusive == 12 &&
                  std::strcmp(m[0].token, "@kaleaon") == 0);
        st = lp_chat_find_mentions("Kaleaon: nice build",
                                   "Kaleaon Resident", m, 4, &count);
        check("mentions: bare first name matches once, span 0..7",
              st == LP_OK && count == 1 && m[0].start == 0 &&
                  m[0].end_exclusive == 7 &&
                  std::strcmp(m[0].token, "Kaleaon") == 0);
        check("mentions: substring of a longer word never matches",
              find_count("Kaleaons are great", "Kaleaon Resident") == 0);
        check("mentions: the generic last name 'Resident' never matches",
              find_count("Resident evil fan here",
                         "Kaleaon Resident") == 0);
        check("mentions: unrelated text matches nothing",
              find_count("unrelated text", "Kaleaon Resident") == 0);
    }

    /* ---- V-CM-2: longest form wins, boundaries, case ------ */
    {
        LpMentionMatch m[4];
        size_t count = 0;
        LpStatus st = lp_chat_find_mentions(
            "@Kaleaon Resident: hi", "Kaleaon Resident", m, 4, &count);
        check("mentions: @full name is ONE span, not @first + rest",
              st == LP_OK && count == 1 && m[0].start == 0 &&
                  m[0].end_exclusive == 17);
        st = lp_chat_find_mentions("Kaleaon Resident: hi",
                                   "Kaleaon Resident", m, 4, &count);
        check("mentions: bare full name is one span 0..16",
              st == LP_OK && count == 1 && m[0].start == 0 &&
                  m[0].end_exclusive == 16);
        st = lp_chat_find_mentions("x@kaleaon", "Kaleaon Resident", m, 4,
                                   &count);
        check("mentions: '@' after a word char is not a mention start, "
              "but the bare name after it still matches (span 2..9)",
              st == LP_OK && count == 1 && m[0].start == 2 &&
                  m[0].end_exclusive == 9 &&
                  std::strcmp(m[0].token, "kaleaon") == 0);
        check("mentions: '.' is a word char, so '@kaleaon.' does not match",
              find_count("@kaleaon.", "Kaleaon Resident") == 0);
        check("mentions: '!' ends the token, so '@kaleaon!' matches",
              find_count("hi @kaleaon!", "Kaleaon Resident") == 1);
        st = lp_chat_find_mentions("say @KALEAON now", "Kaleaon Resident",
                                   m, 4, &count);
        check("mentions: matching is case-insensitive, token keeps case",
              st == LP_OK && count == 1 &&
                  std::strcmp(m[0].token, "@KALEAON") == 0);
        st = lp_chat_find_mentions("Kaleaon and Kaleaon",
                                   "Kaleaon Resident", m, 4, &count);
        check("mentions: two mentions are two ordered non-overlapping spans",
              st == LP_OK && count == 2 && m[0].start == 0 &&
                  m[0].end_exclusive == 7 && m[1].start == 12 &&
                  m[1].end_exclusive == 19);
        check("mentions: blank text matches nothing (LP_OK)",
              find_count("", "Kaleaon Resident") == 0 &&
                  find_count("   ", "Kaleaon Resident") == 0);
        size_t bad_count = 99;
        st = lp_chat_find_mentions(nullptr, "Kaleaon Resident", m, 4,
                                   &bad_count);
        check("mentions: NULL text is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_chat_find_mentions("hi", nullptr, m, 4, &bad_count);
        check("mentions: NULL full name is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_chat_find_mentions("hi", "Kaleaon Resident", m, 4,
                                   nullptr);
        check("mentions: NULL out_count is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        /* Cap: three mentions, cap 2 -> count 3, first two written. */
        st = lp_chat_find_mentions("Kaleaon Kaleaon Kaleaon",
                                   "Kaleaon Resident", m, 2, &count);
        check("mentions: out_count may exceed cap; only cap are written",
              st == LP_OK && count == 3 && m[0].start == 0 &&
                  m[1].start == 8);
    }

    /* ---- V-CM-3: name forms -------------------------------- */
    {
        char forms[4][128];
        size_t count = 0;
        LpStatus st = lp_chat_mention_name_forms("Kaleaon Resident",
                                                 forms, 4, &count);
        check("name forms: 'Kaleaon Resident' -> full + first only",
              st == LP_OK && count == 2 &&
                  std::strcmp(forms[0], "Kaleaon Resident") == 0 &&
                  std::strcmp(forms[1], "Kaleaon") == 0);
        st = lp_chat_mention_name_forms("Lyra Sunspire", forms, 4,
                                        &count);
        check("name forms: 'Lyra Sunspire' -> full + first + last",
              st == LP_OK && count == 3 &&
                  std::strcmp(forms[0], "Lyra Sunspire") == 0 &&
                  std::strcmp(forms[1], "Lyra") == 0 &&
                  std::strcmp(forms[2], "Sunspire") == 0);
        st = lp_chat_mention_name_forms("Kaleaon", forms, 4, &count);
        check("name forms: single name -> itself only",
              st == LP_OK && count == 1 &&
                  std::strcmp(forms[0], "Kaleaon") == 0);
        st = lp_chat_mention_name_forms("  Lyra   Sunspire  ", forms, 4,
                                        &count);
        check("name forms: extra whitespace is collapsed",
              st == LP_OK && count == 3 &&
                  std::strcmp(forms[0], "Lyra Sunspire") == 0);
        st = lp_chat_mention_name_forms("", forms, 4, &count);
        check("name forms: blank full name is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_chat_mention_name_forms(nullptr, forms, 4, &count);
        check("name forms: NULL full name is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
    }

    /* ---- V-CM-4: isMentionFor ------------------------------ */
    {
        LpChatEntry live = entry("Lyra Sunspire", "@Kaleaon hi", 0, 0);
        check("isMentionFor: live incoming mention surfaces",
              lp_chat_is_mention_for(&live, 0, "Kaleaon Resident") == 1);
        LpChatEntry out = entry("Lyra Sunspire", "@Kaleaon hi", 1, 0);
        check("isMentionFor: outgoing never surfaces",
              lp_chat_is_mention_for(&out, 0, "Kaleaon Resident") == 0);
        check("isMentionFor: history rows never surface",
              lp_chat_is_mention_for(&live, 1, "Kaleaon Resident") == 0);
        LpChatEntry self =
            entry("Kaleaon Resident", "@Kaleaon hi", 0, 0);
        check("isMentionFor: our own name as sender never surfaces",
              lp_chat_is_mention_for(&self, 0, "Kaleaon Resident") == 0);
        LpChatEntry plain = entry("Lyra Sunspire", "hello", 0, 0);
        check("isMentionFor: no mention in the text, no surface",
              lp_chat_is_mention_for(&plain, 0, "Kaleaon Resident") == 0);
        check("isMentionFor: NULL entry is -1",
              lp_chat_is_mention_for(nullptr, 0, "Kaleaon Resident") == -1);
        check("isMentionFor: NULL full name is -1",
              lp_chat_is_mention_for(&live, 0, nullptr) == -1);
    }

    /* ---- V-CM-5: snooze predicate + expiry ----------------- */
    {
        const int64_t now = 1000000LL;
        check("snooze: ONE_HOUR_MS is 3600000, EIGHT_HOURS_MS 28800000",
              LP_CHAT_SNOOZE_ONE_HOUR_MS == 3600000LL &&
                  LP_CHAT_SNOOZE_EIGHT_HOURS_MS == 28800000LL);
        int64_t until =
            lp_chat_snooze_until(now, LP_CHAT_SNOOZE_ONE_HOUR_MS);
        check("snooze: one-hour snooze expires at now + 3600000",
              until == now + 3600000LL);
        check("snooze: timed snooze is live before expiry",
              lp_chat_snooze_is_snoozed(until, now + 1000) == 1);
        check("snooze: timed snooze is dead AT the expiry instant",
              lp_chat_snooze_is_snoozed(until, until) == 0);
        check("snooze: timed snooze is dead after expiry",
              lp_chat_snooze_is_snoozed(
                  until, now + LP_CHAT_SNOOZE_ONE_HOUR_MS + 1) == 0);
        int64_t indef =
            lp_chat_snooze_until(now, LP_CHAT_SNOOZE_INDEFINITE);
        check("snooze: indefinite expiry is INT64_MAX",
              indef == LP_CHAT_SNOOZE_INDEFINITE);
        check("snooze: indefinite never expires",
              lp_chat_snooze_is_snoozed(indef, now + 999999999LL) == 1);
        check("snooze: no expiry recorded is not snoozed",
              lp_chat_snooze_is_snoozed(0, now) == 0);
        check("snooze: until saturates at INT64_MAX on overflow",
              lp_chat_snooze_until(INT64_MAX - 10, 100) == INT64_MAX);
    }

    /* ---- V-CM-6: snooze serialize / parse / prune ---------- */
    {
        LpChatSnoozeEntry m[2];
        std::memset(m, 0, sizeof(m));
        std::strncpy(m[0].group_id, kG1, 36);
        m[0].until_ms = 4000;
        std::strncpy(m[1].group_id, kG2, 36);
        m[1].until_ms = LP_CHAT_SNOOZE_INDEFINITE;
        char buf[1024];
        size_t len = 0;
        LpStatus st = lp_chat_snooze_serialize(m, 2, buf, sizeof(buf),
                                               &len);
        std::string expect("# linkpoint-group-snooze v1\n");
        expect += kG1;
        expect += "=4000\n";
        expect += kG2;
        expect += "=9223372036854775807\n";
        check("snooze: serialize writes the v1 header + sorted lines",
              st == LP_OK && std::string(buf) == expect &&
                  len == expect.size() + 1);
        LpChatSnoozeEntry back[4];
        size_t count = 0;
        st = lp_chat_snooze_parse(buf, back, 4, &count);
        check("snooze: parse round-trips the map",
              st == LP_OK && count == 2 &&
                  std::strcmp(back[0].group_id, kG1) == 0 &&
                  back[0].until_ms == 4000 &&
                  std::strcmp(back[1].group_id, kG2) == 0 &&
                  back[1].until_ms == LP_CHAT_SNOOZE_INDEFINITE);
        /* Junk lines are skipped; duplicate id takes the last value. */
        std::string junk("# comment\nnot a uuid\nbadline\n=5\n");
        junk += kG1;
        junk += "=4000\n";
        junk += kG1;
        junk += "=9000\n";
        junk += kG2;
        junk += "=abc\n";
        st = lp_chat_snooze_parse(junk.c_str(), back, 4, &count);
        check("snooze: junk lines skipped, duplicate takes last value",
              st == LP_OK && count == 1 &&
                  std::strcmp(back[0].group_id, kG1) == 0 &&
                  back[0].until_ms == 9000);
        st = lp_chat_snooze_parse(nullptr, back, 4, &count);
        check("snooze: NULL text parses to an empty map",
              st == LP_OK && count == 0);
        st = lp_chat_snooze_parse("", back, 4, &count);
        check("snooze: empty text parses to an empty map",
              st == LP_OK && count == 0);
        LpChatSnoozeEntry pruned[4];
        st = lp_chat_snooze_prune_expired(m, 2, 5000, pruned, 4,
                                          &count);
        check("snooze: prune drops expired timed, keeps indefinite",
              st == LP_OK && count == 1 &&
                  std::strcmp(pruned[0].group_id, kG2) == 0);
        char small[16];
        st = lp_chat_snooze_serialize(m, 2, small, sizeof(small), &len);
        check("snooze: short serialize buffer is LP_INVALID_ARGUMENT "
              "with the full length in out_len",
              st == LP_INVALID_ARGUMENT && len == expect.size() + 1);
    }

    /* ---- V-CM-7: snooze file path + save/load -------------- */
    {
        char path[4096];
        size_t len = 0;
        LpStatus st = lp_chat_snooze_file_path("agni", "Test Resident",
                                               path, sizeof(path), &len);
        check("snooze file: path is the XDG snooze file, space -> '_'",
              st == LP_OK &&
                  std::string(path).find(
                      "/linkpoint/linkpoint-group-snooze-agni-Test_Resident"
                      ".properties") != std::string::npos);
        ::setenv("XDG_CONFIG_HOME", "/tmp/cm-xdg-test", 1);
        st = lp_chat_snooze_file_path("agni", "Test Resident", path,
                                      sizeof(path), &len);
        check("snooze file: XDG_CONFIG_HOME is honoured",
              st == LP_OK &&
                  std::string(path) ==
                      "/tmp/cm-xdg-test/linkpoint/linkpoint-group-snooze-"
                      "agni-Test_Resident.properties");
        ::unsetenv("XDG_CONFIG_HOME");
        st = lp_chat_snooze_file_path(nullptr, "Test Resident", path,
                                      sizeof(path), &len);
        check("snooze file: NULL grid key is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);

        char dir_template[] = "/tmp/cm-snooze-XXXXXX";
        char* dir = ::mkdtemp(dir_template);
        check("snooze file: temp dir created", dir != nullptr);
        if (dir != nullptr) {
            std::string file(dir);
            file += "/snooze.properties";
            LpChatSnoozeEntry m[2];
            std::memset(m, 0, sizeof(m));
            std::strncpy(m[0].group_id, kG1, 36);
            m[0].until_ms = 4000;
            std::strncpy(m[1].group_id, kG2, 36);
            m[1].until_ms = LP_CHAT_SNOOZE_INDEFINITE;
            st = lp_chat_snooze_save(file.c_str(), m, 2);
            check("snooze file: save returns LP_OK", st == LP_OK);
            std::string raw = read_file(file.c_str());
            check("snooze file: saved text is the v1 serialisation",
                  raw.find("# linkpoint-group-snooze v1\n") == 0 &&
                      raw.find(kG1) != std::string::npos);
            check("snooze file: no temp file remains after save",
                  read_file((file + ".tmp-0").c_str()).empty() &&
                      ::access((file + ".tmp-0").c_str(), F_OK) != 0);
            LpChatSnoozeEntry back[4];
            size_t count = 0;
            st = lp_chat_snooze_load(file.c_str(), back, 4, &count);
            check("snooze file: save/load round-trips the map",
                  st == LP_OK && count == 2 &&
                      std::strcmp(back[0].group_id, kG1) == 0 &&
                      back[0].until_ms == 4000 &&
                      std::strcmp(back[1].group_id, kG2) == 0 &&
                      back[1].until_ms == LP_CHAT_SNOOZE_INDEFINITE);
            std::string missing(dir);
            missing += "/no-such-file.properties";
            st = lp_chat_snooze_load(missing.c_str(), back, 4, &count);
            check("snooze file: missing file loads as an empty map",
                  st == LP_OK && count == 0);
            std::string bad_dir(dir);
            bad_dir += "/no-such-dir/snooze.properties";
            st = lp_chat_snooze_save(bad_dir.c_str(), m, 2);
            check("snooze file: save into a missing dir is "
                  "LP_ILLEGAL_STATE",
                  st == LP_ILLEGAL_STATE);
            std::remove(file.c_str());
            ::rmdir(dir);
        }
    }

    /* ---- V-CM-8: torn-off IM registry ---------------------- */
    {
        char d[4][37];
        char out[4][37];
        size_t count = 0;
        LpStatus st = lp_chat_torn_off_detach(nullptr, 0, kA, out, 4,
                                              &count);
        check("torn-off: detach onto an empty set gives {a}",
              st == LP_OK && count == 1 &&
                  std::strcmp(out[0], kA) == 0);
        std::memcpy(d[0], kA, 37);
        st = lp_chat_torn_off_detach(d, 1, kB, out, 4, &count);
        check("torn-off: detach appends {a} + b",
              st == LP_OK && count == 2 &&
                  std::strcmp(out[0], kA) == 0 &&
                  std::strcmp(out[1], kB) == 0);
        std::memcpy(d[1], kB, 37);
        check("torn-off: isDetached is true for a",
              lp_chat_torn_off_is_detached(d, 2, kA) == 1);
        check("torn-off: isDetached is false for an unknown partner",
              lp_chat_torn_off_is_detached(
                  d, 2, "00000000-0000-0000-0000-0000000000ff") == 0);
        check("torn-off: isDetached with NULL partner is -1",
              lp_chat_torn_off_is_detached(d, 2, nullptr) == -1);
        st = lp_chat_torn_off_detach(d, 2, kA, out, 4, &count);
        check("torn-off: detaching an already-detached partner is a no-op",
              st == LP_OK && count == 2 &&
                  std::strcmp(out[0], kA) == 0 &&
                  std::strcmp(out[1], kB) == 0);
        char live[1][37];
        std::memcpy(live[0], kB, 37);
        st = lp_chat_torn_off_prune(d, 2, live, 1, out, 4, &count);
        check("torn-off: prune keeps only partners still live",
              st == LP_OK && count == 1 &&
                  std::strcmp(out[0], kB) == 0);
        st = lp_chat_torn_off_reattach(d, 2, kA, out, 4, &count);
        check("torn-off: reattach removes a, keeps b",
              st == LP_OK && count == 1 &&
                  std::strcmp(out[0], kB) == 0);
        st = lp_chat_torn_off_reattach(
            d, 2, "00000000-0000-0000-0000-0000000000ff", out, 4, &count);
        check("torn-off: reattaching an absent partner is a no-op",
              st == LP_OK && count == 2 &&
                  std::strcmp(out[0], kA) == 0 &&
                  std::strcmp(out[1], kB) == 0);
        st = lp_chat_torn_off_detach(d, 2, nullptr, out, 4, &count);
        check("torn-off: NULL partner is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
    }

    std::printf("chat_modernisation_harness: %d check(s), %d failure(s)\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
