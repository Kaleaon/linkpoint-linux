/*
 * modernization_137_harness — non-Qt check of the linkpoint-base
 * C ABI O3 LOGIN SCREEN + G-D1 DIAGNOSTICS DIALOG surface
 * (mirror cycle 137, Dec 4, 2026: linkpoint-pc remote main
 * e044a841, "Modernization 2026-12-04: docked window default
 * + maximised + live resize (O2 complete), O3 login (pack
 * geometry, LOGIN 4010 title, saved profiles, Aditi/Kitely
 * chips, fullscreen-capable), Diagnostics header dialog
 * (G-D1)", committed 2026-12-04T16:29:13Z, parent 5f6bfc83;
 * AppConfig.kt +70/-7, Main.kt +297/-23, SelfTest.kt +143/-8,
 * PcDockedWindow.kt +17/-0). The pure profile decisions
 * (sanitize / label / upsert / remove / picker chips /
 * column cap / start validity) and the pure diagnostics
 * line builder are computed by the stub FOR REAL and are
 * checked against the trunk's SelfTest vectors V-O3-1..V-O3-7
 * + the modernization diagnostics vectors, transcribed
 * number-for-number below. The live Qt widgets (profile
 * dropdown, grid picker, Diagnostics QDialog) are shell-side;
 * the vectors check the decisions they must follow. The real
 * .so must reproduce the same numbers; these vectors are its
 * conformance suite. No Qt 6 build.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * a saved profile NEVER carries a password — the schema has
 * no credential field by construction; an unknown grid key
 * loads as Agni (fail-open, never a throw); a blank name
 * drops the entry and never saves; the custom grid is NOT a
 * picker chip (it is its own "+ CUSTOM" row); a SLurl host's
 * known grid key switches the picker exactly when it has a
 * picker index (aditi/kitely switch now — the old "no
 * kitely/aditi entry" behaviour is gone); a plain region name
 * or Region/x/y/z is NOT a valid start (only "last" /
 * "home" / a parseable "uri:..." is); the form column caps
 * at 480 dp and takes the full width when narrower; the
 * diagnostics dialog names simulator statistics NOT
 * CONNECTED rather than estimating them; the Linux log line
 * carries NO rotation claim (the PC's "rotates at 1 MiB" is
 * an AppLog property — G-D1-1); the Linux renderer line is
 * Filament on Vulkan, never the PC's LWJGL bridge line.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int streq(const char* a, const char* b) {
    return a != nullptr && b != nullptr && std::strcmp(a, b) == 0;
}

static int contains(const char* haystack, const char* needle) {
    return haystack != nullptr && needle != nullptr &&
           std::strstr(haystack, needle) != nullptr;
}

/* One diagnostics summary line into a fixed buffer. */
static int diag_line(int index, const LpDiagnosticsSummaryInput* in,
                     char* out, size_t out_len) {
    return lp_diagnostics_summary_line(index, in, out, out_len);
}

