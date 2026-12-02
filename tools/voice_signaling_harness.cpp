/*
 * voice_signaling_harness — non-Qt check of the linkpoint-base C ABI
 * Phase 5 voice surface (U-10 signaling + U-62 moderation/processing
 * session half), mirror cycle 69.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls the lp_voice_* / lp_sldata_* surface against the labelled
 * stub and reports what it returns. The pure parts (the parcel
 * veto, the SDP munging, the SLData frame builders / conversions /
 * level curve / inbound parse, the grid STUN defaults) are computed
 * by the stub and their vectors — transcribed from the Android
 * trunk's VoiceSignalingTest (17/17) and VoiceSessionTest (22/22),
 * sessions 270/271, remote af0f1b4a — are checked here. Every
 * stateful call (fetch / parcel info / provision / trickle /
 * logout / join / leave / controls / region lifecycle) must fail
 * honestly as LP_NOT_LINKED; lp_voice_engine_installed is the one
 * exception (LP_OK, 0 — no engine exists here; U-32 is a later
 * chunk).
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; the live
 * legs are specified in docs/VOICE-SIGNALING-PARAMETERS.md. The
 * mandatory join order is a REAL-.so check only (the stub has no
 * engine to order): the trunk's VoiceSessionTest
 * joinLocalConnectsInTheMandatoryOrder asserts the fake-engine
 * call order createDataChannel:SLData, addMicrophoneTrack,
 * createOffer, setLocalDescription, setRemoteDescription — the
 * SLData channel exists BEFORE the offer, the mic track too.
 * Candidates gathered before the answer trickle only after
 * provisioning (candidatesGatheredBeforeTheAnswerTrickleOnly-
 * AfterProvisioning); gathering completion sends the sentinel
 * ALONE (gatheringCompletionSendsTheSentinelAlone) — the two
 * trickle keys never share one request, enforced here by
 * construction (two functions, lp_voice_trickle /
 * lp_voice_trickle_complete). Leave sends the leave frame +
 * the logout POST and is idempotent (leaveSendsLogoutAndIs-
 * Idempotent); the logout 404 is benign.
 *
 * Traps this harness pins (do not "fix" them): the parcel veto
 * is type + channel together (a non-WebRTC type vetoes, an
 * empty channel vetoes, an EMPTY type does not — the Pailistia
 * case opens voice); the gain quirk is x200 on join, x220 from
 * the slider (0.5 -> 100 / 110); the level curve is the
 * viewer's (0.18 + power * 0.005, clamped to [0,1], speaking
 * at level >= 0.3 or VAD); positions are global centimetres
 * computed in double (region origins reach ~256 000 m);
 * headings are unit quaternions scaled by 100; a non-
 * canonical agent-id key in an inbound frame is skipped
 * like any malformed entry; garbage input parses to zero
 * events, never an error; the provision answer's ice_servers
 * configure RECONNECTS, not the peer connection that made
 * the offer; the moderation verbs are lp_moderate_* (cycle
 * 18) — there is no second moderate symbol here.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_contains(const char* haystack, const char* needle) {
    return std::strstr(haystack, needle) != nullptr;
}

static int float_near(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants (VoiceTypes.kt / SdpMunger.kt / SlData.kt) ---- */
    check("LP_VOICE_SERVER_TYPE_WEBRTC is \"webrtc\"",
          std::strcmp(LP_VOICE_SERVER_TYPE_WEBRTC, "webrtc") == 0);
    check("LP_VOICE_CAP_PROVISION is ProvisionVoiceAccountRequest",
          std::strcmp(LP_VOICE_CAP_PROVISION, "ProvisionVoiceAccountRequest") == 0);
    check("LP_VOICE_CAP_PARCEL_INFO is ParcelVoiceInfoRequest",
          std::strcmp(LP_VOICE_CAP_PARCEL_INFO, "ParcelVoiceInfoRequest") == 0);
    check("LP_VOICE_CAP_SIGNALING is VoiceSignalingRequest",
          std::strcmp(LP_VOICE_CAP_SIGNALING, "VoiceSignalingRequest") == 0);
    check("LP_VOICE_SEED_FEATURES_NAME is SimulatorFeatures",
          std::strcmp(LP_VOICE_SEED_FEATURES_NAME, "SimulatorFeatures") == 0);
    check("LP_VOICE_SLDATA_CHANNEL_LABEL is SLData",
          std::strcmp(LP_VOICE_SLDATA_CHANNEL_LABEL, "SLData") == 0);
    check("LP_SL_OPUS_FMTP is the canonical fmtp",
          std::strcmp(LP_SL_OPUS_FMTP,
                      "minptime=10;useinbandfec=1;stereo=1;sprop-stereo=1;"
                      "maxplaybackrate=48000;sprop-maxplaybackrate=48000;"
                      "sprop-maxcapturerate=48000") == 0);
    check("LP_SLDATA_MAX_AUDIO_DIST is 50.0",
          LP_SLDATA_MAX_AUDIO_DIST == 50.0f);
    check("LP_SLDATA_POSITION_UPDATE_INTERVAL_MS is 100",
          LP_SLDATA_POSITION_UPDATE_INTERVAL_MS == 100L);
    check("LP_SLDATA_LEVEL_SCALE is 0.005",
          LP_SLDATA_LEVEL_SCALE == 0.005f);
    check("LP_SLDATA_LEVEL_START_POINT is 0.18",
          LP_SLDATA_LEVEL_START_POINT == 0.18f);
    check("LP_SLDATA_SPEAKING_AUDIO_LEVEL is 0.3",
          LP_SLDATA_SPEAKING_AUDIO_LEVEL == 0.3f);
    check("LP_SLDATA_JOIN_GAIN_SCALE is 200",
          LP_SLDATA_JOIN_GAIN_SCALE == 200);
    check("LP_SLDATA_SET_GAIN_SCALE is 220",
          LP_SLDATA_SET_GAIN_SCALE == 220);
    check("LP_VOICE_TRICKLE_FLUSH_INTERVAL_MS is 150",
          LP_VOICE_TRICKLE_FLUSH_INTERVAL_MS == 150L);
    check("LP_VOICE_MODERATION_CAP_NAME is SpatialVoiceModerationRequest (cycle 18)",
          std::strcmp(LP_VOICE_MODERATION_CAP_NAME, "SpatialVoiceModerationRequest") == 0);

    /* ---- Grid STUN defaults (VoiceSignalingTest.defaultStunServersFollowTheGrid) ---- */
    check("defaultStunServers(\"agni\") count is 3",
          lp_voice_default_stun_count("agni") == 3);
    {
        char url[128];
        check("agni stun1 is stun:stun1.agni.secondlife.io:3478",
              lp_voice_default_stun_server("agni", 0, url, sizeof(url)) == LP_OK &&
              std::strcmp(url, "stun:stun1.agni.secondlife.io:3478") == 0);
        check("agni stun3 is stun:stun3.agni.secondlife.io:3478",
              lp_voice_default_stun_server("agni", 2, url, sizeof(url)) == LP_OK &&
              std::strcmp(url, "stun:stun3.agni.secondlife.io:3478") == 0);
        check("agni index 3 is out of range",
              lp_voice_default_stun_server("agni", 3, url, sizeof(url)) == LP_INVALID_ARGUMENT);
        check("agni index -1 is out of range",
              lp_voice_default_stun_server("agni", -1, url, sizeof(url)) == LP_INVALID_ARGUMENT);
        check("tiny buffer is LP_INVALID_ARGUMENT",
              lp_voice_default_stun_server("agni", 0, url, 8) == LP_INVALID_ARGUMENT);
    }
    check("defaultStunServers(\"aditi\") count is 2",
          lp_voice_default_stun_count("aditi") == 2);
    check("defaultStunServers(NULL) count is 0",
          lp_voice_default_stun_count(nullptr) == 0);
    check("defaultStunServers(\"  \") count is 0",
          lp_voice_default_stun_count("  ") == 0);
    check("defaultStunServers(\"AGNI\") count is 3 (grid lowercased)",
          lp_voice_default_stun_count("AGNI") == 3);
    check("defaultStunServers(\" agni \") count is 3 (grid trimmed)",
          lp_voice_default_stun_count(" agni ") == 3);
    check("defaultStunServer(NULL grid) is LP_INVALID_ARGUMENT",
          lp_voice_default_stun_server(nullptr, 0, nullptr, 0) == LP_INVALID_ARGUMENT);

    /* ---- Parcel veto (VoiceChannelSession.join, local branch) ---- */
    check("parcel veto: webrtc + channel allows",
          lp_voice_parcel_join_allowed("webrtc", 1) == 1);
    check("parcel veto: empty type + channel allows (Pailistia)",
          lp_voice_parcel_join_allowed("", 1) == 1);
    check("parcel veto: vivox + channel refuses",
          lp_voice_parcel_join_allowed("vivox", 1) == 0);
    check("parcel veto: p2p + channel refuses",
          lp_voice_parcel_join_allowed("p2p", 1) == 0);
    check("parcel veto: webrtc + no channel refuses",
          lp_voice_parcel_join_allowed("webrtc", 0) == 0);
    check("parcel veto: empty type + no channel refuses",
          lp_voice_parcel_join_allowed("", 0) == 0);
    check("parcel veto: NULL type is -1",
          lp_voice_parcel_join_allowed(nullptr, 1) == -1);

    /* ---- SDP munging (VoiceSignalingTest.sdpMungeForcesOpusStereo48k) ---- */
    {
        const char* offer =
            "v=0\r\n"
            "o=- 1 1 IN IP4 127.0.0.1\r\n"
            "s=-\r\n"
            "t=0 0\r\n"
            "m=audio 9 UDP/TLS/RTP/SAVPF 111 126\r\n"
            "a=rtpmap:111 opus/48000/1\r\n"
            "a=fmtp:111 minptime=10;useinbandfec=1\r\n"
            "a=rtpmap:126 telephone-event/8000\r\n"
            "m=application 9 DTLS/SCTP 5000\r\n"
            "a=sctp-port:5000";
        char munged[4096];
        check("munge offer returns LP_OK",
              lp_voice_munge_sdp(offer, munged, sizeof(munged)) == LP_OK);
        check("munged offer has rtpmap 111 opus/48000/2",
              str_contains(munged, "a=rtpmap:111 opus/48000/2"));
        {
            char want[512];
            std::snprintf(want, sizeof(want), "a=fmtp:111 %s", LP_SL_OPUS_FMTP);
            check("munged offer has fmtp 111 + SL_OPUS_FMTP",
                  str_contains(munged, want));
        }
        check("munged offer has no opus/48000/1 left",
              !str_contains(munged, "opus/48000/1"));
        check("munged offer keeps the SLData m-line untouched",
              str_contains(munged, "m=application 9 DTLS/SCTP 5000"));
        check("munged offer keeps telephone-event untouched",
              str_contains(munged, "a=rtpmap:126 telephone-event/8000"));
    }
    {
        /* VoiceSignalingTest.sdpMungeAddsFmtpWhenTheOfferOmitsIt */
        const char* offer =
            "v=0\r\n"
            "m=audio 9 UDP/TLS/RTP/SAVPF 111\r\n"
            "a=rtpmap:111 opus/48000\r\n";
        char munged[4096];
        check("munge offer without fmtp returns LP_OK",
              lp_voice_munge_sdp(offer, munged, sizeof(munged)) == LP_OK);
        check("munged offer without fmtp gains rtpmap 111 opus/48000/2",
              str_contains(munged, "a=rtpmap:111 opus/48000/2"));
        {
            char want[512];
            std::snprintf(want, sizeof(want), "a=fmtp:111 %s", LP_SL_OPUS_FMTP);
            check("munged offer without fmtp gains the fmtp line",
                  str_contains(munged, want));
        }
    }
    check("munge NULL sdp is LP_INVALID_ARGUMENT",
          lp_voice_munge_sdp(nullptr, nullptr, 0) == LP_INVALID_ARGUMENT);
    {
        char small[16];
        check("munge into a tiny buffer is LP_INVALID_ARGUMENT",
              lp_voice_munge_sdp("v=0\r\nm=audio 9 UDP/TLS/RTP/SAVPF 111\r\na=rtpmap:111 opus/48000\r\n",
                                 small, sizeof(small)) == LP_INVALID_ARGUMENT);
    }

    /* ---- SLData frames (VoiceSignalingTest.slDataFramesHaveTheWireShapes) ---- */
    {
        char frame[1024];
        check("joinFrame(true) is {\"j\":{\"p\":true}}",
              lp_sldata_join_frame(1, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"j\":{\"p\":true}}") == 0);
        check("joinFrame(false) is {\"j\":{\"p\":false}}",
              lp_sldata_join_frame(0, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"j\":{\"p\":false}}") == 0);
        check("leaveFrame() is {\"l\":true}",
              lp_sldata_leave_frame(frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"l\":true}") == 0);
        check("pingFrame() is {\"ping\":true}",
              lp_sldata_ping_frame(frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"ping\":true}") == 0);
        /* UUID(1, 2) in the Android test. */
        const char* id12 = "00000000-0000-0001-0000-000000000002";
        check("muteFrame(id, true) is {\"m\":{\"id\":true}}",
              lp_sldata_mute_frame(id12, 1, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"m\":{\"00000000-0000-0001-0000-000000000002\":true}}") == 0);
        check("muteFrame(id, false) is {\"m\":{\"id\":false}}",
              lp_sldata_mute_frame(id12, 0, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"m\":{\"00000000-0000-0001-0000-000000000002\":false}}") == 0);
        /* The viewer's gain quirk: x200 on join, x220 from the slider. */
        check("gainFrame(id, 0.5, join) is 100",
              lp_sldata_gain_frame(id12, 0.5f, 1, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"ug\":{\"00000000-0000-0001-0000-000000000002\":100}}") == 0);
        check("gainFrame(id, 0.5, slider) is 110",
              lp_sldata_gain_frame(id12, 0.5f, 0, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame, "{\"ug\":{\"00000000-0000-0001-0000-000000000002\":110}}") == 0);
        check("muteFrame(NULL id) is LP_INVALID_ARGUMENT",
              lp_sldata_mute_frame(nullptr, 1, frame, sizeof(frame)) == LP_INVALID_ARGUMENT);
        check("gainFrame(NaN volume) is LP_INVALID_ARGUMENT",
              lp_sldata_gain_frame(id12, std::nanf(""), 0, frame, sizeof(frame)) == LP_INVALID_ARGUMENT);
        check("joinFrame into a tiny buffer is LP_INVALID_ARGUMENT",
              lp_sldata_join_frame(1, frame, 4) == LP_INVALID_ARGUMENT);
    }
    {
        /* GlobalPos.fromLocal(256000.0, 256256.0, (10.5, 20.25, 30))
         * == (25601050, 25627625, 3000); the spatial frame is the
         * exact wire shape from the Android test. */
        int32_t pos[3];
        check("GlobalPos.fromLocal is (25601050, 25627625, 3000)",
              lp_sldata_global_pos(256000.0, 256256.0, 10.5f, 20.25f, 30.0f, pos) == LP_OK &&
              pos[0] == 25601050 && pos[1] == 25627625 && pos[2] == 3000);
        int32_t heading[4];
        const float q_identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        const float q_half[4] = {0.5f, 0.0f, 0.0f, 0.5f};
        check("Heading.fromQuaternion((0,0,0,1)) is (0,0,0,100)",
              lp_sldata_heading(q_identity, heading) == LP_OK &&
              heading[0] == 0 && heading[1] == 0 && heading[2] == 0 && heading[3] == 100);
        check("Heading.fromQuaternion((0.5,0,0,0.5)) is (50,0,0,50)",
              lp_sldata_heading(q_half, heading) == LP_OK &&
              heading[0] == 50 && heading[1] == 0 && heading[2] == 0 && heading[3] == 50);
        check("GlobalPos NULL out is LP_INVALID_ARGUMENT",
              lp_sldata_global_pos(256000.0, 256256.0, 10.5f, 20.25f, 30.0f, nullptr) == LP_INVALID_ARGUMENT);
        check("Heading NULL out is LP_INVALID_ARGUMENT",
              lp_sldata_heading(q_identity, nullptr) == LP_INVALID_ARGUMENT);
        char frame[1024];
        const int32_t sp[3] = {25601050, 25627625, 3000};
        const int32_t sh[4] = {0, 0, 0, 100};
        check("spatialFrame is the exact wire shape",
              lp_sldata_spatial_frame(sp, sh, sp, sh, frame, sizeof(frame)) == LP_OK &&
              std::strcmp(frame,
                          "{\"sp\":{\"x\":25601050,\"y\":25627625,\"z\":3000},"
                          "\"sh\":{\"x\":0,\"y\":0,\"z\":0,\"w\":100},"
                          "\"lp\":{\"x\":25601050,\"y\":25627625,\"z\":3000},"
                          "\"lh\":{\"x\":0,\"y\":0,\"z\":0,\"w\":100}}") == 0);
        check("spatialFrame NULL array is LP_INVALID_ARGUMENT",
              lp_sldata_spatial_frame(nullptr, sh, sp, sh, frame, sizeof(frame)) == LP_INVALID_ARGUMENT);
    }

    /* ---- Level curve (SlData.computeLevel / isSpeaking) ---- */
    check("computeLevel(40, VAD) is 0.38 (0.18 + 40 * 0.005)",
          float_near(lp_sldata_compute_level(40.0f, 1), 0.38f, 0.001f));
    check("computeLevel(0, no VAD) is 0",
          lp_sldata_compute_level(0.0f, 0) == 0.0f);
    check("computeLevel(-5, no VAD) is 0",
          lp_sldata_compute_level(-5.0f, 0) == 0.0f);
    check("computeLevel(0, VAD) is 0.18",
          float_near(lp_sldata_compute_level(0.0f, 1), 0.18f, 0.001f));
    check("computeLevel(200, VAD) clamps to 1.0",
          lp_sldata_compute_level(200.0f, 1) == 1.0f);
    check("computeLevel(NaN) is 0",
          lp_sldata_compute_level(std::nanf(""), 1) == 0.0f);
    check("isSpeaking(0.38, VAD) is 1",
          lp_sldata_is_speaking(0.38f, 1) == 1);
    check("isSpeaking(0.29, no VAD) is 0",
          lp_sldata_is_speaking(0.29f, 0) == 0);
    check("isSpeaking(0.3, no VAD) is 1",
          lp_sldata_is_speaking(0.3f, 0) == 1);
    check("isSpeaking(0, no VAD) is 0",
          lp_sldata_is_speaking(0.0f, 0) == 0);

    /* ---- Inbound parse (VoiceSignalingTest.slDataInboundParsesPeersLevelsAndModeration) ---- */
    {
        /* UUID(3, 4) in the Android test. */
        const char* peer = "00000000-0000-0003-0000-000000000004";
        LpSlDataInboundEvent events[8];
        size_t count = 0;
        char msg[512];
        std::snprintf(msg, sizeof(msg), "{\"%s\":{\"j\":{\"p\":true}}}", peer);
        check("parse join frame returns LP_OK with 1 event",
              lp_sldata_parse_inbound(msg, events, 8, &count) == LP_OK && count == 1);
        check("join event is PEER_JOINED, primary, the peer id",
              count == 1 && events[0].kind == LP_SLDATA_PEER_JOINED &&
              events[0].primary == 1 &&
              std::strcmp(events[0].agent_id, peer) == 0);
        std::snprintf(msg, sizeof(msg), "{\"%s\":{\"p\":40.0,\"V\":true}}", peer);
        check("parse level frame returns 1 event",
              lp_sldata_parse_inbound(msg, events, 8, &count) == LP_OK && count == 1);
        check("level event is PEER_LEVEL 0.38 speaking",
              count == 1 && events[0].kind == LP_SLDATA_PEER_LEVEL &&
              float_near(events[0].level, 0.38f, 0.001f) && events[0].speaking == 1);
        std::snprintf(msg, sizeof(msg), "{\"%s\":{\"l\":true}}", peer);
        check("parse leave frame is PEER_LEFT",
              lp_sldata_parse_inbound(msg, events, 8, &count) == LP_OK && count == 1 &&
              events[0].kind == LP_SLDATA_PEER_LEFT &&
              std::strcmp(events[0].agent_id, peer) == 0);
        std::snprintf(msg, sizeof(msg), "{\"m\":{\"%s\":true},\"ug\":{\"%s\":150}}", peer, peer);
        check("parse m/ug frame returns 2 events",
              lp_sldata_parse_inbound(msg, events, 8, &count) == LP_OK && count == 2);
        check("m/ug events are MODERATOR_MUTE true + MODERATOR_GAIN 150",
              count == 2 &&
              events[0].kind == LP_SLDATA_MODERATOR_MUTE && events[0].muted == 1 &&
              events[1].kind == LP_SLDATA_MODERATOR_GAIN && events[1].gain == 150);
        std::snprintf(msg, sizeof(msg), "{\"%s\":{\"p\":0.0,\"V\":false}}", peer);
        check("silence parses to a PEER_LEVEL that is not speaking",
              lp_sldata_parse_inbound(msg, events, 8, &count) == LP_OK && count == 1 &&
              events[0].kind == LP_SLDATA_PEER_LEVEL && events[0].speaking == 0 &&
              events[0].level == 0.0f);
        check("garbage input parses to 0 events, never an error",
              lp_sldata_parse_inbound("not json", events, 8, &count) == LP_OK && count == 0);
        check("unknown key parses to 0 events",
              lp_sldata_parse_inbound("{\"unknown\":{}}", events, 8, &count) == LP_OK && count == 0);
        check("non-canonical key is skipped like any malformed entry",
              lp_sldata_parse_inbound("{\"NOT-A-UUID\":{\"j\":{\"p\":true}}}", events, 8, &count) == LP_OK &&
              count == 0);
        check("uppercase UUID key is skipped (canonical is lowercase)",
              lp_sldata_parse_inbound("{\"00000000-0000-0003-0000-00000000000A\":{\"j\":{\"p\":true}}}",
                                     events, 8, &count) == LP_OK && count == 0);
        check("empty object parses to 0 events",
              lp_sldata_parse_inbound("{}", events, 8, &count) == LP_OK && count == 0);
        check("capacity too small is LP_INVALID_ARGUMENT",
              lp_sldata_parse_inbound(msg, events, 0, &count) == LP_INVALID_ARGUMENT);
        check("NULL text is LP_INVALID_ARGUMENT",
              lp_sldata_parse_inbound(nullptr, events, 8, &count) == LP_INVALID_ARGUMENT);
    }

    /* ---- Stateful calls: every one fails honestly vs the stub ---- */
    {
        char buf[256];
        LpParcelVoiceInfo info;
        LpProvisionAnswer answer;
        LpVoiceSessionState state;
        LpVoiceCandidate cands[1];
        std::strncpy(cands[0].candidate, "candidate:1", sizeof(cands[0].candidate) - 1);
        cands[0].candidate[sizeof(cands[0].candidate) - 1] = '\0';
        std::strncpy(cands[0].sdp_mid, "0", sizeof(cands[0].sdp_mid) - 1);
        cands[0].sdp_mid[sizeof(cands[0].sdp_mid) - 1] = '\0';
        cands[0].sdp_mline_index = 0;
        const int32_t sp[3] = {0, 0, 0};
        const int32_t sh[4] = {0, 0, 0, 100};
        int32_t flag = -1;

        check("fetch_features returns LP_NOT_LINKED vs stub",
              lp_voice_fetch_features("https://sim/seed", buf, sizeof(buf)) == LP_NOT_LINKED);
        check("fetch_features echoes empty type (no data)",
              buf[0] == '\0');
        check("fetch_features NULL seed is LP_INVALID_ARGUMENT",
              lp_voice_fetch_features(nullptr, buf, sizeof(buf)) == LP_INVALID_ARGUMENT);
        check("parcel_voice_info returns LP_NOT_LINKED vs stub",
              lp_voice_parcel_voice_info("https://sim/parcel", &info) == LP_NOT_LINKED);
        check("parcel_voice_info echoes zeroed defaults",
              info.parcel_local_id == 0 && info.channel_uri[0] == '\0');
        check("parcel_voice_info NULL cap is LP_INVALID_ARGUMENT",
              lp_voice_parcel_voice_info(nullptr, &info) == LP_INVALID_ARGUMENT);
        check("provision returns LP_NOT_LINKED vs stub",
              lp_voice_provision("https://sim/provision", "local", -1, nullptr, nullptr,
                                 "OFFER-SDP", &answer) == LP_NOT_LINKED);
        check("provision echoes empty viewer_session / answer",
              answer.viewer_session[0] == '\0' && answer.answer_sdp[0] == '\0' &&
              answer.ice_server_count == 0);
        check("provision unknown channel_type is LP_INVALID_ARGUMENT",
              lp_voice_provision("https://sim/provision", "bogus", -1, nullptr, nullptr,
                                 "OFFER", &answer) == LP_INVALID_ARGUMENT);
        check("provision NULL offer is LP_INVALID_ARGUMENT",
              lp_voice_provision("https://sim/provision", "local", -1, nullptr, nullptr,
                                 nullptr, &answer) == LP_INVALID_ARGUMENT);
        check("trickle returns LP_NOT_LINKED vs stub",
              lp_voice_trickle("https://sim/sig", "vs-1", cands, 1) == LP_NOT_LINKED);
        check("trickle empty batch is LP_INVALID_ARGUMENT (nothing legal to send)",
              lp_voice_trickle("https://sim/sig", "vs-1", nullptr, 0) == LP_INVALID_ARGUMENT);
        check("trickle_complete returns LP_NOT_LINKED vs stub",
              lp_voice_trickle_complete("https://sim/sig", "vs-1") == LP_NOT_LINKED);
        check("logout returns LP_NOT_LINKED vs stub",
              lp_voice_logout("https://sim/provision", "vs-1") == LP_NOT_LINKED);
        check("voice_state returns LP_NOT_LINKED vs stub",
              lp_voice_state(&state) == LP_NOT_LINKED);
        check("voice_state echoes IDLE (no session)",
              state == LP_VOICE_SESSION_IDLE);
        check("voice_failure returns LP_NOT_LINKED vs stub",
              lp_voice_failure(buf, sizeof(buf)) == LP_NOT_LINKED);
        check("voice_failure echoes empty (no failure recorded)",
              buf[0] == '\0');
        check("join_local returns LP_NOT_LINKED vs stub (no engine installed)",
              lp_voice_join_local(-1, 1) == LP_NOT_LINKED);
        check("join_local parcel id -2 is LP_INVALID_ARGUMENT",
              lp_voice_join_local(-2, 1) == LP_INVALID_ARGUMENT);
        check("join_multiagent returns LP_NOT_LINKED vs stub",
              lp_voice_join_multiagent("channel", "credentials") == LP_NOT_LINKED);
        check("join_multiagent NULL channel is LP_INVALID_ARGUMENT",
              lp_voice_join_multiagent(nullptr, "credentials") == LP_INVALID_ARGUMENT);
        check("leave returns LP_NOT_LINKED vs stub (no session to leave)",
              lp_voice_leave() == LP_NOT_LINKED);
        check("set_primary returns LP_NOT_LINKED vs stub",
              lp_voice_set_primary(1) == LP_NOT_LINKED);
        check("set_microphone_muted returns LP_NOT_LINKED vs stub",
              lp_voice_set_microphone_muted(1) == LP_NOT_LINKED);
        check("set_peer_muted returns LP_NOT_LINKED vs stub",
              lp_voice_set_peer_muted("00000000-0000-0003-0000-000000000004", 1) == LP_NOT_LINKED);
        check("set_peer_muted NULL id is LP_INVALID_ARGUMENT",
              lp_voice_set_peer_muted(nullptr, 1) == LP_INVALID_ARGUMENT);
        check("set_peer_volume returns LP_NOT_LINKED vs stub",
              lp_voice_set_peer_volume("00000000-0000-0003-0000-000000000004", 0.5f, 0) == LP_NOT_LINKED);
        check("set_peer_volume NaN is LP_INVALID_ARGUMENT",
              lp_voice_set_peer_volume("00000000-0000-0003-0000-000000000004", std::nanf(""), 0) == LP_INVALID_ARGUMENT);
        check("update_spatial returns LP_NOT_LINKED vs stub",
              lp_voice_update_spatial(sp, sh, sp, sh) == LP_NOT_LINKED);
        check("update_spatial NULL array is LP_INVALID_ARGUMENT",
              lp_voice_update_spatial(nullptr, sh, sp, sh) == LP_INVALID_ARGUMENT);
        check("refresh_parcel_voice returns LP_NOT_LINKED vs stub",
              lp_voice_refresh_parcel_voice(&info) == LP_NOT_LINKED);
        check("parcel_voice returns LP_NOT_LINKED vs stub",
              lp_voice_parcel_voice(&info) == LP_NOT_LINKED);
        check("is_spatial_channel returns LP_NOT_LINKED vs stub",
              lp_voice_is_spatial_channel(&flag) == LP_NOT_LINKED);
        check("is_spatial_channel echoes 0 (no session)",
              flag == 0);
        check("engine_installed returns LP_OK with 0 (no engine here)",
              lp_voice_engine_installed(&flag) == LP_OK && flag == 0);
        check("engine_installed NULL out is LP_INVALID_ARGUMENT",
              lp_voice_engine_installed(nullptr) == LP_INVALID_ARGUMENT);
        check("on_region_entered returns LP_NOT_LINKED vs stub",
              lp_voice_on_region_entered("https://sim/seed") == LP_NOT_LINKED);
        check("on_region_entered NULL seed is LP_INVALID_ARGUMENT",
              lp_voice_on_region_entered(nullptr) == LP_INVALID_ARGUMENT);
        check("on_disconnected returns LP_NOT_LINKED vs stub",
              lp_voice_on_disconnected() == LP_NOT_LINKED);
        check("set_local_agent_id returns LP_NOT_LINKED vs stub",
              lp_voice_set_local_agent_id("00000000-0000-0003-0000-000000000004") == LP_NOT_LINKED);
        check("set_grid_key returns LP_NOT_LINKED vs stub",
              lp_voice_set_grid_key("agni") == LP_NOT_LINKED);
        check("set_grid_key NULL is LP_INVALID_ARGUMENT",
              lp_voice_set_grid_key(nullptr) == LP_INVALID_ARGUMENT);
    }

    std::printf("Voice-signaling surface: base_not_linked (stub) — "
                "header/structs/call shapes proven, no live signaling claimed\n");
    if (failures != 0) {
        std::printf("voice_signaling_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("voice_signaling_harness: all stub checks passed\n");
    return 0;
}
