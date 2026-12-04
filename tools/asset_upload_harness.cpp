/*
 * asset_upload_harness — non-Qt check of the linkpoint-base
 * C ABI ASSET UPLOAD WORKFLOW surface (mirror cycle 120,
 * Dec 3, 2026: Android remote main 6bb511b5, parent
 * d7fb4747 — "feat: add asset upload workflow and render
 * settings", ASSET-UPLOAD HALF ONLY). The pure helpers
 * (kind detection, permission mask, readiness gate,
 * inspectors, Collada axis/shininess/GLB/fan, mesh encoder
 * routing, cache buckets/policy/purge, preloader planner
 * scores, avatar-system support) are computed by the stub
 * FOR REAL and are checked against the trunk's
 * AssetUploadLogic / ColladaToGltfConverter /
 * MeshUploadEncoder / DiskByteCache / BackgroundAssetCache /
 * PredictiveTexturePreloader / AvatarAppearance /
 * AvatarRig / SceneStore rules transcribed in
 * docs/ASSET-UPLOAD-PARAMETERS.md. The twenty session
 * verbs fail honestly as LP_NOT_LINKED (a real upload
 * needs a live session AND the region's
 * NewFileAgentInventory capability, which the stub cannot
 * know). The preloader tuning helpers
 * (lp_predictive_max_requests_per_pass,
 * lp_predictive_near_halo_radius_meters,
 * lp_predictive_effective_interval_ms,
 * lp_predictive_outer_range_meters,
 * lp_predictive_select_target_mip_dimension) and the
 * LpPredictivePreloadTelemetry struct already landed in
 * cycle 116 and are covered by render_settings_harness —
 * this harness cross-checks only the cycle-120 CORRECTION
 * to lp_predictive_outer_range_meters (the trunk takes
 * min(draw*1.18, draw+36) with draw clamped >= 16 m, not
 * the sum cycle 116 computed).
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * the magic fallback needs the FULL 4-byte PNG signature
 * and the 3-byte JPEG prefix; OggS is magic-only (a .ogg
 * extension with non-OggS bytes is not Ogg); a WAV needs
 * size >= 44 and the format label is "RIFF WAVE (.wav)";
 * the not-PCM warning fires ONLY when a fmt chunk was
 * found with format != 1 (a missing fmt chunk warns
 * nothing); a data chunk is clamped to the bytes actually
 * present; BVH detection reads the first 4096 bytes
 * (detectKind's HIERARCHY window is 64 — different
 * function, different window); BVH "Frames:" / "Frame
 * Time:" match case-insensitively and jointCount is null
 * (-1) when there are no joints; a non-plausible .anim
 * header reports duration/priority null (-1); the
 * too-small animation formats as "Animation"; the
 * Collada "<COLLADA" match is case-insensitive and needs
 * a payload of at least 16 bytes; the MESH readiness
 * gate needs a Mesh inspection, not just the stage;
 * isColladaSource is what makes GLTF_READY the Collada
 * path — the stage alone does not say it; the outer
 * range is the MINIMUM, not the sum; battery saver caps
 * (not halves) the mip dims; the preloader never queues
 * in-viewport world prims (score rule, not a tick check
 * here — the tick is a session verb and stays
 * LP_NOT_LINKED).
 */
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static int streq(const char* a, const char* b) {
    return std::strcmp(a, b) == 0;
}

/* --- test payload builders --- */

/* Minimal RIFF/WAVE. format: 1 = PCM, 3 = float. When
 * junk_odd is set, a 5-byte odd "JUNK" chunk (plus its pad
 * byte) is inserted before "fmt " to exercise the chunk
 * walk's word alignment. Returns the total length. */
static size_t build_wav(unsigned char* buf, size_t cap, int format,
                        int channels, int rate, int bits, float seconds,
                        int junk_odd) {
    int bytes_per_sample = bits / 8;
    int byte_rate = rate * channels * bytes_per_sample;
    int data_bytes = static_cast<int>(byte_rate * seconds);
    size_t pos = 0;
    if (cap < 64) return 0;
    auto put4 = [&](const char* s) {
        std::memcpy(buf + pos, s, 4);
        pos += 4;
    };
    auto put32 = [&](uint32_t v) {
        buf[pos++] = static_cast<unsigned char>(v & 0xFF);
        buf[pos++] = static_cast<unsigned char>((v >> 8) & 0xFF);
        buf[pos++] = static_cast<unsigned char>((v >> 16) & 0xFF);
        buf[pos++] = static_cast<unsigned char>((v >> 24) & 0xFF);
    };
    auto put16 = [&](uint16_t v) {
        buf[pos++] = static_cast<unsigned char>(v & 0xFF);
        buf[pos++] = static_cast<unsigned char>((v >> 8) & 0xFF);
    };
    put4("RIFF");
    size_t riff_size_pos = pos;
    put32(0);
    put4("WAVE");
    if (junk_odd) {
        put4("JUNK");
        put32(5);
        std::memset(buf + pos, 0, 5);
        pos += 5;
        buf[pos++] = 0; /* odd-size pad byte */
    }
    put4("fmt ");
    put32(16);
    put16(static_cast<uint16_t>(format));
    put16(static_cast<uint16_t>(channels));
    put32(static_cast<uint32_t>(rate));
    put32(static_cast<uint32_t>(byte_rate));
    put16(static_cast<uint16_t>(channels * bytes_per_sample));
    put16(static_cast<uint16_t>(bits));
    put4("data");
    put32(static_cast<uint32_t>(data_bytes));
    if (pos + static_cast<size_t>(data_bytes) > cap) return 0;
    std::memset(buf + pos, 0, static_cast<size_t>(data_bytes));
    pos += static_cast<size_t>(data_bytes);
    uint32_t riff_size = static_cast<uint32_t>(pos - 8);
    buf[riff_size_pos] = static_cast<unsigned char>(riff_size & 0xFF);
    buf[riff_size_pos + 1] =
        static_cast<unsigned char>((riff_size >> 8) & 0xFF);
    buf[riff_size_pos + 2] =
        static_cast<unsigned char>((riff_size >> 16) & 0xFF);
    buf[riff_size_pos + 3] =
        static_cast<unsigned char>((riff_size >> 24) & 0xFF);
    return pos;
}

/* SL binary .anim header, little-endian. */
static void build_anim(unsigned char* buf, int version, int sub_version,
                       int32_t priority, float duration) {
    buf[0] = static_cast<unsigned char>(version & 0xFF);
    buf[1] = static_cast<unsigned char>((version >> 8) & 0xFF);
    buf[2] = static_cast<unsigned char>(sub_version & 0xFF);
    buf[3] = static_cast<unsigned char>((sub_version >> 8) & 0xFF);
    uint32_t p = static_cast<uint32_t>(priority);
    buf[4] = static_cast<unsigned char>(p & 0xFF);
    buf[5] = static_cast<unsigned char>((p >> 8) & 0xFF);
    buf[6] = static_cast<unsigned char>((p >> 16) & 0xFF);
    buf[7] = static_cast<unsigned char>((p >> 24) & 0xFF);
    std::memcpy(buf + 8, &duration, 4);
}

/* Minimal well-formed GLB: magic, version 2, total length,
 * JSON chunk "JSON" padded with spaces to a 4-byte
 * boundary. Returns the total length. */
static size_t build_glb(unsigned char* buf, size_t cap) {
    const char* json =
        "{\"asset\":{\"version\":\"2.0\",\"generator\":\"Linkpoint "
        "Collada-to-glTF Converter\"}}";
    size_t json_len = std::strlen(json);
    size_t json_padded = (json_len + 3) & ~static_cast<size_t>(3);
    size_t total = 20 + json_padded;
    if (cap < total) return 0;
    auto put32 = [&](size_t at, uint32_t v) {
        buf[at] = static_cast<unsigned char>(v & 0xFF);
        buf[at + 1] = static_cast<unsigned char>((v >> 8) & 0xFF);
        buf[at + 2] = static_cast<unsigned char>((v >> 16) & 0xFF);
        buf[at + 3] = static_cast<unsigned char>((v >> 24) & 0xFF);
    };
    put32(0, LP_COLLADA_GLB_MAGIC);
    put32(4, LP_COLLADA_GLB_VERSION);
    put32(8, static_cast<uint32_t>(total));
    put32(12, static_cast<uint32_t>(json_padded));
    put32(16, LP_COLLADA_CHUNK_JSON);
    std::memcpy(buf + 20, json, json_len);
    std::memset(buf + 20 + json_len, 0x20, json_padded - json_len);
    return total;
}

static const char kBvh[] =
    "HIERARCHY\n"
    "ROOT Hips\n"
    "{\n"
    "  OFFSET 0 0 0\n"
    "  CHANNELS 6 Xposition Yposition Zposition Zrotation Xrotation "
    "Yrotation\n"
    "  JOINT Chest\n"
    "  {\n"
    "    OFFSET 0 10 0\n"
    "    CHANNELS 3 Zrotation Xrotation Yrotation\n"
    "  }\n"
    "}\n"
    "MOTION\n"
    "Frames: 60\n"
    "Frame Time: 0.0333333\n"
    "0 0 0 0 0 0 0 0 0\n";

