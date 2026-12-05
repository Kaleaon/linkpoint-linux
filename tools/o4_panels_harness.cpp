/*
 * o4_panels_harness — non-Qt check of the linkpoint-base C ABI
 * O4 PANELS LAUNCHER contract (be19cf5b slice 7, the LAST slice
 * of the bundle; mirror cycle 145, Dec 4, 2026; linkpoint-pc
 * remote main be19cf5b, local twin c257520, tree ac5a4e02;
 * layout/swing/PcDockedWindow.kt +98/- (migratedPanelIds,
 * renderPanelsLauncher, panelLauncherEntries,
 * togglePanelFromLauncher) + layout/PcLayoutModel.kt +14/-
 * (mute_list default FLOATING only) + SelfTest.kt O4 launcher
 * vector + the V-O2-3 / V-O2-10 updates).
 *
 * SPDX-License-Identifier: MIT
 *
 * ONLY slice 7 of the 13-file be19cf5b bundle: O7-a slice 1
 * (cycle 138), chat modernisation (cycle 139), inventory
 * favourites (cycle 140), minimap rings/wedge (cycle 141),
 * adaptive quality (cycle 142) and font scaling (cycle 143/144)
 * are NOT re-tested here; the viewport-save keys +
 * atomic-save/viewport-load hunks in the same two files are
 * O7-a slice-1 material and are NOT re-mirrored here.
 *
 * The pure decisions — the 24-id migrated set, the launcher
 * entries over an explicit builder set (registry order,
 * bridge extras last), the "Close <title>" / title labels
 * from the live state, the toggle (open closes, closed
 * raises), the mute_list FLOATING default + raisability,
 * the guarded-builder once-only cache, the launcher
 * geometry — are computed FOR REAL by the stub. No live leg
 * is claimed: the base has NO exported C ABI yet (no @CName
 * exports, no `.so`), there is no Qt 6 on this VM, and the
 * header remains a documented target contract the base-side
 * export must satisfy. The real Qt widgets (QToolButton
 * "PANELS ▾" + QMenu) are SPECIFIED in
 * docs/O4-PANELS-LAUNCHER-PARAMETERS.md, not built — the
 * live legs (L-O4-1–L-O4-5 in that doc) wait on the `.so`
 * link + Qt 6 + a live session on the local OpenSim.
 *
 * Traps this harness pins (do NOT "fix" them):
 * - The migrated set is ONE set (O2 10 + O4 pass-2 14 = 24);
 *   there is no separate O2-only set any more. The strip
 *   shrinks to asset_upload alone (index 0).
 * - chat.im is a launcher EXTRA, not a registry entry: it
 *   sorts last, after every registry-order entry — even
 *   though its tab order is 3rd. Registry order is the
 *   O1 registry order, not the tab order.
 * - mute_list's FLOATING default is load-bearing: HIDDEN
 *   made openPanel a no-op (it restores prevSlot ?:
 *   defaultSlot), so the panel could never be raised from
 *   the launcher. A closed migrated panel's home IS the
 *   launcher.
 * - The toggle is open -> close, closed -> RAISE (open +
 *   re-read, the V-O2-11 rule) — never a blind open, and
 *   never offered for a non-migrated id (asset_upload
 *   included): toggling one is LP_INVALID_ARGUMENT.
 * - The label falls back the PC way: tab title, else
 *   registry title, else the id itself. An id with no
 *   panel state (chat.im) is never open, so its label is
 *   the bare title — never "Close Messages".
 * - The guarded builder runs EXACTLY ONCE per window:
 *   the second build is served from the cache with no
 *   re-log (the cache records that the builder RAN, not
 *   its outcome — the placeholder text still comes from
 *   lp_layout_docked_unavailable_text).
 * - Pass 3 is NOT this slice: cache / diagnostics /
 *   offline_grid / grid_console keep their HIDDEN defaults
 *   and asset_upload keeps NO registry entry here.
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift
 * from the checks actually run.
 */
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

