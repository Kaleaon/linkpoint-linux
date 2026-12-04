/*
 * o7a_slice1_harness — non-Qt check of the linkpoint-base C ABI
 * O7-A SLICE 1 surface (mirror cycle 138, Dec 4, 2026:
 * linkpoint-pc remote main be19cf5b, "Modernization pass 2:
 * O7-a slice 1 (TOGGLE_HUD rename + alias, atomic layout
 * save, saved viewport), ...", local twin c257520 in
 * pc-seed; PcLayoutModel.kt +14, GamepadMapping.kt +6,
 * PcDockedWindow.kt viewport/resize hunks, Main.kt
 * layout-save/viewport hunks, SelfTest.kt
 * runO7ZenPersistenceChecks, 4 vectors). ONLY slice 1 is
 * mirrored here — the other six bundle slices (chat
 * modernisation, inventory favourites, minimap, adaptive
 * quality, font scaling, O4 panels) are queued for later
 * cycles, and the Main.kt frame-wiring half of O7-a lands
 * as slice 2. The vectors below transcribe the PC's
 * runO7ZenPersistenceChecks (V-O7-7 atomic save, V-O7-8
 * saved viewport, V-O7-11 rename, V-O7-12 quit-in-Zen)
 * plus the Linux window-geometry half of the saved
 * viewport (position/size/maximised, XDG). The pure
 * helpers are computed by the stub FOR REAL; the file
 * verb (lp_layout_save_atomic) is a local filesystem
 * operation and runs for real too. The real .so must
 * reproduce the same numbers; these vectors are its
 * conformance suite.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * the serialised name is TOGGLE_HUD, never
 * TOGGLE_ZEN_HUD, but the old name still parses as an
 * alias (both k. and g. lines); the Ctrl+Alt+H chord and
 * the gamepad SELECT (109) binding are unchanged by the
 * rename; the atomic save writes a temp file in the SAME
 * directory and renames it over the target — no temp
 * remains after a successful save, and a failed save
 * leaves the previous file byte-identical; the saved
 * viewport keys are additive and the schema stays v1, so
 * files written before O7 load exactly as today
 * (fail-open to the live viewport); the maximised open
 * the PC defaults to in docked mode is a default, not
 * stored state (cycle 137), while the window-geometry
 * maximised flag IS stored; AppConfig adaptiveQuality
 * is NOT part of this slice.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <dirent.h>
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

static LpViewport vp(int w, int h) {
    LpViewport v;
    v.width_px = w;
    v.height_px = h;
    return v;
}

static LpLayoutState* make_state(const char* pack, int w, int h) {
    LpLayoutState* state = nullptr;
    LpStatus st = lp_layout_default_state(pack, vp(w, h), &state);
    check("default_state returns LP_OK", st == LP_OK);
    return state;
}

static LpPanelState panel(LpLayoutState* state, const char* id) {
    LpPanelState out;
    std::memset(&out, 0, sizeof(out));
    LpStatus st = lp_layout_panel_state(state, id, &out);
    check("panel_state returns LP_OK", st == LP_OK);
    return out;
}

static std::string to_props(LpLayoutState* state) {
    char buf[65536];
    size_t len = 0;
    LpStatus st = lp_layout_to_properties(state, buf, sizeof(buf), &len);
    check("to_properties returns LP_OK", st == LP_OK);
    return std::string(buf);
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

static int dir_has_temp(const char* dir, const char* prefix) {
    DIR* d = opendir(dir);
    if (d == nullptr) return -1;
    struct dirent* e;
    int found = 0;
    size_t plen = std::strlen(prefix);
    while ((e = readdir(d)) != nullptr) {
        if (std::strncmp(e->d_name, prefix, plen) == 0) found = 1;
    }
    closedir(d);
    return found;
}

static const char* kPacks[6] = {"polished", "terminal", "lcars",
                                "metro", "rule_rail", "press"};

int main() {
    int o7Run = 0;
    /* V-O7-7: atomic save (D-O7-9). */
    {
        o7Run++;
        char dirpat[256];
        std::snprintf(dirpat, sizeof(dirpat), "/tmp/o7a-%ld",
                      static_cast<long>(::getpid()));
        check("temp dir creates", ::mkdir(dirpat, 0700) == 0);
        std::string file = std::string(dirpat) + "/layout.properties";
        std::string text;
        int roundTripped = 1;
        for (int i = 0; i < 6; i++) {
            LpLayoutState* s = make_state(kPacks[i], 1920, 1080);
            if (s == nullptr) { roundTripped = 0; continue; }
            char merged[65536];
            size_t mlen = 0;
            LpStatus st = lp_layout_merge_save_properties(
                text.empty() ? nullptr : text.c_str(), s,
                merged, sizeof(merged), &mlen);
            if (st != LP_OK) roundTripped = 0;
            text = merged;
            lp_layout_destroy(s);
        }
        check("V-O7-7 atomic save: six packs merge-saved into one text",
              !text.empty());
        LpStatus st = lp_layout_save_atomic(file.c_str(), text.c_str());
        check("V-O7-7 atomic save: save returns LP_OK", st == LP_OK);
        check("V-O7-7 atomic save: no temp file remains after success",
              dir_has_temp(dirpat, "layout.properties.tmp-") == 0);
        std::string back = read_file(file.c_str());
        check("V-O7-7 atomic save: file content is the saved text",
              back == text);
        for (int i = 0; i < 6; i++) {
            LpLayoutState* saved = make_state(kPacks[i], 1920, 1080);
            LpLayoutState* loaded = nullptr;
            LpStatus lst = lp_layout_from_properties_for_pack(
                back.c_str(), kPacks[i], vp(1920, 1080), "ink", &loaded);
            if (lst != LP_OK || loaded == nullptr || saved == nullptr) {
                roundTripped = 0;
            } else {
                roundTripped = roundTripped &&
                    (to_props(loaded) == to_props(saved));
            }
            if (loaded != nullptr) lp_layout_destroy(loaded);
            if (saved != nullptr) lp_layout_destroy(saved);
        }
        check("V-O7-7 atomic save: save -> load round-trips all six "
              "packs' states (merge-save regression)",
              roundTripped);
        /* Failed save: the target's parent is a regular file, so
         * no temp file can be created there — and the previous
         * file survives byte-identical. */
        std::string badParent = std::string(dirpat) + "/blocker";
        {
            std::FILE* bf = std::fopen(badParent.c_str(), "w");
            std::fputs("not a directory", bf);
            std::fclose(bf);
        }
        std::string badFile = badParent + "/layout.properties";
        LpStatus bad = lp_layout_save_atomic(badFile.c_str(), text.c_str());
        check("V-O7-7 atomic save: failed save returns non-OK",
              bad != LP_OK);
        check("V-O7-7 atomic save: failed save leaves no temp behind",
              dir_has_temp(dirpat, "layout.properties.tmp-") == 0);
        check("V-O7-7 atomic save: NULL path/text is LP_INVALID_ARGUMENT",
              lp_layout_save_atomic(nullptr, text.c_str()) ==
                      LP_INVALID_ARGUMENT &&
                  lp_layout_save_atomic(file.c_str(), nullptr) ==
                      LP_INVALID_ARGUMENT);
        /* Failed save must not touch an existing good file. */
        std::string before = read_file(file.c_str());
        LpStatus bad2 = lp_layout_save_atomic(badFile.c_str(),
                                              "garbage\n");
        check("V-O7-7 atomic save: failed save leaves the previous "
              "file byte-identical",
              bad2 != LP_OK && read_file(file.c_str()) == before);
        std::string rm = std::string("rm -rf ") + dirpat;
        (void)std::system(rm.c_str());
    }

    /* V-O7-8: saved viewport (D-O7-8). */
    {
        o7Run++;
        LpLayoutState* s = make_state("polished", 1600, 900);
        LpRect want;
        want.x_dp = 100; want.y_dp = 100;
        want.width_dp = 1200; want.height_dp = 600;
        LpStatus fst = lp_layout_float_panel(s, "teleport", want);
        check("V-O7-8 saved viewport: float teleport to 1200 wide",
              fst == LP_OK);
        std::string props = to_props(s);
        check("V-O7-8 saved viewport: properties carry the saved "
              "viewport keys",
              props.find("layout.viewportWidthDp=1600") != std::string::npos &&
                  props.find("layout.viewportHeightDp=900") !=
                      std::string::npos);
        LpViewport savedVp;
        LpStatus vst = lp_layout_saved_viewport(props.c_str(), vp(880, 560),
                                                &savedVp);
        check("V-O7-8 saved viewport: saved viewport resolves 1600x900",
              vst == LP_OK && savedVp.width_px == 1600 &&
                  savedVp.height_px == 900);
        LpLayoutState* loaded = nullptr;
        LpStatus lst = lp_layout_from_properties_for_pack(
            props.c_str(), "polished", savedVp, "ink", &loaded);
        check("V-O7-8 saved viewport: load at the saved viewport "
              "keeps a stored 1200-wide float rect (not clamped to 880)",
              lst == LP_OK && loaded != nullptr &&
                  panel(loaded, "teleport").float_rect.width_dp == 1200);
        if (loaded != nullptr) lp_layout_destroy(loaded);
        /* Fail-open half: strip the viewport keys — the load must
         * fall back to the live viewport, exactly as pre-O7 files
         * load. */
        std::string old = props;
        size_t p1 = old.find("layout.viewportWidthDp=1600\n");
        if (p1 != std::string::npos) old.erase(p1, 27);
        size_t p2 = old.find("layout.viewportHeightDp=900\n");
        if (p2 != std::string::npos) old.erase(p2, 27);
        check("V-O7-8 saved viewport: keys stripped (fail-open setup)",
              old.find("layout.viewportWidthDp") == std::string::npos &&
                  old.find("layout.viewportHeightDp") == std::string::npos);
        LpViewport liveVp;
        vst = lp_layout_saved_viewport(old.c_str(), vp(880, 560), &liveVp);
        check("V-O7-8 saved viewport: no keys -> the live viewport",
              vst == LP_OK && liveVp.width_px == 880 &&
                  liveVp.height_px == 560);
        LpLayoutState* loadedOld = nullptr;
        lst = lp_layout_from_properties_for_pack(old.c_str(), "polished",
                                                 liveVp, "ink", &loadedOld);
        check("V-O7-8 saved viewport: pre-O7 file clamps the float "
              "rect to the live viewport",
              lst == LP_OK && loadedOld != nullptr &&
                  panel(loadedOld, "teleport").float_rect.width_dp == 880);
        if (loadedOld != nullptr) lp_layout_destroy(loadedOld);
        /* One key only is not a saved viewport. */
        std::string one = props;
        size_t p3 = one.find("layout.viewportHeightDp=900\n");
        if (p3 != std::string::npos) one.erase(p3, 27);
        LpViewport halfVp;
        vst = lp_layout_saved_viewport(one.c_str(), vp(880, 560), &halfVp);
        check("V-O7-8 saved viewport: one key only -> the live viewport",
              vst == LP_OK && halfVp.width_px == 880);
        check("V-O7-8 saved viewport: NULL out is LP_INVALID_ARGUMENT",
              lp_layout_saved_viewport(props.c_str(), vp(880, 560),
                                     nullptr) == LP_INVALID_ARGUMENT);
        lp_layout_destroy(s);
    }

    /* V-O7-11: rename (D-O7-3). */
    {
        o7Run++;
        LpWorldAction act = LP_WORLD_ACTION_COUNT;
        check("V-O7-11 rename: old name resolves to TOGGLE_HUD (alias)",
              lp_world_action_from_name("TOGGLE_ZEN_HUD", &act) == LP_OK &&
                  act == LP_WORLD_TOGGLE_HUD);
        check("V-O7-11 rename: alias and canonical are the same value",
              LP_WORLD_TOGGLE_ZEN_HUD == LP_WORLD_TOGGLE_HUD);
        check("V-O7-11 rename: new name resolves to TOGGLE_HUD",
              lp_world_action_from_name("TOGGLE_HUD", &act) == LP_OK &&
                  act == LP_WORLD_TOGGLE_HUD);
        check("V-O7-11 rename: unknown name is LP_INVALID_ARGUMENT",
              lp_world_action_from_name("TOGGLE_NOPE", &act) ==
                      LP_INVALID_ARGUMENT &&
                  lp_world_action_from_name(nullptr, &act) ==
                      LP_INVALID_ARGUMENT);
        char namebuf[64];
        size_t nlen = 0;
        check("V-O7-11 rename: canonical name is TOGGLE_HUD",
              lp_world_action_name(LP_WORLD_TOGGLE_HUD, namebuf,
                                   sizeof(namebuf), &nlen) == LP_OK &&
                  std::strcmp(namebuf, "TOGGLE_HUD") == 0);
        char label[64];
        check("V-O7-11 rename: display label stays \"Hide / Show HUD\"",
              lp_world_action_label(LP_WORLD_TOGGLE_HUD, label,
                                    sizeof(label)) == LP_OK &&
                  std::strcmp(label, "Hide / Show HUD") == 0);
        LpWorldInputConfig cfg;
        LpStatus pst = lp_world_input_config_parse(
            "v=1\ng.TOGGLE_ZEN_HUD=109\n", &cfg);
        check("V-O7-11 rename: parse of g.TOGGLE_ZEN_HUD=109 binds "
              "TOGGLE_HUD",
              pst == LP_OK &&
                  cfg.gamepad[LP_WORLD_TOGGLE_HUD] == 109);
        LpWorldInputConfig def;
        lp_world_input_config_defaults(&def);
        check("V-O7-11 rename: default chord is Ctrl+Alt+H",
              def.key_counts[LP_WORLD_TOGGLE_HUD] == 1 &&
                  def.key_chords[LP_WORLD_TOGGLE_HUD][0].key_code ==
                      LP_WORLD_KEY_H &&
                  def.key_chords[LP_WORLD_TOGGLE_HUD][0].ctrl == 1 &&
                  def.key_chords[LP_WORLD_TOGGLE_HUD][0].alt == 1 &&
                  def.key_chords[LP_WORLD_TOGGLE_HUD][0].shift == 0);
        check("V-O7-11 rename: default gamepad binding stays SELECT (109)",
              def.gamepad[LP_WORLD_TOGGLE_HUD] == LP_WORLD_PAD_SELECT &&
                  def.gamepad[LP_WORLD_TOGGLE_HUD] == 109);
        char serial[8192];
        LpStatus sst = lp_world_input_config_serialize(&def, serial,
                                                       sizeof(serial));
        std::string serialText(serial);
        check("V-O7-11 rename: serialise writes g.TOGGLE_HUD, never "
              "the old name",
              sst == LP_OK &&
                  serialText.find("g.TOGGLE_HUD=") != std::string::npos &&
                  serialText.find("TOGGLE_ZEN_HUD") == std::string::npos);
    }

    /* V-O7-12: quit-in-Zen round-trip through the file (O1 §7). */
    {
        o7Run++;
        LpLayoutState* s = make_state("polished", 1920, 1080);
        LpStatus zst = lp_layout_set_zen(s, 1);
        check("V-O7-12 quit-in-Zen: set_zen returns LP_OK", zst == LP_OK);
        std::string props = to_props(s);
        LpLayoutState* loaded = nullptr;
        LpStatus lst = lp_layout_from_properties_for_pack(
            props.c_str(), "polished", vp(1920, 1080), "ink", &loaded);
        check("V-O7-12 quit-in-Zen: save with zen = true -> load -> "
              "zen true and the pre-Zen dock state identical to the "
              "saved state",
              lst == LP_OK && loaded != nullptr &&
                  lp_layout_is_zen(loaded) == 1 &&
                  to_props(loaded) == props);
        if (loaded != nullptr) lp_layout_destroy(loaded);
        lp_layout_destroy(s);
    }

    /* Window geometry (the Linux half of the saved viewport). */
    {
        o7Run++;
        LpWindowGeometry g;
        g.x_dp = 100; g.y_dp = 200;
        g.width_dp = 1600; g.height_dp = 900; g.maximised = 1;
        char buf[512];
        size_t glen = 0;
        LpStatus st = lp_viewport_save_geometry(&g, buf, sizeof(buf), &glen);
        check("geometry: save returns LP_OK", st == LP_OK);
        std::string text(buf);
        check("geometry: serialised keys are the window.* keys",
              text.find("window.xDp=100") != std::string::npos &&
                  text.find("window.yDp=200") != std::string::npos &&
                  text.find("window.widthDp=1600") != std::string::npos &&
                  text.find("window.heightDp=900") != std::string::npos &&
                  text.find("window.maximised=true") != std::string::npos);
        LpWindowGeometry back;
        st = lp_viewport_restore_geometry(text.c_str(), &back);
        check("geometry: save -> restore round-trips (incl. maximised)",
              st == LP_OK && back.x_dp == 100 && back.y_dp == 200 &&
                  back.width_dp == 1600 && back.height_dp == 900 &&
                  back.maximised == 1);
        LpWindowGeometry missing;
        st = lp_viewport_restore_geometry("", &missing);
        check("geometry: no record fails open to 880x560 centred, "
              "not maximised",
              st == LP_OK && missing.x_dp == LP_VIEWPORT_CENTRED &&
                  missing.y_dp == LP_VIEWPORT_CENTRED &&
                  missing.width_dp == 880 && missing.height_dp == 560 &&
                  missing.maximised == 0);
        st = lp_viewport_restore_geometry(nullptr, &missing);
        check("geometry: NULL text fails open to the defaults",
              st == LP_OK && missing.width_dp == 880 &&
                  missing.height_dp == 560);
        LpWindowGeometry neg;
        st = lp_viewport_restore_geometry(
            "window.widthDp=-40\nwindow.heightDp=0\n"
            "window.maximised=yes\n",
            &neg);
        check("geometry: non-positive size falls back to the default "
              "size; maximised is exactly \"true\" only",
              st == LP_OK && neg.width_dp == 880 && neg.height_dp == 560 &&
                  neg.maximised == 0);
        check("geometry: NULL args are LP_INVALID_ARGUMENT",
              lp_viewport_save_geometry(nullptr, buf, sizeof(buf),
                                        &glen) == LP_INVALID_ARGUMENT &&
                  lp_viewport_restore_geometry(text.c_str(), nullptr) ==
                      LP_INVALID_ARGUMENT);
        char path[4096];
        st = lp_layout_file_path(path, sizeof(path), nullptr);
        check("paths: layout file is ~/.config/linkpoint/"
              "layout.properties (XDG)",
              st == LP_OK &&
                  std::string(path).find("/linkpoint/layout.properties") !=
                      std::string::npos);
        st = lp_viewport_file_path(path, sizeof(path), nullptr);
        check("paths: geometry file is ~/.config/linkpoint/"
              "window-geometry.properties (XDG)",
              st == LP_OK &&
                  std::string(path).find(
                      "/linkpoint/window-geometry.properties") !=
                      std::string::npos);
        ::setenv("XDG_CONFIG_HOME", "/tmp/o7a-xdg-test", 1);
        st = lp_layout_file_path(path, sizeof(path), nullptr);
        check("paths: XDG_CONFIG_HOME is honoured",
              st == LP_OK &&
                  std::string(path) ==
                      "/tmp/o7a-xdg-test/linkpoint/layout.properties");
        ::unsetenv("XDG_CONFIG_HOME");
    }

    /* Meta-check: slice 1 runs 5 vector groups (V-O7-7/8/11/12 +
     * geometry). */
    check("o7-a slice 1: all 5 vector groups ran", o7Run == 5);

    std::printf("o7a_slice1_harness: %d check(s), %d failure(s)\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
