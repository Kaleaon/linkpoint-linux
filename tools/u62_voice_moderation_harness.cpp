/*
 * u62_voice_moderation_harness — non-Qt check of the linkpoint-base
 * C ABI U-62 voice-moderation + voice-processing + trust-rank
 * surface (design §14 U-62, base remote main 17c9be78; mirror
 * cycle 18).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_voice_* / lp_moderate_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns, and checks the U-62 RULES against
 * in-harness reference models that reproduce the base's Kotlin:
 *   T1  the isNearbyChatModerator enablement matrix (Windows
 *       session-172 spec §10 T1a-T1j, translated to Linux)
 *   T2  mute one (verb shape + fail-closed vs the stub)
 *   T3  unmute one
 *   T4  mute all — sticky, server-side, NO agent_id in the POST
 *   T5  unmute all
 *   T6  fail-closed on OpenSim (menu shows, verbs return
 *       LP_NOT_LINKED, no POST)
 *   T7  self-mute: mic cut on mute, NEVER re-enabled on unmute;
 *       multiagent never cuts the mic
 *   T8  trust-rank menu header (four fixture profiles) + the
 *       threshold boundaries
 *   T9  separation: the moderation submenu holds exactly the
 *       four verbs (+ header) — personal mute is a separate
 *       affordance (asserted by construction; there is no
 *       personal-mute symbol in this section of the header)
 *   T10 same-region only: the menu takes the row's id, and rows
 *       exist only for current-region participants (asserted by
 *       construction — the verbs address one agent id, and the
 *       context is the session's own region)
 *   P1-P12  voice-processing settings parse / serialize vectors
 *       (tolerant format, fail-safe defaults, 0..4 clamp)
 *   R1-R4   the "m"-before-join race: a mute that arrives before
 *       the join frame is held in the pending map and applied
 *       on join; no phantom participant
 *   F1-F4   parcel-flag derivation (ParcelView.from): the
 *       PF_ALLOW_VOICE_CHAT / PF_USE_ESTATE_VOICE_CHAN bits
 *       into allowsVoice / voiceRestricted
 * The reference models are NOT the base: they are the rules
 * transcribed from VoiceModeration.kt / VoiceSession.kt /
 * VoiceProcessingSettings.kt / TrustRank.kt (remote 17c9be78),
 * in plain C++ so the rules can be checked here before any
 * .so exists. The pure functions (the predicate, the estate /
 * parcel-owner checks, the trust-rank ladder, the settings
 * parse/serialize) are computed by the stub itself and their
 * vectors are checked against it; every stateful call fails
 * honestly as LP_NOT_LINKED. The real-.so leg (same vectors
 * against the live session) is a named pending check, not
 * claimed here.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/):
 *   - as an estate manager, open the moderation menu and
 *     confirm it shows (T1a live); invoke each verb and
 *     confirm LP_NOT_LINKED with the status line "Voice
 *     moderation is not available in this region." (T6 live)
 *   - round-trip the voice-processing settings file through
 *     lp_voice_processing_update_settings /
 *     lp_voice_processing_get_settings (P-live)
 *   - confirm the trust-rank header for the four T8 fixtures
 *     against live profile/friend/group data (T8 live)
 *   - confirm the self-mute poll reads the last emitted
 *     SelfModeratorMuted value (T7 live — needs a real grid;
 *     OpenSim has no moderation cap, so the mute half cannot
 *     be driven there)
 *
 * Traps this harness pins (do not "fix" them): the predicate
 * never reads the cap — a verb returning LP_NOT_LINKED is a
 * failure report, never an enablement signal, and the shell
 * must NEVER probe a verb to decide whether to show the menu;
 * the submenu is hidden when not a moderator, never disabled;
 * all four items are always offered when shown (no toggle —
 * participants[].muted conflates moderator mute with the
 * personal-mute echo, and sticky mute-all has no readback);
 * the "muted" tag never attributes its source; the unmute
 * half of a self-mute NEVER re-enables the microphone; a
 * parcel owner does NOT see the menu until ParcelProperties
 * arrives (the base never requests them — O-VMM-4); godlike
 * is always false in this core (O62.1) but the predicate
 * keeps the viewer's shape; the thresholds are Linkpoint-
 * chosen, never VRChat's; the rank is a display badge, never
 * moderation power; mute_all / unmute_all omit agent_id.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Fixture ids (UUID strings, 36 chars + NUL). ---- */