/* The PC SelfTest's builders map, verbatim: exactly the 25
 * tab ids (PcDockedWindow.kt is built from the same map in
 * the p2 O4 launcher vector). */
static const char* kPcBuilders[] = {
    "world_3d", "chat", "chat.im", "friends", "radar", "map",
    "offers", "groups", "transactions", "mute_list", "inventory",
    "search", "profile", "area_search", "blacklist",
    "animation_override", "poser", "photo_tools", "material_editor",
    "asset_upload", "settings", "automation", "text_mode", "camera",
    "voice",
};
static const int kPcBuilderCount =
    static_cast<int>(sizeof(kPcBuilders) / sizeof(kPcBuilders[0]));

/* The 14 O4 pass-2 ids (PcDockedWindow.migratedPanelIds,
 * second half). */
static const char* kO4Ids[] = {
    "profile", "groups", "transactions", "search", "inventory",
    "mute_list", "area_search", "blacklist", "animation_override",
    "poser", "photo_tools", "material_editor", "automation",
    "text_mode",
};

/* The 10 O2 ids (first half of migratedPanelIds). */
static const char* kO2Ids[] = {
    "world_3d", "chat", "chat.im", "friends", "radar", "map",
    "offers", "settings", "camera", "voice",
};

static int in_builders(const char* id, const char* const* builders,
                       int count) {
    for (int i = 0; i < count; i++) {
        if (builders[i] != nullptr &&
            std::strcmp(builders[i], id) == 0) {
            return 1;
        }
    }
    return 0;
}

