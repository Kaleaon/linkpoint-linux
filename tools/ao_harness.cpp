/*
 * ao_harness — non-Qt check of the linkpoint-base C ABI Animation
 * Override contract (U-52, mirror cycle 52; design §14, CORE
 * LANDED in linkpoint-base remote main 33a45459, verified present
 * on current remote base main f251ca87: scene/AnimationOverride.kt,
 * 66,013 bytes, blob d2fe9000).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Animation Override"
 * section): the 26-state AoSet model (steps + tracks + groups,
 * LLSD-XML serial form as opaque text), the AoEngine state
 * machine (enable/disable, signal diff, effective playlist,
 * tracks, Always reassert, cycle, sit cover-up + smart-sit
 * back-off, TYPE overlay, transient pass-through), the built-in
 * UUID table pinned from the official viewer llanimationstates.cpp
 * @ cf586871, and the ten counted session verbs (PROPOSED-ONLY
 * — the C-ABI claim freezes the count): lp_ao_enable,
 * lp_ao_disable, lp_ao_select_set, lp_ao_update_state,
 * lp_ao_cycle_next, lp_ao_cycle_previous, lp_ao_reassert_always,
 * lp_ao_effective_playlist, lp_ao_set_text, lp_ao_load_set_text
 * (+10 -> 244 standalone / 254 standing order).
 *
 * Pure helpers are computed for real by the stub (the 37-entry
 * UUID table, the remap/name lookups, the transient + cleanup
 * sets, the folder-name encodings); the ten session verbs fail
 * honestly (LP_NOT_LINKED; lp_ao_set_text echoes the defined
 * empty form, never a live value). No live leg is claimed — the
 * base has NO exported C ABI yet (no @CName exports, no `.so`),
 * there is no Qt 6 on this VM, and the header remains a
 * documented target contract the base-side export must satisfy.
 *
 * Engine vectors ported from the base AnimationOverrideTest
 * (44 tests) that need a LIVE engine — stated here as the
 * real-.so checks, NOT faked against the stub:
 *   V1 cycle off-by-one: a cycling track's first play is step 1,
 *      not step 0 (getAnimationsForState increments BEFORE
 *      returning); with cycle off the first play is step 0.
 *   V2 random uniform WITH repeats (Slipstream no-repeat NOT
 *      copied); a seeded run must show a repeat.
 *   V3 enable-only built-in stop: the overridden built-in is
 *      stopped on enable (enable():796) and NEVER on the normal
 *      override start path; the variants stop on enable too.
 *   V4 Always one step at a time: startAlways starts ONE step's
 *      animations plus each track's current animation; the step
 *      cycles via cycleAlwaysStep on its timer.
 *   V5 sit cover-up + smart sit: SIT start sends
 *      START(SIT_GENERIC) + the 0.1 s x 10 tick timer; foreign
 *      animations in that window stop the sit step + cover-up.
 *   V6 TYPE overlay: typing never stops the posture tracks and
 *      never becomes the set motion; on TYPE stop the previous
 *      state's timer is reset.
 *   V7 transient pass-through: LAND (and the other five
 *      transients) plays its replacements AND the built-in
 *      locally; on stop the replacements stop and the built-in
 *      passes through.
 *   V8 underwater mapping: HOVER -> FLOATING only when the swim
 *      state has steps, else the default state; no below-water
 *      signal yet, so the live leg needs a caller-set underWater.
 *   V9 cleanup laziness: CLEANUP_STATES built lazily (the
 *      echo-interleaved state-change test, leg A) — a state
 *      change must stop the old state's step.
 *   V10 enable with no motion / empty steps starts only Always;
 *      disable stops all and restores the built-in (unless a sit
 *      with foreign animations is playing).
 * The live legs (V1–V10 against the local OpenSim + a live
 * session, the set file round-trip in the real
 * ~/.config/linkpoint/ layout, the AO set picker) wait on the
 * `.so` link + a live session.
 *
 * Traps this harness pins (do not "fix" them): 26 states, NOT
 * 27; Always cycles ONE step at a time; the built-in stops ONLY
 * on enable; cycle's first play is step 1; random repeats are
 * allowed; SIT_GROUND normalises to SIT_GROUND_CONSTRAINED in
 * the remap lookup and a zero id never maps; the first state in
 * enum order wins a shared remap id (HOVER -> HOVERING, not
 * FLOATING); the ground-sit built-in is never stopped; TYPE
 * never becomes the set motion; a group step is a step whose
 * members play simultaneously; the set text is opaque to the
 * shell.
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles, and a live counter cannot drift from the checks
 * actually run.
 */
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

