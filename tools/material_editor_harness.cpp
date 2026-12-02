/*
 * material_editor_harness — non-Qt check of the linkpoint-base C ABI
 * live material editor state model (Phase 4, design §6, sessions
 * 263/264).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_material_editor_* pure helper and the single
 * session verb lp_commit_face_material_edit in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The pure helpers compute for real
 * (resolveEditorState / applyEdit / buildOverrideDocument /
 * alphaFromTransparency / transparencyFromAlpha +
 * ResolvedPbr.resolve); the commit verb fails honestly with rc 1
 * (base_not_linked) until the base exports the ABI.
 *
 * Vectors are the trunk's own, pinned in
 * core/src/test/kotlin/app/linkpoint/core/MaterialEditorTest.kt
 * (18/18 on the trunk): no-material / nil-UUID / blank defaults
 * + disabled controls, base-only editable values, override merge
 * over base, override with no base, dirty-bit + value per edit,
 * non-editable no-op, transparency round-trip (alpha =
 * 1 - transparency/100), base-colour edit keeps alpha, dirty
 * gate on buildOverrideDocument, texture clear/set, double-sided
 * + alpha-mode + cutoff accumulation, transforms surviving the
 * merge, factor clamping, multiple-edit dirty accumulation.
 * The C harness adds: the sDefault fill, the blank-sentinel
 * string, the nil-UUID rule, the dirty-bit test helper, the
 * commit verb's honest failure, and the NULL-argument guards.
 *
 * Deliberately NOT probed here: no selection / picking symbol
 * exists (the editor takes objectId + side as input — the
 * selection model is a separate prerequisite chunk, not
 * invented here); no floater / UI symbol exists (the Qt 6
 * live_material_editor window is specified in
 * docs/MATERIAL-EDITOR-PARAMETERS.md, not declared); no
 * queue / flush decomposition symbol exists (queue +
 * flush-immediately are inside the atomic commit verb); no
 * ModifyMaterialParams cap symbol, no asset-fetch symbol, no
 * material-instance / renderer symbol, no Object-tab
 * MultipleObjectUpdate symbol, no presence-aware serializer
 * (the trunk emits the full merged document — see the header).
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with a rezzed prim carrying a PBR
 * material: resolve shows the merged values, a live edit sends
 * on every control commit (no Apply/OK), the merged override
 * document arrives at the ModifyMaterialParams cap, and a
 * second commit while one is in flight is refused by the
 * mOverrideInProgress guard.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want) {
    return std::fabs(got - want) < 0.001f;
}

static int near3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0]) && nearf(got[1], want[1]) &&
           nearf(got[2], want[2]);
}

static int near4(const float got[4], const float want[4]) {
    return near3(got, want) && nearf(got[3], want[3]);
}

/* Trunk test fixtures (MaterialEditorTest.kt). */
static const char* kMaterialId = "11111111-2222-3333-4444-555555555555";
static const char* kBaseTex = "22222222-3333-4444-5555-666666666666";
static const char* kEmissiveTex = "33333333-4444-5555-6666-777777777777";

static void base_material(LpGltfMaterial* m) {
    lp_gltf_material_defaults(m);
    m->base_color[0] = 0.2f;
    m->base_color[1] = 0.4f;
    m->base_color[2] = 0.6f;
    m->base_color[3] = 0.8f;
    m->metallic_factor = 0.3f;
    m->roughness_factor = 0.7f;
    std::strncpy(m->textures[LP_MATERIAL_TEX_BASE_COLOR], kBaseTex, 36);
    m->textures[LP_MATERIAL_TEX_BASE_COLOR][36] = '\0';
    m->has_texture[LP_MATERIAL_TEX_BASE_COLOR] = 1;
}

