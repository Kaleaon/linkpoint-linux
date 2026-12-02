/*
 * cycle76_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-76 surface (Dec 2, 2026): self-update —
 * GitHub-release update popup with download + installer
 * hand-off (Android remote main 93fcd098), against the
 * labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The pure helpers are computed for real by the stub,
 * transcribed function-for-function from the trunk blobs:
 * UpdateInfo.kt (4f64b679), UpdateChecker.kt (902a4171),
 * UpdateController.kt (08085c57), UpdateGate.kt (9c8aa898),
 * UpdateInstaller.kt (065dcfb5), UpdateInfoTest.kt
 * (8c882d90) and the update hunks of Prefs.kt (748f2763).
 * Sections U1–U10 pin the pure surface; U11 pins that
 * every session verb fails honestly as LP_NOT_LINKED
 * until the base exports the ABI. Against the real
 * linkpoint-base.so the same binary shape exercises the
 * real surface; the live legs are specified in
 * docs/U76-SELF-UPDATE-PARAMETERS.md.
 *
 * Vectors reproduced from the trunk's UpdateInfoTest:
 * runFromVersion (U1), installedRun (U2), selectApkAsset
 * (U4), isUpdateAvailable (U5), parseReleaseJson incl.
 * the realistic v2.0.0.15 payload (U6), and the
 * Downloading fraction/percent state (U8). The
 * controller/gate/installer halves have no unit test in
 * the trunk; their rules are pinned from the source
 * (throttle U7, state names U9, prefs defaults + the
 * per-platform releases URL U10, session verbs U11).
 *
 * Traps this harness pins (do not "fix" them):
 * runFromVersion trims and strips ONE leading v/V, and
 * "2.0.0.007" is run 7; a bare local versionName "2.0.0"
 * has only 2 dots so installedRun falls back to
 * versionCode - 1000 (15 for code 1015) — a dev build
 * (name "2.0.0", code 1) is run 0; the digest is
 * lower-cased but NOT hex-validated ("sha256:XYZ" ->
 * "xyz"); a blank skipped tag means nothing is skipped
 * and a skip never hides a newer tag; the auto-check
 * throttle is exactly 6 h (now - last >= 21600000 ms,
 * clock skew counts as not-due); the download fraction
 * clamps to 0..1 and is 0 for an unknown total; the
 * size check passes when the API reported no size;
 * there is NO NeedsInstallPermission state on Linux;
 * the releases URL is linkpoint-linux, NEVER Android's;
 * the asset suffix is a PARAMETER — parse/select take
 * it, so the same payload yields an asset for ".apk"
 * and none for ".AppImage".
 */

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

static int float_near(float got, double want, double eps) {
    return std::fabs(static_cast<double>(got) - want) <= eps;
}

static LpReleaseInfo make_release(const char* tag, int32_t run,
                                  int32_t has_run, int32_t has_asset) {
    LpReleaseInfo r;
    std::memset(&r, 0, sizeof(r));
    std::strncpy(r.tag, tag, sizeof(r.tag) - 1);
    r.run = run;
    r.has_run = has_run;
    r.has_asset = has_asset;
    return r;
}

static LpReleaseAsset make_asset(const char* name) {
    LpReleaseAsset a;
    std::memset(&a, 0, sizeof(a));
    std::strncpy(a.name, name, sizeof(a.name) - 1);
    a.size_bytes = 123;
    return a;
}

