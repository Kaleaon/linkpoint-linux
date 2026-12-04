/*
 * inventory_favourites_harness — non-Qt check of the linkpoint-base
 * C ABI inventory-favourites + filter-tabs surface (mirror cycle
 * 140, Dec 4, 2026: linkpoint-pc remote main be19cf5b,
 * "Modernization pass 2: ..., inventory favourites + filter
 * tabs, ...", local twin c257520 in pc-seed; Inventory.kt).
 * ONLY slice 3 is mirrored here — O7-a slice 1 landed in cycle
 * 138, chat modernisation in cycle 139, and the other bundle
 * slices (minimap, adaptive quality, font scaling, O4 panels)
 * are queued for later cycles. The pure helpers are computed
 * by the stub FOR REAL; the favourites save/load verbs are
 * local filesystem operations and run for real too. The real
 * .so must reproduce the same numbers; these vectors are its
 * conformance suite.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * FAVOURITES matches every item in the matcher (the id test
 * lives in the tree functions, not the matcher); OTHER is the
 * exact complement of the ten named family members (0, 57, 6,
 * 49, 5, 13, 1, 20, 21, 10) — a notecard (7) or a landmark (3)
 * is OTHER, a texture (0) or a mesh (49) is not; ALL returns
 * the input unchanged, folders included; a folder survives
 * ONLY on a kept item's path (an empty sibling folder drops
 * even under ALL's sibling tabs); the favourites file is
 * fail-open (missing or corrupt loads as an empty set, never
 * an error) and duplicates collapse on parse; serialize
 * sorts ids lexicographically under a v1 header; toggle
 * removes in place and appends on add; the star prefix is a
 * Qt rendering rule ("★ " before the item line), not a
 * symbol — contains() is the contract half; favourites are
 * bridge-local, never grid state.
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

/* Item ids (valid UUID text). */
static const char* kTex = "00000000-0000-0000-0000-000000000001";
static const char* kSound = "00000000-0000-0000-0000-000000000002";
static const char* kObject = "00000000-0000-0000-0000-000000000003";
static const char* kScript = "00000000-0000-0000-0000-000000000004";
static const char* kClothing = "00000000-0000-0000-0000-000000000005";
static const char* kAnim = "00000000-0000-0000-0000-000000000006";
static const char* kMesh = "00000000-0000-0000-0000-000000000007";
static const char* kNotecard = "00000000-0000-0000-0000-000000000008";

/* Folder ids. */
static const char* kRoot = "10000000-0000-0000-0000-000000000001";
static const char* kFolderA = "10000000-0000-0000-0000-000000000002";
static const char* kFolderB = "10000000-0000-0000-0000-000000000003";
static const char* kFolderC = "10000000-0000-0000-0000-000000000004";

static LpInventoryItem item(const char* id, const char* parent,
                            const char* name, int32_t asset_type) {
    LpInventoryItem it;
    std::memset(&it, 0, sizeof(it));
    std::strncpy(it.id, id, sizeof(it.id) - 1);
    std::strncpy(it.parent_id, parent, sizeof(it.parent_id) - 1);
    std::strncpy(it.name, name, sizeof(it.name) - 1);
    it.asset_type = asset_type;
    it.inv_type = 0;
    return it;
}

static LpInventoryFolder folder(const char* id, const char* parent,
                                int has_parent, const char* name) {
    LpInventoryFolder f;
    std::memset(&f, 0, sizeof(f));
    std::strncpy(f.id, id, sizeof(f.id) - 1);
    std::strncpy(f.parent_id, parent, sizeof(f.parent_id) - 1);
    f.has_parent = has_parent;
    std::strncpy(f.name, name, sizeof(f.name) - 1);
    f.type_default = -1;
    f.version = 1;
    return f;
}

