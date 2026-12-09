/*
 * c354_notecard_locomotion_harness — non-Qt check of the mirror-cycle-354
 * D261 follow-ups contract (Dec 9, 2026: Kaleaon/Linkpoint-Android remote
 * commit a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1a; remote Android main d7557524, v2.0.0.106
 * "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins, all read at the pinned rev (git show / git grep at
 * a60b1d1c — the local Android tree HEAD 3616dcf is NOT on that line):
 *  - NotecardEncoder (PresenceAndAo.kt:433-454, blob 983ef37b, 454 lines):
 *    encodeLindenTextV2 normalizes \r\n and \r -> \n, takes UTF-8 bytes,
 *    wraps in the `Linden text version 2` envelope; ZERO call sites in
 *    a60b1d1c. The pure encode + the inventory NotecardParser.extract-
 *    BodyText decode side are computed FOR REAL by the stub.
 *  - The locomotion feed (ViewerSession.kt, blob f43ea556, 6,022 lines):
 *    setMovement :5912-5955 publishes _locomotion; followOwnAvatar
 *    :5965-5990 owns isSeated from scene parenting with the pending-sit
 *    latch (SIT_TRANSITION_GRACE_MS 3000, STAND_UP_LATCH_MS 600);
 *    runActive = (fast || alwaysRun) && (forward != 0 || strafe != 0)
 *    :5936; isGroundSitting = (f and SIT_ON_GROUND) != 0L :5948,
 *    SIT_ON_GROUND = 0x20000L.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - The envelope is byte-exact: header lines, "Text length <UTF-8
 *    BYTE count>", footer "\n}\n". Text length is bytes, not chars.
 *  - The twin encoders differ ONLY on CR input (D-C354-2): the pinned
 *    PresenceAndAo encoder normalizes \r\n and \r -> \n at encode;
 *    inventory NotecardParser.encodeLindenNotecard does not, and the
 *    decode side collapses \r\n -> \n only — a bare \r survives a
 *    Parser-encoded asset through extract.
 *  - Extract tolerance (D-C354-4): BOM skip, leading horizontal
 *    whitespace, no-header -> whole input cleaned, outer Text length
 *    at brace depth <= 1 only, length clamped to available bytes,
 *    trailing NULs stripped, \r\n -> \n. Never an error on shape.
 *  - Feed rules: runActive needs movement (turn-only never runs);
 *    ground-sit reads the 0x20000 bit only; feed_build fills the
 *    snapshot exactly as setMovement publishes it; the sit latch
 *    resolves on parented-match or on the 3000 ms timeout, and the
 *    stand-up latch resets to 0 only on a parented==pending==false
 *    match — never on a timeout.
 *  - ZERO counted session verbs in this section (D-C354-3): the upload
 *    verbs (saveNotecardText / ViewerAsset load) are standing base
 *    gaps and are NOT declared; lp_d261_ao_send (cycle 339) is the
 *    existing AO send.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Encode into a fixed buffer; returns the status and, on success,
 * the envelope as a std::string. */
static LpStatus encode_to(const char* text, std::string& out) {
    char buf[8192];
    size_t written = 0;
    const LpStatus rc = lp_notecard_encode_linden_v2(text, buf,
                                                     sizeof(buf),
                                                     &written);
    if (rc == LP_OK) out.assign(buf, written);
    return rc;
}

static LpStatus extract_to(const char* asset, size_t asset_len,
                           std::string& out) {
    char buf[8192];
    size_t written = 0;
    const LpStatus rc = lp_notecard_extract_linden_v2(asset,
                                                      asset_len,
                                                      buf, sizeof(buf),
                                                      &written);
    if (rc == LP_OK) out.assign(buf, written);
    return rc;
}

static LpD261AoLocomotion build_loco(int32_t fwd, int32_t strafe,
                                     int32_t up, int32_t turn,
                                     int32_t fly, int32_t fast,
                                     int32_t always_run,
                                     int32_t seated,
                                     int64_t flags) {
    LpD261AoLocomotion l;
    std::memset(&l, 0, sizeof(l));
    lp_d261_ao_feed_build(fwd, strafe, up, turn, fly, fast,
                          always_run, seated, flags, &l);
    return l;
}

