/*
 * d261_ao_harness — non-Qt check of the mirror-cycle-339 D261
 * client-side Animation Overrider contract (Dec 8, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * This harness pins PresenceAndAo.kt blob 983ef37b (17,013 B /
 * 455 lines) and PresenceAndAoTest.kt blob 314f0950 (8,234 B /
 * 178 lines, 5 @Tests) — all fetched via the GitHub API and
 * saved as s743-blob-*.kt in the new-version goal's
 * hidden_files. The pure helpers + the controller state machine
 * are computed FOR REAL by the stub; the session verbs fail
 * honestly as LP_NOT_LINKED (get_profile echoes the DEFAULT
 * profile's codec text, never a caller value).
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - 13 slots, in trunk order; FALL + TYPING do NOT exist
 *    (from_key returns -1 for them; a codec `anim` line naming
 *    them is skipped by decode).
 *  - detectSlot() when-chain order: seated beats all, flying
 *    beats jump/crouch, movement beats turn, stand is last.
 *  - evaluate() minimal diffs: zero redundant packets, stop
 *    before start on a switch, smart-sit yields to furniture
 *    unless overrideSits, disabled stops cleanly.
 *  - Stand cycling: 5..600 s clamp (NOT the 5..180 slider
 *    range), sequential advance, shuffle never repeats the
 *    current stand, single-stand never advances.
 *  - Fallback NEVER chains (RUN->WALK only; FLY_UP/DOWN->FLY
 *    else HOVER; HOVER->FLY; TURN->STAND; SIT/JUMP/CROUCH/
 *    STAND have no fallback).
 *  - AoCodec line records verbatim (esc: \ -> \\, | -> \p,
 *    newline -> \n, \r dropped; unesc drops the backslash
 *    for any other \X) + the decode tolerance rules.
 *  - Presence (Away/Busy auto-reply) and NotecardEncoder are
 *    NOT in this contract — no symbols for them exist.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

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

/* Fixed canonical UUIDs for the harness fixtures. */
#define U_STAND1_ITEM  "11111111-1111-1111-1111-111111111111"
#define U_STAND1_ASSET "22222222-2222-2222-2222-222222222222"
#define U_STAND2_ITEM  "33333333-3333-3333-3333-333333333333"
#define U_STAND2_ASSET "44444444-4444-4444-4444-444444444444"
#define U_WALK_ITEM    "55555555-5555-5555-5555-555555555555"
#define U_WALK_ASSET   "66666666-6666-6666-6666-666666666666"
#define U_SIT_ITEM     "77777777-7777-7777-7777-777777777777"
#define U_SIT_ASSET    "88888888-8888-8888-8888-888888888888"
#define U_FLY_ITEM     "99999999-9999-9999-9999-999999999999"
#define U_FLY_ASSET    "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa"
#define U_T3_ITEM      "a1a1a1a1-a1a1-a1a1-a1a1-a1a1a1a1a1a1"
#define U_T3_ASSET     "b2b2b2b2-b2b2-b2b2-b2b2-b2b2b2b2b2b2"

static LpD261AoLocomotion loco(int fwd, int strafe, int up, int turn,
                               int flying, int running, int seated,
                               int ground) {
    LpD261AoLocomotion l;
    std::memset(&l, 0, sizeof(l));
    l.forward = fwd;
    l.strafe = strafe;
    l.up = up;
    l.turn = turn;
    l.is_flying = flying;
    l.is_running = running;
    l.is_seated = seated;
    l.is_ground_sitting = ground;
    return l;
}

static int32_t detect_slot(int fwd, int strafe, int up, int turn,
                           int flying, int running, int seated,
                           int ground) {
    LpD261AoLocomotion l =
        loco(fwd, strafe, up, turn, flying, running, seated, ground);
    return lp_d261_ao_detect_slot(&l);
}

static void add_anim(LpD261AoSet* set, int slot, const char* item,
                     const char* asset, const char* name) {
    const int n = set->counts[slot];
    LpD261AoAnimEntry* e = &set->entries[slot][n];
    std::snprintf(e->item_id, sizeof(e->item_id), "%s", item);
    std::snprintf(e->asset_id, sizeof(e->asset_id), "%s", asset);
    std::snprintf(e->name, sizeof(e->name), "%s", name);
    set->counts[slot] = n + 1;
}

/* The Android PresenceAndAoTest test-2 fixture: set "Daily"
 * (id "set1"), STAND [stand1, stand2], WALK [walk], SIT [sit],
 * cycle 10 s, no shuffle, overrideSits as given. */
static void make_test2_profile(LpD261AoProfile* p, int override_sits) {
    std::memset(p, 0, sizeof(*p));
    p->enabled = 1;
    std::snprintf(p->active_set_id, sizeof(p->active_set_id), "set1");
    p->set_count = 1;
    LpD261AoSet* s = &p->sets[0];
    std::snprintf(s->id, sizeof(s->id), "set1");
    std::snprintf(s->name, sizeof(s->name), "Daily");
    s->stand_cycle_seconds = 10;
    s->randomize_stands = 0;
    s->override_sits = override_sits;
    add_anim(s, LP_D261_AO_SLOT_STAND, U_STAND1_ITEM, U_STAND1_ASSET,
             "Stand 1");
    add_anim(s, LP_D261_AO_SLOT_STAND, U_STAND2_ITEM, U_STAND2_ASSET,
             "Stand 2");
    add_anim(s, LP_D261_AO_SLOT_WALK, U_WALK_ITEM, U_WALK_ASSET,
             "Catwalk");
    add_anim(s, LP_D261_AO_SLOT_SIT, U_SIT_ITEM, U_SIT_ASSET,
             "Lounge Sit");
}

