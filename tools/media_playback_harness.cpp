/*
 * media_playback_harness — non-Qt check of the linkpoint-base C ABI
 * ObjectMedia playback surface (Phase 5, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_media_playback_* pure helper and lp_media_* playback
 * session verb in include/linkpoint_base.h against the labelled stub
 * and reports what each returns. The pure helpers compute for real
 * (nextPowerOfTwo / isValidEntrySize / resolveTextureSize /
 * isAutoPlayable / effectiveUrl / shouldNavigateOnEntry /
 * resolvePlugin / permitsInteract / firstClickShouldInteract /
 * MediaFrame.isValid); the session verbs fail honestly with
 * LP_NOT_LINKED / -1 until the base exports the ABI.
 *
 * Vectors are the Android trunk's own, pinned in
 * core/scene/MediaPlayback.kt (ObjectMediaPlayback) and
 * core/src/test/.../MediaPlaybackTest.kt (27/27) — landed on
 * Linkpoint-Android remote main 5c7f4e60 (sessions 267/268/269),
 * local 36ff396. The producer surface (the `x-mv:` fetch) is the
 * cycle-63 object_media_harness; this harness is the playback
 * half only.
 *
 * Deliberately NOT probed here: no video-decoder symbol (no
 * CEF/libvlc plugin exists yet — the resolver + registry +
 * controls are the seam a decoder plugs into); no LLSD-map parse
 * symbol (parseEntry / parseResponse stay base-internal); no
 * navigate-payload builder symbol (built base-internally by
 * lp_media_post_navigate); no texture-recreate-per-update symbol
 * (the trunk does not copy the viewer's Windows/Nvidia quirk);
 * no alt_image_enable fallback symbol (the face keeps its
 * diffuse texture until the first frame — nothing to call); no
 * Filament / renderer implementation symbol (the shell's
 * observable ends are lp_media_register_frame / lp_media_prune /
 * lp_media_get_texture); no plugin-idle / priority-throttle
 * symbol (per-frame drain is the shell's loop); no failed-map
 * retry back-off symbol (the trunk has none — a failed navigate
 * keeps the current entry); no first-click setting symbol beyond
 * the pure helper (the setting/relationship verdict is
 * shell-side). The live legs — frame upload into the Filament
 * media texture, dirty-rect uploads, 30 s prune, per-frame
 * drain, the ObjectMediaNavigate cap POST against the local
 * OpenSim MoapModule, autoplay settings round-trip — wait on
 * the .so + a live session + a decoder, and are specified in
 * docs/MEDIA-PLAYBACK-PARAMETERS.md, not probed here.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/).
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

int main() {
    std::printf("ObjectMedia playback (Phase 5) — stub check\n");

    const char* kObjectId = "00000005-0000-0000-0000-00000000004d";
    const char* kMediaId = "aaaaaaaa-1111-2222-3333-444444444444";
    const char* kHome = "https://example.com/";
    const char* kPage = "https://example.com/page";
    const char* kOther = "https://example.com/other";

    /* Constants. */
    check("max texture size is 2048 (a REJECTION bound, not a clamp)",
          LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE == 2048);
    check("low-priority max size is 256",
          LP_MEDIA_PLAYBACK_LOW_PRIORITY_MAX_SIZE == 256);
    check("max inactive time is 30000 ms",
          LP_MEDIA_PLAYBACK_MAX_INACTIVE_MS == 30000);
    check("default texture size is 1024 (trunk choice, not the viewer)",
          LP_MEDIA_PLAYBACK_DEFAULT_TEXTURE_SIZE == 1024);
    check("max queued frames is 256",
          LP_MEDIA_MAX_FRAMES_QUEUED == 256);
    check("PERM_NONE is 0", LP_MEDIA_PERM_NONE == 0x0);
    check("PERM_OWNER is 0x1", LP_MEDIA_PERM_OWNER == 0x1);
    check("PERM_GROUP is 0x2", LP_MEDIA_PERM_GROUP == 0x2);
    check("PERM_ANYONE is 0x4", LP_MEDIA_PERM_ANYONE == 0x4);
    check("PERM_ALL is 0x7", LP_MEDIA_PERM_ALL == 0x7);
    check("navigate cap name is \"ObjectMediaNavigate\"",
          std::strcmp(LP_MEDIA_NAVIGATE_CAP_NAME,
                      "ObjectMediaNavigate") == 0);
    check("parcel autoplay default is 1",
          LP_MEDIA_AUTOPLAY_PARCEL_DEFAULT == 1);
    check("tentative autoplay default is 1",
          LP_MEDIA_AUTOPLAY_TENTATIVE_DEFAULT == 1);

    /* nextPowerOfTwo. */
    check("next power of two of 1 is 1",
          lp_media_playback_next_power_of_two(1) == 1);
    check("next power of two of 0 is 1",
          lp_media_playback_next_power_of_two(0) == 1);
    check("next power of two of 2 is 2",
          lp_media_playback_next_power_of_two(2) == 2);
    check("next power of two of 3 is 4",
          lp_media_playback_next_power_of_two(3) == 4);
    check("next power of two of 300 is 512",
          lp_media_playback_next_power_of_two(300) == 512);
    check("next power of two of 1000 is 1024",
          lp_media_playback_next_power_of_two(1000) == 1024);
    check("next power of two of 2048 is 2048",
          lp_media_playback_next_power_of_two(2048) == 2048);

    /* isValidEntrySize — 2048 is a rejection bound, not a clamp. */
    check("2049 wide is rejected",
          lp_media_playback_is_valid_entry_size(2049, 256) == 0);
    check("2049 high is rejected",
          lp_media_playback_is_valid_entry_size(256, 2049) == 0);
    check("2048x2048 is valid",
          lp_media_playback_is_valid_entry_size(2048, 2048) == 1);
    check("0x0 (unset) is valid",
          lp_media_playback_is_valid_entry_size(0, 0) == 1);
    check("a negative size is rejected",
          lp_media_playback_is_valid_entry_size(-1, 256) == 0);

    /* resolveTextureSize. */
    int32_t w = 0, h = 0;
    lp_media_playback_resolve_texture_size(512, 256, 0, 0, 0, &w, &h);
    check("entry size 512x256 wins", w == 512 && h == 256);
    lp_media_playback_resolve_texture_size(0, 0, 512, 256, 0, &w, &h);
    check("natural size 512x256 wins when the entry is unset",
          w == 512 && h == 256);
    lp_media_playback_resolve_texture_size(0, 0, 0, 0, 0, &w, &h);
    check("no size anywhere gives the 1024 default",
          w == 1024 && h == 1024);
    lp_media_playback_resolve_texture_size(300, 300, 0, 0, 0, &w, &h);
    check("300x300 rounds up to the power of two 512x512",
          w == 512 && h == 512);
    lp_media_playback_resolve_texture_size(3000, 3000, 0, 0, 0, &w, &h);
    check("3000x3000 resolves to the 2048 clamp (entry still rejected)",
          w == 2048 && h == 2048);
    lp_media_playback_resolve_texture_size(2048, 1000, 0, 0, 0, &w, &h);
    check("2048x1000 resolves to 2048x1024",
          w == 2048 && h == 1024);
    lp_media_playback_resolve_texture_size(1024, 512, 0, 0, 1, &w, &h);
    check("low priority halves 1024x512 to 256x128",
          w == 256 && h == 128);
    lp_media_playback_resolve_texture_size(256, 256, 0, 0, 1, &w, &h);
    check("low priority leaves 256x256 alone", w == 256 && h == 256);
    lp_media_playback_resolve_texture_size(512, 256, 0, 0, 0, nullptr,
                                          nullptr);
    check("NULL outs are ignored silently", true);

    /* isAutoPlayable — the three-way AND. */
    check("auto-playable when all three are on",
          lp_media_playback_is_auto_playable(1, 1, 1) == 1);
    check("not auto-playable when the entry flag is off",
          lp_media_playback_is_auto_playable(0, 1, 1) == 0);
    check("not auto-playable when the parcel setting is off",
          lp_media_playback_is_auto_playable(1, 0, 1) == 0);
    check("not auto-playable when the tentative flag is off",
          lp_media_playback_is_auto_playable(1, 1, 0) == 0);

    /* effectiveUrl. */
    char urlbuf[1024];
    check("effective URL is the current URL when set",
          lp_media_playback_effective_url(kPage, kHome, urlbuf,
                                          sizeof(urlbuf)) == 1 &&
              std::strcmp(urlbuf, kPage) == 0);
    check("effective URL falls back to the home URL",
          lp_media_playback_effective_url("", kHome, urlbuf,
                                          sizeof(urlbuf)) == 1 &&
              std::strcmp(urlbuf, kHome) == 0);
    check("no URL at all reports 0 with an empty out",
          lp_media_playback_effective_url("", "", urlbuf,
                                          sizeof(urlbuf)) == 0 &&
              urlbuf[0] == '\0');

    /* shouldNavigateOnEntry. */
    check("a new auto-playable impl navigates",
          lp_media_playback_should_navigate(1, kPage, kHome, "", 0, 0, 1,
                                            1) == 1);
    check("a new impl without auto-play does not navigate",
          lp_media_playback_should_navigate(0, kPage, kHome, "", 0, 0, 1,
                                            1) == 0);
    check("an update from this viewer never navigates",
          lp_media_playback_should_navigate(1, kPage, kHome, "", 0, 1, 1,
                                            1) == 0);
    check("a loaded impl navigates when the URL changed",
          lp_media_playback_should_navigate(1, kPage, kHome, kOther, 1, 0,
                                            1, 1) == 1);
    check("a loaded impl does not navigate when the URL is unchanged",
          lp_media_playback_should_navigate(1, kPage, kHome, kPage, 1, 0,
                                            1, 1) == 0);
    check("a loaded impl does not navigate on a self update",
          lp_media_playback_should_navigate(1, kPage, kHome, kOther, 1, 1,
                                            1, 1) == 0);
    check("an entry with no URL at all never navigates",
          lp_media_playback_should_navigate(1, "", "", "", 1, 0, 1,
                                            1) == 0);

    /* resolvePlugin. */
    check("text/html content type is WEB",
          lp_media_playback_resolve_plugin("https://example.com/",
                                          "text/html") ==
              LP_MEDIA_PLUGIN_WEB);
    check("text/html with a charset parameter is WEB",
          lp_media_playback_resolve_plugin("https://example.com/",
                                          "text/html; charset=utf-8") ==
              LP_MEDIA_PLUGIN_WEB);
    check("an upper-case content type is WEB",
          lp_media_playback_resolve_plugin("https://example.com/",
                                          "TEXT/HTML") ==
              LP_MEDIA_PLUGIN_WEB);
    check("video/mp4 is VIDEO",
          lp_media_playback_resolve_plugin("https://example.com/v.mp4",
                                          "video/mp4") ==
              LP_MEDIA_PLUGIN_VIDEO);
    check("audio/mpeg is VIDEO",
          lp_media_playback_resolve_plugin("https://example.com/a.mp3",
                                          "audio/mpeg") ==
              LP_MEDIA_PLUGIN_VIDEO);
    check("image/png is UNKNOWN (no image plugin pinned)",
          lp_media_playback_resolve_plugin("https://example.com/i.png",
                                          "image/png") ==
              LP_MEDIA_PLUGIN_UNKNOWN);
    check("http with no type is UNKNOWN (HEAD probe first)",
          lp_media_playback_resolve_plugin("https://example.com/",
                                          nullptr) ==
              LP_MEDIA_PLUGIN_UNKNOWN);
    check("data: is WEB",
          lp_media_playback_resolve_plugin("data:text/html,hi",
                                          nullptr) ==
              LP_MEDIA_PLUGIN_WEB);
    check("file: is WEB",
          lp_media_playback_resolve_plugin("file:///x.html", nullptr) ==
              LP_MEDIA_PLUGIN_WEB);
    check("libvlc: is VIDEO",
          lp_media_playback_resolve_plugin("libvlc://x", nullptr) ==
              LP_MEDIA_PLUGIN_VIDEO);
    check("rtsp: is UNKNOWN",
          lp_media_playback_resolve_plugin("rtsp://example.com/x",
                                          nullptr) ==
              LP_MEDIA_PLUGIN_UNKNOWN);
    check("a NULL URL is UNKNOWN",
          lp_media_playback_resolve_plugin(nullptr, nullptr) ==
              LP_MEDIA_PLUGIN_UNKNOWN);

    /* permitsInteract. */
    check("PERM_ALL permits anyone",
          lp_media_playback_permits_interact(LP_MEDIA_PERM_ALL, 0, 0) ==
              1);
    check("PERM_OWNER permits the owner",
          lp_media_playback_permits_interact(LP_MEDIA_PERM_OWNER, 1, 0) ==
              1);
    check("PERM_OWNER does not permit a group member",
          lp_media_playback_permits_interact(LP_MEDIA_PERM_OWNER, 0, 1) ==
              0);
    check("PERM_GROUP permits a group member",
          lp_media_playback_permits_interact(LP_MEDIA_PERM_GROUP, 0, 1) ==
              1);
    check("PERM_NONE permits nobody, even owner + group",
          lp_media_playback_permits_interact(LP_MEDIA_PERM_NONE, 1, 1) ==
              0);

    /* firstClickShouldInteract. */
    check("a focused face gets the click through",
          lp_media_playback_first_click_interact(1, 0, 0) == 1);
    check("an unfocused face interacts when flag + setting allow",
          lp_media_playback_first_click_interact(0, 1, 1) == 1);
    check("an unfocused face does not interact when the setting blocks",
          lp_media_playback_first_click_interact(0, 1, 0) == 0);
    check("an unfocused face does not interact without the flag",
          lp_media_playback_first_click_interact(0, 0, 1) == 0);

    /* MediaFrame.isValid. */
    uint8_t pixels[64 * 64 * 4];
    std::memset(pixels, 0xFF, sizeof(pixels));
    LpMediaFrame good{512, 256, 0, 0, 64, 64, pixels, sizeof(pixels)};
    check("a well-formed frame is valid",
          lp_media_frame_is_valid(&good) == 1);
    LpMediaFrame overflow_x{512, 256, 500, 0, 64, 64, pixels,
                            sizeof(pixels)};
    check("a dirty rect past the right edge is invalid",
          lp_media_frame_is_valid(&overflow_x) == 0);
    LpMediaFrame overflow_y{512, 256, 0, 200, 64, 64, pixels,
                            sizeof(pixels)};
    check("a dirty rect past the bottom edge is invalid",
          lp_media_frame_is_valid(&overflow_y) == 0);
    LpMediaFrame zero_w{512, 256, 0, 0, 0, 64, pixels, sizeof(pixels)};
    check("a zero-width dirty rect is invalid",
          lp_media_frame_is_valid(&zero_w) == 0);
    LpMediaFrame short_rgba{512, 256, 0, 0, 64, 64, pixels,
                            sizeof(pixels) - 4};
    check("a short RGBA buffer is invalid",
          lp_media_frame_is_valid(&short_rgba) == 0);
    LpMediaFrame null_rgba{512, 256, 0, 0, 64, 64, nullptr,
                           sizeof(pixels)};
    check("a NULL RGBA pointer is invalid",
          lp_media_frame_is_valid(&null_rgba) == 0);
    check("a NULL frame is invalid",
          lp_media_frame_is_valid(nullptr) == 0);
    LpMediaFrame zero_tex{0, 0, 0, 0, 64, 64, pixels, sizeof(pixels)};
    check("a zero-size texture is invalid",
          lp_media_frame_is_valid(&zero_tex) == 0);

    /* Session verbs fail honestly (base not linked). */
    LpMediaImplState impl{};
    check("impl_for is LP_NOT_LINKED with a zeroed impl",
          lp_media_impl_for(kObjectId, 0, &impl) == LP_NOT_LINKED &&
              impl.state == LP_MEDIA_STATE_IDLE &&
              impl.current_url[0] == '\0' &&
              impl.media_texture_id[0] == '\0');
    check("impl_for with a NULL out is LP_NOT_LINKED",
          lp_media_impl_for(kObjectId, 0, nullptr) == LP_NOT_LINKED);
    check("play is LP_NOT_LINKED",
          lp_media_play(kObjectId, 0) == LP_NOT_LINKED);
    check("pause is LP_NOT_LINKED",
          lp_media_pause(kObjectId, 0) == LP_NOT_LINKED);
    check("stop is LP_NOT_LINKED",
          lp_media_stop(kObjectId, 0) == LP_NOT_LINKED);
    check("seek is LP_NOT_LINKED",
          lp_media_seek(kObjectId, 0, 42.5f) == LP_NOT_LINKED);
    check("navigate is LP_NOT_LINKED",
          lp_media_navigate(kObjectId, 0, kPage, "text/html") ==
              LP_NOT_LINKED);
    check("navigate with a NULL URL is LP_NOT_LINKED",
          lp_media_navigate(kObjectId, 0, nullptr, nullptr) ==
              LP_NOT_LINKED);
    check("submit_frame is -1 (base not linked)",
          lp_media_submit_frame(kObjectId, 0, &good) == -1);
    check("submit_frame with a NULL frame is -1",
          lp_media_submit_frame(kObjectId, 0, nullptr) == -1);
    LpMediaFrameEvent drained[4];
    size_t drained_count = 99;
    check("drain_frames is LP_NOT_LINKED with count 0",
          lp_media_drain_frames(drained, 4, &drained_count) ==
                  LP_NOT_LINKED &&
              drained_count == 0);
    check("drain_frames with a NULL count is LP_NOT_LINKED",
          lp_media_drain_frames(drained, 4, nullptr) == LP_NOT_LINKED);
    check("mark_texture_created is LP_NOT_LINKED",
          lp_media_mark_texture_created(kObjectId, 0) == LP_NOT_LINKED);
    char bounce[1024];
    std::strncpy(bounce, "stale", sizeof(bounce) - 1);
    check("on_location_changed is FAILED with an empty bounce URL",
          lp_media_on_location_changed(kObjectId, 0, kOther, 0, 0, bounce,
                                       sizeof(bounce)) ==
                  LP_MEDIA_NAV_FAILED &&
              bounce[0] == '\0');
    check("on_location_changed with a NULL bounce buffer is FAILED",
          lp_media_on_location_changed(kObjectId, 0, kOther, 0, 0, nullptr,
                                       0) == LP_MEDIA_NAV_FAILED);
    check("post_navigate is LP_NOT_LINKED",
          lp_media_post_navigate(kObjectId, 0, kPage) == LP_NOT_LINKED);
    check("start_on_fetch is LP_NOT_LINKED",
          lp_media_start_on_fetch(kObjectId) == LP_NOT_LINKED);
    check("register_frame is -1 (base not linked)",
          lp_media_register_frame(kMediaId, &good, 0xFFFFFFFFu, 1) == -1);
    check("register_frame with a NULL frame is -1",
          lp_media_register_frame(kMediaId, nullptr, 0xFFFFFFFFu, 1) ==
              -1);
    check("prune is -1 (base not linked)",
          lp_media_prune(123456789) == -1);
    LpMediaTexture tex{};
    check("get_texture is -1 (base not linked)",
          lp_media_get_texture(kMediaId, &tex) == -1);
    check("get_texture with a NULL out is -1",
          lp_media_get_texture(kMediaId, nullptr) == -1);
    LpMediaAutoplaySettings autoplay{};
    check("autoplay_get is LP_NOT_LINKED with both defaults echoed",
          lp_media_autoplay_get(&autoplay) == LP_NOT_LINKED &&
              autoplay.parcel_auto_play_enable == 1 &&
              autoplay.tentative_auto_play == 1);
    check("autoplay_get with a NULL out is LP_NOT_LINKED",
          lp_media_autoplay_get(nullptr) == LP_NOT_LINKED);
    LpMediaAutoplaySettings off{0, 0};
    check("autoplay_set is LP_NOT_LINKED",
          lp_media_autoplay_set(&off) == LP_NOT_LINKED);

    std::printf("media-playback: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