int main() {
    int32_t v32 = 0;
    int32_t idx = -1;
    int64_t v64 = 0;
    float vf = 0.0f;
    char buf[512];
    char small[16];

    /* ---- U1: runFromVersion (trunk UpdateInfoTest) ------------- */
    std::printf("U1 runFromVersion\n");
    check("v2.0.0.15 -> 15",
          lp_update_run_from_version("v2.0.0.15", &v32) == 1 && v32 == 15);
    check("2.0.0.15 -> 15",
          lp_update_run_from_version("2.0.0.15", &v32) == 1 && v32 == 15);
    check("2.0.0.007 -> 7",
          lp_update_run_from_version("2.0.0.007", &v32) == 1 && v32 == 7);
    check("V2.0.0.15 -> 15",
          lp_update_run_from_version("V2.0.0.15", &v32) == 1 && v32 == 15);
    check("whitespace-trimmed v2.0.0.15 -> 15",
          lp_update_run_from_version("  v2.0.0.15  ", &v32) == 1 && v32 == 15);
    check("null -> no run",
          lp_update_run_from_version(nullptr, &v32) == 0);
    check("empty -> no run",
          lp_update_run_from_version("", &v32) == 0);
    check("\"v\" -> no run",
          lp_update_run_from_version("v", &v32) == 0);
    check("\"garbage\" -> no run",
          lp_update_run_from_version("garbage", &v32) == 0);
    check("v2.0.0.x -> no run",
          lp_update_run_from_version("v2.0.0.x", &v32) == 0);
    check("\"2.0.0.\" -> no run",
          lp_update_run_from_version("2.0.0.", &v32) == 0);
    check("null out -> -1",
          lp_update_run_from_version("v2.0.0.15", nullptr) == -1);

    /* ---- U2: installedRun (trunk UpdateInfoTest) --------------- */
    std::printf("U2 installedRun\n");
    check("CI stamp 2.0.0.15/1015 -> 15",
          lp_update_installed_run("2.0.0.15", 1015, &v32) == 1 && v32 == 15);
    check("CI stamp v2.0.0.11/1011 -> 11",
          lp_update_installed_run("v2.0.0.11", 1011, &v32) == 1 && v32 == 11);
    check("null name falls back to code - 1000",
          lp_update_installed_run(nullptr, 1015, &v32) == 1 && v32 == 15);
    check("unparseable name falls back to code - 1000",
          lp_update_installed_run("unparseable", 1007, &v32) == 1 && v32 == 7);
    check("bare 2.0.0 falls back to code - 1000",
          lp_update_installed_run("2.0.0", 1015, &v32) == 1 && v32 == 15);
    check("dev build 2.0.0/1 -> 0",
          lp_update_installed_run("2.0.0", 1, &v32) == 1 && v32 == 0);
    check("null name code 1 -> 0",
          lp_update_installed_run(nullptr, 1, &v32) == 1 && v32 == 0);
    check("null name code 999 -> 0",
          lp_update_installed_run(nullptr, 999, &v32) == 1 && v32 == 0);
    check("stamped name wins over code 1",
          lp_update_installed_run("2.0.0.15", 1, &v32) == 1 && v32 == 15);
    check("null out -> -1",
          lp_update_installed_run("2.0.0.15", 1015, nullptr) == -1);

    /* ---- U3: digest_from_field --------------------------------- */
    std::printf("U3 digest_from_field\n");
    check("sha256: upper hex lower-cased",
          lp_update_digest_from_field(
              "sha256:8DDE71774E4F1B8825816721DBB5EB2ACA73251A672F90010D48ECD80D880995",
              buf, sizeof(buf)) == 1 &&
          str_is(buf, "8dde71774e4f1b8825816721dbb5eb2aca73251a672f90010d48ecd80d880995"));
    check("sha256:abc123 -> abc123",
          lp_update_digest_from_field("sha256:abc123", buf, sizeof(buf)) == 1 &&
          str_is(buf, "abc123"));
    check("sha256: empty -> 0",
          lp_update_digest_from_field("sha256:", buf, sizeof(buf)) == 0);
    check("sha256: blank -> 0",
          lp_update_digest_from_field("sha256:   ", buf, sizeof(buf)) == 0);
    check("md5: prefix -> 0",
          lp_update_digest_from_field("md5:abc", buf, sizeof(buf)) == 0);
    check("no prefix -> 0",
          lp_update_digest_from_field("abc123", buf, sizeof(buf)) == 0);
    check("sha256:XYZ lower-cased, not hex-validated",
          lp_update_digest_from_field("sha256:XYZ", buf, sizeof(buf)) == 1 &&
          str_is(buf, "xyz"));
    check("null digest -> -1",
          lp_update_digest_from_field(nullptr, buf, sizeof(buf)) == -1);
    check("null out -> -1",
          lp_update_digest_from_field("sha256:abc", nullptr, sizeof(buf)) == -1);

    /* ---- U4: asset suffix match + select ----------------------- */
    std::printf("U4 asset_name_has_suffix + select_asset\n");
    check("Linkpoint.apk ends .apk",
          lp_update_asset_name_has_suffix("Linkpoint.apk", ".apk") == 1);
    check("A.APK ends .apk case-insensitively",
          lp_update_asset_name_has_suffix("A.APK", ".apk") == 1);
    check("notes.txt does not end .apk",
          lp_update_asset_name_has_suffix("notes.txt", ".apk") == 0);
    check("name shorter than suffix -> 0",
          lp_update_asset_name_has_suffix("x", ".apk") == 0);
    check("null name -> -1",
          lp_update_asset_name_has_suffix(nullptr, ".apk") == -1);
    check("empty suffix -> -1",
          lp_update_asset_name_has_suffix("a.apk", "") == -1);
    {
        LpReleaseAsset assets[3];
        assets[0] = make_asset("checksums.txt");
        assets[1] = make_asset("Linkpoint-2.0.0.15.apk");
        assets[2] = make_asset("mapping.zip");
        check("apk selected among other assets",
              lp_update_select_asset(assets, 3, ".apk", &idx) == 1 && idx == 1);
        LpReleaseAsset two[2];
        two[0] = make_asset("A.APK");
        two[1] = make_asset("B.apk");
        check("case-insensitive, first wins",
              lp_update_select_asset(two, 2, ".apk", &idx) == 1 && idx == 0);
        LpReleaseAsset one[1];
        one[0] = make_asset("notes.txt");
        check("no apk asset -> 0",
              lp_update_select_asset(one, 1, ".apk", &idx) == 0);
        check("empty list -> 0",
              lp_update_select_asset(one, 0, ".apk", &idx) == 0);
        LpReleaseAsset lin[3];
        lin[0] = make_asset("Linkpoint-2.0.0.15.apk");
        lin[1] = make_asset("Linkpoint-2.0.0.15.AppImage");
        lin[2] = make_asset("linkpoint_2.0.0.15_amd64.deb");
        check("suffix parameter selects the AppImage",
              lp_update_select_asset(lin, 3, ".AppImage", &idx) == 1 && idx == 1);
        check("null assets with count -> -1",
              lp_update_select_asset(nullptr, 2, ".apk", &idx) == -1);
        check("null out_index -> -1",
              lp_update_select_asset(assets, 3, ".apk", nullptr) == -1);
    }

    /* ---- U5: isUpdateAvailable (trunk UpdateInfoTest) ---------- */
    std::printf("U5 isUpdateAvailable\n");
    {
        LpReleaseInfo newer = make_release("v2.0.0.15", 15, 1, 1);
        LpReleaseInfo older = make_release("v2.0.0.9", 9, 1, 1);
        LpReleaseInfo noapk = make_release("v2.0.0.15", 15, 1, 0);
        LpReleaseInfo norun = make_release("nightly", 0, 0, 1);
        LpReleaseInfo next = make_release("v2.0.0.16", 16, 1, 1);
        check("newer release is an update",
              lp_update_is_available(&newer, 11, "", &v32) == 1 && v32 == 1);
        check("equal release is not an update",
              lp_update_is_available(&newer, 15, "", &v32) == 1 && v32 == 0);
        check("older release is not an update",
              lp_update_is_available(&older, 15, "", &v32) == 1 && v32 == 0);
        check("skipped tag does not pop",
              lp_update_is_available(&newer, 11, "v2.0.0.15", &v32) == 1 && v32 == 0);
        check("a newer tag pops past the skip",
              lp_update_is_available(&next, 11, "v2.0.0.15", &v32) == 1 && v32 == 1);
        check("release without apk is not an update",
              lp_update_is_available(&noapk, 11, "", &v32) == 1 && v32 == 0);
        check("release without run is not an update",
              lp_update_is_available(&norun, 0, "", &v32) == 1 && v32 == 0);
        LpReleaseInfo dev = make_release("v2.0.0.11", 11, 1, 1);
        check("dev build sees every published release",
              lp_update_is_available(&dev, 0, "", &v32) == 1 && v32 == 1);
        check("blank skipped tag means nothing skipped",
              lp_update_is_available(&newer, 11, "   ", &v32) == 1 && v32 == 1);
        check("null release -> -1",
              lp_update_is_available(nullptr, 11, "", &v32) == -1);
        check("null out -> -1",
              lp_update_is_available(&newer, 11, "", nullptr) == -1);
    }

    /* ---- U6: parseReleaseJson (trunk UpdateInfoTest) ------------ */
    std::printf("U6 parseReleaseJson\n");
    const char* kLatest =
        "{"
        "\"url\":\"https://api.github.com/repos/Kaleaon/Linkpoint-Android/releases/246810121\","
        "\"tag_name\":\"v2.0.0.15\","
        "\"name\":\"Linkpoint v2.0.0.15\","
        "\"draft\":false,\"prerelease\":false,"
        "\"assets\":["
        "{\"name\":\"Linkpoint-2.0.0.15.apk\",\"size\":45927654,"
        "\"digest\":\"sha256:8DDE71774E4F1B8825816721DBB5EB2ACA73251A672F90010D48ECD80D880995\","
        "\"browser_download_url\":\"https://github.com/Kaleaon/Linkpoint-Android/releases/download/v2.0.0.15/Linkpoint-2.0.0.15.apk\"},"
        "{\"name\":\"checksums.txt\",\"size\":96,"
        "\"browser_download_url\":\"https://example.invalid/checksums.txt\"}"
        "]}";
    {
        LpReleaseInfo info;
        std::memset(&info, 0, sizeof(info));
        check("realistic payload parses",
              lp_update_parse_release_json(kLatest, ".apk", &info) == 1);
        check("tag v2.0.0.15", str_is(info.tag, "v2.0.0.15"));
        check("name Linkpoint v2.0.0.15",
              info.has_name == 1 && str_is(info.name, "Linkpoint v2.0.0.15"));
        check("run 15", info.has_run == 1 && info.run == 15);
        check("apk name",
              info.has_asset == 1 &&
              str_is(info.asset.name, "Linkpoint-2.0.0.15.apk"));
        check("apk size 45927654", info.asset.size_bytes == 45927654LL);
        check("apk sha256 lower-cased",
              info.asset.has_sha256 == 1 &&
              str_is(info.asset.sha256,
                     "8dde71774e4f1b8825816721dbb5eb2aca73251a672f90010d48ecd80d880995"));
        check("apk download url",
              str_is(info.asset.download_url,
                     "https://github.com/Kaleaon/Linkpoint-Android/releases/download/v2.0.0.15/Linkpoint-2.0.0.15.apk"));
        LpReleaseInfo other;
        std::memset(&other, 0, sizeof(other));
        check("same payload, .AppImage suffix -> no asset",
              lp_update_parse_release_json(kLatest, ".AppImage", &other) == 1 &&
              other.has_asset == 0);
    }
    {
        const char* no_digest =
            "{\"tag_name\":\"v2.0.0.16\",\"name\":null,\"assets\":["
            "{\"name\":\"Linkpoint-2.0.0.16.apk\",\"size\":100,"
            "\"browser_download_url\":\"https://example.invalid/Linkpoint-2.0.0.16.apk\"}]}";
        LpReleaseInfo info;
        std::memset(&info, 0, sizeof(info));
        check("payload without digest parses",
              lp_update_parse_release_json(no_digest, ".apk", &info) == 1);
        check("no-digest run 16", info.has_run == 1 && info.run == 16);
        check("no-digest has null checksum",
              info.has_asset == 1 && info.asset.has_sha256 == 0);
        const char* no_apk =
            "{\"tag_name\":\"v2.0.0.15\",\"name\":\"Linkpoint v2.0.0.15\",\"assets\":["
            "{\"name\":\"checksums.txt\",\"size\":96,"
            "\"browser_download_url\":\"https://example.invalid/checksums.txt\"}]}";
        std::memset(&info, 0, sizeof(info));
        check("payload with no apk parses",
              lp_update_parse_release_json(no_apk, ".apk", &info) == 1);
        check("no-apk release has no asset", info.has_asset == 0);
        check("no-apk release is not an update",
              lp_update_is_available(&info, 0, "", &v32) == 1 && v32 == 0);
    }
    {
        LpReleaseInfo info;
        std::memset(&info, 0, sizeof(info));
        check("malformed: not json",
              lp_update_parse_release_json("not json", ".apk", &info) == 0);
        check("malformed: empty",
              lp_update_parse_release_json("", ".apk", &info) == 0);
        check("malformed: {}",
              lp_update_parse_release_json("{}", ".apk", &info) == 0);
        check("malformed: no tag",
              lp_update_parse_release_json(
                  "{\"name\":\"no tag here\",\"assets\":[]}",
                  ".apk", &info) == 0);
        check("malformed: trailing garbage",
              lp_update_parse_release_json(
                  "{\"tag_name\":\"v2.0.0.15\"} extra", ".apk", &info) == 0);
        const char* blank_name =
            "{\"tag_name\":\"v2.0.0.15\",\"assets\":["
            "{\"name\":\"\",\"browser_download_url\":\"https://example.invalid/x.apk\",\"size\":1},"
            "{\"name\":\"Good.apk\",\"browser_download_url\":\"https://example.invalid/Good.apk\",\"size\":42}]}";
        std::memset(&info, 0, sizeof(info));
        check("blank-name asset skipped, good one selected",
              lp_update_parse_release_json(blank_name, ".apk", &info) == 1 &&
              info.has_asset == 1 && str_is(info.asset.name, "Good.apk") &&
              info.asset.size_bytes == 42);
        const char* no_size =
            "{\"tag_name\":\"v2.0.0.15\",\"assets\":["
            "{\"name\":\"Good.apk\",\"browser_download_url\":\"https://example.invalid/Good.apk\"}]}";
        std::memset(&info, 0, sizeof(info));
        check("absent size reads as -1",
              lp_update_parse_release_json(no_size, ".apk", &info) == 1 &&
              info.asset.size_bytes == -1);
        const char* md5_digest =
            "{\"tag_name\":\"v2.0.0.15\",\"assets\":["
            "{\"name\":\"Good.apk\",\"size\":1,\"digest\":\"md5:deadbeef\","
            "\"browser_download_url\":\"https://example.invalid/Good.apk\"}]}";
        std::memset(&info, 0, sizeof(info));
        check("non-sha256 digest reads as no checksum",
              lp_update_parse_release_json(md5_digest, ".apk", &info) == 1 &&
              info.asset.has_sha256 == 0);
        const char* empty_digest =
            "{\"tag_name\":\"v2.0.0.15\",\"assets\":["
            "{\"name\":\"Good.apk\",\"size\":1,\"digest\":\"sha256:\","
            "\"browser_download_url\":\"https://example.invalid/Good.apk\"}]}";
        std::memset(&info, 0, sizeof(info));
        check("empty sha256: digest reads as no checksum",
              lp_update_parse_release_json(empty_digest, ".apk", &info) == 1 &&
              info.asset.has_sha256 == 0);
        const char* nightly =
            "{\"tag_name\":\"nightly\",\"assets\":[]}";
        std::memset(&info, 0, sizeof(info));
        check("nightly tag parses with no run",
              lp_update_parse_release_json(nightly, ".apk", &info) == 1 &&
              info.has_run == 0);
        const char* upper_apk =
            "{\"tag_name\":\"v2.0.0.15\",\"assets\":["
            "{\"name\":\"Linkpoint-2.0.0.15.APK\",\"size\":7,"
            "\"browser_download_url\":\"https://example.invalid/x.APK\"}]}";
        std::memset(&info, 0, sizeof(info));
        check("uppercase .APK asset selected by .apk suffix",
              lp_update_parse_release_json(upper_apk, ".apk", &info) == 1 &&
              info.has_asset == 1);
        check("null json -> -1",
              lp_update_parse_release_json(nullptr, ".apk", &info) == -1);
        check("empty suffix -> -1",
              lp_update_parse_release_json(kLatest, "", &info) == -1);
    }

    /* ---- U7: auto-check throttle (UpdateController) ------------- */
    std::printf("U7 auto_check_due\n");
    check("interval constant is 6 h",
          LP_UPDATE_AUTO_CHECK_INTERVAL_MS == 21600000LL);
    check("never checked -> due",
          lp_update_auto_check_due(0, 21600000LL, &v32) == 1 && v32 == 1);
    check("5h59m since last check -> not due",
          lp_update_auto_check_due(0, 21599999LL, &v32) == 1 && v32 == 0);
    check("same instant -> not due",
          lp_update_auto_check_due(1000, 1000, &v32) == 1 && v32 == 0);
    check("clock skew (now before last) -> not due",
          lp_update_auto_check_due(21600000LL, 0, &v32) == 1 && v32 == 0);
    check("null out -> -1",
          lp_update_auto_check_due(0, 0, nullptr) == -1);

    /* ---- U8: download fraction/percent + verify_size ----------- */
    std::printf("U8 download_fraction + download_percent + verify_size\n");
    check("fraction 25/200 is 0.125",
          lp_update_download_fraction(25, 200, &vf) == 1 &&
          float_near(vf, 0.125, 1e-6));
    check("percent 25/200 is 12",
          lp_update_download_percent(25, 200, &v32) == 1 && v32 == 12);
    check("unknown total -> fraction 0",
          lp_update_download_fraction(10, -1, &vf) == 1 &&
          float_near(vf, 0.0, 1e-6));
    check("unknown total -> percent 0",
          lp_update_download_percent(10, -1, &v32) == 1 && v32 == 0);
    check("over-total clamps to fraction 1.0",
          lp_update_download_fraction(250, 200, &vf) == 1 &&
          float_near(vf, 1.0, 1e-6));
    check("over-total clamps to percent 100",
          lp_update_download_percent(250, 200, &v32) == 1 && v32 == 100);
    check("negative downloaded clamps to 0",
          lp_update_download_fraction(-5, 100, &vf) == 1 &&
          float_near(vf, 0.0, 1e-6));
    check("zero total -> percent 0",
          lp_update_download_percent(0, 0, &v32) == 1 && v32 == 0);
    check("size matches -> 1",
          lp_update_verify_size(100, 100, &v32) == 1 && v32 == 1);
    check("size short -> 0",
          lp_update_verify_size(99, 100, &v32) == 1 && v32 == 0);
    check("size long -> 0",
          lp_update_verify_size(101, 100, &v32) == 1 && v32 == 0);
    check("unknown expected size always passes",
          lp_update_verify_size(5, -1, &v32) == 1 && v32 == 1);
    check("null fraction out -> -1",
          lp_update_download_fraction(25, 200, nullptr) == -1);
    check("null verify_size out -> -1",
          lp_update_verify_size(100, 100, nullptr) == -1);

    /* ---- U9: UI state names ------------------------------------ */
    std::printf("U9 state_name\n");
    check("Idle", lp_update_state_name(LP_UPDATE_IDLE, buf, sizeof(buf)) == 1 &&
          str_is(buf, "Idle"));
    check("Checking",
          lp_update_state_name(LP_UPDATE_CHECKING, buf, sizeof(buf)) == 1 &&
          str_is(buf, "Checking"));
    check("UpToDate",
          lp_update_state_name(LP_UPDATE_UP_TO_DATE, buf, sizeof(buf)) == 1 &&
          str_is(buf, "UpToDate"));
    check("Available",
          lp_update_state_name(LP_UPDATE_AVAILABLE, buf, sizeof(buf)) == 1 &&
          str_is(buf, "Available"));
    check("Downloading",
          lp_update_state_name(LP_UPDATE_DOWNLOADING, buf, sizeof(buf)) == 1 &&
          str_is(buf, "Downloading"));
    check("Failed",
          lp_update_state_name(LP_UPDATE_FAILED, buf, sizeof(buf)) == 1 &&
          str_is(buf, "Failed"));
    check("no NeedsInstallPermission state (6 -> 0)",
          lp_update_state_name(static_cast<LpUpdateUiState>(6),
                               buf, sizeof(buf)) == 0);
    check("negative state -> 0",
          lp_update_state_name(static_cast<LpUpdateUiState>(-1),
                               buf, sizeof(buf)) == 0);
    check("null out -> 0",
          lp_update_state_name(LP_UPDATE_IDLE, nullptr, sizeof(buf)) == 0);
    (void)small;

    /* ---- U10: prefs defaults + per-platform URL ---------------- */
    std::printf("U10 prefs defaults + latest_url\n");
    check("last check default is 0 (never checked)",
          lp_update_get_last_check_ms(&v64) == 1 && v64 == 0);
    check("skipped tag default is empty",
          lp_update_get_skipped_tag(buf, sizeof(buf)) == 1 && str_is(buf, ""));
    check("null last-check out -> 0",
          lp_update_get_last_check_ms(nullptr) == 0);
    check("latest url is the linkpoint-linux endpoint",
          lp_update_latest_url(buf, sizeof(buf)) == 1 &&
          str_is(buf, LP_UPDATE_LATEST_URL));
    check("latest url names linkpoint-linux, never Android",
          std::strstr(buf, "linkpoint-linux") != nullptr &&
          std::strstr(buf, "Linkpoint-Android") == nullptr);

    /* ---- U11: session verbs fail honestly ---------------------- */
    std::printf("U11 session verbs\n");
    check("set_last_check_ms -> LP_NOT_LINKED",
          lp_update_set_last_check_ms(123456789LL) == LP_NOT_LINKED);
    check("set_skipped_tag -> LP_NOT_LINKED",
          lp_update_set_skipped_tag("v2.0.0.15") == LP_NOT_LINKED);
    check("check_auto -> LP_NOT_LINKED",
          lp_update_check_auto(21600000LL) == LP_NOT_LINKED);
    check("check_manual -> LP_NOT_LINKED",
          lp_update_check_manual() == LP_NOT_LINKED);
    check("download_verify -> LP_NOT_LINKED",
          lp_update_download_verify("/tmp/x.apk", 100, "abcd") == LP_NOT_LINKED);
    check("install_handoff -> LP_NOT_LINKED",
          lp_update_install_handoff("/tmp/x.apk") == LP_NOT_LINKED);

    std::printf("cycle76: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
