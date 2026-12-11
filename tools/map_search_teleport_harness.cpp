/*
 * map_search_teleport_harness — mirror cycle 433
 * (Android PR74 d7d60550: interactive grid-aware world
 * map, search inspector teleports, safe slash teleports).
 * Pure resolvers computed FOR REAL by the stub; no
 * Qt/session/HTTP/socket verb (D-C433-1).
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static void ckf(const char* n, float got, float want) {
    checks++; const int ok = std::fabs(got - want) < 0.01f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %f want %f\n", got, want); failures++; }
}
int main() {
    /* Wire ids / reliability / field counts. */
    const int want_id[7] = {54, 55, 179, 180, 343, 344, 407};
    const int want_rel[7] = {1, 0, 1, 0, 1, 0, 1};
    const int want_fc[7] = {3, 16, 3, 15, 3, 3, 9};
    for (int k = 0; k < 7; k++) {
        char b[64]; LpMapSearchWireStep w{};
        ck("wire rc", lp_map_search_wire(k, &w), LP_OK);
        std::snprintf(b, sizeof b, "wire%d id", k); ck(b, w.low_id, want_id[k]);
        std::snprintf(b, sizeof b, "wire%d reliable", k); ck(b, w.reliable, want_rel[k]);
        std::snprintf(b, sizeof b, "wire%d fields", k); ck(b, w.field_count, want_fc[k]);
    }
    LpMapSearchWireStep w{};
    ck("wire bad kind", lp_map_search_wire(7, &w), LP_INVALID_ARGUMENT);
    ck("wire null", lp_map_search_wire(0, nullptr), LP_INVALID_ARGUMENT);
    LpMapSearchBounds bd{};
    lp_map_search_block_request_bounds(-5, 70000, 999, 1001, &bd);
    ck("block bounds minx clamp", bd.min_x, 0);
    ck("block bounds maxx clamp", bd.max_x, 65535);
    ck("block bounds miny", bd.min_y, 999);
    ck("block bounds maxy", bd.max_y, 1001);
    lp_map_search_block_request_bounds(1002, 998, 1001, 999, &bd);
    ck("codec no normalise minx", bd.min_x, 1002);
    ck("codec no normalise maxx", bd.max_x, 998);

    /* Directory derived: Android vectors. */
    LpMapSearchDerived d{};
    lp_map_search_parcel_derived(256120.5f, 256088.25f, 28.f, 0, &d);
    ck("parcel gridx", d.grid_x, 1000);
    ck("parcel gridy", d.grid_y, 1000);
    ckf("parcel localx", d.local_x, 120.5f);
    ckf("parcel localy", d.local_y, 88.25f);
    ckf("parcel localz", d.local_z, 28.f);
    uint64_t h = 0; lp_map_search_region_handle(1000, 1000, &h);
    ck("parcel handle", (long long)(d.region_handle == h), 1);
    ck("parcel maturity general", d.maturity, 0);
    lp_map_search_parcel_derived(256042.f, 256436.f, 24.f, 0x03, &d);
    ck("parcel2 gridx", d.grid_x, 1000);
    ck("parcel2 gridy", d.grid_y, 1001);
    ckf("parcel2 localx", d.local_x, 42.f);
    ckf("parcel2 localy", d.local_y, 180.f);
    ck("maturity adult wins", d.maturity, 2);
    lp_map_search_event_derived(256192.0, 256064.0, 34.5, 0x01, &d);
    ck("event gridx", d.grid_x, 1000);
    ckf("event localx", d.local_x, 192.f);
    ckf("event localy", d.local_y, 64.f);
    ckf("event localz", d.local_z, 34.5f);
    ck("event maturity moderate", d.maturity, 1);
    lp_map_search_event_derived(256612.0, 256200.0, 50.0, 0x02, &d);
    ck("event2 gridx", d.grid_x, 1002);
    ckf("event2 localx", d.local_x, 100.f);
    ck("event2 adult", d.maturity, 2);
    lp_map_search_parcel_derived(0.f, 0.f, -5.f, 0, &d);
    ck("zero globals handle 0", (long long)d.region_handle, 0);
    ckf("localz floor", d.local_z, 0.f);
    ckf("local floor 1", d.local_x, 1.f);
    lp_map_search_parcel_derived(-300.f, 256128.f, 9999.f, 0, &d);
    ck("negative grid trunc coerce", d.grid_x, 0);
    ck("handle from other axis", (long long)(d.region_handle != 0), 1);
    ckf("localz cap", d.local_z, 4096.f);
    ck("derived null", lp_map_search_parcel_derived(0,0,0,0,nullptr),
       LP_INVALID_ARGUMENT);

    /* MapTiles math: floor vs trunc distinction. */
    uint64_t gh = 0;
    lp_map_search_global_handle(256128.0, 256064.0, &gh);
    ck("global handle = grid handle", (long long)(gh == h), 1);
    lp_map_search_global_handle(-1.0, 256064.0, &gh);
    ck("global handle floor neg coerce", (long long)(gh >> 32), 0);
    float lf = 0;
    lp_map_search_global_local(256128.0, &lf); ckf("global local 128", lf, 128.f);
    lp_map_search_global_local(256000.0, &lf); ckf("global local floor", lf, 1.f);
    lp_map_search_global_local(256255.0, &lf); ckf("global local cap", lf, 254.f);
    lp_map_search_global_local(-10.0, &lf); ckf("global local neg wraps", lf, 246.f);

    const char* rating = nullptr;
    const struct { int access; const char* want; } ratings[] = {
        {13, "General"}, {21, "Moderate"}, {42, "Adult"},
        {254, "Offline"}, {255, "Water"}, {0, "Unknown"}, {-1, "Unknown"},
    };
    for (auto& r : ratings) {
        lp_map_search_rating(r.access, &rating);
        cks("rating", rating, r.want);
    }
    int32_t online = -1;
    lp_map_search_block_online(1, 0, 13, &online); ck("block online", online, 1);
    lp_map_search_block_online(1, 0, 254, &online); ck("block offline 254", online, 0);
    lp_map_search_block_online(1, 1, 255, &online); ck("block water blank", online, 0);
    lp_map_search_block_online(1, 1, 13, &online); ck("blank name offline", online, 0);
    lp_map_search_block_online(0, 0, 13, &online); ck("absent offline", online, 0);
    lp_map_search_block_online(1, 0, 42, &online); ck("adult online", online, 1);

    /* Tile URL: grid-aware, never SL fallback. */
    char buf[512]; int32_t has = -1;
    lp_map_search_tile_url(1000, 1000, nullptr, 1, buf, sizeof buf, &has);
    ck("tile null base", has, 0);
    lp_map_search_tile_url(1000, 1000, "", 1, buf, sizeof buf, &has);
    ck("tile empty base", has, 0);
    lp_map_search_tile_url(1000, 1000, "   ", 1, buf, sizeof buf, &has);
    ck("tile blank base", has, 0);
    lp_map_search_tile_url(1000, 1000, "javascript:alert(1)", 1, buf, sizeof buf, &has);
    ck("tile js scheme", has, 0);
    lp_map_search_tile_url(1000, 1000, "https://user:pass@example.com/map", 1, buf, sizeof buf, &has);
    ck("tile userinfo", has, 0);
    lp_map_search_tile_url(-1, 1000, "https://map.example.org", 1, buf, sizeof buf, &has);
    ck("tile negative x", has, 0);
    lp_map_search_tile_url(1000, 1001, "https://map.example.org/", 1, buf, sizeof buf, &has);
    ck("tile has", has, 1);
    cks("tile url", buf, "https://map.example.org/map-1-1000-1001-objects.jpg");
    lp_map_search_tile_url(1001, 1001, "http://127.0.0.1:19000/map", 2, buf, sizeof buf, &has);
    cks("tile zoom2 aligned", buf, "http://127.0.0.1:19000/map/map-2-1000-1000-objects.jpg");
    lp_map_search_tile_url(1007, 1003, "https://m.example", 99, buf, sizeof buf, &has);
    cks("tile zoom clamp8", buf, "https://m.example/map-8-896-896-objects.jpg");
    lp_map_search_tile_url(1000, 1000, " https://m.example/tiles/// ", 0, buf, sizeof buf, &has);
    cks("tile trim+zoom clamp1", buf, "https://m.example/tiles/map-1-1000-1000-objects.jpg");
    lp_map_search_tile_url(1, 1, "ftp://m.example", 1, buf, sizeof buf, &has);
    ck("tile ftp", has, 0);
    lp_map_search_tile_url(1, 1, "https:///path", 1, buf, sizeof buf, &has);
    ck("tile blank host", has, 0);
    ck("tile null buf", lp_map_search_tile_url(1,1,"https://m.example",1,nullptr,8,&has),
       LP_INVALID_ARGUMENT);

    /* Login map-server-url extraction. */
    lp_map_search_login_url(1, "https://map.example.org/tiles/", buf, sizeof buf, &has);
    ck("login url has", has, 1);
    cks("login url trimmed", buf, "https://map.example.org/tiles");
    lp_map_search_login_url(2, "http://grid.local:8002/map/", buf, sizeof buf, &has);
    cks("login list first", buf, "http://grid.local:8002/map");
    lp_map_search_login_url(0, nullptr, buf, sizeof buf, &has);
    ck("login missing null", has, 0);
    lp_map_search_login_url(1, "ftp://evil.example/map", buf, sizeof buf, &has);
    ck("login ftp null", has, 0);
    lp_map_search_login_url(3, "https://m.example", buf, sizeof buf, &has);
    ck("login other stringified", has, 1);
    lp_map_search_login_url(2, "", buf, sizeof buf, &has);
    ck("login empty list null", has, 0);
    ck("login bad kind", lp_map_search_login_url(4, "x", buf, sizeof buf, &has),
       LP_INVALID_ARGUMENT);

    /* Terrain tile + PNG. */
    std::vector<float> heights(256 * 256);
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 256; x++)
            heights[y * 256 + x] = x < 64 ? 15.f : 22.f + ((x + y) % 16) * 0.5f;
    uint32_t px = 0;
    ck("terrain rc", lp_map_search_terrain_pixel(heights.data(),
       (int32_t)heights.size(), 20.f, 64, 0, 0, &px), LP_OK);
    ck("terrain alpha", (long long)(px >> 24), 0xFF);
    ck("terrain size small", lp_map_search_terrain_pixel(heights.data(),
       (int32_t)heights.size(), 20.f, 8, 0, 0, &px), LP_INVALID_ARGUMENT);
    ck("terrain size big", lp_map_search_terrain_pixel(heights.data(),
       (int32_t)heights.size(), 20.f, 513, 0, 0, &px), LP_INVALID_ARGUMENT);
    uint32_t flat = 0, deep = 0;
    lp_map_search_terrain_pixel(nullptr, 0, 20.f, 16, 8, 8, &flat);
    std::vector<float> low(256 * 256, 10.f);
    lp_map_search_terrain_pixel(low.data(), (int32_t)low.size(), 20.f, 16, 8, 8, &deep);
    ck("flat fallback differs deep", flat != deep, 1);
    /* North row: high north vs low south sampled at py 0. */
    std::vector<float> ns(256 * 256, 10.f);
    for (int y = 128; y < 256; y++)
        for (int x = 0; x < 256; x++) ns[y * 256 + x] = 60.f;
    uint32_t north = 0, south = 0;
    lp_map_search_terrain_pixel(ns.data(), (int32_t)ns.size(), 20.f, 16, 8, 0, &north);
    lp_map_search_terrain_pixel(ns.data(), (int32_t)ns.size(), 20.f, 16, 8, 15, &south);
    ck("row0 north high", north != south, 1);
    int32_t cx = 0, cy = 0, half = 0;
    lp_map_search_footprint(128, 128.f, 128.f, 8.f, &cx, &cy, &half);
    ck("footprint cx", cx, 64); ck("footprint cy", cy, 64);
    ck("footprint half min2", half, 4);
    lp_map_search_footprint(128, 0.f, 256.f, 1.f, &cx, &cy, &half);
    ck("footprint corner cx", cx, 0); ck("footprint corner cy", cy, 0);
    ck("footprint half floor", half, 2);
    std::vector<uint32_t> argb(64 * 64, 0xFF336699u);
    std::vector<uint8_t> png(64 * 64 * 4 + 1024);
    size_t png_len = 0;
    ck("png rc", lp_map_search_png_encode(64, 64, argb.data(),
       png.data(), png.size(), &png_len), LP_OK);
    ck("png len > 64", png_len > 64, 1);
    ck("png sig0", png[0], 0x89); ck("png sig1", png[1], 0x50);
    ck("png sig2", png[2], 0x4E); ck("png sig3", png[3], 0x47);
    ck("png ihdr", std::memcmp(png.data() + 12, "IHDR", 4), 0);
    ck("png iend tail", std::memcmp(png.data() + png_len - 8, "IEND", 4), 0);
    ck("png small cap", lp_map_search_png_encode(64, 64, argb.data(),
       png.data(), 16, &png_len), LP_INVALID_ARGUMENT);
    ck("png bad dims", lp_map_search_png_encode(0, 64, argb.data(),
       png.data(), png.size(), &png_len), LP_INVALID_ARGUMENT);

    /* Seed current region block. */
    LpMapSearchSeedStep seed{};
    lp_map_search_seed_block(1, 0, 0, 0, 0, 0, 0, 0, 4, &seed);
    ck("seed insert", seed.insert, 1);
    ck("seed access default", seed.access, 13);
    ck("seed water default", seed.water_height, 20);
    ck("seed agents nearby+1", seed.agents, 5);
    ck("seed flags", (long long)seed.region_flags, 0);
    ck("seed image null", seed.map_image_null, 1);
    lp_map_search_seed_block(1, 0, 0, 1, 1, 42, 1, 300.f, 300, &seed);
    ck("seed same name kept", seed.insert, 0);
    lp_map_search_seed_block(1, 0, 0, 0, 1, 42, 1, 300.9f, 300, &seed);
    ck("seed access given", seed.access, 42);
    ck("seed water clamp", seed.water_height, 255);
    ck("seed agents cap", seed.agents, 255);
    lp_map_search_seed_block(0, 0, 0, 0, 0, 0, 0, 0, 0, &seed);
    ck("seed no region", seed.insert, 0);
    lp_map_search_seed_block(1, 1, 0, 0, 0, 0, 0, 0, 0, &seed);
    ck("seed handle zero", seed.insert, 0);
    lp_map_search_seed_block(1, 0, 1, 0, 0, 0, 0, 0, 0, &seed);
    ck("seed blank name", seed.insert, 0);

    /* Terrain version events. */
    int32_t pub = -1, ver = -1;
    lp_map_search_terrain_step(0, 0, 7, &pub, &ver);
    ck("terrain connect publish", pub, 1); ck("terrain connect ver", ver, 7);
    lp_map_search_terrain_step(1, 0, 9, &pub, &ver);
    ck("terrain handover ver", ver, 9);
    lp_map_search_terrain_step(2, 3, 11, &pub, &ver);
    ck("terrain layer publish", pub, 1); ck("terrain layer ver", ver, 11);
    lp_map_search_terrain_step(2, 0, 11, &pub, &ver);
    ck("terrain empty layer silent", pub, 0);
    lp_map_search_terrain_step(3, 3, 11, &pub, &ver);
    ck("terrain damaged silent", pub, 0);
    lp_map_search_terrain_step(4, 0, 11, &pub, &ver);
    ck("terrain teardown zero", ver, 0);
    ck("terrain bad event", lp_map_search_terrain_step(5,0,0,&pub,&ver),
       LP_INVALID_ARGUMENT);

    /* MapBlocks inbound + waiter completion. */
    LpMapSearchBlocksStep bs{};
    lp_map_search_blocks_inbound(3, 1, 1, 0, 0, 100, 5000, &bs);
    ck("blocks merge", bs.merge, 1);
    ck("blocks waiter held", bs.complete_waiter, 0);
    lp_map_search_blocks_inbound(3, 1, 1, 1, 0, 100, 5000, &bs);
    ck("blocks matched completes", bs.complete_waiter, 1);
    lp_map_search_blocks_inbound(1, 1, 1, 0, 1, 100, 5000, &bs);
    ck("blocks sentinel completes", bs.complete_waiter, 1);
    lp_map_search_blocks_inbound(0, 1, 1, 0, 0, 4999, 5000, &bs);
    ck("empty before window held", bs.complete_waiter, 0);
    ck("empty no merge", bs.merge, 0);
    lp_map_search_blocks_inbound(0, 1, 1, 0, 0, 5000, 5000, &bs);
    ck("empty at window completes", bs.complete_waiter, 1);
    lp_map_search_blocks_inbound(2, 1, 0, 0, 0, 0, 0, &bs);
    ck("no target completes", bs.complete_waiter, 1);
    lp_map_search_blocks_inbound(2, 0, 1, 1, 0, 0, 0, &bs);
    ck("no waiter no complete", bs.complete_waiter, 0);
    int32_t kept = -1;
    lp_map_search_block_kept(0, 0, &kept); ck("sentinel not kept", kept, 0);
    lp_map_search_block_kept(0, 5, &kept); ck("0,5 kept quirk", kept, 1);
    lp_map_search_block_kept(5, 0, &kept); ck("5,0 kept", kept, 1);
    lp_map_search_block_kept(-1, -2, &kept); ck("both neg dropped", kept, 0);

    LpMapSearchRequestBlocksStep rb{};
    lp_map_search_request_blocks(1, 0, 1000, 1002, 998, 1001, 999, &rb);
    ck("request blocks send", rb.send, 1);
    ck("request active window", (long long)rb.active_until_ms, 4000);
    ck("request normalised minx", rb.bounds.min_x, 998);
    ck("request normalised maxx", rb.bounds.max_x, 1002);
    ck("request normalised miny", rb.bounds.min_y, 999);
    lp_map_search_request_blocks(0, 0, 1000, 1, 2, 3, 4, &rb);
    ck("request disconnected noop", rb.send, 0);
    lp_map_search_request_blocks(1, 1, 1000, 1, 2, 3, 4, &rb);
    ck("request name-pending noop", rb.send, 0);

    /* Awaited requests. */
    for (int kind = 0; kind < 4; kind++) {
        LpMapSearchAwaitStep a{};
        lp_map_search_await(kind, 1, 0, &a);
        char b[64];
        std::snprintf(b, sizeof b, "await%d send", kind); ck(b, a.send, 1);
        std::snprintf(b, sizeof b, "await%d cancel prior", kind); ck(b, a.cancel_prior, 1);
        std::snprintf(b, sizeof b, "await%d timeout", kind); ck(b, a.timeout_ms, 8000);
        std::snprintf(b, sizeof b, "await%d timeout false", kind);
        ck(b, a.timeout_is_false, kind == 2 ? 1 : 0);
    }
    LpMapSearchAwaitStep a{};
    lp_map_search_await(3, 1, 1, &a);
    ck("group profile cache no send", a.send, 0);
    lp_map_search_await(0, 0, 0, &a);
    ck("await disconnected throws", a.throws_not_connected, 1);
    ck("await disconnected no send", a.send, 0);
    ck("await bad kind", lp_map_search_await(4,1,0,&a), LP_INVALID_ARGUMENT);
    LpMapSearchJoinReplyStep jr{};
    lp_map_search_join_reply(1, 1, &jr);
    ck("join ok complete", jr.complete_waiter, 1);
    ck("join ok agent data", jr.send_agent_data_update, 1);
    ck("join ok system", jr.system_joined, 1);
    ck("join ok no error", jr.error_notice, 0);
    lp_map_search_join_reply(1, 0, &jr);
    ck("join ok disconnected no update", jr.send_agent_data_update, 0);
    lp_map_search_join_reply(0, 1, &jr);
    ck("join fail error", jr.error_notice, 1);
    ck("join fail no system", jr.system_joined, 0);
    int32_t emit = -1;
    lp_map_search_system_message("  hello  ", buf, sizeof buf, &emit);
    ck("system emit", emit, 1); cks("system trimmed", buf, "hello");
    lp_map_search_system_message("   ", buf, sizeof buf, &emit);
    ck("system blank noop", emit, 0);

    /* Viewport math (Android vectors). */
    LpMapSearchViewport v{1000.5f, 1000.5f, 100.f};
    float gx = 0, gy = 0;
    lp_map_search_viewport_screen_to_grid(v, 200, 200, 400, 400, &gx, &gy);
    ckf("centre tap gridx", gx, 1000.5f); ckf("centre tap gridy", gy, 1000.5f);
    lp_map_search_viewport_screen_to_grid(v, 300, 100, 400, 400, &gx, &gy);
    ckf("east-north gridx", gx, 1001.5f); ckf("east-north gridy", gy, 1001.5f);
    float sx = 0, sy = 0;
    lp_map_search_viewport_grid_to_screen(v, 1001.5f, 1001.5f, 400, 400, &sx, &sy);
    ckf("grid to screen x", sx, 300.f); ckf("grid to screen y", sy, 100.f);
    LpMapSearchViewport out_v{};
    lp_map_search_viewport_pan_pixels(v, 100, -50, &out_v);
    ckf("pan pixels x", out_v.center_x, 999.5f);
    ckf("pan pixels y", out_v.center_y, 1000.f);
    lp_map_search_viewport_pan_regions(v, 1, -2, &out_v);
    ckf("pan regions x", out_v.center_x, 1001.5f);
    ckf("pan regions y", out_v.center_y, 998.5f);
    lp_map_search_viewport_pan_regions(v, -5000, 99999, &out_v);
    ckf("pan clamp lo", out_v.center_x, 0.f);
    ckf("pan clamp hi", out_v.center_y, 65535.f);
    lp_map_search_viewport_zoom(v, 1.25f, &out_v);
    ckf("zoom in step", out_v.tile_px, 125.f);
    lp_map_search_viewport_zoom(v, 100.f, &out_v);
    ckf("zoom max clamp", out_v.tile_px, 280.f);
    lp_map_search_viewport_zoom(v, 0.01f, &out_v);
    ckf("zoom min clamp", out_v.tile_px, 48.f);
    LpMapSearchBounds vis{};
    lp_map_search_viewport_visible(v, 400, 400, 1, &vis);
    ck("visible minx", vis.min_x, 997); ck("visible maxx", vis.max_x, 1004);
    ck("visible miny", vis.min_y, 997); ck("visible maxy", vis.max_y, 1004);
    LpMapSearchBounds rend{};
    LpMapSearchBounds wide{0, 5000, 0, 5000};
    lp_map_search_viewport_render(v, wide, 12, &rend);
    ck("render minx centre-12", rend.min_x, 988);
    ck("render maxx centre+12", rend.max_x, 1012);
    ck("render contains centre", rend.min_x <= 1000 && rend.max_x >= 1000, 1);
    LpMapSearchViewport edge{0.5f, 0.5f, 112.f};
    lp_map_search_viewport_visible(edge, 400, 400, 1, &vis);
    ck("visible edge min clamp", vis.min_x, 0);
    lp_map_search_viewport_render(edge, wide, 12, &rend);
    ck("render edge min", rend.min_x, 0);
    ck("render edge max", rend.max_x, 12);

    /* Tap resolution. */
    LpMapSearchTapStep tap{};
    lp_map_search_resolve_tap(v, 200, 200, 400, 400, 0, 1, 255,
                              1000, 1000, 0, 1, &tap);
    ck("tap current online", tap.online, 1);
    ck("tap current gridx", tap.grid_x, 1000);
    ckf("tap current localx", tap.local_x, 128.f);
    ck("tap name current", tap.name_source, 1);
    ck("tap access current", tap.access_source, 1);
    lp_map_search_resolve_tap(v, 300, 200, 400, 400, 1, 0, 21,
                              1000, 1000, 0, 1, &tap);
    ck("tap neighbour online", tap.online, 1);
    ck("tap neighbour gridx", tap.grid_x, 1001);
    ck("tap name block", tap.name_source, 0);
    ck("tap access block", tap.access_source, 0);
    lp_map_search_resolve_tap(v, 300, 200, 400, 400, 1, 1, 255,
                              1000, 1000, 0, 1, &tap);
    ck("tap water offline", tap.online, 0);
    lp_map_search_resolve_tap(v, 300, 200, 400, 400, 0, 1, 0,
                              1000, 1000, 0, 1, &tap);
    ck("tap unknown offline", tap.online, 0);
    LpMapSearchViewport origin{0.5f, 0.5f, 100.f};
    lp_map_search_resolve_tap(origin, 0, 200, 400, 400, 1, 0, 13,
                              0, 0, 0, 1, &tap);
    ck("tap negative offline", tap.online, 0);
    ck("tap negative grid", tap.grid_x, -2);
    int32_t lru_size = 0, lru_evict = 0;
    lp_map_search_lru_step(3, 3, 1, &lru_size, &lru_evict);
    ck("lru evict one", lru_evict, 1); ck("lru size capped", lru_size, 3);
    lp_map_search_lru_step(64, 10, 1, &lru_size, &lru_evict);
    ck("lru grow", lru_size, 11); ck("lru no evict", lru_evict, 0);
    lp_map_search_lru_step(64, 64, 0, &lru_size, &lru_evict);
    ck("lru hit no grow", lru_size, 64);

    /* Tile / radar / layout decisions. */
    LpMapSearchTileStep ts{};
    lp_map_search_tile_step(1, 1, 0, 0, 112, 1000, 1000, 0, &ts);
    ck("tile image", ts.kind, LP_MAP_SEARCH_TILE_IMAGE);
    ck("tile region label", ts.region_label, 1);
    lp_map_search_tile_step(1, 0, 1, 1, 112, 1000, 1000, 0, &ts);
    ck("tile terrain current", ts.kind, LP_MAP_SEARCH_TILE_TERRAIN);
    lp_map_search_tile_step(1, 0, 0, 1, 112, 1001, 1000, 0, &ts);
    ck("tile surface neighbour", ts.kind, LP_MAP_SEARCH_TILE_SURFACE);
    lp_map_search_tile_step(1, 1, 0, 0, 48, 1000, 1000, 0, &ts);
    ck("tile label hidden small", ts.region_label, 0);
    lp_map_search_tile_step(0, 0, 0, 0, 112, 1000, 1000, 1, &ts);
    ck("tile water", ts.kind, LP_MAP_SEARCH_TILE_WATER);
    ck("offline label checker even", ts.offline_label, 1);
    lp_map_search_tile_step(0, 0, 0, 0, 112, 1001, 1000, 1, &ts);
    ck("offline label checker odd", ts.offline_label, 0);
    lp_map_search_tile_step(0, 0, 0, 0, 64, 1000, 1000, 1, &ts);
    ck("offline label hidden small", ts.offline_label, 0);
    int32_t backdrop = -2;
    lp_map_search_radar_backdrop(1, 1, 0, 1, 0, &backdrop);
    ck("radar url backdrop", backdrop, LP_MAP_SEARCH_TILE_IMAGE);
    lp_map_search_radar_backdrop(1, 1, 0, 0, 5, &backdrop);
    ck("radar terrain backdrop", backdrop, LP_MAP_SEARCH_TILE_TERRAIN);
    lp_map_search_radar_backdrop(1, 1, 0, 0, 0, &backdrop);
    ck("radar water backdrop", backdrop, LP_MAP_SEARCH_TILE_WATER);
    lp_map_search_radar_backdrop(0, 1, 0, 1, 5, &backdrop);
    ck("radar hidden none", backdrop, -1);
    lp_map_search_radar_backdrop(1, 1, 1, 1, 5, &backdrop);
    ck("radar handle0 none", backdrop, -1);
    LpMapSearchLayoutStep lay{};
    lp_map_search_layout(800, 600, &lay);
    ck("layout wide side", lay.side_by_side, 1);
    ckf("layout map weight", lay.map_weight, 1.15f);
    ckf("layout inspector weight", lay.inspector_weight, 0.85f);
    lp_map_search_layout(400, 800, &lay);
    ck("layout narrow stacked", lay.side_by_side, 0);
    ckf("layout map height 52pc", lay.map_height, 416.f);
    lp_map_search_layout(400, 300, &lay);
    ckf("layout map height floor", lay.map_height, 240.f);
    lp_map_search_layout(600, 600, &lay);
    ck("layout 600 boundary side", lay.side_by_side, 1);

    /* Inspector teleport + group actions. */
    int32_t route = -1, enabled = -1;
    lp_map_search_inspector_teleport(0, 0, &route, &enabled);
    ck("inspector by handle", route, LP_MAP_SEARCH_TP_BY_HANDLE);
    ck("inspector enabled", enabled, 1);
    lp_map_search_inspector_teleport(1, 0, &route, &enabled);
    ck("inspector by name", route, LP_MAP_SEARCH_TP_BY_NAME);
    lp_map_search_inspector_teleport(1, 1, &route, &enabled);
    ck("inspector unavailable", route, LP_MAP_SEARCH_TP_UNAVAILABLE);
    ck("inspector disabled", enabled, 0);
    LpMapSearchGroupStep gs{};
    lp_map_search_group_step(1, 0, 100, 0, 0, &gs);
    ck("group member", gs.action, LP_MAP_SEARCH_GROUP_MEMBER);
    ck("group member no join", gs.join_enabled, 0);
    lp_map_search_group_step(0, 1, 0, 0, 0, &gs);
    ck("group join free", gs.action, LP_MAP_SEARCH_GROUP_JOIN_FREE);
    ck("group join enabled", gs.join_enabled, 1);
    lp_map_search_group_step(0, 1, 50, 0, 0, &gs);
    ck("group join fee", gs.action, LP_MAP_SEARCH_GROUP_JOIN_FEE);
    ck("group fee not armed", gs.needs_fee_confirmation, 0);
    lp_map_search_group_step(0, 1, 50, 1, 0, &gs);
    ck("group confirm fee", gs.action, LP_MAP_SEARCH_GROUP_CONFIRM_FEE);
    ck("group fee armed", gs.needs_fee_confirmation, 1);
    lp_map_search_group_step(0, 1, 50, 1, 1, &gs);
    ck("group joining disables", gs.join_enabled, 0);
    lp_map_search_group_step(0, 0, 0, 0, 0, &gs);
    ck("group invite only", gs.action, LP_MAP_SEARCH_GROUP_INVITE_ONLY);
    lp_map_search_group_step(1, 1, 50, 1, 0, &gs);
    ck("member fee confirm never", gs.needs_fee_confirmation, 0);

    /* Slash teleport safety. */
    int32_t slash = -1;
    lp_map_search_slash_step(0, 1, 1, 0, 0, &slash);
    ck("slash unparsed", slash, LP_MAP_SEARCH_SLASH_NOT_HANDLED);
    lp_map_search_slash_step(1, 0, 1, 0, 0, &slash);
    ck("slash disconnected", slash, LP_MAP_SEARCH_SLASH_NOT_HANDLED);
    lp_map_search_slash_step(1, 1, 1, 0, 0, &slash);
    ck("slash launch", slash, LP_MAP_SEARCH_SLASH_LAUNCH);
    lp_map_search_slash_step(1, 1, 1, 0, 1, &slash);
    ck("slash failed notice", slash, LP_MAP_SEARCH_SLASH_FAILED_NOTICE);
    lp_map_search_slash_step(1, 1, 1, 0, 2, &slash);
    ck("slash cancel rethrow", slash, LP_MAP_SEARCH_SLASH_RETHROW_CANCEL);
    lp_map_search_slash_step(1, 1, 0, 1, 0, &slash);
    ck("slash local same region", slash, LP_MAP_SEARCH_SLASH_LOCAL);
    lp_map_search_slash_step(1, 1, 0, 0, 0, &slash);
    ck("slash could not start", slash, LP_MAP_SEARCH_SLASH_COULD_NOT_START);
    ck("slash bad outcome", lp_map_search_slash_step(1,1,1,0,3,&slash),
       LP_INVALID_ARGUMENT);

    /* LocalGridServer map serving. */
    LpMapSearchLocalTileStep lt{};
    lp_map_search_local_tile(1, 1, 1000, 1000, 1000, 1000, &lt);
    ck("local tile 200", lt.status, 200);
    ck("local tile covers", lt.covers_local, 1);
    lp_map_search_local_tile(1, 1, 1001, 1000, 1000, 1000, &lt);
    ck("local water tile 404", lt.status, 404);
    lp_map_search_local_tile(0, 1, 1000, 1000, 1000, 1000, &lt);
    ck("local bad filename 404", lt.status, 404);
    lp_map_search_local_tile(1, 2, 1000, 1000, 1001, 1001, &lt);
    ck("local zoom2 span covers", lt.status, 200);
    ck("local zoom2 span", lt.span, 2);
    lp_map_search_local_tile(1, 99, 896, 896, 1000, 1000, &lt);
    ck("local zoom clamp", lt.zoom, 8);
    ck("local zoom8 covers", lt.status, 200);
    int32_t reply = -1;
    lp_map_search_local_reply(0, 1, &reply);
    ck("local block reply", reply, LP_MAP_SEARCH_LOCAL_BLOCK);
    lp_map_search_local_reply(0, 0, &reply);
    ck("local empty reply", reply, LP_MAP_SEARCH_LOCAL_EMPTY);
    lp_map_search_local_reply(1, 1, &reply);
    ck("local name match", reply, LP_MAP_SEARCH_LOCAL_BLOCK);
    lp_map_search_local_reply(1, 0, &reply);
    ck("local name sentinel", reply, LP_MAP_SEARCH_LOCAL_SENTINEL);

    /* Constants + exact strings. */
    const long long want_const[12] = {48, 280, 112, 200, 12, 64,
        8000, 15000, 3000, 128,
        (long long)(int32_t)0xFF1B3A5Cu, (long long)(int32_t)0xFF80E8B8u};
    for (int i = 0; i < 12; i++) {
        int64_t c = 0; char b[64];
        lp_map_search_constant(i, &c);
        std::snprintf(b, sizeof b, "constant %d", i);
        ck(b, (long long)c, want_const[i]);
    }
    int64_t c = 0;
    ck("constant bad", lp_map_search_constant(12, &c), LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    lp_map_search_string(16, &s); cks("string loading parcel", s,
        "Loading parcel details\xE2\x80\xA6");
    lp_map_search_string(36, &s); cks("string join group", s, "Join Group");
    lp_map_search_string(46, &s); cks("string slash failed", s,
        "Teleport to \"%s\" failed: %s");
    lp_map_search_string(50, &s); cks("string map-server-url", s, "map-server-url");
    ck("string bad", lp_map_search_string(999, &s), LP_INVALID_ARGUMENT);
    ck("string null", lp_map_search_string(0, nullptr), LP_INVALID_ARGUMENT);

    std::printf("%s: %d checks, %d failures\n",
                failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