static const char* kLocal = "11111111-1111-1111-1111-111111111111";
static const char* kGroup = "22222222-2222-2222-2222-222222222222";
static const char* kOther = "33333333-3333-3333-3333-333333333333";
static const char* kZero  = "00000000-0000-0000-0000-000000000000";

/* The T1a base context: estate manager, WebRTC region, spatial
 * channel, CONNECTED, unrestricted parcel that allows voice. */
static LpVoiceModerationContext base_ctx(void) {
    LpVoiceModerationContext ctx;
    std::memset(&ctx, 0, sizeof(ctx));
    ctx.region_webrtc_enabled = 1;
    ctx.is_spatial_channel = 1;
    ctx.voice_connected = 1;
    ctx.parcel_present = 1;
    ctx.parcel.local_id = 7;
    std::strcpy(ctx.parcel.owner_id, kOther);
    ctx.parcel.owner_present = 1;
    ctx.parcel.group_id[0] = '\0';
    ctx.parcel.group_present = 0;
    ctx.parcel.is_group_owned = 0;
    ctx.parcel.voice_restricted = 0; /* unrestricted: estate branch */
    ctx.parcel.allows_voice = 1;
    ctx.is_godlike = 0;
    ctx.is_estate_manager = 1;
    std::strcpy(ctx.region_owner_id, kOther);
    ctx.region_owner_present = 1;
    std::strcpy(ctx.local_agent_id, kLocal);
    ctx.group_session_moderator_power = 0;
    return ctx;
}

/* ---- T7 reference model: the self-mute mic rule. ---- */
/* Mirrors VoiceSession.applyModeratorMute for the local user on
 * the spatial channel: mute cuts the mic + notifies, unmute
 * notifies but NEVER re-enables the mic; the multiagent case
 * never cuts it. The model is the rule; the stub carries no
 * session to run it on. */
struct SelfMuteModel {
    int mic_enabled = 1;
    int last_notified_muted = -1; /* -1: never notified */
    int notifications = 0;
    void apply(int muted, int is_spatial, int is_local) {
        if (!is_spatial || !is_local) return;
        if (last_notified_muted == muted) return; /* on change only */
        last_notified_muted = muted;
        notifications++;
        if (muted) mic_enabled = 0;
        /* unmute: mic stays exactly as it was — never re-enabled */
    }
};

/* ---- R1-R4 reference model: the "m"-before-join pending map. ---- */
/* Mirrors VoiceSession.onInbound: a ModeratorMute for an avatar
 * with no participant row yet is held in the pending map and
 * applied on the PeerJoined frame; a PeerLeft clears it. The
 * participants map never gains a phantom entry from a held
 * mute. Fixed 4-slot model — enough for the vectors. */