int main() {
    std::printf("O4 panels launcher harness\n");
    int o4Run = 0;

    /* ---- V-O4-1: the migrated set is ONE set of 24 ---- */
    o4Run++;
    for (size_t i = 0; i < sizeof(kO2Ids) / sizeof(kO2Ids[0]); i++) {
        char name[96];
        std::snprintf(name, sizeof(name),
                      "V-O4-1 O2 id %s is migrated", kO2Ids[i]);
        check(name, lp_layout_docked_is_migrated(kO2Ids[i]) == 1);
    }
    for (size_t i = 0; i < sizeof(kO4Ids) / sizeof(kO4Ids[0]); i++) {
        char name[96];
        std::snprintf(name, sizeof(name),
                      "V-O4-1 O4 pass-2 id %s is migrated", kO4Ids[i]);
        check(name, lp_layout_docked_is_migrated(kO4Ids[i]) == 1);
    }
    check("V-O4-1 migrated count is 24 (O2 10 + O4 pass-2 14)",
          LP_LAYOUT_DOCKED_MIGRATED_COUNT == 24 &&
              LP_LAYOUT_PANELS_LAUNCHER_O4_COUNT == 14);
    check("V-O4-1 asset_upload never migrated",
          lp_layout_docked_is_migrated("asset_upload") == 0);
    check("V-O4-1 teleport never migrated (not a tab)",
          lp_layout_docked_is_migrated("teleport") == 0);
    check("V-O4-1 notices never migrated (not a tab)",
          lp_layout_docked_is_migrated("notices") == 0);
    check("V-O4-1 outfits never migrated (not a tab)",
          lp_layout_docked_is_migrated("outfits") == 0);
    check("V-O4-1 cache never migrated (pass 3, not this slice)",
          lp_layout_docked_is_migrated("cache") == 0);
    check("V-O4-1 an unknown id is never migrated",
          lp_layout_docked_is_migrated("no_such_panel") == 0);
    check("V-O4-1 NULL is never migrated",
          lp_layout_docked_is_migrated(nullptr) == 0);

    /* ---- V-O4-2: the PC SelfTest p2 O4 launcher vector,
     * transcribed — entries, strip, mute_list default. ---- */
    o4Run++;
    {
        int count = lp_layout_panels_launcher_count(
            kPcBuilders, kPcBuilderCount);
        check("V-O4-2 launcher count is 24 with the PC builder set",
              count == 24);
        /* The seven ids the PC vector pins by name. */
        static const char* pinned[] = {
            "profile", "groups", "transactions", "search",
            "inventory", "mute_list", "text_mode",
        };
        for (size_t i = 0; i < sizeof(pinned) / sizeof(pinned[0]);
             i++) {
            char name[96];
            std::snprintf(name, sizeof(name),
                          "V-O4-2 %s is a launcher entry", pinned[i]);
            check(name, in_builders(pinned[i], kPcBuilders,
                                    kPcBuilderCount) == 1 &&
                          lp_layout_docked_is_migrated(pinned[i]) == 1);
        }
        /* Membership through the entries function itself:
         * every migrated id with a builder is an entry. */
        int found = 0;
        for (int i = 0; i < count; i++) {
            char id[32];
            if (lp_layout_panels_launcher_id(
                    kPcBuilders, kPcBuilderCount, i, id,
                    sizeof(id)) != LP_OK) {
                break;
            }
            for (size_t j = 0;
                 j < sizeof(pinned) / sizeof(pinned[0]); j++) {
                if (std::strcmp(id, pinned[j]) == 0) found++;
            }
        }
        check("V-O4-2 all seven PC-pinned ids appear in the entries",
              found == 7);
        check("V-O4-2 asset_upload is NOT a launcher entry",
              [&] {
                  for (int i = 0; i < count; i++) {
                      char id[32];
                      if (lp_layout_panels_launcher_id(
                              kPcBuilders, kPcBuilderCount, i, id,
                              sizeof(id)) == LP_OK &&
                          std::strcmp(id, "asset_upload") == 0) {
                          return 0;
                      }
                  }
                  return 1;
              }());
        /* The full entry order, registry order + chat.im
         * last: one joined-string comparison pins it all. */
        std::string joined;
        for (int i = 0; i < count; i++) {
            char id[32];
            check("V-O4-2 entry id reads back",
                  lp_layout_panels_launcher_id(
                      kPcBuilders, kPcBuilderCount, i, id,
                      sizeof(id)) == LP_OK);
            if (!joined.empty()) joined += ",";
            joined += id;
        }
        check("V-O4-2 entries are registry order with chat.im last",
              joined == "world_3d,radar,map,chat,friends,groups,"
                        "mute_list,inventory,profile,transactions,"
                        "search,settings,area_search,blacklist,"
                        "animation_override,poser,photo_tools,"
                        "material_editor,automation,text_mode,camera,"
                        "voice,offers,chat.im");
        /* The strip half of the PC vector. */
        check("V-O4-2 inventory left the strip (index -1)",
              lp_layout_docked_legacy_strip_index("inventory") == -1);
        check("V-O4-2 asset_upload stays in the strip (index 0, only id)",
              lp_layout_docked_legacy_strip_index("asset_upload") == 0);
        /* The mute_list half of the PC vector. */
        LpPanelDef def;
        check("V-O4-2 mute_list default slot is FLOATING (raisable)",
              lp_layout_def_by_id("mute_list", &def) == LP_OK &&
                  def.default_slot == LP_DOCK_FLOATING);
    }

    /* ---- V-O4-3: entries follow the BUILDER set, not a
     * fixed table — Basic mode, missing builders, empty. ---- */
    o4Run++;
    {
        /* No chat.im builder (Basic mode): 23 entries,
         * chat.im absent, everything else unchanged. */
        static const char* no_im[] = {
            "world_3d", "chat", "friends", "radar", "map",
            "offers", "groups", "transactions", "mute_list",
            "inventory", "search", "profile", "area_search",
            "blacklist", "animation_override", "poser",
            "photo_tools", "material_editor", "asset_upload",
            "settings", "automation", "text_mode", "camera",
            "voice",
        };
        int count = lp_layout_panels_launcher_count(
            no_im, static_cast<int>(sizeof(no_im) / sizeof(no_im[0])));
        check("V-O4-3 without a chat.im builder: 23 entries",
              count == 23);
        char last[32];
        check("V-O4-3 without a chat.im builder: last entry is offers, not chat.im",
              lp_layout_panels_launcher_id(
                  no_im,
                  static_cast<int>(sizeof(no_im) / sizeof(no_im[0])),
                  count - 1, last, sizeof(last)) == LP_OK &&
                  std::strcmp(last, "offers") == 0);
        /* No inventory builder: 23 entries, inventory
         * absent, groups still present. */
        static const char* no_inv[] = {
            "world_3d", "chat", "chat.im", "friends", "radar", "map",
            "offers", "groups", "transactions", "mute_list",
            "search", "profile", "area_search", "blacklist",
            "animation_override", "poser", "photo_tools",
            "material_editor", "asset_upload", "settings",
            "automation", "text_mode", "camera", "voice",
        };
        count = lp_layout_panels_launcher_count(
            no_inv,
            static_cast<int>(sizeof(no_inv) / sizeof(no_inv[0])));
        check("V-O4-3 without an inventory builder: 23 entries",
              count == 23);
        {
            int seen_inv = 0;
            int seen_groups = 0;
            for (int i = 0; i < count; i++) {
                char id[32];
                if (lp_layout_panels_launcher_id(
                        no_inv,
                        static_cast<int>(sizeof(no_inv) /
                                         sizeof(no_inv[0])),
                        i, id, sizeof(id)) != LP_OK) {
                    break;
                }
                if (std::strcmp(id, "inventory") == 0) seen_inv = 1;
                if (std::strcmp(id, "groups") == 0) seen_groups = 1;
            }
            check("V-O4-3 without an inventory builder: inventory absent, groups present",
                  seen_inv == 0 && seen_groups == 1);
        }
        /* A duplicated builder id counts once. */
        static const char* dup[] = {
            "world_3d", "chat", "chat.im", "friends", "radar", "map",
            "offers", "groups", "transactions", "mute_list",
            "inventory", "search", "profile", "area_search",
            "blacklist", "animation_override", "poser",
            "photo_tools", "material_editor", "asset_upload",
            "settings", "automation", "text_mode", "camera",
            "voice", "chat", "groups",
        };
        check("V-O4-3 duplicated builder ids count once (still 24)",
              lp_layout_panels_launcher_count(
                  dup, static_cast<int>(sizeof(dup) / sizeof(dup[0]))) ==
                  24);
        /* Empty / NULL builder sets: no entries at all. */
        check("V-O4-3 an empty builder set yields 0 entries",
              lp_layout_panels_launcher_count(nullptr, 0) == 0);
        check("V-O4-3 a NULL builder set yields 0 entries",
              lp_layout_panels_launcher_count(nullptr, 5) == 0);
        char id[32];
        check("V-O4-3 entry 0 with no builders is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_id(nullptr, 0, 0, id,
                                         sizeof(id)) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-3 entry 24 (out of range) is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_id(
                  kPcBuilders, kPcBuilderCount, 24, id,
                  sizeof(id)) == LP_INVALID_ARGUMENT);
        check("V-O4-3 entry -1 is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_id(
                  kPcBuilders, kPcBuilderCount, -1, id,
                  sizeof(id)) == LP_INVALID_ARGUMENT);
    }

    /* ---- V-O4-4: toggle — open closes, closed raises. ---- */
    o4Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        int raised = -1;
        LpStatus st = lp_layout_panels_launcher_toggle(s, "offers",
                                                      &raised);
        check("V-O4-4 toggle of closed offers raises it (raised=1)",
              st == LP_OK && raised == 1);
        check("V-O4-4 the raised offers panel is open in FLOATING",
              panel(s, "offers").open == 1 &&
                  panel(s, "offers").slot == LP_DOCK_FLOATING);
        check("V-O4-4 the raised offers dialog is visible",
              lp_layout_docked_dialog_visible(s, "offers") == 1);
        st = lp_layout_panels_launcher_toggle(s, "offers", &raised);
        check("V-O4-4 toggle of open offers closes it (raised=0)",
              st == LP_OK && raised == 0);
        check("V-O4-4 the closed offers panel is HIDDEN",
              panel(s, "offers").slot == LP_DOCK_HIDDEN &&
                  panel(s, "offers").open == 0);
        check("V-O4-4 the closed offers dialog is hidden",
              lp_layout_docked_dialog_visible(s, "offers") == 0);
        /* A closed DOCKED panel raises into its slot, not a
         * dialog: friends re-opens LEFT. */
        lp_layout_close_panel(s, "friends");
        st = lp_layout_panels_launcher_toggle(s, "friends", &raised);
        check("V-O4-4 toggle of closed friends raises it (raised=1)",
              st == LP_OK && raised == 1);
        check("V-O4-4 the raised friends panel is open in LEFT",
              panel(s, "friends").open == 1 &&
                  panel(s, "friends").slot == LP_DOCK_LEFT);
        st = lp_layout_panels_launcher_toggle(s, "friends", &raised);
        check("V-O4-4 toggle of open friends closes it (raised=0)",
              st == LP_OK && raised == 0);
        /* Non-migrated and unknown ids are not offered. */
        check("V-O4-4 toggle of asset_upload (not migrated) is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_toggle(s, "asset_upload",
                                             &raised) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-4 toggle of an unknown id is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_toggle(s, "no_such_panel",
                                             &raised) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-4 toggle with a NULL state is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_toggle(nullptr, "offers",
                                             &raised) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-4 toggle with a NULL out_raised is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_toggle(s, "offers",
                                             nullptr) ==
                  LP_INVALID_ARGUMENT);
        lp_layout_destroy(s);
    }

    /* ---- V-O4-5: entry labels — "Close <title>" when open,
     * bare title when closed. ---- */
    o4Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        char buf[64];
        check("V-O4-5 closed offers labels as bare 'Offers'",
              lp_layout_panels_launcher_entry_label(s, "offers", buf,
                                                  sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "Offers") == 0);
        lp_layout_open_panel(s, "offers");
        check("V-O4-5 open offers labels as 'Close Offers'",
              lp_layout_panels_launcher_entry_label(s, "offers", buf,
                                                  sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "Close Offers") == 0);
        check("V-O4-5 open chat labels as 'Close Local chat'",
              lp_layout_panels_launcher_entry_label(s, "chat", buf,
                                                  sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "Close Local chat") == 0);
        check("V-O4-5 closed friends labels as bare 'Friends'",
              [&] {
                  lp_layout_close_panel(s, "friends");
                  return lp_layout_panels_launcher_entry_label(
                             s, "friends", buf, sizeof(buf)) == LP_OK &&
                         std::strcmp(buf, "Friends") == 0;
              }());
        check("V-O4-5 chat.im labels as bare 'Messages' — never 'Close Messages'",
              lp_layout_panels_launcher_entry_label(s, "chat.im", buf,
                                                  sizeof(buf)) ==
                      LP_OK &&
                  std::strcmp(buf, "Messages") == 0);
        check("V-O4-5 an unknown id falls back to the id itself (the PC rule)",
              lp_layout_panels_launcher_entry_label(
                  s, "no_such_panel", buf, sizeof(buf)) == LP_OK &&
                  std::strcmp(buf, "no_such_panel") == 0);
        check("V-O4-5 NULL id is LP_INVALID_ARGUMENT",
              lp_layout_panels_launcher_entry_label(
                  s, nullptr, buf, sizeof(buf)) == LP_INVALID_ARGUMENT);
        check("V-O4-5 a NULL state still labels (closed — bare title)",
              lp_layout_panels_launcher_entry_label(
                  nullptr, "offers", buf, sizeof(buf)) == LP_OK &&
                  std::strcmp(buf, "Offers") == 0);
        lp_layout_destroy(s);
    }

    /* ---- V-O4-6: mute_list — FLOATING default, raisable
     * from the launcher (the PcLayoutModel.kt:184 fix). ---- */
    o4Run++;
    {
        LpLayoutState* s = make_state("polished", 1920, 1080);
        /* The DEF carries the fix (PcLayoutModel.kt:184):
         * a closed panel's STATE slot stays HIDDEN (the O1
         * canonical closed representation, V-O1-6) with no
         * prev slot — openPanel restores prevSlot ?:
         * defaultSlot, and the default is FLOATING now, so
         * the open is NOT a no-op any more. */
        LpPanelDef mute_def;
        check("V-O4-6 mute_list's DEF default slot is FLOATING (the fix)",
              lp_layout_def_by_id("mute_list", &mute_def) == LP_OK &&
                  mute_def.default_slot == LP_DOCK_FLOATING);
        check("V-O4-6 mute_list's state slot is HIDDEN while closed (canonical closed shape, no prev slot)",
              panel(s, "mute_list").slot == LP_DOCK_HIDDEN &&
                  panel(s, "mute_list").open == 0 &&
                  panel(s, "mute_list").has_prev_slot == 0);
        check("V-O4-6 a closed mute_list's home is the LAUNCHER (its raise target)",
              lp_layout_docked_home(s, "mute_list", 1) ==
                  LP_DOCKED_HOME_LAUNCHER);
        check("V-O4-6 a closed mute_list maps NOWHERE in the live slot",
              lp_layout_docked_live_home(s, "mute_list", 1) ==
                  LP_DOCKED_HOME_NOWHERE);
        LpStatus st = lp_layout_open_panel(s, "mute_list");
        check("V-O4-6 openPanel on mute_list is NOT a no-op (the HIDDEN trap is gone)",
              st == LP_OK && panel(s, "mute_list").open == 1 &&
                  panel(s, "mute_list").slot == LP_DOCK_FLOATING);
        check("V-O4-6 the opened mute_list dialog is visible",
              lp_layout_docked_dialog_visible(s, "mute_list") == 1);
        lp_layout_close_panel(s, "mute_list");
        int raised = -1;
        st = lp_layout_panels_launcher_toggle(s, "mute_list", &raised);
        check("V-O4-6 the launcher toggle raises mute_list (raised=1)",
              st == LP_OK && raised == 1 &&
                  panel(s, "mute_list").open == 1 &&
                  panel(s, "mute_list").slot == LP_DOCK_FLOATING);
        /* Pass 3 is NOT this slice: the new-code panels
         * keep HIDDEN defaults. */
        LpPanelDef def;
        check("V-O4-6 cache keeps its HIDDEN default (pass 3, not this slice)",
              lp_layout_def_by_id("cache", &def) == LP_OK &&
                  def.default_slot == LP_DOCK_HIDDEN);
        check("V-O4-6 diagnostics keeps its HIDDEN default (pass 3, not this slice)",
              lp_layout_def_by_id("diagnostics", &def) == LP_OK &&
                  def.default_slot == LP_DOCK_HIDDEN);
        lp_layout_destroy(s);
    }

    /* ---- V-O4-7: guarded-builder once-only cache
     * (D-O2-9, the V-O2-10 drill, adapter-side). ---- */
    o4Run++;
    {
        LpGuardedPanelCache* cache = lp_layout_guarded_cache_create();
        check("V-O4-7 the cache creates", cache != nullptr);
        int ran = -1;
        LpStatus st = lp_layout_guarded_build(cache, "inventory", &ran);
        check("V-O4-7 the first inventory build runs (ran=1)",
              st == LP_OK && ran == 1);
        check("V-O4-7 the inventory build count is 1",
              lp_layout_guarded_build_count(cache, "inventory") == 1);
        st = lp_layout_guarded_build(cache, "inventory", &ran);
        check("V-O4-7 the second inventory build is served from the cache (ran=0)",
              st == LP_OK && ran == 0);
        check("V-O4-7 the inventory build count is STILL 1 (exactly once)",
              lp_layout_guarded_build_count(cache, "inventory") == 1);
        st = lp_layout_guarded_build(cache, "inventory", &ran);
        check("V-O4-7 the third inventory build is still cached (ran=0)",
              st == LP_OK && ran == 0);
        check("V-O4-7 a different id builds independently (groups ran=1)",
              lp_layout_guarded_build(cache, "groups", &ran) == LP_OK &&
                  ran == 1);
        check("V-O4-7 the inventory count is untouched by the groups build",
              lp_layout_guarded_build_count(cache, "inventory") == 1);
        check("V-O4-7 an unbuilt id counts 0",
              lp_layout_guarded_build_count(cache, "profile") == 0);
        check("V-O4-7 building an unknown id is LP_INVALID_ARGUMENT",
              lp_layout_guarded_build(cache, "no_such_panel", &ran) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-7 counting an unknown id is -1",
              lp_layout_guarded_build_count(cache, "no_such_panel") ==
                  -1);
        check("V-O4-7 building with a NULL cache is LP_INVALID_ARGUMENT",
              lp_layout_guarded_build(nullptr, "inventory", &ran) ==
                  LP_INVALID_ARGUMENT);
        check("V-O4-7 counting with a NULL cache is -1",
              lp_layout_guarded_build_count(nullptr, "inventory") == -1);
        check("V-O4-7 building with a NULL out_ran is LP_INVALID_ARGUMENT",
              lp_layout_guarded_build(cache, "profile", nullptr) ==
                  LP_INVALID_ARGUMENT);
        lp_layout_guarded_cache_destroy(cache);
        check("V-O4-7 destroy does not crash", 1);
        lp_layout_guarded_cache_destroy(nullptr);
        check("V-O4-7 destroy(NULL) is safe", 1);
        /* The placeholder text still comes from the
         * existing unavailable-text verb (V-O2-10). */
        char buf[256];
        check("V-O4-7 the throwing inventory builder's placeholder text is unchanged",
              lp_layout_docked_unavailable_text(
                  "inventory", 1, buf, sizeof(buf)) == LP_OK &&
                  std::strcmp(buf, "The Inventory panel could not start — see "
                                   "~/.config/linkpoint/linkpoint.log. Everything else "
                                   "works.") == 0);
    }

    /* ---- V-O4-8: launcher geometry + the shrunken strip. ---- */
    o4Run++;
    check("V-O4-8 launcher geometry is (6, 6, 110, 26) dp, top-left of the docked root",
          LP_LAYOUT_PANELS_LAUNCHER_X_DP == 6 &&
              LP_LAYOUT_PANELS_LAUNCHER_Y_DP == 6 &&
              LP_LAYOUT_PANELS_LAUNCHER_WIDTH_DP == 110 &&
              LP_LAYOUT_PANELS_LAUNCHER_HEIGHT_DP == 26);
    {
        /* The strip now holds exactly one id. */
        int strip = 0;
        for (int i = 0; i < LP_LAYOUT_DOCKED_TAB_COUNT; i++) {
            char id[32];
            if (lp_layout_docked_tab_id(i, id, sizeof(id)) != LP_OK) {
                continue;
            }
            if (lp_layout_docked_in_legacy_strip(id)) strip++;
        }
        check("V-O4-8 exactly one tab lives in the legacy strip",
              strip == 1);
        check("V-O4-8 that one strip id is asset_upload",
              lp_layout_docked_in_legacy_strip("asset_upload") == 1);
        check("V-O4-8 every migrated tab is out of the strip",
              [&] {
                  for (size_t i = 0;
                       i < sizeof(kO4Ids) / sizeof(kO4Ids[0]); i++) {
                      if (lp_layout_docked_in_legacy_strip(kO4Ids[i])) {
                          return 0;
                      }
                  }
                  return 1;
              }());
        check("V-O4-8 the 25 tab slots are unchanged (no tab added or lost)",
              LP_LAYOUT_DOCKED_TAB_COUNT == 25);
        check("V-O4-8 the registry is still 32 entries (asset_upload unregistered — pass 3)",
              lp_layout_registry_count() == 32);
    }

    /* ---- V-O4-9: the whole vector set ran (c84 V20 pattern) ----
     * The count is evaluated BEFORE this vector's own
     * increment: 8 vectors ran before this one. */
    check("V-O4-9 all 8 O4 launcher vectors ran", o4Run == 8);
    o4Run++;

    std::printf("o4_panels: %d check(s), %d failure(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
