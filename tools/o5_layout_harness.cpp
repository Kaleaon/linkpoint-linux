/*
 * o5_layout_harness — non-Qt check of the linkpoint-base C ABI
 * O5 LAYOUT-PACK SWITCHER surface (mirror cycle 131, Dec 4, 2026:
 * linkpoint-pc remote main 67d11c48, "O5 layout-pack switcher:
 * switchPack + header quick-switcher + per-pack persistence
 * (V-O5-1..12)", parent f02e37ba, tree 88ed49d5; local pc-seed
 * 7b0b330; layout/swing/PcDockedWindow.kt switchPack :484 +
 * loadLayoutState :627 + saveLayoutState :652,
 * PcLayoutModel.kt fromPropertiesForPack :871, Main.kt Settings
 * combo :2661-2680 + header quick-switcher :3058-3065, SelfTest
 * runO5LayoutPackSwitchChecks V-O5-1..V-O5-13; spec hidden_files/
 * o5-layout-pack-switcher-spec.md). The pure switcher decisions
 * (the switch sequence, the forced per-pack loader, the
 * merge-save, the nav-chrome placement data, the pack display
 * strings, the status line) are computed by the stub FOR REAL
 * and are checked against the trunk's SelfTest vectors,
 * transcribed number-for-number below. The live Qt widgets
 * (Settings combo, header quick-switcher) are shell-side; the
 * vectors check the decisions they must follow. The real .so
 * must reproduce the same numbers; these vectors are its
 * conformance suite.
 *
 * Mirror cycle 152, Dec 4, 2026: Android D219
 * (8a5f81cc, "canonical layout display names per design
 * D219") renames the switcher display names 'Sweep
 * Console' -> 'LCARS' and 'Rule & Rail' -> 'Art Deco'
 * (keys lcars / rule_rail unchanged); V-O5-13 pins the
 * six canonical names + the two stable keys, and V-O5-1 /
 * V-O5-6 / V-O5-11 follow the new strings. "Pip-Boy" has
 * no pack in the trunk — nothing is invented for it.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * the switch loads the TARGET pack's stored state — per-pack
 * memory (D-O5-3), not the source pack's state; first use of a
 * pack is that pack's defaults, never a copy of the current
 * pack (D-O5-4); an unknown key resolves to polished, never
 * throws (D-O5-6); the palette is orthogonal — a pack switch
 * never changes it (D-O5-7); Zen and the pack switch compose
 * with Zen winning visibly, the stored geometry changing
 * underneath (D-O5-9); the merge-save deletes ONLY the
 * switched pack's namespaced keys, so other packs' states
 * survive (C-O5-7); the forced loader never reads
 * layout.packKey from the file (C-O5-7); the applyPack repair
 * pass is a no-op on the switch path by construction (C-O5-8);
 * the lcars rail re-derives 320 -> 240, never 76 — the 240-dp
 * minimum clamps the 76-dp rail (C-O5-4); floating rects clamp
 * to the VIEWPORT only on switch — there is NO
 * sideDockMaxWidthDp shrink (C-O5-6); the tabbed-window switch
 * is theme-only and creates no layout state (spec §6); the
 * navChrome mapping is keyed by navChrome, not pack key
 * (V-O5-11); a corrupt target-pack state fails open to that
 * pack's defaults (V-O5-12).
 */
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;
static int o5Run = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void v05(const char* name, int condition) {
    o5Run++;
    char buf[512];
    std::snprintf(buf, sizeof(buf), "V-O5-%d: %s", o5Run, name);
    check(buf, condition);
}