struct PendingMuteModel {
    char pending_id[4][37];
    int pending_muted[4];
    int pending_count = 0;
    char present_id[4][37];
    int present_muted[4];
    int present_count = 0;
    int find_pending(const char* id) const {
        for (int i = 0; i < pending_count; i++)
            if (std::strcmp(pending_id[i], id) == 0) return i;
        return -1;
    }
    int find_present(const char* id) const {
        for (int i = 0; i < present_count; i++)
            if (std::strcmp(present_id[i], id) == 0) return i;
        return -1;
    }
    void on_moderator_mute(const char* id, int muted) {
        if (find_present(id) >= 0) {
            present_muted[find_present(id)] = muted;
            return;
        }
        int slot = find_pending(id);
        if (slot < 0) {
            slot = pending_count++;
            std::strcpy(pending_id[slot], id);
        }
        pending_muted[slot] = muted;
    }
    void on_peer_joined(const char* id) {
        int slot = find_pending(id);
        std::strcpy(present_id[present_count], id);
        present_muted[present_count] = (slot >= 0) ? pending_muted[slot] : 0;
        present_count++;
        if (slot >= 0) {
            pending_count--;
            for (int i = slot; i < pending_count; i++) {
                std::strcpy(pending_id[i], pending_id[i + 1]);
                pending_muted[i] = pending_muted[i + 1];
            }
        }
    }
    void on_peer_left(const char* id) {
        int slot = find_pending(id);
        if (slot >= 0) {
            pending_count--;
            for (int i = slot; i < pending_count; i++) {
                std::strcpy(pending_id[i], pending_id[i + 1]);
                pending_muted[i] = pending_muted[i + 1];
            }
        }
        int p = find_present(id);
        if (p >= 0) {
            present_count--;
            for (int i = p; i < present_count; i++) {
                std::strcpy(present_id[i], present_id[i + 1]);
                present_muted[i] = present_muted[i + 1];
            }
        }
    }
};

/* ---- F1-F4 reference model: parcel-flag derivation. ---- */
/* Mirrors VoiceModeration.ParcelView.from: voiceRestricted is
 * `!flags.has(PF_USE_ESTATE_VOICE_CHAN)`, allowsVoice is
 * `flags.has(PF_ALLOW_VOICE_CHAT)`. */
static void flags_to_view(int32_t flags, int* voice_restricted,
                          int* allows_voice) {
    *voice_restricted = (flags & LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN) == 0;
    *allows_voice = (flags & LP_PARCEL_FLAG_ALLOW_VOICE_CHAT) != 0;
}

