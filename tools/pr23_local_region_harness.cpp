/*
 * pr23_local_region_harness — non-Qt check of the PR #23
 * on-device local region simulator surface (mirror cycle 180,
 * Dec 5, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, merge b9b7629c (PR #23,
 * first parent e70ddb41, 4 commits, 11 files +1042/-39):
 * core/.../sim/LocalGridServer.kt (+655, new),
 * app/.../LocalGridService.kt (+158, new),
 * core/.../login/Login.kt (+12/-6, Grid.LOCAL),
 * core/.../login/XmlRpc.kt (+37/-11),
 * app/.../data/Prefs.kt (+24/-1),
 * app/.../ui/MoreScreens.kt (+117, settings panel),
 * app/.../ui/LoginScreen.kt (+1/-4),
 * core/.../LocalGridServerTest.kt (+167, new, 3 tests),
 * core/.../LoginTest.kt (+7).
 * The full diff is saved in goal hidden_files
 * scratch-c180-linux/ (pr23-compare.json + c180-patch-*.txt).
 * Every vector below is transcribed from those files;
 * nothing is invented.
 *
 * SPDX-License-Identifier: MIT
 *
 * Pure helpers (name normalisation, private-LAN test, URL
 * building, legacy-key migration, invite-code shape,
 * movement math, avatar local-id, region handle, chat cap,
 * scene objects, inventory skeleton) are computed FOR REAL
 * by the stub — a failure is a real contract failure.
 * Session verbs return LP_NOT_LINKED against the stub (the
 * base export is the follow-up); the harness asserts exactly
 * that, never a faked live result. The Qt 6 consumption
 * (settings panel, keyboard-first Tab/Enter/Esc, resizable
 * window, XDG config, systemd user unit / tray indicator
 * for the hosted lifecycle) is specified in
 * docs/PR23-LOCAL-REGION-PARAMETERS.md, not probed here
 * (no Qt 6 on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - "mock" is NOT a grid anymore: Grid.ALL contains
 *   LOCAL ("local"), never "mock"; byKey("mock") returns
 *   LOCAL, and the saved key migrates "mock" -> "local"
 *   (the Android Prefs.gridKey getter rewrites it);
 * - the invite code is 8 decimal digits, zero-padded,
 *   SHARED not per-account, and used as the login
 *   PASSWORD; a wrong code answers reason "key" and the
 *   client maps it to LoginFailure "bad_credentials";
 * - names are normalised by trim -> strip -> trim ->
 *   take(31); a blank name falls back to "Resident" /
 *   "Visitor" — the fallback is NOT trimmed or stripped;
 * - the terrain is FLAT at 24 m: every one of the 256
 *   LayerData patches carries the same height, and z is
 *   RESET to 25.0 on every AgentUpdate — no flying, no
 *   jumping, no terrain following;
 * - movement is a bitmask, not a vector: opposite
 *   directions cancel (the trunk applies += then -=);
 *   the run step (1.0 m) needs the 0x400 bit, else 0.35 m;
 * - the avatar local id masks the agent id to 15 bits:
 *   40 + (lsb & 0x7FFF) — high bits are DISCARDED, so two
 *   different agent ids can share a local id;
 * - the region handle is (REGION_X*256 << 32) |
 *   (REGION_Y*256) with REGION_X = REGION_Y = 1000;
 * - the event queue NEVER pushes an event: it long-polls
 *   8 s and answers id 1 with an empty events list;
 * - the inventory skeleton ids are deterministic
 *   nameUUIDs computed base-side — this contract pins
 *   only names, types and parents, never the UUIDs;
 * - scripts, physics, uploads and crossings are NOT
 *   implemented in PR #23 — that is the trunk's own
 *   statement, not a gap to fill in this contract.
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

static void check_f(const char* name, float got, float want) {
    checks++;
    int ok = got == want;
    std::printf("  [%s] %s (got %g, want %g)\n",
                ok ? "ok" : "FAIL", name,
                static_cast<double>(got), static_cast<double>(want));
    if (!ok) failures++;
}

int main() {
    char buf[256];
    char buf2[64];
    int32_t v;
    float dx, dy, ox, oy, oz;

    /* ---- V-NAME: name normalisation (LocalGridServer.normalizeName) ---- */
    check("V-NAME-1 clean name passes through",
          lp_local_region_normalize_name("Ada Resident", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-1 value", buf, "Ada Resident");
    check("V-NAME-2 surrounding spaces trimmed",
          lp_local_region_normalize_name("  Ada Resident  ", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-2 value", buf, "Ada Resident");
    check("V-NAME-3 disallowed characters stripped",
          lp_local_region_normalize_name("Ada! Resident?", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-3 value", buf, "Ada Resident");
    check("V-NAME-4 angle bracket stripped (parseName trap)",
          lp_local_region_normalize_name("A<b c", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-4 value", buf, "Ab c");
    check("V-NAME-5 empty input falls back",
          lp_local_region_normalize_name("", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-5 value", buf, "Resident");
    check("V-NAME-6 spaces-only input falls back",
          lp_local_region_normalize_name("   ", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-6 value", buf, "Resident");
    check("V-NAME-7 all-disallowed input falls back",
          lp_local_region_normalize_name("!!!", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-7 value", buf, "Resident");
    check("V-NAME-8 NULL input falls back",
          lp_local_region_normalize_name(nullptr, "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-8 value", buf, "Resident");
    check("V-NAME-9 36-char name truncated to 31",
          lp_local_region_normalize_name("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789",
                                        "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-9 value", buf, "ABCDEFGHIJKLMNOPQRSTUVWXYZ01234");
    check("V-NAME-10 apostrophe and hyphen kept",
          lp_local_region_normalize_name("O'Brien-Smith", "Resident", buf, sizeof(buf)) == 0);
    check_str("V-NAME-10 value", buf, "O'Brien-Smith");
    check("V-NAME-11 NULL fallback -> error",
          lp_local_region_normalize_name("Ada", nullptr, buf, sizeof(buf)) == 1);
    check("V-NAME-12 NULL out -> error",
          lp_local_region_normalize_name("Ada", "Resident", nullptr, sizeof(buf)) == 1);
    check("V-NAME-13 fallback does not fit the buffer -> error",
          lp_local_region_normalize_name("", "Resident", buf, 4) == 1);
    check("V-NAME-14 last-name fallback is Visitor",
          lp_local_region_normalize_name("", "Visitor", buf, sizeof(buf)) == 0);
    check_str("V-NAME-14 value", buf, "Visitor");

    /* ---- V-LAN: private LAN address test (LocalGridService.isPrivateLanAddress) ---- */
    check("V-LAN-1 10.0.0.1 is private", lp_local_region_is_private_lan_address("10.0.0.1") == 1);
    check("V-LAN-2 10.255.255.255 is private", lp_local_region_is_private_lan_address("10.255.255.255") == 1);
    check("V-LAN-3 172.16.0.1 is private", lp_local_region_is_private_lan_address("172.16.0.1") == 1);
    check("V-LAN-4 172.31.255.255 is private", lp_local_region_is_private_lan_address("172.31.255.255") == 1);
    check("V-LAN-5 192.168.1.1 is private", lp_local_region_is_private_lan_address("192.168.1.1") == 1);
    check("V-LAN-6 172.15.0.1 is NOT private", lp_local_region_is_private_lan_address("172.15.0.1") == 0);
    check("V-LAN-7 172.32.0.1 is NOT private", lp_local_region_is_private_lan_address("172.32.0.1") == 0);
    check("V-LAN-8 8.8.8.8 is NOT private", lp_local_region_is_private_lan_address("8.8.8.8") == 0);
    check("V-LAN-9 loopback is NOT a LAN address", lp_local_region_is_private_lan_address("127.0.0.1") == 0);
    check("V-LAN-10 1.2.3.4 is NOT private", lp_local_region_is_private_lan_address("1.2.3.4") == 0);
    check("V-LAN-11 empty is NOT private", lp_local_region_is_private_lan_address("") == 0);
    check("V-LAN-12 NULL is NOT private", lp_local_region_is_private_lan_address(nullptr) == 0);
    check("V-LAN-13 three octets rejected", lp_local_region_is_private_lan_address("10.0.0") == 0);
    check("V-LAN-14 five octets rejected", lp_local_region_is_private_lan_address("10.0.0.1.2") == 0);
    check("V-LAN-15 octet 256 rejected", lp_local_region_is_private_lan_address("10.0.0.256") == 0);
    check("V-LAN-16 non-digit octet rejected", lp_local_region_is_private_lan_address("10.0.0.x") == 0);
    check("V-LAN-17 trailing space rejected", lp_local_region_is_private_lan_address("192.168.0.1 ") == 0);

    /* ---- V-URL: endpoint URL builders (LocalGridServer.Endpoint) ---- */
    check("V-URL-1 loopback login URL",
          lp_local_region_login_url("127.0.0.1", 19000, buf, sizeof(buf)) == 0);
    check_str("V-URL-1 value", buf, "http://127.0.0.1:19000/login");
    check("V-URL-2 LAN login URL",
          lp_local_region_login_url("192.168.1.5", 19000, buf, sizeof(buf)) == 0);
    check_str("V-URL-2 value", buf, "http://192.168.1.5:19000/login");
    check("V-URL-3 port 0 -> error",
          lp_local_region_login_url("127.0.0.1", 0, buf, sizeof(buf)) == 1);
    check("V-URL-4 port 65536 -> error",
          lp_local_region_login_url("127.0.0.1", 65536, buf, sizeof(buf)) == 1);
    check("V-URL-5 NULL host -> error",
          lp_local_region_login_url(nullptr, 19000, buf, sizeof(buf)) == 1);
    check("V-URL-6 grid-info URL",
          lp_local_region_grid_info_url("127.0.0.1", 19000, buf, sizeof(buf)) == 0);
    check_str("V-URL-6 value", buf, "http://127.0.0.1:19000/get_grid_info");
    check("V-URL-7 buffer too small -> error",
          lp_local_region_login_url("127.0.0.1", 19000, buf, 10) == 1);

    /* ---- V-KEY: grid key rules (Login.kt, PR #23) ---- */
    check("V-KEY-1 \"local\" is the local grid key",
          lp_local_region_is_local_grid_key("local") == 1);
    check("V-KEY-2 \"mock\" is NOT a grid key anymore",
          lp_local_region_is_local_grid_key("mock") == 0);
    check("V-KEY-3 \"agni\" is not local",
          lp_local_region_is_local_grid_key("agni") == 0);
    check("V-KEY-4 NULL is not local",
          lp_local_region_is_local_grid_key(nullptr) == 0);
    check("V-KEY-5 \"LOCAL\" is not local (case-sensitive)",
          lp_local_region_is_local_grid_key("LOCAL") == 0);
    check("V-KEY-6 legacy \"mock\" migrates to \"local\"",
          lp_local_region_grid_key_for_legacy("mock", buf, sizeof(buf)) == 0);
    check_str("V-KEY-6 value", buf, "local");
    check("V-KEY-7 \"local\" passes through unchanged",
          lp_local_region_grid_key_for_legacy("local", buf, sizeof(buf)) == 0);
    check_str("V-KEY-7 value", buf, "local");
    check("V-KEY-8 \"agni\" passes through unchanged",
          lp_local_region_grid_key_for_legacy("agni", buf, sizeof(buf)) == 0);
    check_str("V-KEY-8 value", buf, "agni");
    check("V-KEY-9 NULL key -> error",
          lp_local_region_grid_key_for_legacy(nullptr, buf, sizeof(buf)) == 1);
    check("V-KEY-10 empty key passes through as empty",
          lp_local_region_grid_key_for_legacy("", buf, sizeof(buf)) == 0);
    check_str("V-KEY-10 value", buf, "");

    /* ---- V-CODE: invite-code shape (Prefs.localGridAccessCode) ---- */
    check("V-CODE-1 the test invite code is well-formed",
          lp_local_region_invite_code_is_wellformed("73190428") == 1);
    check("V-CODE-2 all-zero code is well-formed (shape only)",
          lp_local_region_invite_code_is_wellformed("00000000") == 1);
    check("V-CODE-3 seven digits rejected",
          lp_local_region_invite_code_is_wellformed("1234567") == 0);
    check("V-CODE-4 nine digits rejected",
          lp_local_region_invite_code_is_wellformed("123456789") == 0);
    check("V-CODE-5 letter rejected",
          lp_local_region_invite_code_is_wellformed("7319042a") == 0);
    check("V-CODE-6 empty rejected",
          lp_local_region_invite_code_is_wellformed("") == 0);
    check("V-CODE-7 NULL rejected",
          lp_local_region_invite_code_is_wellformed(nullptr) == 0);

    /* ---- V-MOVE: movement math (LocalGridServer.movePeer) ---- */
    check_f("V-MOVE-1 walk step is 0.35", lp_local_region_move_step(0), 0.35f);
    check_f("V-MOVE-2 run step is 1.0", lp_local_region_move_step(0x400), 1.0f);
    check_f("V-MOVE-3 run + forward step is 1.0", lp_local_region_move_step(0x401), 1.0f);
    check("V-MOVE-4 forward delta",
          lp_local_region_move_delta(0x1, &dx, &dy) == 0);
    check_f("V-MOVE-4 dx", dx, 0.35f);
    check_f("V-MOVE-4 dy", dy, 0.0f);
    check("V-MOVE-5 back delta",
          lp_local_region_move_delta(0x2, &dx, &dy) == 0);
    check_f("V-MOVE-5 dx", dx, -0.35f);
    check("V-MOVE-6 left delta (+y)",
          lp_local_region_move_delta(0x4, &dx, &dy) == 0);
    check_f("V-MOVE-6 dy", dy, 0.35f);
    check("V-MOVE-7 right delta (-y)",
          lp_local_region_move_delta(0x8, &dx, &dy) == 0);
    check_f("V-MOVE-7 dy", dy, -0.35f);
    check("V-MOVE-8 forward + back cancel",
          lp_local_region_move_delta(0x1 | 0x2, &dx, &dy) == 0);
    check_f("V-MOVE-8 dx", dx, 0.0f);
    check("V-MOVE-9 left + right cancel",
          lp_local_region_move_delta(0x4 | 0x8, &dx, &dy) == 0);
    check_f("V-MOVE-9 dy", dy, 0.0f);
    check("V-MOVE-10 run forward delta is 1.0",
          lp_local_region_move_delta(0x400 | 0x1, &dx, &dy) == 0);
    check_f("V-MOVE-10 dx", dx, 1.0f);
    check("V-MOVE-11 no bits, no movement",
          lp_local_region_move_delta(0, &dx, &dy) == 0);
    check_f("V-MOVE-11 dx", dx, 0.0f);
    check_f("V-MOVE-11 dy", dy, 0.0f);
    check("V-MOVE-12 NULL dx -> error",
          lp_local_region_move_delta(0x1, nullptr, &dy) == 1);
    check("V-MOVE-13 spawn position unchanged by clamp",
          lp_local_region_clamp_position(128.0f, 128.0f, &ox, &oy, &oz) == 0);
    check_f("V-MOVE-13 x", ox, 128.0f);
    check_f("V-MOVE-13 y", oy, 128.0f);
    check_f("V-MOVE-13 z is terrain + 1", oz, 25.0f);
    check("V-MOVE-14 below-minimum clamps to 1",
          lp_local_region_clamp_position(0.0f, 0.0f, &ox, &oy, &oz) == 0);
    check_f("V-MOVE-14 x", ox, 1.0f);
    check_f("V-MOVE-14 y", oy, 1.0f);
    check("V-MOVE-15 above-maximum clamps to 255",
          lp_local_region_clamp_position(300.0f, -5.0f, &ox, &oy, &oz) == 0);
    check_f("V-MOVE-15 x", ox, 255.0f);
    check_f("V-MOVE-15 y", oy, 1.0f);
    check("V-MOVE-16 boundary values kept",
          lp_local_region_clamp_position(1.0f, 255.0f, &ox, &oy, &oz) == 0);
    check_f("V-MOVE-16 x", ox, 1.0f);
    check_f("V-MOVE-16 y", oy, 255.0f);
    check("V-MOVE-17 NULL out -> error",
          lp_local_region_clamp_position(128.0f, 128.0f, nullptr, &oy, &oz) == 1);

    /* ---- V-AVATAR: avatar local id (LocalGridServer.avatarUpdate) ---- */
    check("V-AVATAR-1 lsb 0 -> local id 40",
          lp_local_region_avatar_local_id(0) == 40);
    check("V-AVATAR-2 lsb 0x7FFF -> 40 + 32767",
          lp_local_region_avatar_local_id(0x7FFF) == 32807);
    check("V-AVATAR-3 bit 15 is masked out",
          lp_local_region_avatar_local_id(0x8000) == 40);
    check("V-AVATAR-4 all bits set -> 40 + 32767",
          lp_local_region_avatar_local_id(-1) == 32807);
    check("V-AVATAR-5 high bits above 15 are discarded",
          lp_local_region_avatar_local_id(0x10000) == 40);
    check("V-AVATAR-6 lsb 0x7FFE -> 40 + 32766",
          lp_local_region_avatar_local_id(0x7FFE) == 32806);

    /* ---- V-HANDLE: region handle (sendInitialRegion) ---- */
    check("V-HANDLE-1 local region handle",
          lp_local_region_region_handle(1000, 1000) == 1099511628032000ULL);
    check("V-HANDLE-2 origin handle is 0",
          lp_local_region_region_handle(0, 0) == 0ULL);
    check("V-HANDLE-3 (1, 2) handle",
          lp_local_region_region_handle(1, 2) == 1099511628288ULL);

    /* ---- V-CHAT: chat cap (handlePacket ChatFromViewer) ---- */
    check("V-CHAT-1 empty text stays 0",
          lp_local_region_chat_visible_length(0) == 0);
    check("V-CHAT-2 1024 stays 1024",
          lp_local_region_chat_visible_length(1024) == 1024);
    check("V-CHAT-3 1025 truncates to 1024",
          lp_local_region_chat_visible_length(1025) == 1024);
    check("V-CHAT-4 5000 truncates to 1024",
          lp_local_region_chat_visible_length(5000) == 1024);
    check("V-CHAT-5 negative length -> 0",
          lp_local_region_chat_visible_length(-1) == 0);
    check("V-CHAT-6 short text unchanged",
          lp_local_region_chat_visible_length(100) == 100);

    /* ---- V-SCENE: the four starter prims (LocalGridServer.SCENE_OBJECTS) ---- */
    {
        LpLocalRegionSceneObject obj;
        check("V-SCENE-1 prim 1",
              lp_local_region_scene_object(0, &obj) == 0 && obj.local_id == 1);
        check_f("V-SCENE-1 x", obj.x, 128.0f);
        check_f("V-SCENE-1 y", obj.y, 128.0f);
        check_f("V-SCENE-1 z", obj.z, 25.0f);
        check_f("V-SCENE-1 sx", obj.sx, 2.0f);
        check_f("V-SCENE-1 sy", obj.sy, 2.0f);
        check_f("V-SCENE-1 sz", obj.sz, 2.0f);
        check("V-SCENE-2 prim 2 sits half a metre higher",
              lp_local_region_scene_object(1, &obj) == 0 && obj.local_id == 2);
        check_f("V-SCENE-2 x", obj.x, 134.0f);
        check_f("V-SCENE-2 y", obj.y, 128.0f);
        check_f("V-SCENE-2 z", obj.z, 25.5f);
        check_f("V-SCENE-2 sx", obj.sx, 2.0f);
        check_f("V-SCENE-2 sy", obj.sy, 2.0f);
        check_f("V-SCENE-2 sz", obj.sz, 3.0f);
        check("V-SCENE-3 prim 3",
              lp_local_region_scene_object(2, &obj) == 0 && obj.local_id == 3);
        check_f("V-SCENE-3 x", obj.x, 122.0f);
        check_f("V-SCENE-3 y", obj.y, 128.0f);
        check_f("V-SCENE-3 z", obj.z, 25.0f);
        check_f("V-SCENE-3 sx", obj.sx, 3.0f);
        check_f("V-SCENE-3 sy", obj.sy, 3.0f);
        check_f("V-SCENE-3 sz", obj.sz, 2.0f);
        check("V-SCENE-4 prim 4",
              lp_local_region_scene_object(3, &obj) == 0 && obj.local_id == 4);
        check_f("V-SCENE-4 x", obj.x, 128.0f);
        check_f("V-SCENE-4 y", obj.y, 134.0f);
        check_f("V-SCENE-4 z", obj.z, 25.0f);
        check_f("V-SCENE-4 sx", obj.sx, 3.0f);
        check_f("V-SCENE-4 sy", obj.sy, 3.0f);
        check_f("V-SCENE-4 sz", obj.sz, 2.0f);
        check("V-SCENE-5 index 4 -> error",
              lp_local_region_scene_object(4, &obj) == 1);
        check("V-SCENE-6 index -1 -> error",
              lp_local_region_scene_object(-1, &obj) == 1);
        check("V-SCENE-7 NULL out -> error",
              lp_local_region_scene_object(0, nullptr) == 1);
    }

    /* ---- V-SKEL: inventory skeleton (inventorySkeleton / inventoryChildren / inventoryItem) ---- */
    check("V-SKEL-F1 root folder",
          lp_local_region_skeleton_folder(0, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-F1 name", buf, "My Inventory");
    check("V-SKEL-F1 type 8", v == 8);
    check_str("V-SKEL-F1 parent is empty (zero UUID)", buf2, "");
    check("V-SKEL-F2 Objects folder",
          lp_local_region_skeleton_folder(1, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-F2 name", buf, "Objects");
    check("V-SKEL-F2 type 6", v == 6);
    check_str("V-SKEL-F2 parent", buf2, "My Inventory");
    check("V-SKEL-F3 Notecards folder",
          lp_local_region_skeleton_folder(2, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-F3 name", buf, "Notecards");
    check("V-SKEL-F3 type 7", v == 7);
    check_str("V-SKEL-F3 parent", buf2, "My Inventory");
    check("V-SKEL-F4 Textures folder",
          lp_local_region_skeleton_folder(3, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-F4 name", buf, "Textures");
    check("V-SKEL-F4 type 0", v == 0);
    check_str("V-SKEL-F4 parent", buf2, "My Inventory");
    check("V-SKEL-F5 folder index 4 -> error",
          lp_local_region_skeleton_folder(4, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 1);
    check("V-SKEL-F6 folder index -1 -> error",
          lp_local_region_skeleton_folder(-1, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 1);
    check("V-SKEL-F7 NULL name -> error",
          lp_local_region_skeleton_folder(0, nullptr, sizeof(buf), &v, buf2, sizeof(buf2)) == 1);
    check("V-SKEL-I1 Starter cube item",
          lp_local_region_skeleton_item(0, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-I1 name", buf, "Starter cube");
    check("V-SKEL-I1 type 6", v == 6);
    check_str("V-SKEL-I1 folder", buf2, "Objects");
    check("V-SKEL-I2 Welcome item",
          lp_local_region_skeleton_item(1, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-I2 name", buf, "Welcome");
    check("V-SKEL-I2 type 7", v == 7);
    check_str("V-SKEL-I2 folder", buf2, "Notecards");
    check("V-SKEL-I3 Local texture item",
          lp_local_region_skeleton_item(2, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 0);
    check_str("V-SKEL-I3 name", buf, "Local texture");
    check("V-SKEL-I3 type 0", v == 0);
    check_str("V-SKEL-I3 folder", buf2, "Textures");
    check("V-SKEL-I4 item index 3 -> error",
          lp_local_region_skeleton_item(3, buf, sizeof(buf), &v, buf2, sizeof(buf2)) == 1);

    /* ---- V-SESSION: session verbs fail honestly ---- */
    {
        LpLocalRegionSettings settings;
        LpLocalRegionEndpoint endpoint;
        LpLocalRegionState state;
        settings.enabled = 1;
        settings.shareable = 0;
        check("V-SESSION-1 start with NULL settings -> LP_INVALID_ARGUMENT",
              lp_local_region_start(nullptr, &endpoint) == LP_INVALID_ARGUMENT);
        check("V-SESSION-2 start with NULL endpoint -> LP_INVALID_ARGUMENT",
              lp_local_region_start(&settings, nullptr) == LP_INVALID_ARGUMENT);
        check("V-SESSION-3 start -> LP_NOT_LINKED",
              lp_local_region_start(&settings, &endpoint) == LP_NOT_LINKED);
        check("V-SESSION-4 stop -> LP_NOT_LINKED",
              lp_local_region_stop() == LP_NOT_LINKED);
        check("V-SESSION-5 status with NULL out -> LP_INVALID_ARGUMENT",
              lp_local_region_status(nullptr) == LP_INVALID_ARGUMENT);
        check("V-SESSION-6 status -> LP_NOT_LINKED",
              lp_local_region_status(&state) == LP_NOT_LINKED);
    }

    /* ---- V-CONST: constants ---- */
    check_str("V-CONST-1 region name", LP_LOCAL_REGION_NAME, "Linkpoint Local");
    check_str("V-CONST-2 grid nick", LP_LOCAL_REGION_GRID_NICK, "linkpointlocal");
    check_str("V-CONST-3 login URL", LP_LOCAL_REGION_LOGIN_URL, "http://127.0.0.1:19000/login");
    check_str("V-CONST-4 grid key", LP_LOCAL_REGION_GRID_KEY, "local");
    check_str("V-CONST-5 grid label", LP_LOCAL_REGION_GRID_LABEL, "On-device Local Region");
    check_str("V-CONST-6 legacy mock key", LP_LOCAL_REGION_LEGACY_MOCK_KEY, "mock");
    check("V-CONST-7 default HTTP port is 19000",
          LP_LOCAL_REGION_DEFAULT_HTTP_PORT == 19000);
    check("V-CONST-8 default UDP port is 19001",
          LP_LOCAL_REGION_DEFAULT_UDP_PORT == 19001);
    check("V-CONST-9 region X is 1000",
          LP_LOCAL_REGION_X == 1000);
    check("V-CONST-10 region Y is 1000",
          LP_LOCAL_REGION_Y == 1000);
    check("V-CONST-11 region_x is 1000 * 256",
          LP_LOCAL_REGION_REGION_X == 256000);
    check("V-CONST-12 region_y is 1000 * 256",
          LP_LOCAL_REGION_REGION_Y == 256000);
    check_f("V-CONST-13 terrain height is 24.0", LP_LOCAL_REGION_TERRAIN_HEIGHT, 24.0f);
    check_f("V-CONST-14 water height is 20.0", LP_LOCAL_REGION_WATER_HEIGHT, 20.0f);
    check_f("V-CONST-15 spawn x is 128.0", LP_LOCAL_REGION_SPAWN_X, 128.0f);
    check_f("V-CONST-16 spawn y is 128.0", LP_LOCAL_REGION_SPAWN_Y, 128.0f);
    check_f("V-CONST-17 spawn z is terrain + 1", LP_LOCAL_REGION_SPAWN_Z, 25.0f);
    check("V-CONST-18 event-queue poll is 8000 ms",
          LP_LOCAL_REGION_EVENT_QUEUE_POLL_MS == 8000);
    check("V-CONST-19 max header bytes is 16 KiB",
          LP_LOCAL_REGION_MAX_HEADER_BYTES == 16 * 1024);
    check("V-CONST-20 max body bytes is 1 MiB",
          LP_LOCAL_REGION_MAX_BODY_BYTES == 1 * 1024 * 1024);
    check("V-CONST-21 HTTP timeout is 12000 ms",
          LP_LOCAL_REGION_HTTP_TIMEOUT_MS == 12000);
    check("V-CONST-22 chat cap is 1024 chars",
          LP_LOCAL_REGION_CHAT_MAX_CHARS == 1024);
    check("V-CONST-23 name cap is 31 chars",
          LP_LOCAL_REGION_NAME_MAX_CHARS == 31);
    check("V-CONST-24 invite code is 8 digits",
          LP_LOCAL_REGION_INVITE_CODE_LENGTH == 8);
    check_str("V-CONST-25 welcome message", LP_LOCAL_REGION_WELCOME_MESSAGE,
              "Welcome to Linkpoint Local Region");
    check_str("V-CONST-26 invite-wrong reason", LP_LOCAL_REGION_INVITE_WRONG_REASON, "key");
    check_str("V-CONST-27 invite-wrong message", LP_LOCAL_REGION_INVITE_WRONG_MESSAGE,
              "The local region invite code is not correct.");
    check_f("V-CONST-28 walk step is 0.35", LP_LOCAL_REGION_MOVE_STEP_WALK, 0.35f);
    check_f("V-CONST-29 run step is 1.0", LP_LOCAL_REGION_MOVE_STEP_RUN, 1.0f);
    check_f("V-CONST-30 position min is 1.0", LP_LOCAL_REGION_POSITION_MIN, 1.0f);
    check_f("V-CONST-31 position max is 255.0", LP_LOCAL_REGION_POSITION_MAX, 255.0f);
    check("V-CONST-32 avatar local-id base is 40",
          LP_LOCAL_REGION_AVATAR_LOCAL_ID_BASE == 40);
    check("V-CONST-33 avatar local-id mask is 0x7FFF",
          LP_LOCAL_REGION_AVATAR_LOCAL_ID_MASK == 0x7FFF);
    check("V-CONST-34 avatar PCode is 47",
          LP_LOCAL_REGION_AVATAR_PCODE == 47);
    check("V-CONST-35 prim PCode is 9",
          LP_LOCAL_REGION_PRIM_PCODE == 9);
    check("V-CONST-36 handshake flags are 13",
          LP_LOCAL_REGION_HANDSHAKE_FLAGS == 13);
    check("V-CONST-37 LayerData patch count is 256",
          LP_LOCAL_REGION_LAYER_DATA_PATCHES == 256);
    check("V-CONST-38 skeleton folder count is 4",
          LP_LOCAL_REGION_SKELETON_FOLDER_COUNT == 4);
    check("V-CONST-39 skeleton item count is 3",
          LP_LOCAL_REGION_SKELETON_ITEM_COUNT == 3);
    check_str("V-CONST-40 inventory item desc", LP_LOCAL_REGION_INVENTORY_ITEM_DESC,
              "Local region starter item");
    check_str("V-CONST-41 first-name fallback", LP_LOCAL_REGION_NAME_FALLBACK_FIRST, "Resident");
    check_str("V-CONST-42 last-name fallback", LP_LOCAL_REGION_NAME_FALLBACK_LAST, "Visitor");

    std::printf("pr23_local_region_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (PR #23 vectors "
                                "from LocalGridServer.kt / "
                                "LocalGridService.kt / Login.kt / "
                                "XmlRpc.kt / Prefs.kt / "
                                "LocalGridServerTest.kt, pure helpers "
                                "computed for real, session verbs "
                                "LP_NOT_LINKED — no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("pr23_local_region_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