int main() {
    /* A. Kind detection. */
    {
        static const unsigned char png4[] = {0x89, 0x50, 0x4E, 0x47};
        static const unsigned char jpg3[] = {0xFF, 0xD8, 0xFF, 0xE0};
        static const unsigned char gltf_magic[] = {'g', 'l', 'T', 'F'};
        static const unsigned char collada[] =
            "<COLLADA xmlns=\"http://www.collada.org/2005/11/"
            "COLLADASchema\" version=\"1.4.1\">";
        static const unsigned char gltf_mesh[] =
            "{\"asset\":{\"version\":\"2.0\"},\"meshes\":[]}";
        static const unsigned char gltf_mat[] =
            "{\"asset\":{\"version\":\"2.0\"},\"materials\":[]}";
        static const unsigned char json_pbr[] =
            "{\"pbrMetallicRoughness\":{}}";
        static const unsigned char json_plain[] = "{\"foo\":1}";
        static const unsigned char hier[] = "HIERARCHY\nROOT Hips\n";
        static const unsigned char riff[] = {'R', 'I', 'F', 'F'};
        static const unsigned char oggs[] = {'O', 'g', 'g', 'S'};
        static const unsigned char unknown[] = {0x01, 0x02, 0x03, 0x04};

        check("A1 .dae ext -> MESH",
              lp_upload_kind_detect("crate.dae", nullptr, 0,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MESH);
        check("A2 <COLLADA> magic -> MESH",
              lp_upload_kind_detect("crate", collada, sizeof(collada) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MESH);
        check("A3 .glb ext -> MESH",
              lp_upload_kind_detect("crate.glb", nullptr, 0,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MESH);
        check("A4 glTF magic -> MESH",
              lp_upload_kind_detect("crate", gltf_magic, 4,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MESH);
        check("A5 .gltf with meshes -> MESH",
              lp_upload_kind_detect("crate.gltf", gltf_mesh,
                                    sizeof(gltf_mesh) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MESH);
        check("A6 .gltf without meshes -> MATERIAL",
              lp_upload_kind_detect("mat.gltf", gltf_mat,
                                    sizeof(gltf_mat) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MATERIAL);
        check("A7 .json with pbrMetallicRoughness -> MATERIAL",
              lp_upload_kind_detect("mat.json", json_pbr,
                                    sizeof(json_pbr) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MATERIAL);
        check("A8 .json with materials -> MATERIAL",
              lp_upload_kind_detect("mat.json", gltf_mat,
                                    sizeof(gltf_mat) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_MATERIAL);
        check("A9 plain .json falls through to the fallback",
              lp_upload_kind_detect("x.json", json_plain,
                                    sizeof(json_plain) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_TEXT);
        check("A10 image exts -> IMAGE",
              lp_upload_kind_detect("a.png", nullptr, 0,
                                    LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_IMAGE &&
                  lp_upload_kind_detect("a.jpg", nullptr, 0,
                                        LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_IMAGE &&
                  lp_upload_kind_detect("a.bmp", nullptr, 0,
                                        LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_IMAGE);
        check("A11 .anim/.bvh -> ANIMATION",
              lp_upload_kind_detect("a.anim", nullptr, 0,
                                    LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_ANIMATION &&
                  lp_upload_kind_detect("a.bvh", nullptr, 0,
                                        LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_ANIMATION);
        check("A12 .wav/.ogg -> SOUND",
              lp_upload_kind_detect("a.wav", nullptr, 0,
                                    LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_SOUND &&
                  lp_upload_kind_detect("a.ogg", nullptr, 0,
                                        LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_SOUND);
        check("A13 .lsl/.txt -> TEXT",
              lp_upload_kind_detect("a.lsl", nullptr, 0,
                                    LP_UPLOAD_KIND_MESH) ==
                      LP_UPLOAD_KIND_TEXT &&
                  lp_upload_kind_detect("a.txt", nullptr, 0,
                                        LP_UPLOAD_KIND_MESH) ==
                      LP_UPLOAD_KIND_TEXT);
        check("A14 full PNG signature, no ext -> IMAGE",
              lp_upload_kind_detect("x", png4, 4, LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_IMAGE);
        check("A15 2-byte PNG prefix is NOT enough (needs 4)",
              lp_upload_kind_detect("x", png4, 2, LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_TEXT);
        check("A16 FF D8 FF (+1 byte, size >= 4), no ext -> IMAGE",
              lp_upload_kind_detect("x", jpg3, 4, LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_IMAGE);
        check("A17 FF D8 alone is NOT enough (needs FF D8 FF)",
              lp_upload_kind_detect("x", jpg3, 2, LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_TEXT);
        check("A18 RIFF/OggS magic -> SOUND",
              lp_upload_kind_detect("x", riff, 4, LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_SOUND &&
                  lp_upload_kind_detect("x", oggs, 4, LP_UPLOAD_KIND_TEXT) ==
                      LP_UPLOAD_KIND_SOUND);
        check("A19 leading HIERARCHY -> ANIMATION",
              lp_upload_kind_detect("x", hier, sizeof(hier) - 1,
                                    LP_UPLOAD_KIND_TEXT) ==
                  LP_UPLOAD_KIND_ANIMATION);
        check("A20 unknown bytes -> fallback kind",
              lp_upload_kind_detect("x", unknown, 4, LP_UPLOAD_KIND_IMAGE) ==
                  LP_UPLOAD_KIND_IMAGE);
    }

    /* B. Collada source. */
    {
        static const unsigned char collada_lower[] =
            "<?xml version=\"1.0\"?><collada xmlns=\"x\">";
        static const unsigned char short_collada[] = "<collada";
        check("B1 .dae ext is a Collada source",
              lp_upload_is_collada_source("crate.dae", nullptr, 0) == 1);
        check("B2 <COLLADA> magic is a Collada source",
              lp_upload_is_collada_source(
                  "crate", reinterpret_cast<const unsigned char*>(
                               "<COLLADA xmlns=\"x\">"),
                  17) == 1);
        check("B3 <collada> lowercase matches (ignoreCase)",
              lp_upload_is_collada_source("crate", collada_lower,
                                          sizeof(collada_lower) - 1) == 1);
        check("B4 payload under 16 bytes is never a magic match",
              lp_upload_is_collada_source("crate", short_collada,
                                          sizeof(short_collada) - 1) == 0);
        check("B5 plain bytes are not a Collada source",
              lp_upload_is_collada_source(
                  "crate", reinterpret_cast<const unsigned char*>("hello "
                                                                  "world "
                                                                  "123456"),
                  16) == 0);
    }

    /* C. Permissions, costs, folders. */
    check("C1 all-on mask is 581632 (0x8E000)",
          lp_upload_next_owner_mask(1, 1, 1) == 581632);
    check("C2 all-off forces Transfer on (0x82000)",
          lp_upload_next_owner_mask(0, 0, 0) == 0x82000);
    check("C3 modify-only still forces Transfer on",
          lp_upload_next_owner_mask(1, 0, 0) == 0x86000);
    check("C4 copy-only keeps Transfer off (copy present)",
          lp_upload_next_owner_mask(0, 1, 0) == 0x88000);
    check("C5 transfer-only is MOVE|TRANSFER",
          lp_upload_next_owner_mask(0, 0, 1) == 0x82000);
    check("C6 modify+copy, no transfer -> 0x8C000 (no forcing: "
          "copy is on)",
          lp_upload_next_owner_mask(1, 1, 0) == 0x8C000);
    check("C7 costs: mesh/image/anim/sound 10, material/text 0",
          lp_upload_expected_cost(LP_UPLOAD_KIND_MESH) == 10 &&
              lp_upload_expected_cost(LP_UPLOAD_KIND_IMAGE) == 10 &&
              lp_upload_expected_cost(LP_UPLOAD_KIND_ANIMATION) == 10 &&
              lp_upload_expected_cost(LP_UPLOAD_KIND_SOUND) == 10 &&
              lp_upload_expected_cost(LP_UPLOAD_KIND_MATERIAL) == 0 &&
              lp_upload_expected_cost(LP_UPLOAD_KIND_TEXT) == 0);
    check("C8 default folders: 49/0/20/1/57/7",
          lp_upload_default_folder_type(LP_UPLOAD_KIND_MESH) == 49 &&
              lp_upload_default_folder_type(LP_UPLOAD_KIND_IMAGE) == 0 &&
              lp_upload_default_folder_type(LP_UPLOAD_KIND_ANIMATION) == 20 &&
              lp_upload_default_folder_type(LP_UPLOAD_KIND_SOUND) == 1 &&
              lp_upload_default_folder_type(LP_UPLOAD_KIND_MATERIAL) == 57 &&
              lp_upload_default_folder_type(LP_UPLOAD_KIND_TEXT) == 7);
    check("C9 script folder is 10, not the TEXT kind's 7",
          lp_upload_script_folder_type(1) == 10 &&
              lp_upload_script_folder_type(0) == 7);
    check("C10 permission bit values",
          LP_UPLOAD_PERM_TRANSFER == 0x2000 &&
              LP_UPLOAD_PERM_MODIFY == 0x4000 &&
              LP_UPLOAD_PERM_COPY == 0x8000 &&
              LP_UPLOAD_PERM_MOVE == 0x80000 &&
              LP_UPLOAD_NEXT_OWNER_MASK_DEFAULT == 581632);
    check("C11 dialog limits: name 63, desc 127, receipts 10",
          LP_UPLOAD_NAME_MAX_LEN == 63 && LP_UPLOAD_DESC_MAX_LEN == 127 &&
              LP_UPLOAD_RECEIPTS_MAX == 10);
    check("C12 dialog layout: wide >= 820dp, panels 1160/720",
          LP_UPLOAD_DIALOG_WIDE_DP == 820 &&
              LP_UPLOAD_DIALOG_MAX_WIDTH_WIDE_DP == 1160 &&
              LP_UPLOAD_DIALOG_MAX_WIDTH_NARROW_DP == 720);

    /* D. Readiness gate. */
    check("D1 parse error blocks everything",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_GLTF_READY, 1, 1, 1, 1) == 0);
    check("D2 Collada GLTF_READY + Mesh inspection + llMesh -> ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_GLTF_READY, 1, 1, 0, 0) == 1);
    check("D3 Collada GLTF_READY without llMesh -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_GLTF_READY, 1, 0, 0, 0) == 0);
    check("D4 Collada GLTF_READY without a Mesh inspection -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_GLTF_READY, 0, 1, 0, 0) == 0);
    check("D5 Collada PENDING_CONVERSION blocks the upload",
          lp_upload_is_ready(
              LP_UPLOAD_KIND_MESH,
              LP_MESH_STAGE_COLLADA_LOADED_PENDING_CONVERSION, 1, 1, 0,
              0) == 0);
    check("D6 Collada CONVERTING blocks the upload",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_CONVERTING_COLLADA_TO_GLTF, 1, 1,
                             0, 0) == 0);
    check("D7 direct glTF DIRECT_GLTF_READY + llMesh -> ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_DIRECT_GLTF_READY, 1, 1, 0, 0) ==
              1);
    check("D8 direct glTF without llMesh -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_DIRECT_GLTF_READY, 1, 0, 0, 0) ==
              0);
    check("D9 conversion failed -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH,
                             LP_MESH_STAGE_CONVERSION_FAILED, 1, 1, 0, 0) ==
              0);
    check("D10 material needs inspection + raw bytes",
          lp_upload_is_ready(LP_UPLOAD_KIND_MATERIAL,
                             LP_MESH_STAGE_NO_FILE, 1, 0, 1, 0) == 1 &&
              lp_upload_is_ready(LP_UPLOAD_KIND_MATERIAL,
                                 LP_MESH_STAGE_NO_FILE, 0, 0, 1, 0) == 0 &&
              lp_upload_is_ready(LP_UPLOAD_KIND_MATERIAL,
                                 LP_MESH_STAGE_NO_FILE, 1, 0, 0, 0) == 0);
    check("D11 image/animation/sound/text need raw bytes only",
          lp_upload_is_ready(LP_UPLOAD_KIND_IMAGE, LP_MESH_STAGE_NO_FILE, 0,
                             0, 1, 0) == 1 &&
              lp_upload_is_ready(LP_UPLOAD_KIND_SOUND, LP_MESH_STAGE_NO_FILE,
                                 0, 0, 1, 0) == 1 &&
              lp_upload_is_ready(LP_UPLOAD_KIND_TEXT, LP_MESH_STAGE_NO_FILE,
                                 0, 0, 1, 0) == 1);
    check("D12 image without raw bytes -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_IMAGE, LP_MESH_STAGE_NO_FILE, 0,
                             0, 0, 0) == 0);
    check("D13 NO_FILE stage -> not ready",
          lp_upload_is_ready(LP_UPLOAD_KIND_MESH, LP_MESH_STAGE_NO_FILE, 1,
                             1, 0, 0) == 0);

    /* E. Byte-size formatter. */
    {
        char buf[32];
        check("E1 512 -> \"512 B\"",
              lp_upload_format_byte_size(512, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "512 B"));
        check("E2 0 -> \"0 B\"",
              lp_upload_format_byte_size(0, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "0 B"));
        check("E3 1024 -> \"1.0 KB\"",
              lp_upload_format_byte_size(1024, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "1.0 KB"));
        check("E4 1536 -> \"1.5 KB\"",
              lp_upload_format_byte_size(1536, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "1.5 KB"));
        check("E5 1048576 -> \"1.00 MB\"",
              lp_upload_format_byte_size(1048576, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "1.00 MB"));
        check("E6 2621440 -> \"2.50 MB\"",
              lp_upload_format_byte_size(2621440, buf, sizeof(buf)) == LP_OK &&
                  streq(buf, "2.50 MB"));
        check("E7 NULL out -> LP_INVALID_ARGUMENT",
              lp_upload_format_byte_size(512, nullptr, 32) ==
                  LP_INVALID_ARGUMENT);
    }

    /* F. Image inspector. */
    {
        LpUploadImageInfo info;
        static const unsigned char png[] = {0x89, 0x50, 0x4E, 0x47,
                                            0x0D, 0x0A, 0x1A, 0x0A};
        static const unsigned char jpg[] = {0xFF, 0xD8, 0xFF, 0xE0};
        static const unsigned char webp[] = {'R', 'I', 'F', 'F', 0, 0,
                                             0,   0,   'W', 'E', 'B', 'P'};
        static const unsigned char j2k[] = {0xFF, 0x4F, 0xFF, 0x51};
        check("F1 PNG magic -> PNG, 128x128 is power-of-two",
              lp_upload_image_inspect(png, sizeof(png), "a.png", 128, 128,
                                      &info) == LP_OK &&
                  streq(info.format, "PNG") && info.is_power_of_two == 1 &&
                  info.byte_size == 8);
        check("F2 100x128 is NOT power-of-two",
              lp_upload_image_inspect(png, sizeof(png), "a.png", 100, 128,
                                      &info) == LP_OK &&
                  info.is_power_of_two == 0);
        check("F3 0-dimension is NOT power-of-two",
              lp_upload_image_inspect(png, sizeof(png), "a.png", 0, 128,
                                      &info) == LP_OK &&
                  info.is_power_of_two == 0);
        check("F4 JPEG magic -> JPEG",
              lp_upload_image_inspect(jpg, sizeof(jpg), "a.jpg", 64, 64,
                                      &info) == LP_OK &&
                  streq(info.format, "JPEG"));
        check("F5 RIFF....WEBP -> WebP",
              lp_upload_image_inspect(webp, sizeof(webp), "a.webp", 64, 64,
                                      &info) == LP_OK &&
                  streq(info.format, "WebP"));
        check("F6 FF 4F magic -> JPEG 2000",
              lp_upload_image_inspect(j2k, sizeof(j2k), "a.jp2", 64, 64,
                                      &info) == LP_OK &&
                  streq(info.format, "JPEG 2000"));
        /* No magic bytes, so the extension decides. */
        static const unsigned char no_magic[] = {0, 0, 0, 0, 0, 0, 0, 0};
        check("F7 .tga / .j2k by extension",
              lp_upload_image_inspect(no_magic, sizeof(no_magic), "a.tga",
                                      64, 64, &info) == LP_OK &&
                  streq(info.format, "TGA") &&
                  lp_upload_image_inspect(no_magic, sizeof(no_magic),
                                          "a.j2k", 64, 64, &info) == LP_OK &&
                  streq(info.format, "JPEG 2000"));
        check("F8 dot-less name formats as IMAGE (no magic bytes)",
              lp_upload_image_inspect(no_magic, sizeof(no_magic), "texture",
                                      64, 64, &info) == LP_OK &&
                  streq(info.format, "IMAGE"));
        check("F9 NULL bytes/out -> LP_INVALID_ARGUMENT",
              lp_upload_image_inspect(nullptr, 0, "a.png", 64, 64, &info) ==
                      LP_INVALID_ARGUMENT &&
                  lp_upload_image_inspect(png, sizeof(png), "a.png", 64, 64,
                                          nullptr) == LP_INVALID_ARGUMENT);
    }

    /* G. Sound inspector. */
    {
        LpUploadSoundInfo info;
        static unsigned char wav[3000000]; /* 31 s WAV needs 2.8 MB */
        size_t wav_len = build_wav(wav, sizeof(wav), 1, 1, 44100, 16, 1.0f,
                                   0);
        check("G1 trunk vector: 1s mono 44100Hz 16-bit PCM",
              wav_len > 44 &&
                  lp_upload_sound_inspect(wav, wav_len, "a.wav", &info) ==
                      LP_OK &&
                  streq(info.format, "RIFF WAVE (.wav)") &&
                  info.channels == 1 && info.sample_rate_hz == 44100 &&
                  info.bits_per_sample == 16 &&
                  nearf(info.duration_sec, 1.0f, 0.001f) &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_NONE);
        static const unsigned char oggs[] = {'O', 'g', 'g', 'S', 0, 0,
                                             0,   0,   0,   0,   0, 0};
        check("G2 OggS magic -> Ogg Vorbis, nulls, no warning",
              lp_upload_sound_inspect(oggs, sizeof(oggs), "a.ogg", &info) ==
                      LP_OK &&
                  streq(info.format, "Ogg Vorbis (.ogg)") &&
                  info.channels == -1 && info.sample_rate_hz == -1 &&
                  info.bits_per_sample == -1 && info.duration_sec < 0.0f &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_NONE);
        check("G3 .ogg ext with non-OggS bytes is NOT Ogg",
              lp_upload_sound_inspect(wav, wav_len, "a.ogg", &info) == LP_OK &&
                  streq(info.format, "RIFF WAVE (.wav)"));
        size_t wav22050_len =
            build_wav(wav, sizeof(wav), 1, 1, 22050, 16, 1.0f, 0);
        check("G4 22050 Hz PCM -> WRONG_RATE warning",
              lp_upload_sound_inspect(wav, wav22050_len, "a.wav", &info) ==
                      LP_OK &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_WRONG_RATE &&
                  info.sample_rate_hz == 22050);
        size_t wav_long_len =
            build_wav(wav, sizeof(wav), 1, 1, 44100, 16, 31.0f, 0);
        check("G5 31 s clip -> TOO_LONG warning",
              lp_upload_sound_inspect(wav, wav_long_len, "a.wav", &info) ==
                      LP_OK &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_TOO_LONG &&
                  nearf(info.duration_sec, 31.0f, 0.01f));
        size_t wav_float_len =
            build_wav(wav, sizeof(wav), 3, 1, 44100, 32, 1.0f, 0);
        check("G6 format 3 (float) -> NOT_PCM warning",
              lp_upload_sound_inspect(wav, wav_float_len, "a.wav", &info) ==
                      LP_OK &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_NOT_PCM);
        size_t wav_junk_len =
            build_wav(wav, sizeof(wav), 1, 1, 44100, 16, 1.0f, 1);
        check("G7 odd JUNK chunk before fmt still parses (word align)",
              lp_upload_sound_inspect(wav, wav_junk_len, "a.wav", &info) ==
                      LP_OK &&
                  info.channels == 1 && info.sample_rate_hz == 44100 &&
                  nearf(info.duration_sec, 1.0f, 0.001f) &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_NONE);
        /* A RIFF/WAVE with no fmt chunk: the trunk warns
         * NOTHING (audioFormat stays -1). Padded with a JUNK
         * chunk so the payload reaches the >= 44-byte WAV
         * floor: RIFF(12) + JUNK(8+16) + data(8+4) = 48. */
        unsigned char wav_nofmt[48];
        std::memcpy(wav_nofmt, "RIFF", 4);
        wav_nofmt[4] = 40; wav_nofmt[5] = 0; wav_nofmt[6] = 0;
        wav_nofmt[7] = 0;
        std::memcpy(wav_nofmt + 8, "WAVE", 4);
        std::memcpy(wav_nofmt + 12, "JUNK", 4);
        wav_nofmt[16] = 16; wav_nofmt[17] = 0; wav_nofmt[18] = 0;
        wav_nofmt[19] = 0;
        std::memset(wav_nofmt + 20, 0, 16);
        std::memcpy(wav_nofmt + 36, "data", 4);
        wav_nofmt[40] = 4; wav_nofmt[41] = 0; wav_nofmt[42] = 0;
        wav_nofmt[43] = 0;
        std::memset(wav_nofmt + 44, 0, 4);
        check("G8 WAV without a fmt chunk warns NOTHING (not NOT_PCM)",
              lp_upload_sound_inspect(wav_nofmt, sizeof(wav_nofmt), "a.wav",
                                      &info) == LP_OK &&
                  streq(info.format, "RIFF WAVE (.wav)") &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_NONE &&
                  info.channels == -1);
        check("G9 no byteRate -> duration stays null (-1)",
              lp_upload_sound_inspect(wav_nofmt, sizeof(wav_nofmt), "a.wav",
                                      &info) == LP_OK &&
                  info.duration_sec == -1.0f);
        static const unsigned char garbage[] = {0x01, 0x02, 0x03, 0x04,
                                                0x05, 0x06, 0x07, 0x08};
        check("G10 unrecognized bytes -> ext + UNRECOGNIZED",
              lp_upload_sound_inspect(garbage, sizeof(garbage), "a.mp3",
                                      &info) == LP_OK &&
                  streq(info.format, "MP3") &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_UNRECOGNIZED);
        check("G11 dot-less name -> AUDIO + UNRECOGNIZED",
              lp_upload_sound_inspect(garbage, sizeof(garbage), "sound",
                                      &info) == LP_OK &&
                  streq(info.format, "AUDIO"));
        check("G12 short RIFF (< 44 bytes) is not a WAV",
              lp_upload_sound_inspect(
                  reinterpret_cast<const unsigned char*>("RIFFxxxxWAVE"),
                  12, "a.wav", &info) == LP_OK &&
                  info.warning == LP_UPLOAD_SOUND_WARNING_UNRECOGNIZED);
        size_t wav_stereo_len =
            build_wav(wav, sizeof(wav), 1, 2, 44100, 16, 0.5f, 0);
        check("G13 stereo 2-channel WAV parses channels",
              wav_stereo_len > 44 &&
                  lp_upload_sound_inspect(wav, wav_stereo_len, "a.wav",
                                          &info) == LP_OK &&
                  info.channels == 2 &&
                  nearf(info.duration_sec, 0.5f, 0.001f));
        check("G14 NULL bytes/out -> LP_INVALID_ARGUMENT",
              lp_upload_sound_inspect(nullptr, 0, "a.wav", &info) ==
                      LP_INVALID_ARGUMENT &&
                  lp_upload_sound_inspect(wav, wav_len, "a.wav", nullptr) ==
                      LP_INVALID_ARGUMENT);
    }

    /* H. Animation inspector. */
    {
        LpUploadAnimationInfo info;
        check("H1 trunk vector: BVH 2 joints, 60 frames, ~2.0 s",
              lp_upload_animation_inspect(
                  reinterpret_cast<const unsigned char*>(kBvh),
                  sizeof(kBvh) - 1, "walk.bvh", &info) == LP_OK &&
                  streq(info.format, "Biovision Hierarchy (.bvh)") &&
                  info.joint_count == 2 && info.frame_count == 60 &&
                  nearf(info.duration_sec, 2.0f, 0.001f) &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_NONE);
        check("H2 BVH detected by HIERARCHY text without .bvh ext",
              lp_upload_animation_inspect(
                  reinterpret_cast<const unsigned char*>(kBvh),
                  sizeof(kBvh) - 1, "walk", &info) == LP_OK &&
                  info.joint_count == 2);
        static const char bvh_no_joints[] =
            "HIERARCHY\nMOTION\nFrames: 10\nFrame Time: 0.0333333\n";
        check("H3 BVH with no joints -> NO_HIERARCHY, jointCount -1",
              lp_upload_animation_inspect(
                  reinterpret_cast<const unsigned char*>(bvh_no_joints),
                  sizeof(bvh_no_joints) - 1, "x.bvh", &info) == LP_OK &&
                  info.joint_count == -1 &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_NO_HIERARCHY);
        static const char bvh_long[] =
            "HIERARCHY\nROOT Hips\n{\n}\nMOTION\nframes: 2000\n"
            "frame time: 0.0333333\n";
        check("H4 lowercase frames:/frame time: still parse, > 60.5 s "
              "-> TOO_LONG",
              lp_upload_animation_inspect(
                  reinterpret_cast<const unsigned char*>(bvh_long),
                  sizeof(bvh_long) - 1, "x.bvh", &info) == LP_OK &&
                  info.frame_count == 2000 &&
                  nearf(info.duration_sec, 66.666f, 0.01f) &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_TOO_LONG);
        unsigned char anim[12];
        build_anim(anim, 1, 0, 2, 3.5f);
        check("H5 plausible .anim v1.0, priority 2, 3.5 s",
              lp_upload_animation_inspect(anim, 12, "idle.anim", &info) ==
                      LP_OK &&
                  streq(info.format, "Second Life Binary (.anim v1.0)") &&
                  info.priority == 2 &&
                  nearf(info.duration_sec, 3.5f, 0.001f) &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_NONE);
        build_anim(anim, 1, 0, 7, 3.5f);
        check("H6 priority 7 is NOT plausible -> BAD_HEADER, "
              "duration/priority null",
              lp_upload_animation_inspect(anim, 12, "idle.anim", &info) ==
                      LP_OK &&
                  streq(info.format, "Animation Binary") &&
                  info.priority == -1 && info.duration_sec < 0.0f &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_BAD_HEADER);
        build_anim(anim, 2, 0, 2, 3.5f);
        check("H7 version 2 is NOT plausible -> BAD_HEADER",
              lp_upload_animation_inspect(anim, 12, "idle.anim", &info) ==
                      LP_OK &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_BAD_HEADER);
        build_anim(anim, 1, 0, -1, 0.0f);
        check("H8 priority -1, duration 0 is plausible (edge)",
              lp_upload_animation_inspect(anim, 12, "idle.anim", &info) ==
                      LP_OK &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_NONE &&
                  info.priority == -1);
        static const unsigned char tiny[] = {0x01, 0x02, 0x03};
        check("H9 tiny payload, not BVH -> Animation + TOO_SMALL",
              lp_upload_animation_inspect(tiny, sizeof(tiny), "x.anim",
                                          &info) == LP_OK &&
                  streq(info.format, "Animation") &&
                  info.warning == LP_UPLOAD_ANIMATION_WARNING_TOO_SMALL);
        check("H10 .anim header parses without the .anim extension",
              [&] {
                  build_anim(anim, 1, 0, 4, 1.25f);
                  return lp_upload_animation_inspect(anim, 12, "x", &info) ==
                             LP_OK &&
                         info.priority == 4 &&
                         nearf(info.duration_sec, 1.25f, 0.001f);
              }());
        check("H11 NULL bytes/out -> LP_INVALID_ARGUMENT",
              lp_upload_animation_inspect(nullptr, 0, "x.anim", &info) ==
                      LP_INVALID_ARGUMENT &&
                  lp_upload_animation_inspect(anim, 12, "x.anim", nullptr) ==
                      LP_INVALID_ARGUMENT);
        check("H12 BVH HIERARCHY window is 4096 bytes, not 64",
              [&] {
                  /* 100 spaces then HIERARCHY: detectKind's
                   * 64-byte window would miss it, the
                   * inspector's 4096-byte window finds it. */
                  static unsigned char buf[512];
                  std::memset(buf, ' ', 100);
                  std::memcpy(buf + 100, kBvh, sizeof(kBvh) - 1);
                  return lp_upload_animation_inspect(
                             buf, 100 + sizeof(kBvh) - 1, "x", &info) ==
                             LP_OK &&
                         info.joint_count == 2;
              }());
    }

    /* I. Text inspector. */
    {
        LpUploadTextInfo info;
        static const unsigned char lsl[] =
            "default\n{\n  state_entry()\n  {\n  }\n}\n";
        check("I1 .lsl ext is an LSL script (6 newlines -> 7 lines)",
              lp_upload_text_inspect(lsl, sizeof(lsl) - 1, "a.lsl", &info) ==
                      LP_OK &&
                  info.is_lsl_script == 1 && info.line_count == 7);
        check("I2 default + state_entry in a .txt is LSL",
              lp_upload_text_inspect(lsl, sizeof(lsl) - 1, "a.txt", &info) ==
                      LP_OK &&
                  info.is_lsl_script == 1);
        static const unsigned char plain[] = "hello\nworld";
        check("I3 plain text is not LSL, 2 lines, 11 chars",
              lp_upload_text_inspect(plain, sizeof(plain) - 1, "a.txt",
                                     &info) == LP_OK &&
                  info.is_lsl_script == 0 && info.line_count == 2 &&
                  info.char_count == 11);
        check("I4 empty text is 1 line, 0 chars",
              lp_upload_text_inspect(plain, 0, "a.txt", &info) == LP_OK &&
                  info.line_count == 1 && info.char_count == 0);
        static const unsigned char trailing[] = "a\n";
        check("I5 trailing newline counts the empty last line",
              lp_upload_text_inspect(trailing, sizeof(trailing) - 1, "a.txt",
                                     &info) == LP_OK &&
                  info.line_count == 2);
        check("I6 NULL bytes/out -> LP_INVALID_ARGUMENT",
              lp_upload_text_inspect(nullptr, 0, "a.txt", &info) ==
                      LP_INVALID_ARGUMENT &&
                  lp_upload_text_inspect(plain, sizeof(plain) - 1, "a.txt",
                                         nullptr) == LP_INVALID_ARGUMENT);
    }

    /* J. Material gate. */
    check("J1 JSON object is a material candidate",
          lp_upload_material_looks_valid(
              reinterpret_cast<const unsigned char*>("{\"materials\":[]}"),
              15) == 1);
    check("J2 leading whitespace before { is fine",
          lp_upload_material_looks_valid(
              reinterpret_cast<const unsigned char*>("  \n {\"a\":1}"),
              10) == 1);
    check("J3 array is not a material",
          lp_upload_material_looks_valid(
              reinterpret_cast<const unsigned char*>("[1,2,3]"), 7) == 0);
    check("J4 empty payload is not a material",
          lp_upload_material_looks_valid(nullptr, 0) == 0);
    check("J5 plain text is not a material",
          lp_upload_material_looks_valid(
              reinterpret_cast<const unsigned char*>("hello"), 5) == 0);

    /* K. Collada axis transform. */
    {
        float x = -1.0f, y = -1.0f, z = -1.0f;
        check("K1 Z_UP: (1,2,3) -> (1,3,-2)",
              lp_collada_axis_transform(1.0f, 2.0f, 3.0f,
                                        LP_COLLADA_UP_Z_UP, &x, &y,
                                        &z) == LP_OK &&
                  nearf(x, 1.0f, 0.001f) && nearf(y, 3.0f, 0.001f) &&
                  nearf(z, -2.0f, 0.001f));
        check("K2 X_UP: (1,2,3) -> (-2,1,3)",
              lp_collada_axis_transform(1.0f, 2.0f, 3.0f,
                                        LP_COLLADA_UP_X_UP, &x, &y,
                                        &z) == LP_OK &&
                  nearf(x, -2.0f, 0.001f) && nearf(y, 1.0f, 0.001f) &&
                  nearf(z, 3.0f, 0.001f));
        check("K3 Y_UP is unchanged",
              lp_collada_axis_transform(1.0f, 2.0f, 3.0f,
                                        LP_COLLADA_UP_Y_UP, &x, &y,
                                        &z) == LP_OK &&
                  nearf(x, 1.0f, 0.001f) && nearf(y, 2.0f, 0.001f) &&
                  nearf(z, 3.0f, 0.001f));
        check("K4 UNKNOWN up-axis rotates nothing",
              lp_collada_axis_transform(1.0f, 2.0f, 3.0f,
                                        LP_COLLADA_UP_UNKNOWN, &x, &y,
                                        &z) == LP_OK &&
                  nearf(x, 1.0f, 0.001f) && nearf(y, 2.0f, 0.001f) &&
                  nearf(z, 3.0f, 0.001f));
        check("K5 trunk golden vector: (0,200,100) cm Z_UP -> (0,1,-2) m",
              [&] {
                  /* Unit 0.01 applied first, then the Z_UP
                   * rotation: (0, 200*0.01, 100*0.01) =
                   * (0,2,1) -> (0,1,-2). */
                  float ox = 0.0f, oy = 0.0f, oz = 0.0f;
                  return lp_collada_axis_transform(
                             0.0f, 2.0f, 1.0f, LP_COLLADA_UP_Z_UP, &ox, &oy,
                             &oz) == LP_OK &&
                         nearf(ox, 0.0f, 0.001f) &&
                         nearf(oy, 1.0f, 0.001f) &&
                         nearf(oz, -2.0f, 0.001f);
              }());
        check("K6 NULL out -> LP_INVALID_ARGUMENT",
              lp_collada_axis_transform(1.0f, 2.0f, 3.0f,
                                        LP_COLLADA_UP_Z_UP, nullptr, &y,
                                        &z) == LP_INVALID_ARGUMENT);
    }

    /* L. Shininess -> roughness. */
    check("L1 no shininess -> default 0.85",
          nearf(lp_collada_shininess_to_roughness(0.0f, 0), 0.85f, 0.001f));
    check("L2 trunk golden vector: shininess 64 -> 0.575",
          nearf(lp_collada_shininess_to_roughness(64.0f, 1), 0.575f,
                0.001f));
    check("L3 shininess 0 -> roughness 1.0",
          nearf(lp_collada_shininess_to_roughness(0.0f, 1), 1.0f, 0.001f));
    check("L4 shininess 128 -> roughness 0.15 (clamped floor)",
          nearf(lp_collada_shininess_to_roughness(128.0f, 1), 0.15f,
                0.001f));
    check("L5 shininess 200 clamps to the 0.15 floor",
          nearf(lp_collada_shininess_to_roughness(200.0f, 1), 0.15f,
                0.001f));

    /* M. GLB header. */
    {
        unsigned char glb[256];
        size_t glb_len = build_glb(glb, sizeof(glb));
        check("M1 well-formed GLB header validates",
              glb_len > 0 && glb_len % 4 == 0 &&
                  lp_collada_glb_header_valid(glb, glb_len) == 1);
        check("M2 bad magic does not validate",
              [&] {
                  unsigned char bad[256];
                  std::memcpy(bad, glb, glb_len);
                  bad[0] = 0x00;
                  return lp_collada_glb_header_valid(bad, glb_len) == 0;
              }());
        check("M3 version 1 does not validate",
              [&] {
                  unsigned char bad[256];
                  std::memcpy(bad, glb, glb_len);
                  bad[4] = 1;
                  bad[5] = 0;
                  bad[6] = 0;
                  bad[7] = 0;
                  return lp_collada_glb_header_valid(bad, glb_len) == 0;
              }());
        check("M4 declared length != actual length does not validate",
              [&] {
                  unsigned char bad[256];
                  std::memcpy(bad, glb, glb_len);
                  bad[8] ^= 0x01;
                  return lp_collada_glb_header_valid(bad, glb_len) == 0;
              }());
        check("M5 length not a multiple of 4 does not validate",
              lp_collada_glb_header_valid(glb, glb_len - 1) == 0);
        check("M6 NULL / tiny payload does not validate",
              lp_collada_glb_header_valid(nullptr, 0) == 0 &&
                  lp_collada_glb_header_valid(glb, 10) == 0);
    }

    /* N. Fan triangulation. */
    {
        int tris[32];
        int count = -1;
        const int quad[] = {4};
        check("N1 quad fan -> (0,1,2) (0,2,3)",
              lp_collada_fan_triangulate(quad, 1, 4, tris, 32, &count) ==
                      LP_OK &&
                  count == 6 && tris[0] == 0 && tris[1] == 1 &&
                  tris[2] == 2 && tris[3] == 0 && tris[4] == 2 &&
                  tris[5] == 3);
        const int two_tris[] = {3, 3};
        check("N2 two triangles pass through",
              lp_collada_fan_triangulate(two_tris, 2, 6, tris, 32,
                                         &count) == LP_OK &&
                  count == 6 && tris[3] == 3 && tris[4] == 4 &&
                  tris[5] == 5);
        const int tri_quad[] = {3, 4};
        check("N3 triangle + quad -> 9 corner indices",
              lp_collada_fan_triangulate(tri_quad, 2, 7, tris, 32,
                                         &count) == LP_OK &&
                  count == 9 && tris[6] == 3 && tris[7] == 5 &&
                  tris[8] == 6);
        check("N4 polygon past the corner count stops the fan",
              lp_collada_fan_triangulate(tri_quad, 2, 5, tris, 32,
                                         &count) == LP_OK &&
                  count == 3);
        check("N5 empty vcount list -> 0 triangles",
              lp_collada_fan_triangulate(quad, 0, 0, tris, 32, &count) ==
                      LP_OK &&
                  count == 0);
        check("N6 NULL args -> LP_INVALID_ARGUMENT",
              lp_collada_fan_triangulate(nullptr, 1, 4, tris, 32, &count) ==
                      LP_INVALID_ARGUMENT &&
                  lp_collada_fan_triangulate(quad, 1, 4, nullptr, 32,
                                             &count) ==
                      LP_INVALID_ARGUMENT);
        check("N7 out_cap too small -> LP_INVALID_ARGUMENT",
              lp_collada_fan_triangulate(quad, 1, 4, tris, 3, &count) ==
                  LP_INVALID_ARGUMENT);
    }

    /* O. Up-axis parse. */
    check("O1 Z_UP parses",
          lp_collada_up_axis_from_string("Z_UP") == LP_COLLADA_UP_Z_UP);
    check("O2 X_UP parses",
          lp_collada_up_axis_from_string("X_UP") == LP_COLLADA_UP_X_UP);
    check("O3 Y_UP parses",
          lp_collada_up_axis_from_string("Y_UP") == LP_COLLADA_UP_Y_UP);
    check("O4 blank / NULL -> Y_UP",
          lp_collada_up_axis_from_string("") == LP_COLLADA_UP_Y_UP &&
              lp_collada_up_axis_from_string("   ") == LP_COLLADA_UP_Y_UP &&
              lp_collada_up_axis_from_string(nullptr) == LP_COLLADA_UP_Y_UP);
    check("O5 lowercase z_up parses (trunk uppercases first)",
          lp_collada_up_axis_from_string("z_up") == LP_COLLADA_UP_Z_UP);
    check("O6 surrounding whitespace is trimmed",
          lp_collada_up_axis_from_string("  Z_UP  ") == LP_COLLADA_UP_Z_UP);
    check("O7 anything else -> UNKNOWN",
          lp_collada_up_axis_from_string("W_UP") == LP_COLLADA_UP_UNKNOWN);

    /* P. Mesh encoder routing. */
    check("P1 glTF magic -> GLB parser",
          lp_mesh_parse_model_route(
              reinterpret_cast<const unsigned char*>("glTFxxxx"), 8,
              "x") == LP_MESH_PARSER_GLB);
    check("P2 .glb ext -> GLB parser",
          lp_mesh_parse_model_route(nullptr, 0, "crate.glb") ==
              LP_MESH_PARSER_GLB);
    check("P3 .gltf ext -> glTF JSON parser",
          lp_mesh_parse_model_route(nullptr, 0, "crate.gltf") ==
              LP_MESH_PARSER_GLTF_JSON);
    check("P4 leading { -> glTF JSON parser",
          lp_mesh_parse_model_route(
              reinterpret_cast<const unsigned char*>("{\"asset\":{}}"), 12,
              "x") == LP_MESH_PARSER_GLTF_JSON);
    check("P5 leading whitespace before { -> glTF JSON parser",
          lp_mesh_parse_model_route(
              reinterpret_cast<const unsigned char*>("  \n {\"a\":1}"), 10,
              "x") == LP_MESH_PARSER_GLTF_JSON);
    check("P6 Collada text -> Collada parser",
          lp_mesh_parse_model_route(
              reinterpret_cast<const unsigned char*>("<COLLADA>"), 9,
              "x") == LP_MESH_PARSER_COLLADA);
    check("P7 empty payload -> Collada parser (default)",
          lp_mesh_parse_model_route(nullptr, 0, "x") ==
              LP_MESH_PARSER_COLLADA);
    check("P8 embedded base64 data: URI is embedded",
          lp_mesh_gltf_json_is_embedded(
              "data:model/gltf-binary;base64,AAAA") == 1);
    check("P9 external .bin URI is NOT embedded",
          lp_mesh_gltf_json_is_embedded("model.bin") == 0);
    check("P10 data: URI without ;base64, is NOT embedded",
          lp_mesh_gltf_json_is_embedded("data:text/plain,AAAA") == 0);
    check("P11 NULL URI is NOT embedded",
          lp_mesh_gltf_json_is_embedded(nullptr) == 0);
    check("P12 vertex count bound 1..65535",
          lp_mesh_submesh_vertex_count_ok(0) == 0 &&
              lp_mesh_submesh_vertex_count_ok(1) == 1 &&
              lp_mesh_submesh_vertex_count_ok(65535) == 1 &&
              lp_mesh_submesh_vertex_count_ok(65536) == 0 &&
              lp_mesh_submesh_vertex_count_ok(-1) == 0);
    check("P13 quantize: min -> 0, max -> 65535, mid -> 32768",
          lp_mesh_quantize(0.0f, 0.0f, 2.0f) == 0 &&
              lp_mesh_quantize(2.0f, 0.0f, 2.0f) == 65535 &&
              lp_mesh_quantize(1.0f, 0.0f, 2.0f) == 32768);
    check("P14 quantize clamps out-of-domain values",
          lp_mesh_quantize(-5.0f, 0.0f, 2.0f) == 0 &&
              lp_mesh_quantize(9.0f, 0.0f, 2.0f) == 65535);
    check("P15 quantize degenerate domain -> 0",
          lp_mesh_quantize(1.0f, 1.0f, 1.0f) == 0);
    check("P16 LLMesh header constants",
          LP_MESH_LLMESH_VERSION == 1 &&
              streq(LP_MESH_LLMESH_CREATOR, "Linkpoint Mesh Uploader") &&
              LP_MESH_LLMESH_MAX_VERTICES == 65535);

    /* Q. Cache buckets, disk policy, purge. */
    {
        char dir[32];
        float w = -1.0f;
        check("Q1 bucket directory names",
              lp_asset_cache_bucket_dir_name(
                  LP_ASSET_CACHE_BUCKET_DOWNLOADS, dir, sizeof(dir)) ==
                      LP_OK &&
                  streq(dir, "downloads") &&
                  lp_asset_cache_bucket_dir_name(
                      LP_ASSET_CACHE_BUCKET_SOUNDS, dir, sizeof(dir)) ==
                      LP_OK &&
                  streq(dir, "sounds") &&
                  lp_asset_cache_bucket_dir_name(
                      LP_ASSET_CACHE_BUCKET_STREAMING, dir, sizeof(dir)) ==
                      LP_OK &&
                  streq(dir, "streaming") &&
                  lp_asset_cache_bucket_dir_name(
                      LP_ASSET_CACHE_BUCKET_MESHES_ASSETS, dir,
                      sizeof(dir)) == LP_OK &&
                  streq(dir, "meshes_assets") &&
                  lp_asset_cache_bucket_dir_name(
                      LP_ASSET_CACHE_BUCKET_TEXTURES, dir, sizeof(dir)) ==
                      LP_OK &&
                  streq(dir, "textures") &&
                  lp_asset_cache_bucket_dir_name(
                      LP_ASSET_CACHE_BUCKET_GLTF_ASSETS, dir, sizeof(dir)) ==
                      LP_OK &&
                  streq(dir, "gltf_assets"));
        check("Q2 bucket weights sum to 1.00",
              lp_asset_cache_bucket_weight(LP_ASSET_CACHE_BUCKET_DOWNLOADS,
                                           &w) == LP_OK &&
                  nearf(w, 0.07f, 0.001f) &&
                  lp_asset_cache_bucket_weight(
                      LP_ASSET_CACHE_BUCKET_SOUNDS, &w) == LP_OK &&
                  nearf(w, 0.08f, 0.001f) &&
                  lp_asset_cache_bucket_weight(
                      LP_ASSET_CACHE_BUCKET_STREAMING, &w) == LP_OK &&
                  nearf(w, 0.20f, 0.001f) &&
                  lp_asset_cache_bucket_weight(
                      LP_ASSET_CACHE_BUCKET_MESHES_ASSETS, &w) == LP_OK &&
                  nearf(w, 0.20f, 0.001f) &&
                  lp_asset_cache_bucket_weight(
                      LP_ASSET_CACHE_BUCKET_TEXTURES, &w) == LP_OK &&
                  nearf(w, 0.30f, 0.001f) &&
                  lp_asset_cache_bucket_weight(
                      LP_ASSET_CACHE_BUCKET_GLTF_ASSETS, &w) == LP_OK &&
                  nearf(w, 0.15f, 0.001f));
        check("Q3 purge priorities: downloads first, glTF last",
              lp_asset_cache_bucket_purge_priority(
                  LP_ASSET_CACHE_BUCKET_DOWNLOADS) == 0 &&
                  lp_asset_cache_bucket_purge_priority(
                      LP_ASSET_CACHE_BUCKET_SOUNDS) == 1 &&
                  lp_asset_cache_bucket_purge_priority(
                      LP_ASSET_CACHE_BUCKET_STREAMING) == 2 &&
                  lp_asset_cache_bucket_purge_priority(
                      LP_ASSET_CACHE_BUCKET_MESHES_ASSETS) == 3 &&
                  lp_asset_cache_bucket_purge_priority(
                      LP_ASSET_CACHE_BUCKET_TEXTURES) == 4 &&
                  lp_asset_cache_bucket_purge_priority(
                      LP_ASSET_CACHE_BUCKET_GLTF_ASSETS) == 5);
        check("Q4 purges_before follows the priority order",
              lp_asset_cache_bucket_purges_before(
                  LP_ASSET_CACHE_BUCKET_DOWNLOADS,
                  LP_ASSET_CACHE_BUCKET_GLTF_ASSETS) == 1 &&
                  lp_asset_cache_bucket_purges_before(
                      LP_ASSET_CACHE_BUCKET_GLTF_ASSETS,
                      LP_ASSET_CACHE_BUCKET_DOWNLOADS) == 0 &&
                  lp_asset_cache_bucket_purges_before(
                      LP_ASSET_CACHE_BUCKET_TEXTURES,
                      LP_ASSET_CACHE_BUCKET_TEXTURES) == 0);
        check("Q5 unknown bucket -> LP_INVALID_ARGUMENT / -1",
              lp_asset_cache_bucket_dir_name(
                  static_cast<LpAssetCacheBucket>(99), dir, sizeof(dir)) ==
                      LP_INVALID_ARGUMENT &&
                  lp_asset_cache_bucket_weight(
                      static_cast<LpAssetCacheBucket>(99), &w) ==
                      LP_INVALID_ARGUMENT &&
                  lp_asset_cache_bucket_purge_priority(
                      static_cast<LpAssetCacheBucket>(99)) == -1);
        check("Q6 NULL out -> LP_INVALID_ARGUMENT",
              lp_asset_cache_bucket_dir_name(
                  LP_ASSET_CACHE_BUCKET_SOUNDS, nullptr, 32) ==
                      LP_INVALID_ARGUMENT &&
                  lp_asset_cache_bucket_weight(LP_ASSET_CACHE_BUCKET_SOUNDS,
                                              nullptr) ==
                      LP_INVALID_ARGUMENT);
        check("Q7 glTF cache key: prefix + 64 lowercase hex",
              lp_asset_cache_key_is_wellformed(
                  "gltf_asset_"
                  "0123456789abcdef0123456789abcdef0123456789abcdef0123456789"
                  "abcdef",
                  "gltf_asset_") == 1 &&
                  lp_asset_cache_key_is_wellformed(
                      "gltf_conv_"
                      "0123456789abcdef0123456789abcdef0123456789abcdef012345"
                      "6789abcdef",
                      "gltf_conv_") == 1);
        check("Q8 malformed keys rejected",
              lp_asset_cache_key_is_wellformed(
                  "gltf_asset_0123", "gltf_asset_") == 0 &&
                  lp_asset_cache_key_is_wellformed(
                      "gltf_asset_"
                      "0123456789ABCDEF0123456789abcdef0123456789abcdef012345"
                      "6789abcdef",
                      "gltf_asset_") == 0 &&
                  lp_asset_cache_key_is_wellformed(
                      "other_"
                      "0123456789abcdef0123456789abcdef0123456789abcdef012345"
                      "6789abcdef",
                      "gltf_asset_") == 0 &&
                  lp_asset_cache_key_is_wellformed(nullptr, "gltf_asset_") ==
                      0);
        LpDiskSpacePolicy in;
        LpDiskSpacePolicy out;
        in.min_free_disk_bytes = 512L * 1024L * 1024L;
        in.high_water_ratio = 0.90f;
        in.low_water_ratio = 0.75f;
        in.max_asset_age_ms = LP_DISK_POLICY_DEFAULT_MAX_ASSET_AGE_MS;
        in.auto_purge_enabled = 1;
        check("Q9 default policy passes through the clamp",
              lp_disk_space_policy_clamp(&in, &out) == LP_OK &&
                  out.min_free_disk_bytes == 512L * 1024L * 1024L &&
                  nearf(out.high_water_ratio, 0.90f, 0.001f) &&
                  nearf(out.low_water_ratio, 0.75f, 0.001f) &&
                  out.max_asset_age_ms ==
                      LP_DISK_POLICY_DEFAULT_MAX_ASSET_AGE_MS &&
                  out.auto_purge_enabled == 1);
        in.high_water_ratio = 2.0f;
        in.low_water_ratio = 0.10f;
        in.min_free_disk_bytes = -5;
        in.max_asset_age_ms = -1;
        check("Q10 clamp: high 2.0 -> 0.99, low 0.10 -> 0.25, "
              "minFree -5 -> 0, age -1 -> 0",
              lp_disk_space_policy_clamp(&in, &out) == LP_OK &&
                  nearf(out.high_water_ratio, 0.99f, 0.001f) &&
                  nearf(out.low_water_ratio, 0.25f, 0.001f) &&
                  out.min_free_disk_bytes == 0 && out.max_asset_age_ms == 0);
        in.high_water_ratio = 0.60f;
        in.low_water_ratio = 0.80f;
        check("Q11 lowWater above highWater clamps down to highWater",
              lp_disk_space_policy_clamp(&in, &out) == LP_OK &&
                  nearf(out.low_water_ratio, 0.60f, 0.001f));
        check("Q12 policy clamp NULL -> LP_INVALID_ARGUMENT",
              lp_disk_space_policy_clamp(nullptr, &out) ==
                      LP_INVALID_ARGUMENT &&
                  lp_disk_space_policy_clamp(&in, nullptr) ==
                      LP_INVALID_ARGUMENT);
        check("Q13 purge reason: low-disk wins over high-water",
              lp_disk_purge_reason_select(2, 1, 1, 0, 1) ==
                  LP_PURGE_REASON_LOW_DISK_SPACE);
        check("Q14 purge reason: high-water when no low-disk",
              lp_disk_purge_reason_select(1, 0, 1, 0, 1) ==
                  LP_PURGE_REASON_CACHE_HIGH_WATER);
        check("Q15 purge reason: forced sweep under high-water "
              "-> MANUAL_MAINTENANCE",
              lp_disk_purge_reason_select(0, 0, 1, 1, 0) ==
                  LP_PURGE_REASON_MANUAL_MAINTENANCE);
        check("Q16 purge reason: stale only -> STALE_AGE; none -> NONE",
              lp_disk_purge_reason_select(3, 0, 0, 0, 0) ==
                      LP_PURGE_REASON_STALE_AGE &&
                  lp_disk_purge_reason_select(0, 0, 0, 0, 0) ==
                      LP_PURGE_REASON_NONE);
        check("Q17 safety headroom: minFree/6, capped at 128 MiB",
              lp_disk_safety_headroom(512L * 1024L * 1024L) ==
                      (512L * 1024L * 1024L) / 6 &&
                  lp_disk_safety_headroom(6L * 1024L * 1024L * 1024L) ==
                      128L * 1024L * 1024L &&
                  lp_disk_safety_headroom(0) == 0);
        check("Q18 policy constants: 14-day max age, 512 MiB default",
              LP_DISK_POLICY_DEFAULT_MAX_ASSET_AGE_MS ==
                      14L * 24L * 60L * 60L * 1000L &&
                  LP_DISK_POLICY_DEFAULT_MIN_FREE_DISK_MB == 512 &&
                  LP_DISK_POLICY_MIN_FREE_DISK_MB == 128 &&
                  LP_DISK_POLICY_MAX_FREE_DISK_MB == 4096);
        check("Q19 background cache constants",
              LP_BACKGROUND_CACHE_SWEEP_INTERVAL_MS == 45000L &&
                  LP_BACKGROUND_CACHE_PREFETCH_POLL_MS == 1500L &&
                  LP_BACKGROUND_CACHE_WRITE_PURGE_THRESHOLD_BYTES ==
                      8L * 1024L * 1024L &&
                  LP_BACKGROUND_CACHE_MAX_PENDING_WRITE_QUEUE == 128 &&
                  LP_BACKGROUND_CACHE_PREFETCH_MAX_AVATARS == 24 &&
                  streq(LP_BACKGROUND_CACHE_GLTF_KEY_PREFIX, "gltf_asset_") &&
                  streq(LP_BACKGROUND_CACHE_CONV_KEY_PREFIX, "gltf_conv_"));
    }

    /* R. Predictive preloader planner helpers. */
    check("R1 significant move: speed >= 1.5 m/s",
          lp_predictive_significant_move(2.0f, 1.0f) == 1 &&
              lp_predictive_significant_move(1.5f, 1.0f) == 1 &&
              lp_predictive_significant_move(1.4f, 1.0f) == 0);
    check("R2 significant move: turn dot < 0.992",
          lp_predictive_significant_move(0.0f, 0.99f) == 1 &&
              lp_predictive_significant_move(0.0f, 0.992f) == 0);
    check("R3 motion speed: 10 m in 1 s -> 10 m/s",
          nearf(lp_predictive_motion_speed(10.0f, 1.0f), 10.0f, 0.001f));
    check("R4 teleport jump > 30 m counts as speed 0",
          nearf(lp_predictive_motion_speed(40.0f, 1.0f), 0.0f, 0.001f));
    check("R5 dt clamps to [0.016, 2.0] s; speed caps at 24 m/s",
          nearf(lp_predictive_motion_speed(10.0f, 0.001f), 24.0f, 0.001f) &&
              nearf(lp_predictive_motion_speed(10.0f, 5.0f), 5.0f, 0.001f));
    check("R6 approach bonus: velocity aligned -> +18",
          nearf(lp_predictive_approach_bonus(1.0f, 0.0f, 0.0f, 0.1f, 1.0f,
                                             0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                             0.0f, 1.0f),
                18.0f, 0.001f));
    check("R7 approach bonus: velocity away -> 0",
          nearf(lp_predictive_approach_bonus(1.0f, 0.0f, 0.0f, 0.1f, -1.0f,
                                             0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                             0.0f, 1.0f),
                0.0f, 0.001f));
    check("R8 approach bonus: speed < 0.4 m/s -> no velocity part",
          nearf(lp_predictive_approach_bonus(1.0f, 0.0f, 0.0f, 0.1f, 1.0f,
                                             0.0f, 0.0f, 0.2f, 0.0f, 0.0f,
                                             0.0f, 1.0f),
                0.0f, 0.001f));
    check("R9 approach bonus: turn aligned (dot 0.99) -> +22",
          nearf(lp_predictive_approach_bonus(1.0f, 0.0f, 0.0f, 0.1f, 0.0f,
                                             0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                                             0.0f, 0.99f),
                22.0f, 0.001f));
    check("R10 avatar score: self is 0",
          nearf(lp_predictive_avatar_score(1, 0, 50.0f, 0.0f), 0.0f,
                0.001f));
    check("R11 avatar score: outer-only 10 + dist*0.6 - bonus",
          nearf(lp_predictive_avatar_score(0, 1, 10.0f, 4.0f), 12.0f,
                0.001f));
    check("R12 avatar score: in-viewport ignores the approach bonus",
          nearf(lp_predictive_avatar_score(0, 0, 10.0f, 99.0f), 48.0f,
                0.001f));
    check("R13 world score: 100 + dist - min(radius*2, 12) - bonus",
          nearf(lp_predictive_world_score(20.0f, 5.0f, 5.0f), 105.0f,
                0.001f) &&
              nearf(lp_predictive_world_score(20.0f, 10.0f, 0.0f), 108.0f,
                    0.001f));
    check("R14 preloader constants",
          LP_PREDICTIVE_MIN_INTERVAL_MS == 240L &&
              LP_PREDICTIVE_MAX_REQUESTS_PER_PASS == 12 &&
              LP_PREDICTIVE_BATTERY_MAX_REQUESTS == 5 &&
              nearf(LP_PREDICTIVE_OUTER_FOV_MARGIN_DEG, 32.0f, 0.001f) &&
              nearf(LP_PREDICTIVE_NEAR_HALO_RADIUS_M, 18.0f, 0.001f) &&
              nearf(LP_PREDICTIVE_BATTERY_HALO_RADIUS_M, 10.0f, 0.001f) &&
              nearf(LP_PREDICTIVE_PULLBACK_M, 2.5f, 0.001f) &&
              nearf(LP_PREDICTIVE_LOOKAHEAD_SECONDS, 0.65f, 0.001f) &&
              nearf(LP_PREDICTIVE_MAX_SPEED_MPS, 24.0f, 0.001f) &&
              nearf(LP_PREDICTIVE_AVATAR_BOUNDS_RADIUS_M, 2.2f, 0.001f) &&
              LP_PREDICTIVE_MIP_MIN_DIM == 32 &&
              LP_PREDICTIVE_MIP_DEFAULT_DIM == 64 &&
              LP_PREDICTIVE_MIP_AVATAR_DIM == 128);
    /* Cycle-116 tuning cross-checks (the outer-range
     * correction lives here too). */
    {
        float f = -1.0f;
        int n = -1;
        check("R15 CORRECTED outer range: 160 m -> 188.8 m (min, not sum)",
              lp_predictive_outer_range_meters(160.0f, &f) == 0 &&
                  nearf(f, 188.8f, 0.01f));
        check("R16 outer range clamps draw to >= 16 m: 10 m -> 18.88 m",
              lp_predictive_outer_range_meters(10.0f, &f) == 0 &&
                  nearf(f, 18.88f, 0.01f));
        check("R17 mip dim: far small non-avatar -> 32",
              lp_predictive_select_target_mip_dimension(100.0f, 1.0f, 0, 0,
                                                        &n) == 0 &&
                  n == 32);
    }

    /* S. Avatar-system support. */
    check("S1 NULL_ID is unset",
          lp_avatar_texture_is_unset(
              "00000000-0000-0000-0000-000000000000") == 1);
    check("S2 IMG_DEFAULT_AVATAR is unset",
          lp_avatar_texture_is_unset(
              "c228d1cf-4b5d-4ba8-84f4-899a0796aa97") == 1);
    check("S3 IMG_INVISIBLE is NOT unset (it is a real texture)",
          lp_avatar_texture_is_unset(
              "38b86f85-2575-52a9-a531-23108d8da837") == 0);
    check("S4 a concrete texture id is not unset",
          lp_avatar_texture_is_unset(
              "12345678-1234-1234-1234-123456789abc") == 0);
    check("S5 NULL id is unset; comparison is case-insensitive",
          lp_avatar_texture_is_unset(nullptr) == 1 &&
              lp_avatar_texture_is_unset(
                  "C228D1CF-4B5D-4BA8-84F4-899A0796AA97") == 1);
    check("S6 default-slot merge: concrete + unset prev -> take",
          lp_avatar_merge_take_default(0, 1, 0) == 1);
    check("S7 default-slot merge: concrete + concrete prev, "
          "non-authoritative -> keep",
          lp_avatar_merge_take_default(0, 0, 0) == 0);
    check("S8 default-slot merge: concrete + concrete prev, "
          "authoritative -> take",
          lp_avatar_merge_take_default(0, 0, 1) == 1);
    check("S9 default-slot merge: unset incoming never wins",
          lp_avatar_merge_take_default(1, 1, 1) == 0);
    check("S10 face-slot merge: non-concrete prev -> take anything",
          lp_avatar_merge_take_face(1, 0, 0) == 1);
    check("S11 face-slot merge: concrete prev + concrete incoming + "
          "authoritative -> take; non-authoritative -> keep",
          lp_avatar_merge_take_face(0, 1, 1) == 1 &&
              lp_avatar_merge_take_face(0, 1, 0) == 0);
    check("S12 face-slot merge: concrete prev + unset incoming, even "
          "authoritative -> keep",
          lp_avatar_merge_take_face(1, 1, 1) == 0);
    check("S13 collision-volume scale: non-unit scale + row norm > 1.5 "
          "-> apply",
          lp_avatar_collision_volume_scale_apply(2.0f, 2.0f, 2.0f, 2.0f,
                                                 2.0f, 2.0f) == 1);
    check("S14 collision-volume scale: unit scale never applies",
          lp_avatar_collision_volume_scale_apply(1.0f, 1.0f, 1.0f, 3.0f,
                                                 3.0f, 3.0f) == 0);
    check("S15 collision-volume scale: row norm <= 1.5 never applies",
          lp_avatar_collision_volume_scale_apply(2.0f, 2.0f, 2.0f, 1.0f,
                                                 1.0f, 1.0f) == 0);
    check("S16 pelvis offset: pose controls mPelvis -> offset 0",
          nearf(lp_avatar_pelvis_offset_effective(1, 0.35f), 0.0f, 0.001f));
    check("S17 pelvis offset: pose does not control mPelvis -> offset kept",
          nearf(lp_avatar_pelvis_offset_effective(0, 0.35f), 0.35f, 0.001f));
    check("S18 hidden-slot ready gate: no set -> every attachment hides",
          lp_avatar_hidden_slot_ready_gated(0, 0) == 1);
    check("S19 hidden-slot ready gate: set present, id in set -> hide",
          lp_avatar_hidden_slot_ready_gated(1, 1) == 1);
    check("S20 hidden-slot ready gate: set present, id NOT in set -> show",
          lp_avatar_hidden_slot_ready_gated(1, 0) == 0);
    check("S21 avatar sentinel constants",
          streq(LP_AVATAR_TEXTURE_NULL_ID,
                "00000000-0000-0000-0000-000000000000") &&
              streq(LP_AVATAR_TEXTURE_IMG_DEFAULT_AVATAR,
                    "c228d1cf-4b5d-4ba8-84f4-899a0796aa97") &&
              streq(LP_AVATAR_TEXTURE_IMG_INVISIBLE,
                    "38b86f85-2575-52a9-a531-23108d8da837"));

    /* T. Session verbs — all twenty fail honestly as
     * LP_NOT_LINKED, and out pointers are never touched. */
    {
        int out_int = -1;
        char out_id[64];
        std::memset(out_id, 'X', sizeof(out_id));
        out_id[sizeof(out_id) - 1] = '\0';
        static const unsigned char payload[] = {0x89, 0x50, 0x4E, 0x47};
        check("T1 lp_upload_has_capability -> LP_NOT_LINKED, out untouched",
              lp_upload_has_capability(&out_int) == LP_NOT_LINKED &&
                  out_int == -1);
        check("T2 lp_upload_new_file_agent_inventory -> LP_NOT_LINKED",
              lp_upload_new_file_agent_inventory(
                  "texture", "texture", 0, "tex", payload, sizeof(payload),
                  "Uploaded from Linkpoint", 10, nullptr, 0, out_id,
                  sizeof(out_id)) == LP_NOT_LINKED &&
                  out_id[0] == 'X');
        check("T3 lp_upload_texture -> LP_NOT_LINKED",
              lp_upload_texture("tex", payload, sizeof(payload),
                                "Uploaded from Linkpoint", nullptr, 0,
                                out_id, sizeof(out_id)) == LP_NOT_LINKED);
        check("T4 lp_upload_mesh_model -> LP_NOT_LINKED",
              lp_upload_mesh_model("mesh", payload, sizeof(payload),
                                   "Uploaded from Linkpoint", nullptr, 0,
                                   out_id, sizeof(out_id)) == LP_NOT_LINKED);
        check("T5 lp_upload_sound_asset -> LP_NOT_LINKED",
              lp_upload_sound_asset("snd", payload, sizeof(payload),
                                    "Uploaded from Linkpoint", nullptr, 0,
                                    out_id, sizeof(out_id)) == LP_NOT_LINKED);
        check("T6 lp_upload_animation_asset -> LP_NOT_LINKED",
              lp_upload_animation_asset("anim", payload, sizeof(payload),
                                        "Uploaded from Linkpoint", nullptr,
                                        0, out_id,
                                        sizeof(out_id)) == LP_NOT_LINKED);
        check("T7 lp_upload_material_asset -> LP_NOT_LINKED",
              lp_upload_material_asset("mat", payload, sizeof(payload),
                                       "Uploaded from Linkpoint", nullptr, 0,
                                       out_id,
                                       sizeof(out_id)) == LP_NOT_LINKED);
        check("T8 lp_upload_notecard_asset -> LP_NOT_LINKED",
              lp_upload_notecard_asset("note", payload, sizeof(payload),
                                       "Uploaded from Linkpoint", nullptr, 0,
                                       out_id,
                                       sizeof(out_id)) == LP_NOT_LINKED);
        check("T9 lp_upload_script_asset -> LP_NOT_LINKED",
              lp_upload_script_asset("script", payload, sizeof(payload),
                                     "Uploaded from Linkpoint", nullptr, 0,
                                     out_id, sizeof(out_id)) == LP_NOT_LINKED);
        check("T10 lp_background_cache_start -> LP_NOT_LINKED",
              lp_background_cache_start() == LP_NOT_LINKED);
        check("T11 lp_background_cache_stop -> LP_NOT_LINKED",
              lp_background_cache_stop() == LP_NOT_LINKED);
        check("T12 lp_background_cache_flush_pending_writes -> "
              "LP_NOT_LINKED",
              lp_background_cache_flush_pending_writes() == LP_NOT_LINKED);
        LpAutoPurgeSummary summary;
        std::memset(&summary, 0x5A, sizeof(summary));
        check("T13 lp_background_cache_run_maintenance_now -> "
              "LP_NOT_LINKED, summary untouched",
              lp_background_cache_run_maintenance_now(1, &summary) ==
                      LP_NOT_LINKED &&
                  summary.files_removed == 0x5A5A5A5A);
        check("T14 lp_background_cache_gltf_asset -> LP_NOT_LINKED",
              lp_background_cache_gltf_asset("gltf_asset_abc", payload,
                                             sizeof(payload)) ==
                  LP_NOT_LINKED);
        unsigned char cache_out[16];
        size_t cache_len = 999;
        check("T15 lp_background_cache_get_cached_gltf_asset -> "
              "LP_NOT_LINKED, out_len untouched",
              lp_background_cache_get_cached_gltf_asset(
                  "gltf_asset_abc", cache_out, sizeof(cache_out),
                  &cache_len) == LP_NOT_LINKED &&
                  cache_len == 999);
        check("T16 lp_background_cache_prefetch_avatar_assets -> "
              "LP_NOT_LINKED, out untouched",
              lp_background_cache_prefetch_avatar_assets(24, &out_int) ==
                      LP_NOT_LINKED &&
                  out_int == -1);
        LpBackgroundCacheTelemetry tel;
        std::memset(&tel, 0x5A, sizeof(tel));
        check("T17 lp_background_cache_telemetry_get -> LP_NOT_LINKED, "
              "telemetry untouched",
              lp_background_cache_telemetry_get(&tel) == LP_NOT_LINKED &&
                  tel.running == 0x5A5A5A5A);
        check("T18 lp_predictive_preload_tick -> LP_NOT_LINKED, out "
              "untouched",
              lp_predictive_preload_tick(&out_int) == LP_NOT_LINKED &&
                  out_int == -1);
        check("T19 lp_predictive_preload_set_enabled -> LP_NOT_LINKED",
              lp_predictive_preload_set_enabled(1) == LP_NOT_LINKED);
        LpPredictivePreloadTelemetry ptel;
        std::memset(&ptel, 0x5A, sizeof(ptel));
        check("T20 lp_predictive_preload_telemetry_get -> LP_NOT_LINKED, "
              "telemetry untouched",
              lp_predictive_preload_telemetry_get(&ptel) == LP_NOT_LINKED &&
                  ptel.enabled == 0x5A5A5A5A);
        check("T21 upload capability name constant",
              streq(LP_UPLOAD_CAPABILITY_NAME, "NewFileAgentInventory") &&
                  streq(LP_UPLOAD_DEFAULT_DESCRIPTION,
                        "Uploaded from Linkpoint"));
        check("T22 collada GLB constants",
              LP_COLLADA_GLB_MAGIC == 0x46546C67 &&
                  LP_COLLADA_GLB_VERSION == 2 &&
                  LP_COLLADA_CHUNK_JSON == 0x4E4F534A &&
                  LP_COLLADA_CHUNK_BIN == 0x004E4942 &&
                  streq(LP_COLLADA_GENERATOR,
                        "Linkpoint Collada-to-glTF Converter"));
    }

    std::printf("asset_upload_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
