/*
 * object_media_harness — non-Qt check of the linkpoint-base C ABI
 * per-face media / ObjectMedia surface (Phase 5, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_media_* pure helper and session verb in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The pure helpers compute for real
 * (parseMediaVersion / isNewerVersion / isNullId / the
 * mediaTextureIdsFor keep-or-replace rule); the session verbs fail
 * honestly with LP_NOT_LINKED / -1 until the base exports the ABI.
 *
 * Vectors are the Android trunk's own, pinned in
 * core/scene/ObjectMedia.kt, core/scene/Objects.kt (SimObject
 * .mediaVersion / .mediaTextureIds), core/scene/ObjectDecoder.kt
 * (full + compressed MediaURL capture), core/net/Caps.kt
 * (WANTED += "ObjectMedia"), core/scene/SceneStore.kt
 * (applyObjectMedia + pending cache), core/ViewerSession.kt
 * (checkObjectMedia / fetchObjectMedia) and
 * core/src/test/.../ObjectMediaTest.kt (13/13) — landed on
 * Linkpoint-Android remote main c36b5ac6 (sessions 265/266),
 * local a7c818b.
 *
 * The spec fact, pinned cf58687 (design §6): there is NO
 * ObjectMedia UDP message. It is an HTTP capability
 * (LLObjectMediaDataClient): the simulator announces a new media
 * version in the ObjectUpdate MediaURL field — the string
 * `x-mv:<10-digit version>/<update uuid>` — and the viewer pulls
 * the cap, POSTing `{object_id, media_version}` and receiving
 * `{object_media_data: [LLMediaEntry, ...], media_version}`. One
 * entry per face, in texture-index order; a null entry means that
 * face has no media. OpenSim's MoapModule serves the same cap.
 *
 * Deliberately NOT probed here: no playback symbol exists (video
 * frame updates into the media texture are session 267's
 * in-flight Android chunk — do NOT mirror them here), no LLSD-map
 * parse symbol (parseEntry / parseResponse take LLSD maps; the
 * map parse stays base-internal — the shell's observable ends
 * are lp_media_entry_at / lp_media_whitelist_*), no
 * request-payload builder symbol (the `{object_id,
 * media_version}` POST body is built base-internally by
 * lp_media_fetch), no media-texture draw / Filament symbol (the
 * renderer owns the texture; the shell's observable end is the
 * per-face media texture id list), no ObjectMedia UDP symbol
 * (none exists). The live legs — cap fetch against the local
 * OpenSim MoapModule, the pending-cache apply on Full arrival,
 * the 8/batch cap, the 30 s failure cooldown, region-change
 * clearing — wait on the .so + a live session, and are specified
 * in docs/OBJECT-MEDIA-PARAMETERS.md, not probed here.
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
    std::printf("per-face media / ObjectMedia (Phase 5) — stub check\n");

    const char* kUpdateId = "11111111-2222-3333-4444-555555555555";
    const char* kVersion1 = "x-mv:0000000001/11111111-2222-3333-4444-555555555555";
    const char* kVersion2 = "x-mv:0000000002/11111111-2222-3333-4444-555555555555";
    const char* kVersion0 = "x-mv:0000000000/00000000-0000-0000-0000-000000000000";
    const char* kObjectId = "00000005-0000-0000-0000-00000000004d";

    /* Constants. */
    check("version prefix is \"x-mv:\"",
          std::strcmp(LP_MEDIA_VERSION_PREFIX, "x-mv:") == 0);
    check("cap name is \"ObjectMedia\"",
          std::strcmp(LP_MEDIA_CAP_NAME, "ObjectMedia") == 0);
    check("null media texture id is the nil UUID",
          std::strcmp(LP_MEDIA_NULL_UUID,
                      "00000000-0000-0000-0000-000000000000") == 0);
    check("controls STANDARD is 0", LP_MEDIA_CONTROLS_STANDARD == 0);
    check("controls MINI is 1", LP_MEDIA_CONTROLS_MINI == 1);
    check("max fetches per sync is 8", LP_MEDIA_MAX_FETCHES_PER_SYNC == 8);
    check("failure cooldown is 30000 ms", LP_MEDIA_FETCH_COOLDOWN_MS == 30000);

    /* Perms bits (llmediaentry.h:326-336): a fresh entry allows
     * everyone — the viewer's LLMediaEntry ctor sets
     * mPermsInteract/mPermsControl to PERM_ALL, and the trunk's
     * parseEntry reads missing keys with intOr(..., PERM_ALL).
     * A missing perms key is NEVER 0 (PERM_NONE). */
    check("PERM bits are NONE 0 / OWNER 1 / GROUP 2 / ANYONE 4 / ALL 7",
          LP_MEDIA_PERM_NONE == 0x0 && LP_MEDIA_PERM_OWNER == 0x1 &&
              LP_MEDIA_PERM_GROUP == 0x2 && LP_MEDIA_PERM_ANYONE == 0x4 &&
              LP_MEDIA_PERM_ALL == 0x7);

    /* parseMediaVersion. */
    LpMediaVersion v;
    check("parse version1 reads version 1",
          lp_media_parse_version(kVersion1, &v) == 1 && v.version == 1);
    check("parse version1 reads the update id",
          std::strcmp(v.update_id, kUpdateId) == 0);
    check("parse version0 reads version 0",
          lp_media_parse_version(kVersion0, &v) == 1 && v.version == 0);
    check("parse version0 reads the nil update id",
          std::strcmp(v.update_id, LP_MEDIA_NULL_UUID) == 0);
    check("parse version2 reads version 2",
          lp_media_parse_version(kVersion2, &v) == 1 && v.version == 2);
    check("parse rejects NULL", lp_media_parse_version(nullptr, &v) == 0);
    check("parse rejects the empty string",
          lp_media_parse_version("", &v) == 0);
    check("parse rejects a bare media URL",
          lp_media_parse_version("https://example.com/video.mp4", &v) == 0);
    check("parse rejects a version with no slash",
          lp_media_parse_version("x-mv:0000000001", &v) == 0);
    check("parse rejects a non-numeric version",
          lp_media_parse_version(
              "x-mv:abc/11111111-2222-3333-4444-555555555555", &v) == 0);
    check("parse rejects a malformed update uuid",
          lp_media_parse_version("x-mv:0000000001/not-a-uuid", &v) == 0);
    check("parse rejects an empty version field",
          lp_media_parse_version(
              "x-mv:/11111111-2222-3333-4444-555555555555", &v) == 0);
    check("parse rejects a wrong prefix",
          lp_media_parse_version(
              "mv:0000000001/11111111-2222-3333-4444-555555555555",
              &v) == 0);
    check("parse rejects trailing junk after the uuid",
          lp_media_parse_version(
              "x-mv:0000000001/11111111-2222-3333-4444-555555555555x",
              &v) == 0);
    check("parse accepts a negative version, matching toLongOrNull",
          lp_media_parse_version(
              "x-mv:-1/11111111-2222-3333-4444-555555555555", &v) == 1 &&
              v.version == -1);

    /* isNewerVersion — strictly greater; equal is a re-delivery. */
    LpMediaVersion v1{1, ""};
    LpMediaVersion v2{2, ""};
    std::strncpy(v1.update_id, kUpdateId, sizeof(v1.update_id) - 1);
    std::strncpy(v2.update_id, kUpdateId, sizeof(v2.update_id) - 1);
    check("a first fetch is newer than nothing",
          lp_media_is_newer_version(&v1, 1, nullptr, 0) == 1);
    LpMediaVersion v0parsed{};
    check("version 0 is newer than nothing (first fetch)",
          lp_media_parse_version(kVersion0, &v0parsed) == 1 &&
              lp_media_is_newer_version(&v0parsed, 1, nullptr, 0) == 1);
    check("version 2 is newer than version 1",
          lp_media_is_newer_version(&v2, 1, &v1, 1) == 1);
    check("an equal version is NOT newer (re-delivery)",
          lp_media_is_newer_version(&v1, 1, &v1, 1) == 0);
    check("an older version is NOT newer",
          lp_media_is_newer_version(&v1, 1, &v2, 1) == 0);
    check("a null fetched version is never newer",
          lp_media_is_newer_version(nullptr, 0, &v1, 1) == 0);
    check("null fetched vs null last is NOT newer",
          lp_media_is_newer_version(nullptr, 0, nullptr, 0) == 0);

    /* isNullId. */
    check("the nil UUID is null", lp_media_is_null_id(LP_MEDIA_NULL_UUID) == 1);
    check("a real uuid is not null", lp_media_is_null_id(kUpdateId) == 0);
    check("the empty string is not null", lp_media_is_null_id("") == 0);
    check("NULL is not null", lp_media_is_null_id(nullptr) == 0);

    /* mediaTextureIdsFor — the keep-or-replace rule. Fresh ids are
     * supplied by the caller (the base mints them); this helper only
     * applies the rule, so it stays deterministic. */
    const char kFreshA[37] = "aaaaaaaa-1111-2222-3333-444444444444";
    const char kFreshB[37] = "bbbbbbbb-1111-2222-3333-444444444444";
    const char kFreshC[37] = "cccccccc-1111-2222-3333-444444444444";
    const char kFreshD[37] = "dddddddd-1111-2222-3333-444444444444";
    const char kFreshE[37] = "eeeeeeee-1111-2222-3333-444444444444";
    const char kFreshF[37] = "ffffffff-1111-2222-3333-444444444444";
    char fresh1[3][37];
    char fresh2[3][37];
    std::strncpy(fresh1[0], kFreshA, 36); fresh1[0][36] = '\0';
    std::strncpy(fresh1[1], kFreshB, 36); fresh1[1][36] = '\0';
    std::strncpy(fresh1[2], kFreshC, 36); fresh1[2][36] = '\0';
    std::strncpy(fresh2[0], kFreshD, 36); fresh2[0][36] = '\0';
    std::strncpy(fresh2[1], kFreshE, 36); fresh2[1][36] = '\0';
    std::strncpy(fresh2[2], kFreshF, 36); fresh2[2][36] = '\0';
    int has_media[3] = {1, 0, 1};
    char ids[3][37];
    check("first fetch mints fresh ids for media faces",
          lp_media_next_texture_ids(has_media, 3, nullptr, 0, fresh1, ids, 3) == 1 &&
              std::strcmp(ids[0], kFreshA) == 0);
    check("a face with no media gets the null id",
          std::strcmp(ids[1], LP_MEDIA_NULL_UUID) == 0);
    check("the third face gets its own fresh id",
          std::strcmp(ids[2], kFreshC) == 0);
    check("fresh ids differ per media face",
          std::strcmp(ids[0], ids[2]) != 0);
    char ids2[3][37];
    check("a re-fetch keeps the ids stable (no texture churn)",
          lp_media_next_texture_ids(has_media, 3, ids, 3, fresh2, ids2, 3) == 1 &&
              std::strcmp(ids2[0], kFreshA) == 0 &&
              std::strcmp(ids2[1], LP_MEDIA_NULL_UUID) == 0 &&
              std::strcmp(ids2[2], kFreshC) == 0);
    int has_media2[3] = {0, 1, 1};
    char ids3[3][37];
    check("a face losing media drops to the null id",
          lp_media_next_texture_ids(has_media2, 3, ids, 3, fresh2, ids3, 3) == 1 &&
              std::strcmp(ids3[0], LP_MEDIA_NULL_UUID) == 0);
    check("a face gaining media gets a fresh id",
          std::strcmp(ids3[1], kFreshE) == 0);
    check("an unchanged media face keeps its id",
          std::strcmp(ids3[2], kFreshC) == 0);
    char nil_prev[3][37];
    for (int i = 0; i < 3; i++) {
        std::memcpy(nil_prev[i], LP_MEDIA_NULL_UUID, 36);
        nil_prev[i][36] = '\0';
    }
    int has_media3[3] = {1, 1, 1};
    char ids4[3][37];
    check("a previous null id is replaced by a fresh id",
          lp_media_next_texture_ids(has_media3, 3, nil_prev, 3, fresh1, ids4, 3) == 1 &&
              std::strcmp(ids4[0], kFreshA) == 0 &&
              std::strcmp(ids4[1], kFreshB) == 0 &&
              std::strcmp(ids4[2], kFreshC) == 0);
    check("zero faces is a no-op success",
          lp_media_next_texture_ids(has_media, 0, nullptr, 0, fresh1, ids, 3) == 1);
    check("a too-small out buffer is rejected",
          lp_media_next_texture_ids(has_media, 3, nullptr, 0, fresh1, ids, 2) == 0);
    check("a NULL has_media is rejected",
          lp_media_next_texture_ids(nullptr, 3, nullptr, 0, fresh1, ids, 3) == 0);

    /* Session verbs fail honestly (base not linked). */
    LpMediaEntry entry{};
    std::strncpy(entry.home_url, "https://example.com/a", sizeof(entry.home_url) - 1);
    entry.auto_loop = 1;
    int hm[2] = {1, 0};
    check("apply is LP_NOT_LINKED",
          lp_media_apply(kObjectId, &entry, hm, 1, kVersion1) == LP_NOT_LINKED);
    check("apply with a NULL id is LP_NOT_LINKED",
          lp_media_apply(nullptr, &entry, hm, 1, kVersion1) == LP_NOT_LINKED);
    char verbuf[64];
    check("version_for is LP_NOT_LINKED with an empty out",
          lp_media_version_for(kObjectId, verbuf, sizeof(verbuf)) == LP_NOT_LINKED &&
              verbuf[0] == '\0');
    check("version_for with a NULL out is LP_NOT_LINKED",
          lp_media_version_for(kObjectId, nullptr, 0) == LP_NOT_LINKED);
    char texids[4][37];
    size_t texcount = 99;
    check("texture_ids_for is LP_NOT_LINKED with count 0",
          lp_media_texture_ids_for(kObjectId, texids, 4, &texcount) == LP_NOT_LINKED &&
              texcount == 0);
    check("texture_ids_for with a NULL count is LP_NOT_LINKED",
          lp_media_texture_ids_for(kObjectId, texids, 4, nullptr) == LP_NOT_LINKED);
    check("faces_count returns -1 (unknown / base not linked)",
          lp_media_faces_count(kObjectId) == -1);
    check("faces_count with a NULL id returns -1",
          lp_media_faces_count(nullptr) == -1);
    LpMediaEntry got{};
    check("entry_at is LP_NOT_LINKED with a zeroed entry except perms",
          lp_media_entry_at(kObjectId, 0, &got) == LP_NOT_LINKED &&
              got.home_url[0] == '\0' && got.controls == 0);
    check("entry_at echoes the trunk fresh-entry perms default (PERM_ALL, not PERM_NONE)",
          got.perms_interact == LP_MEDIA_PERM_ALL &&
              got.perms_control == LP_MEDIA_PERM_ALL);
    check("whitelist_count returns -1 (unknown / base not linked)",
          lp_media_whitelist_count(kObjectId, 0) == -1);
    char wlbuf[256];
    check("whitelist_at is LP_NOT_LINKED with an empty out",
          lp_media_whitelist_at(kObjectId, 0, 0, wlbuf, sizeof(wlbuf)) == LP_NOT_LINKED &&
              wlbuf[0] == '\0');
    LpMediaVersion last{};
    check("last_fetched is LP_NOT_LINKED with a zeroed version",
          lp_media_last_fetched(kObjectId, &last) == LP_NOT_LINKED &&
              last.version == 0 && last.update_id[0] == '\0');
    check("has_pending is 0 (no pending response / base not linked)",
          lp_media_has_pending(kObjectId) == 0);
    check("check is LP_NOT_LINKED", lp_media_check() == LP_NOT_LINKED);
    check("fetch is LP_NOT_LINKED",
          lp_media_fetch(kObjectId) == LP_NOT_LINKED);
    check("fetch with a NULL id is LP_NOT_LINKED",
          lp_media_fetch(nullptr) == LP_NOT_LINKED);
    check("clear_on_region_change is LP_NOT_LINKED",
          lp_media_clear_on_region_change() == LP_NOT_LINKED);

    std::printf("object-media: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
