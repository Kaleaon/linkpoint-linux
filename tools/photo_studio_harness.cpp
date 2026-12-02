/*
 * photo_studio_harness — non-Qt check of the linkpoint-base C ABI
 * Photo studio / poser contract (U-53, mirror cycle 53; design §14,
 * CORE LANDED in linkpoint-base remote main 64bf57bc, verified
 * present on current remote base main f251ca87: scene/Poser.kt blob
 * e5fb34e0, scene/PhotoTools.kt blob e441724b, ViewerSession.kt blob
 * 1188ea69, Math.kt blob 6648392c, AnimationPlayer.kt blob e681c7c2,
 * AvatarSkeleton.kt blob ca94e799 — remote blob SHAs == local file
 * hashes, pinned field-for-field).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Photo studio / poser"
 * section): the poser override map over the AnimationPlayer pose-map
 * level (bone-by-bone deltas incl. the 30 finger bones,
 * interpolation exponential tau=0.25 s, snap at residual < 1e-6,
 * mirror/clone/swap, undo/redo whole-map snapshots bounded to 64,
 * T-pose clears undo, motion-state capture, LLSD save/load in the
 * `linkpoint-pose` v1 record form; scale overrides SAVED but NOT
 * rendered — JointPose has no scale channel), the photo-tools typed
 * settings model (DoF, lens flare, vignette, motion blur, B&W,
 * shadow distance decoupled from draw distance — the shell's
 * Filament post-processing consumes it, no rendering in core;
 * motion blur has NO Filament built-in — shell implements with a
 * custom post-process material, default off), Quat.conjugated() /
 * inversed(), AnimationPlayer.playingStartedAt(), the ViewerSession
 * poser surface (poser, posedPose(), set/clear bone overrides,
 * save/load pose, pose presets, setLegacyPoseAnimation); U-31 bounds
 * verbs now read posedPose. Wire: NONE — the poser sends only
 * ordinary AgentAnimation START/STOP. OUT OF SCOPE: orbit camera
 * (U-61/U-66), BVH export, snapshot/readback seam.
 *
 * Pure helpers are computed for real by the stub (bone identity,
 * interpolation factor + snap, mirror reflection, rotation-delta
 * math, target rotation, photo defaults + validation); the 26
 * counted session verbs (PROPOSED-ONLY — the C-ABI claim freezes
 * the count: +26 -> 270 standalone / 280 standing order) fail
 * honestly (LP_NOT_LINKED; the text getters echo their defined
 * empty forms). No live leg is claimed — the base has NO exported
 * C ABI yet (no @CName exports, no `.so`), there is no Qt 6 on
 * this VM, and the header remains a documented target contract the
 * base-side export must satisfy.
 *
 * Live legs stated here as the real-.so checks, NOT faked against
 * the stub:
 *   V1 interpolation convergence: a shoulder 90-degree override
 *      moves the posed map and the spatial extents (live leg A:
 *      max z 2.061 -> 2.414); a 300 ms sample is only ~70%
 *      converged — live probes settle ~4 s.
 *   V2 T-pose returns the avatar to its rest extents exactly,
 *      and clears the undo queue.
 *   V3 save -> clear -> load round-trips the chest override
 *      (live leg A); load of a legacy absolute (no `version`)
 *      record converts to deltas; unknown joints skipped.
 *   V4 preset save/load/delete in session; preset file
 *      round-trip in the real ~/.config/linkpoint/poses/ layout.
 *   V5 legacy pose animation START then STOP on the wire (live
 *      legs A+C: SIT_GENERIC from the tester's live circuit).
 *   V6 motion-state capture + startPoseAnimations starts the
 *      captured motions as one batched AgentAnimation.
 *   V7 photo settings held (live leg A: DoF focus 3.5 m,
 *      shadowFar 200 m); Filament post-processing consumes
 *      them (DoF focus, bloom lens flare, vignette, B&W
 *      saturation 0, shadowFar + cascade splits, custom
 *      motion-blur material).
 *   V8 U-31 bounds verbs read posedPose: posed extents track
 *      the override; unposed extents are byte-identical.
 *   V9 mirror/clone/swap on a live pose (left/right arm
 *      symmetry); unknown joint names refused, never stored.
 *   V10 undo/redo across a whole-map snapshot; 64-entry bound
 *      (oldest drops).
 * The live legs wait on the `.so` link + a live session + the
 * Filament 3D view.
 *
 * Traps this harness pins (do not "fix" them): scale is saved,
 * never rendered; 300 ms is ~70% converged, settle ~4 s for
 * live probes; undo is whole-map, bounded 64, T-pose clears
 * it; identity delta clears the entry; unknown joint names
 * are refused, never stored; mirror negates the x/z quaternion
 * components; zero-base is rotation-only; absent `version`
 * loads as absolutes, version 1 as deltas, anything else
 * fails the whole load; unknown joints on load are skipped,
 * not failed; a present-but-malformed channel fails the
 * whole load; presets are in-session only in the core; the
 * legacy pose path is stop-old-then-start-new in ONE batched
 * AgentAnimation; startPoseAnimations is self-only and
 * no-ops when disconnected or empty; motion blur has no
 * Filament built-in (custom material, default off);
 * shadowFar is decoupled from draw distance; cascade splits
 * are ascending fractions in (0, 1); B&W is saturation 0.0
 * in LINEAR space; posedPose returns the same base map
 * while not posing; Quat.inversed() of a zero quaternion is
 * IDENTITY, never NaN (Math.kt:39-45).
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles, and a live counter cannot drift from the checks
 * actually run.
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int quat_near(const float a[4], const float b[4], float eps) {
    for (int i = 0; i < 4; i++)
        if (std::fabs(a[i] - b[i]) > eps) return 0;
    return 1;
}

/* Rotation about Z by `angle` radians (Math.kt Quat.aroundZ). */
static void quat_z(float angle, float out[4]) {
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = std::sin(angle * 0.5f);
    out[3] = std::cos(angle * 0.5f);
}