/* The empty-set LLSD-XML form (AoSet(name = "") via AoSetSerial.toXml
 * over Llsd.toXml) — must match the header KDoc and the stub echo
 * byte for byte. */
static const char* kEmptySetText =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?><llsd><map>"
    "<key>version</key><integer>1</integer>"
    "<key>name</key><string></string>"
    "<key>inventory_id</key>"
    "<uuid>00000000-0000-0000-0000-000000000000</uuid>"
    "<key>sit_override</key><boolean>0</boolean>"
    "<key>smart</key><boolean>0</boolean>"
    "<key>mouselook_stand_disable</key><boolean>0</boolean>"
    "<key>states</key><map></map></map></llsd>";

int main() {
    char out[512];
    char small[8];
    int32_t count = -1;
    LpStatus st = LP_OK;
    int rc = 0;

    /* --- A. The built-in UUID table: all 37 entries, pinned
     * against llanimationstates.cpp @ cf586871. --- */
    struct UuidCase { const char* name; const char* uuid; };
    static const UuidCase kUuids[] = {
        { "STAND", LP_AO_BUILTIN_STAND },
        { "STAND_1", LP_AO_BUILTIN_STAND_1 },
        { "STAND_2", LP_AO_BUILTIN_STAND_2 },
        { "STAND_3", LP_AO_BUILTIN_STAND_3 },
        { "STAND_4", LP_AO_BUILTIN_STAND_4 },
        { "WALK", LP_AO_BUILTIN_WALK },
        { "WALK_NEW", LP_AO_BUILTIN_WALK_NEW },
        { "FEMALE_WALK", LP_AO_BUILTIN_FEMALE_WALK },
        { "FEMALE_WALK_NEW", LP_AO_BUILTIN_FEMALE_WALK_NEW },
        { "RUN", LP_AO_BUILTIN_RUN },
        { "RUN_NEW", LP_AO_BUILTIN_RUN_NEW },
        { "FEMALE_RUN_NEW", LP_AO_BUILTIN_FEMALE_RUN_NEW },
        { "SIT", LP_AO_BUILTIN_SIT },
        { "SIT_FEMALE", LP_AO_BUILTIN_SIT_FEMALE },
        { "SIT_GENERIC", LP_AO_BUILTIN_SIT_GENERIC },
        { "SIT_GROUND", LP_AO_BUILTIN_SIT_GROUND },
        { "SIT_GROUND_CONSTRAINED", LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED },
        { "SIT_TO_STAND", LP_AO_BUILTIN_SIT_TO_STAND },
        { "CROUCH", LP_AO_BUILTIN_CROUCH },
        { "CROUCHWALK", LP_AO_BUILTIN_CROUCHWALK },
        { "LAND", LP_AO_BUILTIN_LAND },
        { "MEDIUM_LAND", LP_AO_BUILTIN_MEDIUM_LAND },
        { "STANDUP", LP_AO_BUILTIN_STANDUP },
        { "FALLDOWN", LP_AO_BUILTIN_FALLDOWN },
        { "FLY", LP_AO_BUILTIN_FLY },
        { "FLYSLOW", LP_AO_BUILTIN_FLYSLOW },
        { "HOVER", LP_AO_BUILTIN_HOVER },
        { "HOVER_DOWN", LP_AO_BUILTIN_HOVER_DOWN },
        { "HOVER_UP", LP_AO_BUILTIN_HOVER_UP },
        { "JUMP", LP_AO_BUILTIN_JUMP },
        { "PRE_JUMP", LP_AO_BUILTIN_PRE_JUMP },
        { "TURNLEFT", LP_AO_BUILTIN_TURNLEFT },
        { "TURNRIGHT", LP_AO_BUILTIN_TURNRIGHT },
        { "TYPE", LP_AO_BUILTIN_TYPE },
        { "AWAY", LP_AO_BUILTIN_AWAY },
        { "DO_NOT_DISTURB", LP_AO_BUILTIN_DO_NOT_DISTURB },
        { "SNAPSHOT", LP_AO_BUILTIN_SNAPSHOT },
    };
    for (size_t i = 0; i < sizeof(kUuids) / sizeof(kUuids[0]); i++) {
        char name_buf[96];
        std::snprintf(name_buf, sizeof(name_buf), "uuid %s",
                      kUuids[i].name);
        out[0] = '\0';
        rc = lp_ao_builtin_uuid(kUuids[i].name, out, sizeof(out));
        check(name_buf, rc == 0 && std::strcmp(out, kUuids[i].uuid) == 0);
    }
    /* Lookup errors + case-insensitivity. */
    out[0] = 'X';
    rc = lp_ao_builtin_uuid("DANCING", out, sizeof(out));
    check("uuid unknown name -> -1, nothing written",
          rc == -1 && out[0] == 'X');
    rc = lp_ao_builtin_uuid(nullptr, out, sizeof(out));
    check("uuid NULL name -> -1", rc == -1);
    rc = lp_ao_builtin_uuid("", out, sizeof(out));
    check("uuid empty name -> -1", rc == -1);
    rc = lp_ao_builtin_uuid("STAND", nullptr, sizeof(out));
    check("uuid NULL out -> -1", rc == -1);
    out[0] = 'X';
    rc = lp_ao_builtin_uuid("STAND", out, 10);
    check("uuid out_len too small -> -1, nothing written",
          rc == -1 && out[0] == 'X');
    rc = lp_ao_builtin_uuid("stand", out, sizeof(out));
    check("uuid lowercase name resolves (case-insensitive)",
          rc == 0 && std::strcmp(out, LP_AO_BUILTIN_STAND) == 0);
    rc = lp_ao_builtin_uuid("sit_generic", out, sizeof(out));
    check("uuid lowercase sit_generic resolves",
          rc == 0 && std::strcmp(out, LP_AO_BUILTIN_SIT_GENERIC) == 0);

    /* --- B. State by remap id (first match wins; SIT_GROUND
     * normalises; zero never maps). --- */
    check("remap STAND -> STANDING (0)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_STAND) ==
              LP_AO_STATE_STANDING);
    check("remap WALK -> WALKING (1)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_WALK) ==
              LP_AO_STATE_WALKING);
    check("remap SIT_GROUND -> SITTING_ON_GROUND (4)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_SIT_GROUND) ==
              LP_AO_STATE_SITTING_ON_GROUND);
    check("remap SIT_GROUND_CONSTRAINED -> SITTING_ON_GROUND (4)",
          lp_ao_state_by_remap_id(
              LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED) ==
              LP_AO_STATE_SITTING_ON_GROUND);
    check("remap HOVER -> HOVERING (15), not FLOATING (21)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_HOVER) ==
              LP_AO_STATE_HOVERING);
    check("remap FLY -> FLYING (13), not SWIMMING_FORWARD (22)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_FLY) ==
              LP_AO_STATE_FLYING);
    check("remap HOVER_UP -> FLYING_UP (12), not SWIMMING_UP (23)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_HOVER_UP) ==
              LP_AO_STATE_FLYING_UP);
    check("remap HOVER_DOWN -> FLYING_DOWN (11), not SWIMMING_DOWN (24)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_HOVER_DOWN) ==
              LP_AO_STATE_FLYING_DOWN);
    check("remap TYPE -> TYPING (20)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_TYPE) ==
              LP_AO_STATE_TYPING);
    check("remap AWAY -> -1 (no state overrides AWAY)",
          lp_ao_state_by_remap_id(LP_AO_BUILTIN_AWAY) == -1);
    check("remap zero id -> -1 (a null id never maps)",
          lp_ao_state_by_remap_id(
              "00000000-0000-0000-0000-000000000000") == -1);
    check("remap unknown id -> -1",
          lp_ao_state_by_remap_id(
              "00000000-0000-0000-0000-000000000001") == -1);
    check("remap NULL -> -1", lp_ao_state_by_remap_id(nullptr) == -1);
    check("remap empty -> -1", lp_ao_state_by_remap_id("") == -1);

    /* --- C. State by name (display + ZHAO-II alternates,
     * case-insensitive). --- */
    check("name Standing -> STANDING (0)",
          lp_ao_state_by_name("Standing") == LP_AO_STATE_STANDING);
    check("name Stand.2 -> STANDING (0)",
          lp_ao_state_by_name("Stand.2") == LP_AO_STATE_STANDING);
    check("name stand.3 lowercase -> STANDING (0)",
          lp_ao_state_by_name("stand.3") == LP_AO_STATE_STANDING);
    check("name Walk.N -> WALKING (1)",
          lp_ao_state_by_name("Walk.N") == LP_AO_STATE_WALKING);
    check("name Sit.G -> SITTING_ON_GROUND (4)",
          lp_ao_state_by_name("Sit.G") ==
              LP_AO_STATE_SITTING_ON_GROUND);
    check("name Hover.D -> FLYING_DOWN (11)",
          lp_ao_state_by_name("Hover.D") == LP_AO_STATE_FLYING_DOWN);
    check("name Hover.U -> FLYING_UP (12)",
          lp_ao_state_by_name("Hover.U") == LP_AO_STATE_FLYING_UP);
    check("name Swim.H -> FLOATING (21)",
          lp_ao_state_by_name("Swim.H") == LP_AO_STATE_FLOATING);
    check("name Swim.N -> SWIMMING_FORWARD (22)",
          lp_ao_state_by_name("Swim.N") ==
              LP_AO_STATE_SWIMMING_FORWARD);
    check("name Always -> ALWAYS (25)",
          lp_ao_state_by_name("Always") == LP_AO_STATE_ALWAYS);
    check("name Typing -> TYPING (20)",
          lp_ao_state_by_name("Typing") == LP_AO_STATE_TYPING);
    check("name Crouch -> CROUCHING (5)",
          lp_ao_state_by_name("Crouch") == LP_AO_STATE_CROUCHING);
    check("name unknown Dancing -> -1",
          lp_ao_state_by_name("Dancing") == -1);
    check("name NULL -> -1", lp_ao_state_by_name(nullptr) == -1);

    /* --- D. Transient motions (6 of them). --- */
    check("transient SIT_GROUND -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_SIT_GROUND) == 1);
    check("transient SIT_GROUND_CONSTRAINED -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED) == 1);
    check("transient PRE_JUMP -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_PRE_JUMP) == 1);
    check("transient STANDUP -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_STANDUP) == 1);
    check("transient LAND -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_LAND) == 1);
    check("transient MEDIUM_LAND -> 1",
          lp_ao_is_transient(LP_AO_BUILTIN_MEDIUM_LAND) == 1);
    check("transient STAND -> 0 (not transient)",
          lp_ao_is_transient(LP_AO_BUILTIN_STAND) == 0);
    check("transient TYPE -> 0 (not transient)",
          lp_ao_is_transient(LP_AO_BUILTIN_TYPE) == 0);
    check("transient unknown id -> -1",
          lp_ao_is_transient("00000000-0000-0000-0000-000000000001") == -1);

    /* --- E. Cleanup states (20 in the set; transient / TYPE /
     * Always out). --- */
    check("cleanup STANDING -> 1",
          lp_ao_is_cleanup_state(LP_AO_STATE_STANDING) == 1);
    check("cleanup WALKING -> 1",
          lp_ao_is_cleanup_state(LP_AO_STATE_WALKING) == 1);
    check("cleanup FLOATING -> 1",
          lp_ao_is_cleanup_state(LP_AO_STATE_FLOATING) == 1);
    check("cleanup SWIMMING_DOWN -> 1",
          lp_ao_is_cleanup_state(LP_AO_STATE_SWIMMING_DOWN) == 1);
    check("cleanup TURNING_LEFT -> 1",
          lp_ao_is_cleanup_state(LP_AO_STATE_TURNING_LEFT) == 1);
    check("cleanup LANDING -> 0 (transient)",
          lp_ao_is_cleanup_state(LP_AO_STATE_LANDING) == 0);
    check("cleanup SOFT_LANDING -> 0 (transient)",
          lp_ao_is_cleanup_state(LP_AO_STATE_SOFT_LANDING) == 0);
    check("cleanup STANDING_UP -> 0 (transient)",
          lp_ao_is_cleanup_state(LP_AO_STATE_STANDING_UP) == 0);
    check("cleanup PRE_JUMPING -> 0 (transient)",
          lp_ao_is_cleanup_state(LP_AO_STATE_PRE_JUMPING) == 0);
    check("cleanup TYPING -> 0 (overlay)",
          lp_ao_is_cleanup_state(LP_AO_STATE_TYPING) == 0);
    check("cleanup ALWAYS -> 0 (not a posture state)",
          lp_ao_is_cleanup_state(LP_AO_STATE_ALWAYS) == 0);
    check("cleanup out-of-range 26 -> -1",
          lp_ao_is_cleanup_state(26) == -1);
    check("cleanup out-of-range -1 -> -1",
          lp_ao_is_cleanup_state(-1) == -1);

    /* --- F. Folder-name encodings (AoInventoryLayout). --- */
    {
        LpAoSet set{};
        LpAoStateConfig cfg{};
        LpAoTrack track{};
        LpAoGroup group{};

        std::strcpy(set.name, "MySet");
        rc = lp_ao_set_folder_name(&set, out, sizeof(out));
        check("set folder plain -> MySet",
              rc == 0 && std::strcmp(out, "MySet") == 0);
        set.sit_override = 1;
        set.smart = 1;
        set.mouselook_stand_disable = 1;
        rc = lp_ao_set_folder_name(&set, out, sizeof(out));
        check("set folder options -> MySet:SO:SM:DM",
              rc == 0 && std::strcmp(out, "MySet:SO:SM:DM") == 0);
        set.smart = 0;
        set.mouselook_stand_disable = 0;
        rc = lp_ao_set_folder_name(&set, out, sizeof(out));
        check("set folder :SO only -> MySet:SO",
              rc == 0 && std::strcmp(out, "MySet:SO") == 0);
        rc = lp_ao_set_folder_name(nullptr, out, sizeof(out));
        check("set folder NULL set -> -1", rc == -1);
        small[0] = 'X';
        rc = lp_ao_set_folder_name(&set, small, sizeof(small));
        check("set folder small buffer -> -1, nothing written",
              rc == -1 && small[0] == 'X');

        cfg.state = LP_AO_STATE_STANDING;
        cfg.cycle = 1;
        cfg.cycle_time = 2.5f;
        rc = lp_ao_state_folder_name(&cfg, out, sizeof(out));
        check("state folder cycle+time -> Standing:CT2.50:CY",
              rc == 0 && std::strcmp(out, "Standing:CT2.50:CY") == 0);
        cfg.cycle = 0;
        cfg.random = 1;
        cfg.cycle_time = 0.0f;
        cfg.state = LP_AO_STATE_WALKING;
        rc = lp_ao_state_folder_name(&cfg, out, sizeof(out));
        check("state folder random only -> Walking:RN",
              rc == 0 && std::strcmp(out, "Walking:RN") == 0);
        cfg.random = 0;
        cfg.state = LP_AO_STATE_SITTING;
        rc = lp_ao_state_folder_name(&cfg, out, sizeof(out));
        check("state folder plain -> Sitting",
              rc == 0 && std::strcmp(out, "Sitting") == 0);
        cfg.state = 26;
        rc = lp_ao_state_folder_name(&cfg, out, sizeof(out));
        check("state folder out-of-range state -> -1", rc == -1);
        rc = lp_ao_state_folder_name(nullptr, out, sizeof(out));
        check("state folder NULL config -> -1", rc == -1);

        std::strcpy(track.name, "Breathe");
        rc = lp_ao_track_folder_name(&track, out, sizeof(out));
        check("track folder plain -> Breathe:TR",
              rc == 0 && std::strcmp(out, "Breathe:TR") == 0);
        track.cycle = 1;
        track.random = 1;
        track.cycle_time = 1.5f;
        rc = lp_ao_track_folder_name(&track, out, sizeof(out));
        check("track folder full -> Breathe:TR:CT1.50:CY:RN",
              rc == 0 &&
                  std::strcmp(out, "Breathe:TR:CT1.50:CY:RN") == 0);
        rc = lp_ao_track_folder_name(nullptr, out, sizeof(out));
        check("track folder NULL track -> -1", rc == -1);

        std::strcpy(group.name, "Wave");
        group.sort_order = 3;
        rc = lp_ao_group_folder_name(&group, out, sizeof(out));
        check("group folder -> Wave:OR3",
              rc == 0 && std::strcmp(out, "Wave:OR3") == 0);
        group.sort_order = -1;
        rc = lp_ao_group_folder_name(&group, out, sizeof(out));
        check("group folder sort -1 -> Wave:OR-1",
              rc == 0 && std::strcmp(out, "Wave:OR-1") == 0);
        rc = lp_ao_group_folder_name(nullptr, out, sizeof(out));
        check("group folder NULL group -> -1", rc == -1);

        rc = lp_ao_format_two_decimals(2.5f, out, sizeof(out));
        check("two decimals 2.5 -> 2.50",
              rc == 0 && std::strcmp(out, "2.50") == 0);
        rc = lp_ao_format_two_decimals(0.1f, out, sizeof(out));
        check("two decimals 0.1 -> 0.10",
              rc == 0 && std::strcmp(out, "0.10") == 0);
        rc = lp_ao_format_two_decimals(10.0f, out, sizeof(out));
        check("two decimals 10 -> 10.00",
              rc == 0 && std::strcmp(out, "10.00") == 0);
        rc = lp_ao_format_two_decimals(0.0f, out, sizeof(out));
        check("two decimals 0 -> 0.00",
              rc == 0 && std::strcmp(out, "0.00") == 0);
        rc = lp_ao_format_two_decimals(2.5f, nullptr, sizeof(out));
        check("two decimals NULL out -> -1", rc == -1);
    }

    /* --- G. Session verbs fail honestly vs the stub (no .so). --- */
    st = lp_ao_enable();
    check("enable -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_ao_disable();
    check("disable -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_ao_select_set(nullptr);
    check("select_set NULL (deselect) -> LP_NOT_LINKED",
          st == LP_NOT_LINKED);
    {
        LpAoSet set{};
        std::strcpy(set.name, "Test");
        st = lp_ao_select_set(&set);
        check("select_set -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    }
    {
        LpAoStateConfig cfg{};
        cfg.state = LP_AO_STATE_STANDING;
        st = lp_ao_update_state(LP_AO_STATE_STANDING, &cfg);
        check("update_state valid -> LP_NOT_LINKED",
              st == LP_NOT_LINKED);
        st = lp_ao_update_state(26, &cfg);
        check("update_state out-of-range -> LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_ao_update_state(LP_AO_STATE_STANDING, nullptr);
        check("update_state NULL config -> LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
    }
    st = lp_ao_cycle_next();
    check("cycle_next -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_ao_cycle_previous();
    check("cycle_previous -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_ao_reassert_always();
    check("reassert_always -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    {
        LpAoPlaylistEntry playlist[4]{};
        LpAoSignaled signaled[2]{};
        std::strcpy(signaled[0].animation_id, LP_AO_BUILTIN_STAND);
        signaled[0].sequence_id = 1;
        count = -1;
        st = lp_ao_effective_playlist(signaled, 1, playlist, 4, &count);
        check("effective_playlist -> LP_NOT_LINKED, 0 written",
              st == LP_NOT_LINKED && count == 0);
        st = lp_ao_effective_playlist(nullptr, 1, playlist, 4, &count);
        check("effective_playlist NULL signaled, count 1 -> "
              "LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_ao_effective_playlist(signaled, 1, nullptr, 4, &count);
        check("effective_playlist NULL out -> LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
        st = lp_ao_effective_playlist(signaled, -1, playlist, 4, &count);
        check("effective_playlist negative count -> "
              "LP_INVALID_ARGUMENT",
              st == LP_INVALID_ARGUMENT);
    }
    out[0] = '\0';
    st = lp_ao_set_text(out, sizeof(out));
    check("set_text echoes the exact empty form + LP_NOT_LINKED",
          st == LP_NOT_LINKED && std::strcmp(out, kEmptySetText) == 0);
    st = lp_ao_set_text(nullptr, sizeof(out));
    check("set_text NULL out -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    small[0] = 'X';
    st = lp_ao_set_text(small, sizeof(small));
    check("set_text small buffer -> LP_INVALID_ARGUMENT, nothing "
          "written",
          st == LP_INVALID_ARGUMENT && small[0] == 'X');
    st = lp_ao_load_set_text(kEmptySetText);
    check("load_set_text -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_ao_load_set_text(nullptr);
    check("load_set_text NULL -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);

    std::printf("ao_harness: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