static bool ids_equal(const char (*a)[37], size_t na,
                      const char* const* b, size_t nb) {
    if (na != nb) return false;
    for (size_t k = 0; k < na; ++k) {
        if (std::strcmp(a[k], b[k]) != 0) return false;
    }
    return true;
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
    /* ---- V-INV-1: tab labels, in declaration order ---- */
    static const char* kLabels[LP_INV_TAB_COUNT] = {
        "All", "★ Favourites", "Textures", "Objects",
        "Wearables", "Sound & Anim", "Scripts", "Other",
    };
    for (int t = 0; t < LP_INV_TAB_COUNT; ++t) {
        const char* label =
            lp_inventory_filter_tab_label((LpInventoryFilterTab)t);
        char name[96];
        std::snprintf(name, sizeof(name), "V-INV-1 tab %d label is \"%s\"",
                      t, kLabels[t]);
        check(name, label != nullptr &&
                      std::strcmp(label, kLabels[t]) == 0);
    }
    check("V-INV-1 out-of-range tab label is NULL",
          lp_inventory_filter_tab_label((LpInventoryFilterTab)8) ==
              nullptr);
    check("V-INV-1 negative tab label is NULL",
          lp_inventory_filter_tab_label((LpInventoryFilterTab)-1) ==
              nullptr);

    /* ---- V-INV-2: matcher matrix ---- */
    struct Case {
        int32_t asset_type;
        LpInventoryFilterTab tab;
        int expected;
    };
    static const Case kCases[] = {
        {0, LP_INV_TAB_TEXTURES, 1}, {57, LP_INV_TAB_TEXTURES, 1},
        {6, LP_INV_TAB_TEXTURES, 0}, {1, LP_INV_TAB_TEXTURES, 0},
        {6, LP_INV_TAB_OBJECTS, 1}, {49, LP_INV_TAB_OBJECTS, 1},
        {0, LP_INV_TAB_OBJECTS, 0}, {5, LP_INV_TAB_OBJECTS, 0},
        {5, LP_INV_TAB_WEARABLES, 1}, {13, LP_INV_TAB_WEARABLES, 1},
        {6, LP_INV_TAB_WEARABLES, 0},
        {1, LP_INV_TAB_MEDIA, 1}, {20, LP_INV_TAB_MEDIA, 1},
        {21, LP_INV_TAB_MEDIA, 1}, {0, LP_INV_TAB_MEDIA, 0},
        {10, LP_INV_TAB_SCRIPTS, 1}, {11, LP_INV_TAB_SCRIPTS, 0},
        {7, LP_INV_TAB_OTHER, 1}, {3, LP_INV_TAB_OTHER, 1},
        {2, LP_INV_TAB_OTHER, 1}, {0, LP_INV_TAB_OTHER, 0},
        {57, LP_INV_TAB_OTHER, 0}, {6, LP_INV_TAB_OTHER, 0},
        {49, LP_INV_TAB_OTHER, 0}, {5, LP_INV_TAB_OTHER, 0},
        {13, LP_INV_TAB_OTHER, 0}, {1, LP_INV_TAB_OTHER, 0},
        {20, LP_INV_TAB_OTHER, 0}, {21, LP_INV_TAB_OTHER, 0},
        {10, LP_INV_TAB_OTHER, 0},
        {0, LP_INV_TAB_ALL, 1}, {7, LP_INV_TAB_ALL, 1},
        {0, LP_INV_TAB_FAVOURITES, 1}, {7, LP_INV_TAB_FAVOURITES, 1},
    };
    for (size_t k = 0; k < sizeof(kCases) / sizeof(kCases[0]); ++k) {
        LpInventoryItem it = item(kTex, kRoot, "x", kCases[k].asset_type);
        char name[128];
        std::snprintf(name, sizeof(name),
                      "V-INV-2 asset %d tab %d -> %d",
                      (int)kCases[k].asset_type, (int)kCases[k].tab,
                      kCases[k].expected);
        check(name, lp_inventory_item_matches_tab(&it, kCases[k].tab) ==
                        kCases[k].expected);
    }
    check("V-INV-2 NULL item returns -1",
          lp_inventory_item_matches_tab(nullptr, LP_INV_TAB_ALL) == -1);
    {
        LpInventoryItem it = item(kTex, kRoot, "x", 0);
        check("V-INV-2 out-of-range tab returns -1",
              lp_inventory_item_matches_tab(
                  &it, (LpInventoryFilterTab)99) == -1);
    }

    /* ---- V-INV-3/4: filter items by tab ---- */
    LpInventoryItem items[] = {
        item(kTex, kRoot, "Brick", 0),
        item(kSound, kRoot, "Chime", 1),
        item(kObject, kRoot, "Chair", 6),
        item(kScript, kRoot, "Door script", 10),
        item(kClothing, kRoot, "Shirt", 5),
        item(kAnim, kRoot, "Wave", 20),
        item(kMesh, kRoot, "Table", 49),
        item(kNotecard, kRoot, "Read me", 7),
    };
    const size_t kNItems = sizeof(items) / sizeof(items[0]);
    char kept[16][37];
    size_t kept_count = 0;
    LpStatus st;

    st = lp_inventory_filter_items_by_tab(items, kNItems, LP_INV_TAB_ALL,
                                          nullptr, 0, kept, 16,
                                          &kept_count);
    check("V-INV-3 ALL returns LP_OK", st == LP_OK);
    check("V-INV-3 ALL keeps all 8", kept_count == 8);

    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_TEXTURES, nullptr, 0,
                                          kept, 16, &kept_count);
    check("V-INV-3 TEXTURES keeps 1", st == LP_OK && kept_count == 1);
    check("V-INV-3 TEXTURES keeps the texture",
          kept_count == 1 && std::strcmp(kept[0], kTex) == 0);

    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_MEDIA, nullptr, 0,
                                          kept, 16, &kept_count);
    {
        static const char* kWant[] = {kSound, kAnim};
        check("V-INV-3 MEDIA keeps sound + animation",
              st == LP_OK && ids_equal(kept, kept_count, kWant, 2));
    }

    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_OTHER, nullptr, 0,
                                          kept, 16, &kept_count);
    check("V-INV-3 OTHER keeps only the notecard",
          st == LP_OK && kept_count == 1 &&
              std::strcmp(kept[0], kNotecard) == 0);

    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_SCRIPTS, nullptr, 0,
                                          kept, 16, &kept_count);
    check("V-INV-3 SCRIPTS keeps only the script",
          st == LP_OK && kept_count == 1 &&
              std::strcmp(kept[0], kScript) == 0);

    /* FAVOURITES keeps only starred ids. */
    char favs[2][37];
    std::strncpy(favs[0], kTex, 36);
    std::strncpy(favs[1], kScript, 36);
    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_FAVOURITES, favs, 2,
                                          kept, 16, &kept_count);
    {
        static const char* kWant[] = {kTex, kScript};
        check("V-INV-4 FAVOURITES keeps only starred",
              st == LP_OK && ids_equal(kept, kept_count, kWant, 2));
    }
    st = lp_inventory_filter_items_by_tab(items, kNItems,
                                          LP_INV_TAB_FAVOURITES, nullptr, 0,
                                          kept, 16, &kept_count);
    check("V-INV-4 FAVOURITES with no favourites keeps none",
          st == LP_OK && kept_count == 0);

    /* Cap rule: out_count reports the total past the cap. */
    st = lp_inventory_filter_items_by_tab(items, kNItems, LP_INV_TAB_ALL,
                                          nullptr, 0, kept, 2, &kept_count);
    check("V-INV-4 cap reports total 8 past cap 2",
          st == LP_OK && kept_count == 8);
    check("V-INV-4 cap writes only 2",
          std::strcmp(kept[0], kTex) == 0 &&
              std::strcmp(kept[1], kSound) == 0);
    st = lp_inventory_filter_items_by_tab(items, kNItems, LP_INV_TAB_ALL,
                                          nullptr, 0, nullptr, 0,
                                          &kept_count);
    check("V-INV-4 NULL out with cap 0 still counts",
          st == LP_OK && kept_count == 8);
    check("V-INV-4 NULL out_count is invalid",
          lp_inventory_filter_items_by_tab(items, kNItems, LP_INV_TAB_ALL,
                                           nullptr, 0, kept, 16,
                                           nullptr) ==
              LP_INVALID_ARGUMENT);

    /* ---- V-INV-5: visible folders (folders survive only on
     * a kept item's path) ---- */
    LpInventoryFolder folders[] = {
        folder(kRoot, "", 0, "My Inventory"),
        folder(kFolderA, kRoot, 1, "Builds"),
        folder(kFolderB, kFolderA, 1, "Skyboxes"),
        folder(kFolderC, kRoot, 1, "Sounds"),
    };
    const size_t kNFolders = sizeof(folders) / sizeof(folders[0]);
    LpInventoryItem tree_items[] = {
        item(kTex, kFolderB, "Sky", 0),
        item(kScript, kFolderA, "Door script", 10),
        item(kSound, kFolderC, "Chime", 1),
    };
    const size_t kNTree = sizeof(tree_items) / sizeof(tree_items[0]);
    char vis[8][37];
    size_t vis_count = 0;

    st = lp_inventory_visible_folders_for_tab(
        folders, kNFolders, tree_items, kNTree, LP_INV_TAB_TEXTURES,
        nullptr, 0, vis, 8, &vis_count);
    {
        static const char* kWant[] = {kRoot, kFolderA, kFolderB};
        check("V-INV-5 TEXTURES keeps root/A/B, drops C",
              st == LP_OK && ids_equal(vis, vis_count, kWant, 3));
    }
    st = lp_inventory_visible_folders_for_tab(
        folders, kNFolders, tree_items, kNTree, LP_INV_TAB_MEDIA,
        nullptr, 0, vis, 8, &vis_count);
    {
        static const char* kWant[] = {kRoot, kFolderC};
        check("V-INV-5 MEDIA keeps root/C only",
              st == LP_OK && ids_equal(vis, vis_count, kWant, 2));
    }
    st = lp_inventory_visible_folders_for_tab(
        folders, kNFolders, tree_items, kNTree, LP_INV_TAB_FAVOURITES,
        favs, 2, vis, 8, &vis_count);
    {
        /* favs = {tex, script}: tex lives in B (path R/A/B),
         * script lives in A (path R/A). */
        static const char* kWant[] = {kRoot, kFolderA, kFolderB};
        check("V-INV-5 FAVOURITES keeps paths of starred items",
              st == LP_OK && ids_equal(vis, vis_count, kWant, 3));
    }
    st = lp_inventory_visible_folders_for_tab(
        folders, kNFolders, tree_items, kNTree, LP_INV_TAB_ALL,
        nullptr, 0, vis, 8, &vis_count);
    check("V-INV-5 ALL keeps all 4 folders",
          st == LP_OK && vis_count == 4);
    st = lp_inventory_visible_folders_for_tab(
        folders, kNFolders, tree_items, kNTree, LP_INV_TAB_SCRIPTS,
        nullptr, 0, vis, 8, &vis_count);
    {
        static const char* kWant[] = {kRoot, kFolderA};
        check("V-INV-5 SCRIPTS keeps root/A only",
              st == LP_OK && ids_equal(vis, vis_count, kWant, 2));
    }

    /* ---- V-INV-6: favourites serialize / parse ---- */
    char ser[512];
    size_t ser_len = 0;
    char unsorted[3][37];
    std::strncpy(unsorted[0], kScript, 36);
    std::strncpy(unsorted[1], kTex, 36);
    std::strncpy(unsorted[2], kAnim, 36);
    st = lp_inventory_favourites_serialize(unsorted, 3, ser, sizeof(ser),
                                           &ser_len);
    std::string want_ser =
        std::string("# linkpoint-inventory-favourites v1\n") +
        kTex + "\n" + kScript + "\n" + kAnim + "\n";
    check("V-INV-6 serialize returns LP_OK", st == LP_OK);
    check("V-INV-6 serialize sorts ids under the v1 header",
          std::string(ser) == want_ser);
    check("V-INV-6 serialize out_len is strlen+1",
          ser_len == want_ser.size() + 1);
    st = lp_inventory_favourites_serialize(nullptr, 0, ser, sizeof(ser),
                                           &ser_len);
    check("V-INV-6 empty set serializes to header only",
          st == LP_OK &&
              std::string(ser) ==
                  "# linkpoint-inventory-favourites v1\n");

    char parsed[8][37];
    size_t parsed_count = 0;
    st = lp_inventory_favourites_parse(want_ser.c_str(), parsed, 8,
                                       &parsed_count);
    {
        static const char* kWant[] = {kTex, kScript, kAnim};
        check("V-INV-6 parse round-trips the serialized text",
              st == LP_OK && ids_equal(parsed, parsed_count, kWant, 3));
    }

    /* ---- V-INV-7: parse is fail-open ---- */
    st = lp_inventory_favourites_parse(nullptr, parsed, 8, &parsed_count);
    check("V-INV-7 NULL text parses to empty",
          st == LP_OK && parsed_count == 0);
    st = lp_inventory_favourites_parse("", parsed, 8, &parsed_count);
    check("V-INV-7 empty text parses to empty",
          st == LP_OK && parsed_count == 0);
    st = lp_inventory_favourites_parse("   \n\n", parsed, 8, &parsed_count);
    check("V-INV-7 blank text parses to empty",
          st == LP_OK && parsed_count == 0);
    st = lp_inventory_favourites_parse(
        "# linkpoint-inventory-favourites v1\n# just a comment\n",
        parsed, 8, &parsed_count);
    check("V-INV-7 comment-only text parses to empty",
          st == LP_OK && parsed_count == 0);
    std::string messy =
        std::string("# linkpoint-inventory-favourites v1\n") + kTex +
        "\nnot-a-uuid\n" + kTex + "\n  " + kScript +
        "  \n12345678-1234-1234-1234-12345678901\n" + kAnim + "\r\n";
    st = lp_inventory_favourites_parse(messy.c_str(), parsed, 8,
                                       &parsed_count);
    {
        /* bad lines skipped, duplicate tex collapses,
         * CRLF line still parses, 35-char id skipped. */
        static const char* kWant[] = {kTex, kScript, kAnim};
        check("V-INV-7 messy text keeps only well-formed unique ids",
              st == LP_OK && ids_equal(parsed, parsed_count, kWant, 3));
    }
    st = lp_inventory_favourites_parse(kTex, parsed, 0, &parsed_count);
    check("V-INV-7 cap 0 still reports the total",
          st == LP_OK && parsed_count == 1);

    /* ---- V-INV-8: toggle / contains ---- */
    char toggled[4][37];
    size_t toggled_count = 0;
    check("V-INV-8 contains finds a present id",
          lp_inventory_favourites_contains(favs, 2, kTex) == 1);
    check("V-INV-8 contains misses an absent id",
          lp_inventory_favourites_contains(favs, 2, kAnim) == 0);
    check("V-INV-8 contains NULL id returns -1",
          lp_inventory_favourites_contains(favs, 2, nullptr) == -1);
    st = lp_inventory_favourites_toggle(nullptr, 0, kTex, toggled, 4,
                                        &toggled_count);
    check("V-INV-8 toggle adds to an empty set",
          st == LP_OK && toggled_count == 1 &&
              std::strcmp(toggled[0], kTex) == 0);
    st = lp_inventory_favourites_toggle(favs, 2, kAnim, toggled, 4,
                                        &toggled_count);
    {
        static const char* kWant[] = {kTex, kScript, kAnim};
        check("V-INV-8 toggle appends an absent id",
              st == LP_OK && ids_equal(toggled, toggled_count, kWant, 3));
    }
    st = lp_inventory_favourites_toggle(favs, 2, kTex, toggled, 4,
                                        &toggled_count);
    {
        static const char* kWant[] = {kScript};
        check("V-INV-8 toggle removes a present id, order kept",
              st == LP_OK && ids_equal(toggled, toggled_count, kWant, 1));
    }
    check("V-INV-8 toggle NULL id is invalid",
          lp_inventory_favourites_toggle(favs, 2, nullptr, toggled, 4,
                                         &toggled_count) ==
              LP_INVALID_ARGUMENT);

    /* ---- V-INV-9: XDG file path ---- */
    char path[4096];
    size_t path_len = 0;
    st = lp_inventory_favourites_file_path(path, sizeof(path), &path_len);
    std::string path_str(path);
    check("V-INV-9 file path returns LP_OK", st == LP_OK);
    check("V-INV-9 file path ends with the favourites name",
          path_str.size() >=
                  std::strlen(LP_INVENTORY_FAVOURITES_FILE_NAME) &&
              path_str.compare(
                  path_str.size() -
                      std::strlen(LP_INVENTORY_FAVOURITES_FILE_NAME),
                  std::string::npos,
                  LP_INVENTORY_FAVOURITES_FILE_NAME) == 0);
    check("V-INV-9 file path lives under linkpoint/ in XDG config",
          path_str.find("/linkpoint/") != std::string::npos);
    check("V-INV-9 file path out_len is strlen+1",
          path_len == path_str.size() + 1);

    /* ---- V-INV-10: save / load round-trip on disk ---- */
    char tmpdir[] = "/tmp/invfavXXXXXX";
    char* made = ::mkdtemp(tmpdir);
    check("V-INV-10 temp dir created", made != nullptr);
    if (made != nullptr) {
        std::string fpath = std::string(tmpdir) + "/favs.txt";
        char save_ids[2][37];
        std::strncpy(save_ids[0], kScript, 36);
        std::strncpy(save_ids[1], kTex, 36);
        st = lp_inventory_favourites_save(fpath.c_str(), save_ids, 2);
        check("V-INV-10 save returns LP_OK", st == LP_OK);
        std::string on_disk = read_file(fpath.c_str());
        std::string want_save =
            std::string("# linkpoint-inventory-favourites v1\n") + kTex +
            "\n" + kScript + "\n";
        check("V-INV-10 saved text is the sorted v1 text",
              on_disk == want_save);
        /* No temp file remains after the atomic save. */
        std::string tmp_glob = std::string(tmpdir) + "/favs.txt.tmp-";
        check("V-INV-10 no temp file remains",
              read_file((tmp_glob + "0").c_str()).empty() &&
                  ::access(fpath.c_str(), F_OK) == 0);
        char loaded[8][37];
        size_t loaded_count = 0;
        st = lp_inventory_favourites_load(fpath.c_str(), loaded, 8,
                                          &loaded_count);
        {
            /* save_ids held only tex+script — reload must
             * match the SAVE, sorted. */
            static const char* kWantSave[] = {kTex, kScript};
            check("V-INV-10 load returns the saved ids sorted",
                  st == LP_OK &&
                      ids_equal(loaded, loaded_count, kWantSave, 2));
        }
        /* Missing file loads as an empty set, never an error. */
        st = lp_inventory_favourites_load(
            (std::string(tmpdir) + "/nope.txt").c_str(), loaded, 8,
            &loaded_count);
        check("V-INV-10 missing file loads as empty",
              st == LP_OK && loaded_count == 0);
        /* Corrupt file parses to whatever well-formed ids it holds. */
        std::string badpath = std::string(tmpdir) + "/bad.txt";
        {
            std::FILE* f = std::fopen(badpath.c_str(), "w");
            std::fprintf(f, "garbage\n%s\n%s\n", kAnim, "also-bad");
            std::fclose(f);
        }
        st = lp_inventory_favourites_load(badpath.c_str(), loaded, 8,
                                          &loaded_count);
        check("V-INV-10 corrupt file loads only the good id",
              st == LP_OK && loaded_count == 1 &&
                  std::strcmp(loaded[0], kAnim) == 0);
        /* Overwrite via a second save (toggle-out path). */
        st = lp_inventory_favourites_save(fpath.c_str(), nullptr, 0);
        check("V-INV-10 empty save returns LP_OK", st == LP_OK);
        st = lp_inventory_favourites_load(fpath.c_str(), loaded, 8,
                                          &loaded_count);
        check("V-INV-10 empty save loads as empty",
              st == LP_OK && loaded_count == 0);
        /* Cleanup. */
        std::remove(fpath.c_str());
        std::remove(badpath.c_str());
        ::rmdir(tmpdir);
    }

    std::printf("inventory_favourites: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
