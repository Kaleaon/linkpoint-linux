/*
 * o1_layout_harness — non-Qt check of the linkpoint-base C ABI
 * O1 LAYOUT-MODEL CORE surface (mirror cycle 122, Dec 3, 2026:
 * linkpoint-pc remote main 6347fa00, "O1 layout-model core",
 * parent 859993c1; PcLayoutModel.kt +933, SelfTest
 * runO1LayoutModelChecks V-O1-1..V-O1-13). The pure model
 * (registry, per-pack geometry, panel ops, rects, unobstructed
 * fraction, persistence) is computed by the stub FOR REAL and
 * is checked against the trunk's SelfTest vectors, transcribed
 * number-for-number below. The real .so must reproduce the
 * same numbers; these vectors are its conformance suite.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * the measured default fraction is 0.558, NOT >= 0.85 —
 * toolbar + chat alone cover 16.3% of the viewport, and
 * Friends + Radar at 320 dp each bring the default to 44.2%
 * covered; the 0.85 shortfall is the open decision G-O1-2
 * (Joe/design own the desktop number), not a model failure;
 * the minimap sits fully inside Radar's rect and adds
 * nothing to the covered area; a closed panel stores slot
 * HIDDEN with no float rect (the canonical closed shape);
 * an unknown palette key leaves the current palette
 * unchanged instead of being adopted verbatim; an unknown
 * pack key falls back to polished; the lcars 76-dp rail
 * clamps UP to the 240-dp side-dock minimum — stored widths
 * always equal rendered widths; Zen never mutates panels;
 * a floating rect discarded on docking is never reused
 * stale; the narrow rule floats the RIGHT dock (LEFT keeps
 * the people panels); a rect larger than the viewport
 * shrinks to it; LOGIN is not registered and NEARBY is an
 * alias view of RADAR, not a panel.
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static int rect_eq(LpRect a, int x, int y, int w, int h) {
    return a.x_dp == x && a.y_dp == y && a.width_dp == w && a.height_dp == h;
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

static float fraction(LpLayoutState* state) {
    float f = -1.0f;
    LpStatus st = lp_layout_unobstructed_fraction(state, &f);
    check("unobstructed_fraction returns LP_OK", st == LP_OK);
    return f;
}

static std::string props(LpLayoutState* state) {
    char buf[65536];
    size_t len = 0;
    LpStatus st = lp_layout_to_properties(state, buf, sizeof(buf), &len);
    check("to_properties returns LP_OK", st == LP_OK);
    return std::string(buf);
}

static LpLayoutState* from_props(const std::string& text, int w, int h,
                                 const char* current_palette) {
    LpViewport vp;
    vp.width_px = w;
    vp.height_px = h;
    LpLayoutState* state = nullptr;
    LpStatus st = lp_layout_from_properties(text.c_str(), vp,
                                            current_palette, &state);
    check("from_properties returns LP_OK", st == LP_OK);
    return state;
}

int main() {
    std::printf("O1 layout-model core harness\n");
    int o1Run = 0;

    /* ---- V-O1-1: default state per bridge pack (6) ---- */
    o1Run++;
    check("V-O1-1 registry has 32 entries (21 design + 11 extras)",
          lp_layout_registry_count() == LP_LAYOUT_REGISTRY_COUNT);
    {
        static const char* packs[] = {"polished", "terminal", "lcars",
                                      "metro", "rule_rail", "press"};
        for (int i = 0; i < 6; i++) {
            LpLayoutState* s = make_state(packs[i], 1920, 1080);
            char key[16];
            lp_layout_pack_key(s, key, sizeof(key));
            check("V-O1-1 validate empty for pack",
                  lp_layout_validate_count(s) == 0);
            check("V-O1-1 pack key resolves to itself",
                  std::strcmp(key, packs[i]) == 0);
            lp_layout_destroy(s);
        }
    }
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        check("V-O1-1 default-open: world_3d open",
              panel(s, "world_3d").open == 1);
        check("V-O1-1 default-open: chat open",
              panel(s, "chat").open == 1);
        check("V-O1-1 default-open: friends open",
              panel(s, "friends").open == 1);
        check("V-O1-1 default-open: radar open",
              panel(s, "radar").open == 1);
        check("V-O1-1 default-closed: map closed",
              panel(s, "map").open == 0);
        check("V-O1-1 default-closed: inventory closed",
              panel(s, "inventory").open == 0);
        check("V-O1-1 closed panel stores HIDDEN with no float rect",
              panel(s, "map").slot == LP_DOCK_HIDDEN &&
                  panel(s, "map").has_float_rect == 0);
        check("V-O1-1 visible count is 3 (chat+friends+radar)",
              lp_layout_visible_count(s) == 3);
        check("V-O1-1 measured unobstructed fraction is 0.558",
              nearf(fraction(s), 0.558f, 0.002f));
        check("V-O1-1 measured fraction is BELOW the 0.85 budget "
              "(spec correction G-O1-2, not a model failure)",
              fraction(s) < LP_LAYOUT_MIN_UNOBSTRUCTED_FRACTION);
        /* Chrome rects: toolbar strip + minimap corner. */
        check("V-O1-1 chrome rect count is 2",
              lp_layout_chrome_rect_count(s) == 2);
        LpRect toolbar;
        lp_layout_chrome_rect_at(s, 0, &toolbar);
        check("V-O1-1 toolbar chrome rect is (0,0,1920,56)",
              rect_eq(toolbar, 0, 0, 1920, 56));
        LpRect minimap;
        lp_layout_chrome_rect_at(s, 1, &minimap);
        check("V-O1-1 minimap chrome rect is (1728,768,192,192)",
              rect_eq(minimap, 1728, 768, 192, 192));
        /* Geometry spot values for all six packs. */
        LpPackGeometry g;
        lp_layout_geometry("polished", &g);
        check("V-O1-1 polished geometry rail 320 / toolbar 56 / "
              "chat 120 / gap 8",
              g.dock_rail_width_dp == 320 && g.toolbar_height_dp == 56 &&
                  g.chat_bar_height_dp == 120 && g.panel_gap_dp == 8);
        lp_layout_geometry("terminal", &g);
        check("V-O1-1 terminal geometry rail 300 / chat 140 / "
              "minMetadata 12",
              g.dock_rail_width_dp == 300 && g.chat_bar_height_dp == 140 &&
                  g.min_metadata_dp == 12);
        lp_layout_geometry("lcars", &g);
        check("V-O1-1 lcars geometry rail 76 / gap 4",
              g.dock_rail_width_dp == 76 && g.panel_gap_dp == 4);
        check("V-O1-1 lcars rail clamps up to the 240-dp minimum",
              lp_layout_side_dock_width(&g) == 240);
        lp_layout_geometry("metro", &g);
        check("V-O1-1 metro geometry rail 320 / toolbar 64",
              g.dock_rail_width_dp == 320 && g.toolbar_height_dp == 64);
        lp_layout_geometry("rule_rail", &g);
        check("V-O1-1 rule_rail geometry rail 280 / gap 6 / chat 110",
              g.dock_rail_width_dp == 280 && g.panel_gap_dp == 6 &&
                  g.chat_bar_height_dp == 110);
        lp_layout_geometry("press", &g);
        check("V-O1-1 press geometry rail 300 / chat 110 / gap 8",
              g.dock_rail_width_dp == 300 && g.chat_bar_height_dp == 110 &&
                  g.panel_gap_dp == 8);
        /* Union-area sanity: overlapping rects count once. */
        LpRect overlap[2] = {{0, 0, 100, 100}, {50, 50, 100, 100}};
        check("V-O1-1 union area counts overlap once (17500)",
              lp_layout_union_area(overlap, 2) == 17500);
        lp_layout_destroy(s);
    }

    /* ---- V-O1-2: unknown pack / unknown palette ---- */
    o1Run++;
    {
        LpLayoutState* unknown = make_state("no_such_pack", 1920, 1080);
        char key[16];
        lp_layout_pack_key(unknown, key, sizeof(key));
        check("V-O1-2 unknown pack key falls back to polished",
              std::strcmp(key, "polished") == 0);
        LpLayoutState* polished = make_state("polished", 1920, 1080);
        check("V-O1-2 unknown-pack state equals polished state",
              props(unknown) == props(polished));
        check("V-O1-2 unknown palette key leaves current unchanged",
              lp_layout_palette_known("no_such_palette") == 0);
        std::string text = props(polished);
        text.replace(text.find("layout.paletteKey=ink"),
                     std::strlen("layout.paletteKey=ink"),
                     "layout.paletteKey=no_such_palette");
        LpLayoutState* reloaded = from_props(text, 1920, 1080, "ink");
        char pal[32];
        lp_layout_palette_key(reloaded, pal, sizeof(pal));
        check("V-O1-2 reloaded palette is still ink",
              std::strcmp(pal, "ink") == 0);
        text = props(polished);
        text.replace(text.find("layout.paletteKey=ink"),
                     std::strlen("layout.paletteKey=ink"),
                     "layout.paletteKey=lcars");
        LpLayoutState* reloaded2 = from_props(text, 1920, 1080, "ink");
        lp_layout_palette_key(reloaded2, pal, sizeof(pal));
        check("V-O1-2 known palette key lcars IS adopted",
              std::strcmp(pal, "lcars") == 0);
        lp_layout_destroy(unknown);
        lp_layout_destroy(polished);
        lp_layout_destroy(reloaded);
        lp_layout_destroy(reloaded2);
    }

    /* ---- V-O1-3: open/close round-trip ---- */
    o1Run++;
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        float f0 = fraction(s0);
        lp_layout_close_panel(s0, "friends");
        LpPanelState closed = panel(s0, "friends");
        float f_closed = fraction(s0);
        check("V-O1-3 closed friends is not open",
              closed.open == 0);
        check("V-O1-3 closed friends stores HIDDEN",
              closed.slot == LP_DOCK_HIDDEN);
        check("V-O1-3 closed friends remembers prevSlot LEFT",
              closed.has_prev_slot == 1 &&
                  closed.prev_slot == LP_DOCK_LEFT);
        check("V-O1-3 closed fraction rises past 0.69",
              f_closed > f0 && f_closed > 0.69f);
        check("V-O1-3 closed fraction stays below 0.71",
              f_closed < 0.71f);
        lp_layout_open_panel(s0, "friends");
        LpPanelState reopened = panel(s0, "friends");
        check("V-O1-3 reopened friends is open at LEFT",
              reopened.open == 1 && reopened.slot == LP_DOCK_LEFT);
        check("V-O1-3 reopened friends restores 320-dp width",
              reopened.width_dp == 320);
        lp_layout_destroy(s0);
    }

    /* ---- V-O1-4: move/float/dock round-trip ---- */
    o1Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        lp_layout_open_panel(s, "inventory");
        lp_layout_move_panel(s, "inventory", LP_DOCK_LEFT, 0);
        int moved = panel(s, "inventory").slot == LP_DOCK_LEFT;
        check("V-O1-4 inventory moved LEFT", moved == 1);
        LpRect float_rect = {100, 100, 480, 360};
        lp_layout_float_panel(s, "inventory", float_rect);
        LpPanelState floated = panel(s, "inventory");
        check("V-O1-4 inventory floated at (100,100,480,360)",
              floated.slot == LP_DOCK_FLOATING &&
                  floated.has_float_rect == 1 &&
                  rect_eq(floated.float_rect, 100, 100, 480, 360));
        lp_layout_dock_panel(s, "inventory", LP_DOCK_RIGHT);
        LpPanelState docked = panel(s, "inventory");
        check("V-O1-4 inventory docked RIGHT at 320 dp",
              docked.slot == LP_DOCK_RIGHT && docked.width_dp == 320);
        check("V-O1-4 docking discards the float rect (never stale)",
              docked.has_float_rect == 0);
        lp_layout_destroy(s);
    }

    /* ---- V-O1-5: minimise ---- */
    o1Run++;
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        lp_layout_minimise_panel(s0, "friends");
        LpRect strip;
        int has = lp_layout_panel_rect(s0, "friends", &strip);
        check("V-O1-5 minimised friends has a rect",
              has == 1);
        check("V-O1-5 minimised friends collapses to a 48-dp strip",
              strip.height_dp == LP_LAYOUT_HEADER_STRIP_DP);
        check("V-O1-5 minimised fraction is 0.690",
              nearf(fraction(s0), 0.690f, 0.002f));
        lp_layout_unminimise_panel(s0, "friends");
        LpRect full;
        lp_layout_panel_rect(s0, "friends", &full);
        check("V-O1-5 un-minimise restores the 904-dp height",
              full.height_dp == 904);
        lp_layout_destroy(s0);
    }

    /* ---- V-O1-6: persistence round-trip ---- */
    o1Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        lp_layout_open_panel(s, "inventory");
        LpRect float_rect = {50, 60, 480, 360};
        lp_layout_float_panel(s, "teleport", float_rect);
        lp_layout_minimise_panel(s, "friends");
        lp_layout_close_panel(s, "radar");
        std::string text = props(s);
        LpLayoutState* round = from_props(text, 1920, 1080, "ink");
        check("V-O1-6 round-trip is exact (serialisation identical)",
              props(round) == text);
        check("V-O1-6 polished pack namespacing key present",
              text.find("layout.pack.polished.panel.chat.open") !=
                  std::string::npos);
        lp_layout_apply_pack(s, "lcars");
        std::string lcars_text = props(s);
        check("V-O1-6 lcars pack namespacing key present",
              lcars_text.find("layout.pack.lcars.panel.chat.open") !=
                  std::string::npos);
        LpLayoutState* lcars = from_props(lcars_text, 1920, 1080, "ink");
        char key[16];
        lp_layout_pack_key(lcars, key, sizeof(key));
        check("V-O1-6 reloaded lcars state keeps pack lcars",
              std::strcmp(key, "lcars") == 0);
        lp_layout_destroy(s);
        lp_layout_destroy(round);
        lp_layout_destroy(lcars);
    }

    /* ---- V-O1-7: fail-open ---- */
    o1Run++;
    {
        std::string future =
            "layout.schemaVersion=99\nlayout.packKey=nope\n"
            "layout.pack.bad.panel.open=maybe\n";
        LpLayoutState* loaded99 = from_props(future, 1920, 1080, "ink");
        LpLayoutState* def = make_state("polished", 1920, 1080);
        check("V-O1-7 schemaVersion 99 loads whole-layout defaults",
              props(loaded99) == props(def));
        std::string junk = props(def);
        junk += "layout.pack.polished.panel.friends.slot=SIDEWAYS\n";
        /* Override the friends slot line already in the text:
         * the loader reads the LAST value for a repeated key. */
        junk.replace(junk.find("layout.pack.polished.panel.friends.slot=LEFT"),
                     std::strlen("layout.pack.polished.panel.friends.slot=LEFT"),
                     "layout.pack.polished.panel.friends.slot=SIDEWAYS");
        junk.replace(junk.find("layout.pack.polished.panel.friends.widthDp=320"),
                     std::strlen("layout.pack.polished.panel.friends.widthDp=320"),
                     "layout.pack.polished.panel.friends.widthDp=-50");
        junk += "layout.pack.polished.panel.ghost_panel.open=true\n";
        junk.replace(junk.find("layout.pack.polished.panel.radar.slot=RIGHT"),
                     std::strlen("layout.pack.polished.panel.radar.slot=RIGHT"),
                     "layout.pack.polished.panel.radar.slot=BASE");
        LpLayoutState* loaded = from_props(junk, 1920, 1080, "ink");
        check("V-O1-7 junk map loads to a valid state",
              lp_layout_validate_count(loaded) == 0);
        check("V-O1-7 unknown slot falls back to friends default LEFT",
              panel(loaded, "friends").slot == LP_DOCK_LEFT);
        LpPanelDef ghost;
        check("V-O1-7 unknown panel id is dropped",
              lp_layout_def_by_id("ghost_panel", &ghost) ==
                  LP_INVALID_ARGUMENT);
        check("V-O1-7 BASE slot falls back to radar default RIGHT",
              panel(loaded, "radar").slot == LP_DOCK_RIGHT);
        check("V-O1-7 negative size clamps (friends width 0..1920)",
              panel(loaded, "friends").width_dp >= 0 &&
                  panel(loaded, "friends").width_dp <= 1920);
        lp_layout_destroy(loaded99);
        lp_layout_destroy(def);
        lp_layout_destroy(loaded);
    }

    /* ---- V-O1-8: pack switch ---- */
    o1Run++;
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        lp_layout_apply_pack(s0, "lcars");
        char key[16];
        lp_layout_pack_key(s0, key, sizeof(key));
        check("V-O1-8 pack switch lands on lcars",
              std::strcmp(key, "lcars") == 0);
        check("V-O1-8 chat stays open across the switch",
              panel(s0, "chat").open == 1);
        check("V-O1-8 friends stays open across the switch",
              panel(s0, "friends").open == 1);
        check("V-O1-8 radar stays open across the switch",
              panel(s0, "radar").open == 1);
        check("V-O1-8 friends re-derives to the 240-dp minimum",
              panel(s0, "friends").width_dp == 240);
        check("V-O1-8 chat keeps its 120-dp height",
              panel(s0, "chat").height_dp == 120);
        lp_layout_destroy(s0);
    }

    /* ---- V-O1-9: Zen round-trip ---- */
    o1Run++;
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        std::string before = props(s0);
        lp_layout_set_zen(s0, 1);
        check("V-O1-9 zen on gives fraction 1.0",
              nearf(fraction(s0), 1.0f, 1e-6f));
        check("V-O1-9 zen on shows no visible panel",
              lp_layout_visible_count(s0) == 0);
        check("V-O1-9 zen on hides chrome rects",
              lp_layout_chrome_rect_count(s0) == 0);
        lp_layout_set_zen(s0, 0);
        check("V-O1-9 zen off restores the identical state",
              props(s0) == before);
        lp_layout_destroy(s0);
    }

    /* ---- V-O1-10: registry completeness ---- */
    o1Run++;
    {
        check("V-O1-10 registry size is 32",
              lp_layout_registry_count() == 32);
        static const char* codes[] = {
            "1010", "1020", "1030", "1040", "1050", "1060",
            "2010", "2020", "2030", "2040", "2050",
            "3010", "3020", "3030", "3040",
            "4020", "4030", "5010", "5020", "5030", "5040",
        };
        int coded = 0;
        int extras = 0;
        int extras_codeless = 1;
        int ids_distinct = 1;
        int defaults_allowed = 1;
        for (int i = 0; i < 32; i++) {
            LpPanelDef def;
            lp_layout_panel_def(i, &def);
            if (def.code[0] != '\0') {
                coded++;
            } else {
                extras++;
                if (!def.bridge_extra) extras_codeless = 0;
            }
            for (int j = 0; j < i; j++) {
                LpPanelDef other;
                lp_layout_panel_def(j, &other);
                if (std::strcmp(def.id, other.id) == 0) ids_distinct = 0;
            }
            if ((def.allowed_slots & (1u << (unsigned)def.default_slot)) == 0) {
                defaults_allowed = 0;
            }
        }
        check("V-O1-10 21 design screens carry codes",
              coded == 21);
        check("V-O1-10 11 bridge extras, all codeless",
              extras == 11 && extras_codeless == 1);
        check("V-O1-10 all 21 canonical codes present",
              [&]() {
                  for (int i = 0; i < 21; i++) {
                      int found = 0;
                      for (int j = 0; j < 32; j++) {
                          LpPanelDef def;
                          lp_layout_panel_def(j, &def);
                          if (std::strcmp(def.code, codes[i]) == 0) found = 1;
                      }
                      if (!found) return 0;
                  }
                  return 1;
              }() == 1);
        check("V-O1-10 panel ids are distinct",
              ids_distinct == 1);
        check("V-O1-10 every default slot is allowed",
              defaults_allowed == 1);
        LpPanelDef login;
        check("V-O1-10 LOGIN is not registered (D-O1-4)",
              lp_layout_def_by_id("login", &login) == LP_INVALID_ARGUMENT);
        LpPanelDef nearby;
        check("V-O1-10 NEARBY is not a panel (alias of RADAR)",
              lp_layout_def_by_id("nearby", &nearby) == LP_INVALID_ARGUMENT);
    }

    /* ---- V-O1-11: reserved slots ---- */
    o1Run++;
    {
        int top_claims = 0;
        int bottom_claims = 0;
        int base_claims = 0;
        char bottom_id[32] = "";
        char base_id[32] = "";
        for (int i = 0; i < 32; i++) {
            LpPanelDef def;
            lp_layout_panel_def(i, &def);
            if (def.default_slot == LP_DOCK_TOP) top_claims++;
            if (def.default_slot == LP_DOCK_BOTTOM) {
                bottom_claims++;
                std::strncpy(bottom_id, def.id, sizeof(bottom_id) - 1);
            }
            if (def.default_slot == LP_DOCK_BASE) {
                base_claims++;
                std::strncpy(base_id, def.id, sizeof(base_id) - 1);
            }
        }
        check("V-O1-11 nothing claims TOP by default",
              top_claims == 0);
        check("V-O1-11 only chat claims BOTTOM",
              bottom_claims == 1 && std::strcmp(bottom_id, "chat") == 0);
        check("V-O1-11 only world_3d claims BASE",
              base_claims == 1 && std::strcmp(base_id, "world_3d") == 0);
        LpLayoutState* s = make_state("polished", 1920, 1080);
        LpRect rect;
        check("V-O1-11 world_3d has no on-screen rect",
              lp_layout_panel_rect(s, "world_3d", &rect) == 0);
        check("V-O1-11 chat can never close (permanent chrome)",
              [&]() {
                  LpPanelDef def;
                  lp_layout_def_by_id("chat", &def);
                  return def.can_close == 0;
              }() == 1);
        lp_layout_destroy(s);
    }

    /* ---- V-O1-12: narrow viewport ---- */
    o1Run++;
    {
        LpViewport narrow;
        narrow.width_px = 700;
        narrow.height_px = 1080;
        check("V-O1-12 700-dp viewport reports NARROW",
              lp_layout_viewport_class(narrow) == LP_VIEWPORT_NARROW);
        LpLayoutState* s = make_state("polished", 700, 1080);
        check("V-O1-12 friends collapses to the 240-dp minimum",
              panel(s, "friends").width_dp == 240);
        LpPanelState radar = panel(s, "radar");
        check("V-O1-12 radar floats instead of clipping",
              radar.slot == LP_DOCK_FLOATING);
        check("V-O1-12 radar float rect exists",
              radar.has_float_rect == 1);
        check("V-O1-12 radar float rect stays inside the viewport",
              radar.float_rect.x_dp + radar.float_rect.width_dp <= 700 &&
                  radar.float_rect.y_dp + radar.float_rect.height_dp <= 1080);
        LpViewport wide;
        wide.width_px = 720;
        wide.height_px = 1080;
        check("V-O1-12 720-dp viewport reports WIDE (breakpoint)",
              lp_layout_viewport_class(wide) == LP_VIEWPORT_WIDE);
        lp_layout_destroy(s);
    }

    /* ---- V-O1-13: floating clamp ---- */
    o1Run++;
    {
        LpViewport vp;
        vp.width_px = 1920;
        vp.height_px = 1080;
        LpRect half_off = {1800, 900, 480, 360};
        LpRect clamped;
        lp_layout_clamp_float_rect(half_off, vp, &clamped);
        check("V-O1-13 half-off rect pulls to (1440,720,480,360)",
              rect_eq(clamped, 1440, 720, 480, 360));
        LpRect oversize = {-100, -50, 3000, 2000};
        lp_layout_clamp_float_rect(oversize, vp, &clamped);
        check("V-O1-13 oversize rect shrinks to the viewport",
              rect_eq(clamped, 0, 0, 1920, 1080));
        LpLayoutState* s = make_state("polished", 1920, 1080);
        lp_layout_float_panel(s, "teleport", half_off);
        LpPanelState tele = panel(s, "teleport");
        check("V-O1-13 floatPanel clamps teleport to (1440,720,480,360)",
              tele.has_float_rect == 1 &&
                  rect_eq(tele.float_rect, 1440, 720, 480, 360));
        lp_layout_destroy(s);
    }

    /* ---- V-O1-14: the whole vector set ran ---- */
    /* The trunk evaluates the count BEFORE incrementing the
     * 14th call, so 13 vectors ran before this one. */
    int vectors_before = o1Run;
    o1Run++;
    check("V-O1-14 all 13 layout vectors ran", vectors_before == 13);

    std::printf("o1_layout_harness: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