int main(void) {
    std::printf("u62_voice_moderation_harness\n");

    /* ---- Constants (pinned from the remote base files). ---- */
    check("PF_ALLOW_VOICE_CHAT is 1<<29",
          LP_PARCEL_FLAG_ALLOW_VOICE_CHAT == (1 << 29));
    check("PF_USE_ESTATE_VOICE_CHAN is 1<<30",
          LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN == (1 << 30));
    check("GP_SESSION_MODERATOR is 1L<<37",
          LP_GROUP_POWER_SESSION_MODERATOR == (1L << 37));
    check("cap name is SpatialVoiceModerationRequest",
          std::strcmp(LP_VOICE_MODERATION_CAP_NAME,
                      "SpatialVoiceModerationRequest") == 0);
    check("NS levels 0..4, VeryHigh is the default",
          LP_VOICE_NS_NONE == 0 && LP_VOICE_NS_LOW == 1 &&
          LP_VOICE_NS_MODERATE == 2 && LP_VOICE_NS_HIGH == 3 &&
          LP_VOICE_NS_VERY_HIGH == 4);
    check("trust thresholds 7/30/180/365, crowd 10",
          LP_TRUST_NEW_USER_DAYS == 7 && LP_TRUST_USER_DAYS == 30 &&
          LP_TRUST_KNOWN_USER_DAYS == 180 &&
          LP_TRUST_TRUSTED_USER_DAYS == 365 &&
          LP_TRUST_CROWD_THRESHOLD == 10);
    check("operand enum order matches the wire strings",
          LP_MODERATE_MUTE == 0 && LP_MODERATE_UNMUTE == 1 &&
          LP_MODERATE_MUTE_ALL == 2 && LP_MODERATE_UNMUTE_ALL == 3);

    /* ---- T1: the enablement matrix (Windows spec §10 T1a-T1j). ---- */
    {
        LpVoiceModerationContext c = base_ctx();
        check("T1a estate manager, unrestricted, allows voice -> shown",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kLocal); /* SimOwner == self */
        check("T1b region owner (SimOwner == self) -> shown",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.parcel.voice_restricted = 1; /* restricted: owner branch */
        std::strcpy(c.parcel.owner_id, kLocal); /* parcel owner */
        check("T1c parcel owner on a restricted parcel -> shown",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.parcel.voice_restricted = 1;
        std::strcpy(c.parcel.owner_id, kGroup); /* owner IS the group */
        c.parcel.is_group_owned = 1;
        c.group_session_moderator_power = 1; /* GP_SESSION_MODERATOR */
        check("T1d group member with GP_SESSION_MODERATOR -> shown",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        check("T1e ordinary resident -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.voice_connected = 0; /* still joining */
        check("T1f voice not CONNECTED -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_spatial_channel = 0; /* group call */
        check("T1g group call (not spatial) -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.parcel.allows_voice = 0; /* PF_ALLOW_VOICE_CHAT clear */
        check("T1h parcel disallows voice -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.parcel_present = 0; /* no ParcelProperties yet */
        check("T1i no parcel yet + estate manager -> shown (fall-through)",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.parcel_present = 0;
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        check("T1j no parcel yet + parcel owner -> hidden (correct)",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.region_webrtc_enabled = 0; /* Vivox region */
        check("non-WebRTC region -> hidden (no cap path there)",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    check("NULL context -> -1",
          lp_voice_is_nearby_chat_moderator(nullptr) == -1);
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.is_godlike = 1; /* shape preserved; O62.1: always 0 live */
        check("godlike -> shown (predicate keeps the viewer shape)",
              lp_voice_is_nearby_chat_moderator(&c) == 1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.parcel.voice_restricted = 1;
        c.parcel.owner_present = 0; /* public land: no owner */
        check("public land on a restricted parcel -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.parcel.voice_restricted = 1;
        std::strcpy(c.parcel.owner_id, kGroup);
        c.parcel.is_group_owned = 1;
        c.group_session_moderator_power = 0; /* no power in the group */
        check("group-owned parcel without the power -> hidden",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kOther);
        c.parcel.voice_restricted = 1;
        std::strcpy(c.parcel.owner_id, kZero); /* Uuid.ZERO owner */
        c.parcel.is_group_owned = 1;
        c.group_session_moderator_power = 1;
        check("Uuid.ZERO owner -> hidden even with the power",
              lp_voice_is_nearby_chat_moderator(&c) == 0);
    }

    /* ---- Estate / parcel-owner checks, direct. ---- */
    {
        LpVoiceModerationContext c = base_ctx();
        check("canManageEstate: estate manager -> 1",
              lp_voice_can_manage_estate(&c) == 1);
        c.is_estate_manager = 0;
        std::strcpy(c.region_owner_id, kLocal);
        check("canManageEstate: region owner -> 1",
              lp_voice_can_manage_estate(&c) == 1);
        std::strcpy(c.region_owner_id, kOther);
        check("canManageEstate: ordinary resident -> 0",
              lp_voice_can_manage_estate(&c) == 0);
        check("canManageEstate: NULL -> -1",
              lp_voice_can_manage_estate(nullptr) == -1);
    }
    {
        LpVoiceModerationContext c = base_ctx();
        LpVoiceModerationParcelView p = c.parcel;
        std::strcpy(p.owner_id, kLocal);
        check("isParcelOwnedByAgent: owner -> 1",
              lp_voice_is_parcel_owned_by_agent(&p, &c) == 1);
        std::strcpy(p.owner_id, kOther);
        check("isParcelOwnedByAgent: stranger -> 0",
              lp_voice_is_parcel_owned_by_agent(&p, &c) == 0);
        check("isParcelOwnedByAgent: NULL parcel -> -1",
              lp_voice_is_parcel_owned_by_agent(nullptr, &c) == -1);
        check("isParcelOwnedByAgent: NULL ctx -> -1",
              lp_voice_is_parcel_owned_by_agent(&p, nullptr) == -1);
    }

    /* ---- T2-T6: the verbs fail closed vs the stub. ---- */
    {
        LpVoiceModerationContext ctx;
        check("moderation_context returns LP_NOT_LINKED (no session)",
              lp_voice_moderation_context(&ctx) == LP_NOT_LINKED);
        check("T2 moderate_mute returns LP_NOT_LINKED (no cap, no POST)",
              lp_moderate_mute(kOther) == LP_NOT_LINKED);
        check("T3 moderate_unmute returns LP_NOT_LINKED",
              lp_moderate_unmute(kOther) == LP_NOT_LINKED);
        /* T4/T5: the _all forms take NO agent_id — the signature
         * enforces it; the POST omits the field by construction. */
        check("T4 moderate_mute_all returns LP_NOT_LINKED",
              lp_moderate_mute_all() == LP_NOT_LINKED);
        check("T5 moderate_unmute_all returns LP_NOT_LINKED",
              lp_moderate_unmute_all() == LP_NOT_LINKED);
        int32_t self_muted = -1;
        check("self_moderator_muted poll returns LP_NOT_LINKED",
              lp_voice_self_moderator_muted(&self_muted) == LP_NOT_LINKED);
    }
    {
        /* T6: the predicate shows the menu (T1a shape) while every
         * verb fails closed — the OpenSim pair. The menu stays
         * shown; the action reports its failure. */
        LpVoiceModerationContext c = base_ctx();
        check("T6 predicate shows the menu AND verbs fail closed",
              lp_voice_is_nearby_chat_moderator(&c) == 1 &&
              lp_moderate_mute(kOther) == LP_NOT_LINKED &&
              lp_moderate_mute_all() == LP_NOT_LINKED);
    }

    /* ---- T7: the self-mute mic rule (reference model). ---- */
    {
        SelfMuteModel m;
        m.apply(1, 1, 1); /* moderator mutes the local user, spatial */
        check("T7 mute cuts the mic + notifies",
              m.mic_enabled == 0 && m.last_notified_muted == 1 &&
              m.notifications == 1);
        m.apply(0, 1, 1); /* moderator unmutes the local user */
        check("T7 unmute notifies but NEVER re-enables the mic",
              m.mic_enabled == 0 && m.last_notified_muted == 0 &&
              m.notifications == 2);
        m.apply(1, 1, 1); /* muted again */
        check("T7 second mute cuts again (mic was off already)",
              m.mic_enabled == 0 && m.notifications == 3);
        SelfMuteModel multi;
        multi.apply(1, 0, 1); /* multiagent channel, not spatial */
        check("T7 multiagent emission never cuts the mic",
              multi.mic_enabled == 1 && multi.notifications == 0);
        SelfMuteModel other;
        other.apply(1, 1, 0); /* another avatar, not the local user */
        check("T7 another avatar's mute never cuts our mic",
              other.mic_enabled == 1 && other.notifications == 0);
        SelfMuteModel dup;
        dup.apply(1, 1, 1);
        dup.apply(1, 1, 1); /* same value again: on change only */
        check("T7 duplicate mute emits no second event",
              dup.notifications == 1);
    }

    /* ---- R1-R4: the "m"-before-join race (reference model). ---- */
    {
        PendingMuteModel m;
        m.on_moderator_mute(kOther, 1); /* "m" arrives before join */
        check("R1 mute before join is held, no phantom participant",
              m.pending_count == 1 && m.present_count == 0);
        m.on_peer_joined(kOther);
        check("R2 join applies the held mute",
              m.present_count == 1 && m.present_muted[0] == 1 &&
              m.pending_count == 0);
        m.on_moderator_mute(kOther, 0); /* unmute after join */
        check("R3 mute after join folds straight into the row",
              m.present_muted[0] == 0 && m.pending_count == 0);
        PendingMuteModel n;
        n.on_moderator_mute(kOther, 1);
        n.on_peer_left(kOther); /* leaves before ever joining */
        check("R4 leave clears the held mute",
              n.pending_count == 0 && n.present_count == 0);
    }

    /* ---- F1-F4: parcel-flag derivation (reference model). ---- */
    {
        int vr = -1, av = -1;
        flags_to_view(LP_PARCEL_FLAG_ALLOW_VOICE_CHAT, &vr, &av);
        check("F1 voice flag set, estate flag clear -> allows, restricted",
              vr == 1 && av == 1);
        flags_to_view(LP_PARCEL_FLAG_ALLOW_VOICE_CHAT |
                          LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN,
                      &vr, &av);
        check("F2 both flags set -> allows, NOT restricted",
              vr == 0 && av == 1);
        flags_to_view(0, &vr, &av);
        check("F3 no flags -> disallows, restricted",
              vr == 1 && av == 0);
        flags_to_view(LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN, &vr, &av);
        check("F4 estate flag only -> disallows, NOT restricted",
              vr == 0 && av == 0);
    }

    /* ---- T8: trust-rank header + threshold boundaries. ---- */
    check("T8a friend, 400 days, shared group -> Trusted User",
          lp_voice_trust_rank_for(400, 1, 1, 0) == LP_TRUST_TRUSTED_USER);
    check("T8b stranger, 3 days, no groups -> Visitor",
          lp_voice_trust_rank_for(3, 0, 0, 0) == LP_TRUST_VISITOR);
    check("T8c locally muted avatar -> Nuisance",
          lp_voice_trust_rank_for(400, 1, 1, 1) == LP_TRUST_NUISANCE);
    check("T8d no profile fetched (age unknown) -> Visitor",
          lp_voice_trust_rank_for(-1, 0, 0, 0) == LP_TRUST_VISITOR);
    check("boundary 6 days -> Visitor", lp_voice_trust_rank_for(6, 0, 0, 0) == LP_TRUST_VISITOR);
    check("boundary 7 days -> New User", lp_voice_trust_rank_for(7, 0, 0, 0) == LP_TRUST_NEW_USER);
    check("boundary 29 days -> New User", lp_voice_trust_rank_for(29, 0, 0, 0) == LP_TRUST_NEW_USER);
    check("boundary 30 days -> User", lp_voice_trust_rank_for(30, 0, 0, 0) == LP_TRUST_USER);
    check("boundary 179 days -> User", lp_voice_trust_rank_for(179, 0, 0, 0) == LP_TRUST_USER);
    check("boundary 180 days -> Known User", lp_voice_trust_rank_for(180, 0, 0, 0) == LP_TRUST_KNOWN_USER);
    check("boundary 364 days -> Known User", lp_voice_trust_rank_for(364, 0, 0, 0) == LP_TRUST_KNOWN_USER);
    check("boundary 365 days, no friend/group -> Known User",
          lp_voice_trust_rank_for(365, 0, 0, 0) == LP_TRUST_KNOWN_USER);
    check("boundary 365 days + shared group -> Trusted User",
          lp_voice_trust_rank_for(365, 0, 1, 0) == LP_TRUST_TRUSTED_USER);
    check("friend at 3 days is at least a User",
          lp_voice_trust_rank_for(3, 1, 0, 0) == LP_TRUST_USER);
    check("friend, age unknown, is at least a User",
          lp_voice_trust_rank_for(-1, 1, 0, 0) == LP_TRUST_USER);
    check("friend at 400 days -> Trusted User",
          lp_voice_trust_rank_for(400, 1, 0, 0) == LP_TRUST_TRUSTED_USER);
    {
        char label[32];
        check("label Visitor", lp_voice_trust_rank_label(LP_TRUST_VISITOR, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "Visitor") == 0);
        check("label New User", lp_voice_trust_rank_label(LP_TRUST_NEW_USER, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "New User") == 0);
        check("label User", lp_voice_trust_rank_label(LP_TRUST_USER, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "User") == 0);
        check("label Known User", lp_voice_trust_rank_label(LP_TRUST_KNOWN_USER, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "Known User") == 0);
        check("label Trusted User", lp_voice_trust_rank_label(LP_TRUST_TRUSTED_USER, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "Trusted User") == 0);
        check("label Nuisance", lp_voice_trust_rank_label(LP_TRUST_NUISANCE, label, sizeof(label)) == LP_OK &&
              std::strcmp(label, "Nuisance") == 0);
        check("label out-of-range rank -> LP_INVALID_ARGUMENT",
              lp_voice_trust_rank_label(static_cast<LpTrustRank>(99), label, sizeof(label)) == LP_INVALID_ARGUMENT);
        check("label NULL out -> LP_INVALID_ARGUMENT",
              lp_voice_trust_rank_label(LP_TRUST_USER, nullptr, sizeof(label)) == LP_INVALID_ARGUMENT);
        /* The menu header: "<display name> — <rank>", display-only. */
        char header[128];
        char rank_label[32];
        lp_voice_trust_rank_label(lp_voice_trust_rank_for(400, 1, 1, 0),
                                  rank_label, sizeof(rank_label));
        std::snprintf(header, sizeof(header), "%s — %s", "Nyx Vaher", rank_label);
        check("menu header renders 'Nyx Vaher — Trusted User'",
              std::strcmp(header, "Nyx Vaher — Trusted User") == 0);
    }
    check("suggestLocalMute: Nuisance always -> 1",
          lp_voice_suggest_local_mute(LP_TRUST_NUISANCE, 0) == 1);
    check("suggestLocalMute: Visitor in a crowd (10) -> 1",
          lp_voice_suggest_local_mute(LP_TRUST_VISITOR, 10) == 1);
    check("suggestLocalMute: Visitor in a crowd (25) -> 1",
          lp_voice_suggest_local_mute(LP_TRUST_VISITOR, 25) == 1);
    check("suggestLocalMute: Visitor alone (9) -> 0",
          lp_voice_suggest_local_mute(LP_TRUST_VISITOR, 9) == 0);
    check("suggestLocalMute: User in a crowd -> 0",
          lp_voice_suggest_local_mute(LP_TRUST_USER, 25) == 0);
    check("suggestLocalMute: Trusted User in a crowd -> 0",
          lp_voice_suggest_local_mute(LP_TRUST_TRUSTED_USER, 25) == 0);
    check("suggestLocalMute: out-of-range rank -> -1",
          lp_voice_suggest_local_mute(static_cast<LpTrustRank>(99), 25) == -1);

    /* ---- P1-P12: voice-processing settings parse / serialize. ---- */
    {
        char out[256];
        LpVoiceProcessingSettings dflt{1, 1, LP_VOICE_NS_VERY_HIGH};
        check("P1 serialize defaults to the exact v1 bytes",
              lp_voice_processing_serialize(&dflt, out, sizeof(out)) == LP_OK &&
              std::strcmp(out,
                          "# linkpoint-voice-processing-settings v1\n"
                          "echo_cancellation=true\n"
                          "automatic_gain_control=true\n"
                          "noise_suppression_level=4\n") == 0);
        LpVoiceProcessingSettings s;
        check("P2 parse of the default text round-trips",
              lp_voice_processing_parse(out, &s) == LP_OK &&
              s.echo_cancellation == 1 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 4);
        const char* custom =
            "# linkpoint-voice-processing-settings v1\n"
            "echo_cancellation=false\n"
            "automatic_gain_control=0\n"
            "noise_suppression_level=2\n";
        check("P3 parse custom values (false/0/2)",
              lp_voice_processing_parse(custom, &s) == LP_OK &&
              s.echo_cancellation == 0 && s.automatic_gain_control == 0 &&
              s.noise_suppression_level == 2);
        const char* noisy =
            "\n"
            "# a comment line\n"
            "unknown_key=hello\n"
            "echo_cancellation = false \n"
            "noise_suppression_level=1\n"
            "garbage line without an equals sign\n";
        check("P4 comments/blank/unknown keys ignored, spaces trimmed",
              lp_voice_processing_parse(noisy, &s) == LP_OK &&
              s.echo_cancellation == 0 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 1);
        check("P5 ns=9 clamps to 4",
              lp_voice_processing_parse("noise_suppression_level=9\n", &s) == LP_OK &&
              s.noise_suppression_level == 4);
        check("P6 ns=-1 clamps to 0",
              lp_voice_processing_parse("noise_suppression_level=-1\n", &s) == LP_OK &&
              s.noise_suppression_level == 0);
        check("P7 ns=abc keeps the default (4)",
              lp_voice_processing_parse("noise_suppression_level=abc\n", &s) == LP_OK &&
              s.noise_suppression_level == 4 &&
              s.echo_cancellation == 1 && s.automatic_gain_control == 1);
        check("P8 bool=maybe keeps the default (true)",
              lp_voice_processing_parse("echo_cancellation=maybe\n", &s) == LP_OK &&
              s.echo_cancellation == 1);
        check("P9 missing keys fail safe to defaults",
              lp_voice_processing_parse("echo_cancellation=false\n", &s) == LP_OK &&
              s.echo_cancellation == 0 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 4);
        check("P10 empty text parses to defaults",
              lp_voice_processing_parse("", &s) == LP_OK &&
              s.echo_cancellation == 1 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 4);
        check("P11 NULL text parses to defaults",
              lp_voice_processing_parse(nullptr, &s) == LP_OK &&
              s.echo_cancellation == 1 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 4);
        check("P12 NULL out -> LP_INVALID_ARGUMENT",
              lp_voice_processing_parse("echo_cancellation=false\n", nullptr) == LP_INVALID_ARGUMENT);
        LpVoiceProcessingSettings bad{1, 1, 5};
        check("serialize ns=5 -> LP_INVALID_ARGUMENT",
              lp_voice_processing_serialize(&bad, out, sizeof(out)) == LP_INVALID_ARGUMENT);
        check("serialize NULL settings -> LP_INVALID_ARGUMENT",
              lp_voice_processing_serialize(nullptr, out, sizeof(out)) == LP_INVALID_ARGUMENT);
        check("serialize NULL out -> LP_INVALID_ARGUMENT",
              lp_voice_processing_serialize(&dflt, nullptr, sizeof(out)) == LP_INVALID_ARGUMENT);
        char tiny[8];
        check("serialize into a too-small buffer -> LP_INVALID_ARGUMENT",
              lp_voice_processing_serialize(&dflt, tiny, sizeof(tiny)) == LP_INVALID_ARGUMENT);
    }
    {
        /* Stateful settings calls: fail honestly vs the stub. */
        LpVoiceProcessingSettings s;
        check("get_settings returns LP_NOT_LINKED but echoes 1/1/4",
              lp_voice_processing_get_settings(&s) == LP_NOT_LINKED &&
              s.echo_cancellation == 1 && s.automatic_gain_control == 1 &&
              s.noise_suppression_level == 4);
        LpVoiceProcessingSettings upd{0, 1, 2};
        check("update_settings (valid) returns LP_NOT_LINKED",
              lp_voice_processing_update_settings(&upd) == LP_NOT_LINKED);
        LpVoiceProcessingSettings bad{1, 1, 9};
        check("update_settings ns=9 -> LP_INVALID_ARGUMENT (boundary first)",
              lp_voice_processing_update_settings(&bad) == LP_INVALID_ARGUMENT);
        check("update_settings NULL -> LP_INVALID_ARGUMENT",
              lp_voice_processing_update_settings(nullptr) == LP_INVALID_ARGUMENT);
        check("apply returns LP_NOT_LINKED (no engine: U-32's half)",
              lp_voice_processing_apply(&upd) == LP_NOT_LINKED);
    }

    std::printf("u62_voice_moderation_harness: %s (%d failures)\n",
                failures == 0 ? "ALL CHECKS PASSED" : "FAILURES PRESENT",
                failures);
    return failures == 0 ? 0 : 1;
}
