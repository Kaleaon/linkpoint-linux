/*
 * voice_gate_harness — non-Qt check of the linkpoint-base C ABI
 * voice-gate surface (base 5569886f, design §14 / voice).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls lp_voice_availability_from_features against the labelled
 * stub and reports what it returns. Against the stub every call
 * must return LP_VOICE_UNKNOWN — that is the expected result and
 * proves the header, the LpVoiceAvailability enum and the call
 * shape compile, link and run. The stub echoes "no data", never
 * a caller value, so no caller mistakes the stub for the core.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real gate; run it
 * then after a features fetch against the local OpenSim
 * (http://127.0.0.1:9000/), checking the gate rule from
 * VoiceSignalingTest.theGateDefaultsToWebRtcLikeTheViewer:
 *   features_present 0 (null map)            -> Unknown
 *   features_present 1, type "webrtc"        -> WebRtc
 *   features_present 1, type "vivox" (legacy)-> WebRtc
 *   features_present 1, type "" (absent)     -> WebRtc
 *   features_present 1, type NULL            -> WebRtc
 *   features_present 1, type "p2p" (mismatch)-> WebRtc
 * The Pailistia vector is the "" / NULL row: the parcel offered
 * a channel, the region advertised no VoiceServerType — the OLD
 * strict gate refused at the features step; the new gate returns
 * WebRtc and the parcel join proceeds (the join itself stays
 * per-parcel strict — VoiceChannelSession.join is untouched, and
 * there is NO join symbol in this contract, so no harness leg
 * joins a channel).
 *
 * Traps this harness pins (do not "fix" them): the gate NEVER
 * returns Unavailable — Unavailable is only for callers that
 * force voice off / parcel-level refusals, produced by the
 * caller, not by the features gate; "vivox" does NOT select a
 * second stack (official viewer 26.5.1 removed Vivox entirely);
 * a null features map is Unknown, not Unavailable.
 */
#include <cstdint>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static const char* availability_name(LpVoiceAvailability v) {
    switch (v) {
        case LP_VOICE_UNKNOWN: return "Unknown";
        case LP_VOICE_WEBRTC: return "WebRtc";
        case LP_VOICE_UNAVAILABLE: return "Unavailable";
        default: return "?";
    }
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- lp_voice_availability_from_features --------------------- */
    /* Every row below must return LP_VOICE_UNKNOWN against the
     * stub (no data — the base is not linked). The comment on
     * each row states what the real .so must return, so the live
     * leg can check the gate rule from the same binary. */
    struct {
        int32_t present;
        const char* type;
        const char* type_label;
        const char* real_expect;
    } vectors[] = {
        {0, nullptr, "NULL", "Unknown (features never answered)"},
        {0, "webrtc", "\"webrtc\"", "Unknown (absent features dominate)"},
        {1, "webrtc", "\"webrtc\"", "WebRtc"},
        {1, "vivox", "\"vivox\"", "WebRtc (legacy — no second stack)"},
        {1, "", "\"\"", "WebRtc (Pailistia: type absent)"},
        {1, nullptr, "NULL", "WebRtc (no type at all)"},
        {1, "p2p", "\"p2p\"", "WebRtc (mismatch defaults to WebRTC)"},
    };

    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
        LpVoiceAvailability v = lp_voice_availability_from_features(
            vectors[i].present, vectors[i].type);
        std::printf("from_features(present=%d, type=%s): %s "
                    "(expect Unknown vs stub; real .so: %s)\n",
                    vectors[i].present, vectors[i].type_label,
                    availability_name(v), vectors[i].real_expect);
        char name[128];
        std::snprintf(name, sizeof(name),
                      "present=%d type=%s is Unknown vs stub",
                      vectors[i].present, vectors[i].type_label);
        check(name, v == LP_VOICE_UNKNOWN);
    }

    /* The gate never returns Unavailable — not even for "vivox"
     * (there is no second stack to fall back to) and not for a
     * null map (that is Unknown). Against the stub every row
     * above is Unknown, so this is the same fact from the other
     * side: no vector may come back Unavailable. */
    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
        LpVoiceAvailability v = lp_voice_availability_from_features(
            vectors[i].present, vectors[i].type);
        char name[128];
        std::snprintf(name, sizeof(name),
                      "present=%d type=%s is never Unavailable",
                      vectors[i].present, vectors[i].type_label);
        check(name, v != LP_VOICE_UNAVAILABLE);
    }

    std::printf("Voice-gate surface: base_not_linked (stub) — "
                "header/enum/call shape proven, no live gate claimed\n");
    if (failures != 0) {
        std::printf("voice_gate_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("voice_gate_harness: all stub checks passed\n");
    return 0;
}
