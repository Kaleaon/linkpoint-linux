/*
 * pr5_group_harness — non-Qt check of the PR #5 group chat /
 * group notices / interactive pending offer cards surface
 * (mirror cycle 82, Dec 2, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, merge 0637ec86 (PR #5,
 * 2026-12-02T20:37:27Z): core ViewerSession.kt / model/Models.kt
 * / net/Messages.kt / net/Wire.kt / net/Caps.kt / tools/Ics.kt
 * and GroupAndOffersTest.kt (667 lines, 5 tests). The full diff
 * is saved in goal hidden_files scratch-c82/pr5.diff. Every
 * vector below is transcribed from that test file or from the
 * diff hunks; nothing is invented.
 *
 * SPDX-License-Identifier: MIT
 *
 * Pure helpers (bucket parse/encode, asset-type labels, notice
 * payload split, group-name extraction, .ics event build) are
 * computed FOR REAL by the stub — a failure is a real contract
 * failure. Session verbs return LP_NOT_LINKED against the stub
 * (the base export is the follow-up); the harness asserts
 * exactly that, never a faked live result.
 * The Qt 6 consumption (Groups/Chat dock, offer cards, notice
 * detail sheet, .ics share sheet, keyboard-first Tab/Enter/Esc,
 * resizable window, XDG config) is specified in
 * docs/PR5-GROUP-CHAT-PARAMETERS.md, not probed here (no Qt 6
 * on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - group chat history is ISOLATED from 1-to-1 IMs (dialog 0
 *   fromGroup + active session, and dialog 17, land in
 *   groupChat, never in the 1-to-1 list);
 * - sessions are LAZY: zero group sessions start at login;
 *   the 16-session cap evicts the OLDEST with a dialog-18
 *   leave (LRU order, not random);
 * - the self-echo dedup window is 10_000 ms on identical text;
 * - a group invitation's fee is clamped >= 0 and a zero role
 *   UUID reads as no role; a <4-byte bucket is fee 0;
 * - a declined inventory offer NEVER moves the root or a
 *   system folder (typeDefault >= 0) to Trash — the guardrail
 *   is lp_group_is_protected_system_folder;
 * - a non-group synthetic packet (no '|' delimiter, bucket
 *   < 18 bytes) is IGNORED as a notice, never rendered;
 * - a notice's subject falls back to the first 80 chars when
 *   there is no '|' and no newline within 80 chars;
 * - the .ics DTSTART golden: 2026-12-05 20:00 SLT is
 *   20261206T040000Z (PST = UTC-8 in December), NOT 20:00Z;
 * - EVENT_HINT matches whole words only: "8pm" does NOT
 *   match \bpm\b (no boundary between "8" and "p") — the
 *   stub is faithful to the trunk regex, the harness pins it;
 * - the notice description has a BLANK line between the
 *   From: line and the body ("Group: X\nFrom: Y\n\n<body>");
 * - the trunk's ImDialog calls dialog 18 SESSION_LEAVE where
 *   base calls it SESSION_DROP — same number, different name;
 * - base already has the notice/offer verbs (U-14/U-24); the
 *   trunk-new pieces are the 237/238 name request, the 386
 *   data-update request, the 16-session LRU bound, the
 *   isolated groupChat map, the attachmentState machine, the
 *   bucket helpers, and Ics.fromGroupNotice — see BF-1..BF-7
 *   in the parameters doc.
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

static void check_str(const char* name, const char* got, const char* want) {
    checks++;
    int ok = got != nullptr && want != nullptr && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                want != nullptr ? want : "<null>");
    if (!ok) failures++;
}

static void check_contains(const char* name, const char* haystack,
                           const char* needle) {
    checks++;
    int ok = haystack != nullptr && needle != nullptr &&
             std::strstr(haystack, needle) != nullptr;
    std::printf("  [%s] %s (contains \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                needle != nullptr ? needle : "<null>");
    if (!ok) failures++;
}

static const char* GROUP_A = "11111111-2222-3333-4444-555555555555";
static const char* ITEM_ID = "22222222-3333-4444-5555-666666666666";
static const char* ROLE_ID = "33333333-4444-5555-6666-777777777777";
static const char* NOTICE_ID = "aaaaaaaa-1111-2222-3333-444444444444";

int main() {
    char buf[512];
    char big[8192];
    uint8_t bytes[64];
    size_t written = 0;

    std::printf("pr5_group_harness — PR #5 group chat / notices / offers\n");

    /* ---- S1: constants (ViewerSession.kt / Messages.kt / Wire.kt) ---- */
    std::printf("S1: constants\n");
    check("MAX_ACTIVE_GROUP_SESSIONS is 16", LP_GROUP_CHAT_MAX_ACTIVE_SESSIONS == 16);
    check("MAX_GROUP_NOTICES is 100", LP_GROUP_NOTICES_MAX_RETAINED == 100);
    check("MAX_GROUP_CHAT_PER_SESSION is 500", LP_GROUP_CHAT_MAX_LINES_PER_SESSION == 500);
    check("UUIDGroupNameRequest chunk is 50", LP_GROUP_NAME_REQUEST_CHUNK == 50);
    check("self-echo window is 10000 ms", LP_GROUP_CHAT_SELF_ECHO_WINDOW_MS == 10000);
    check("ICS duration is 60 min", LP_GROUP_NOTICE_ICS_DURATION_MINUTES == 60);
    check("ICS min duration is 15 min", LP_GROUP_NOTICE_ICS_MIN_DURATION_MINUTES == 15);
    check("ICS reminder is 15 min", LP_GROUP_NOTICE_ICS_REMINDER_MINUTES == 15);
    check("dialog MESSAGE_FROM_AGENT is 0", LP_IM_DIALOG_MESSAGE_FROM_AGENT == 0);
    check("dialog GROUP_INVITATION is 3", LP_IM_DIALOG_GROUP_INVITATION == 3);
    check("dialog INVENTORY_OFFERED is 4", LP_IM_DIALOG_INVENTORY_OFFERED == 4);
    check("dialog INVENTORY_ACCEPTED is 5", LP_IM_DIALOG_INVENTORY_ACCEPTED == 5);
    check("dialog INVENTORY_DECLINED is 6", LP_IM_DIALOG_INVENTORY_DECLINED == 6);
    check("dialog TASK_INVENTORY_OFFERED is 9", LP_IM_DIALOG_TASK_INVENTORY_OFFERED == 9);
    check("dialog TASK_INVENTORY_ACCEPTED is 10", LP_IM_DIALOG_TASK_INVENTORY_ACCEPTED == 10);
    check("dialog TASK_INVENTORY_DECLINED is 11", LP_IM_DIALOG_TASK_INVENTORY_DECLINED == 11);
    check("dialog SESSION_GROUP_START is 15", LP_IM_DIALOG_SESSION_GROUP_START == 15);
    check("dialog SESSION_SEND is 17", LP_IM_DIALOG_SESSION_SEND == 17);
    check("dialog SESSION_LEAVE is 18 (base: SESSION_DROP)", LP_IM_DIALOG_SESSION_LEAVE == 18);
    check("dialog MESSAGE_FROM_OBJECT is 19", LP_IM_DIALOG_MESSAGE_FROM_OBJECT == 19);
    check("dialog LURE_USER is 22 (base: REQUEST_TELEPORT)", LP_IM_DIALOG_LURE_USER == 22);
    check("dialog GROUP_NOTICE is 32", LP_IM_DIALOG_GROUP_NOTICE == 32);
    check("dialog GROUP_NOTICE_INVENTORY_ACCEPTED is 33", LP_IM_DIALOG_GROUP_NOTICE_INVENTORY_ACCEPTED == 33);
    check("dialog GROUP_NOTICE_INVENTORY_DECLINED is 34", LP_IM_DIALOG_GROUP_NOTICE_INVENTORY_DECLINED == 34);
    check("dialog GROUP_INVITATION_ACCEPT is 35", LP_IM_DIALOG_GROUP_INVITATION_ACCEPT == 35);
    check("dialog GROUP_INVITATION_DECLINE is 36", LP_IM_DIALOG_GROUP_INVITATION_DECLINE == 36);
    check("dialog GROUP_NOTICE_REQUESTED is 37", LP_IM_DIALOG_GROUP_NOTICE_REQUESTED == 37);
    check("dialog FRIENDSHIP_OFFERED is 38", LP_IM_DIALOG_FRIENDSHIP_OFFERED == 38);
    check("dialog FRIENDSHIP_ACCEPTED is 39", LP_IM_DIALOG_FRIENDSHIP_ACCEPTED == 39);
    check("dialog FRIENDSHIP_DECLINED is 40", LP_IM_DIALOG_FRIENDSHIP_DECLINED == 40);
    check("dialog TYPING_START is 41", LP_IM_DIALOG_TYPING_START == 41);
    check("dialog TYPING_STOP is 42", LP_IM_DIALOG_TYPING_STOP == 42);
    check("Low UUIDGroupNameRequest is 237", LP_MSG_UUID_GROUP_NAME_REQUEST == 237);
    check("Low UUIDGroupNameReply is 238", LP_MSG_UUID_GROUP_NAME_REPLY == 238);
    check("Low AgentDataUpdateRequest is 386", LP_MSG_AGENT_DATA_UPDATE_REQUEST == 386);
    check("Low AgentGroupDataUpdate is 389", LP_MSG_AGENT_GROUP_DATA_UPDATE == 389);
    check_str("ChatSessionRequest cap name", LP_CAP_CHAT_SESSION_REQUEST, "ChatSessionRequest");

    /* ---- S2: asset-type labels (PendingOffer.assetTypeLabelFor) ---- */
    std::printf("S2: asset-type labels\n");
    check("label 0 Texture", lp_offer_asset_type_label(0, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Texture") == 0);
    check("label 1 Sound", lp_offer_asset_type_label(1, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Sound") == 0);
    check("label 2 Calling Card", lp_offer_asset_type_label(2, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Calling Card") == 0);
    check("label 3 Landmark", lp_offer_asset_type_label(3, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Landmark") == 0);
    check("label 5 Clothing", lp_offer_asset_type_label(5, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Clothing") == 0);
    check("label 6 Object", lp_offer_asset_type_label(6, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Object") == 0);
    check("label 7 Notecard", lp_offer_asset_type_label(7, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Notecard") == 0);
    check("label 8 Folder", lp_offer_asset_type_label(8, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Folder") == 0);
    check("label 10 Script", lp_offer_asset_type_label(10, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Script") == 0);
    check("label 13 Body Part", lp_offer_asset_type_label(13, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Body Part") == 0);
    check("label 20 Animation", lp_offer_asset_type_label(20, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Animation") == 0);
    check("label 21 Gesture", lp_offer_asset_type_label(21, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Gesture") == 0);
    check("label 49 Mesh", lp_offer_asset_type_label(49, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Mesh") == 0);
    check("label 56 Settings", lp_offer_asset_type_label(56, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Settings") == 0);
    check("label 57 Material", lp_offer_asset_type_label(57, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Material") == 0);
    check("label 99 falls back to Item", lp_offer_asset_type_label(99, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Item") == 0);
    check("label -1 falls back to Item", lp_offer_asset_type_label(-1, buf, sizeof(buf)) == 0 && std::strcmp(buf, "Item") == 0);
    check("label NULL out rejected", lp_offer_asset_type_label(6, nullptr, sizeof(buf)) != 0);

    /* ---- S3: inventory offer bucket (Messages.kt) ---- */
    std::printf("S3: inventory offer bucket\n");
    {
        LpParsedInventoryOfferBucket p;
        uint8_t empty_bucket[1] = {0};
        uint8_t one_byte[1] = {7};
        check("parse empty bucket -> asset -1, no object",
              lp_offer_parse_inventory_bucket(empty_bucket, 0, &p) == 0 &&
                  p.asset_type == -1 && p.has_object_id == 0);
        check("parse [7] (task notecard) -> asset 7, no object",
              lp_offer_parse_inventory_bucket(one_byte, 1, &p) == 0 &&
                  p.asset_type == 7 && p.has_object_id == 0);
        check("encode (6, ITEM) is 17 bytes",
              lp_offer_encode_inventory_bucket(6, ITEM_ID, bytes, sizeof(bytes), &written) == 0 &&
                  written == 17 && bytes[0] == 6);
        check("parse encode(6, ITEM) round-trips",
              lp_offer_parse_inventory_bucket(bytes, 17, &p) == 0 &&
                  p.asset_type == 6 && p.has_object_id == 1 &&
                  std::strcmp(p.object_id, ITEM_ID) == 0);
        check("encode (7, NULL) -> [7] + zero UUID",
              lp_offer_encode_inventory_bucket(7, nullptr, bytes, sizeof(bytes), &written) == 0 &&
                  written == 17 && bytes[0] == 7 &&
                  lp_offer_parse_inventory_bucket(bytes, 17, &p) == 0 &&
                  p.asset_type == 7 && p.has_object_id == 0);
        check("encode bad UUID rejected",
              lp_offer_encode_inventory_bucket(6, "not-a-uuid", bytes, sizeof(bytes), &written) != 0);
        check("encode short buffer rejected",
              lp_offer_encode_inventory_bucket(6, ITEM_ID, bytes, 16, &written) != 0);
        check("parse NULL bucket rejected",
              lp_offer_parse_inventory_bucket(nullptr, 1, &p) != 0);
        check("parse NULL out rejected",
              lp_offer_parse_inventory_bucket(one_byte, 1, nullptr) != 0);
    }

    /* ---- S4: group invitation bucket (Messages.kt) ---- */
    std::printf("S4: group invitation bucket\n");
    {
        LpParsedGroupInvitationBucket p;
        uint8_t empty_bucket[1] = {0};
        uint8_t fee_only[4] = {0, 0, 0, 0};
        uint8_t five[5] = {0, 0, 0, 250, 1};
        uint8_t neg_fee[4] = {0xFF, 0xFF, 0xFF, 0xFF};
        uint8_t zero_role[21];
        std::memset(zero_role, 0, sizeof(zero_role));
        zero_role[3] = 100;
        check("parse empty bucket -> fee 0, no role, offline 0",
              lp_offer_parse_invitation_bucket(empty_bucket, 0, &p) == 0 &&
                  p.membership_fee == 0 && p.has_role_id == 0 && p.use_offline_cap == 0);
        check("parse 4-byte fee-only -> fee 0",
              lp_offer_parse_invitation_bucket(fee_only, 4, &p) == 0 &&
                  p.membership_fee == 0 && p.has_role_id == 0);
        check("encode (250, ROLE, 0) is 21 bytes",
              lp_offer_encode_invitation_bucket(250, ROLE_ID, 0, bytes, sizeof(bytes), &written) == 0 &&
                  written == 21);
        check("parse encode(250, ROLE, 0) round-trips (trunk paid-invite golden)",
              lp_offer_parse_invitation_bucket(bytes, 21, &p) == 0 &&
                  p.membership_fee == 250 && p.has_role_id == 1 &&
                  std::strcmp(p.role_id, ROLE_ID) == 0 && p.use_offline_cap == 0);
        check("encode (0, NULL, 1) is 5 bytes",
              lp_offer_encode_invitation_bucket(0, nullptr, 1, bytes, sizeof(bytes), &written) == 0 &&
                  written == 5 && bytes[4] == 1);
        check("parse 5-byte [0,0,0,250,1] -> fee 250, offline 1",
              lp_offer_parse_invitation_bucket(five, 5, &p) == 0 &&
                  p.membership_fee == 250 && p.has_role_id == 0 && p.use_offline_cap == 1);
        check("parse fee -1 clamps to 0",
              lp_offer_parse_invitation_bucket(neg_fee, 4, &p) == 0 &&
                  p.membership_fee == 0);
        check("parse 21-byte zero role -> no role",
              lp_offer_parse_invitation_bucket(zero_role, 21, &p) == 0 &&
                  p.membership_fee == 100 && p.has_role_id == 0);
        check("encode negative fee clamps to 0",
              lp_offer_encode_invitation_bucket(-5, nullptr, 0, bytes, sizeof(bytes), &written) == 0 &&
                  bytes[0] == 0 && bytes[1] == 0 && bytes[2] == 0 && bytes[3] == 0);
        check("parse NULL bucket rejected",
              lp_offer_parse_invitation_bucket(nullptr, 4, &p) != 0);
    }

    /* ---- S5: group notice payload (Messages.kt) ---- */
    std::printf("S5: group notice payload\n");
    {
        LpParsedGroupNotice n;
        uint8_t enc[64];
        size_t enc_written = 0;
        check("pipe split: subject | body",
              lp_notice_parse_payload(GROUP_A, "Friday Rooftop Set|Live synthwave",
                                     nullptr, 0, &n) == 0 &&
                  std::strcmp(n.subject, "Friday Rooftop Set") == 0 &&
                  std::strcmp(n.body, "Live synthwave") == 0 &&
                  std::strcmp(n.group_id, GROUP_A) == 0 &&
                  n.has_attachment == 0);
        check("newline split within 80 chars",
              lp_notice_parse_payload(GROUP_A, "Hello\nWorld body",
                                     nullptr, 0, &n) == 0 &&
                  std::strcmp(n.subject, "Hello") == 0 &&
                  std::strcmp(n.body, "World body") == 0);
        {
            char long_text[120];
            std::memset(long_text, 'x', 100);
            long_text[100] = '\0';
            check("no pipe, no newline: subject is first 80 chars, body is whole",
                  lp_notice_parse_payload(GROUP_A, long_text, nullptr, 0, &n) == 0 &&
                      std::strlen(n.subject) == 80 && std::strcmp(n.body, long_text) == 0);
        }
        check("encode notice bucket (group, attachment, Landmark, name) is 18+name+1",
              lp_notice_encode_bucket(GROUP_A, 1, 3, "Rooftop Stage LM", enc, sizeof(enc), &enc_written) == 0 &&
                  enc_written == 18 + 16 + 1 && enc[0] == 1 && enc[1] == 3);
        check("parse encoded notice bucket round-trips (trunk notice golden)",
              lp_notice_parse_payload(GROUP_A, "Friday Rooftop Set|Live synthwave",
                                     enc, enc_written, &n) == 0 &&
                  std::strcmp(n.group_id, GROUP_A) == 0 &&
                  n.has_attachment == 1 && n.attachment_asset_type == 3 &&
                  std::strcmp(n.attachment_name, "Rooftop Stage LM") == 0);
        check("encode no-attachment bucket is 18 bytes",
              lp_notice_encode_bucket(GROUP_A, 0, 0, nullptr, enc, sizeof(enc), &enc_written) == 0 &&
                  enc_written == 18 && enc[0] == 0);
        check("bucket < 18 bytes -> group falls back to sender, no attachment",
              lp_notice_parse_payload(GROUP_A, "Subj|Body", enc, 5, &n) == 0 &&
                  std::strcmp(n.group_id, GROUP_A) == 0 && n.has_attachment == 0);
        {
            uint8_t zero_group[18];
            std::memset(zero_group, 0, sizeof(zero_group));
            zero_group[0] = 1;
            zero_group[1] = 0;
            check("bucket group is zero UUID -> group falls back to sender",
                  lp_notice_parse_payload(GROUP_A, "Merch Drop|Grab the poster",
                                         zero_group, 18, &n) == 0 &&
                      std::strcmp(n.group_id, GROUP_A) == 0 &&
                      n.has_attachment == 1 && n.attachment_asset_type == 0);
        }
        check("parse NULL message rejected",
              lp_notice_parse_payload(GROUP_A, nullptr, nullptr, 0, &n) != 0);
        check("encode bad group UUID rejected",
              lp_notice_encode_bucket("nope", 0, 0, nullptr, enc, sizeof(enc), &enc_written) != 0);
    }

    /* ---- S6: invitation group-name extraction (Messages.kt) ---- */
    std::printf("S6: invitation group-name extraction\n");
    check("colon form: 'invited you to join a group:\\nOpen Sandbox Crew'",
          lp_invitation_extract_group_name(
              "Host Resident has invited you to join a group:\nOpen Sandbox Crew\nThere is no cost to join.",
              buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "Open Sandbox Crew") == 0);
    check("quoted form: 'invited you to join \"Builders Guild\"'",
          lp_invitation_extract_group_name(
              "Founder Resident has invited you to join \"Builders Guild\" today.",
              buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "Builders Guild") == 0);
    check("quoted form with 'the group': 'join the group \\'Sailors Club\\''",
          lp_invitation_extract_group_name(
              "Host has invited you to join the group 'Sailors Club'.",
              buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "Sailors Club") == 0);
    check("no invite phrase -> not found",
          lp_invitation_extract_group_name("Hello, welcome to the region!",
                                          buf, sizeof(buf)) != 0);
    check("NULL text rejected",
          lp_invitation_extract_group_name(nullptr, buf, sizeof(buf)) != 0);

    /* ---- S7: UUID bytes (Messages.uuidBytes) ---- */
    std::printf("S7: UUID bytes\n");
    {
        static const uint8_t want[16] = {0x11, 0x11, 0x11, 0x11, 0x22, 0x22, 0x33, 0x33,
                                         0x44, 0x44, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55};
        check("uuidBytes of 11111111-2222-3333-4444-555555555555 is big-endian",
              lp_uuid_bytes(GROUP_A, bytes, sizeof(bytes)) == 0 &&
                  std::memcmp(bytes, want, 16) == 0);
        check("uuidBytes malformed rejected",
              lp_uuid_bytes("not-a-uuid", bytes, sizeof(bytes)) != 0);
        check("uuidBytes short buffer rejected",
              lp_uuid_bytes(GROUP_A, bytes, 15) != 0);
    }

    /* ---- S8: .ics event detection + build (Ics.kt) ---- */
    std::printf("S8: .ics event detection and build\n");
    check("looksLikeEvent: notice subject + SLT body",
          lp_ics_looks_like_event("Friday Rooftop Set",
              "Live synthwave on 2026-12-05 20:00 SLT at secondlife://Mock%20Isle/128/64/40") == 1);
    check("looksLikeEvent: plain message is not an event",
          lp_ics_looks_like_event("Hello", "plain message, nothing dated") == 0);
    check("looksLikeEvent: 'meet at 8pm' is NOT an event (no word boundary before 'pm' — trunk regex \\bpm\\b)",
          lp_ics_looks_like_event("", "meet at 8pm") == 0);
    check("looksLikeEvent: 'meet at 8 pm' is an event",
          lp_ics_looks_like_event("", "meet at 8 pm") == 1);
    check("looksLikeEvent: SLurl alone is an event",
          lp_ics_looks_like_event("Landmark", "see secondlife://Somewhere/1/2/3") == 1);
    {
        LpGroupNotice notice;
        LpIcsEvent ev;
        /* Trunk golden: now 2026-12-01T12:00:00Z = 1796126400. */
        std::memset(&notice, 0, sizeof(notice));
        std::strncpy(notice.id, NOTICE_ID, sizeof(notice.id) - 1);
        std::strncpy(notice.group_id, GROUP_A, sizeof(notice.group_id) - 1);
        std::strncpy(notice.group_name, "Live Music Collective", sizeof(notice.group_name) - 1);
        std::strncpy(notice.sender_name, "DJ Aria", sizeof(notice.sender_name) - 1);
        std::strncpy(notice.subject, "Friday Rooftop Set", sizeof(notice.subject) - 1);
        std::strncpy(notice.body, "Live synthwave on 2026-12-05 20:00 SLT at secondlife://Mock%20Isle/128/64/40",
                     sizeof(notice.body) - 1);
        notice.timestamp_ms = 1765000000000LL;
        notice.has_attachment = 1;
        notice.attachment_asset_type = 3;
        std::strncpy(notice.attachment_name, "Rooftop Stage LM", sizeof(notice.attachment_name) - 1);
        notice.attachment_state = LP_NOTICE_ATTACHMENT_AVAILABLE;
        check("fromGroupNotice builds",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 60, &ev) == 0);
        check_str("fromGroupNotice uid is <id>@linkpoint",
                  ev.uid, "aaaaaaaa-1111-2222-3333-444444444444@linkpoint");
        check_str("fromGroupNotice summary is the subject",
                  ev.summary, "Friday Rooftop Set");
        check_str("fromGroupNotice DTSTART golden: 2026-12-05 20:00 SLT -> 20261206T040000Z",
                  ev.dtstart_utc, "20261206T040000Z");
        check_str("fromGroupNotice DTEND is +60 min",
                  ev.dtend_utc, "20261206T050000Z");
        check_str("fromGroupNotice DTSTAMP is now",
                  ev.dtstamp_utc, "20261201T120000Z");
        check_str("fromGroupNotice location is the SLurl",
                  ev.location, "secondlife://Mock%20Isle/128/64/40");
        check_str("fromGroupNotice description has blank line between From: and body",
                  ev.description,
                  "Group: Live Music Collective\nFrom: DJ Aria\n\nLive synthwave on 2026-12-05 20:00 SLT at secondlife://Mock%20Isle/128/64/40");
        check("fromGroupNotice NULL notice rejected",
              lp_ics_from_group_notice(nullptr, 1796126400LL, 0, 60, &ev) != 0);
        /* US-date form: 12/25/2026 9pm SLT -> 2026-12-26 05:00 UTC. */
        std::strncpy(notice.subject, "Christmas Party", sizeof(notice.subject) - 1);
        std::strncpy(notice.body, "Party on 12/25/2026 at 9pm SLT, be there!",
                     sizeof(notice.body) - 1);
        check("fromGroupNotice US date 12/25/2026 9pm SLT -> 20261226T050000Z",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 60, &ev) == 0 &&
                  std::strcmp(ev.dtstart_utc, "20261226T050000Z") == 0);
        /* Bare time: 8pm SLT today (Dec 1) -> 2026-12-02 04:00 UTC. */
        std::strncpy(notice.subject, "Tonight", sizeof(notice.subject) - 1);
        std::strncpy(notice.body, "meet at 8pm SLT", sizeof(notice.body) - 1);
        check("fromGroupNotice bare '8pm SLT' -> next 20:00 SLT (20261202T040000Z)",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 60, &ev) == 0 &&
                  std::strcmp(ev.dtstart_utc, "20261202T040000Z") == 0);
        /* No date at all -> next upcoming hour from now (13:00 UTC). */
        std::strncpy(notice.body, "no date in this notice", sizeof(notice.body) - 1);
        check("fromGroupNotice no date -> next hour (20261201T130000Z)",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 60, &ev) == 0 &&
                  std::strcmp(ev.dtstart_utc, "20261201T130000Z") == 0);
        /* Duration clamps to a 15-minute minimum. */
        std::strncpy(notice.subject, "Friday Rooftop Set", sizeof(notice.subject) - 1);
        std::strncpy(notice.body, "Live synthwave on 2026-12-05 20:00 SLT at secondlife://Mock%20Isle/128/64/40",
                     sizeof(notice.body) - 1);
        check("fromGroupNotice duration 5 clamps to 15 min (DTEND 04:15Z)",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 5, &ev) == 0 &&
                  std::strcmp(ev.dtend_utc, "20261206T041500Z") == 0);
        /* Full .ics text (trunk golden asserts). */
        check("fromGroupNotice golden rebuilds for the text check",
              lp_ics_from_group_notice(&notice, 1796126400LL, 0, 60, &ev) == 0);
        check("ics event text builds",
              lp_ics_event_text(&ev, big, sizeof(big)) == 0);
        check_contains("ics text has BEGIN:VCALENDAR", big, "BEGIN:VCALENDAR");
        check_contains("ics text has PRODID Group notices", big, "PRODID:-//Linkpoint Viewer//Group notices//EN");
        check_contains("ics text has SUMMARY:Friday Rooftop Set", big, "SUMMARY:Friday Rooftop Set");
        check_contains("ics text has DTSTART:20261206T040000Z", big, "DTSTART:20261206T040000Z");
        check_contains("ics text has DTEND:20261206T050000Z", big, "DTEND:20261206T050000Z");
        check_contains("ics text has LOCATION SLurl", big, "LOCATION:secondlife://Mock%20Isle/128/64/40");
        check_contains("ics text has TRIGGER:-PT15M", big, "TRIGGER:-PT15M");
        check_contains("ics text escapes description newlines to \\n", big,
                       "DESCRIPTION:Group: Live Music Collective\\nFrom: DJ Aria\\n\\nLive synthwave");
        check_contains("ics text ends END:VCALENDAR", big, "END:VCALENDAR\r\n");
        check_contains("ics text uses CRLF line endings", big, "\r\n");
        check("ics event text NULL event rejected",
              lp_ics_event_text(nullptr, big, sizeof(big)) != 0);
        check("ics event text short buffer rejected",
              lp_ics_event_text(&ev, big, 10) != 0);
    }
    check("ics file name: 'Friday Rooftop Set' -> Friday-Rooftop-Set.ics",
          lp_ics_file_name("Friday Rooftop Set", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "Friday-Rooftop-Set.ics") == 0);
    check("ics file name: empty summary -> notice.ics",
          lp_ics_file_name("", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "notice.ics") == 0);
    check("ics file name: NULL summary rejected",
          lp_ics_file_name(nullptr, buf, sizeof(buf)) != 0);

    /* ---- S9: session verbs fail honestly vs the stub ---- */
    std::printf("S9: session verbs (LP_NOT_LINKED expected)\n");
    {
        const char* ids[2] = {GROUP_A, ITEM_ID};
        int32_t n = -1;
        check("lp_group_start_session -> LP_NOT_LINKED",
              lp_group_start_session(GROUP_A) == LP_NOT_LINKED);
        check("lp_group_send_chat -> LP_NOT_LINKED",
              lp_group_send_chat(GROUP_A, "hello") == LP_NOT_LINKED);
        check("lp_group_leave_session -> LP_NOT_LINKED",
              lp_group_leave_session(GROUP_A) == LP_NOT_LINKED);
        check("lp_group_active_sessions_count -> LP_NOT_LINKED",
              lp_group_active_sessions_count(&n) == LP_NOT_LINKED);
        check("lp_group_active_session_at -> LP_NOT_LINKED",
              lp_group_active_session_at(0, buf, sizeof(buf)) == LP_NOT_LINKED);
        check("lp_group_chat_count -> LP_NOT_LINKED",
              lp_group_chat_count(GROUP_A, &n) == LP_NOT_LINKED);
        {
            LpGroupChatEntry e;
            check("lp_group_chat_entry_at -> LP_NOT_LINKED",
                  lp_group_chat_entry_at(GROUP_A, 0, &e) == LP_NOT_LINKED);
        }
        check("lp_group_request_names -> LP_NOT_LINKED",
              lp_group_request_names(ids, 2) == LP_NOT_LINKED);
        check("lp_group_resolve_name -> LP_NOT_LINKED",
              lp_group_resolve_name(GROUP_A, buf, sizeof(buf)) == LP_NOT_LINKED);
        check("lp_notice_count -> LP_NOT_LINKED",
              lp_notice_count(&n) == LP_NOT_LINKED);
        {
            LpGroupNotice gn;
            check("lp_notice_at -> LP_NOT_LINKED",
                  lp_notice_at(0, &gn) == LP_NOT_LINKED);
        }
        check("lp_notice_accept_attachment -> LP_NOT_LINKED",
              lp_notice_accept_attachment(NOTICE_ID) == LP_NOT_LINKED);
        check("lp_notice_decline_attachment -> LP_NOT_LINKED",
              lp_notice_decline_attachment(NOTICE_ID) == LP_NOT_LINKED);
        check("lp_notice_request_list -> LP_NOT_LINKED",
              lp_notice_request_list(GROUP_A) == LP_NOT_LINKED);
        check("lp_notice_request_detail -> LP_NOT_LINKED",
              lp_notice_request_detail(NOTICE_ID) == LP_NOT_LINKED);
        check("lp_notice_send -> LP_NOT_LINKED",
              lp_notice_send(GROUP_A, "Subj", "Body", nullptr) == LP_NOT_LINKED);
        check("lp_notice_summary_count -> LP_NOT_LINKED",
              lp_notice_summary_count(GROUP_A, &n) == LP_NOT_LINKED);
        {
            LpGroupNoticeSummary gs;
            check("lp_notice_summary_at -> LP_NOT_LINKED",
                  lp_notice_summary_at(GROUP_A, 0, &gs) == LP_NOT_LINKED);
        }
        check("lp_group_set_accept_notices -> LP_NOT_LINKED",
              lp_group_set_accept_notices(GROUP_A, 1, 1) == LP_NOT_LINKED);
        check("lp_group_default_folder_for_asset_type -> LP_NOT_LINKED",
              lp_group_default_folder_for_asset_type(3, buf, sizeof(buf)) == LP_NOT_LINKED);
        check("lp_group_is_protected_system_folder -> LP_NOT_LINKED",
              lp_group_is_protected_system_folder(GROUP_A, &n) == LP_NOT_LINKED);
        check("lp_offer_count -> LP_NOT_LINKED",
              lp_offer_count(&n) == LP_NOT_LINKED);
        {
            LpPendingOffer o;
            check("lp_offer_at -> LP_NOT_LINKED",
                  lp_offer_at(0, &o) == LP_NOT_LINKED);
        }
        check("lp_offer_accept -> LP_NOT_LINKED",
              lp_offer_accept(NOTICE_ID) == LP_NOT_LINKED);
        check("lp_offer_decline -> LP_NOT_LINKED",
              lp_offer_decline(NOTICE_ID) == LP_NOT_LINKED);
    }

    std::printf("pr5_group_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (PR #5 vectors "
                                "from GroupAndOffersTest.kt, pure helpers "
                                "computed for real, session verbs "
                                "LP_NOT_LINKED — no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("pr5_group_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