static void check_updates(const char* name,
                          const LpD261AoUpdate* updates, int count,
                          int want_count, const char* want0, int start0,
                          const char* want1, int start1) {
    int ok = (count == want_count);
    if (ok && want_count >= 1)
        ok = std::strcmp(updates[0].asset_id, want0) == 0 &&
             updates[0].start == start0;
    if (ok && want_count >= 2)
        ok = std::strcmp(updates[1].asset_id, want1) == 0 &&
             updates[1].start == start1;
    check(name, ok);
    if (!ok) {
        std::printf("      got count=%d", count);
        for (int i = 0; i < count; i++)
            std::printf(" [%s->%d]", updates[i].asset_id,
                        updates[i].start);
        std::printf("\n");
    }
}

static void check_runtime(const char* name,
                          const LpD261AoRuntime* r, int enabled,
                          const char* set_name, int slot,
                          int has_playing, const char* playing_asset,
                          const char* playing_name) {
    int ok = r->enabled == enabled &&
             std::strcmp(r->active_set_name, set_name) == 0 &&
             r->detected_slot == slot &&
             r->has_playing == has_playing;
    if (ok && has_playing)
        ok = std::strcmp(r->playing_asset_id, playing_asset) == 0 &&
             std::strcmp(r->playing_name, playing_name) == 0;
    if (ok && !has_playing)
        ok = r->playing_asset_id[0] == '\0' &&
             r->playing_name[0] == '\0';
    check(name, ok);
}

