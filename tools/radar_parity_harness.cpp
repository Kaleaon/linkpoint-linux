/*
 * radar_parity_harness — non-Qt check of the linkpoint-base C ABI
 * Radar parity contract (mirror cycle 184; Android remote main
 * c1c850b5 "feat(chat): add slash command support to composer",
 * Joe, 2026-12-05T21:53:03Z, parent 591704cf, 16 files,
 * +~2000/-~150; shipped GREEN as v2.0.0.100, CI #89 + Publish
 * #100 success).
 *
 * Sources pinned from the s474 audit (goal hidden_files/
 * s474-c1c850b5-audit.md, read in full) + the 16
 * s474-c1c850b5-patch-*.txt files + the trunk sources read
 * in the local Android tree (WorldChatBar.kt
 * parseViewerSlashCommand / parseLocalChatCommand,
 * SlurlParser.kt, ViewerSession.kt radar block, MapScreen.kt,
 * PeopleScreens.kt RadarAccessibility, Models.kt, Messages.kt,
 * Wire.kt). Nothing is invented.
 *
 * The pure functions (slash parser, teleport-history state
 * machine, Auto-Pilot step + stop clamp, friend-rights clamp,
 * teleport-to-avatar offset, home look-at, landmark-name
 * defaults, map/radar coordinate mapping, hit test, aurora
 * normal transform) are computed FOR REAL by the stub —
 * sections A, C, D, E, F, G verify them against the trunk's
 * own test vectors (WorldChatBarTest, MapRadarLogoAccessibilityTest)
 * plus hand-computed vectors from the patched code. Every
 * session verb fails honestly LP_NOT_LINKED against the stub
 * (section B) — never faked. The live legs (wire bytes on a
 * real circuit, history/back/forward against a live region,
 * Auto-Pilot walk against the local OpenSim, tile-tap
 * teleport) wait on the .so link.
 *
 * Traps this harness pins (do not "fix" them):
 * - "/home <extra>" and "/stop <extra>" are SENT AS CHAT,
 *   not executed — the no-arg guard falls through to the
 *   parseLocalChatCommand fallback;
 * - "/me ..." is sent verbatim ("/me dances" stays
 *   "/me dances"), channel 0 — there is no emote type;
 * - bare "/<digits>" with no body is NO ACTION, never
 *   channel-0 chat;
 * - "/tp" with no argument is NO ACTION;
 * - the teleport-history dedupe clears ONLY the forward
 *   stack when the departure is within 1 m of the last
 *   back entry — it does not push a duplicate;
 * - Back/Forward mutate the stacks BEFORE the attempt
 *   (audit §4 follow-up (3)) — a failed attempt still
 *   consumes the step;
 * - the coarse teleport-to-avatar z is max(coarseZ, myZ)
 *   (audit §4 follow-up (2)) — the offset helper takes
 *   tz as given, it does not apply the rule;
 * - the aurora transformNormal has NO determinant-sign
 *   factor (unlike lp_normal_transform_inverse_transpose,
 *   PR #21) and falls back to (0,0,1) below 1e-5 instead
 *   of refusing a singular matrix;
 * - the c1c850b5 LocalGrid resend workaround is NOT a
 *   design (see docs/RADAR-PARITY-PARAMETERS.md §7);
 *   the 7c1b7849 `.let` UDP fix is recorded as the rule in
 *   §7, and the d6a4cc1c rename landed in cycle 186: the
 *   stub local is `transformedLength`, guard pinned at
 *   F09/F10.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cmath>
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

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

static int streq(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return a == b ? 1 : 0;
    return std::strcmp(a, b) == 0 ? 1 : 0;
}

static LpSlashCommand parse(const char* raw, int range) {
    LpSlashCommand cmd;
    std::memset(&cmd, 0, sizeof(cmd));
    LpStatus rc = lp_slash_parse(raw, range, &cmd);
    if (rc != LP_OK) cmd.kind = LP_SLASH_NONE;
    return cmd;
}

static int is_send_chat(const LpSlashCommand& c, const char* msg,
                        int type, int channel) {
    return c.kind == LP_SLASH_SEND_CHAT && streq(c.message, msg) &&
           c.chat_type == type && c.channel == channel;
}

static int is_local(const LpSlashCommand& c, float x, float y,
                    float z, int z_present) {
    return c.kind == LP_SLASH_TELEPORT_LOCAL && feq(c.x, x, 0.001f) &&
           feq(c.y, y, 0.001f) && c.z_present == z_present &&
           (!z_present || feq(c.z, z, 0.001f));
}

static int is_dest(const LpSlashCommand& c, const char* region,
                   float x, float y, float z) {
    return c.kind == LP_SLASH_TELEPORT_DESTINATION &&
           streq(c.region_name, region) && feq(c.x, x, 0.001f) &&
           feq(c.y, y, 0.001f) && feq(c.z, z, 0.001f);
}

static LpTeleportHistoryEntry entry(const char* name, int64_t handle,
                                    float x, float y, float z) {
    LpTeleportHistoryEntry e;
    std::memset(&e, 0, sizeof(e));
    std::strncpy(e.region_name, name, sizeof(e.region_name) - 1);
    e.region_handle = handle;
    e.x = x;
    e.y = y;
    e.z = z;
    e.timestamp_ms = 1000;
    return e;
}

int main() {
    /* ---- §A slash parser (WorldChatBarTest vectors + extras) ---- */
    check("A01 blank input is no action",
          parse("   ", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A02 plain text sends as SAY channel 0",
          is_send_chat(parse("hello", LP_CHAT_TYPE_SAY), "hello",
                       LP_CHAT_TYPE_SAY, 0));
    check("A03 plain text keeps the composer range",
          is_send_chat(parse("hello", LP_CHAT_TYPE_SHOUT), "hello",
                       LP_CHAT_TYPE_SHOUT, 0));
    check("A04 /tp space coords",
          is_local(parse("/tp 128 64 30", LP_CHAT_TYPE_SAY), 128, 64,
                   30, 1));
    check("A05 /tp comma coords, no z",
          is_local(parse("/tp 128, 64", LP_CHAT_TYPE_SAY), 128, 64, 0,
                   0));
    check("A06 /tp slash coords are local, not a region",
          is_local(parse("/tp 128/128/30", LP_CHAT_TYPE_SAY), 128, 128,
                   30, 1));
    check("A07 /tp Region/x/y/z",
          is_dest(parse("/tp Ahern/128/128/25", LP_CHAT_TYPE_SAY),
                  "Ahern", 128, 128, 25));
    check("A08 /tp Region/x/y defaults z 25",
          is_dest(parse("/tp Ahern/128/128", LP_CHAT_TYPE_SAY),
                  "Ahern", 128, 128, 25));
    check("A09 /tp SLurl secondlife://",
          is_dest(parse("/tp secondlife://Ahern/100/200/35",
                        LP_CHAT_TYPE_SAY),
                  "Ahern", 100, 200, 35));
    check("A10 /tp SLurl bare region defaults 128/128/30",
          is_dest(parse("/tp secondlife://Ahern", LP_CHAT_TYPE_SAY),
                  "Ahern", 128, 128, 30));
    check("A11 /tp hop:// grid URL",
          is_dest(parse("/tp hop://osgrid.org/Ahern/10/20/30",
                        LP_CHAT_TYPE_SAY),
                  "Ahern", 10, 20, 30));
    check("A12 /tp Region x y z (space form)",
          is_dest(parse("/tp Sandbox Island 50 60 22",
                        LP_CHAT_TYPE_SAY),
                  "Sandbox Island", 50, 60, 22));
    check("A13 /tp Region x y defaults z 25",
          is_dest(parse("/tp Ahern 100 200", LP_CHAT_TYPE_SAY),
                  "Ahern", 100, 200, 25));
    check("A14 /tp bare region defaults 128/128/25",
          is_dest(parse("/tp Ahern", LP_CHAT_TYPE_SAY), "Ahern", 128,
                  128, 25));
    check("A15 /tp with no argument is no action",
          parse("/tp", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A16 /teleport is an alias for /tp",
          is_local(parse("/teleport 10 20 30", LP_CHAT_TYPE_SAY), 10,
                   20, 30, 1));
    check("A17 command token is case-insensitive",
          is_local(parse("/TP 128 64 30", LP_CHAT_TYPE_SAY), 128, 64,
                   30, 1));
    check("A18 /home teleports home",
          parse("/home", LP_CHAT_TYPE_SAY).kind ==
              LP_SLASH_TELEPORT_HOME);
    check("A19 /gth teleports home",
          parse("/gth", LP_CHAT_TYPE_SAY).kind ==
              LP_SLASH_TELEPORT_HOME);
    check("A20 /home with an argument is sent as chat (trap)",
          is_send_chat(parse("/home extra", LP_CHAT_TYPE_SAY),
                       "/home extra", LP_CHAT_TYPE_SAY, 0));
    check("A21 /sethome sets home here",
          parse("/sethome", LP_CHAT_TYPE_SAY).kind ==
              LP_SLASH_SET_HOME);
    check("A22 /landmark with no name",
          parse("/landmark", LP_CHAT_TYPE_SAY).kind ==
                  LP_SLASH_CREATE_LANDMARK &&
              parse("/landmark", LP_CHAT_TYPE_SAY).has_landmark_name ==
                  0);
    check("A23 /landmark with a name",
          parse("/landmark Club Dock", LP_CHAT_TYPE_SAY).kind ==
                  LP_SLASH_CREATE_LANDMARK &&
              streq(parse("/landmark Club Dock", LP_CHAT_TYPE_SAY)
                        .landmark_name,
                    "Club Dock"));
    check("A24 /lm is an alias for /landmark",
          parse("/lm Dock", LP_CHAT_TYPE_SAY).kind ==
                  LP_SLASH_CREATE_LANDMARK &&
              streq(parse("/lm Dock", LP_CHAT_TYPE_SAY).landmark_name,
                    "Dock"));
    check("A25 /follow with a name",
          parse("/follow Pal Friendly", LP_CHAT_TYPE_SAY).kind ==
                  LP_SLASH_FOLLOW &&
              streq(parse("/follow Pal Friendly", LP_CHAT_TYPE_SAY)
                        .query,
                    "Pal Friendly"));
    check("A26 /follow with no name is no action",
          parse("/follow", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A27 /stop stops Auto-Pilot",
          parse("/stop", LP_CHAT_TYPE_SAY).kind ==
              LP_SLASH_STOP_AUTOPILOT);
    check("A28 /stop with an argument is sent as chat (trap)",
          is_send_chat(parse("/stop now", LP_CHAT_TYPE_SAY),
                       "/stop now", LP_CHAT_TYPE_SAY, 0));
    check("A29 /lookat with a name",
          parse("/lookat Pal", LP_CHAT_TYPE_SAY).kind ==
                  LP_SLASH_LOOK_AT &&
              streq(parse("/lookat Pal", LP_CHAT_TYPE_SAY).query,
                    "Pal"));
    check("A30 /lookat with no name is no action",
          parse("/lookat", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A31 /shout overrides the composer range",
          is_send_chat(parse("/shout hello everyone",
                             LP_CHAT_TYPE_SAY),
                       "hello everyone", LP_CHAT_TYPE_SHOUT, 0));
    check("A32 /whisper overrides the composer range",
          is_send_chat(parse("/whisper quiet message",
                             LP_CHAT_TYPE_SHOUT),
                       "quiet message", LP_CHAT_TYPE_WHISPER, 0));
    check("A33 /say overrides the composer range",
          is_send_chat(parse("/say normal say", LP_CHAT_TYPE_SHOUT),
                       "normal say", LP_CHAT_TYPE_SAY, 0));
    check("A34 /shout with no argument is no action",
          parse("/shout", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A35 /me is sent verbatim, SAY, channel 0 (trap)",
          is_send_chat(parse("/me dances", LP_CHAT_TYPE_SAY),
                       "/me dances", LP_CHAT_TYPE_SAY, 0));
    check("A36 /<channel> <body> sets the channel",
          is_send_chat(parse("/42 activate", LP_CHAT_TYPE_SAY),
                       "activate", LP_CHAT_TYPE_SAY, 42));
    check("A37 bare /<digits> with no body is no action",
          parse("/42", LP_CHAT_TYPE_SAY).kind == LP_SLASH_NONE);
    check("A38 unknown /foo is sent as chat, never dropped",
          is_send_chat(parse("/foo bar", LP_CHAT_TYPE_SAY), "/foo bar",
                       LP_CHAT_TYPE_SAY, 0));
    check("A39 unparsable URL falls through to bare region",
          is_dest(parse("/tp https://example.com/x",
                        LP_CHAT_TYPE_SAY),
                  "https://example.com/x", 128, 128, 25));
    check("A40 out-of-range range type is treated as SAY",
          is_send_chat(parse("hello", 99), "hello", LP_CHAT_TYPE_SAY,
                       0));
    check("A41 NULL raw is LP_INVALID_ARGUMENT",
          [&]() {
              LpSlashCommand tmp;
              std::memset(&tmp, 0, sizeof(tmp));
              return lp_slash_parse(nullptr, LP_CHAT_TYPE_SAY, &tmp) ==
                     LP_INVALID_ARGUMENT;
          }());
    {
        LpSlashCommand tmp;
        check("A42 NULL out is LP_INVALID_ARGUMENT",
              lp_slash_parse("/tp 1 2 3", LP_CHAT_TYPE_SAY,
                             nullptr) == LP_INVALID_ARGUMENT);
        (void)tmp;
    }

    /* ---- §B wire constants + session verbs fail honestly ---- */
    check("B01 TerminateFriendship Low 300 -> 0xFFFF012C",
          LP_MSG_TERMINATE_FRIENDSHIP == 0xFFFF012C);
    check("B02 CreateInventoryItem Low 305 -> 0xFFFF0131",
          LP_MSG_CREATE_INVENTORY_ITEM_ID == 0xFFFF0131 &&
              LP_MSG_CREATE_INVENTORY_ITEM == 305);
    check("B03 GrantUserRights Low 320 -> 0xFFFF0140",
          LP_MSG_GRANT_USER_RIGHTS == 0xFFFF0140);
    check("B04 ChangeUserRights Low 321 -> 0xFFFF0141",
          LP_MSG_CHANGE_USER_RIGHTS == 0xFFFF0141);
    check("B05 SetStartLocationRequest Low 324 -> 0xFFFF0144",
          LP_MSG_SET_START_LOCATION_REQUEST == 0xFFFF0144);
    check("B06 UpdateCreateInventoryItem Low 267 -> 0xFFFF010B",
          LP_MSG_UPDATE_CREATE_INVENTORY_ITEM == 0xFFFF010B);
    check("B07 TeleportRequest IM dialog is 26",
          LP_IM_DIALOG_TELEPORT_REQUEST == 26);
    check("B08 chat type bytes: whisper 0, say 1, shout 2",
          LP_CHAT_TYPE_WHISPER == 0 && LP_CHAT_TYPE_SAY == 1 &&
              LP_CHAT_TYPE_SHOUT == 2);
    check("B09 friend rights bits 1/2/4",
          LP_FRIEND_RIGHT_ONLINE == 1 && LP_FRIEND_RIGHT_MAP == 2 &&
              LP_FRIEND_RIGHT_MODIFY == 4);
    check("B10 rights clamp keeps 1|2|4",
          lp_friend_rights_clamp(7) == 7);
    check("B11 rights clamp drops unknown bits",
          lp_friend_rights_clamp(0xFF) == 7 &&
              lp_friend_rights_clamp(2 | 8) == 2 &&
              lp_friend_rights_clamp(0) == 0);
    check("B12 send_chat fails honestly",
          lp_radar_send_chat("hi", LP_CHAT_TYPE_SAY, 0) ==
              LP_NOT_LINKED);
    check("B13 teleport_local fails honestly",
          lp_radar_teleport_local(128, 128, 30, 1) == LP_NOT_LINKED);
    check("B14 teleport_by_region_handle fails honestly",
          lp_radar_teleport_by_region_handle(
              lp_region_handle_for_grid(1000, 1001), 128, 128, 30,
              "Map Destination", 1) == LP_NOT_LINKED);
    check("B15 teleport_back/forward fail honestly",
          lp_radar_teleport_back() == LP_NOT_LINKED &&
              lp_radar_teleport_forward() == LP_NOT_LINKED);
    check("B16 teleport_to_avatar fails honestly",
          lp_radar_teleport_to_avatar("00000000-0000-0000-0000-"
                                      "000000000000") == LP_NOT_LINKED);
    check("B17 follow / auto-pilot / stop fail honestly",
          lp_radar_start_follow_avatar("00000000-0000-0000-0000-"
                                       "000000000000",
                                       nullptr, 2.5f) ==
                  LP_NOT_LINKED &&
              lp_radar_start_auto_pilot_to(180, 190, 30, "Plaza",
                                           2.0f) == LP_NOT_LINKED &&
              lp_radar_stop_auto_pilot("Stopped") == LP_NOT_LINKED);
    check("B18 request_teleport / friend ops fail honestly",
          lp_radar_request_teleport("00000000-0000-0000-0000-"
                                    "000000000000",
                                    "Can I join you?") ==
                  LP_NOT_LINKED &&
              lp_radar_remove_friend("00000000-0000-0000-0000-"
                                     "000000000000") == LP_NOT_LINKED &&
              lp_radar_grant_friend_rights(
                  "00000000-0000-0000-0000-000000000000", 7) ==
                  LP_NOT_LINKED);
    check("B19 set_home / create_landmark fail honestly",
          lp_radar_set_home_here() == LP_NOT_LINKED &&
              lp_radar_create_landmark_here(
                  nullptr, nullptr, nullptr, 0) == LP_NOT_LINKED);
    check("B20 send_chat NULL message is LP_INVALID_ARGUMENT",
          lp_radar_send_chat(nullptr, LP_CHAT_TYPE_SAY, 0) ==
              LP_INVALID_ARGUMENT);
    check("B21 teleport_local NaN coords are LP_INVALID_ARGUMENT",
          lp_radar_teleport_local(NAN, 128, 30, 1) ==
              LP_INVALID_ARGUMENT);
    check("B22 teleport_by_region_handle 0 is LP_INVALID_ARGUMENT",
          lp_radar_teleport_by_region_handle(0, 128, 128, 30,
                                            nullptr,
                                            1) == LP_INVALID_ARGUMENT);
    check("B23 create_landmark short tx buffer is LP_INVALID_ARGUMENT",
          [&]() {
              char short_buf[36];
              std::memset(short_buf, 0, sizeof(short_buf));
              return lp_radar_create_landmark_here(
                         nullptr, nullptr, short_buf,
                         sizeof(short_buf)) == LP_INVALID_ARGUMENT;
          }());
    check("B24 teleport_to_avatar NULL id is LP_INVALID_ARGUMENT",
          lp_radar_teleport_to_avatar(nullptr) ==
              LP_INVALID_ARGUMENT);

    /* ---- §C teleport history state machine ---- */
    {
        LpTeleportHistory h;
        lp_teleport_history_init(&h);
        const int64_t handle_a = lp_region_handle_for_grid(1000, 1001);
        const int64_t handle_b = lp_region_handle_for_grid(1000, 1002);
        LpTeleportHistoryEntry a = entry("Ahern", handle_a, 128, 128, 30);
        LpTeleportHistoryEntry b = entry("Ahern", handle_a, 200, 200, 30);
        LpTeleportHistoryEntry c = entry("Ahern", handle_b, 10, 10, 30);
        LpTeleportHistoryEntry d = entry("Ahern", handle_a, 50, 50, 30);
        LpTeleportHistoryEntry out;
        check("C01 fresh history cannot go back or forward",
              lp_teleport_history_can_go_back(&h) == 0 &&
                  lp_teleport_history_can_go_forward(&h) == 0);
        check("C02 back on an empty history returns 0",
              lp_teleport_history_back(&h, nullptr, &out) == 0);
        check("C03 record first departure enables Back",
              lp_teleport_history_record(&h, &a) == LP_OK &&
                  lp_teleport_history_can_go_back(&h) == 1);
        check("C04 dedupe: same spot within 1 m does not push",
              [&]() {
                  LpTeleportHistoryEntry near =
                      entry("Ahern", handle_a, 128.4f, 128.4f, 30.4f);
                  return lp_teleport_history_record(&h, &near) ==
                             LP_OK &&
                         h.back_count == 1;
              }());
        check("C05 dedupe: same region, 1 m away, pushes",
              lp_teleport_history_record(&h, &b) == LP_OK &&
                  h.back_count == 2);
        check("C06 back pops the last entry, pushes current forward",
              lp_teleport_history_back(&h, &c, &out) == 1 &&
                  feq(out.x, 200, 0.001f) && h.back_count == 1 &&
                  h.forward_count == 1 &&
                  lp_teleport_history_can_go_forward(&h) == 1);
        check("C07 forward pops the forward entry, pushes current back",
              lp_teleport_history_forward(&h, &d, &out) == 1 &&
                  feq(out.x, 10, 0.001f) && h.back_count == 2 &&
                  h.forward_count == 0);
        check("C08 a new departure clears the forward stack",
              lp_teleport_history_back(&h, &c, &out) == 1 &&
                  h.forward_count == 1 &&
                  lp_teleport_history_record(&h, &a) == LP_OK &&
                  h.forward_count == 0);
        check("C09 NULL snapshot records nothing",
              lp_teleport_history_record(&h, nullptr) == LP_OK);
        check("C10 NULL history is LP_INVALID_ARGUMENT",
              lp_teleport_history_record(nullptr, &a) ==
                  LP_INVALID_ARGUMENT);
        /* Cap: 33 distinct departures keep the last 32. */
        LpTeleportHistory h2;
        lp_teleport_history_init(&h2);
        for (int i = 0; i < 33; i++) {
            LpTeleportHistoryEntry e = entry(
                "Ahern", handle_a, 10.0f + 2.0f * i, 10, 30);
            lp_teleport_history_record(&h2, &e);
        }
        check("C11 33 departures cap the back stack at 32",
              h2.back_count == 32);
        check("C12 the cap drops the OLDEST entry",
              feq(h2.back[0].x, 12.0f, 0.001f) &&
                  feq(h2.back[31].x, 74.0f, 0.001f));
        check("C13 forward stack caps at 32 too",
              [&]() {
                  LpTeleportHistory h3;
                  lp_teleport_history_init(&h3);
                  for (int i = 0; i < 33; i++) {
                      LpTeleportHistoryEntry e = entry(
                          "Ahern", handle_a, 10.0f + 2.0f * i, 10, 30);
                      lp_teleport_history_record(&h3, &e);
                  }
                  LpTeleportHistoryEntry cur =
                      entry("Ahern", handle_b, 1, 1, 30);
                  for (int i = 0; i < 33; i++)
                      lp_teleport_history_back(&h3, &cur, &out);
                  return h3.forward_count == 32 &&
                         h3.back_count == 0;
              }());
    }

    /* ---- §D Auto-Pilot step + stop clamp ---- */
    {
        LpAutoPilotStep s;
        check("D01 far walk: forward, fast, yaw east, no fly",
              lp_auto_pilot_step(128, 128, 30, 140, 128, 30, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  s.forward == 1 && s.fast == 1 && s.fly == 0 &&
                  s.up == 0 && s.arrived == 0 &&
                  feq(s.yaw, 0.0f, 0.001f));
        check("D02 diagonal walk yaw is atan2(dy, dx)",
              lp_auto_pilot_step(128, 128, 30, 140, 140, 30, 2.5f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  feq(s.yaw, 0.78539816f, 0.001f) &&
                  s.forward == 1);
        check("D03 walk arrival inside stop distance",
              lp_auto_pilot_step(128, 128, 30, 129, 128, 30, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  s.arrived == 1 && s.forward == 0 && s.up == 0 &&
                  s.fly == 0);
        check("D04 walk arrival needs |dz| <= 3.5 too",
              lp_auto_pilot_step(128, 128, 30, 129, 128, 34, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  s.arrived == 0 && s.fly == 0 && s.up == 0 &&
                  s.forward == 0);
        check("D05 climb: |dz| > 4 flies up",
              lp_auto_pilot_step(128, 128, 30, 128, 128, 40, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  s.fly == 1 && s.up == 1 && s.forward == 0 &&
                  s.arrived == 0);
        check("D06 descend: |dz| > 4 flies down",
              lp_auto_pilot_step(128, 128, 40, 128, 128, 30, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  s.fly == 1 && s.up == -1);
        check("D07 follow in range faces the target, pauses",
              lp_auto_pilot_step(128, 128, 30, 129, 128, 30, 2.5f,
                                 1.0f, LP_AUTOPILOT_FOLLOWING,
                                 &s) == LP_OK &&
                  s.facing_only == 1 && s.arrived == 0 &&
                  s.forward == 0 && feq(s.yaw, 0.0f, 0.001f));
        check("D08 follow far away walks fast after the target",
              lp_auto_pilot_step(128, 128, 30, 140, 140, 30, 2.5f,
                                 0.0f, LP_AUTOPILOT_FOLLOWING,
                                 &s) == LP_OK &&
                  s.facing_only == 0 && s.forward == 1 &&
                  s.fast == 1);
        check("D09 yaw falls back to body yaw when on top of target",
              lp_auto_pilot_step(128, 128, 30, 128.01f, 128, 30,
                                 2.0f, 1.25f, LP_AUTOPILOT_WALKING_TO,
                                 &s) == LP_OK &&
                  feq(s.yaw, 1.25f, 0.001f));
        check("D10 follow stop clamps 1..10 m",
              feq(lp_auto_pilot_clamp_stop_distance(0.5f, 1), 1.0f,
                  0.001f) &&
                  feq(lp_auto_pilot_clamp_stop_distance(20.0f, 1),
                      10.0f, 0.001f) &&
                  feq(lp_auto_pilot_clamp_stop_distance(5.0f, 1),
                      5.0f, 0.001f));
        check("D11 walk stop clamps 0.8..10 m",
              feq(lp_auto_pilot_clamp_stop_distance(0.5f, 0), 0.8f,
                  0.001f) &&
                  feq(lp_auto_pilot_clamp_stop_distance(20.0f, 0),
                      10.0f, 0.001f));
        check("D12 NaN stop distance clamps to the minimum",
              feq(lp_auto_pilot_clamp_stop_distance(NAN, 1), 1.0f,
                  0.001f));
        check("D13 invalid mode is LP_INVALID_ARGUMENT",
              lp_auto_pilot_step(128, 128, 30, 140, 128, 30, 2.0f,
                                 0.0f, 99, &s) ==
                  LP_INVALID_ARGUMENT);
        check("D14 NULL step out is LP_INVALID_ARGUMENT",
              lp_auto_pilot_step(128, 128, 30, 140, 128, 30, 2.0f,
                                 0.0f, LP_AUTOPILOT_WALKING_TO,
                                 nullptr) == LP_INVALID_ARGUMENT);
    }

    /* ---- §E map / radar coordinate mapping (trunk test vectors) ---- */
    {
        float x = 0, y = 0;
        check("E01 tile tap centre -> (128, 128)",
              lp_map_tile_tap_to_local_coords(50, 50, 100, 100, &x,
                                             &y) == LP_OK &&
                  feq(x, 128, 0.001f) && feq(y, 128, 0.001f));
        check("E02 tile tap top-left clamps to (1, 254), north up",
              lp_map_tile_tap_to_local_coords(0, 0, 100, 100, &x,
                                             &y) == LP_OK &&
                  feq(x, 1, 0.001f) && feq(y, 254, 0.001f));
        check("E03 tile tap bottom-right clamps to (254, 1)",
              lp_map_tile_tap_to_local_coords(100, 100, 100, 100, &x,
                                             &y) == LP_OK &&
                  feq(x, 254, 0.001f) && feq(y, 1, 0.001f));
        check("E04 tile tap NULL out is LP_INVALID_ARGUMENT",
              lp_map_tile_tap_to_local_coords(50, 50, 100, 100,
                                             nullptr,
                                             &y) == LP_INVALID_ARGUMENT);
        int64_t handle = lp_region_handle_for_grid(1000, 1001);
        check("E05 region handle encodes grid 1000/1001",
              (handle >> 32) == 1000L * 256L &&
                  (handle & 0xFFFFFFFFLL) == 1001L * 256L);
        check("E06 region handle for grid 0/0 is 0",
              lp_region_handle_for_grid(0, 0) == 0);
        check("E07 region (64, 192) -> canvas (64, 64), north up",
              lp_radar_region_to_canvas(64, 192, 256, 256, &x,
                                       &y) == LP_OK &&
                  feq(x, 64, 0.01f) && feq(y, 64, 0.01f));
        check("E08 canvas (64, 64) -> region (64, 192), round-trip",
              lp_radar_canvas_to_region(64, 64, 256, 256, &x,
                                       &y) == LP_OK &&
                  feq(x, 64, 0.01f) && feq(y, 192, 0.01f));
        check("E09 canvas coords clamp to 0..256",
              lp_radar_canvas_to_region(-10, 300, 256, 256, &x,
                                       &y) == LP_OK &&
                  feq(x, 0, 0.001f) && feq(y, 0, 0.001f) &&
                  lp_radar_canvas_to_region(300, -10, 256, 256, &x,
                                           &y) == LP_OK &&
                  feq(x, 256, 0.001f) && feq(y, 256, 0.001f));
        const float xs[2] = {64, 200};
        const float ys[2] = {192, 40};
        check("E10 hit test finds the near dot (trunk vector)",
              lp_radar_hit_test(68, 66, 256, 256, xs, ys, 2, 20) == 0);
        check("E11 hit test misses the empty middle",
              lp_radar_hit_test(128, 128, 256, 256, xs, ys, 2, 20) ==
                  -1);
        const float tie_xs[2] = {64, 64};
        const float tie_ys[2] = {192, 192};
        check("E12 hit test tie goes to the later avatar",
              lp_radar_hit_test(64, 64, 256, 256, tie_xs, tie_ys, 2,
                               20) == 1);
        check("E13 hit test NULL arrays return -1",
              lp_radar_hit_test(64, 64, 256, 256, nullptr, ys, 2,
                               20) == -1);
    }

    /* ---- §F aurora normal transform (c1c850b5 GLSL, verbatim) ---- */
    {
        const float ident[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                 0, 0, 1, 0, 0, 0, 0, 1};
        const float scale2[16] = {2, 0, 0, 0, 0, 1, 0, 0,
                                  0, 0, 1, 0, 0, 0, 0, 1};
        const float rot_z90[16] = {0, 1, 0, 0, -1, 0, 0, 0,
                                   0, 0, 1, 0, 0,  0, 0, 1};
        const float zero[16] = {0};
        float out[3] = {0, 0, 0};
        const float n_up[3] = {0, 0, 1};
        const float n_x[3] = {1, 0, 0};
        const float n_diag[3] = {0.70710678f, 0.70710678f, 0};
        check("F01 identity leaves the normal alone",
              lp_aurora_transform_normal(ident, n_up, out) == LP_OK &&
                  feq(out[0], 0, 0.001f) && feq(out[1], 0, 0.001f) &&
                  feq(out[2], 1, 0.001f));
        check("F02 identity maps +X to +X",
              lp_aurora_transform_normal(ident, n_x, out) == LP_OK &&
                  feq(out[0], 1, 0.001f) && feq(out[1], 0, 0.001f) &&
                  feq(out[2], 0, 0.001f));
        check("F03 uniform scale leaves the normal alone",
              lp_aurora_transform_normal(scale2, n_up, out) == LP_OK &&
                  feq(out[2], 1, 0.001f));
        check("F04 non-uniform scale uses inverse-transpose",
              lp_aurora_transform_normal(scale2, n_diag, out) ==
                      LP_OK &&
                  feq(out[0], 0.4472136f, 0.001f) &&
                  feq(out[1], 0.8944272f, 0.001f) &&
                  feq(out[2], 0, 0.001f));
        check("F05 +90 deg Z rotation maps +X to +Y",
              lp_aurora_transform_normal(rot_z90, n_x, out) == LP_OK &&
                  feq(out[0], 0, 0.001f) && feq(out[1], 1, 0.001f) &&
                  feq(out[2], 0, 0.001f));
        check("F06 singular matrix falls back to (0, 0, 1)",
              lp_aurora_transform_normal(zero, n_x, out) == LP_OK &&
                  feq(out[0], 0, 0.001f) && feq(out[1], 0, 0.001f) &&
                  feq(out[2], 1, 0.001f));
        const float n_zero[3] = {0, 0, 0};
        check("F07 zero normal falls back to (0, 0, 1)",
              lp_aurora_transform_normal(ident, n_zero, out) ==
                      LP_OK &&
                  feq(out[2], 1, 0.001f));
        check("F08 NULL args are LP_INVALID_ARGUMENT",
              lp_aurora_transform_normal(nullptr, n_x, out) ==
                      LP_INVALID_ARGUMENT &&
                  lp_aurora_transform_normal(ident, nullptr, out) ==
                      LP_INVALID_ARGUMENT &&
                  lp_aurora_transform_normal(ident, n_x, nullptr) ==
                      LP_INVALID_ARGUMENT);
        /* d6a4cc1c guard-boundary pin (the trunk's GlesEngineTest
         * :165 "transformedLength > 1e-5"): diag(a, 1, 1) with
         * n = (0, 1, 0) gives transformedLength = a exactly
         * (cofactor ca = a), so a = 2e-5 normalises and a = 5e-6
         * falls back. Column-major diag(a, 1, 1). */
        const float thin_above[16] = {2e-5f, 0, 0, 0, 0, 1, 0, 0,
                                      0,    0, 1, 0, 0, 0, 0, 1};
        const float thin_below[16] = {5e-6f, 0, 0, 0, 0, 1, 0, 0,
                                      0,    0, 1, 0, 0, 0, 0, 1};
        const float n_y[3] = {0, 1, 0};
        check("F09 transformedLength 2e-5 > 1e-5 normalises",
              lp_aurora_transform_normal(thin_above, n_y, out) ==
                      LP_OK &&
                  feq(out[0], 0, 0.001f) && feq(out[1], 1, 0.001f) &&
                  feq(out[2], 0, 0.001f));
        check("F10 transformedLength 5e-6 < 1e-5 falls back",
              lp_aurora_transform_normal(thin_below, n_y, out) ==
                      LP_OK &&
                  feq(out[0], 0, 0.001f) && feq(out[1], 0, 0.001f) &&
                  feq(out[2], 1, 0.001f));
    }

    /* ---- §G teleport-to-avatar offset, home look-at, landmark names ---- */
    {
        float x = 0, y = 0, z = 0;
        check("G01 offset 1.5 m toward the viewer",
              lp_radar_teleport_to_avatar_offset(128, 128, 140, 128,
                                                30, &x, &y,
                                                &z) == LP_OK &&
                  feq(x, 138.5f, 0.001f) && feq(y, 128, 0.001f) &&
                  feq(z, 30, 0.001f));
        check("G02 offset at zero distance is (-1.5, 0)",
              lp_radar_teleport_to_avatar_offset(128, 128, 128, 128,
                                                30, &x, &y,
                                                &z) == LP_OK &&
                  feq(x, 126.5f, 0.001f) && feq(y, 128, 0.001f));
        check("G03 offset clamps the destination to 1..255 / 1..4095",
              lp_radar_teleport_to_avatar_offset(255, 255, 254.9f,
                                                254.9f, 4095, &x, &y,
                                                &z) == LP_OK &&
                  feq(x, 255, 0.001f) && feq(y, 255, 0.001f) &&
                  feq(z, 4095, 0.001f));
        check("G04 NULL offset out is LP_INVALID_ARGUMENT",
              lp_radar_teleport_to_avatar_offset(128, 128, 140, 128,
                                                30, nullptr, &y,
                                                &z) ==
                  LP_INVALID_ARGUMENT);
        check("G05 home lookAt from yaw 0 is (1, 0, 0)",
              lp_radar_look_at_from_yaw(0.0f, &x, &y, &z) == LP_OK &&
                  feq(x, 1, 0.001f) && feq(y, 0, 0.001f) &&
                  feq(z, 0, 0.001f));
        check("G06 home lookAt from yaw pi/2 is (0, 1, 0)",
              lp_radar_look_at_from_yaw(1.5707963f, &x, &y,
                                       &z) == LP_OK &&
                  feq(x, 0, 0.001f) && feq(y, 1, 0.001f));
        char buf[256];
        check("G07 landmark name with a parcel",
              lp_radar_landmark_default_name("Club Dock", "Ahern",
                                            128, 128, 25, buf,
                                            sizeof(buf)) == 0 &&
                  streq(buf, "Club Dock, Ahern (128, 128, 25)"));
        check("G08 landmark name without a parcel",
              lp_radar_landmark_default_name(nullptr, "Ahern", 128,
                                            128, 25, buf,
                                            sizeof(buf)) == 0 &&
                  streq(buf, "Ahern (128, 128, 25)"));
        check("G09 landmark name falls back to Region",
              lp_radar_landmark_default_name(nullptr, nullptr, 128,
                                            128, 25, buf,
                                            sizeof(buf)) == 0 &&
                  streq(buf, "Region (128, 128, 25)"));
        check("G10 landmark description is sim + coords",
              lp_radar_landmark_default_description(
                  "Ahern", 128, 128, 25, buf, sizeof(buf)) == 0 &&
                  streq(buf, "Ahern (128, 128, 25)"));
        check("G11 short landmark buffer fails and empties out",
              lp_radar_landmark_default_name("Club Dock", "Ahern",
                                            128, 128, 25, buf,
                                            10) == 1 &&
                  buf[0] == '\0');
    }

    std::printf("radar_parity: %d checks, %d failures\n", checks,
                failures);
    return failures ? 1 : 0;
}
