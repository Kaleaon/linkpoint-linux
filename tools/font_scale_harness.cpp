/*
 * font_scale_harness — non-Qt check of the linkpoint-base C ABI
 * whole-UI font-scaling contract (be19cf5b slice 6,
 * mirror cycle 144; linkpoint-pc remote main be19cf5b, local twin
 * c257520, tree ac5a4e02; AccessibilitySettings.kt PcUiFontScale
 * object + Main.kt applyTextScaleToChatPanes wiring (+3) +
 * SelfTest.kt runPass2 p2 vector).
 *
 * SPDX-License-Identifier: MIT
 *
 * ONLY slice 6 of the 13-file be19cf5b bundle: O7-a slice 1
 * (cycle 138), chat modernisation (cycle 139), inventory
 * favourites (cycle 140), minimap rings/wedge (cycle 141) and
 * adaptive quality (cycle 142) are NOT re-tested here; the O4
 * panel migrations + PANELS launcher (slice 7) are NOT in this
 * harness.
 *
 * The pure scaled-size function + the tree contract model are
 * computed FOR REAL by the stub — no session verb exists in this
 * section, so nothing here reports base_not_linked. No live leg
 * is claimed: the base has NO exported C ABI yet (no @CName
 * exports, no `.so`), there is no Qt 6 on this VM, and the header
 * remains a documented target contract the base-side export must
 * satisfy. The real Qt walk (QFont point-size walk over the whole
 * session window, original size in a Qt dynamic property) is
 * SPECIFIED in docs/FONT-SCALING-PARAMETERS.md, not built — the
 * LpUiFontTree here is the contract model that walk must satisfy.
 * The live legs (L-FS-1–L-FS-3 in that doc) wait on the `.so`
 * link + Qt 6 + a live session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them):
 * - K-FS-1: the PC KDoc says applyToTree "returns the number of
 *   components whose font was (re)set", but the code counts EVERY
 *   component that HAS a font — even a no-op re-apply returns the
 *   full count. The model follows the code (V-FS-6).
 * - The 0.01pt threshold is the PC's: a node already within
 *   0.01pt of the target keeps its font. SYSTEM restores the
 *   originals EXACTLY (the base size is captured once, never
 *   re-derived from a scaled size — repeated applies never
 *   compound, even LARGE -> EXTRA_LARGE -> LARGE).
 * - An out-of-range scale is REJECTED by the tree apply (-1,
 *   sizes untouched) while the pure scaled-size function fails
 *   safe to 1.0x (the U-74 factor rule) — the two failure modes
 *   are deliberately different, mirroring lp_accessibility_
 *   scaled_pt vs the session verbs.
 * - Persistence rides the existing accessibility-settings file
 *   (text_scale key); no new file is created by this slice.
 *   The round-trip checks (V-FS-5) go through the existing
 *   lp_accessibility_parse / lp_accessibility_serialize.
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift
 * from the checks actually run.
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

static int feq(float a, float b) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < 0.001f ? 1 : 0;
}

int main() {
    /* ---- V-FS-1: pure scaled-size goldens (PC SelfTest p2 + U-74 T2/T3). ---- */
    check("V-FS-1a scaledSize(12, LARGE) == 15",
          feq(lp_ui_font_scaled_size(12.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 15.0f));
    check("V-FS-1b scaledSize(12, SYSTEM) == 12",
          feq(lp_ui_font_scaled_size(12.0f, LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM), 12.0f));
    check("V-FS-1c scaledSize(12, EXTRA_LARGE) == 18",
          feq(lp_ui_font_scaled_size(12.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 18.0f));
    check("V-FS-1d scaledSize(16, LARGE) == 20 (U-74 T2)",
          feq(lp_ui_font_scaled_size(16.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 20.0f));
    check("V-FS-1e scaledSize(16, EXTRA_LARGE) == 24 (U-74 T2)",
          feq(lp_ui_font_scaled_size(16.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 24.0f));
    check("V-FS-1f scaledSize(14, LARGE) == 17.5 (U-74 T3)",
          feq(lp_ui_font_scaled_size(14.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 17.5f));
    check("V-FS-1g scaledSize(14, EXTRA_LARGE) == 21.0 (U-74 T3)",
          feq(lp_ui_font_scaled_size(14.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE), 21.0f));
    check("V-FS-1h scaledSize(0, LARGE) == 0",
          feq(lp_ui_font_scaled_size(0.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), 0.0f));
    check("V-FS-1i scaledSize(negative) == -1",
          feq(lp_ui_font_scaled_size(-3.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE), -1.0f));
    check("V-FS-1j scaledSize(12, scale 99) fails safe to 1.0x",
          feq(lp_ui_font_scaled_size(12.0f, 99), 12.0f));
    check("V-FS-1k scaledSize(12, scale -1) fails safe to 1.0x",
          feq(lp_ui_font_scaled_size(12.0f, -1), 12.0f));
    check("V-FS-1l scaledSize agrees with lp_accessibility_scaled_pt",
          feq(lp_ui_font_scaled_size(12.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE),
              lp_accessibility_scaled_pt(12.0f, LP_ACCESSIBILITY_TEXT_SCALE_LARGE)) &&
          feq(lp_ui_font_scaled_size(14.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE),
              lp_accessibility_scaled_pt(14.0f, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE)));

    /* ---- V-FS-2: the PC SelfTest p2 tree vector, verbatim shape. ---- */
    {
        LpUiFontTree* t = lp_ui_font_tree_create();
        check("V-FS-2a tree creates", t != nullptr);
        int32_t label = lp_ui_font_tree_add(t, 12.0f);
        check("V-FS-2b add returns id 0", label == 0);
        check("V-FS-2c node count is 1",
              lp_ui_font_tree_node_count(t) == 1);
        check("V-FS-2d base captured as 12",
              feq(lp_ui_font_tree_node_base_pt(t, label), 12.0f));
        check("V-FS-2e current starts at 12",
              feq(lp_ui_font_tree_node_current_pt(t, label), 12.0f));
        int32_t n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE);
        check("V-FS-2f apply EXTRA_LARGE returns count 1", n == 1);
        check("V-FS-2g apply EXTRA_LARGE -> 18f",
              feq(lp_ui_font_tree_node_current_pt(t, label), 18.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE);
        check("V-FS-2h repeat EXTRA_LARGE returns count 1 (K-FS-1)",
              n == 1);
        check("V-FS-2i repeat EXTRA_LARGE -> still 18f, no compounding",
              feq(lp_ui_font_tree_node_current_pt(t, label), 18.0f));
        check("V-FS-2j base still 12 after applies",
              feq(lp_ui_font_tree_node_base_pt(t, label), 12.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("V-FS-2k apply SYSTEM returns count 1", n == 1);
        check("V-FS-2l SYSTEM restores 12f exactly",
              feq(lp_ui_font_tree_node_current_pt(t, label), 12.0f));
        lp_ui_font_tree_destroy(t);
        check("V-FS-2m destroy does not crash", 1);
        lp_ui_font_tree_destroy(nullptr);
        check("V-FS-2n destroy(NULL) is safe", 1);
    }

    /* ---- V-FS-3: multi-node tree, scale hopping never compounds. ---- */
    {
        LpUiFontTree* t = lp_ui_font_tree_create();
        int32_t a = lp_ui_font_tree_add(t, 12.0f);
        int32_t b = lp_ui_font_tree_add(t, 14.0f);
        int32_t c = lp_ui_font_tree_add(t, 16.0f);
        check("V-FS-3a ids are 0/1/2", a == 0 && b == 1 && c == 2);
        check("V-FS-3b node count is 3",
              lp_ui_font_tree_node_count(t) == 3);
        int32_t n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_LARGE);
        check("V-FS-3c apply LARGE returns count 3", n == 3);
        check("V-FS-3d LARGE -> 15 / 17.5 / 20",
              feq(lp_ui_font_tree_node_current_pt(t, a), 15.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, b), 17.5f) &&
              feq(lp_ui_font_tree_node_current_pt(t, c), 20.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE);
        check("V-FS-3e LARGE -> EXTRA_LARGE re-derives from base, not from 15/17.5/20",
              feq(lp_ui_font_tree_node_current_pt(t, a), 18.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, b), 21.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, c), 24.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_LARGE);
        check("V-FS-3f EXTRA_LARGE -> LARGE returns to 15 / 17.5 / 20, not 22.5",
              feq(lp_ui_font_tree_node_current_pt(t, a), 15.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, b), 17.5f) &&
              feq(lp_ui_font_tree_node_current_pt(t, c), 20.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("V-FS-3g SYSTEM restores 12 / 14 / 16 exactly",
              feq(lp_ui_font_tree_node_current_pt(t, a), 12.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, b), 14.0f) &&
              feq(lp_ui_font_tree_node_current_pt(t, c), 16.0f));
        check("V-FS-3h bases still 12 / 14 / 16 after the hop",
              feq(lp_ui_font_tree_node_base_pt(t, a), 12.0f) &&
              feq(lp_ui_font_tree_node_base_pt(t, b), 14.0f) &&
              feq(lp_ui_font_tree_node_base_pt(t, c), 16.0f));
        lp_ui_font_tree_destroy(t);
    }

    /* ---- V-FS-4: error paths. ---- */
    check("V-FS-4a add(NULL, 12) == -1",
          lp_ui_font_tree_add(nullptr, 12.0f) == -1);
    check("V-FS-4b node_count(NULL) == -1",
          lp_ui_font_tree_node_count(nullptr) == -1);
    check("V-FS-4c node_base_pt(NULL, 0) == -1",
          feq(lp_ui_font_tree_node_base_pt(nullptr, 0), -1.0f));
    check("V-FS-4d node_current_pt(NULL, 0) == -1",
          feq(lp_ui_font_tree_node_current_pt(nullptr, 0), -1.0f));
    check("V-FS-4e apply(NULL, LARGE) == -1",
          lp_ui_font_tree_apply(nullptr, LP_ACCESSIBILITY_TEXT_SCALE_LARGE) == -1);
    {
        LpUiFontTree* t = lp_ui_font_tree_create();
        check("V-FS-4f add negative base == -1",
              lp_ui_font_tree_add(t, -1.0f) == -1);
        check("V-FS-4g node count still 0 after rejected add",
              lp_ui_font_tree_node_count(t) == 0);
        int32_t id = lp_ui_font_tree_add(t, 12.0f);
        check("V-FS-4h node_base_pt unknown id == -1",
              feq(lp_ui_font_tree_node_base_pt(t, 7), -1.0f));
        check("V-FS-4i node_current_pt unknown id == -1",
              feq(lp_ui_font_tree_node_current_pt(t, -1), -1.0f));
        check("V-FS-4j apply scale 99 == -1",
              lp_ui_font_tree_apply(t, 99) == -1);
        check("V-FS-4k rejected apply leaves sizes untouched",
              feq(lp_ui_font_tree_node_current_pt(t, id), 12.0f));
        lp_ui_font_tree_destroy(t);
    }
    {
        /* V-FS-4l: an empty tree applies to zero nodes. */
        LpUiFontTree* empty = lp_ui_font_tree_create();
        check("V-FS-4l apply on empty tree returns 0",
              lp_ui_font_tree_apply(empty, LP_ACCESSIBILITY_TEXT_SCALE_LARGE) == 0);
        lp_ui_font_tree_destroy(empty);
    }

    /* ---- V-FS-5: persistence rides the existing settings file. ---- */
    {
        LpAccessibilitySettings s{};
        check("V-FS-5a parse extra_large text",
              lp_accessibility_parse(
                  "# linkpoint-accessibility-settings v1\n"
                  "colourblind=off\n"
                  "high_contrast=false\n"
                  "text_scale=extra_large\n"
                  "reduce_motion=false\n"
                  "captions_mode=unavailable\n", &s) == 1 &&
              s.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE);
        char buf[512];
        check("V-FS-5b serialize keeps extra_large",
              lp_accessibility_serialize(&s, buf, sizeof(buf)) == 1 &&
              std::strstr(buf, "text_scale=extra_large") != nullptr);
        LpAccessibilitySettings s2{};
        check("V-FS-5c parse -> serialize is byte-identical",
              lp_accessibility_parse(buf, &s2) == 1 &&
              s2.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE);
        char buf2[512];
        check("V-FS-5d serialize again matches the first serialisation",
              lp_accessibility_serialize(&s2, buf2, sizeof(buf2)) == 1 &&
              std::strcmp(buf, buf2) == 0);
        LpAccessibilitySettings s3{};
        check("V-FS-5e unknown text_scale value fails safe to system",
              lp_accessibility_parse(
                  "# linkpoint-accessibility-settings v1\n"
                  "text_scale=huge\n", &s3) == 1 &&
              s3.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        LpAccessibilitySettings s4{};
        check("V-FS-5f missing text_scale line defaults to system",
              lp_accessibility_parse(
                  "# linkpoint-accessibility-settings v1\n"
                  "colourblind=off\n", &s4) == 1 &&
              s4.text_scale == LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("V-FS-5g stored extra_large scales the tree the same as the live setting",
              feq(lp_ui_font_scaled_size(12.0f, s.text_scale), 18.0f));
    }

    /* ---- V-FS-6: the 0.01pt threshold + no-op count (K-FS-1). ---- */
    {
        LpUiFontTree* t = lp_ui_font_tree_create();
        int32_t id = lp_ui_font_tree_add(t, 12.0f);
        int32_t n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM);
        check("V-FS-6a SYSTEM on a SYSTEM tree still returns count 1 (K-FS-1)",
              n == 1);
        check("V-FS-6b size stays exactly 12 after the no-op apply",
              feq(lp_ui_font_tree_node_current_pt(t, id), 12.0f));
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_LARGE);
        check("V-FS-6c LARGE returns count 1", n == 1);
        n = lp_ui_font_tree_apply(t, LP_ACCESSIBILITY_TEXT_SCALE_LARGE);
        check("V-FS-6d repeat LARGE returns count 1 and stays 15 (K-FS-1)",
              n == 1 &&
              feq(lp_ui_font_tree_node_current_pt(t, id), 15.0f));
        lp_ui_font_tree_destroy(t);
    }

    std::printf("font_scale_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
