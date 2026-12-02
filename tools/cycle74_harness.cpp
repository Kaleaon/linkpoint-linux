/*
 * cycle74_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-74 surface (Dec 2, 2026): SLurl link + coordinate
 * parsing in the login and teleport flows (Android remote main
 * 9fc18230, Merge PR #4), against the labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The parser is PURE, so the stub computes it for real —
 * transcribed function-for-function from SlurlParser.kt
 * (blob f7bc67808c29, SHA-verified). Sections S1–S4 reproduce
 * the trunk's four ToolsTest slurl tests vector-for-vector
 * (blob d32a71d61d18); S5–S10 pin the remaining trunk code
 * paths (web slurl.com hosts, app/worldmap, grid-qualified
 * viewer SLurls, uri: forms, percent/UTF-8 edges, the
 * formatters, the known-grid-key table, the teleport verb and
 * the login composition parse -> to_start_uri -> parse).
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * the live legs are specified in docs/SLURL-PARAMETERS.md.
 *
 * Traps this harness pins (do not "fix" them): parseUrl
 * rejects plain regions — an external link must BE a SLurl;
 * any ':' in a parse() input rejects it (javascript:,
 * mailto:); query/fragment are stripped before the scheme
 * match (the ?next= smuggle is dead); the region regex is
 * ASCII-only (a percent-decoded e-acute fails); app/
 * accepts teleport/worldmap ONLY; hop:// requires a host;
 * 5 segments reject; coords clamp, never reject; 127.6
 * rounds to 128 and 127.5 rounds to 128 (ties toward
 * +infinity, never banker's rounding); z defaults to 30,
 * never 0; a known hop grid switches the GRID, never the
 * login URL; "0x10", "NaN" and "Infinity" are not
 * coordinates (strtod would accept them — the trunk does
 * not); a numeric region name ("128") is legal — digits
 * are \w in the region regex.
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

static int dest_is(const LpSlurlDestination* d, const char* region,
                   int32_t x, int32_t y, int32_t z, const char* host) {
    return std::strcmp(d->region, region) == 0 && d->x == x &&
           d->y == y && d->z == z &&
           std::strcmp(d->grid_host, host) == 0;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

int main() {
    LpSlurlDestination dest{};
    char buf[512];
    char key[32];

    /* --- S1: schemes, encoded names, hop grid hosts (trunk test 1). --- */
    check("S1: secondlife:// region decodes %20",
          lp_slurl_parse("secondlife://Welcome%20Hub/100/200/35",
                         &dest) == 1 &&
              dest_is(&dest, "Welcome Hub", 100, 200, 35, ""));
    check("S1: secondlife:// start uri",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Welcome Hub&100&200&35"));
    check("S1: sl:// legacy scheme decodes apostrophe",
          lp_slurl_parse("sl://St.%20Martin%27s/64/32/28", &dest) == 1 &&
              dest_is(&dest, "St. Martin's", 64, 32, 28, ""));
    check("S1: secondlife:///app/teleport parses",
          lp_slurl_parse(
              "secondlife:///app/teleport/Sandbox%20Cordova/42/88/30",
              &dest) == 1 &&
              dest_is(&dest, "Sandbox Cordova", 42, 88, 30, ""));
    check("S1: maps.secondlife.com web SLurl parses (query stripped)",
          lp_slurl_parse("https://maps.secondlife.com/secondlife/"
                         "Bay%20City%20-%20Morton/128/64/25?title=Bay",
                         &dest) == 1 &&
              dest_is(&dest, "Bay City - Morton", 128, 64, 25, ""));
    check("S1: hop:// carries grid host + port",
          lp_slurl_parse(
              "hop://grid.osgrid.org:8002/Wright%20Plaza/128/128/24",
              &dest) == 1 &&
              dest_is(&dest, "Wright Plaza", 128, 128, 24,
                      "grid.osgrid.org:8002"));
    check("S1: hop host maps to osgrid key",
          lp_slurl_known_grid_key(dest.grid_host, key, sizeof(key)) ==
                  1 &&
              str_is(key, "osgrid"));
    check("S1: hop start uri drops the grid host",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Wright Plaza&128&128&24"));

    /* --- S2: clamps and plain-region fallbacks (trunk test 2). --- */
    check("S2: high coords clamp to 255/255/4095",
          lp_slurl_parse("secondlife://Ahern/300/999/5000", &dest) ==
                  1 &&
              dest_is(&dest, "Ahern", 255, 255, 4095, ""));
    check("S2: clamped start uri",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Ahern&255&255&4095"));
    check("S2: low coords clamp to 0/0/0",
          lp_slurl_parse("Ahern/-15/-1/-200", &dest) == 1 &&
              dest_is(&dest, "Ahern", 0, 0, 0, ""));
    check("S2: low clamped start uri",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Ahern&0&0&0"));
    check("S2: Region/x/y/z coordinate string parses",
          lp_slurl_parse("Welcome%20Hub/90/180/45", &dest) == 1 &&
              dest_is(&dest, "Welcome Hub", 90, 180, 45, ""));
    check("S2: plain region falls back to 128/128/30",
          lp_slurl_parse("  Ahern  ", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S2: plain region start uri",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Ahern&128&128&30"));
    check("S2: parseUrl rejects a plain region",
          lp_slurl_parse_url("Ahern", &dest) == 0);
    check("S2: parseUrl rejects a Region/x/y/z string",
          lp_slurl_parse_url("Ahern/128/128/30", &dest) == 0);

    /* --- S3: non-location links and malformed inputs (trunk test 3). --- */
    check("S3: empty input rejects",
          lp_slurl_parse("", &dest) == 0);
    check("S3: blank input rejects",
          lp_slurl_parse("   ", &dest) == 0);
    check("S3: app/agent is not a location",
          lp_slurl_parse("secondlife:///app/agent/1234/about", &dest) ==
              0);
    check("S3: app/chat is not a location",
          lp_slurl_parse("sl:///app/chat/0/hello", &dest) == 0);
    check("S3: hop:// with no region rejects",
          lp_slurl_parse("hop://grid.osgrid.org:8002/", &dest) == 0);
    check("S3: hop:/// with no host rejects",
          lp_slurl_parse("hop:///Region/128/128/30", &dest) == 0);
    check("S3: wrong web host rejects",
          lp_slurl_parse("https://example.com/secondlife/Ahern/128/"
                         "128/30",
                         &dest) == 0);
    check("S3: ?next= smuggle to the web host rejects",
          lp_slurl_parse("https://evil.example/?next=maps.secondlife."
                         "com/secondlife/Ahern",
                         &dest) == 0);
    check("S3: javascript: rejects",
          lp_slurl_parse("javascript:alert(1)", &dest) == 0);
    check("S3: non-coordinate segment rejects",
          lp_slurl_parse("Ahern/notacoord", &dest) == 0);
    check("S3: five segments reject",
          lp_slurl_parse("Ahern/1/2/3/4", &dest) == 0);
    check("S3: markup rejects",
          lp_slurl_parse("<script>", &dest) == 0);

    /* --- S4: start-uri round trip (trunk test 4). --- */
    check("S4: hop kitely rounds 127.6 to 128, 64.2 to 64",
          lp_slurl_parse("hop://login.kitely.com:8002/Kitely%20"
                         "Welcome%20Center/127.6/64.2",
                         &dest) == 1 &&
              dest_is(&dest, "Kitely Welcome Center", 128, 64, 30,
                      "login.kitely.com:8002"));
    check("S4: kitely host maps to kitely key",
          lp_slurl_known_grid_key(dest.grid_host, key, sizeof(key)) ==
                  1 &&
              str_is(key, "kitely"));
    check("S4: kitely start uri",
          lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Kitely Welcome Center&128&64&30"));
    check("S4: parse(start uri) round-trips (grid host dropped)",
          lp_slurl_parse(buf, &dest) == 1 &&
              dest_is(&dest, "Kitely Welcome Center", 128, 64, 30, ""));

    /* --- S5: remaining trunk code paths (web hosts, worldmap, grid-qualified). --- */
    check("S5: http://slurl.com web SLurl parses",
          lp_slurl_parse("http://slurl.com/secondlife/Ahern/128/128/"
                         "30",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: https://www.slurl.com web SLurl parses",
          lp_slurl_parse("https://www.slurl.com/secondlife/Ahern/128/"
                         "128/30",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: http://maps.secondlife.com web SLurl parses",
          lp_slurl_parse("http://maps.secondlife.com/secondlife/Ahern/"
                         "128/128/30",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: secondlife:///app/worldmap parses",
          lp_slurl_parse("secondlife:///app/worldmap/Ahern/128/128/30",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: grid-qualified viewer SLurl carries the host",
          lp_slurl_parse("secondlife://util.aditi.lindenlab.com/"
                         "secondlife/Ahern/128/128/30",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30,
                      "util.aditi.lindenlab.com"));
    check("S5: aditi host maps to aditi key",
          lp_slurl_known_grid_key(dest.grid_host, key, sizeof(key)) ==
                  1 &&
              str_is(key, "aditi"));
    check("S5: agni host maps to agni key",
          lp_slurl_parse("secondlife://agni.lindenlab.com/secondlife/"
                         "Ahern/128/128/30",
                         &dest) == 1 &&
              lp_slurl_known_grid_key(dest.grid_host, key,
                                      sizeof(key)) == 1 &&
              str_is(key, "agni"));
    check("S5: web SLurl with no coords takes 128/128/30",
          lp_slurl_parse("https://maps.secondlife.com/secondlife/"
                         "Ahern",
                         &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: uri:Region&x&y&z parses",
          lp_slurl_parse("uri:Ahern&128&128&30", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: uri:Region alone takes the defaults",
          lp_slurl_parse("uri:Ahern", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S5: uri: with 2 parts rejects",
          lp_slurl_parse("uri:Ahern&1&2", &dest) == 0);
    check("S5: uri: with 5 parts rejects",
          lp_slurl_parse("uri:Ahern&1&2&3&4", &dest) == 0);

    /* --- S6: percent / UTF-8 / coordinate edges. --- */
    check("S6: truncated % escape rejects",
          lp_slurl_parse("secondlife://Ahern%2", &dest) == 0);
    check("S6: bad hex escape rejects",
          lp_slurl_parse("secondlife://Ahern%ZZ/128/128/30", &dest) ==
              0);
    check("S6: malformed UTF-8 byte rejects",
          lp_slurl_parse("secondlife://Ahern%FF/128/128/30", &dest) ==
              0);
    check("S6: percent-decoded non-ASCII region rejects",
          lp_slurl_parse("secondlife://Caf%C3%A9/128/128/30", &dest) ==
              0);
    check("S6: 127.5 rounds to 128 (tie toward +infinity)",
          lp_slurl_parse("Ahern/127.5/64/30", &dest) == 1 &&
              dest.x == 128);
    check("S6: exponent coordinate parses (1e2 -> 100)",
          lp_slurl_parse("Ahern/1e2/64/30", &dest) == 1 &&
              dest.x == 100);
    check("S6: hex coordinate rejects",
          lp_slurl_parse("Ahern/0x10/64/30", &dest) == 0);
    check("S6: NaN coordinate rejects",
          lp_slurl_parse("Ahern/NaN/64/30", &dest) == 0);
    check("S6: Infinity coordinate rejects",
          lp_slurl_parse("Ahern/Infinity/64/30", &dest) == 0);
    check("S6: numeric region name is legal (region \"128\")",
          lp_slurl_parse("secondlife:///128/128/30", &dest) == 1 &&
              dest_is(&dest, "128", 128, 30, 30, ""));
    check("S6: bare secondlife:// rejects",
          lp_slurl_parse("secondlife://", &dest) == 0);
    check("S6: hop app/teleport carries the host",
          lp_slurl_parse("hop://grid.osgrid.org:8002/app/teleport/"
                         "Wright%20Plaza/128/128/24",
                         &dest) == 1 &&
              dest_is(&dest, "Wright Plaza", 128, 128, 24,
                      "grid.osgrid.org:8002"));
    check("S6: trailing slash is trimmed",
          lp_slurl_parse("secondlife://Ahern/128/128/30/", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S6: surrounding whitespace is trimmed",
          lp_slurl_parse("  secondlife://Ahern/128/128/30  ", &dest) ==
                  1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S6: scheme match is case-insensitive",
          lp_slurl_parse("SECONDLIFE://Ahern/128/128/30", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));
    check("S6: Region/x/y takes z default 30",
          lp_slurl_parse("Ahern/128/128", &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));

    /* --- S7: the formatters. --- */
    check("S7: display label is \"Region (x, y, z)\"",
          lp_slurl_parse("Ahern/128/128/30", &dest) == 1 &&
              lp_slurl_to_display_label(&dest, buf, sizeof(buf)) ==
                  LP_OK &&
              str_is(buf, "Ahern (128, 128, 30)"));
    check("S7: coordinate path is \"Region/x/y/z\"",
          lp_slurl_to_coordinate_path(&dest, buf, sizeof(buf)) ==
                  LP_OK &&
              str_is(buf, "Ahern/128/128/30"));
    check("S7: to_start_uri NULL dest -> LP_INVALID_ARGUMENT",
          lp_slurl_to_start_uri(nullptr, buf, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("S7: to_start_uri NULL out -> LP_INVALID_ARGUMENT",
          lp_slurl_to_start_uri(&dest, nullptr, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    {
        char small[8];
        check("S7: to_start_uri too-small out -> LP_INVALID_ARGUMENT",
              lp_slurl_to_start_uri(&dest, small, sizeof(small)) ==
                  LP_INVALID_ARGUMENT);
    }
    {
        LpSlurlDestination bad = dest;
        bad.x = 256;
        check("S7: to_start_uri x out of range -> LP_INVALID_ARGUMENT",
              lp_slurl_to_start_uri(&bad, buf, sizeof(buf)) ==
                  LP_INVALID_ARGUMENT);
    }
    {
        LpSlurlDestination bad{};
        check("S7: to_start_uri empty region -> LP_INVALID_ARGUMENT",
              lp_slurl_to_start_uri(&bad, buf, sizeof(buf)) ==
                  LP_INVALID_ARGUMENT);
    }
    check("S7: to_display_label NULL dest -> LP_INVALID_ARGUMENT",
          lp_slurl_to_display_label(nullptr, buf, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    {
        LpSlurlDestination bad = dest;
        bad.z = 4096;
        check("S7: to_coordinate_path z out of range -> "
              "LP_INVALID_ARGUMENT",
              lp_slurl_to_coordinate_path(&bad, buf, sizeof(buf)) ==
                  LP_INVALID_ARGUMENT);
    }

    /* --- S8: the known-grid-key table. --- */
    check("S8: osgrid.org -> osgrid",
          lp_slurl_known_grid_key("osgrid.org", key, sizeof(key)) == 1 &&
              str_is(key, "osgrid"));
    check("S8: sub.osgrid.org with port -> osgrid",
          lp_slurl_known_grid_key("grid.osgrid.org:8002", key,
                                  sizeof(key)) == 1 &&
              str_is(key, "osgrid"));
    check("S8: login.kitely.com -> kitely",
          lp_slurl_known_grid_key("login.kitely.com:8002", key,
                                  sizeof(key)) == 1 &&
              str_is(key, "kitely"));
    check("S8: host match is case-insensitive",
          lp_slurl_known_grid_key("KITELY.COM", key, sizeof(key)) == 1 &&
              str_is(key, "kitely"));
    check("S8: aditi host -> aditi",
          lp_slurl_known_grid_key("util.aditi.lindenlab.com", key,
                                  sizeof(key)) == 1 &&
              str_is(key, "aditi"));
    check("S8: agni host -> agni",
          lp_slurl_known_grid_key("sim1234.agni.lindenlab.com", key,
                                  sizeof(key)) == 1 &&
              str_is(key, "agni"));
    check("S8: *.secondlife.com -> agni",
          lp_slurl_known_grid_key("foo.secondlife.com", key,
                                  sizeof(key)) == 1 &&
              str_is(key, "agni"));
    check("S8: unknown host -> 0, key left empty",
          lp_slurl_known_grid_key("example.com", key, sizeof(key)) ==
                  0 &&
              str_is(key, ""));
    check("S8: NULL host -> 0",
          lp_slurl_known_grid_key(nullptr, key, sizeof(key)) == 0);
    check("S8: empty host -> 0",
          lp_slurl_known_grid_key("", key, sizeof(key)) == 0);

    /* --- S9: the teleport verb + NULL handling. --- */
    check("S9: teleport fails honestly vs the stub (LP_NOT_LINKED)",
          lp_slurl_parse("Ahern/128/128/30", &dest) == 1 &&
              lp_slurl_teleport(&dest) == 1);
    check("S9: teleport NULL dest -> non-zero",
          lp_slurl_teleport(nullptr) != 0);
    check("S9: parse NULL input -> -1",
          lp_slurl_parse(nullptr, &dest) == -1);
    check("S9: parse NULL out -> -1",
          lp_slurl_parse("Ahern", nullptr) == -1);
    check("S9: parse_url NULL input -> -1",
          lp_slurl_parse_url(nullptr, &dest) == -1);
    check("S9: parse empty string -> 0 (not -1)",
          lp_slurl_parse("", &dest) == 0);

    /* --- S10: the login composition (parse -> start uri -> parse). --- */
    check("S10: SLurl composes to the LpLoginRequest.start string",
          lp_slurl_parse("secondlife://Ahern/128/128/30", &dest) == 1 &&
              lp_slurl_to_start_uri(&dest, buf, sizeof(buf)) == LP_OK &&
              str_is(buf, "uri:Ahern&128&128&30"));
    check("S10: the composed start uri parses back identically",
          lp_slurl_parse(buf, &dest) == 1 &&
              dest_is(&dest, "Ahern", 128, 128, 30, ""));

    std::printf("cycle74_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