int main() {
    std::printf("c354 notecard + locomotion feed\n");

    /* ---- A. encodeLindenTextV2: exact envelope bytes ---- */
    std::string env;
    check("encode empty text is the exact envelope",
          encode_to("", env) == LP_OK &&
          env == "Linden text version 2\n{\n"
                 "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
                 "Text length 0\n\n}\n");
    check("encode 'hello' is the exact envelope",
          encode_to("hello", env) == LP_OK &&
          env == "Linden text version 2\n{\n"
                 "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
                 "Text length 5\nhello\n}\n");
    check("encode CRLF normalizes to LF (length 3)",
          encode_to("a\r\nb", env) == LP_OK &&
          env == "Linden text version 2\n{\n"
                 "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
                 "Text length 3\na\nb\n}\n");
    check("encode CR-only normalizes to LF",
          encode_to("a\rb\rc", env) == LP_OK &&
          env.find("Text length 5\na\nb\nc\n}\n") !=
              std::string::npos);
    check("encode mixed CR/CRLF/LF normalizes all",
          encode_to("a\r\nb\rc\nd", env) == LP_OK &&
          env.find("Text length 7\na\nb\nc\nd\n}\n") !=
              std::string::npos);
    check("encode 'e-acute' counts BYTES: Text length 2",
          encode_to("\xC3\xA9", env) == LP_OK &&
          env.find("Text length 2\n\xC3\xA9\n}\n") !=
              std::string::npos);
    check("encode multi-byte text counts bytes (13)",
          encode_to("caf\xC3\xA9 \xE2\x80\x94 \xE2\x9C\xA8",
                    env) == LP_OK &&
          env == "Linden text version 2\n{\n"
                 "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
                 "Text length 13\ncaf\xC3\xA9 \xE2\x80\x94 "
                 "\xE2\x9C\xA8\n}\n");
    check("encode CRLF inside multi-byte text keeps bytes intact",
          encode_to("caf\xC3\xA9\r\n\xE2\x9C\xA8", env) == LP_OK &&
          env.find("Text length 9\ncaf\xC3\xA9\n\xE2\x9C\xA8\n}\n") !=
              std::string::npos);
    {
        char buf[8192];
        size_t written = 0;
        check("encode NULL text is LP_INVALID_ARGUMENT",
              lp_notecard_encode_linden_v2(nullptr, buf,
                                           sizeof(buf),
                                           &written) ==
                  LP_INVALID_ARGUMENT);
        check("encode NULL out is LP_INVALID_ARGUMENT",
              lp_notecard_encode_linden_v2("x", nullptr,
                                           sizeof(buf),
                                           &written) ==
                  LP_INVALID_ARGUMENT);
        check("encode zero out_len is LP_INVALID_ARGUMENT",
              lp_notecard_encode_linden_v2("x", buf, 0,
                                           &written) ==
                  LP_INVALID_ARGUMENT);
        check("encode NULL written_out is LP_INVALID_ARGUMENT",
              lp_notecard_encode_linden_v2("x", buf, sizeof(buf),
                                           nullptr) ==
                  LP_INVALID_ARGUMENT);
        /* "hello" needs 84 envelope bytes + NUL. */
        char tiny[10];
        size_t need = 0;
        check("encode too-small buffer is LP_INVALID_ARGUMENT "
              "and reports the required size",
              lp_notecard_encode_linden_v2("hello", tiny,
                                           sizeof(tiny),
                                           &need) ==
                  LP_INVALID_ARGUMENT &&
              need == 84);
        char exact[85];
        size_t wrote = 0;
        check("encode exact-size buffer succeeds and reports "
              "84 bytes",
              lp_notecard_encode_linden_v2("hello", exact,
                                           sizeof(exact),
                                           &wrote) == LP_OK &&
              wrote == 84 && exact[84] == '\0');
    }

    /* ---- B. extractBodyText: decode + tolerance ---- */
    {
        /* The Android PresenceAndAoTest vector, verbatim. */
        const char* body =
            "Welcome to Linkpoint!\nLine 2 \xE2\x80\x94 caf\xC3\xA9 "
            "& 3D worlds \xE2\x9C\xA8\n"
            "secondlife://Ahern/128/128/25";
        std::string encoded, decoded;
        check("android test vector encodes then extracts "
              "round-trip",
              encode_to(body, encoded) == LP_OK &&
              extract_to(encoded.data(), encoded.size(),
                         decoded) == LP_OK &&
              decoded == body);
    }
    check("extract of CRLF-encoded asset returns LF text",
          encode_to("a\r\nb", env) == LP_OK &&
          extract_to(env.data(), env.size(), env) == LP_OK &&
          env == "a\nb");
    check("extract of raw text without a header returns it "
          "cleaned",
          extract_to("plain\r\ntext", 11, env) == LP_OK &&
          env == "plain\ntext");
    check("extract of empty asset is empty (LP_OK)",
          extract_to("", 0, env) == LP_OK && env.empty());
    check("extract skips a UTF-8 BOM before the header",
          encode_to("bom body", env) == LP_OK &&
          extract_to(std::string("\xEF\xBB\xBF" + env).data(),
                     3 + env.size(), env) == LP_OK &&
          env == "bom body");
    check("extract skips leading spaces/tabs before the header",
          encode_to("ws body", env) == LP_OK &&
          extract_to(std::string("  \t" + env).data(),
                     3 + env.size(), env) == LP_OK &&
          env == "ws body");
    {
        const std::string clamp_asset =
            "Linden text version 2\n{\n"
            "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
            "Text length 99\nshort";
        check("extract clamps Text length to the bytes "
              "available",
              extract_to(clamp_asset.data(), clamp_asset.size(),
                         env) == LP_OK &&
              env == "short");
    }
    {
        /* Trailing NULs are part of the input bytes here. */
        std::string nul_asset =
            "Linden text version 2\n{\n"
            "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
            "Text length 7\nbody";
        nul_asset.append("\0\0\0", 3);
        check("extract strips trailing NUL terminators",
              extract_to(nul_asset.data(), nul_asset.size(),
                         env) == LP_OK &&
              env == "body");
    }
    {
        const std::string depth_asset =
            "Linden text version 2\n{\n"
            "LLEmbeddedItems version 1\n{\ncount 0\n"
            "Text length 99\n}\nText length 5\nhello\n}\n";
        check("extract ignores a Text length line at brace "
              "depth 2",
              extract_to(depth_asset.data(), depth_asset.size(),
                         env) == LP_OK &&
              env == "hello");
    }
    {
        const std::string no_length_asset =
            "Linden text version 2\n{\nno length here\n";
        check("extract with a header but no Text length "
              "returns the whole input cleaned",
              extract_to(no_length_asset.data(),
                         no_length_asset.size(), env) == LP_OK &&
              env == "Linden text version 2\n{\nno length here\n");
    }
    {
        const std::string bare_cr_asset =
            "Linden text version 2\n{\n"
            "LLEmbeddedItems version 1\n{\ncount 0\n}\n"
            "Text length 3\na\rb\n}\n";
        check("extract of a Parser-encoded asset keeps a bare "
              "CR (D-C354-2)",
              extract_to(bare_cr_asset.data(),
                         bare_cr_asset.size(), env) == LP_OK &&
              env == "a\rb");
    }
    {
        char buf[8192];
        size_t written = 0;
        const char* asset = "Linden text version 2\n";
        check("extract NULL asset with len>0 is "
              "LP_INVALID_ARGUMENT",
              lp_notecard_extract_linden_v2(nullptr, 5, buf,
                                            sizeof(buf),
                                            &written) ==
                  LP_INVALID_ARGUMENT);
        check("extract NULL out is LP_INVALID_ARGUMENT",
              lp_notecard_extract_linden_v2(asset, 22, nullptr,
                                            sizeof(buf),
                                            &written) ==
                  LP_INVALID_ARGUMENT);
        check("extract zero out_len is LP_INVALID_ARGUMENT",
              lp_notecard_extract_linden_v2(asset, 22, buf, 0,
                                            &written) ==
                  LP_INVALID_ARGUMENT);
        char tiny[4];
        size_t need = 0;
        check("extract too-small buffer is LP_INVALID_ARGUMENT "
              "and reports the required size",
              lp_notecard_extract_linden_v2("raw text", 8, tiny,
                                            sizeof(tiny),
                                            &need) ==
                  LP_INVALID_ARGUMENT &&
              need == 8);
    }

    /* ---- C. feed_is_running: the runActive truth table ---- */
    check("runActive: fast + moving = 1",
          lp_d261_ao_feed_is_running(1, 0, 1, 0) == 1);
    check("runActive: alwaysRun + strafe = 1",
          lp_d261_ao_feed_is_running(0, 1, 0, 1) == 1);
    check("runActive: fast but standing still = 0",
          lp_d261_ao_feed_is_running(1, 0, 0, 0) == 0);
    check("runActive: neither fast nor alwaysRun = 0",
          lp_d261_ao_feed_is_running(0, 0, 1, 0) == 0);
    check("runActive: alwaysRun but standing still = 0",
          lp_d261_ao_feed_is_running(0, 1, 0, 0) == 0);
    check("runActive: backward counts as moving",
          lp_d261_ao_feed_is_running(1, 0, -1, 0) == 1);
    check("runActive: turn-only input never runs",
          lp_d261_ao_feed_is_running(1, 0, 0, 0) == 0 &&
          lp_d261_ao_feed_is_running(1, 1, 0, 0) == 0);
    check("runActive: nonzero inputs count as true",
          lp_d261_ao_feed_is_running(2, 0, 0, -1) == 1);

    /* ---- D. feed_is_ground_sitting: the 0x20000 bit ---- */
    check("ground-sit: zero flags = 0",
          lp_d261_ao_feed_is_ground_sitting(0) == 0);
    check("ground-sit: SIT_ON_GROUND bit = 1",
          lp_d261_ao_feed_is_ground_sitting(
              LP_AGENT_CONTROL_SIT_ON_GROUND) == 1);
    check("ground-sit: bit set among others = 1",
          lp_d261_ao_feed_is_ground_sitting(
              LP_AGENT_CONTROL_SIT_ON_GROUND | 0x1L) == 1);
    check("ground-sit: neighbouring bit alone = 0",
          lp_d261_ao_feed_is_ground_sitting(0x10000L) == 0);

    /* ---- E. feed_build + detectSlot integration ---- */
    {
        LpD261AoLocomotion l =
            build_loco(1, 0, 0, 0, 0, 1, 0, 0, 0);
        check("feed_build forward fast fills the snapshot",
              l.forward == 1 && l.strafe == 0 && l.up == 0 &&
              l.turn == 0 && l.is_flying == 0 &&
              l.is_running == 1 && l.is_seated == 0 &&
              l.is_ground_sitting == 0);
        check("feed_build fast + forward detects RUN",
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_RUN);
        l = build_loco(1, 0, 0, 0, 0, 0, 0, 0, 0);
        check("feed_build walk (no fast, no alwaysRun) "
              "detects WALK",
              l.is_running == 0 &&
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_WALK);
        l = build_loco(0, -1, 0, 0, 0, 0, 1, 0, 0);
        check("feed_build alwaysRun strafe detects RUN",
              l.is_running == 1 &&
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_RUN);
        l = build_loco(0, 0, 1, 0, 1, 1, 0, 0, 0);
        check("feed_build flying + up detects FLY_UP",
              l.is_flying == 1 &&
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_FLY_UP);
        l = build_loco(0, 0, 0, 0, 1, 0, 0, 0, 0);
        check("feed_build flying still detects HOVER",
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_HOVER);
        l = build_loco(1, 0, 0, 0, 0, 1, 0, 1, 0);
        check("feed_build seated beats movement (SIT)",
              l.is_seated == 1 &&
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_SIT);
        l = build_loco(0, 0, 0, 0, 0, 0, 0, 0,
                       LP_AGENT_CONTROL_SIT_ON_GROUND);
        check("feed_build SIT_ON_GROUND detects GROUND_SIT",
              l.is_ground_sitting == 1 &&
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_GROUND_SIT);
        l = build_loco(0, 0, 0, -1, 0, 0, 0, 0, 0);
        check("feed_build turn-only detects TURN_RIGHT",
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_TURN_RIGHT);
        l = build_loco(0, 0, -1, 0, 0, 0, 0, 0, 0);
        check("feed_build up<0 on the ground detects CROUCH",
              lp_d261_ao_detect_slot(&l) ==
                  LP_D261_AO_SLOT_CROUCH);
        LpD261AoLocomotion* null_loco = nullptr;
        check("feed_build NULL out is LP_INVALID_ARGUMENT",
              lp_d261_ao_feed_build(1, 0, 0, 0, 0, 1, 0, 0, 0,
                                    null_loco) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- F. sit latch: followOwnAvatar, tick by tick ---- */
    {
        LpD261AoSitLatch latch;
        int32_t seated = -1;
        check("latch init: no pending, clocks zero",
              lp_d261_ao_sit_latch_init(&latch) == LP_OK &&
              latch.pending == -1 &&
              latch.pending_until_ms == 0 &&
              latch.stand_up_latch_until_ms == 0);
        check("latch request_sit: pending=1, until=now+3000, "
              "stand latch 0",
              lp_d261_ao_sit_latch_request_sit(&latch, 1000) ==
                      LP_OK &&
              latch.pending == 1 &&
              latch.pending_until_ms == 4000 &&
              latch.stand_up_latch_until_ms == 0);
        check("latch step: pending, not parented, not timed "
              "out -> seated unchanged",
              lp_d261_ao_sit_latch_step(&latch, 0, 1500, 0,
                                        &seated) == LP_OK &&
              seated == 0 && latch.pending == 1);
        check("latch step: parented matches pending -> seated, "
              "pending clears",
              lp_d261_ao_sit_latch_step(&latch, 1, 2000, 0,
                                        &seated) == LP_OK &&
              seated == 1 && latch.pending == -1);
        check("latch request_stand: pending=0, until=now+3000, "
              "stand latch=now+600",
              lp_d261_ao_sit_latch_request_stand(&latch, 5000) ==
                      LP_OK &&
              latch.pending == 0 &&
              latch.pending_until_ms == 8000 &&
              latch.stand_up_latch_until_ms == 5600);
        check("latch step: pending stand, still parented, not "
              "timed out -> seated unchanged",
              lp_d261_ao_sit_latch_step(&latch, 1, 5500, 1,
                                        &seated) == LP_OK &&
              seated == 1 && latch.pending == 0);
        check("latch step: timeout resolves to parented, stand "
              "latch NOT cleared on timeout",
              lp_d261_ao_sit_latch_step(&latch, 1, 9000, 1,
                                        &seated) == LP_OK &&
              seated == 1 && latch.pending == -1 &&
              latch.stand_up_latch_until_ms == 5600);
        check("latch step: no pending -> seated follows "
              "parenting directly",
              lp_d261_ao_sit_latch_step(&latch, 0, 9500, 1,
                                        &seated) == LP_OK &&
              seated == 0);
        check("latch step: parented==pending==stand clears the "
              "stand-up latch to 0",
              lp_d261_ao_sit_latch_request_stand(&latch, 10000) ==
                      LP_OK &&
              lp_d261_ao_sit_latch_step(&latch, 0, 10100, 1,
                                        &seated) == LP_OK &&
              seated == 0 && latch.pending == -1 &&
              latch.stand_up_latch_until_ms == 0);
        check("latch NULL latch is LP_INVALID_ARGUMENT",
              lp_d261_ao_sit_latch_init(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("latch step NULL out is LP_INVALID_ARGUMENT",
              lp_d261_ao_sit_latch_step(&latch, 0, 0, 0,
                                        nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("latch request_sit NULL latch is "
              "LP_INVALID_ARGUMENT",
              lp_d261_ao_sit_latch_request_sit(nullptr, 0) ==
                  LP_INVALID_ARGUMENT);
        check("latch request_stand NULL latch is "
              "LP_INVALID_ARGUMENT",
              lp_d261_ao_sit_latch_request_stand(nullptr, 0) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- G. AoCodec round-trip THROUGH the notecard ---- */
    {
        char codec_buf[8192];
        check("codec encode NULL profile is LP_INVALID_ARGUMENT",
              lp_d261_ao_codec_encode(nullptr, codec_buf,
                                      sizeof(codec_buf)) ==
                  LP_INVALID_ARGUMENT);
        LpD261AoProfile def;
        check("codec default profile builds",
              lp_d261_ao_profile_default(&def) == LP_OK);
        check("codec default profile encodes to text",
              lp_d261_ao_codec_encode(&def, codec_buf,
                                      sizeof(codec_buf)) == LP_OK);
        std::string wrapped, extracted;
        check("codec text wraps into a notecard envelope",
              encode_to(codec_buf, wrapped) == LP_OK);
        check("envelope extracts back to the codec text",
              extract_to(wrapped.data(), wrapped.size(),
                         extracted) == LP_OK &&
              extracted == codec_buf);
        LpD261AoProfile back;
        check("extracted codec text decodes to the default "
              "profile",
              lp_d261_ao_codec_decode(extracted.c_str(), &back) ==
                      LP_OK &&
              back.enabled == 0 && back.set_count == 1 &&
              std::strcmp(back.active_set_id, "default_ao") ==
                      0 &&
              std::strcmp(back.sets[0].name, "Default AO") == 0);
        /* A non-default profile with an escaped set name and
         * one WALK animation. */
        LpD261AoProfile custom;
        lp_d261_ao_profile_default(&custom);
        custom.enabled = 1;
        std::snprintf(custom.sets[0].name,
                      sizeof(custom.sets[0].name), "%s",
                      "Test | Set");
        custom.sets[0].counts[LP_D261_AO_SLOT_WALK] = 1;
        std::snprintf(custom.sets[0]
                          .entries[LP_D261_AO_SLOT_WALK][0]
                          .item_id,
                      37, "%s", "11111111-1111-1111-1111-111111111111");
        std::snprintf(custom.sets[0]
                          .entries[LP_D261_AO_SLOT_WALK][0]
                          .asset_id,
                      37, "%s", "22222222-2222-2222-2222-222222222222");
        std::snprintf(custom.sets[0]
                          .entries[LP_D261_AO_SLOT_WALK][0]
                          .name,
                      256, "%s", "Walk One");
        check("custom profile encodes",
              lp_d261_ao_codec_encode(&custom, codec_buf,
                                      sizeof(codec_buf)) == LP_OK);
        check("custom codec text round-trips through the "
              "notecard",
              encode_to(codec_buf, wrapped) == LP_OK &&
              extract_to(wrapped.data(), wrapped.size(),
                         extracted) == LP_OK &&
              extracted == codec_buf);
        LpD261AoProfile back2;
        check("custom profile survives the notecard "
              "round-trip",
              lp_d261_ao_codec_decode(extracted.c_str(), &back2) ==
                      LP_OK &&
              back2.enabled == 1 && back2.set_count == 1 &&
              std::strcmp(back2.sets[0].name, "Test | Set") ==
                      0 &&
              back2.sets[0].counts[LP_D261_AO_SLOT_WALK] == 1 &&
              std::strcmp(back2.sets[0]
                             .entries[LP_D261_AO_SLOT_WALK][0]
                             .asset_id,
                         "22222222-2222-2222-2222-222222222222") ==
                      0);
    }

    std::printf("c354: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
