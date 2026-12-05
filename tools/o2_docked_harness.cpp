/*
 * o2_docked_harness — non-Qt check of the linkpoint-base C ABI
 * O2 DOCKED SESSION WINDOW surface (mirror cycle 125, Dec 4,
 * 2026: linkpoint-pc remote main ee11e998, "O2 docked session
 * window — Swing adapter over the O1 layout model + SelfTest
 * vectors V-O2-1..V-O2-12", local eb41fed; updated by mirror
 * cycle 137 (Dec 4, 2026: linkpoint-pc remote main e044a841 —
 * the docked window is now the default, the session window
 * opens maximised in docked mode, and the docked root feeds
 * live resizes into the model — V-O2-1 re-pinned to default
 * ON, V-O2-13 live resize + maximised open added, V-O2-14
 * is the meta vector); updated by mirror cycle 145 (Dec 4,
 * 2026: be19cf5b slice 7 / O4 pass 2 — the migrated set
 * grows 10 -> 24, the strip shrinks to asset_upload alone,
 * a closed migrated panel's home is the PANELS launcher
 * (LP_DOCKED_HOME_LAUNCHER, before the floating-default
 * arm), mute_list defaults FLOATING — V-O2-3 / V-O2-4 /
 * V-O2-6 / V-O2-10 updated to the new truth).
 * layout/swing/PcDockedWindow.kt NEW +604, PcLayoutModel.kt +7
 * (floatRect gated on open), Main.kt +159/- (wiring +
 * raisePanel fix), AppConfig.kt +10 (layout.docked.enabled
 * flag)). The pure adapter decisions (the 25 tab slots, the
 * flag parse, the V-O2-4 home chains, dialog visibility +
 * rect, raise, chat modes, minimap corner, guarded-builder
 * texts) are computed by the stub FOR REAL and are checked
 * against the trunk's SelfTest vectors, transcribed
 * number-for-number below. The live Qt widgets (docked root,
 * floating QDialogs, guarded builders) are shell-side; the
 * vectors check the decisions they must follow. The real .so
 * must reproduce the same numbers; these vectors are its
 * conformance suite.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * the flag defaults ON since the 2026-12-04 modernization
 * and only exactly "false" turns it off (Kotlin
 * != "false": "True" and "1" are ON, and a missing key
 * loads ON); every one of
 * the 25 tab slots has exactly one home and none is NOWHERE,
 * but a closed floating panel maps NOWHERE in the LIVE slot
 * (its FLOATING home is a raise target, not a live location);
 * STRIP is checked BEFORE the floating-default arm, but
 * since O4 pass 2 (mirror cycle 145) no registry panel
 * reaches the strip any more — the only strip id is the
 * non-registry extra asset_upload, and a closed migrated
 * panel's home is the PANELS launcher (LAUNCHER), checked
 * before the floating-default arm, so the migrated
 * profile/transactions/mute_list map LAUNCHER when closed;
 * the four migrated floating panels are NOT built
 * until floated; a closed panel carries NO float rect (the O2
 * +7 loader gate — a closed panel whose def floats no longer
 * loads a centred rect the default state does not have);
 * raising a closed floating panel must re-read the state
 * after opening it, or the first raise shows no dialog
 * (V-O2-11); Zen never mutates panels; the strip takes a
 * fixed 240-dp band the model does not own; the 3D fallback
 * is the M5.1 "could not start" note, not a crash.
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

static LpLayoutDockedHome home(LpLayoutState* state, const char* id) {
    return lp_layout_docked_home(state, id, 1);
}

static LpLayoutDockedHome live_home(LpLayoutState* state, const char* id) {
    return lp_layout_docked_live_home(state, id, 1);
}

int main() {
    std::printf("O2 docked session window harness\n");
    int o2Run = 0;

    /* ---- V-O2-1: flag default + AppConfig round-trip ----
     * UPDATED by the 2026-12-04 modernization programme
     * (mirror cycle 137): the docked window is now the
     * DEFAULT experience — a fresh config and a missing key
     * both load docked ON, while an explicitly stored "false"
     * (the tabbed fallback) round-trips and is honoured. */
    o2Run++;
    check("V-O2-1 flag default on (dockedLayoutEnabled true)",
          lp_layout_docked_enabled_default() == 1);
    {
        char buf[64];
        size_t len = 0;
        LpStatus st = lp_layout_docked_enabled_serialize(
            1, buf, sizeof(buf), &len);
        check("V-O2-1 serialize(true) is the layout.docked.enabled line",
              st == LP_OK &&
                  std::strcmp(buf, "layout.docked.enabled=true\n") == 0);
    }
    {
        char buf[64];
        LpStatus st = lp_layout_docked_enabled_serialize(
            0, buf, sizeof(buf), nullptr);
        check("V-O2-1 serialize(false) is the layout.docked.enabled line",
              st == LP_OK &&
                  std::strcmp(buf, "layout.docked.enabled=false\n") == 0);
    }
    check("V-O2-1 parse(\"true\") is on",
          lp_layout_docked_enabled_parse("true") == 1);
    check("V-O2-1 parse(\"false\") is off",
          lp_layout_docked_enabled_parse("false") == 0);
    check("V-O2-1 parse(NULL) is on (a missing key loads true)",
          lp_layout_docked_enabled_parse(nullptr) == 1);
    check("V-O2-1 parse(\"\") is on",
          lp_layout_docked_enabled_parse("") == 1);
    check("V-O2-1 parse(\"True\") is on (Kotlin != \"false\" is exact)",
          lp_layout_docked_enabled_parse("True") == 1);
    check("V-O2-1 parse(\"1\") is on",
          lp_layout_docked_enabled_parse("1") == 1);
    {
        /* Round-trip: serialize(true), read the value back, parse it. */
        char buf[64];
        lp_layout_docked_enabled_serialize(1, buf, sizeof(buf), nullptr);
        const char* eq = std::strchr(buf, '=');
        std::string value = eq != nullptr ? std::string(eq + 1) : "";
        if (!value.empty() && value[value.size() - 1] == '\n') {
            value.erase(value.size() - 1);
        }
        check("V-O2-1 serialize(true) then parse round-trips on",
              lp_layout_docked_enabled_parse(value.c_str()) == 1);
    }
    {
        /* Round-trip: serialize(false), read the value back — an
         * explicitly stored "false" is honoured forever. */
        char buf[64];
        lp_layout_docked_enabled_serialize(0, buf, sizeof(buf), nullptr);
        const char* eq = std::strchr(buf, '=');
        std::string value = eq != nullptr ? std::string(eq + 1) : "";
        if (!value.empty() && value[value.size() - 1] == '\n') {
            value.erase(value.size() - 1);
        }
        check("V-O2-1 serialize(false) then parse round-trips off",
              lp_layout_docked_enabled_parse(value.c_str()) == 0);
    }

    /* ---- V-O2-2: flag-on root is the docked root, never the tabbed pane ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        check("V-O2-2 world_3d home is BASE",
              home(s, "world_3d") == LP_DOCKED_HOME_BASE);
        check("V-O2-2 chat home is DOCKED",
              home(s, "chat") == LP_DOCKED_HOME_DOCKED);
        check("V-O2-2 friends home is DOCKED",
              home(s, "friends") == LP_DOCKED_HOME_DOCKED);
        check("V-O2-2 radar home is DOCKED",
              home(s, "radar") == LP_DOCKED_HOME_DOCKED);
        check("V-O2-2 map home is CORNER (closed map lives in the corner)",
              home(s, "map") == LP_DOCKED_HOME_CORNER);
        check("V-O2-2 chat.im home is CHAT_MODE, a mode — never a tab",
              home(s, "chat.im") == LP_DOCKED_HOME_CHAT_MODE);
        check("V-O2-2 visible count is 3 (chat+friends+radar; BASE is not counted)",
              lp_layout_visible_count(s) == 3);
        LpRect r;
        check("V-O2-2 chat has a dock rect",
              lp_layout_panel_rect(s, "chat", &r) == 1);
        check("V-O2-2 friends has a dock rect",
              lp_layout_panel_rect(s, "friends", &r) == 1);
        check("V-O2-2 radar has a dock rect",
              lp_layout_panel_rect(s, "radar", &r) == 1);
        check("V-O2-2 minimap corner shows while the Map panel is closed",
              lp_layout_docked_minimap_corner_shown(s) == 1);
        check("V-O2-2 no floating dialog is visible before any float",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-3: default-open set through the adapter ----
     * UPDATED by be19cf5b slice 7 / O4 pass 2 (mirror cycle
     * 145): Groups migrated out of the strip (it is a
     * launcher panel now) and Asset Upload is the only
     * strip id left, at index 0. */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        check("V-O2-3 chat is BOTTOM",
              panel(s, "chat").slot == LP_DOCK_BOTTOM);
        check("V-O2-3 friends is LEFT",
              panel(s, "friends").slot == LP_DOCK_LEFT);
        check("V-O2-3 radar is RIGHT",
              panel(s, "radar").slot == LP_DOCK_RIGHT);
        check("V-O2-3 unobstructed fraction still 0.558",
              nearf(fraction(s), 0.558f, 0.002f));
        check("V-O2-3 Groups is a launcher panel now, not in the strip (index -1)",
              lp_layout_docked_legacy_strip_index("groups") == -1 &&
                  lp_layout_docked_is_migrated("groups") == 1);
        check("V-O2-3 Asset Upload is the only strip id left (index 0)",
              lp_layout_docked_legacy_strip_index("asset_upload") == 0);
        check("V-O2-3 offers is migrated, never in the strip",
              lp_layout_docked_legacy_strip_index("offers") == -1);
        check("V-O2-3 chat.im is migrated, never in the strip",
              lp_layout_docked_legacy_strip_index("chat.im") == -1);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-4: tab-count parity — every tab slot has exactly one home ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        int nowhere = 0;
        for (int i = 0; i < lp_layout_docked_tab_count(); i++) {
            char id[32];
            lp_layout_docked_tab_id(i, id, sizeof(id));
            LpLayoutDockedHome h = home(s, id);
            if (h == LP_DOCKED_HOME_NOWHERE) nowhere++;
            char name[96];
            std::snprintf(name, sizeof(name),
                          "V-O2-4 tab %s has exactly one home", id);
            check(name, h != LP_DOCKED_HOME_NOWHERE);
        }
        check("V-O2-4 tab count is 25 (26 addTab calls; the 26th is the 3D fallback)",
              lp_layout_docked_tab_count() == 25);
        check("V-O2-4 no tab slot maps NOWHERE",
              nowhere == 0);
        check("V-O2-4 open non-floating panels are DOCKED (chat/friends/radar)",
              home(s, "chat") == LP_DOCKED_HOME_DOCKED &&
                  home(s, "friends") == LP_DOCKED_HOME_DOCKED &&
                  home(s, "radar") == LP_DOCKED_HOME_DOCKED);
        check("V-O2-4 the four floating panels' home is LAUNCHER when closed (the PANELS launcher raises them; the dialog is what the raise opens)",
              home(s, "offers") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "settings") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "camera") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "voice") == LP_DOCKED_HOME_LAUNCHER);
        check("V-O2-4 the four floating panels map NOWHERE in the LIVE slot (closed = HIDDEN)",
              live_home(s, "offers") == LP_DOCKED_HOME_NOWHERE &&
                  live_home(s, "settings") == LP_DOCKED_HOME_NOWHERE &&
                  live_home(s, "camera") == LP_DOCKED_HOME_NOWHERE &&
                  live_home(s, "voice") == LP_DOCKED_HOME_NOWHERE);
        check("V-O2-4 STRIP is checked first, but since O4 pass 2 the migrated profile/transactions/mute_list map LAUNCHER when closed (their home is the PANELS launcher), not STRIP and not FLOATING",
              home(s, "profile") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "transactions") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "mute_list") == LP_DOCKED_HOME_LAUNCHER);
        check("V-O2-4 the closed groups/inventory panels map LAUNCHER too (docked-default migrated panels raise from the launcher)",
              home(s, "groups") == LP_DOCKED_HOME_LAUNCHER &&
                  home(s, "inventory") == LP_DOCKED_HOME_LAUNCHER);
        check("V-O2-4 the migrated profile/transactions/mute_list map NOWHERE in the LIVE slot (closed = HIDDEN; the launcher is a raise target, not a live location)",
              live_home(s, "profile") == LP_DOCKED_HOME_NOWHERE &&
                  live_home(s, "transactions") == LP_DOCKED_HOME_NOWHERE &&
                  live_home(s, "mute_list") == LP_DOCKED_HOME_NOWHERE);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-5: 3D guard fallback (the 26th addTab call) ---- */
    o2Run++;
    {
        char buf[256];
        LpStatus st = lp_layout_docked_unavailable_text(
            "world_3d", 1, buf, sizeof(buf));
        check("V-O2-5 the 3D guard is the honest 'could not start' note (M5.1 verbatim, Linux log path)",
              st == LP_OK &&
                  std::strcmp(buf, "The 3D view could not start on this machine — see "
                                   "~/.config/linkpoint/linkpoint.log. Everything else "
                                   "works.") == 0);
        st = lp_layout_docked_unavailable_text("inventory", 1, buf,
                                               sizeof(buf));
        check("V-O2-5 a throwing panel builder yields the 'could not start' placeholder",
              st == LP_OK &&
                  std::strcmp(buf, "The Inventory panel could not start — see "
                                   "~/.config/linkpoint/linkpoint.log. Everything else "
                                   "works.") == 0);
        st = lp_layout_docked_unavailable_text("inventory", 0, buf,
                                               sizeof(buf));
        check("V-O2-5 a missing builder yields the 'not available' placeholder",
              st == LP_OK &&
                  std::strcmp(buf, "The Inventory panel is not available in this build.") == 0);
        st = lp_layout_docked_unavailable_text("world_3d", 0, buf,
                                               sizeof(buf));
        check("V-O2-5 the 3D view with no builder is 'not available'",
              st == LP_OK &&
                  std::strcmp(buf, "The 3D view panel is not available in this build.") == 0);
        check("V-O2-5 an unknown id is LP_INVALID_ARGUMENT",
              lp_layout_docked_unavailable_text("no_such_panel", 0, buf,
                                                sizeof(buf)) ==
                  LP_INVALID_ARGUMENT);
        check("V-O2-5 the world_3d tab title is '3D view'",
              lp_layout_docked_tab_title("world_3d", buf, sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "3D view") == 0);
    }

    /* ---- V-O2-6: close/reopen round-trip through the adapter ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        lp_layout_close_panel(s, "friends");
        check("V-O2-6 friends closes to HIDDEN",
              panel(s, "friends").slot == LP_DOCK_HIDDEN &&
                  panel(s, "friends").open == 0);
        check("V-O2-6 closed friends maps NOWHERE in the live slot",
              live_home(s, "friends") == LP_DOCKED_HOME_NOWHERE);
        check("V-O2-6 closed friends' home is LAUNCHER (migrated, not strip — the launcher raises it)",
              home(s, "friends") == LP_DOCKED_HOME_LAUNCHER);
        LpRect r;
        check("V-O2-6 closed friends leaves the dock tree (no rect)",
              lp_layout_panel_rect(s, "friends", &r) == 0);
        lp_layout_open_panel(s, "friends");
        check("V-O2-6 reopen restores LEFT",
              panel(s, "friends").slot == LP_DOCK_LEFT);
        check("V-O2-6 reopen restores 320 dp width",
              panel(s, "friends").width_dp == 320);
        check("V-O2-6 reopened friends is DOCKED in both home chains",
              home(s, "friends") == LP_DOCKED_HOME_DOCKED &&
                  live_home(s, "friends") == LP_DOCKED_HOME_DOCKED);
        check("V-O2-6 reopened friends is back in the dock tree",
              lp_layout_panel_rect(s, "friends", &r) == 1);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-7: floating dialogs — one handle per panel, close-to-HIDDEN ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        LpRect want;
        want.x_dp = 100;
        want.y_dp = 100;
        want.width_dp = 480;
        want.height_dp = 360;
        LpStatus st = lp_layout_float_panel(s, "offers", want);
        check("V-O2-7 offers floats at (100,100,480,360)",
              st == LP_OK && panel(s, "offers").slot == LP_DOCK_FLOATING &&
                  panel(s, "offers").open == 1 &&
                  rect_eq(panel(s, "offers").float_rect, 100, 100, 480, 360));
        check("V-O2-7 the floated dialog is visible",
              lp_layout_docked_dialog_visible(s, "offers") == 1);
        LpRect got;
        st = lp_layout_docked_float_rect(s, "offers", &got);
        check("V-O2-7 the dialog rect is the model's float rect",
              st == LP_OK && rect_eq(got, 100, 100, 480, 360));
        lp_layout_close_panel(s, "offers");
        check("V-O2-7 close moves offers to HIDDEN",
              panel(s, "offers").slot == LP_DOCK_HIDDEN &&
                  panel(s, "offers").open == 0);
        check("V-O2-7 the closed dialog is hidden",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        check("V-O2-7 a closed panel carries NO float rect (canonical closed shape)",
              panel(s, "offers").has_float_rect == 0);
        check("V-O2-7 close keeps the saved rect for reopening",
              panel(s, "offers").has_prev_float_rect == 1 &&
                  rect_eq(panel(s, "offers").prev_float_rect, 100, 100, 480, 360));
        lp_layout_open_panel(s, "offers");
        check("V-O2-7 reopen restores FLOATING at the saved rect",
              panel(s, "offers").slot == LP_DOCK_FLOATING &&
                  rect_eq(panel(s, "offers").float_rect, 100, 100, 480, 360));
        check("V-O2-7 the reopened dialog is visible again",
              lp_layout_docked_dialog_visible(s, "offers") == 1);
        lp_layout_float_panel(s, "settings", want);
        lp_layout_float_panel(s, "camera", want);
        lp_layout_float_panel(s, "voice", want);
        check("V-O2-7 settings/camera/voice each float with a visible dialog",
              lp_layout_docked_dialog_visible(s, "settings") == 1 &&
                  lp_layout_docked_dialog_visible(s, "camera") == 1 &&
                  lp_layout_docked_dialog_visible(s, "voice") == 1);
        check("V-O2-7 world_3d cannot float (LP_INVALID_ARGUMENT)",
              lp_layout_docked_float_rect(s, "world_3d", &got) ==
                  LP_INVALID_ARGUMENT);
        check("V-O2-7 an unknown id cannot float (LP_INVALID_ARGUMENT)",
              lp_layout_docked_float_rect(s, "no_such_panel", &got) ==
                  LP_INVALID_ARGUMENT);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-8: Zen round-trip through the adapter ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        LpRect want;
        want.x_dp = 100;
        want.y_dp = 100;
        want.width_dp = 480;
        want.height_dp = 360;
        lp_layout_float_panel(s, "offers", want);
        std::string before = props(s);
        lp_layout_set_zen(s, 1);
        check("V-O2-8 Zen ON leaves no visible panel (only the BASE in the root)",
              lp_layout_visible_count(s) == 0);
        check("V-O2-8 Zen ON hides the floating dialog",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        check("V-O2-8 Zen ON hides the minimap corner",
              lp_layout_docked_minimap_corner_shown(s) == 0);
        LpRect r;
        check("V-O2-8 Zen ON leaves friends with no rect",
              lp_layout_panel_rect(s, "friends", &r) == 0);
        lp_layout_set_zen(s, 0);
        check("V-O2-8 Zen OFF restores the exact pre-Zen state",
              props(s) == before);
        check("V-O2-8 Zen OFF re-shows the floating dialog",
              lp_layout_docked_dialog_visible(s, "offers") == 1);
        check("V-O2-8 Zen OFF shows the minimap corner again",
              lp_layout_docked_minimap_corner_shown(s) == 1);
        check("V-O2-8 Zen OFF puts friends back in the dock tree",
              lp_layout_panel_rect(s, "friends", &r) == 1);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-9: persistence round-trip through the adapter's file ---- */
    o2Run++;
    {
        LpLayoutState* s0 = make_state("polished", 1920, 1080);
        lp_layout_open_panel(s0, "inventory");
        LpRect tele;
        tele.x_dp = 200;
        tele.y_dp = 200;
        tele.width_dp = 480;
        tele.height_dp = 360;
        lp_layout_float_panel(s0, "teleport", tele);
        lp_layout_close_panel(s0, "friends");
        std::string text = props(s0);
        LpLayoutState* loaded = from_props(text, 1920, 1080, "ink");
        check("V-O2-9 a non-trivial state round-trips equal (inventory open, teleport floating, friends closed)",
              props(loaded) == text);
        check("V-O2-9 the loaded inventory is open",
              panel(loaded, "inventory").open == 1);
        check("V-O2-9 the loaded teleport floats at (200,200,480,360)",
              panel(loaded, "teleport").slot == LP_DOCK_FLOATING &&
                  rect_eq(panel(loaded, "teleport").float_rect, 200, 200, 480, 360));
        check("V-O2-9 the loaded friends is closed (HIDDEN)",
              panel(loaded, "friends").slot == LP_DOCK_HIDDEN &&
                  panel(loaded, "friends").open == 0);
        lp_layout_destroy(s0);
        lp_layout_destroy(loaded);
        /* Garbage keys and a bad unicode escape both load defaults (fail-open). */
        LpLayoutState* def = make_state("polished", 1920, 1080);
        std::string def_text = props(def);
        LpLayoutState* garbage = from_props(
            "garbage line with no equals sign\nlayout.chat.slot=nowhere\n",
            1920, 1080, "ink");
        check("V-O2-9 garbage keys load the defaults",
              props(garbage) == def_text);
        lp_layout_destroy(garbage);
        LpLayoutState* corrupt = from_props(
            "layout.chat.slot=\\\\uZZZZ\n", 1920, 1080, "ink");
        check("V-O2-9 a bad unicode escape loads the defaults",
              props(corrupt) == def_text);
        lp_layout_destroy(corrupt);
        /* The O2 +7 gate: a closed floating panel's persisted
         * float keys are NOT loaded as a float rect. */
        LpLayoutState* gated = from_props(
            "layout.packKey=polished\n"
            "layout.pack.polished.panel.offers.open=false\n"
            "layout.pack.polished.panel.offers.slot=FLOATING\n"
            "layout.pack.polished.panel.offers.floatXdp=100\n"
            "layout.pack.polished.panel.offers.floatYdp=100\n"
            "layout.pack.polished.panel.offers.floatWidthDp=480\n"
            "layout.pack.polished.panel.offers.floatHeightDp=360\n",
            1920, 1080, "ink");
        check("V-O2-9 a closed floating panel loads with NO float rect (the O2 gate)",
              panel(gated, "offers").slot == LP_DOCK_HIDDEN &&
                  panel(gated, "offers").has_float_rect == 0);
        lp_layout_destroy(gated);
        /* A closed floating panel round-trips its saved rect
         * through the prev keys, and reopening restores it. */
        LpLayoutState* s1 = make_state("polished", 1920, 1080);
        LpRect off;
        off.x_dp = 100;
        off.y_dp = 100;
        off.width_dp = 480;
        off.height_dp = 360;
        lp_layout_float_panel(s1, "offers", off);
        lp_layout_close_panel(s1, "offers");
        LpLayoutState* reloaded =
            from_props(props(s1), 1920, 1080, "ink");
        check("V-O2-9 a closed floating panel round-trips its saved rect in the prev keys",
              panel(reloaded, "offers").has_prev_float_rect == 1 &&
                  rect_eq(panel(reloaded, "offers").prev_float_rect, 100, 100, 480, 360));
        lp_layout_open_panel(reloaded, "offers");
        check("V-O2-9 reopening the reloaded panel restores FLOATING at the saved rect",
              panel(reloaded, "offers").slot == LP_DOCK_FLOATING &&
                  rect_eq(panel(reloaded, "offers").float_rect, 100, 100, 480, 360));
        lp_layout_destroy(s1);
        lp_layout_destroy(reloaded);
        lp_layout_destroy(def);
    }

    /* ---- V-O2-10: guarded-builder drill (the M5.1 lesson, adapter-side)
     * UPDATED by be19cf5b slice 7 / O4 pass 2 (mirror cycle
     * 145): inventory is a launcher panel now, not a strip
     * slot — the guarded builder yields the honest
     * placeholder there, the window still opens, and the
     * builder runs exactly once (cached placeholder, no
     * re-log — the once-only cache is pinned by
     * lp_layout_guarded_* in the O4 harness). */
    o2Run++;
    {
        char buf[256];
        LpStatus st = lp_layout_docked_unavailable_text(
            "inventory", 1, buf, sizeof(buf));
        check("V-O2-10 a throwing inventory builder yields the honest placeholder text",
              st == LP_OK &&
                  std::strcmp(buf, "The Inventory panel could not start — see "
                                   "~/.config/linkpoint/linkpoint.log. Everything else "
                                   "works.") == 0);
        check("V-O2-10 the inventory is a launcher panel now, not in the strip (index -1)",
              lp_layout_docked_legacy_strip_index("inventory") == -1 &&
                  lp_layout_docked_is_migrated("inventory") == 1);
        st = lp_layout_docked_unavailable_text("teleport", 0, buf,
                                               sizeof(buf));
        check("V-O2-10 a builder-less registry panel falls back to its registry title",
              st == LP_OK &&
                  std::strcmp(buf, "The TELEPORT panel is not available in this build.") == 0);
        check("V-O2-10 the chat.im tab title is 'Messages'",
              lp_layout_docked_tab_title("chat.im", buf, sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "Messages") == 0);
    }

    /* ---- V-O2-11: raise from closed opens the floating dialog ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        check("V-O2-11 no floating dialog exists before the raise",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        int floating = 0;
        LpStatus st = lp_layout_docked_raise_panel(s, "offers", &floating);
        check("V-O2-11 raise of a closed offers panel reports FLOATING (the re-read)",
              st == LP_OK && floating == 1);
        check("V-O2-11 the raised panel is open in FLOATING",
              panel(s, "offers").open == 1 &&
                  panel(s, "offers").slot == LP_DOCK_FLOATING);
        check("V-O2-11 the raised dialog is visible on first raise",
              lp_layout_docked_dialog_visible(s, "offers") == 1);
        LpRect got;
        st = lp_layout_docked_float_rect(s, "offers", &got);
        check("V-O2-11 the raised dialog has the pack floating size (480x360)",
              st == LP_OK && got.width_dp == 480 && got.height_dp == 360);
        std::string raised = props(s);
        lp_layout_close_panel(s, "offers");
        check("V-O2-11 close hides the dialog again",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        st = lp_layout_docked_raise_panel(s, "offers", &floating);
        check("V-O2-11 re-raise re-shows the dialog (same handle, same rect)",
              st == LP_OK && floating == 1 &&
                  lp_layout_docked_dialog_visible(s, "offers") == 1 &&
                  props(s) == raised);
        check("V-O2-11 raise of an unknown id is LP_INVALID_ARGUMENT",
              lp_layout_docked_raise_panel(s, "no_such_panel", &floating) ==
                  LP_INVALID_ARGUMENT);
        std::string before_friends = props(s);
        st = lp_layout_docked_raise_panel(s, "friends", &floating);
        check("V-O2-11 raising an already-open docked panel is a no-op (not floating, state unchanged)",
              st == LP_OK && floating == 0 && props(s) == before_friends);
        lp_layout_destroy(s);
    }

    /* ---- V-O2-13: live resize + maximised open
     * (modernization 2026-12-04, mirror cycle 137 — the PC's
     * V-O2-12, translated: resizeViewport(1600, 900) moves
     * the model viewport and re-lays the docks at the new
     * size; same-size and 0x0 resizes are no-ops; panel
     * slots survive. The BASE has no panel rect (it is the
     * unobstructed area), so the re-lay is observed through
     * the chat dock rect and the minimap corner rect, both
     * of which derive from the stored viewport.) ---- */
    o2Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        check("V-O2-13 docked mode opens maximised; tabbed keeps 880x560",
              lp_layout_docked_open_maximised(1) == 1 &&
                  lp_layout_docked_open_maximised(0) == 0 &&
                  LP_LAYOUT_DOCKED_FALLBACK_WIDTH_DP == 880 &&
                  LP_LAYOUT_DOCKED_FALLBACK_HEIGHT_DP == 560);
        LpRect chat_before;
        check("V-O2-13 chat dock rect at 1920x1080 is (0, 960, 1920, 120)",
              lp_layout_panel_rect(s, "chat", &chat_before) == 1 &&
                  rect_eq(chat_before, 0, 960, 1920, 120));
        int changed = lp_layout_docked_resize_viewport(s, 1600, 900);
        check("V-O2-13 resizeViewport(1600, 900) reports a change",
              changed == 1);
        LpRect chat_after;
        check("V-O2-13 the chat dock re-lays at the new size (0, 780, 1600, 120)",
              lp_layout_panel_rect(s, "chat", &chat_after) == 1 &&
                  rect_eq(chat_after, 0, 780, 1600, 120));
        LpRect corner;
        check("V-O2-13 the minimap corner follows the viewport (1408, 588, 192, 192)",
              lp_layout_chrome_rect_at(s, 1, &corner) == LP_OK &&
                  rect_eq(corner, 1408, 588, 192, 192));
        LpRect friends_rect;
        check("V-O2-13 friends keeps its LEFT slot at the new size (0, 56, 320, 724)",
              panel(s, "friends").slot == LP_DOCK_LEFT &&
                  lp_layout_panel_rect(s, "friends", &friends_rect) == 1 &&
                  rect_eq(friends_rect, 0, 56, 320, 724));
        check("V-O2-13 panel slots survive the resize (chat BOTTOM, radar RIGHT)",
              panel(s, "chat").slot == LP_DOCK_BOTTOM &&
                  panel(s, "radar").slot == LP_DOCK_RIGHT);
        check("V-O2-13 a same-size resize is a no-op",
              lp_layout_docked_resize_viewport(s, 1600, 900) == 0);
        check("V-O2-13 a 0x0 resize is a no-op (a minimising frame reports 0x0)",
              lp_layout_docked_resize_viewport(s, 0, 0) == 0);
        check("V-O2-13 a negative resize is a no-op",
              lp_layout_docked_resize_viewport(s, -100, 900) == 0);
        check("V-O2-13 a NULL-state resize is a no-op",
              lp_layout_docked_resize_viewport(nullptr, 1600, 900) == 0);
        check("V-O2-13 the viewport is still 1600x900 after the no-ops",
              lp_layout_panel_rect(s, "chat", &chat_after) == 1 &&
                  rect_eq(chat_after, 0, 780, 1600, 120));
        lp_layout_destroy(s);
    }

    /* ---- V-O2-14: the whole vector set ran (c84 V20 pattern) ----
     * The count is evaluated BEFORE this vector's own
     * increment (the trunk's o2() evaluates its argument
     * before incrementing): 12 vectors ran before this one. */
    check("V-O2-14 all 12 docked-window vectors ran", o2Run == 12);
    o2Run++;

    std::printf("o2_docked: %d check(s), %d failure(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