static LpPoserBone identity_bone() {
    LpPoserBone bone;
    std::memset(&bone, 0, sizeof(bone));
    std::strcpy(bone.name, "mChest");
    bone.rotation_delta[0] = 0.0f;
    bone.rotation_delta[1] = 0.0f;
    bone.rotation_delta[2] = 0.0f;
    bone.rotation_delta[3] = 1.0f;
    return bone;
}

/* The empty-pose LLSD-XML form (Poser.savePose with no overrides
 * and no motion states, via Llsd.toXml) — must match the header
 * KDoc and the stub echo byte for byte. */
static const char* kEmptyPoseText =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?><llsd><map>"
    "<key>format</key><string>linkpoint-pose</string>"
    "<key>version</key><integer>1</integer>"
    "<key>delta_save</key><boolean>1</boolean>"
    "<key>joints</key><array></array>"
    "<key>motion_states</key><array></array>"
    "</map></llsd>";

int main() {
    char out[1024];
    char small[8];
    float q[4], q2[4], q3[4];
    LpPhotoTools settings;
    LpStatus st = LP_OK;

    /* --- A. Constants: the pinned record form + the
     * interpolation / undo constants. --- */
    check("LP_POSE_FORMAT is linkpoint-pose",
          std::strcmp(LP_POSE_FORMAT, "linkpoint-pose") == 0);
    check("LP_POSE_VERSION is 1", LP_POSE_VERSION == 1);
    check("LP_POSER_INTERPOLATION_TIME is 0.25 s",
          LP_POSER_INTERPOLATION_TIME == 0.25);
    check("LP_POSER_CLOSE_ENOUGH is 1e-6",
          LP_POSER_CLOSE_ENOUGH == 1e-6);
    check("LP_POSER_MAX_UNDO is 64", LP_POSER_MAX_UNDO == 64);

    /* --- B. Bone identity (JointOverride.isIdentity). --- */
    {
        LpPoserBone bone = identity_bone();
        check("identity bone is identity",
              lp_poser_bone_is_identity(&bone) == 1);
        bone.rotation_delta[2] = 0.5f;
        check("rotation delta breaks identity",
              lp_poser_bone_is_identity(&bone) == 0);
        bone = identity_bone();
        bone.has_position = 1;
        check("position delta breaks identity",
              lp_poser_bone_is_identity(&bone) == 0);
        bone = identity_bone();
        bone.has_scale = 1;
        check("scale delta breaks identity (saved, not rendered)",
              lp_poser_bone_is_identity(&bone) == 0);
        bone = identity_bone();
        bone.zero_base = 1;
        check("zero_base alone does NOT break identity",
              lp_poser_bone_is_identity(&bone) == 1);
        check("NULL bone is not identity",
              lp_poser_bone_is_identity(nullptr) == 0);
    }

    /* --- C. Interpolation factor: 1 - exp(-dt / 0.25). --- */
    check("factor(0) is 0",
          lp_poser_interpolation_factor(0.0) == 0.0f);
    check("factor(-1) is 0 (no time passed)",
          lp_poser_interpolation_factor(-1.0) == 0.0f);
    check("factor(0.25) is 1-e^-1",
          std::fabs(lp_poser_interpolation_factor(0.25) -
                    0.63212055f) < 1e-6f);
    check("factor(0.3) is ~70% — the 300 ms trap",
          std::fabs(lp_poser_interpolation_factor(0.3) -
                    0.69880579f) < 1e-6f);
    check("factor(1.0) is 1-e^-4",
          std::fabs(lp_poser_interpolation_factor(1.0) -
                    0.98168436f) < 1e-6f);
    check("factor(4.0) is ~1 (settled)",
          std::fabs(lp_poser_interpolation_factor(4.0) -
                    0.99999989f) < 1e-6f);
    check("factor(inf) is 1 (first call applies outright)",
          lp_poser_interpolation_factor(
              std::numeric_limits<double>::infinity()) == 1.0f);
    check("factor(NaN) is 1 (clock jump)",
          lp_poser_interpolation_factor(
              std::numeric_limits<double>::quiet_NaN()) == 1.0f);

    /* --- D. Snap: residual (1 - factor) < 1e-6. --- */
    check("not snapped at dt=0", lp_poser_is_snapped(0.0) == 0);
    check("not snapped at dt=0.25", lp_poser_is_snapped(0.25) == 0);
    check("not snapped at dt=3.0 (residual e^-12 ~ 6.1e-6)",
          lp_poser_is_snapped(3.0) == 0);
    check("snapped at dt=3.5 (residual e^-14 ~ 8.3e-7)",
          lp_poser_is_snapped(3.5) == 1);
    check("snapped at dt=4.0", lp_poser_is_snapped(4.0) == 1);

    /* --- E. Mirror rotation: negate x and z (reflectRotation). --- */
    quat_z(0.0f, q);
    lp_poser_mirror_rotation(q, q2);
    check("mirror of identity is identity",
          quat_near(q2, q, 1e-6f));
    quat_z(1.5707963f, q); /* 90 deg about Z */
    lp_poser_mirror_rotation(q, q2);
    quat_z(-1.5707963f, q3);
    check("mirror of Z+90 is Z-90",
          quat_near(q2, q3, 1e-6f));
    lp_poser_mirror_rotation(q2, q3);
    check("mirror twice is the original",
          quat_near(q3, q, 1e-6f));

    /* --- F. Rotation delta-for: target * inverse(base). --- */
    {
        float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        float zero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        quat_z(1.5707963f, q); /* Z90 target */
        lp_poser_rotation_delta_for(q, ident, q2);
        check("delta_for(Z90, identity) is Z90",
              quat_near(q2, q, 1e-6f));
        quat_z(0.78539816f, q3); /* Z45 */
        lp_poser_rotation_delta_for(q3, q3, q2);
        check("delta_for(Z45, Z45) is identity",
              quat_near(q2, ident, 1e-6f));
        quat_z(1.5707963f, q); /* Z90 */
        lp_poser_rotation_delta_for(q, q3, q2);
        check("delta_for(Z90, Z45) is Z45",
              quat_near(q2, q3, 1e-6f));
        /* Zero base inverts to IDENTITY (Math.kt:39-45), so the
         * delta is the target itself — never NaN. */
        lp_poser_rotation_delta_for(q, zero, q2);
        check("delta_for(Z90, zero quat) is Z90 (inverse is identity)",
              quat_near(q2, q, 1e-6f));
    }

    /* --- G. Target rotation: zero_base ? delta : delta * base. --- */
    {
        float z45[4], z90[4], ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        quat_z(0.78539816f, z45);
        quat_z(1.5707963f, z90);
        lp_poser_target_rotation(z45, ident, 0, q);
        check("target(Z45, identity) is Z45",
              quat_near(q, z45, 1e-6f));
        lp_poser_target_rotation(z45, z45, 0, q);
        check("target(Z45, Z45) is Z90 (delta * base)",
              quat_near(q, z90, 1e-6f));
        lp_poser_target_rotation(z45, z90, 1, q);
        check("target(Z45, Z90, zero_base) is Z45 (absolute)",
              quat_near(q, z45, 1e-6f));
    }

    /* --- H. Photo defaults: PhotoSettings.DEFAULT. --- */
    check("photo defaults returns LP_OK",
          lp_photo_tools_defaults(&settings) == LP_OK);
    check("photo defaults: all effects off",
          settings.dof_enabled == 0 && settings.flare_enabled == 0 &&
              settings.vignette_enabled == 0 &&
              settings.bw_enabled == 0 &&
              settings.motion_blur_enabled == 0);
    check("photo defaults: all fields unset",
          settings.has_focus_distance == 0 &&
              settings.has_coc_scale == 0 &&
              settings.has_max_aperture_diameter == 0 &&
              settings.has_ring_count == 0 &&
              settings.has_max_coc == 0 &&
              settings.has_starburst == 0 &&
              settings.has_ghost_count == 0 &&
              settings.has_ghost_spacing == 0 &&
              settings.has_halo_thickness == 0 &&
              settings.has_halo_radius == 0 &&
              settings.has_halo_threshold == 0 &&
              settings.has_chromatic_aberration == 0 &&
              settings.has_mid_point == 0 &&
              settings.has_roundness == 0 &&
              settings.has_feather == 0 &&
              settings.has_vignette_color == 0 &&
              settings.has_motion_blur_strength == 0 &&
              settings.has_shadow_far == 0 &&
              settings.has_cascade_splits == 0);
    check("photo defaults validate LP_OK",
          lp_photo_tools_validate(&settings) == LP_OK);

    /* --- I. Photo validation: the PhotoTools.kt init blocks. --- */
    check("validate NULL -> INVALID_ARGUMENT",
          lp_photo_tools_validate(nullptr) == LP_INVALID_ARGUMENT);
    lp_photo_tools_defaults(&settings);
    settings.has_focus_distance = 1;
    settings.focus_distance = -0.5f;
    check("focus_distance -0.5 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.focus_distance = 0.0f;
    check("focus_distance 0.0 valid (boundary)",
          lp_photo_tools_validate(&settings) == LP_OK);
    settings.has_focus_distance = 0;
    settings.has_coc_scale = 1;
    settings.coc_scale = -1.0f;
    check("coc_scale -1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_coc_scale = 0;
    settings.has_max_aperture_diameter = 1;
    settings.max_aperture_diameter = 0.0f;
    check("max_aperture_diameter 0 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_max_aperture_diameter = 0;
    settings.has_ring_count = 1;
    settings.ring_count = 0;
    check("ring_count 0 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_ring_count = 0;
    settings.has_max_coc = 1;
    settings.max_coc = -0.1f;
    check("max_coc -0.1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_max_coc = 0;
    settings.has_ghost_count = 1;
    settings.ghost_count = -1;
    check("ghost_count -1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_ghost_count = 0;
    settings.has_ghost_spacing = 1;
    settings.ghost_spacing = -1.0f;
    check("ghost_spacing -1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_ghost_spacing = 0;
    settings.has_halo_thickness = 1;
    settings.halo_thickness = -1.0f;
    check("halo_thickness -1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_halo_thickness = 0;
    settings.has_halo_radius = 1;
    settings.halo_radius = -1.0f;
    check("halo_radius -1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_halo_radius = 0;
    settings.has_halo_threshold = 1;
    settings.halo_threshold = 1.5f;
    check("halo_threshold 1.5 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.halo_threshold = 1.0f;
    check("halo_threshold 1.0 valid (boundary)",
          lp_photo_tools_validate(&settings) == LP_OK);
    settings.has_halo_threshold = 0;
    settings.has_chromatic_aberration = 1;
    settings.chromatic_aberration = -0.1f;
    check("chromatic_aberration -0.1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_chromatic_aberration = 0;
    settings.has_mid_point = 1;
    settings.mid_point = 1.5f;
    check("mid_point 1.5 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_mid_point = 0;
    settings.has_roundness = 1;
    settings.roundness = 1.5f;
    check("roundness 1.5 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.roundness = -1.0f;
    check("roundness -1.0 valid (boundary)",
          lp_photo_tools_validate(&settings) == LP_OK);
    settings.has_roundness = 0;
    settings.has_feather = 1;
    settings.feather = -0.1f;
    check("feather -0.1 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_feather = 0;
    settings.has_motion_blur_strength = 1;
    settings.motion_blur_strength = 1.5f;
    check("motion_blur strength 1.5 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.motion_blur_strength = 1.0f;
    check("motion_blur strength 1.0 valid (boundary)",
          lp_photo_tools_validate(&settings) == LP_OK);
    settings.has_motion_blur_strength = 0;
    settings.has_shadow_far = 1;
    settings.shadow_far = 0.0f;
    check("shadow_far 0 invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.has_shadow_far = 0;
    settings.has_cascade_splits = 1;
    settings.cascade_splits[0] = 0.1f;
    settings.cascade_splits[1] = 0.1f;
    settings.cascade_splits[2] = 0.3f;
    check("cascade splits not ascending invalid",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.cascade_splits[0] = 0.0f;
    settings.cascade_splits[1] = 0.5f;
    settings.cascade_splits[2] = 0.9f;
    check("cascade split 0.0 invalid (must be in (0, 1))",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.cascade_splits[0] = 0.1f;
    settings.cascade_splits[1] = 0.5f;
    settings.cascade_splits[2] = 1.0f;
    check("cascade split 1.0 invalid (must be in (0, 1))",
          lp_photo_tools_validate(&settings) == LP_INVALID_ARGUMENT);
    settings.cascade_splits[0] = 0.1f;
    settings.cascade_splits[1] = 0.5f;
    settings.cascade_splits[2] = 0.9f;
    check("cascade splits 0.1/0.5/0.9 valid",
          lp_photo_tools_validate(&settings) == LP_OK);
    /* Absent fields are never validated. */
    lp_photo_tools_defaults(&settings);
    settings.has_focus_distance = 0;
    settings.focus_distance = -5.0f;
    check("absent focus_distance -5 never validated",
          lp_photo_tools_validate(&settings) == LP_OK);

    /* --- J. The 26 counted session verbs fail honestly vs the
     * stub (LP_NOT_LINKED = 1); argument errors are
     * LP_INVALID_ARGUMENT = 2. No live leg is claimed. --- */
    {
        LpPoserBone bone = identity_bone();
        const char* self_uuid = "00000000-0000-0000-0000-000000000000";

        check("start_posing(NULL) -> NOT_LINKED",
              lp_poser_start_posing(nullptr) == LP_NOT_LINKED);
        check("start_posing(\"\") -> INVALID_ARGUMENT",
              lp_poser_start_posing("") == LP_INVALID_ARGUMENT);
        check("start_posing(uuid) -> NOT_LINKED",
              lp_poser_start_posing(self_uuid) == LP_NOT_LINKED);

        check("stop_posing(NULL) -> NOT_LINKED",
              lp_poser_stop_posing(nullptr) == LP_NOT_LINKED);
        check("stop_posing(\"\") -> INVALID_ARGUMENT",
              lp_poser_stop_posing("") == LP_INVALID_ARGUMENT);
        check("stop_posing(uuid) -> NOT_LINKED",
              lp_poser_stop_posing(self_uuid) == LP_NOT_LINKED);

        check("is_posing(NULL) -> -1 (unknown, no session)",
              lp_poser_is_posing(nullptr) == -1);
        check("is_posing(\"\") -> -1",
              lp_poser_is_posing("") == -1);
        check("is_posing(uuid) -> -1 (unknown, no session)",
              lp_poser_is_posing(self_uuid) == -1);

        check("set_bone_override(NULL bone) -> INVALID_ARGUMENT",
              lp_poser_set_bone_override(nullptr, nullptr) ==
                  LP_INVALID_ARGUMENT);
        bone.name[0] = '\0';
        check("set_bone_override(empty name) -> INVALID_ARGUMENT",
              lp_poser_set_bone_override(nullptr, &bone) ==
                  LP_INVALID_ARGUMENT);
        bone = identity_bone();
        check("set_bone_override(valid) -> NOT_LINKED",
              lp_poser_set_bone_override(nullptr, &bone) ==
                  LP_NOT_LINKED);

        check("clear_bone_override(NULL joint) -> INVALID_ARGUMENT",
              lp_poser_clear_bone_override(nullptr, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("clear_bone_override(\"\") -> INVALID_ARGUMENT",
              lp_poser_clear_bone_override(nullptr, "") ==
                  LP_INVALID_ARGUMENT);
        check("clear_bone_override(valid) -> NOT_LINKED",
              lp_poser_clear_bone_override(nullptr, "mChest") ==
                  LP_NOT_LINKED);

        check("clear_all(\"\") -> INVALID_ARGUMENT",
              lp_poser_clear_all_bone_overrides("") ==
                  LP_INVALID_ARGUMENT);
        check("clear_all(NULL) -> NOT_LINKED",
              lp_poser_clear_all_bone_overrides(nullptr) ==
                  LP_NOT_LINKED);

        check("mirror(NULL from) -> INVALID_ARGUMENT",
              lp_poser_mirror(nullptr, nullptr, "mShoulderLeft") ==
                  LP_INVALID_ARGUMENT);
        check("mirror(\"\") to -> INVALID_ARGUMENT",
              lp_poser_mirror(nullptr, "mShoulderRight", "") ==
                  LP_INVALID_ARGUMENT);
        check("mirror(valid) -> NOT_LINKED",
              lp_poser_mirror(nullptr, "mShoulderRight",
                              "mShoulderLeft") == LP_NOT_LINKED);

        check("clone(NULL from) -> INVALID_ARGUMENT",
              lp_poser_clone(nullptr, nullptr, "mShoulderLeft") ==
                  LP_INVALID_ARGUMENT);
        check("clone(valid) -> NOT_LINKED",
              lp_poser_clone(nullptr, "mShoulderRight",
                             "mShoulderLeft") == LP_NOT_LINKED);

        check("swap(\"\") a -> INVALID_ARGUMENT",
              lp_poser_swap(nullptr, "", "mShoulderLeft") ==
                  LP_INVALID_ARGUMENT);
        check("swap(valid) -> NOT_LINKED",
              lp_poser_swap(nullptr, "mShoulderRight",
                            "mShoulderLeft") == LP_NOT_LINKED);

        check("undo(\"\") -> INVALID_ARGUMENT",
              lp_poser_undo("") == LP_INVALID_ARGUMENT);
        check("undo(NULL) -> NOT_LINKED",
              lp_poser_undo(nullptr) == LP_NOT_LINKED);
        check("redo(\"\") -> INVALID_ARGUMENT",
              lp_poser_redo("") == LP_INVALID_ARGUMENT);
        check("redo(NULL) -> NOT_LINKED",
              lp_poser_redo(nullptr) == LP_NOT_LINKED);
        check("t_pose(\"\") -> INVALID_ARGUMENT",
              lp_poser_t_pose("") == LP_INVALID_ARGUMENT);
        check("t_pose(NULL) -> NOT_LINKED",
              lp_poser_t_pose(nullptr) == LP_NOT_LINKED);
        check("capture(\"\") -> INVALID_ARGUMENT",
              lp_poser_capture_motion_states("") ==
                  LP_INVALID_ARGUMENT);
        check("capture(NULL) -> NOT_LINKED",
              lp_poser_capture_motion_states(nullptr) ==
                  LP_NOT_LINKED);

        check("load_pose_text(NULL text) -> INVALID_ARGUMENT",
              lp_poser_load_pose_text(nullptr, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("load_pose_text(valid) -> NOT_LINKED",
              lp_poser_load_pose_text(nullptr, kEmptyPoseText) ==
                  LP_NOT_LINKED);

        check("start_pose_animations(\"\") -> INVALID_ARGUMENT",
              lp_poser_start_pose_animations("") ==
                  LP_INVALID_ARGUMENT);
        check("start_pose_animations(NULL) -> NOT_LINKED",
              lp_poser_start_pose_animations(nullptr) ==
                  LP_NOT_LINKED);

        check("set_legacy_animation(NULL) -> NOT_LINKED (clear)",
              lp_poser_set_legacy_animation(nullptr) ==
                  LP_NOT_LINKED);
        check("set_legacy_animation(uuid) -> NOT_LINKED",
              lp_poser_set_legacy_animation(self_uuid) ==
                  LP_NOT_LINKED);

        check("save_preset(NULL name) -> INVALID_ARGUMENT",
              lp_poser_save_preset(nullptr, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("save_preset(\"\") -> INVALID_ARGUMENT",
              lp_poser_save_preset("", nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("save_preset(valid) -> NOT_LINKED",
              lp_poser_save_preset("standing", nullptr) ==
                  LP_NOT_LINKED);
        check("load_preset(\"\") -> INVALID_ARGUMENT",
              lp_poser_load_preset("", nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("load_preset(valid) -> NOT_LINKED",
              lp_poser_load_preset("standing", nullptr) ==
                  LP_NOT_LINKED);
        check("delete_preset(NULL) -> INVALID_ARGUMENT",
              lp_poser_delete_preset(nullptr) == LP_INVALID_ARGUMENT);
        check("delete_preset(valid) -> NOT_LINKED",
              lp_poser_delete_preset("standing") == LP_NOT_LINKED);

        check("photo_tools_set(NULL) -> INVALID_ARGUMENT",
              lp_photo_tools_set(nullptr) == LP_INVALID_ARGUMENT);
        lp_photo_tools_defaults(&settings);
        settings.has_focus_distance = 1;
        settings.focus_distance = -1.0f;
        check("photo_tools_set(invalid) -> INVALID_ARGUMENT",
              lp_photo_tools_set(&settings) == LP_INVALID_ARGUMENT);
        lp_photo_tools_defaults(&settings);
        settings.dof_enabled = 1;
        settings.has_focus_distance = 1;
        settings.focus_distance = 3.5f; /* live leg A value */
        settings.has_shadow_far = 1;
        settings.shadow_far = 200.0f; /* live leg A value */
        check("photo_tools_set(valid) -> NOT_LINKED",
              lp_photo_tools_set(&settings) == LP_NOT_LINKED);

        check("photo_tools_get(NULL) -> INVALID_ARGUMENT",
              lp_photo_tools_get(nullptr) == LP_INVALID_ARGUMENT);
    }

    /* --- K. Text getters echo their defined empty forms. --- */
    out[0] = 'X';
    st = lp_poser_motion_states_json(nullptr, nullptr, sizeof(out));
    check("motion_states_json(NULL out) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_motion_states_json(nullptr, out, 0);
    check("motion_states_json(len 0) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_motion_states_json(nullptr, small, 1);
    check("motion_states_json(len 1) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_motion_states_json(nullptr, out, sizeof(out));
    check("motion_states_json echoes [] + NOT_LINKED",
          st == LP_NOT_LINKED && std::strcmp(out, "[]") == 0);

    st = lp_poser_save_pose_text(nullptr, nullptr, sizeof(out));
    check("save_pose_text(NULL out) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_save_pose_text(nullptr, out, 10);
    check("save_pose_text(len 10) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_save_pose_text(nullptr, out, sizeof(out));
    check("save_pose_text echoes the empty linkpoint-pose v1 "
          "record byte-for-byte + NOT_LINKED",
          st == LP_NOT_LINKED &&
              std::strcmp(out, kEmptyPoseText) == 0);

    st = lp_poser_legacy_animation(nullptr, sizeof(out));
    check("legacy_animation(NULL out) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_legacy_animation(out, sizeof(out));
    check("legacy_animation echoes \"\" + NOT_LINKED",
          st == LP_NOT_LINKED && out[0] == '\0');

    st = lp_poser_presets(nullptr, sizeof(out));
    check("presets(NULL out) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_presets(out, sizeof(out));
    check("presets echoes [] + NOT_LINKED",
          st == LP_NOT_LINKED && std::strcmp(out, "[]") == 0);

    st = lp_poser_pose(nullptr, 0.0, nullptr, sizeof(out));
    check("pose(NULL out) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_pose(nullptr, 0.0, small, 1);
    check("pose(len 1) -> INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_poser_pose(nullptr, 0.0, out, sizeof(out));
    check("pose echoes {} + NOT_LINKED",
          st == LP_NOT_LINKED && std::strcmp(out, "{}") == 0);

    st = lp_photo_tools_get(&settings);
    check("photo_tools_get returns NOT_LINKED",
          st == LP_NOT_LINKED);
    check("photo_tools_get echoes DEFAULT (all off / unset)",
          settings.dof_enabled == 0 && settings.flare_enabled == 0 &&
              settings.vignette_enabled == 0 &&
              settings.bw_enabled == 0 &&
              settings.motion_blur_enabled == 0 &&
              settings.has_focus_distance == 0 &&
              settings.has_shadow_far == 0);

    std::printf("photo_studio_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