int main() {
    std::printf("modernization_137_harness: O3 login profiles + "
                "grid chips + G-D1 diagnostics dialog vs stub\n");
    int modRun = 0;

    /* ---- V-O3-1: title + pack geometry usable ---- */
    modRun++;
    {
        LpPackGeometry g;
        int ok = streq(LP_LOGIN_SCREEN_TITLE, "LOGIN · 4010");
        ok = ok && lp_layout_geometry("polished", &g) == LP_OK &&
             g.panel_gap_dp > 0;
        ok = ok && lp_layout_geometry("terminal", &g) == LP_OK &&
             g.panel_gap_dp > 0;
        ok = ok && lp_layout_geometry("lcars", &g) == LP_OK &&
             g.panel_gap_dp > 0;
        check("V-O3-1 title is LOGIN · 4010 and every pack geometry "
              "record is usable (positive gaps)",
              ok);
    }

    /* ---- V-O3-2: default login window size ---- */
    modRun++;
    check("V-O3-2 the login window's default open is centred 460x430",
          LP_LOGIN_WINDOW_DEFAULT_WIDTH_DP == 460 &&
              LP_LOGIN_WINDOW_DEFAULT_HEIGHT_DP == 430);

    /* ---- V-O3-3: profiles round-trip ---- */
    modRun++;
    {
        LpLoginProfile a;
        std::memset(&a, 0, sizeof(a));
        std::strncpy(a.name, "Ruth Resident", sizeof(a.name) - 1);
        std::strncpy(a.grid_key, "agni", sizeof(a.grid_key) - 1);
        std::strncpy(a.start, "last", sizeof(a.start) - 1);
        LpLoginProfile b;
        std::memset(&b, 0, sizeof(b));
        std::strncpy(b.name, "Test Resident", sizeof(b.name) - 1);
        std::strncpy(b.grid_key, "custom", sizeof(b.grid_key) - 1);
        std::strncpy(b.custom_url, "http://127.0.0.1:9000/",
                     sizeof(b.custom_url) - 1);
        std::strncpy(b.start, "uri:Ahern&10&20&30",
                     sizeof(b.start) - 1);
        LpLoginProfile sa, sb;
        LpStatus st = lp_login_profile_sanitize(&a, &sa);
        check("V-O3-3 sanitize keeps a plain Agni profile",
              st == LP_OK && streq(sa.name, "Ruth Resident") &&
                  streq(sa.grid_key, "agni") && streq(sa.start, "last"));
        st = lp_login_profile_sanitize(&b, &sb);
        check("V-O3-3 sanitize keeps a custom-grid profile with a "
              "custom start",
              st == LP_OK && streq(sb.name, "Test Resident") &&
                  streq(sb.grid_key, "custom") &&
                  streq(sb.custom_url, "http://127.0.0.1:9000/") &&
                  streq(sb.start, "uri:Ahern&10&20&30"));
        LpLoginProfile list[4];
        size_t count = 0;
        st = lp_login_profiles_upsert(nullptr, 0, &sa, list, 4, &count);
        check("V-O3-3 upsert with a NULL list is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_login_profiles_upsert(list, 0, &sa, list, 4, &count);
        /* The call above used list as both in and out with count
         * 0 — the copy is a no-op, so the upsert is well-defined. */
        check("V-O3-3 upsert appends the first profile",
              st == LP_OK && count == 1);
        st = lp_login_profiles_upsert(list, count, &sb, list, 4, &count);
        check("V-O3-3 upsert appends the second profile",
              st == LP_OK && count == 2);
        char label[256];
        check("V-O3-3 the first label is \"Ruth Resident (agni)\"",
              lp_login_profile_label(&list[0], label, sizeof(label)) ==
                      LP_OK &&
                  streq(label, "Ruth Resident (agni)"));
        check("V-O3-3 the second label is \"Test Resident (custom)\"",
              lp_login_profile_label(&list[1], label, sizeof(label)) ==
                      LP_OK &&
                  streq(label, "Test Resident (custom)"));
        LpLoginProfile kept[4];
        size_t kept_count = 0;
        st = lp_login_profiles_remove(list, count, "Ruth Resident",
                                      "agni", kept, 4, &kept_count);
        check("V-O3-3 remove deletes exactly the match",
              st == LP_OK && kept_count == 1 &&
                  streq(kept[0].name, "Test Resident") &&
                  streq(kept[0].grid_key, "custom"));
    }

    /* ---- V-O3-4: fail-open profiles ---- */
    modRun++;
    {
        LpLoginProfile odd;
        std::memset(&odd, 0, sizeof(odd));
        std::strncpy(odd.name, "Odd Resident", sizeof(odd.name) - 1);
        std::strncpy(odd.grid_key, "nowhere",
                     sizeof(odd.grid_key) - 1);
        std::strncpy(odd.start, "uri:Bad Region!&1&2",
                     sizeof(odd.start) - 1);
        LpLoginProfile out;
        LpStatus st = lp_login_profile_sanitize(&odd, &out);
        check("V-O3-4 fail-open: unknown grid loads as agni, bad "
              "start as last",
              st == LP_OK && streq(out.grid_key, "agni") &&
                  streq(out.start, "last"));
        LpLoginProfile blank;
        std::memset(&blank, 0, sizeof(blank));
        std::strncpy(blank.name, "  ", sizeof(blank.name) - 1);
        std::strncpy(blank.grid_key, "agni", sizeof(blank.grid_key) - 1);
        check("V-O3-4 fail-open: a blank name drops the entry",
              lp_login_profile_sanitize(&blank, &out) ==
                  LP_INVALID_ARGUMENT);
        check("V-O3-4 fail-open: the load count clamps 65 to 64, "
              "-5 to 0, 3 stays 3",
              lp_login_profiles_load_count(65) == 64 &&
                  lp_login_profiles_load_count(-5) == 0 &&
                  lp_login_profiles_load_count(3) == 3 &&
                  lp_login_profiles_load_count(0) == 0);
        check("V-O3-4 fail-open: sanitize of a NULL profile is "
              "LP_INVALID_ARGUMENT",
              lp_login_profile_sanitize(nullptr, &out) ==
                      LP_INVALID_ARGUMENT &&
                  lp_login_profile_sanitize(&odd, nullptr) ==
                      LP_INVALID_ARGUMENT);
    }

    /* ---- V-O3-5: upsert / remove rules ---- */
    modRun++;
    {
        LpLoginProfile base[4];
        size_t count = 0;
        LpLoginProfile a;
        std::memset(&a, 0, sizeof(a));
        std::strncpy(a.name, "A Resident", sizeof(a.name) - 1);
        std::strncpy(a.grid_key, "agni", sizeof(a.grid_key) - 1);
        std::strncpy(a.start, "last", sizeof(a.start) - 1);
        LpStatus st =
            lp_login_profiles_upsert(base, 0, &a, base, 4, &count);
        check("V-O3-5 upsert starts the list", st == LP_OK && count == 1);
        LpLoginProfile a_home = a;
        std::strncpy(a_home.start, "home", sizeof(a_home.start) - 1);
        st = lp_login_profiles_upsert(base, count, &a_home, base, 4,
                                      &count);
        check("V-O3-5 upsert replaces same name+grid in place",
              st == LP_OK && count == 1 &&
                  streq(base[0].start, "home"));
        LpLoginProfile b;
        std::memset(&b, 0, sizeof(b));
        std::strncpy(b.name, "B Resident", sizeof(b.name) - 1);
        std::strncpy(b.grid_key, "osgrid", sizeof(b.grid_key) - 1);
        st = lp_login_profiles_upsert(base, count, &b, base, 4, &count);
        check("V-O3-5 upsert appends a new name+grid",
              st == LP_OK && count == 2);
        LpLoginProfile kept[4];
        size_t kept_count = 0;
        st = lp_login_profiles_remove(base, count, "A Resident", "agni",
                                      kept, 4, &kept_count);
        check("V-O3-5 remove deletes exactly the match",
              st == LP_OK && kept_count == 1 &&
                  streq(kept[0].name, "B Resident") &&
                  streq(kept[0].grid_key, "osgrid"));
        LpLoginProfile blank;
        std::memset(&blank, 0, sizeof(blank));
        std::strncpy(blank.name, " ", sizeof(blank.name) - 1);
        std::strncpy(blank.grid_key, "agni", sizeof(blank.grid_key) - 1);
        size_t before = count;
        st = lp_login_profiles_upsert(base, count, &blank, base, 4,
                                      &count);
        check("V-O3-5 a blank name never saves (list unchanged)",
              st == LP_OK && count == before);
        LpLoginProfile tiny[1];
        size_t tiny_count = 0;
        st = lp_login_profiles_upsert(tiny, 0, &a, tiny, 1, &tiny_count);
        check("V-O3-5 upsert into a 1-slot buffer appends once",
              st == LP_OK && tiny_count == 1);
        st = lp_login_profiles_upsert(tiny, tiny_count, &b, tiny, 1,
                                      &tiny_count);
        check("V-O3-5 upsert past the buffer is LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
    }

    /* ---- V-O3-6: grid chips ---- */
    modRun++;
    {
        char key[16];
        check("V-O3-6 the picker has 5 chips",
              lp_login_picker_grid_count() == 5);
        int order_ok =
            lp_login_picker_grid_key(0, key, sizeof(key)) == LP_OK &&
            streq(key, "agni");
        order_ok = order_ok &&
                   lp_login_picker_grid_key(1, key, sizeof(key)) ==
                       LP_OK &&
                   streq(key, "aditi");
        order_ok = order_ok &&
                   lp_login_picker_grid_key(2, key, sizeof(key)) ==
                       LP_OK &&
                   streq(key, "osgrid");
        order_ok = order_ok &&
                   lp_login_picker_grid_key(3, key, sizeof(key)) ==
                       LP_OK &&
                   streq(key, "kitely");
        order_ok = order_ok &&
                   lp_login_picker_grid_key(4, key, sizeof(key)) ==
                       LP_OK &&
                   streq(key, "local");
        check("V-O3-6 picker order is Agni/Aditi/OSgrid/Kitely/Local",
              order_ok);
        check("V-O3-6 picker indices: agni 0, aditi 1, osgrid 2, "
              "kitely 3, local 4",
              lp_login_picker_grid_index("agni") == 0 &&
                  lp_login_picker_grid_index("aditi") == 1 &&
                  lp_login_picker_grid_index("osgrid") == 2 &&
                  lp_login_picker_grid_index("kitely") == 3 &&
                  lp_login_picker_grid_index("local") == 4);
        check("V-O3-6 custom has no picker index (its own row); "
              "unknown keys never switch",
              lp_login_picker_grid_index("custom") == -1 &&
                  lp_login_picker_grid_index("nowhere") == -1 &&
                  lp_login_picker_grid_index(nullptr) == -1);
        check("V-O3-6 picker key out of range is LP_INVALID_ARGUMENT",
              lp_login_picker_grid_key(5, key, sizeof(key)) ==
                      LP_INVALID_ARGUMENT &&
                  lp_login_picker_grid_key(-1, key, sizeof(key)) ==
                      LP_INVALID_ARGUMENT);
        /* SelfTest c74, updated by e044a841: a kitely/aditi hop
         * SLurl switches the picker — the known grid key has a
         * picker index now. */
        LpSlurlDestination dest;
        int switched = 0;
        /* NOTE: lp_slurl_parse returns 1 on a match, not LP_OK. */
        if (lp_slurl_parse("hop://login.kitely.com:8002/Kitely%20"
                           "Welcome%20Center/128/128/20",
                           &dest) == 1) {
            char gkey[16];
            if (lp_slurl_known_grid_key(dest.grid_host, gkey,
                                        sizeof(gkey)) == 1) {
                switched = lp_login_picker_grid_index(gkey);
            }
        }
        check("V-O3-6 c74: a kitely hop SLurl switches the picker "
              "to kitely",
              switched == 3);
        switched = -1;
        if (lp_slurl_parse("secondlife://util.aditi.lindenlab.com/"
                           "secondlife/Ahern/128/128/30",
                           &dest) == 1) {
            char gkey[16];
            if (lp_slurl_known_grid_key(dest.grid_host, gkey,
                                        sizeof(gkey)) == 1) {
                switched = lp_login_picker_grid_index(gkey);
            }
        }
        check("V-O3-6 c74: an aditi SLurl switches the picker to "
              "aditi",
              switched == 1);
        switched = -1;
        if (lp_slurl_parse("hop://example.com/Nowhere/128/128/30",
                           &dest) == 1) {
            char gkey[16];
            if (lp_slurl_known_grid_key(dest.grid_host, gkey,
                                        sizeof(gkey)) == 1) {
                switched = lp_login_picker_grid_index(gkey);
            }
        }
        check("V-O3-6 c74: an unknown host never switches the picker",
              switched == -1);
    }

    /* ---- V-O3-7: fullscreen-capable column cap ---- */
    modRun++;
    check("V-O3-7 the form column caps at 480 at maximised widths "
          "and takes full width when narrower",
          lp_login_form_column_width(1920) == 480 &&
              lp_login_form_column_width(460) == 460 &&
              lp_login_form_column_width(320) == 320 &&
              lp_login_form_column_width(-5) == 0 &&
              lp_login_form_column_width(0) == 0 &&
              lp_login_form_column_width(480) == 480);

    /* ---- V-O3-8: start validity + label shape ---- */
    modRun++;
    {
        check("V-O3-8 start validity: last/home/uri parse; plain "
              "region and Region/x/y/z do not",
              lp_login_start_valid("last") == 1 &&
                  lp_login_start_valid("home") == 1 &&
                  lp_login_start_valid("uri:Ahern&10&20&30") == 1 &&
                  lp_login_start_valid("Ahern") == 0 &&
                  lp_login_start_valid("Ahern/10/20/30") == 0 &&
                  lp_login_start_valid(nullptr) == 0 &&
                  lp_login_start_valid("") == 0);
        LpLoginProfile p;
        std::memset(&p, 0, sizeof(p));
        std::strncpy(p.name, "  Padded Resident  ", sizeof(p.name) - 1);
        std::strncpy(p.grid_key, "kitely", sizeof(p.grid_key) - 1);
        LpLoginProfile out;
        LpStatus st = lp_login_profile_sanitize(&p, &out);
        char label[256];
        check("V-O3-8 sanitize trims the name; the label is "
              "\"name (gridKey)\"",
              st == LP_OK && streq(out.name, "Padded Resident") &&
                  lp_login_profile_label(&out, label, sizeof(label)) ==
                          LP_OK &&
                  streq(label, "Padded Resident (kitely)"));
        check("V-O3-8 a short label buffer is LP_INVALID_ARGUMENT",
              lp_login_profile_label(&out, label, 5) ==
                  LP_INVALID_ARGUMENT);
        check("V-O3-8 a NULL label profile is LP_INVALID_ARGUMENT",
              lp_login_profile_label(nullptr, label, sizeof(label)) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- V-D1-1: diagnostics lines carry the real values ---- */
    modRun++;
    {
        LpDiagnosticsSummaryInput in;
        std::memset(&in, 0, sizeof(in));
        std::strncpy(in.version, "9.9.9", sizeof(in.version) - 1);
        std::strncpy(in.grid_key, "agni", sizeof(in.grid_key) - 1);
        std::strncpy(in.region_name, "Ahern", sizeof(in.region_name) - 1);
        in.pending_reports = 2;
        in.pending_crashes = 1;
        in.cache_limit_mb = 2048;
        std::strncpy(in.log_file_name, "linkpoint-linux.log",
                     sizeof(in.log_file_name) - 1);
        in.log_bytes = 12345;
        char line[512];
        check("V-D1-1 the summary has 8 lines",
              lp_diagnostics_summary_line_count() == 8 &&
                  LP_DIAGNOSTICS_SUMMARY_LINE_COUNT == 8);
        int ok = diag_line(0, &in, line, sizeof(line)) == LP_OK &&
                 contains(line, "v9.9.9") &&
                 contains(line, "Linkpoint Linux") &&
                 contains(line, "Diagnostics · 5020");
        check("V-D1-1 line 0 names the Linux shell, version and "
              "screen code",
              ok);
        check("V-D1-1 line 1 is the grid",
              diag_line(1, &in, line, sizeof(line)) == LP_OK &&
                  streq(line, "Grid: agni"));
        check("V-D1-1 line 2 is the region",
              diag_line(2, &in, line, sizeof(line)) == LP_OK &&
                  streq(line, "Region: Ahern"));
        check("V-D1-1 line 3 is the report queue",
              diag_line(3, &in, line, sizeof(line)) == LP_OK &&
                  streq(line,
                        "Queued bug reports: 2 (crash reports: 1)"));
        check("V-D1-1 line 4 is the cache limit",
              diag_line(4, &in, line, sizeof(line)) == LP_OK &&
                  streq(line, "Asset cache limit: 2048 MB"));
        check("V-D1-1 line 5 is the log file without a rotation "
              "claim",
              diag_line(5, &in, line, sizeof(line)) == LP_OK &&
                  streq(line,
                        "Log file: linkpoint-linux.log (12345 bytes)") &&
                  !contains(line, "rotates"));
        ok = diag_line(6, &in, line, sizeof(line)) == LP_OK &&
             contains(line, "NOT CONNECTED") &&
             !contains(line, "ping:");
        check("V-D1-1 line 6 is the honest NOT CONNECTED SimStats "
              "line (never an estimate)",
              ok);
        check("V-D1-1 line 7 is the Filament/Vulkan Linux renderer "
              "line",
              diag_line(7, &in, line, sizeof(line)) == LP_OK &&
                  streq(line,
                        "3D renderer: Filament on Vulkan (native "
                        "shell).") &&
                  !contains(line, "LWJGL"));
    }

    /* ---- V-D1-2: an unconnected region is named honestly ---- */
    modRun++;
    {
        LpDiagnosticsSummaryInput in;
        std::memset(&in, 0, sizeof(in));
        std::strncpy(in.version, "1", sizeof(in.version) - 1);
        std::strncpy(in.grid_key, "local", sizeof(in.grid_key) - 1);
        std::strncpy(in.log_file_name, "x.log",
                     sizeof(in.log_file_name) - 1);
        char line[512];
        check("V-D1-2 an unconnected region reads \"Region: not "
              "connected\"",
              diag_line(2, &in, line, sizeof(line)) == LP_OK &&
                  streq(line, "Region: not connected"));
        check("V-D1-2 the dialog title is \"Diagnostics\"",
              streq(LP_DIAGNOSTICS_DIALOG_TITLE, "Diagnostics") &&
                  streq(LP_DIAGNOSTICS_DIALOG_CODE, "5020"));
    }

    /* ---- V-D1-3: line-index guards ---- */
    modRun++;
    {
        LpDiagnosticsSummaryInput in;
        std::memset(&in, 0, sizeof(in));
        char line[512];
        check("V-D1-3 an out-of-range line index is "
              "LP_INVALID_ARGUMENT",
              diag_line(8, &in, line, sizeof(line)) ==
                      LP_INVALID_ARGUMENT &&
                  diag_line(-1, &in, line, sizeof(line)) ==
                      LP_INVALID_ARGUMENT);
        check("V-D1-3 a NULL input is LP_INVALID_ARGUMENT",
              diag_line(0, nullptr, line, sizeof(line)) ==
                  LP_INVALID_ARGUMENT);
        check("V-D1-3 a short buffer is LP_INVALID_ARGUMENT",
              diag_line(0, &in, line, 5) == LP_INVALID_ARGUMENT);
    }

    /* ---- V-O3/D1-meta: the whole vector set ran ---- */
    check("V-O3/D1-meta all 11 modernization vectors ran",
          modRun == 11);

    std::printf("modernization_137_harness: %d check(s), %d failure(s)\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
