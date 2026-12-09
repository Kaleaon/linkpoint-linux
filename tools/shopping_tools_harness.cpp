/*
 * shopping_tools_harness — non-Qt check of the mirror-cycle-342
 * Inventory Shopping Tools contract (Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * This harness pins InventoryShoppingToolsUi.kt blob e9572564
 * (25,891 B / 608 lines), InventoryActionLogic.kt blob 0f92479c
 * (5,802 B / 155 lines), InventoryActionLogicTest.kt blob
 * 6d013be9 (8,219 B / 178 lines), ViewerHost.kt blob a5451036
 * (85,979 B / 1890 lines; unpackBoxItem :1785-1889),
 * InfoScreens.kt blob c4caaec8 (102,338 B; sheet gating) — all
 * fetched fresh via the GitHub API and SHA-verified this cycle.
 * The trunk-core verbs (saveNotecardText / createNotecardAsync /
 * copyTaskInventoryToFolder / wearFolderOutfitItems) are pinned
 * from the a60b1d1c commit patch (17,750 bytes; the contents API
 * refuses that file, so no blob SHA — the patch text is the
 * record). The pure companions (box name, titles, summaries,
 * texture flip + zoom/pan clamps, notecard editor rules, wear
 * filter + notice) are computed FOR REAL by the stub; every
 * session verb fails honestly as LP_NOT_LINKED.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - primary tap: texture (0) -> TEXTURE_PREVIEW (C342; was the
 *    action sheet before a60b1d1c — the pr15 S6 check is updated
 *    to match, mirroring the Android test change in the same
 *    commit). Landmark / notecard / object mappings unchanged.
 *  - unpack offered only for assetType 6 (the "Unpack Box (Rez &
 *    Copy Contents)" sheet row).
 *  - box name: item.name.ifBlank { "Unpacked Item" } — a blank
 *    name falls back, a non-blank name passes through verbatim.
 *  - titles: "Unpacking X" / "Unpacked X" / "Could not unpack X"
 *    / "" (Idle); dismiss offered only when NOT Working.
 *  - done summary: "Copied N item(s) into \"X\"." — singular
 *    only for exactly 1.
 *  - empty error (verbatim, em dash included): "No copyable
 *    items were found inside \"X\" (it may use a
 *    touch-to-unpack script — try wearing or touching it
 *    in-world)."
 *  - texture flip: bottom-up RGBA8 mip 0 -> upright ARGB_8888,
 *    (a<<24)|(r<<16)|(g<<8)|b; guard w/h > 0 and buffer >=
 *    w*h*4 bytes. Zoom clamped [1, 4], pan +/-360, pan resets
 *    at zoom <= 1.01, preset active within 0.25.
 *  - info text: "<w> x <h>px - RGBA (alpha)" / "RGB opaque".
 *  - notecard editor: canSave = !saving && (!isCreate || title
 *    not blank); isDirty = isCreate || body != initialBody;
 *    byteCount is UTF-8 BYTES; cleanName trims, blank ->
 *    "New Note", take(63); cleanDesc trims, take(127).
 *  - wear folder: only assetType 5 / 13 / 6; the three notice
 *    wordings (worn / none-loaded / none-unloaded).
 *  - poll constants: rez 16 x 300 ms, contents 14 x 350 ms,
 *    60 ms between copies, 350 ms before cleanup delete.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <cmath>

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

static void check_float(const char* name, float got, float want) {
    checks++;
    const int ok = std::fabs(got - want) < 1e-6f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

int main() {
    char buf[1024];
    char small[8];

    /* ---- S1: primary tap decision (C342 extension) ------- */
    std::printf("S1: primary tap decision\n");
    {
        LpInventoryPrimaryTap tap;
        check("landmark taps to teleport confirm",
              lp_inventory_primary_tap_decision(3, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_LANDMARK_TELEPORT_CONFIRM);
        check("notecard taps to the reader",
              lp_inventory_primary_tap_decision(7, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_NOTECARD_READER);
        check("texture taps to the texture preview",
              lp_inventory_primary_tap_decision(0, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_TEXTURE_PREVIEW);
        check("object taps to the action sheet",
              lp_inventory_primary_tap_decision(6, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_ACTION_SHEET);
        check("sound taps to the action sheet",
              lp_inventory_primary_tap_decision(1, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_ACTION_SHEET);
        check("primary tap rejects NULL out",
              lp_inventory_primary_tap_decision(3, nullptr) != 0);
    }

    /* ---- S2: unpack sheet gating ------------------------- */
    std::printf("S2: unpack sheet gating\n");
    check_int("unpack offered for object (6)",
              lp_inventory_unpack_offered(6), 1);
    check_int("unpack not offered for texture (0)",
              lp_inventory_unpack_offered(0), 0);
    check_int("unpack not offered for clothing (5)",
              lp_inventory_unpack_offered(5), 0);
    check_int("unpack not offered for notecard (7)",
              lp_inventory_unpack_offered(7), 0);
    check_int("unpack not offered for body part (13)",
              lp_inventory_unpack_offered(13), 0);

    /* ---- S3: box name fallback --------------------------- */
    std::printf("S3: box name fallback\n");
    check("non-blank name passes through verbatim",
          lp_unpack_box_name("Boxed Jacket", buf, sizeof(buf)) == 0 &&
          std::strcmp(buf, "Boxed Jacket") == 0);
    check_str("empty name falls back",
              lp_unpack_box_name("", buf, sizeof(buf)) == 0 ? buf : "?",
              "Unpacked Item");
    check_str("whitespace-only name falls back",
              lp_unpack_box_name("   \t ", buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Unpacked Item");
    check_str("NULL name falls back",
              lp_unpack_box_name(nullptr, buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Unpacked Item");
    check("over-long name is too small, not truncated silently",
          lp_unpack_box_name("Boxed Jacket", small, sizeof(small)) != 0);
    check("box name rejects NULL out",
          lp_unpack_box_name("Box", nullptr, 64) != 0);

    /* ---- S4: banner titles ------------------------------- */
    std::printf("S4: banner titles\n");
    check_str("working title",
              lp_unpack_title(LP_UNPACK_WORKING, "Boxed Jacket", buf,
                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Unpacking Boxed Jacket");
    check_str("done title",
              lp_unpack_title(LP_UNPACK_DONE, "Boxed Jacket", buf,
                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Unpacked Boxed Jacket");
    check_str("error title",
              lp_unpack_title(LP_UNPACK_ERROR, "Boxed Jacket", buf,
                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Could not unpack Boxed Jacket");
    check_str("idle title is empty",
              lp_unpack_title(LP_UNPACK_IDLE, "Boxed Jacket", buf,
                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "");
    check("title rejects bad kind",
          lp_unpack_title((LpUnpackProgressKind)99, "Boxed Jacket", buf,
                          sizeof(buf)) != 0);
    check("title rejects NULL name",
          lp_unpack_title(LP_UNPACK_DONE, nullptr, buf, sizeof(buf)) != 0);

    /* ---- S5: done summary -------------------------------- */
    std::printf("S5: done summary\n");
    check_str("one item is singular",
              lp_unpack_done_summary(1, "Boxed Jacket", buf,
                                     sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Copied 1 item into \"Boxed Jacket\".");
    check_str("zero items is plural",
              lp_unpack_done_summary(0, "Boxed Jacket", buf,
                                     sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Copied 0 items into \"Boxed Jacket\".");
    check_str("five items is plural",
              lp_unpack_done_summary(5, "Boxed Jacket", buf,
                                     sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Copied 5 items into \"Boxed Jacket\".");
    check("done summary rejects negative count",
          lp_unpack_done_summary(-1, "Boxed Jacket", buf, sizeof(buf)) != 0);
    check("done summary rejects too-small buffer",
          lp_unpack_done_summary(5, "Boxed Jacket", small,
                                 sizeof(small)) != 0);

    /* ---- S6: empty-contents reason ----------------------- */
    std::printf("S6: empty-contents reason\n");
    check_str("empty reason is verbatim (em dash included)",
              lp_unpack_empty_reason("Boxed Jacket", buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "No copyable items were found inside \"Boxed Jacket\" "
              "(it may use a touch-to-unpack script \xE2\x80\x94 try "
              "wearing or touching it in-world).");
    check("empty reason rejects too-small buffer",
          lp_unpack_empty_reason("Boxed Jacket", small, sizeof(small)) != 0);

    /* ---- S7: dismissable --------------------------------- */
    std::printf("S7: dismissable\n");
    check_int("working is NOT dismissable",
              lp_unpack_is_dismissable(LP_UNPACK_WORKING), 0);
    check_int("done is dismissable",
              lp_unpack_is_dismissable(LP_UNPACK_DONE), 1);
    check_int("error is dismissable",
              lp_unpack_is_dismissable(LP_UNPACK_ERROR), 1);
    check_int("idle is dismissable",
              lp_unpack_is_dismissable(LP_UNPACK_IDLE), 1);
    check_int("bad kind is not dismissable",
              lp_unpack_is_dismissable((LpUnpackProgressKind)99), 0);

    /* ---- S8: texture validation -------------------------- */
    std::printf("S8: texture validation\n");
    check_int("2x2 with 16 bytes is ok",
              lp_texture_preview_validate(2, 2, 16), 0);
    check_int("2x2 with 15 bytes is too small",
              lp_texture_preview_validate(2, 2, 15), 1);
    check_int("zero width is bad",
              lp_texture_preview_validate(0, 2, 16), 1);
    check_int("negative height is bad",
              lp_texture_preview_validate(2, -1, 16), 1);
    check_int("1x1 with exactly 4 bytes is ok",
              lp_texture_preview_validate(1, 1, 4), 0);
    check_int("100000x100000 overflows the guard, not the multiply",
              lp_texture_preview_validate(100000, 100000, 16), 1);

    /* ---- S9: RGBA8 -> ARGB8888 upright flip -------------- */
    std::printf("S9: texture flip\n");
    {
        /* Bottom-up rows: row 0 (bottom) then row 1 (top). */
        const uint8_t src[16] = {
            10, 20, 30, 255, 40, 50, 60, 128,   /* bottom row */
            70, 80, 90, 0,   100, 110, 120, 255 /* top row */
        };
        uint32_t dst[4] = {0, 0, 0, 0};
        check("2x2 flip returns ok",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  src, sizeof(src), 2, 2, dst, 4) == 0);
        check("top-left pixel is the old top row, alpha 0",
              dst[0] == 0x0046505Au);
        check("top-right pixel is the old top row, alpha 255",
              dst[1] == 0xFF646E78u);
        check("bottom-left pixel is the old bottom row, alpha 255",
              dst[2] == 0xFF0A141Eu);
        check("bottom-right pixel keeps alpha 128",
              dst[3] == 0x8028323Cu);
        const uint8_t one[4] = {1, 2, 3, 4};
        uint32_t one_dst[1] = {0};
        check("1x1 flip is the identity row",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  one, sizeof(one), 1, 1, one_dst, 1) == 0 &&
              one_dst[0] == 0x04010203u);
        check("flip rejects NULL src",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  nullptr, sizeof(src), 2, 2, dst, 4) != 0);
        check("flip rejects NULL dst",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  src, sizeof(src), 2, 2, nullptr, 4) != 0);
        check("flip rejects short src",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  src, 15, 2, 2, dst, 4) != 0);
        check("flip rejects short dst",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  src, sizeof(src), 2, 2, dst, 3) != 0);
        check("flip rejects zero width",
              lp_texture_preview_rgba8_to_argb8888_upright(
                  src, sizeof(src), 0, 2, dst, 4) != 0);
    }

    /* ---- S10: zoom / pan clamps -------------------------- */
    std::printf("S10: zoom / pan clamps\n");
    check_float("zoom below 1 clamps to 1",
                lp_texture_preview_zoom_clamp(0.5f), 1.0f);
    check_float("zoom above 4 clamps to 4",
                lp_texture_preview_zoom_clamp(9.0f), 4.0f);
    check_float("zoom inside passes through",
                lp_texture_preview_zoom_clamp(2.5f), 2.5f);
    check_float("zoom 1 stays 1",
                lp_texture_preview_zoom_clamp(1.0f), 1.0f);
    check_float("pan above 360 clamps to 360",
                lp_texture_preview_pan_clamp(400.0f), 360.0f);
    check_float("pan below -360 clamps to -360",
                lp_texture_preview_pan_clamp(-400.0f), -360.0f);
    check_float("pan inside passes through",
                lp_texture_preview_pan_clamp(100.0f), 100.0f);
    check_int("pan resets at zoom 1.0",
              lp_texture_preview_pan_reset(1.0f), 1);
    check_int("pan resets at zoom 1.01",
              lp_texture_preview_pan_reset(1.01f), 1);
    check_int("pan does NOT reset at zoom 1.02",
              lp_texture_preview_pan_reset(1.02f), 0);
    check_int("preset 1x active at zoom 1.0",
              lp_texture_preview_preset_active(1.0f, 1.0f), 1);
    check_int("preset 1x active at zoom 1.2 (within 0.25)",
              lp_texture_preview_preset_active(1.2f, 1.0f), 1);
    check_int("preset 1x NOT active at zoom 1.25 (boundary)",
              lp_texture_preview_preset_active(1.25f, 1.0f), 0);
    check_int("preset 4x active at zoom 4.0",
              lp_texture_preview_preset_active(4.0f, 4.0f), 1);
    check_int("preset 2x NOT active at zoom 2.3",
              lp_texture_preview_preset_active(2.3f, 2.0f), 0);

    /* ---- S11: info text ---------------------------------- */
    std::printf("S11: info text\n");
    check_str("2x2 RGBA info line",
              lp_texture_preview_info_text(2, 2, 1, buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "2 \xC3\x97 2px \xC2\xB7 RGBA (alpha)");
    check_str("640x480 RGB info line",
              lp_texture_preview_info_text(640, 480, 0, buf,
                                           sizeof(buf)) == 0
                  ? buf
                  : "?",
              "640 \xC3\x97 480px \xC2\xB7 RGB opaque");
    check("info text rejects zero width",
          lp_texture_preview_info_text(0, 2, 1, buf, sizeof(buf)) != 0);
    check("info text rejects too-small buffer",
          lp_texture_preview_info_text(640, 480, 0, small,
                                       sizeof(small)) != 0);

    /* ---- S12: notecard editor rules ---------------------- */
    std::printf("S12: notecard editor rules\n");
    check_int("create can save when title is non-blank",
              lp_notecard_editor_can_save(1, 0, 0), 1);
    check_int("create cannot save when title is blank",
              lp_notecard_editor_can_save(1, 0, 1), 0);
    check_int("create cannot save while saving",
              lp_notecard_editor_can_save(1, 1, 0), 0);
    check_int("edit can save when not saving",
              lp_notecard_editor_can_save(0, 0, 1), 1);
    check_int("edit cannot save while saving",
              lp_notecard_editor_can_save(0, 1, 1), 0);
    check_int("create is always dirty",
              lp_notecard_editor_is_dirty(1, "body", "initial"), 1);
    check_int("edit with unchanged body is clean",
              lp_notecard_editor_is_dirty(0, "same", "same"), 0);
    check_int("edit with changed body is dirty",
              lp_notecard_editor_is_dirty(0, "new", "old"), 1);
    check_int("edit NULL body vs text is dirty",
              lp_notecard_editor_is_dirty(0, nullptr, "old"), 1);
    check_int("edit NULL body vs NULL initial is clean",
              lp_notecard_editor_is_dirty(0, nullptr, nullptr), 0);
    check_int("byte count is ASCII length",
              (int)lp_notecard_editor_byte_count("abc"), 3);
    check_int("byte count counts UTF-8 bytes (caf\xC3\xA9 = 5)",
              (int)lp_notecard_editor_byte_count("caf\xC3\xA9"), 5);
    check_int("byte count of empty body is 0",
              (int)lp_notecard_editor_byte_count(""), 0);
    check_int("byte count of NULL body is 0",
              (int)lp_notecard_editor_byte_count(nullptr), 0);

    /* ---- S13: clean name / description ------------------- */
    std::printf("S13: clean name / description\n");
    check_str("clean name trims",
              lp_notecard_clean_name("  My Note  ", buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "My Note");
    check_str("blank name becomes New Note",
              lp_notecard_clean_name("", buf, sizeof(buf)) == 0 ? buf : "?",
              "New Note");
    check_str("whitespace name becomes New Note",
              lp_notecard_clean_name("   ", buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "New Note");
    {
        std::string long_name(70, 'N');
        check("70-char name takes 63",
              lp_notecard_clean_name(long_name.c_str(), buf,
                                     sizeof(buf)) == 0 &&
              std::strlen(buf) == 63 &&
              std::string(buf) == std::string(63, 'N'));
    }
    check_str("clean description trims",
              lp_notecard_clean_desc("  Desc  ", buf, sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Desc");
    {
        std::string long_desc(140, 'D');
        check("140-char description takes 127",
              lp_notecard_clean_desc(long_desc.c_str(), buf,
                                     sizeof(buf)) == 0 &&
              std::strlen(buf) == 127 &&
              std::string(buf) == std::string(127, 'D'));
    }
    check_str("blank description cleans to empty",
              lp_notecard_clean_desc("", buf, sizeof(buf)) == 0 ? buf : "?",
              "");
    check("clean name rejects NULL name",
          lp_notecard_clean_name(nullptr, buf, sizeof(buf)) != 0);
    check("clean name rejects NULL out",
          lp_notecard_clean_name("My Note", nullptr, 64) != 0);
    check("clean description rejects NULL out",
          lp_notecard_clean_desc("Desc", nullptr, 64) != 0);

    /* ---- S14: wear folder -------------------------------- */
    std::printf("S14: wear folder\n");
    check_int("clothing (5) is a wear-folder item",
              lp_inventory_is_wear_folder_item(5), 1);
    check_int("body part (13) is a wear-folder item",
              lp_inventory_is_wear_folder_item(13), 1);
    check_int("object (6) is a wear-folder item",
              lp_inventory_is_wear_folder_item(6), 1);
    check_int("texture (0) is NOT a wear-folder item",
              lp_inventory_is_wear_folder_item(0), 0);
    check_int("notecard (7) is NOT a wear-folder item",
              lp_inventory_is_wear_folder_item(7), 0);
    check_str("one worn item is singular",
              lp_inventory_wear_folder_notice(1, "Builds", 1, buf,
                                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Wearing/adding 1 outfit item from \"Builds\".");
    check_str("three worn items are plural",
              lp_inventory_wear_folder_notice(3, "Builds", 1, buf,
                                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "Wearing/adding 3 outfit items from \"Builds\".");
    check_str("zero worn, loaded folder",
              lp_inventory_wear_folder_notice(0, "Builds", 1, buf,
                                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "No wearable items found in this folder.");
    check_str("zero worn, unloaded folder",
              lp_inventory_wear_folder_notice(0, "Builds", 0, buf,
                                              sizeof(buf)) == 0
                  ? buf
                  : "?",
              "No loaded wearable items inside \"Builds\". Open the "
              "folder first to load its contents.");
    check("loaded zero notice rejects too-small buffer",
          lp_inventory_wear_folder_notice(0, "Builds", 1, small,
                                          sizeof(small)) != 0);

    /* ---- S15: counted session verbs (stub: LP_NOT_LINKED) */
    std::printf("S15: counted session verbs\n");
    {
        LpInventoryItem item;
        std::memset(&item, 0, sizeof(item));
        std::snprintf(item.id, sizeof(item.id),
                      "10000000-0000-4000-8000-000000000001");
        std::snprintf(item.parent_id, sizeof(item.parent_id),
                      "00000000-0000-4000-8000-000000000001");
        std::snprintf(item.name, sizeof(item.name), "Boxed Jacket");
        item.asset_type = 6;
        item.inv_type = 6;
        LpUnpackState state;
        uint8_t rgba[16] = {0};
        int32_t w = 0, h = 0, alpha = 0;
        int32_t count = 0;
        char id_out[37];

        check_status("unpack start rejects NULL item",
                     lp_unpack_start(nullptr), LP_INVALID_ARGUMENT);
        check_status("unpack start is not linked",
                     lp_unpack_start(&item), LP_NOT_LINKED);
        check_status("unpack state rejects NULL out",
                     lp_unpack_state_get(nullptr), LP_INVALID_ARGUMENT);
        check_status("unpack state is not linked",
                     lp_unpack_state_get(&state), LP_NOT_LINKED);
        check_status("unpack dismiss is not linked",
                     lp_unpack_dismiss(), LP_NOT_LINKED);
        check_status("texture fetch rejects NULL asset id",
                     lp_texture_preview_fetch(nullptr, rgba, sizeof(rgba),
                                              &w, &h, &alpha),
                     LP_INVALID_ARGUMENT);
        check_status("texture fetch is not linked",
                     lp_texture_preview_fetch(
                         "20000000-0000-4000-8000-000000000001", rgba,
                         sizeof(rgba), &w, &h, &alpha),
                     LP_NOT_LINKED);
        check_status("notecard create rejects NULL folder",
                     lp_notecard_create(nullptr, "Note", "body", "",
                                        id_out, sizeof(id_out)),
                     LP_INVALID_ARGUMENT);
        check_status("notecard create is not linked",
                     lp_notecard_create(
                         "00000000-0000-4000-8000-000000000001", "Note",
                         "body", "", id_out, sizeof(id_out)),
                     LP_NOT_LINKED);
        check_status("notecard save rejects NULL item",
                     lp_notecard_save_text(nullptr, "body", id_out,
                                           sizeof(id_out)),
                     LP_INVALID_ARGUMENT);
        check_status("notecard save is not linked",
                     lp_notecard_save_text(
                         "10000000-0000-4000-8000-000000000001", "body",
                         id_out, sizeof(id_out)),
                     LP_NOT_LINKED);
        check_status("notecard fetch rejects NULL out",
                     lp_notecard_fetch_text(
                         "10000000-0000-4000-8000-000000000001", nullptr,
                         64),
                     LP_INVALID_ARGUMENT);
        check_status("notecard fetch is not linked",
                     lp_notecard_fetch_text(
                         "10000000-0000-4000-8000-000000000001", buf,
                         sizeof(buf)),
                     LP_NOT_LINKED);
        check_status("wear folder rejects NULL folder",
                     lp_inventory_wear_folder_outfit(nullptr, &count),
                     LP_INVALID_ARGUMENT);
        check_status("wear folder is not linked",
                     lp_inventory_wear_folder_outfit(
                         "00000000-0000-4000-8000-000000000001", &count),
                     LP_NOT_LINKED);
        check_status("rez item rejects NULL id",
                     lp_inventory_rez_item(nullptr), LP_INVALID_ARGUMENT);
        check_status("rez item is not linked",
                     lp_inventory_rez_item(
                         "10000000-0000-4000-8000-000000000001"),
                     LP_NOT_LINKED);
        check_status("inspect object is not linked",
                     lp_object_inspect(12345), LP_NOT_LINKED);
        check_status("task inventory request is not linked",
                     lp_task_inventory_request(12345), LP_NOT_LINKED);
        check_status("task copy rejects NULL folder",
                     lp_task_inventory_copy_to_folder(
                         12345, nullptr,
                         "10000000-0000-4000-8000-000000000002"),
                     LP_INVALID_ARGUMENT);
        check_status("task copy is not linked",
                     lp_task_inventory_copy_to_folder(
                         12345, "00000000-0000-4000-8000-000000000001",
                         "10000000-0000-4000-8000-000000000002"),
                     LP_NOT_LINKED);
        check_status("delete object is not linked",
                     lp_object_delete(12345), LP_NOT_LINKED);
    }

    /* ---- S16: pinned constants --------------------------- */
    std::printf("S16: pinned constants\n");
    check_int("rez polls 16", LP_UNPACK_REZ_POLLS, 16);
    check_int("rez poll 300 ms", LP_UNPACK_REZ_POLL_MS, 300);
    check_int("contents polls 14", LP_UNPACK_CONTENTS_POLLS, 14);
    check_int("contents poll 350 ms", LP_UNPACK_CONTENTS_POLL_MS, 350);
    check_int("copy delay 60 ms", LP_UNPACK_COPY_DELAY_MS, 60);
    check_int("cleanup delay 350 ms", LP_UNPACK_CLEANUP_DELAY_MS, 350);
    check_int("checkerboard cell 14dp",
              LP_TEXTURE_PREVIEW_CHECKER_CELL_DP, 14);
    check_int("notecard name max 63", LP_NOTECARD_NAME_MAX, 63);
    check_int("notecard description max 127", LP_NOTECARD_DESC_MAX, 127);

    std::printf("shopping_tools_harness: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