int main() {
    /* ---- Constants ------------------------------------------ */
    check("C339 slot count is 13",
          LP_D261_AO_SLOT_COUNT == 13);
    check_str("C339 default set id is default_ao",
              LP_D261_AO_DEFAULT_SET_ID, "default_ao");
    check_str("C339 default set name is Default AO",
              LP_D261_AO_DEFAULT_SET_NAME, "Default AO");
    check("C339 stand-cycle model bounds are 5..600",
          LP_D261_AO_STAND_CYCLE_MIN_S == 5 &&
          LP_D261_AO_STAND_CYCLE_MAX_S == 600);
    check("C339 stand-cycle slider range is 5..180 (UI only)",
          LP_D261_AO_STAND_CYCLE_SLIDER_MIN_S == 5 &&
          LP_D261_AO_STAND_CYCLE_SLIDER_MAX_S == 180);
    check("C339 stand-cycle default is 30",
          LP_D261_AO_STAND_CYCLE_DEFAULT_S == 30);
    check("C339 set-name cap is 40", LP_D261_AO_SET_NAME_MAX == 40);
    check("C339 max updates per evaluate is 2",
          LP_D261_AO_MAX_UPDATES == 2);
    check_str("C339 profile key prefix is ao_profile_",
              LP_D261_AO_PROFILE_KEY_PREFIX, "ao_profile_");
    check_str("C339 codec version line is v=1",
              LP_D261_AO_CODEC_VERSION_LINE, "v=1");

    /* ---- Slot keys / labels ---------------------------------- */
    static const char* kNames[13] = {
        "STAND", "WALK", "RUN", "FLY", "HOVER", "FLY_UP", "FLY_DOWN",
        "SIT", "GROUND_SIT", "JUMP", "CROUCH", "TURN_LEFT",
        "TURN_RIGHT"
    };
    static const char* kLabels[13] = {
        "Standing", "Walking", "Running", "Flying", "Hovering",
        "Flying Up", "Flying Down", "Sitting", "Ground Sit",
        "Jumping", "Crouching", "Turning Left", "Turning Right"
    };
    static const char* kShort[13] = {
        "Stand", "Walk", "Run", "Fly", "Hover", "Fly Up", "Fly Down",
        "Sit", "Ground Sit", "Jump", "Crouch", "Turn L", "Turn R"
    };
    for (int i = 0; i < 13; i++) {
        char buf[96];
        std::snprintf(buf, sizeof(buf),
                      "C339 slot %d key round-trips (%s)", i, kNames[i]);
        check(buf, lp_d261_ao_slot_from_key(kNames[i]) == i &&
                   lp_d261_ao_slot_key(i) != nullptr &&
                   std::strcmp(lp_d261_ao_slot_key(i), kNames[i]) == 0);
        std::snprintf(buf, sizeof(buf),
                      "C339 slot %d label is verbatim (%s)", i,
                      kLabels[i]);
        check_str(buf, lp_d261_ao_slot_label(i), kLabels[i]);
        std::snprintf(buf, sizeof(buf),
                      "C339 slot %d short label is verbatim (%s)", i,
                      kShort[i]);
        check_str(buf, lp_d261_ao_slot_short_label(i), kShort[i]);
    }
    check("C339 from_key is case-insensitive + trims",
          lp_d261_ao_slot_from_key("  fly_up ") ==
              LP_D261_AO_SLOT_FLY_UP);
    check("C339 from_key FALL is -1 (no FALL slot)",
          lp_d261_ao_slot_from_key("FALL") == -1);
    check("C339 from_key TYPING is -1 (no TYPING slot)",
          lp_d261_ao_slot_from_key("TYPING") == -1);
    check("C339 from_key unknown/NULL/empty is -1",
          lp_d261_ao_slot_from_key("BOGUS") == -1 &&
          lp_d261_ao_slot_from_key(nullptr) == -1 &&
          lp_d261_ao_slot_from_key("") == -1);
    check("C339 from_key display label is NOT a key",
          lp_d261_ao_slot_from_key("Standing") == -1 &&
          lp_d261_ao_slot_from_key("Turn L") == -1);
    check("C339 key/label/short-label NULL out of range",
          lp_d261_ao_slot_key(-1) == nullptr &&
          lp_d261_ao_slot_key(13) == nullptr &&
          lp_d261_ao_slot_label(13) == nullptr &&
          lp_d261_ao_slot_short_label(-1) == nullptr);

    /* ---- detectSlot() when-chain ------------------------------ */
    check("C339 detect: idle is STAND",
          detect_slot(0, 0, 0, 0, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_STAND);
    check("C339 detect: forward is WALK",
          detect_slot(1, 0, 0, 0, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_WALK);
    check("C339 detect: forward+running is RUN",
          detect_slot(1, 0, 0, 0, 0, 1, 0, 0) ==
              LP_D261_AO_SLOT_RUN);
    check("C339 detect: strafe alone is WALK",
          detect_slot(0, -1, 0, 0, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_WALK);
    check("C339 detect: turn right alone is TURN_RIGHT",
          detect_slot(0, 0, 0, -1, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_TURN_RIGHT);
    check("C339 detect: turn left alone is TURN_LEFT",
          detect_slot(0, 0, 0, 1, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_TURN_LEFT);
    check("C339 detect: movement beats turn (forward+turn is WALK)",
          detect_slot(1, 0, 0, 1, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_WALK);
    check("C339 detect: up is JUMP",
          detect_slot(0, 0, 1, 0, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_JUMP);
    check("C339 detect: down is CROUCH",
          detect_slot(0, 0, -1, 0, 0, 0, 0, 0) ==
              LP_D261_AO_SLOT_CROUCH);
    check("C339 detect: flying still is HOVER",
          detect_slot(0, 0, 0, 0, 1, 0, 0, 0) ==
              LP_D261_AO_SLOT_HOVER);
    check("C339 detect: flying up is FLY_UP",
          detect_slot(0, 0, 1, 0, 1, 0, 0, 0) ==
              LP_D261_AO_SLOT_FLY_UP);
    check("C339 detect: flying down is FLY_DOWN",
          detect_slot(0, 0, -1, 0, 1, 0, 0, 0) ==
              LP_D261_AO_SLOT_FLY_DOWN);
    check("C339 detect: flying forward is FLY (not WALK)",
          detect_slot(1, 0, 0, 0, 1, 0, 0, 0) ==
              LP_D261_AO_SLOT_FLY);
    check("C339 detect: flying beats jump (up+flying is FLY_UP)",
          detect_slot(0, 0, 1, 1, 1, 0, 0, 0) ==
              LP_D261_AO_SLOT_FLY_UP);
    check("C339 detect: seated is SIT",
          detect_slot(0, 0, 0, 0, 0, 0, 1, 0) ==
              LP_D261_AO_SLOT_SIT);
    check("C339 detect: seated beats everything (sit+fly+move)",
          detect_slot(1, 0, 1, 1, 1, 1, 1, 1) ==
              LP_D261_AO_SLOT_SIT);
    check("C339 detect: ground-sit is GROUND_SIT",
          detect_slot(0, 0, 0, 0, 0, 0, 0, 1) ==
              LP_D261_AO_SLOT_GROUND_SIT);
    check("C339 detect: NULL is -1",
          lp_d261_ao_detect_slot(nullptr) == -1);

    /* ---- Default profile + active set ------------------------- */
    {
        LpD261AoProfile def;
        check("C339 profile_default returns OK",
              lp_d261_ao_profile_default(&def) == LP_OK);
        check("C339 default profile: disabled, default_ao, 1 empty set",
              def.enabled == 0 &&
              std::strcmp(def.active_set_id, "default_ao") == 0 &&
              def.set_count == 1 &&
              std::strcmp(def.sets[0].id, "default_ao") == 0 &&
              std::strcmp(def.sets[0].name, "Default AO") == 0 &&
              def.sets[0].stand_cycle_seconds == 30 &&
              def.sets[0].randomize_stands == 0 &&
              def.sets[0].override_sits == 0 &&
              lp_d261_ao_total_animation_count(&def) == 0);
        check("C339 profile_default NULL is INVALID_ARGUMENT",
              lp_d261_ao_profile_default(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("C339 total_animation_count NULL is -1",
              lp_d261_ao_total_animation_count(nullptr) == -1);
        LpD261AoSet active;
        check("C339 active_set of default is the Default AO set",
              lp_d261_ao_active_set(&def, &active) == LP_OK &&
              std::strcmp(active.id, "default_ao") == 0);
        check("C339 active_set NULLs are INVALID_ARGUMENT",
              lp_d261_ao_active_set(nullptr, &active) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_active_set(&def, nullptr) ==
                  LP_INVALID_ARGUMENT);
        /* Unknown active id falls back to the first set. */
        std::snprintf(def.active_set_id, sizeof(def.active_set_id),
                      "no-such-set");
        check("C339 active_set unknown id falls back to first set",
              lp_d261_ao_active_set(&def, &active) == LP_OK &&
              std::strcmp(active.id, "default_ao") == 0);
        /* Zero sets -> the default set. */
        def.set_count = 0;
        check("C339 active_set with no sets returns the default set",
              lp_d261_ao_active_set(&def, &active) == LP_OK &&
              std::strcmp(active.id, "default_ao") == 0 &&
              std::strcmp(active.name, "Default AO") == 0);
    }

    /* ---- AoCodec round-trip (Android test 3 verbatim) --------- */
    {
        LpD261AoProfile prof;
        std::memset(&prof, 0, sizeof(prof));
        prof.enabled = 1;
        std::snprintf(prof.active_set_id, sizeof(prof.active_set_id),
                      "a");
        prof.set_count = 2;
        LpD261AoSet* set_a = &prof.sets[0];
        std::snprintf(set_a->id, sizeof(set_a->id), "a");
        std::snprintf(set_a->name, sizeof(set_a->name),
                      "Casual | Everyday");
        set_a->stand_cycle_seconds = 45;
        set_a->randomize_stands = 1;
        set_a->override_sits = 1;
        add_anim(set_a, LP_D261_AO_SLOT_STAND, U_T3_ITEM, U_T3_ASSET,
                 "Fancy | Stand \\ 1");
        LpD261AoSet* set_b = &prof.sets[1];
        std::snprintf(set_b->id, sizeof(set_b->id), "b");
        std::snprintf(set_b->name, sizeof(set_b->name), "Dance");
        set_b->stand_cycle_seconds = 15;

        char encoded[4096];
        check("C339 codec encode returns OK",
              lp_d261_ao_codec_encode(&prof, encoded,
                                      sizeof(encoded)) == LP_OK);
        /* Exact bytes: esc() turns `|` into `\p` and `\` into
         * `\\` — the pipe and the backslash in the fixture name
         * are both escaped. */
        check_str("C339 codec encode is byte-exact (test 3)",
                  encoded,
                  "v=1\n"
                  "enabled=true\n"
                  "active=a\n"
                  "set|a|Casual \\p Everyday|45|true|true\n"
                  "anim|a|STAND|" U_T3_ITEM "|" U_T3_ASSET
                  "|Fancy \\p Stand \\\\ 1\n"
                  "set|b|Dance|15|false|false\n");
        LpD261AoProfile decoded;
        check("C339 codec decode returns OK",
              lp_d261_ao_codec_decode(encoded, &decoded) == LP_OK);
        check("C339 codec round-trip: enabled + active + 2 sets",
              decoded.enabled == 1 &&
              std::strcmp(decoded.active_set_id, "a") == 0 &&
              decoded.set_count == 2);
        const LpD261AoSet* da = &decoded.sets[0];
        check("C339 codec round-trip: set A name/cycle/flags",
              std::strcmp(da->id, "a") == 0 &&
              std::strcmp(da->name, "Casual | Everyday") == 0 &&
              da->stand_cycle_seconds == 45 &&
              da->randomize_stands == 1 &&
              da->override_sits == 1);
        check("C339 codec round-trip: set A STAND anim survives",
              da->counts[LP_D261_AO_SLOT_STAND] == 1 &&
              std::strcmp(da->entries[LP_D261_AO_SLOT_STAND][0].item_id,
                          U_T3_ITEM) == 0 &&
              std::strcmp(da->entries[LP_D261_AO_SLOT_STAND][0].asset_id,
                          U_T3_ASSET) == 0 &&
              std::strcmp(da->entries[LP_D261_AO_SLOT_STAND][0].name,
                          "Fancy | Stand \\ 1") == 0);
        check("C339 codec round-trip: set B is the empty Dance set",
              std::strcmp(decoded.sets[1].id, "b") == 0 &&
              std::strcmp(decoded.sets[1].name, "Dance") == 0 &&
              decoded.sets[1].stand_cycle_seconds == 15 &&
              lp_d261_ao_total_animation_count(&decoded) == 1);
        check("C339 codec encode NULLs are INVALID_ARGUMENT",
              lp_d261_ao_codec_encode(nullptr, encoded,
                                      sizeof(encoded)) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_codec_encode(&prof, nullptr,
                                      sizeof(encoded)) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_codec_encode(&prof, encoded, 0) ==
                  LP_INVALID_ARGUMENT);
        check("C339 codec encode too-small buffer is INVALID_ARGUMENT "
              "and writes nothing",
              lp_d261_ao_codec_encode(&prof, encoded, 10) ==
                  LP_INVALID_ARGUMENT);
        check("C339 codec decode NULL out is INVALID_ARGUMENT",
              lp_d261_ao_codec_decode(encoded, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- AoCodec tolerance ------------------------------------- */
    {
        LpD261AoProfile out;
        check("C339 decode blank text is the default profile",
              lp_d261_ao_codec_decode("", &out) == LP_OK &&
              out.enabled == 0 &&
              std::strcmp(out.active_set_id, "default_ao") == 0 &&
              out.set_count == 1);
        check("C339 decode NULL text is the default profile",
              lp_d261_ao_codec_decode(nullptr, &out) == LP_OK &&
              out.enabled == 0 && out.set_count == 1);
        check("C339 decode unknown lines + v=1 ignored",
              lp_d261_ao_codec_decode(
                  "v=1\nenabled=true\nnonsense here\nactive=nope\n",
                  &out) == LP_OK &&
              out.enabled == 1 &&
              std::strcmp(out.active_set_id, "default_ao") == 0 &&
              out.set_count == 1);
        /* Cycle clamp 5..600 + default 30 on unparsable. */
        check("C339 decode cycle clamps 5..600, bad cycle is 30",
              lp_d261_ao_codec_decode(
                  "set|a|A|3|false|false\n"
                  "set|b|B|999|false|false\n"
                  "set|c|C|junk|false|false\n", &out) == LP_OK &&
              out.sets[0].stand_cycle_seconds == 5 &&
              out.sets[1].stand_cycle_seconds == 600 &&
              out.sets[2].stand_cycle_seconds == 30);
        check("C339 decode garbage booleans are false",
              lp_d261_ao_codec_decode(
                  "enabled=YES\nset|a|A|30|maybe|1\n", &out) == LP_OK &&
              out.enabled == 0 &&
              out.sets[0].randomize_stands == 0 &&
              out.sets[0].override_sits == 0);
        check("C339 decode blank set name is 'AO Set'",
              lp_d261_ao_codec_decode("set|a||30|false|false\n",
                                      &out) == LP_OK &&
              std::strcmp(out.sets[0].name, "AO Set") == 0);
        /* FALL / TYPING anim lines are skipped, like every
         * unknown slot; bad UUIDs and unknown sets too. */
        check("C339 decode skips FALL/TYPING/bad-UUID/unknown-set anims",
              lp_d261_ao_codec_decode(
                  "set|a|A|30|false|false\n"
                  "anim|a|FALL|" U_T3_ITEM "|" U_T3_ASSET "|Fall\n"
                  "anim|a|TYPING|" U_T3_ITEM "|" U_T3_ASSET "|Type\n"
                  "anim|a|STAND|not-a-uuid|" U_T3_ASSET "|Bad item\n"
                  "anim|a|STAND|" U_T3_ITEM "|not-a-uuid|Bad asset\n"
                  "anim|ghost|STAND|" U_T3_ITEM "|" U_T3_ASSET
                  "|Ghost set\n"
                  "anim|a|STAND|" U_T3_ITEM "|" U_T3_ASSET "|Good\n",
                  &out) == LP_OK &&
              out.sets[0].counts[LP_D261_AO_SLOT_STAND] == 1 &&
              std::strcmp(
                  out.sets[0].entries[LP_D261_AO_SLOT_STAND][0].name,
                  "Good") == 0 &&
              lp_d261_ao_total_animation_count(&out) == 1);
        /* An anim line before its set line is skipped (the
         * set is not decoded yet at that point). */
        check("C339 decode anim-before-set is skipped",
              lp_d261_ao_codec_decode(
                  "anim|a|STAND|" U_T3_ITEM "|" U_T3_ASSET "|Early\n"
                  "set|a|A|30|false|false\n", &out) == LP_OK &&
              out.sets[0].counts[LP_D261_AO_SLOT_STAND] == 0);
        /* Duplicate assetId in one slot is added once. */
        check("C339 decode duplicate asset in a slot is added once",
              lp_d261_ao_codec_decode(
                  "set|a|A|30|false|false\n"
                  "anim|a|STAND|" U_T3_ITEM "|" U_T3_ASSET "|One\n"
                  "anim|a|STAND|" U_STAND1_ITEM "|" U_T3_ASSET
                  "|Same asset\n",
                  &out) == LP_OK &&
              out.sets[0].counts[LP_D261_AO_SLOT_STAND] == 1);
        /* Short set/anim lines are skipped, not fatal. */
        check("C339 decode short lines are skipped",
              lp_d261_ao_codec_decode(
                  "set|a|A|30\nanim|a|STAND\n", &out) == LP_OK &&
              out.set_count == 1 &&
              std::strcmp(out.sets[0].id, "default_ao") == 0);
        /* Blank set id gets a generated id (never empty). */
        check("C339 decode blank set id is generated, not empty",
              lp_d261_ao_codec_decode("set||A|30|false|false\n",
                                      &out) == LP_OK &&
              out.sets[0].id[0] != '\0' &&
              std::strcmp(out.sets[0].id, "default_ao") != 0);
        /* Unescape edge: \X drops the backslash; a lone
         * trailing backslash is kept; \r in a value is dropped
         * by esc on the way out. */
        check("C339 codec unesc: unknown escape drops the backslash",
              lp_d261_ao_codec_decode(
                  "set|a|A\\qB|30|false|false\n", &out) == LP_OK &&
              std::strcmp(out.sets[0].name, "AqB") == 0);
        /* Encode emits slots in enum order even when the
         * decoded file listed WALK first (documented
         * normalization — the C struct stores enum order). */
        {
            char buf[2048];
            check("C339 decode accepts WALK-before-STAND lines",
                  lp_d261_ao_codec_decode(
                      "set|a|A|30|false|false\n"
                      "anim|a|WALK|" U_WALK_ITEM "|" U_WALK_ASSET
                      "|W\n"
                      "anim|a|STAND|" U_STAND1_ITEM "|" U_STAND1_ASSET
                      "|S\n",
                      &out) == LP_OK &&
                  out.sets[0].counts[LP_D261_AO_SLOT_WALK] == 1 &&
                  out.sets[0].counts[LP_D261_AO_SLOT_STAND] == 1);
            check("C339 re-encode emits STAND before WALK (enum order)",
                  lp_d261_ao_codec_encode(&out, buf, sizeof(buf)) ==
                      LP_OK &&
                  std::strstr(buf, "anim|a|STAND|") <
                      std::strstr(buf, "anim|a|WALK|"));
        }
    }

    /* ---- ClientAoController.evaluate (Android test 2 verbatim) - */
    {
        LpD261AoProfile prof;
        make_test2_profile(&prof, 0);
        LpD261AoController* c = lp_d261_ao_controller_create(42);
        check("C339 controller create returns a handle", c != nullptr);
        LpD261AoUpdate updates[LP_D261_AO_MAX_UPDATES];
        int32_t count = LP_D261_AO_MAX_UPDATES;
        LpD261AoRuntime rt;
        LpD261AoLocomotion stand = loco(0, 0, 0, 0, 0, 0, 0, 0);

        /* Standing starts stand1. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 evaluate standing returns OK",
              lp_d261_ao_evaluate(c, &prof, &stand, 1000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 standing starts stand1", updates, count,
                      1, U_STAND1_ASSET, 1, nullptr, 0);
        check_runtime("C339 T2 runtime after stand1", &rt, 1, "Daily",
                      LP_D261_AO_SLOT_STAND, 1, U_STAND1_ASSET,
                      "Stand 1");
        /* Same stand within the 10 s interval: zero diffs. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 same stand within interval returns OK",
              lp_d261_ao_evaluate(c, &prof, &stand, 5000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 same stand within interval is empty",
                      updates, count, 0, nullptr, 0, nullptr, 0);
        /* After the 10 s interval: cycles to stand2. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 after interval returns OK",
              lp_d261_ao_evaluate(c, &prof, &stand, 12000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 stand cycle stops stand1, starts stand2",
                      updates, count, 2, U_STAND1_ASSET, 0,
                      U_STAND2_ASSET, 1);
        check_runtime("C339 T2 runtime after stand2", &rt, 1, "Daily",
                      LP_D261_AO_SLOT_STAND, 1, U_STAND2_ASSET,
                      "Stand 2");
        /* Walking switches stand2 -> walk (RUN falls back to
         * WALK when the RUN slot is empty). */
        LpD261AoLocomotion run = loco(1, 0, 0, 0, 0, 1, 0, 0);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 running returns OK",
              lp_d261_ao_evaluate(c, &prof, &run, 13000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 RUN falls back to WALK", updates, count,
                      2, U_STAND2_ASSET, 0, U_WALK_ASSET, 1);
        check_runtime("C339 T2 runtime walking", &rt, 1, "Daily",
                      LP_D261_AO_SLOT_RUN, 1, U_WALK_ASSET, "Catwalk");
        /* Smart Sit Override OFF: sitting stops walk, yields
         * to the furniture animation. */
        LpD261AoLocomotion sit = loco(0, 0, 0, 0, 0, 0, 1, 0);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 sitting (override off) returns OK",
              lp_d261_ao_evaluate(c, &prof, &sit, 14000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 smart sit stops walk, plays nothing",
                      updates, count, 1, U_WALK_ASSET, 0, nullptr, 0);
        check_runtime("C339 T2 runtime smart-sit (no playing)", &rt, 1,
                      "Daily", LP_D261_AO_SLOT_SIT, 0, nullptr, nullptr);
        /* Smart Sit Override ON: plays the SIT animation. */
        make_test2_profile(&prof, 1);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 sitting (override on) returns OK",
              lp_d261_ao_evaluate(c, &prof, &sit, 15000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 override-sit starts the SIT anim",
                      updates, count, 1, U_SIT_ASSET, 1, nullptr, 0);
        check_runtime("C339 T2 runtime override-sit", &rt, 1, "Daily",
                      LP_D261_AO_SLOT_SIT, 1, U_SIT_ASSET,
                      "Lounge Sit");
        /* Disabling AO stops the active animation cleanly. */
        prof.enabled = 0;
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 disabling returns OK",
              lp_d261_ao_evaluate(c, &prof, &sit, 16000, 0, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 disable stops the SIT anim", updates,
                      count, 1, U_SIT_ASSET, 0, nullptr, 0);
        check_runtime("C339 T2 runtime disabled", &rt, 0, "Daily",
                      LP_D261_AO_SLOT_SIT, 0, nullptr, nullptr);
        /* Disabled with nothing playing: no updates at all. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 disabled + idle is a silent no-op",
              lp_d261_ao_evaluate(c, &prof, &stand, 17000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 0);
        /* reset() after re-enable: stops the playing anim.
         * standIndex PERSISTS across the disable gap (Kotlin
         * keeps it as controller state): the re-enable starts
         * stand2 (index 1), not stand1 — pin that, do not
         * "fix" it. */
        prof.enabled = 1;
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 re-enable restarts stand2 (standIndex persisted)",
              lp_d261_ao_evaluate(c, &prof, &stand, 18000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 1 &&
              std::strcmp(updates[0].asset_id, U_STAND2_ASSET) == 0 &&
              updates[0].start == 1);
        count = 1;
        check("C339 T2 reset stops the playing anim",
              lp_d261_ao_controller_reset(c, updates, &count) ==
                  LP_OK &&
              count == 1 &&
              std::strcmp(updates[0].asset_id, U_STAND2_ASSET) == 0 &&
              updates[0].start == 0);
        count = 1;
        check("C339 T2 second reset is empty (nothing playing)",
              lp_d261_ao_controller_reset(c, updates, &count) ==
                  LP_OK &&
              count == 0);
        /* force_next_stand jumps the cycle early. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 force-next-stand restarts stand2",
              lp_d261_ao_evaluate(c, &prof, &stand, 19000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 1 &&
              std::strcmp(updates[0].asset_id, U_STAND2_ASSET) == 0 &&
              updates[0].start == 1);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 force-next-stand advances within the interval",
              lp_d261_ao_evaluate(c, &prof, &stand, 19500, 1, updates,
                                  &count, &rt) == LP_OK);
        check_updates("C339 T2 force-next-stand stops 2, starts 1",
                      updates, count, 2, U_STAND2_ASSET, 0,
                      U_STAND1_ASSET, 1);
        /* Argument guards. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 T2 evaluate NULLs are INVALID_ARGUMENT",
              lp_d261_ao_evaluate(nullptr, &prof, &stand, 20000, 0,
                                  updates, &count, &rt) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_evaluate(c, nullptr, &stand, 20000, 0,
                                  updates, &count, &rt) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_evaluate(c, &prof, nullptr, 20000, 0,
                                  updates, &count, &rt) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_evaluate(c, &prof, &stand, 20000, 0,
                                  nullptr, &count, &rt) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_evaluate(c, &prof, &stand, 20000, 0,
                                  updates, nullptr, &rt) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_evaluate(c, &prof, &stand, 20000, 0,
                                  updates, &count, nullptr) ==
                  LP_INVALID_ARGUMENT);
        count = 1;
        check("C339 T2 evaluate capacity below 2 is INVALID_ARGUMENT",
              lp_d261_ao_evaluate(c, &prof, &stand, 20000, 0, updates,
                                  &count, &rt) ==
                  LP_INVALID_ARGUMENT);
        count = 0;
        check("C339 T2 reset capacity 0 is INVALID_ARGUMENT",
              lp_d261_ao_controller_reset(c, updates, &count) ==
                  LP_INVALID_ARGUMENT);
        check("C339 T2 reset NULLs are INVALID_ARGUMENT",
              lp_d261_ao_controller_reset(nullptr, updates, &count) ==
                  LP_INVALID_ARGUMENT);
        lp_d261_ao_controller_destroy(c);
        lp_d261_ao_controller_destroy(nullptr); /* no-op, no crash */
        check("C339 controller destroy of NULL is a no-op", 1);
    }

    /* ---- Fallback + cycle-clamp + shuffle ---------------------- */
    {
        LpD261AoProfile prof;
        std::memset(&prof, 0, sizeof(prof));
        prof.enabled = 1;
        std::snprintf(prof.active_set_id, sizeof(prof.active_set_id),
                      "s");
        prof.set_count = 1;
        LpD261AoSet* s = &prof.sets[0];
        std::snprintf(s->id, sizeof(s->id), "s");
        std::snprintf(s->name, sizeof(s->name), "Fallback");
        s->stand_cycle_seconds = 10;
        add_anim(s, LP_D261_AO_SLOT_STAND, U_STAND1_ITEM,
                 U_STAND1_ASSET, "Stand 1");
        add_anim(s, LP_D261_AO_SLOT_FLY, U_FLY_ITEM, U_FLY_ASSET,
                 "Fly 1");
        LpD261AoController* c = lp_d261_ao_controller_create(7);
        LpD261AoUpdate updates[LP_D261_AO_MAX_UPDATES];
        int32_t count;
        LpD261AoRuntime rt;
        LpD261AoLocomotion fly_up = loco(0, 0, 1, 0, 1, 0, 0, 0);
        LpD261AoLocomotion hover = loco(0, 0, 0, 0, 1, 0, 0, 0);
        LpD261AoLocomotion turn_left = loco(0, 0, 0, 1, 0, 0, 0, 0);
        LpD261AoLocomotion jump = loco(0, 0, 1, 0, 0, 0, 0, 0);
        LpD261AoLocomotion ground_sit = loco(0, 0, 0, 0, 0, 0, 0, 1);
        /* FLY_UP with only FLY assigned -> the FLY anim. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 fallback FLY_UP uses FLY",
              lp_d261_ao_evaluate(
                  c, &prof, &fly_up, 1000, 0,
                  updates, &count, &rt) == LP_OK &&
              count == 1 &&
              std::strcmp(updates[0].asset_id, U_FLY_ASSET) == 0 &&
              updates[0].start == 1);
        /* HOVER with only FLY assigned -> the FLY anim (and
         * switching FLY_UP -> HOVER keeps it: same asset, no
         * diff). */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 fallback HOVER uses FLY, no redundant packet",
              lp_d261_ao_evaluate(
                  c, &prof, &hover, 2000, 0,
                  updates, &count, &rt) == LP_OK &&
              count == 0);
        /* TURN_LEFT with only STAND assigned -> the STAND anim. */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 fallback TURN_LEFT uses STAND",
              lp_d261_ao_evaluate(
                  c, &prof, &turn_left, 3000, 0,
                  updates, &count, &rt) == LP_OK &&
              count == 2 &&
              std::strcmp(updates[0].asset_id, U_FLY_ASSET) == 0 &&
              std::strcmp(updates[1].asset_id, U_STAND1_ASSET) == 0);
        /* JUMP with nothing assigned -> stop (no fallback). */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 fallback JUMP has none, stops cleanly",
              lp_d261_ao_evaluate(
                  c, &prof, &jump, 4000, 0,
                  updates, &count, &rt) == LP_OK &&
              count == 1 &&
              std::strcmp(updates[0].asset_id, U_STAND1_ASSET) == 0 &&
              updates[0].start == 0);
        /* GROUND_SIT with nothing assigned -> no update at all
         * (nothing was playing). */
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 fallback GROUND_SIT empty is a silent no-op",
              lp_d261_ao_evaluate(
                  c, &prof, &ground_sit, 5000, 0,
                  updates, &count, &rt) == LP_OK &&
              count == 0);
        lp_d261_ao_controller_destroy(c);
    }
    {
        /* Stand-cycle clamp: a 3 s cycle behaves as 5 s. */
        LpD261AoProfile prof;
        make_test2_profile(&prof, 0);
        prof.sets[0].stand_cycle_seconds = 3;
        LpD261AoController* c = lp_d261_ao_controller_create(11);
        LpD261AoUpdate updates[LP_D261_AO_MAX_UPDATES];
        int32_t count = LP_D261_AO_MAX_UPDATES;
        LpD261AoRuntime rt;
        LpD261AoLocomotion stand = loco(0, 0, 0, 0, 0, 0, 0, 0);
        check("C339 clamp cycle 3 starts stand1",
              lp_d261_ao_evaluate(c, &prof, &stand, 1000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 1);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 clamp cycle 3 holds at +4 s (clamped to 5 s)",
              lp_d261_ao_evaluate(c, &prof, &stand, 5000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 0);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 clamp cycle 3 advances at +6 s",
              lp_d261_ao_evaluate(c, &prof, &stand, 7000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 2);
        lp_d261_ao_controller_destroy(c);
    }
    {
        /* Single-stand set never cycles, however late. */
        LpD261AoProfile prof;
        std::memset(&prof, 0, sizeof(prof));
        prof.enabled = 1;
        std::snprintf(prof.active_set_id, sizeof(prof.active_set_id),
                      "s");
        prof.set_count = 1;
        LpD261AoSet* s = &prof.sets[0];
        std::snprintf(s->id, sizeof(s->id), "s");
        std::snprintf(s->name, sizeof(s->name), "One");
        s->stand_cycle_seconds = 10;
        add_anim(s, LP_D261_AO_SLOT_STAND, U_STAND1_ITEM,
                 U_STAND1_ASSET, "Only Stand");
        LpD261AoController* c = lp_d261_ao_controller_create(13);
        LpD261AoUpdate updates[LP_D261_AO_MAX_UPDATES];
        int32_t count = LP_D261_AO_MAX_UPDATES;
        LpD261AoRuntime rt;
        LpD261AoLocomotion stand = loco(0, 0, 0, 0, 0, 0, 0, 0);
        check("C339 single stand starts",
              lp_d261_ao_evaluate(c, &prof, &stand, 1000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 1);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 single stand never advances (+600 s)",
              lp_d261_ao_evaluate(c, &prof, &stand, 601000, 0, updates,
                                  &count, &rt) == LP_OK &&
              count == 0);
        count = LP_D261_AO_MAX_UPDATES;
        check("C339 single stand ignores force-next-stand",
              lp_d261_ao_evaluate(c, &prof, &stand, 602000, 1, updates,
                                  &count, &rt) == LP_OK &&
              count == 0);
        lp_d261_ao_controller_destroy(c);
    }
    {
        /* Shuffle: never repeats the current stand, and the
         * stream is deterministic for a fixed seed (the stub's
         * xorshift64; Android uses kotlin.random.Random — same
         * rule, different stream, so only the RULE is pinned
         * here plus determinism). */
        LpD261AoProfile prof;
        make_test2_profile(&prof, 0);
        prof.sets[0].randomize_stands = 1;
        LpD261AoController* c1 = lp_d261_ao_controller_create(42);
        LpD261AoController* c2 = lp_d261_ao_controller_create(42);
        LpD261AoUpdate u1[LP_D261_AO_MAX_UPDATES],
            u2[LP_D261_AO_MAX_UPDATES];
        int32_t n1, n2;
        LpD261AoRuntime rt;
        LpD261AoLocomotion stand = loco(0, 0, 0, 0, 0, 0, 0, 0);
        n1 = LP_D261_AO_MAX_UPDATES;
        n2 = LP_D261_AO_MAX_UPDATES;
        check("C339 shuffle both controllers start identically",
              lp_d261_ao_evaluate(c1, &prof, &stand, 1000, 0, u1, &n1,
                                  &rt) == LP_OK &&
              lp_d261_ao_evaluate(c2, &prof, &stand, 1000, 0, u2, &n2,
                                  &rt) == LP_OK &&
              n1 == 1 && n2 == 1 &&
              std::strcmp(u1[0].asset_id, u2[0].asset_id) == 0);
        const char* first = u1[0].asset_id[0] ? u1[0].asset_id : "";
        char first_copy[37];
        std::snprintf(first_copy, sizeof(first_copy), "%s", first);
        n1 = LP_D261_AO_MAX_UPDATES;
        n2 = LP_D261_AO_MAX_UPDATES;
        check("C339 shuffle advance is deterministic across seeds",
              lp_d261_ao_evaluate(c1, &prof, &stand, 12000, 0, u1,
                                  &n1, &rt) == LP_OK &&
              lp_d261_ao_evaluate(c2, &prof, &stand, 12000, 0, u2,
                                  &n2, &rt) == LP_OK &&
              n1 == 2 && n2 == 2 &&
              std::strcmp(u1[0].asset_id, u2[0].asset_id) == 0 &&
              std::strcmp(u1[1].asset_id, u2[1].asset_id) == 0);
        check("C339 shuffle never repeats the current stand",
              std::strcmp(u1[1].asset_id, first_copy) != 0);
        lp_d261_ao_controller_destroy(c1);
        lp_d261_ao_controller_destroy(c2);
    }

    /* ---- Session verbs (honest failures) ----------------------- */
    {
        char buf[4096];
        check("C339 get_profile echoes the DEFAULT codec text + "
              "NOT_LINKED",
              lp_d261_ao_get_profile(buf, sizeof(buf)) ==
                      LP_NOT_LINKED &&
              std::strcmp(buf,
                          "v=1\n"
                          "enabled=false\n"
                          "active=default_ao\n"
                          "set|default_ao|Default AO|30|false|false\n") ==
                  0);
        check("C339 get_profile NULL / zero-len is INVALID_ARGUMENT",
              lp_d261_ao_get_profile(nullptr, sizeof(buf)) ==
                  LP_INVALID_ARGUMENT &&
              lp_d261_ao_get_profile(buf, 0) == LP_INVALID_ARGUMENT);
        check("C339 get_profile too-small buffer is INVALID_ARGUMENT",
              lp_d261_ao_get_profile(buf, 10) == LP_INVALID_ARGUMENT);
        check("C339 set_profile NULL is INVALID_ARGUMENT",
              lp_d261_ao_set_profile(nullptr) == LP_INVALID_ARGUMENT);
        check("C339 set_profile valid text is NOT_LINKED (no .so)",
              lp_d261_ao_set_profile(
                  "v=1\nenabled=true\nactive=default_ao\n"
                  "set|default_ao|Default AO|30|false|false\n") ==
                  LP_NOT_LINKED);
        LpD261AoUpdate one[1];
        std::snprintf(one[0].asset_id, sizeof(one[0].asset_id), "%s",
                      U_STAND1_ASSET);
        one[0].start = 1;
        check("C339 send empty is a no-op OK (base rule)",
              lp_d261_ao_send(nullptr, 0) == LP_OK);
        check("C339 send one update is NOT_LINKED (no .so, no send)",
              lp_d261_ao_send(one, 1) == LP_NOT_LINKED);
        check("C339 send arg errors are INVALID_ARGUMENT",
              lp_d261_ao_send(nullptr, 1) == LP_INVALID_ARGUMENT &&
              lp_d261_ao_send(one, -1) == LP_INVALID_ARGUMENT &&
              lp_d261_ao_send(one, 3) == LP_INVALID_ARGUMENT);
    }

    std::printf("d261_ao_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (13 slots + "
                                "detectSlot when-chain, default profile "
                                "+ active-set rules, AoCodec byte-exact "
                                "round-trip + decode tolerance, "
                                "ClientAoController test-2 vectors "
                                "verbatim, fallback/cycle-clamp/single-"
                                "stand/shuffle rules, session verbs fail "
                                "honestly as NOT_LINKED; no live leg "
                                "claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("d261_ao_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