int main() {
    std::printf("material editor (Phase 4) — stub check\n");

    /* sDefault fill (GltfMaterial()). */
    LpGltfMaterial def{};
    lp_gltf_material_defaults(&def);
    const float kWhite4[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    const float kBlack3[3] = {0.0f, 0.0f, 0.0f};
    check("defaults base colour (1,1,1,1)", near4(def.base_color, kWhite4));
    check("defaults metallic 1.0", nearf(def.metallic_factor, 1.0f));
    check("defaults roughness 1.0", nearf(def.roughness_factor, 1.0f));
    check("defaults emissive (0,0,0)", near3(def.emissive, kBlack3));
    check("defaults alpha mode OPAQUE", def.alpha_mode == LP_MATERIAL_ALPHA_OPAQUE);
    check("defaults alpha cutoff 0.5", nearf(def.alpha_cutoff, 0.5f));
    check("defaults single-sided", def.double_sided == 0);
    check("defaults no textures", def.has_texture[0] == 0 && def.has_texture[1] == 0 &&
          def.has_texture[2] == 0 && def.has_texture[3] == 0);

    /* Constants. */
    check("blank sentinel is 968cbad0-4dad-d64e-71b5-72bf13ad051a",
          std::strcmp(LP_BLANK_MATERIAL_ASSET_ID,
                      "968cbad0-4dad-d64e-71b5-72bf13ad051a") == 0);
    check("nil UUID is all zeros",
          std::strcmp(LP_MATERIAL_NIL_UUID,
                      "00000000-0000-0000-0000-000000000000") == 0);
    check("MAX_MATERIAL_UPDATES is 255", LP_MATERIAL_MAX_UPDATES == 255);
    check("editor field count is 11", LP_MATERIAL_EDITOR_FIELD_COUNT == 11);

    /* Transparency <-> alpha helpers. */
    check("alphaFromTransparency(75) is 0.25",
          nearf(lp_material_alpha_from_transparency(75.0f), 0.25f));
    check("transparencyFromAlpha(0.25) is 75",
          nearf(lp_material_transparency_from_alpha(0.25f), 75.0f));
    check("alphaFromTransparency(0) is 1",
          nearf(lp_material_alpha_from_transparency(0.0f), 1.0f));
    check("alphaFromTransparency(100) is 0",
          nearf(lp_material_alpha_from_transparency(100.0f), 0.0f));
    check("alphaFromTransparency clamps above 100 to 0",
          nearf(lp_material_alpha_from_transparency(150.0f), 0.0f));
    check("alphaFromTransparency clamps below 0 to 1",
          nearf(lp_material_alpha_from_transparency(-10.0f), 1.0f));

    /* No material: defaults, not editable, nothing to send. */
    LpMaterialEditorState st{};
    check("resolve null id returns 0",
          lp_material_editor_resolve(nullptr, nullptr, nullptr, &st) == 0);
    check("no material face state", st.face_state == LP_MATERIAL_FACE_NO_MATERIAL);
    check("no material is not editable", st.editable == 0);
    check("no material has no override", st.has_override == 0);
    check("no material has no unsaved changes", st.has_unsaved_changes == 0);
    check("no material shows sDefault base colour", near4(st.material.base_color, kWhite4));
    LpGltfMaterial doc{};
    check("buildOverrideDocument returns 0 when clean",
          lp_material_editor_build_override_document(&st, &doc) == 0);

    /* Nil UUID is no material, like a NULL id. */
    check("resolve nil UUID is NO_MATERIAL",
          lp_material_editor_resolve(nullptr, nullptr, LP_MATERIAL_NIL_UUID, &st) == 0 &&
          st.face_state == LP_MATERIAL_FACE_NO_MATERIAL &&
          st.editable == 0);
    check("resolve empty id is NO_MATERIAL",
          lp_material_editor_resolve(nullptr, nullptr, "", &st) == 0 &&
          st.face_state == LP_MATERIAL_FACE_NO_MATERIAL);

    /* Blank sentinel: defaults, disabled, id recorded. */
    check("resolve blank returns 0",
          lp_material_editor_resolve(nullptr, nullptr,
                                     LP_BLANK_MATERIAL_ASSET_ID, &st) == 0);
    check("blank face state", st.face_state == LP_MATERIAL_FACE_BLANK);
    check("blank is not editable", st.editable == 0);
    check("blank records the sentinel as base id",
          std::strcmp(st.base_material_id, LP_BLANK_MATERIAL_ASSET_ID) == 0);
    check("blank shows sDefault base colour", near4(st.material.base_color, kWhite4));

    /* Base-only: editable, merged values, transparency from alpha. */
    LpGltfMaterial base{};
    base_material(&base);
    check("resolve base-only returns 0",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    check("base-only face state", st.face_state == LP_MATERIAL_FACE_BASE_ONLY);
    check("base-only is editable", st.editable == 1);
    check("base-only has no override", st.has_override == 0);
    check("base-only metallic 0.3", nearf(st.material.metallic_factor, 0.3f));
    check("base-only roughness 0.7", nearf(st.material.roughness_factor, 0.7f));
    const float kBaseColor[4] = {0.2f, 0.4f, 0.6f, 0.8f};
    check("base-only base colour", near4(st.material.base_color, kBaseColor));
    check("base-only transparency 20 (alpha 0.8)",
          nearf(st.transparency, 20.0f));
    check("base-only base texture present",
          st.material.has_texture[LP_MATERIAL_TEX_BASE_COLOR] == 1 &&
          std::strcmp(st.material.textures[LP_MATERIAL_TEX_BASE_COLOR], kBaseTex) == 0);

    /* Override merges over base. */
    LpMaterialOverride ov{};
    ov.has_base_color = 1;
    ov.base_color[0] = 1.0f;
    ov.base_color[1] = 0.0f;
    ov.base_color[2] = 0.0f;
    ov.base_color[3] = 1.0f;
    ov.has_metallic_factor = 1;
    ov.metallic_factor = 0.9f;
    check("resolve override returns 0",
          lp_material_editor_resolve(&base, &ov, kMaterialId, &st) == 0);
    check("override face state", st.face_state == LP_MATERIAL_FACE_OVERRIDE);
    check("override is editable", st.editable == 1);
    check("override has override", st.has_override == 1);
    const float kRed4[4] = {1.0f, 0.0f, 0.0f, 1.0f};
    check("override base colour wins", near4(st.material.base_color, kRed4));
    check("override metallic 0.9 wins", nearf(st.material.metallic_factor, 0.9f));
    check("override keeps base roughness 0.7", nearf(st.material.roughness_factor, 0.7f));
    check("override keeps base texture",
          st.material.has_texture[LP_MATERIAL_TEX_BASE_COLOR] == 1);

    /* Override with no base: override values, sDefaults for the rest. */
    LpMaterialOverride ov2{};
    ov2.has_metallic_factor = 1;
    ov2.metallic_factor = 0.4f;
    check("resolve override-no-base returns 0",
          lp_material_editor_resolve(nullptr, &ov2, kMaterialId, &st) == 0);
    check("override-no-base face state", st.face_state == LP_MATERIAL_FACE_OVERRIDE);
    check("override-no-base metallic 0.4", nearf(st.material.metallic_factor, 0.4f));
    check("override-no-base roughness falls back to 1.0",
          nearf(st.material.roughness_factor, 1.0f));

    /* Edit sets the dirty bit and the value; the original is untouched. */
    check("resolve base-only for edit",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    LpMaterialEdit edit{};
    edit.field = LP_MATERIAL_FIELD_METALLIC_FACTOR;
    edit.factor = 0.5f;
    LpMaterialEditorState edited{};
    check("applyEdit returns 0",
          lp_material_editor_apply_edit(&st, &edit, &edited) == 0);
    check("edit sets only the METALLIC_FACTOR dirty bit",
          edited.dirty_mask == (1u << LP_MATERIAL_FIELD_METALLIC_FACTOR));
    check("dirty_has agrees on the set bit",
          lp_material_editor_dirty_has(edited.dirty_mask,
                                       LP_MATERIAL_FIELD_METALLIC_FACTOR) == 1);
    check("dirty_has is 0 on an unset bit",
          lp_material_editor_dirty_has(edited.dirty_mask,
                                       LP_MATERIAL_FIELD_ROUGHNESS_FACTOR) == 0);
    check("edit marks unsaved changes", edited.has_unsaved_changes == 1);
    check("edit metallic is 0.5", nearf(edited.material.metallic_factor, 0.5f));
    check("edit leaves roughness 0.7", nearf(edited.material.roughness_factor, 0.7f));
    check("original state is untouched (metallic still 0.3)",
          nearf(st.material.metallic_factor, 0.3f));

    /* Edit on a non-editable state is a no-op. */
    check("resolve blank for no-op edit",
          lp_material_editor_resolve(nullptr, nullptr,
                                     LP_BLANK_MATERIAL_ASSET_ID, &st) == 0);
    LpMaterialEditorState noop{};
    check("applyEdit on blank returns 0",
          lp_material_editor_apply_edit(&st, &edit, &noop) == 0);
    check("no-op edit leaves dirty empty", noop.dirty_mask == 0);
    check("no-op edit leaves the material at sDefault",
          near4(noop.material.base_color, kWhite4));
    check("buildOverrideDocument returns 0 after no-op edit",
          lp_material_editor_build_override_document(&noop, &doc) == 0);

    /* Transparency edit: alpha 0.75, spinner 25, BASE_COLOR bit. */
    check("resolve base-only for transparency",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    LpMaterialEdit tedit{};
    tedit.field = LP_MATERIAL_FIELD_BASE_COLOR;
    tedit.use_percent = 1;
    tedit.percent = 25.0f;
    check("applyEdit transparency returns 0",
          lp_material_editor_apply_edit(&st, &tedit, &edited) == 0);
    check("transparency edit sets alpha 0.75",
          nearf(edited.material.base_color[3], 0.75f));
    check("transparency edit reports spinner 25",
          nearf(edited.transparency, 25.0f));
    check("transparency edit sets the BASE_COLOR dirty bit",
          edited.dirty_mask == (1u << LP_MATERIAL_FIELD_BASE_COLOR));
    check("transparency edit keeps the RGB channels",
          nearf(edited.material.base_color[0], 0.2f) &&
          nearf(edited.material.base_color[1], 0.4f) &&
          nearf(edited.material.base_color[2], 0.6f));

    /* Base-colour edit keeps alpha. */
    LpMaterialEdit cedit{};
    cedit.field = LP_MATERIAL_FIELD_BASE_COLOR;
    cedit.rgb[0] = 1.0f;
    cedit.rgb[1] = 0.0f;
    cedit.rgb[2] = 0.0f;
    check("applyEdit base colour returns 0",
          lp_material_editor_apply_edit(&st, &cedit, &edited) == 0);
    const float kRedKeepAlpha[4] = {1.0f, 0.0f, 0.0f, 0.8f};
    check("base-colour edit keeps alpha 0.8",
          near4(edited.material.base_color, kRedKeepAlpha));

    /* Dirty gate: clean state sends nothing; dirty state sends the merge. */
    check("buildOverrideDocument returns 0 when clean",
          lp_material_editor_build_override_document(&st, &doc) == 0);
    check("resolve override for dirty build",
          lp_material_editor_resolve(&base, &ov, kMaterialId, &st) == 0);
    LpMaterialEdit redit{};
    redit.field = LP_MATERIAL_FIELD_ROUGHNESS_FACTOR;
    redit.factor = 0.1f;
    check("applyEdit roughness returns 0",
          lp_material_editor_apply_edit(&st, &redit, &edited) == 0);
    check("buildOverrideDocument returns 1 when dirty",
          lp_material_editor_build_override_document(&edited, &doc) == 1);
    check("built doc roughness 0.1", nearf(doc.roughness_factor, 0.1f));
    check("built doc keeps merged metallic 0.9", nearf(doc.metallic_factor, 0.9f));
    check("built doc keeps base texture",
          doc.has_texture[LP_MATERIAL_TEX_BASE_COLOR] == 1 &&
          std::strcmp(doc.textures[LP_MATERIAL_TEX_BASE_COLOR], kBaseTex) == 0);

    /* Texture clear removes the slot; texture set adds one. */
    check("resolve base-only for texture edits",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    LpMaterialEdit clear{};
    clear.field = LP_MATERIAL_FIELD_BASE_COLOR_TEXTURE;
    clear.has_texture_id = 0;
    check("applyEdit texture clear returns 0",
          lp_material_editor_apply_edit(&st, &clear, &edited) == 0);
    check("texture clear removes the slot",
          edited.material.has_texture[LP_MATERIAL_TEX_BASE_COLOR] == 0);
    check("texture clear sets the BASE_COLOR_TEXTURE bit",
          edited.dirty_mask == (1u << LP_MATERIAL_FIELD_BASE_COLOR_TEXTURE));
    LpMaterialEdit set{};
    set.field = LP_MATERIAL_FIELD_EMISSIVE_TEXTURE;
    set.has_texture_id = 1;
    std::strncpy(set.texture_id, kEmissiveTex, 36);
    set.texture_id[36] = '\0';
    check("applyEdit texture set returns 0",
          lp_material_editor_apply_edit(&st, &set, &edited) == 0);
    check("texture set adds the emissive slot",
          edited.material.has_texture[LP_MATERIAL_TEX_EMISSIVE] == 1 &&
          std::strcmp(edited.material.textures[LP_MATERIAL_TEX_EMISSIVE],
                      kEmissiveTex) == 0);
    check("texture set sets the EMISSIVE_TEXTURE bit",
          edited.dirty_mask == (1u << LP_MATERIAL_FIELD_EMISSIVE_TEXTURE));

    /* Double-sided + alpha mode + cutoff accumulate dirty bits. */
    LpMaterialEdit ded{};
    ded.field = LP_MATERIAL_FIELD_DOUBLE_SIDED;
    ded.boolean_value = 1;
    check("applyEdit double-sided returns 0",
          lp_material_editor_apply_edit(&st, &ded, &edited) == 0);
    LpMaterialEdit aed{};
    aed.field = LP_MATERIAL_FIELD_ALPHA_MODE;
    aed.alpha_mode = LP_MATERIAL_ALPHA_MASK;
    LpMaterialEditorState edited2{};
    check("applyEdit alpha mode returns 0",
          lp_material_editor_apply_edit(&edited, &aed, &edited2) == 0);
    LpMaterialEdit cut{};
    cut.field = LP_MATERIAL_FIELD_ALPHA_CUTOFF;
    cut.factor = 0.3f;
    LpMaterialEditorState edited3{};
    check("applyEdit alpha cutoff returns 0",
          lp_material_editor_apply_edit(&edited2, &cut, &edited3) == 0);
    check("double-sided edit lands", edited3.material.double_sided == 1);
    check("alpha mode edit lands MASK",
          edited3.material.alpha_mode == LP_MATERIAL_ALPHA_MASK);
    check("alpha cutoff edit lands 0.3", nearf(edited3.material.alpha_cutoff, 0.3f));
    const uint32_t kThreeBits =
        (1u << LP_MATERIAL_FIELD_DOUBLE_SIDED) |
        (1u << LP_MATERIAL_FIELD_ALPHA_MODE) |
        (1u << LP_MATERIAL_FIELD_ALPHA_CUTOFF);
    check("three edits accumulate three dirty bits",
          edited3.dirty_mask == kThreeBits);

    /* Transforms survive the merge, through the built document. */
    LpMaterialOverride ov3{};
    ov3.has_transform[LP_MATERIAL_TEX_NORMAL] = 1;
    ov3.transforms[LP_MATERIAL_TEX_NORMAL].scale_u = 2.0f;
    ov3.transforms[LP_MATERIAL_TEX_NORMAL].scale_v = 3.0f;
    check("resolve transform override returns 0",
          lp_material_editor_resolve(&base, &ov3, kMaterialId, &st) == 0);
    check("transform survives resolve (scaleU 2)",
          nearf(st.material.transforms[LP_MATERIAL_TEX_NORMAL].scale_u, 2.0f));
    check("transform survives resolve (scaleV 3)",
          nearf(st.material.transforms[LP_MATERIAL_TEX_NORMAL].scale_v, 3.0f));
    check("applyEdit metallic returns 0 (transform state)",
          lp_material_editor_apply_edit(&st, &edit, &edited) == 0);
    check("buildOverrideDocument returns 1 (transform state)",
          lp_material_editor_build_override_document(&edited, &doc) == 1);
    check("transform survives the built doc (scaleU 2)",
          nearf(doc.transforms[LP_MATERIAL_TEX_NORMAL].scale_u, 2.0f));
    check("transform survives the built doc (scaleV 3)",
          nearf(doc.transforms[LP_MATERIAL_TEX_NORMAL].scale_v, 3.0f));

    /* Factors are clamped. */
    check("resolve base-only for clamping",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    LpMaterialEdit clamp{};
    clamp.field = LP_MATERIAL_FIELD_METALLIC_FACTOR;
    clamp.factor = 2.0f;
    check("applyEdit metallic 2 returns 0",
          lp_material_editor_apply_edit(&st, &clamp, &edited) == 0);
    check("metallic clamps to 1", nearf(edited.material.metallic_factor, 1.0f));
    clamp.field = LP_MATERIAL_FIELD_ROUGHNESS_FACTOR;
    clamp.factor = -1.0f;
    check("applyEdit roughness -1 returns 0",
          lp_material_editor_apply_edit(&edited, &clamp, &edited2) == 0);
    check("roughness clamps to 0", nearf(edited2.material.roughness_factor, 0.0f));
    clamp.field = LP_MATERIAL_FIELD_ALPHA_CUTOFF;
    clamp.factor = 5.0f;
    check("applyEdit cutoff 5 returns 0",
          lp_material_editor_apply_edit(&edited2, &clamp, &edited3) == 0);
    check("alpha cutoff clamps to 1", nearf(edited3.material.alpha_cutoff, 1.0f));

    /* Multiple edits accumulate dirty bits. */
    check("resolve base-only for accumulation",
          lp_material_editor_resolve(&base, nullptr, kMaterialId, &st) == 0);
    check("applyEdit metallic returns 0 (accumulation)",
          lp_material_editor_apply_edit(&st, &edit, &edited) == 0);
    LpMaterialEdit eed{};
    eed.field = LP_MATERIAL_FIELD_EMISSIVE_COLOR;
    eed.rgb[0] = 0.1f;
    eed.rgb[1] = 0.2f;
    eed.rgb[2] = 0.3f;
    check("applyEdit emissive returns 0",
          lp_material_editor_apply_edit(&edited, &eed, &edited2) == 0);
    const uint32_t kTwoBits =
        (1u << LP_MATERIAL_FIELD_METALLIC_FACTOR) |
        (1u << LP_MATERIAL_FIELD_EMISSIVE_COLOR);
    check("two edits accumulate two dirty bits", edited2.dirty_mask == kTwoBits);
    const float kEmissive[3] = {0.1f, 0.2f, 0.3f};
    check("emissive edit lands", near3(edited2.material.emissive, kEmissive));

    /* The commit verb fails honestly against the stub. */
    check("commit returns 1 (base_not_linked)",
          lp_commit_face_material_edit(kMaterialId, 0, &base) == 1);
    check("commit with NULL material returns 1",
          lp_commit_face_material_edit(kMaterialId, 0, nullptr) == 1);

    /* NULL-argument guards. */
    check("resolve NULL out returns 1",
          lp_material_editor_resolve(nullptr, nullptr, kMaterialId, nullptr) == 1);
    check("applyEdit NULL state returns 1",
          lp_material_editor_apply_edit(nullptr, &edit, &edited) == 1);
    check("applyEdit NULL edit returns 1",
          lp_material_editor_apply_edit(&st, nullptr, &edited) == 1);
    check("buildOverrideDocument NULL state returns -1",
          lp_material_editor_build_override_document(nullptr, &doc) == -1);
    check("buildOverrideDocument NULL out returns -1",
          lp_material_editor_build_override_document(&edited, nullptr) == -1);
    check("dirty_has out-of-range field returns 0",
          lp_material_editor_dirty_has(0xFFFFFFFFu,
                                       (LpMaterialEditorField)99) == 0);

    if (failures == 0)
        std::printf("material_editor_harness: ALL OK\n");
    else
        std::printf("material_editor_harness: %d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