static LpLayoutState* make_state(const char* pack, int w, int h) {
    LpViewport vp;
    vp.width_px = w;
    vp.height_px = h;
    LpLayoutState* state = nullptr;
    LpStatus st = lp_layout_default_state(pack, vp, &state);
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

/* Serialised state text (the layout.conf body) — the
 * byte-identity comparison for two states. */
static std::string props(LpLayoutState* state) {
    size_t need = 0;
    LpStatus st = lp_layout_to_properties(state, nullptr, 0, &need);
    check("to_properties reports needed length", st == LP_INVALID_ARGUMENT && need > 0);
    std::vector<char> buf(need);
    st = lp_layout_to_properties(state, buf.data(), buf.size(), &need);
    check("to_properties returns LP_OK", st == LP_OK);
    return std::string(buf.data());
}

static int state_eq(LpLayoutState* a, LpLayoutState* b) {
    return props(a) == props(b);
}

static std::set<std::string> open_set(LpLayoutState* state) {
    std::set<std::string> open;
    int count = lp_layout_visible_count(state);
    /* visible_count excludes WORLD_3D and is 0 in Zen; the
     * open set needs every open panel, so walk the registry
     * through the panel accessor instead. */
    (void)count;
    static const char* ids[] = {
        "world_3d", "radar", "map", "teleport", "parcel", "objects",
        "chat", "friends", "groups", "notices", "mute_list",
        "inventory", "outfits", "profile", "transactions", "search",
        "settings", "cache", "diagnostics", "offline_grid",
        "grid_console", "area_search", "blacklist",
        "animation_override", "poser", "photo_tools",
        "material_editor", "automation", "text_mode", "camera",
        "voice", "offers",
    };
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        LpPanelState ps;
        if (lp_layout_panel_state(state, ids[i], &ps) == LP_OK && ps.open) {
            open.insert(ids[i]);
        }
    }
    return open;
}

/* Merge-save helper: merge `state` into `existing` text. */
static std::string merge_save(const std::string& existing,
                              LpLayoutState* state) {
    size_t need = 0;
    LpStatus st = lp_layout_merge_save_properties(existing.c_str(), state,
                                                  nullptr, 0, &need);
    check("merge_save reports needed length",
          st == LP_INVALID_ARGUMENT && need > 0);
    std::vector<char> buf(need);
    st = lp_layout_merge_save_properties(existing.c_str(), state,
                                         buf.data(), buf.size(), &need);
    check("merge_save returns LP_OK", st == LP_OK);
    return std::string(buf.data());
}

static LpLayoutState* load_for_pack(const std::string& text,
                                    const char* pack, int w, int h) {
    LpViewport vp;
    vp.width_px = w;
    vp.height_px = h;
    LpLayoutState* state = nullptr;
    LpStatus st = lp_layout_from_properties_for_pack(text.c_str(), pack, vp,
                                                     "ink", &state);
    check("from_properties_for_pack returns LP_OK", st == LP_OK);
    return state;
}

static std::string pack_key_of(LpLayoutState* state) {
    char buf[16];
    LpStatus st = lp_layout_pack_key(state, buf, sizeof(buf));
    check("pack_key returns LP_OK", st == LP_OK);
    return std::string(buf);
}

static std::string palette_key_of(LpLayoutState* state) {
    char buf[32];
    LpStatus st = lp_layout_palette_key(state, buf, sizeof(buf));
    check("palette_key returns LP_OK", st == LP_OK);
    return std::string(buf);
}

static std::string status_of(LpLayoutState* state) {
    char buf[256];
    LpStatus st = lp_layout_switch_status(state, buf, sizeof(buf));
    check("switch_status returns LP_OK", st == LP_OK);
    return std::string(buf);
}

static int rect_eq(LpRect a, int x, int y, int w, int h) {
    return a.x_dp == x && a.y_dp == y && a.width_dp == w && a.height_dp == h;
}

