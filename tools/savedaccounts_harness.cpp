/*
 * savedaccounts_harness — non-Qt check of the mirror-cycle-341
 * SavedAccountProfiles contract (Dec 8, 2026: Kaleaon/Linkpoint-Android
 * remote commit a60b1d1c "feat(viewer): add new UI layout packs and
 * movement preferences", parent cea65f1a; remote Android main d7557524,
 * v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins SavedAccountProfiles.kt blob
 * 9863ad16512274e03961f18595b362a083b2f5ca (3,381 B / 96 lines),
 * Prefs.kt blob 10a46f9e (store verbs :603-622), LoginScreen.kt blob
 * 1c75ea8f (chip rule :443-498, remember coupling :705-724), and
 * ViewerHost.kt blob a5451036 (host flow :253, :658-668, :1738-1785) —
 * all fetched fresh via the GitHub API and SHA-verified this cycle.
 * The pure companions (normalizedIdentity, codec encode/decode,
 * is_selected, is_custom_start) are computed FOR REAL by the stub;
 * the session/file verbs (load / upsert / remove) fail honestly as
 * LP_NOT_LINKED.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - normalizedIdentity: gridKey + "|" + residentName, each side
 *    trimmed (chars <= U+0020) and lowercased (ASCII A-Z only —
 *    D-C341-1); no trim is applied anywhere else.
 *  - esc order: backslash first ("\" -> "\\"), then "|" -> "\p",
 *    then "\n" REMOVED; "\r" passes through untouched. unesc drops
 *    the backslash for any other \X and keeps a trailing lone
 *    backslash as-is.
 *  - encode: "\n"-joined lines, no trailing newline; empty list
 *    encodes as "".
 *  - decode drops blank lines, <5 fields, blank gridKey, blank
 *    name; >5 fields decode with parts[4] as the timestamp and the
 *    extras ignored; lastMs is parts[4].toLongOrNull() ?: 0L — the
 *    field is NOT trimmed, "+42" parses as 42, overflow parses as
 *    null -> 0; gridLabel blank -> gridKey; start blank -> "last";
 *    dedupe by identity FIRST wins; result sorted by lastLoginMs
 *    descending, stable.
 *  - is_selected: gridKey equal ignoreCase with NO trim on either
 *    side, residentName equal ignoreCase with the FORM name trimmed
 *    and the stored side untrimmed.
 *  - is_custom_start: startsWith "uri:" ignoreCase.
 *  - upsert cap 16 is a Prefs rule (take(16), oldest falls off) —
 *    the constant is pinned here; the file verb itself returns
 *    LP_NOT_LINKED against the stub, so the cap is specified, not
 *    run, until the .so lands.
 *  - NOT the O3 surface: no lp_login_profile_* name is touched here;
 *    O3 profiles have no lastLoginMs, no gridLabel, no codec, no
 *    16-cap, and live in linkpoint.conf, not saved_accounts.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>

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

static void check_int(const char* name, int got, int want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", got);
        std::printf("      want: %d\n", want);
        failures++;
    }
}

static void check_i64(const char* name, int64_t got, int64_t want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n", (long long)got);
        std::printf("      want: %lld\n", (long long)want);
        failures++;
    }
}

static void check_rec(const char* name, const LpSavedAccountProfile* got,
                      const char* key, const char* label,
                      const char* resident, const char* start,
                      int64_t last_ms) {
    checks++;
    int ok = got != nullptr &&
             std::strcmp(got->grid_key, key) == 0 &&
             std::strcmp(got->grid_label, label) == 0 &&
             std::strcmp(got->resident_name, resident) == 0 &&
             std::strcmp(got->start_location, start) == 0 &&
             got->last_login_ms == last_ms;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        if (got == nullptr) {
            std::printf("      got: (null record)\n");
        } else {
            std::printf("      got: key=[%s] label=[%s] name=[%s] "
                        "start=[%s] ms=%lld\n",
                        got->grid_key, got->grid_label,
                        got->resident_name, got->start_location,
                        (long long)got->last_login_ms);
        }
        std::printf("      want: key=[%s] label=[%s] name=[%s] "
                    "start=[%s] ms=%lld\n",
                    key, label, resident, start, (long long)last_ms);
        failures++;
    }
}

static void make_profile(LpSavedAccountProfile* p, const char* key,
                         const char* label, const char* resident,
                         const char* start, int64_t last_ms) {
    std::memset(p, 0, sizeof(*p));
    std::strncpy(p->grid_key, key, sizeof(p->grid_key) - 1);
    std::strncpy(p->grid_label, label, sizeof(p->grid_label) - 1);
    std::strncpy(p->resident_name, resident,
                 sizeof(p->resident_name) - 1);
    std::strncpy(p->start_location, start,
                 sizeof(p->start_location) - 1);
    p->last_login_ms = last_ms;
}

int main() {
    char buf[8192];
    char idbuf[LP_SAVEDACCOUNT_IDENTITY_MAX];
    char small[8];

    /* ---- Constants (verbatim from Prefs.kt / the model). ---- */
    check("max_profiles_is_16", LP_SAVEDACCOUNT_MAX_PROFILES == 16);
    check("grid_key_max_is_64", LP_SAVEDACCOUNT_GRID_KEY_MAX == 64);
    check("grid_label_max_is_128", LP_SAVEDACCOUNT_GRID_LABEL_MAX == 128);
    check("resident_name_max_is_128",
          LP_SAVEDACCOUNT_RESIDENT_NAME_MAX == 128);
    check("start_location_max_is_512",
          LP_SAVEDACCOUNT_START_LOCATION_MAX == 512);
    check("identity_max_is_256", LP_SAVEDACCOUNT_IDENTITY_MAX == 256);

    /* ---- normalizedIdentity ---- */
    check_status("identity basic",
                 lp_savedaccount_normalized_identity(
                     "agni", "Alice Example", idbuf, sizeof(idbuf)),
                 LP_OK);
    check_str("identity agni|alice example", idbuf,
              "agni|alice example");
    lp_savedaccount_normalized_identity(" Agni ", "  Alice Example  ",
                                        idbuf, sizeof(idbuf));
    check_str("identity trims both sides", idbuf, "agni|alice example");
    lp_savedaccount_normalized_identity("AGNI", "ALICE EXAMPLE",
                                        idbuf, sizeof(idbuf));
    check_str("identity lowercases", idbuf, "agni|alice example");
    lp_savedaccount_normalized_identity("", "", idbuf, sizeof(idbuf));
    check_str("identity empty -> bare pipe", idbuf, "|");
    lp_savedaccount_normalized_identity("opensim", "", idbuf,
                                        sizeof(idbuf));
    check_str("identity empty name", idbuf, "opensim|");
    lp_savedaccount_normalized_identity("", "Bob", idbuf, sizeof(idbuf));
    check_str("identity empty grid", idbuf, "|bob");
    /* D-C341-1: ASCII-only fold — non-ASCII letters survive. */
    lp_savedaccount_normalized_identity("aGni", "B\xC3\xB6" "b",
                                        idbuf, sizeof(idbuf));
    check_str("identity non-ascii kept", idbuf, "agni|b\xC3\xB6" "b");
    check_status("identity null grid",
                 lp_savedaccount_normalized_identity(
                     nullptr, "Bob", idbuf, sizeof(idbuf)),
                 LP_INVALID_ARGUMENT);
    check_status("identity null name",
                 lp_savedaccount_normalized_identity(
                     "agni", nullptr, idbuf, sizeof(idbuf)),
                 LP_INVALID_ARGUMENT);
    check_status("identity null out",
                 lp_savedaccount_normalized_identity(
                     "agni", "Bob", nullptr, sizeof(idbuf)),
                 LP_INVALID_ARGUMENT);
    check_status("identity zero len",
                 lp_savedaccount_normalized_identity(
                     "agni", "Bob", idbuf, 0),
                 LP_INVALID_ARGUMENT);
    check_status("identity too small buffer",
                 lp_savedaccount_normalized_identity(
                     "agni", "Alice Example", small, sizeof(small)),
                 LP_INVALID_ARGUMENT);
    check_status("identity exact fit ok",
                 lp_savedaccount_normalized_identity(
                     "agni", "bob", idbuf, 9),
                 LP_OK);
    check_str("identity exact fit value", idbuf, "agni|bob");

    /* ---- Fixtures ---- */
    LpSavedAccountProfile p1, p2, p3;
    make_profile(&p1, "agni", "Second Life", "Alice Example", "last",
                 1712345678901LL);
    make_profile(&p2, "osgrid", "OSgrid", "Bob Builder", "home",
                 1712345679000LL);
    make_profile(&p3, "agni", "Second Life", "Alice Example", "last",
                 1712345678000LL);

    /* ---- codec encode ---- */
    check_status("encode empty list",
                 lp_savedaccount_codec_encode(nullptr, 0, buf,
                                              sizeof(buf)),
                 LP_OK);
    check_str("encode empty list is empty string", buf, "");
    check_status("encode one profile",
                 lp_savedaccount_codec_encode(&p1, 1, buf, sizeof(buf)),
                 LP_OK);
    check_str("encode one profile", buf,
              "agni|Second Life|Alice Example|last|1712345678901");
    {
        LpSavedAccountProfile esc;
        make_profile(&esc, "agni", "A|B", "back\\slash",
                     "uri:Region\nX", -5);
        check_status("encode escaping profile",
                     lp_savedaccount_codec_encode(&esc, 1, buf,
                                                  sizeof(buf)),
                     LP_OK);
        /* "|" -> "\p", "\" -> "\\", "\n" REMOVED, -5 prints as -5. */
        check_str("encode escaping", buf,
                  "agni|A\\pB|back\\\\slash|uri:RegionX|-5");
    }
    {
        LpSavedAccountProfile two[2];
        two[0] = p1;
        two[1] = p2;
        check_status("encode two profiles",
                     lp_savedaccount_codec_encode(two, 2, buf,
                                                  sizeof(buf)),
                     LP_OK);
        check_str("encode two joined with newline, no trailing", buf,
                  "agni|Second Life|Alice Example|last|1712345678901\n"
                  "osgrid|OSgrid|Bob Builder|home|1712345679000");
    }
    {
        /* "\r" passes through untouched (see the header: a "\r" in a
         * field splits the record on decode — pinned, not fixed). */
        LpSavedAccountProfile cr;
        make_profile(&cr, "agni", "L", "A", "a\rb", 1);
        check_status("encode CR profile",
                     lp_savedaccount_codec_encode(&cr, 1, buf,
                                                  sizeof(buf)),
                     LP_OK);
        check_str("encode CR passthrough", buf, "agni|L|A|a\rb|1");
    }
    check_status("encode null profiles count>0",
                 lp_savedaccount_codec_encode(nullptr, 1, buf,
                                              sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("encode negative count",
                 lp_savedaccount_codec_encode(&p1, -1, buf, sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("encode null out",
                 lp_savedaccount_codec_encode(&p1, 1, nullptr,
                                              sizeof(buf)),
                 LP_INVALID_ARGUMENT);
    check_status("encode zero len",
                 lp_savedaccount_codec_encode(&p1, 1, buf, 0),
                 LP_INVALID_ARGUMENT);
    check_status("encode too small buffer",
                 lp_savedaccount_codec_encode(&p1, 1, small,
                                              sizeof(small)),
                 LP_INVALID_ARGUMENT);
    {
        /* Exact fit: the one-profile text is 49 chars + NUL. */
        char exact[50];
        check_status("encode exact fit ok",
                     lp_savedaccount_codec_encode(&p1, 1, exact,
                                                  sizeof(exact)),
                     LP_OK);
        check_str("encode exact fit value", exact,
                  "agni|Second Life|Alice Example|last|1712345678901");
    }

    /* ---- codec decode: round-trip + empty inputs ---- */
    {
        LpSavedAccountProfile two[2];
        two[0] = p1; /* ms ...901 */
        two[1] = p2; /* ms ...000 — newer */
        lp_savedaccount_codec_encode(two, 2, buf, sizeof(buf));
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(buf, out, 4);
        check_int("round-trip count", n, 2);
        /* decode sorts by lastLoginMs DESCENDING: p2 first. */
        check_rec("round-trip first is newer", &out[0], "osgrid",
                  "OSgrid", "Bob Builder", "home", 1712345679000LL);
        check_rec("round-trip second is older", &out[1], "agni",
                  "Second Life", "Alice Example", "last",
                  1712345678901LL);
    }
    check_int("decode null text is empty",
              lp_savedaccount_codec_decode(nullptr, nullptr, 0), 0);
    check_int("decode empty text is empty",
              lp_savedaccount_codec_decode("", nullptr, 0), 0);
    check_int("decode blank text is empty",
              lp_savedaccount_codec_decode("   \n\t  ", nullptr, 0), 0);
    check_int("decode count query only",
              lp_savedaccount_codec_decode(
                  "agni|Second Life|Alice Example|last|100\n"
                  "osgrid|OSgrid|Bob|home|200",
                  nullptr, 0),
              2);

    /* ---- codec decode: drops ---- */
    check_int("decode 4-field line dropped",
              lp_savedaccount_codec_decode("agni|L|Alice|last",
                                           nullptr, 0),
              0);
    check_int("decode blank gridKey dropped",
              lp_savedaccount_codec_decode("|Label|Alice|last|5",
                                           nullptr, 0),
              0);
    check_int("decode blank name dropped",
              lp_savedaccount_codec_decode("agni|Label||last|5",
                                           nullptr, 0),
              0);
    check_int("decode whitespace-only line dropped",
              lp_savedaccount_codec_decode("   ", nullptr, 0), 0);
    {
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "bad|line\n"
            "agni|Second Life|Alice Example|last|100\n"
            "|L||last|5\n"
            "osgrid|O|Bob|home|200|EXTRA\n",
            out, 4);
        /* The 4-field line and the blank-name line drop; the
         * >5-field line decodes (extras ignored). */
        check_int("decode mixed drops to two", n, 2);
        check_rec("decode mixed newer first", &out[0], "osgrid", "O",
                  "Bob", "home", 200);
        check_rec("decode mixed older second", &out[1], "agni",
                  "Second Life", "Alice Example", "last", 100);
    }

    /* ---- codec decode: tolerance ---- */
    {
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "agni|L|Alice|last|abc", out, 4);
        check_int("decode garbage ms count", n, 1);
        check_i64("decode garbage ms -> 0", out[0].last_login_ms, 0);
    }
    {
        LpSavedAccountProfile out[4];
        lp_savedaccount_codec_decode("agni|L|Alice|last| 100",
                                     out, 4);
        check_i64("decode ms with leading space -> 0",
                  out[0].last_login_ms, 0);
        lp_savedaccount_codec_decode("agni|L|Alice|last|100 ",
                                     out, 4);
        check_i64("decode ms with trailing space -> 0",
                  out[0].last_login_ms, 0);
        lp_savedaccount_codec_decode("agni|L|Alice|last|+42",
                                     out, 4);
        check_i64("decode ms +42 -> 42", out[0].last_login_ms, 42);
        lp_savedaccount_codec_decode(
            "agni|L|Alice|last|99999999999999999999", out, 4);
        check_i64("decode ms overflow -> 0", out[0].last_login_ms, 0);
        lp_savedaccount_codec_decode("agni|L|Alice|last|-7", out, 4);
        check_i64("decode ms -7 -> -7", out[0].last_login_ms, -7);
    }
    {
        LpSavedAccountProfile out[4];
        lp_savedaccount_codec_decode("agni||Alice|last|100", out, 4);
        check_str("decode blank label -> gridKey", out[0].grid_label,
                  "agni");
        lp_savedaccount_codec_decode("agni|L|Alice||100", out, 4);
        check_str("decode blank start -> last",
                  out[0].start_location, "last");
        lp_savedaccount_codec_decode("  agni  | L |  Alice  | last |100",
                                     out, 4);
        check_rec("decode fields are trimmed", &out[0], "agni", "L",
                  "Alice", "last", 100);
    }
    {
        /* Dedupe FIRST wins, then sort desc: the 100-ms first line
         * survives even though the duplicate carries 200. */
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "agni|L|Alice|last|100\n"
            "AGNI|L|alice|home|200\n",
            out, 4);
        check_int("decode dedupe count", n, 1);
        check_i64("decode dedupe first wins ms",
                  out[0].last_login_ms, 100);
        check_str("decode dedupe first wins start",
                  out[0].start_location, "last");
    }
    {
        /* Sort desc + stable order on equal timestamps. */
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "agni|L|A|last|5\n"
            "osgrid|O|B|home|50\n"
            "agni|L|C|last|10\n"
            "osgrid|O|D|home|50\n",
            out, 4);
        check_int("decode sort count", n, 4);
        check_str("decode sort first is ms 50 B", out[0].resident_name,
                  "B");
        check_str("decode sort stable tie keeps B before D",
                  out[1].resident_name, "D");
        check_str("decode sort third is ms 10", out[2].resident_name,
                  "C");
        check_str("decode sort last is ms 5", out[3].resident_name,
                  "A");
    }
    {
        /* CRLF line endings split like LF (lineSequence). */
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "agni|L|A|last|1\r\nosgrid|O|B|home|2\r\n", out, 4);
        check_int("decode CRLF count", n, 2);
        check_str("decode CRLF first is newer", out[0].resident_name,
                  "B");
    }
    {
        /* unesc: \p -> |, \\ -> \, \x -> x, trailing lone \ kept. */
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(
            "agni|A\\pB|A\\xB|last|1", out, 4);
        check_int("decode unesc count", n, 1);
        check_str("decode unesc pipe in label", out[0].grid_label,
                  "A|B");
        check_str("decode unesc unknown escape drops backslash",
                  out[0].resident_name, "AxB");
        lp_savedaccount_codec_decode(
            "agni|L|trail\\|last|1", out, 4);
        check_str("decode unesc trailing backslash kept",
                  out[0].resident_name, "trail\\");
        lp_savedaccount_codec_decode(
            "agni|L|back\\\\slash|last|1", out, 4);
        check_str("decode unesc double backslash",
                  out[0].resident_name, "back\\slash");
        /* Escaped-pipe name round-trips through encode+decode. */
        LpSavedAccountProfile pipe;
        make_profile(&pipe, "agni", "L", "A|B", "last", 7);
        lp_savedaccount_codec_encode(&pipe, 1, buf, sizeof(buf));
        n = lp_savedaccount_codec_decode(buf, out, 4);
        check_int("round-trip pipe name count", n, 1);
        check_str("round-trip pipe name", out[0].resident_name, "A|B");
        (void)n;
    }
    {
        /* Capacity too small: -1 and NO partial write. */
        LpSavedAccountProfile out[4];
        std::memset(out, 0x41, sizeof(out));
        int n = lp_savedaccount_codec_decode(
            "agni|L|A|last|1\nosgrid|O|B|home|2", out, 1);
        check_int("decode too small capacity", n, -1);
        check("decode too small leaves out untouched",
              out[0].grid_key[0] == 'A');
        check_int("decode null out with capacity",
                  lp_savedaccount_codec_decode("agni|L|A|last|1",
                                               nullptr, 4),
                  -1);
        check_int("decode negative capacity",
                  lp_savedaccount_codec_decode("agni|L|A|last|1",
                                               out, -1),
                  -1);
    }
    {
        /* Over-long field truncates to the buffer (D-C341-4). */
        std::string long_key(70, 'a');
        std::string text = long_key + "|L|Alice|last|1";
        LpSavedAccountProfile out[4];
        int n = lp_savedaccount_codec_decode(text.c_str(), out, 4);
        check_int("decode over-long key count", n, 1);
        check("decode over-long key truncated to 63",
              std::strlen(out[0].grid_key) == 63);
        check("decode over-long key is all a",
              std::string(out[0].grid_key) == std::string(63, 'a'));
    }

    /* ---- is_selected (the LoginScreen chip rule) ---- */
    {
        LpSavedAccountProfile prof;
        make_profile(&prof, "agni", "Second Life", "Alice Example",
                     "last", 100);
        check_int("selected exact", lp_savedaccount_is_selected(
                      &prof, "agni", "Alice Example"), 1);
        check_int("selected case-insensitive",
                  lp_savedaccount_is_selected(&prof, "AGNI",
                                              "alice example"),
                  1);
        check_int("selected form name trimmed",
                  lp_savedaccount_is_selected(&prof, "agni",
                                              "  Alice Example  "),
                  1);
        check_int("selected form gridKey NOT trimmed",
                  lp_savedaccount_is_selected(&prof, " agni ",
                                              "Alice Example"),
                  0);
        check_int("selected wrong grid",
                  lp_savedaccount_is_selected(&prof, "osgrid",
                                              "Alice Example"),
                  0);
        check_int("selected wrong name",
                  lp_savedaccount_is_selected(&prof, "agni", "Bob"),
                  0);
        check_int("selected null profile",
                  lp_savedaccount_is_selected(nullptr, "agni",
                                              "Alice Example"),
                  -1);
        check_int("selected null grid",
                  lp_savedaccount_is_selected(&prof, nullptr,
                                              "Alice Example"),
                  -1);
        check_int("selected null name",
                  lp_savedaccount_is_selected(&prof, "agni", nullptr),
                  -1);
    }

    /* ---- is_custom_start (the customStartMode rule) ---- */
    check_int("custom start uri: lower",
              lp_savedaccount_is_custom_start("uri:Region/1/2/3"), 1);
    check_int("custom start URI: upper",
              lp_savedaccount_is_custom_start("URI:Region/1/2/3"), 1);
    check_int("custom start Uri: mixed",
              lp_savedaccount_is_custom_start("Uri:Region/1/2/3"), 1);
    check_int("custom start last is not custom",
              lp_savedaccount_is_custom_start("last"), 0);
    check_int("custom start home is not custom",
              lp_savedaccount_is_custom_start("home"), 0);
    check_int("custom start empty is not custom",
              lp_savedaccount_is_custom_start(""), 0);
    check_int("custom start uri without colon",
              lp_savedaccount_is_custom_start("uri"), 0);
    check_int("custom start uriX: is not custom",
              lp_savedaccount_is_custom_start("uriX:Region"), 0);
    check_int("custom start null",
              lp_savedaccount_is_custom_start(nullptr), -1);

    /* ---- Session/file verbs: honest LP_NOT_LINKED ---- */
    {
        LpSavedAccountProfile out[4];
        int32_t out_count = -1;
        check_status("load valid args not linked",
                     lp_savedaccount_load("/tmp/c341-root", out, 4,
                                          &out_count),
                     LP_NOT_LINKED);
        check_int("load not linked leaves out_count untouched",
                  (int)out_count, -1);
        check_status("load null root",
                     lp_savedaccount_load(nullptr, out, 4, &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("load null out",
                     lp_savedaccount_load("/tmp/c341-root", nullptr, 4,
                                          &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("load null out_count",
                     lp_savedaccount_load("/tmp/c341-root", out, 4,
                                          nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("load negative capacity",
                     lp_savedaccount_load("/tmp/c341-root", out, -1,
                                          &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("upsert valid args not linked",
                     lp_savedaccount_upsert("/tmp/c341-root", &p1, out,
                                            4, &out_count),
                     LP_NOT_LINKED);
        check_status("upsert null root",
                     lp_savedaccount_upsert(nullptr, &p1, out, 4,
                                            &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("upsert null profile",
                     lp_savedaccount_upsert("/tmp/c341-root", nullptr,
                                            out, 4, &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("upsert null out",
                     lp_savedaccount_upsert("/tmp/c341-root", &p1,
                                            nullptr, 4, &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("upsert null out_count",
                     lp_savedaccount_upsert("/tmp/c341-root", &p1, out,
                                            4, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("remove valid args not linked",
                     lp_savedaccount_remove("/tmp/c341-root", "agni",
                                            "Alice Example", out, 4,
                                            &out_count),
                     LP_NOT_LINKED);
        check_status("remove null root",
                     lp_savedaccount_remove(nullptr, "agni",
                                            "Alice Example", out, 4,
                                            &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("remove null grid",
                     lp_savedaccount_remove("/tmp/c341-root", nullptr,
                                            "Alice Example", out, 4,
                                            &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("remove null name",
                     lp_savedaccount_remove("/tmp/c341-root", "agni",
                                            nullptr, out, 4,
                                            &out_count),
                     LP_INVALID_ARGUMENT);
        check_status("remove null out",
                     lp_savedaccount_remove("/tmp/c341-root", "agni",
                                            "Alice Example", nullptr, 4,
                                            &out_count),
                     LP_INVALID_ARGUMENT);
    }

    /* p3 is the older duplicate of p1 — kept as a fixture so the
     * "first wins" dedupe vector above has a same-identity pair. */
    (void)p3;

    std::printf("savedaccounts_harness: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