int main() {
    /* ---- V-O5-1: switch loads the target pack's stored state
     * (D-O5-3). ---- */
    {
        LpLayoutState* a = make_state("polished", 1920, 1080);
        check("V-O5-1 open inventory returns LP_OK",
              lp_layout_open_panel(a, "inventory") == LP_OK);
        check("V-O5-1 move inventory RIGHT returns LP_OK",
              lp_layout_move_panel(a, "inventory", LP_DOCK_RIGHT, 0) == LP_OK);
        LpLayoutState* b = make_state("lcars", 1920, 1080);
        check("V-O5-1 close friends returns LP_OK",
              lp_layout_close_panel(b, "friends") == LP_OK);
        check("V-O5-1 open map returns LP_OK",
              lp_layout_open_panel(b, "map") == LP_OK);
        std::string file = merge_save("", a);
        file = merge_save(file, b);
        LpLayoutState* loadedA = load_for_pack(file, "polished", 1920, 1080);
        LpLayoutState* loadedB = load_for_pack(file, "lcars", 1920, 1080);
        int saved_round_trip = state_eq(loadedA, a) && state_eq(loadedB, b);
        /* The window starts on A and switches twice. */
        LpLayoutState* w = make_state("polished", 1920, 1080);
        check("V-O5-1 rebuild window A: open inventory",
              lp_layout_open_panel(w, "inventory") == LP_OK);
        check("V-O5-1 rebuild window A: move inventory RIGHT",
              lp_layout_move_panel(w, "inventory", LP_DOCK_RIGHT, 0) == LP_OK);
        check("V-O5-1 switch polished -> lcars returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "ink", file.c_str()) == LP_OK);
        int toB = open_set(w) == open_set(b) && pack_key_of(w) == "lcars";
        int statusB = status_of(w) == "Layout: LCARS \xc2\xb7 Ink Terminal";
        check("V-O5-1 switch polished -> lcars returns LP_OK (2)",
              lp_layout_switch_pack(w, "polished", "ink", file.c_str()) == LP_OK);
        int backA = open_set(w) == open_set(a) && pack_key_of(w) == "polished";
        v05("switch loads the target pack's stored state: polished A (friends LEFT + inventory RIGHT) and lcars B (friends closed + map RIGHT) persist per pack; switch A->B yields B's open set, B->A yields A's",
            saved_round_trip && toB && backA && statusB);
        lp_layout_destroy(a);
        lp_layout_destroy(b);
        lp_layout_destroy(loadedA);
        lp_layout_destroy(loadedB);
        lp_layout_destroy(w);
    }

    /* ---- V-O5-2: first use is defaults (D-O5-4). ---- */
    {
        LpLayoutState* w = make_state("polished", 1920, 1080);
        check("V-O5-2 switch to metro (no stored state) returns LP_OK",
              lp_layout_switch_pack(w, "metro", "ink", nullptr) == LP_OK);
        LpLayoutState* def = make_state("metro", 1920, 1080);
        v05("first use is defaults: no stored state for metro -> switch yields defaultState(metro) exactly",
            state_eq(w, def));
        lp_layout_destroy(w);
        lp_layout_destroy(def);
    }

    /* ---- V-O5-3: applyPack preserves the open set on the
     * switch path (V-O1-8, referenced not duplicated — the
     * corrected width: lcars rail 76 clamps up to the 240-dp
     * minimum, so 320 -> 240, not 76 — C-O5-4). ---- */
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        check("V-O5-3 open inventory returns LP_OK",
              lp_layout_open_panel(s0, "inventory") == LP_OK);
        check("V-O5-3 applyPack polished -> lcars returns LP_OK",
              lp_layout_apply_pack(s0, "lcars") == LP_OK);
        v05("applyPack on the switch path: chat/friends/inventory/radar stay open across polished -> lcars, friends re-derives 320 -> 240 (clamped rail), chat bar stays 120",
            pack_key_of(s0) == "lcars" &&
                panel(s0, "chat").open == 1 &&
                panel(s0, "friends").open == 1 &&
                panel(s0, "inventory").open == 1 &&
                panel(s0, "radar").open == 1 &&
                panel(s0, "friends").width_dp == 240 &&
                panel(s0, "chat").height_dp == 120);
        lp_layout_destroy(s0);
    }

    /* ---- V-O5-4: unknown key -> polished, no throw
     * (D-O5-6). ---- */
    {
        LpLayoutState* w = make_state("lcars", 1920, 1080);
        check("V-O5-4 switch to 'nope' returns LP_OK",
              lp_layout_switch_pack(w, "nope", "ink", nullptr) == LP_OK);
        char resolved[16];
        check("V-O5-4 resolved_pack_key('nope') returns LP_OK",
              lp_layout_resolved_pack_key("nope", resolved, sizeof(resolved)) == LP_OK);
        LpLayoutState* pol = make_state("polished", 1920, 1080);
        std::string junk = props(pol);
        /* A state built from an unknown persisted key: the
         * forced loader names the pack, so the file's
         * layout.packKey is ignored. */
        LpLayoutState* loaded = load_for_pack(junk, "nope", 1920, 1080);
        v05("unknown key -> polished, no throw: resolvedPackKey('nope') is polished, a switch to 'nope' lands on polished defaults and validates empty",
            std::string(resolved) == "polished" &&
                pack_key_of(w) == "polished" &&
                lp_layout_validate_count(w) == 0 &&
                pack_key_of(loaded) == "polished" &&
                lp_layout_validate_count(loaded) == 0);
        lp_layout_destroy(w);
        lp_layout_destroy(loaded);
        lp_layout_destroy(pol);
    }

    /* ---- V-O5-5: palette unchanged across switch (D-O5-7).
     * The WCAG re-resolve half lives in the layout-theme
     * section (lp_theme_* contrast checks) and is not
     * re-asserted here; this vector pins the model half:
     * applyPack and switchPack never move the palette. ---- */
    {
        static const char* packs[] = { "polished", "terminal", "lcars",
                                       "metro", "rule_rail", "press" };
        int pairsOk = 1;
        for (int i = 0; i < 6; i++) {
            for (int j = 0; j < 6; j++) {
                if (i == j) continue;
                std::string text = std::string("layout.packKey=") + packs[i] +
                                   "\nlayout.paletteKey=lcars\n";
                LpViewport vp2;
                vp2.width_px = 1920;
                vp2.height_px = 1080;
                LpLayoutState* s = nullptr;
                if (lp_layout_from_properties(text.c_str(), vp2, "ink", &s) != LP_OK) {
                    pairsOk = 0;
                    continue;
                }
                if (palette_key_of(s) != "lcars") pairsOk = 0;
                if (lp_layout_apply_pack(s, packs[j]) != LP_OK) pairsOk = 0;
                if (palette_key_of(s) != "lcars") pairsOk = 0;
                lp_layout_destroy(s);
            }
        }
        /* switchPack carries the caller's palette; an unknown
         * palette key leaves the current palette unchanged. */
        LpLayoutState* w = make_state("polished", 1920, 1080);
        check("V-O5-5 switch carrying palette 'lcars' returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "lcars", nullptr) == LP_OK);
        int carryOk = palette_key_of(w) == "lcars";
        check("V-O5-5 switch with unknown palette returns LP_OK",
              lp_layout_switch_pack(w, "metro", "nope", nullptr) == LP_OK);
        int unknownOk = palette_key_of(w) == "lcars";
        v05("palette unchanged across switch: paletteKey identical for every ordered pack pair (model level, 6 x 5 pairs); switchPack carries the caller's palette and an unknown palette key leaves the current palette unchanged",
            pairsOk && carryOk && unknownOk);
        lp_layout_destroy(w);
    }

    /* ---- V-O5-6: Zen composition (D-O5-9). ---- */
    {
        LpLayoutState* b = make_state("lcars", 1920, 1080);
        std::string file = merge_save("", b);
        LpLayoutState* w = make_state("polished", 1920, 1080);
        check("V-O5-6 setZen on returns LP_OK",
              lp_layout_set_zen(w, 1) == LP_OK);
        check("V-O5-6 switch polished -> lcars in Zen returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "ink", file.c_str()) == LP_OK);
        int zenOn = lp_layout_is_zen(w) == 1 && pack_key_of(w) == "lcars" &&
                    lp_layout_visible_count(w) == 0;
        int zenStatus = status_of(w) ==
                        "Layout: LCARS (applies when Zen is off)";
        check("V-O5-6 setZen off returns LP_OK",
              lp_layout_set_zen(w, 0) == LP_OK);
        int zenOff = lp_layout_is_zen(w) == 0 && state_eq(w, b);
        v05("Zen composition: Zen on + switch polished -> lcars keeps zen on with no visible panel and the stored pack lcars; Zen off shows the lcars geometry, byte-identical to the stored lcars state",
            zenOn && zenStatus && zenOff);
        lp_layout_destroy(b);
        lp_layout_destroy(w);
    }

    /* ---- V-O5-7: persistence round-trip across two switches
     * (D-O5-3). ---- */
    {
        LpLayoutState* a = make_state("polished", 1920, 1080);
        check("V-O5-7 open inventory returns LP_OK",
              lp_layout_open_panel(a, "inventory") == LP_OK);
        LpRect teleport_rect;
        teleport_rect.x_dp = 50;
        teleport_rect.y_dp = 60;
        teleport_rect.width_dp = 480;
        teleport_rect.height_dp = 360;
        check("V-O5-7 float teleport returns LP_OK",
              lp_layout_float_panel(a, "teleport", teleport_rect) == LP_OK);
        check("V-O5-7 minimise friends returns LP_OK",
              lp_layout_minimise_panel(a, "friends") == LP_OK);
        check("V-O5-7 close radar returns LP_OK",
              lp_layout_close_panel(a, "radar") == LP_OK);
        LpLayoutState* b = make_state("lcars", 1920, 1080);
        check("V-O5-7 close friends returns LP_OK",
              lp_layout_close_panel(b, "friends") == LP_OK);
        check("V-O5-7 open map returns LP_OK",
              lp_layout_open_panel(b, "map") == LP_OK);
        std::string file = merge_save("", a);
        file = merge_save(file, b);
        LpLayoutState* fileA = load_for_pack(file, "polished", 1920, 1080);
        LpLayoutState* fileB = load_for_pack(file, "lcars", 1920, 1080);
        /* Merged map: the two serialisations concatenated —
         * later lines win for the shared top-level keys, the
         * forced loader ignores layout.packKey anyway. */
        std::string merged = props(a) + props(b);
        LpLayoutState* mapA = load_for_pack(merged, "polished", 1920, 1080);
        LpLayoutState* mapB = load_for_pack(merged, "lcars", 1920, 1080);
        v05("persistence round-trip across two switches: A -> B -> A restores A's stored state byte-identical (merged file + merged map; namespaced keys do not collide)",
            state_eq(fileA, a) && state_eq(fileB, b) &&
                state_eq(mapA, a) && state_eq(mapB, b));
        lp_layout_destroy(a);
        lp_layout_destroy(b);
        lp_layout_destroy(fileA);
        lp_layout_destroy(fileB);
        lp_layout_destroy(mapA);
        lp_layout_destroy(mapB);
    }

    /* ---- V-O5-8: floating re-clamp on the switch path (O1
     * V-O1-13 rule, asserted on the switch path — there is NO
     * sideDockMaxWidthDp shrink — C-O5-6). ---- */
    {
        /* writeRaw: the lcars serialisation with the teleport
         * float values overwritten in the text, exactly as the
         * trunk overwrites the four keys in the raw map. */
        LpLayoutState* lcars_src = make_state("lcars", 1920, 1080);
        {
            LpRect r;
            r.x_dp = 100; r.y_dp = 100; r.width_dp = 480; r.height_dp = 360;
            check("V-O5-8 float teleport returns LP_OK",
                  lp_layout_float_panel(lcars_src, "teleport", r) == LP_OK);
        }
        std::string base = props(lcars_src);
        lp_layout_destroy(lcars_src);
        auto write_raw = [&](int fx, int fy, int fw, int fh) {
            std::string raw = base;
            auto put = [&](const char* key, int value) {
                std::string k = std::string("layout.pack.lcars.panel.teleport.") + key + "=";
                size_t at = raw.find(k);
                if (at == std::string::npos) return;
                size_t eol = raw.find('\n', at);
                char val[32];
                std::snprintf(val, sizeof(val), "%d", value);
                raw.replace(at, eol - at, k + val);
            };
            put("floatXdp", fx);
            put("floatYdp", fy);
            put("floatWidthDp", fw);
            put("floatHeightDp", fh);
            return raw;
        };
        LpLayoutState* w = make_state("polished", 1920, 1080);
        std::string raw1 = write_raw(1800, 900, 600, 400);
        check("V-O5-8 switch to lcars (half off-viewport) returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "ink", raw1.c_str()) == LP_OK);
        int pulled = panel(w, "teleport").has_float_rect == 1 &&
                     rect_eq(panel(w, "teleport").float_rect,
                             1320, 680, 600, 400);
        std::string raw2 = write_raw(-100, -50, 2500, 1400);
        check("V-O5-8 switch back to polished returns LP_OK",
              lp_layout_switch_pack(w, "polished", "ink", raw2.c_str()) == LP_OK);
        check("V-O5-8 switch to lcars (oversize) returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "ink", raw2.c_str()) == LP_OK);
        int shrunk = panel(w, "teleport").has_float_rect == 1 &&
                     rect_eq(panel(w, "teleport").float_rect,
                             0, 0, 1920, 1080);
        v05("floating re-clamp on the switch path: a stored lcars teleport rect half off-viewport pulls fully inside on switch, and an oversize rect shrinks to the viewport",
            pulled && shrunk);
        lp_layout_destroy(w);
    }

    /* ---- V-O5-9: narrow viewport switch (O1 V-O1-12 rule,
     * asserted on the switch path). ---- */
    {
        LpLayoutState* w = make_state("polished", 700, 1080);
        check("V-O5-9 switch to lcars (narrow) returns LP_OK",
              lp_layout_switch_pack(w, "lcars", "ink", nullptr) == LP_OK);
        LpLayoutState* expected = make_state("lcars", 700, 1080);
        v05("narrow viewport switch: 700-dp viewport, switch into lcars -> side docks at the 240-dp minimum, radar FLOATING, nothing clipped",
            state_eq(w, expected) &&
                panel(w, "friends").width_dp == 240 &&
                panel(w, "radar").slot == LP_DOCK_FLOATING);
        lp_layout_destroy(w);
        lp_layout_destroy(expected);
    }

    /* ---- V-O5-10: tabbed-window switch is theme-only (spec
     * §6). The geometry call needs a window; the test pins the
     * observable halves: a theme resolve for the new pack
     * returns that pack (and the selection persist reports
     * LP_NOT_LINKED honestly until the export lands), while a
     * live docked window's layout state is untouched by the
     * theme-only path — no state is created by it. ---- */
    {
        LpLayoutPack pack;
        check("V-O5-10 layout_by_key('lcars') returns 0",
              lp_theme_layout_by_key("lcars", &pack) == 0);
        int themeSwitched = std::strcmp(pack.key, "lcars") == 0 &&
                            pack.nav_chrome == LP_NAV_CHROME_LCARS_SPLIT_FRAME;
        LpLayoutState* w = make_state("polished", 1920, 1080);
        std::string before = props(w);
        check("V-O5-10 layout_set('lcars') reports LP_NOT_LINKED (no export yet)",
              lp_theme_layout_set("lcars") == LP_NOT_LINKED);
        int untouched = props(w) == before;
        v05("tabbed-window switch is theme-only: resolving the new pack's theme returns the lcars pack, the selection persist reports LP_NOT_LINKED honestly, and a live docked window's layout state is untouched (no state is created by the theme-only path)",
            themeSwitched && untouched);
        lp_layout_destroy(w);
    }

    /* ---- V-O5-11: navChrome table completeness (spec §4.2).
     * The mapping is keyed by navChrome, not pack key (a
     * synthetic TOP_PIVOT pack lands in the top strip). ---- */
    {
        static const char* packs[] = { "polished", "terminal", "lcars",
                                       "metro", "rule_rail", "press" };
        static const LpLayoutNavChrome want[] = {
            LP_NAV_CHROME_BOTTOM_DOCK, LP_NAV_CHROME_BOTTOM_TERMINAL,
            LP_NAV_CHROME_LCARS_SPLIT_FRAME, LP_NAV_CHROME_TOP_PIVOT,
            LP_NAV_CHROME_LEFT_RAIL, LP_NAV_CHROME_BOTTOM_EDITORIAL,
        };
        static const char* names[] = { "Polished / Glass", "Terminal",
                                       "LCARS", "Metro",
                                       "Art Deco", "Press" };
        static const char* subtitles[] = {
            "Rounded glass dock, soft surfaces, airy spacing",
            "Sharp 2dp wireframes, monospace telemetry, command bar",
            "LCARS split-frame elbow rail on pure-black void",
            "Flat 0dp tiles, oversized typography, top pivot strip",
            "Architectural side rail, fine hairline rules, crisp corners",
            "Editorial serif masthead, ink hairlines, ruled index bar",
        };
        int allOk = 1;
        std::set<int> seen;
        for (int i = 0; i < 6; i++) {
            if (lp_layout_chrome_placement(packs[i]) != want[i]) allOk = 0;
            seen.insert((int)lp_layout_chrome_placement(packs[i]));
            char name[64];
            char sub[128];
            if (lp_layout_pack_display_name(packs[i], name, sizeof(name)) != LP_OK ||
                std::strcmp(name, names[i]) != 0) allOk = 0;
            if (lp_layout_pack_subtitle(packs[i], sub, sizeof(sub)) != LP_OK ||
                std::strcmp(sub, subtitles[i]) != 0) allOk = 0;
        }
        int distinct = (int)seen.size() == 6;
        int synthetic =
            lp_layout_chrome_placement_for_nav_chrome(LP_NAV_CHROME_TOP_PIVOT) ==
            LP_NAV_CHROME_TOP_PIVOT;
        int metroTop =
            lp_layout_chrome_placement("metro") == LP_NAV_CHROME_TOP_PIVOT;
        v05("navChrome table completeness: every pack in ALL maps to a distinct chrome placement; the mapping is keyed by navChrome, not pack key (a synthetic TOP_PIVOT pack lands in the top strip); display names and subtitles match the trunk data",
            allOk && distinct && synthetic && metroTop);
    }

    /* ---- V-O5-12: corrupt target-pack state fails open
     * (O1 V-O1-7, asserted for the forced loader with the
     * named pack). ---- */
    {
        std::string future =
            "layout.schemaVersion=99\nlayout.packKey=nope\n"
            "layout.pack.bad.panel.open=maybe\n";
        LpLayoutState* loaded99 = load_for_pack(future, "lcars", 1920, 1080);
        LpLayoutState* def = make_state("lcars", 1920, 1080);
        int futureOk = state_eq(loaded99, def);
        std::string junk = props(def);
        auto put = [&](const char* key, const char* value) {
            std::string k = std::string(key) + "=";
            size_t at = junk.find(k);
            if (at == std::string::npos) {
                junk += k + value + "\n";
                return;
            }
            size_t eol = junk.find('\n', at);
            junk.replace(at, eol - at, k + value);
        };
        put("layout.pack.lcars.panel.friends.slot", "SIDEWAYS");
        put("layout.pack.lcars.panel.friends.widthDp", "-50");
        junk += "layout.pack.lcars.panel.ghost_panel.open=true\n";
        put("layout.pack.lcars.panel.radar.slot", "BASE");
        LpLayoutState* loaded = load_for_pack(junk, "lcars", 1920, 1080);
        LpPanelDef ghost;
        v05("corrupt target-pack state fails open: schemaVersion 99 loads the named pack's defaults; unknown slot/id/negative size fall back per-panel and validate stays empty",
            futureOk &&
                lp_layout_validate_count(loaded) == 0 &&
                panel(loaded, "friends").slot == LP_DOCK_LEFT &&
                lp_layout_def_by_id("ghost_panel", &ghost) ==
                    LP_INVALID_ARGUMENT &&
                panel(loaded, "radar").slot == LP_DOCK_RIGHT);
        lp_layout_destroy(loaded99);
        lp_layout_destroy(def);
        lp_layout_destroy(loaded);
    }

    /* ---- V-O5-13: D219 canonical display names (mirror cycle
     * 152, Android 8a5f81cc). The trunk's ThemeAndLayoutTest
     * pins LCARS/lcars, Art Deco/rule_rail, Terminal, Metro;
     * keys are stable identifiers and must NOT change — only
     * the user-facing display names follow the design repo.
     * "Pip-Boy" appears only in the D219 test comment (the
     * canonical JSON short forms) and has no layout pack, no
     * key and no display name anywhere in the trunk (code
     * search 0 hits) or the design doc — nothing to mirror
     * for it here, and no pack is invented. ---- */
    {
        static const char* packs[] = { "polished", "terminal", "lcars",
                                       "metro", "rule_rail", "press" };
        static const char* names[] = { "Polished / Glass", "Terminal",
                                       "LCARS", "Metro",
                                       "Art Deco", "Press" };
        int allOk = 1;
        for (int i = 0; i < 6; i++) {
            char name[64];
            if (lp_layout_pack_display_name(packs[i], name, sizeof(name)) != LP_OK ||
                std::strcmp(name, names[i]) != 0) allOk = 0;
        }
        /* The two renamed keys resolve to the canonical names
         * and stay stable identifiers. */
        char lcars[64], deco[64];
        int keysOk = lp_layout_pack_display_name("lcars", lcars, sizeof(lcars)) == LP_OK &&
                     std::strcmp(lcars, "LCARS") == 0 &&
                     lp_layout_pack_display_name("rule_rail", deco, sizeof(deco)) == LP_OK &&
                     std::strcmp(deco, "Art Deco") == 0;
        v05("D219 canonical display names: LCARS (lcars), Art Deco (rule_rail), Terminal, Metro — keys unchanged, only the user-facing names follow the design repo; no 'Sweep Console' / 'Rule & Rail' string remains in the switcher",
            allOk && keysOk);
    }

    /* ---- V-O5-14: the whole vector set ran (trunk pattern).
     * The count is evaluated BEFORE this check's own
     * increment, so it must read 13 here. ---- */
    {
        int ran_before = o5Run;
        v05("all 13 layout-pack-switch vectors ran", ran_before == 13);
    }

    std::printf("o5_layout_harness: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
