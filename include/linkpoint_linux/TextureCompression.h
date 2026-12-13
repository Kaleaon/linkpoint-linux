/* Mirror cycle 508: Android PR #391 ASTC 4x4 / ETC2
 * hardware texture compression. Qt-free exact
 * contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy. Briefed PR #331 merge 7b3cec66 was
 * CI/Dependabot/tooling only (6f +740/-3), no viewer
 * semantics; fell through per brief order to #391.
 * Android origin: PR #391 merge
 * 38a8ddb027fdf09b9da544a37063e16e144e08db, head
 * 53b1c7669f507a3f47d92817c957617de5ce17f3, base
 * 3b24f1dad6e774a112e7c765c83bbc751b96c17d, 2 commits,
 * 15 files +2005/-141, read exact via PAT (gh.py GET
 * pulls/391 + pulls/391/files, GH_LIMIT=1000000,
 * uppercase). Credits GPU texture eviction /
 * render-backend / async preload contracts already
 * in this repo (integrate, no duplicate eviction
 * accounting). Camera-bookmark Linux leg still
 * owed; not claimed here.
 *
 * D-C508-1: format registry. RGBA8 (cacheTag
 * "rgba8", wireId 0, uncompressed, bottom-up rows,
 * SL v=0 at row 0) and block formats (top-down 4x4
 * blocks, complete mip chain, direct compressed
 * upload): ASTC_4X4 ("astc4x4", 1, 16 B/block,
 * 1.0 B/px), ETC2_EAC_RGBA8 ("etc2rgba8", 2, 16),
 * ETC2_RGB8 ("etc2rgb8", 3, 8, 0.5 B/px). Linux
 * desktop addition: BC7 ("bc7", 4, 16) -- desktop
 * Vulkan textureCompressionBC is the norm while
 * ASTC/ETC2 are optional there; wireId 4 extends,
 * never collides with, the Android ids, so a shared
 * LPTC blob stays unambiguous. mipLevelBytes:
 * RGBA8 w*h*4; compressed ceil(w/4)*ceil(h/4)*
 * blockBytes. Non-positive dims are INVALID here
 * (defect d: Android coerceAtLeast(1) hides them).
 * D-C508-2: profile = {opaqueFormat, alphaFormat}
 * probed ONCE at renderer startup; isEnabled iff
 * either is compressed; formatFor(hasAlpha);
 * cacheKeySuffix "<opaqueTag>_<alphaTag>".
 * Selection priority, Linux translation of the
 * Android ASTC > ETC2 pair > RGBA8 ladder over
 * Vulkan feature bits: BC (textureCompressionBC)
 * -> BC7/BC7; else ASTC LDR -> ASTC/ASTC; else
 * ETC2 -> opaque ETC2_RGB8 (or ETC2_EAC_RGBA8 if
 * only that), alpha ETC2_EAC_RGBA8 or RGBA8;
 * else RGBA8/RGBA8 (UNCOMPRESSED). A probed
 * profile is only CONFIGURED into the fetcher when
 * isEnabled AND a block compressor is available;
 * compressor absent/unavailable -> clean RGBA8
 * fallback, never a half-compressed texture.
 * D-C508-3: mip pyramid + eviction bytes. Full
 * chain level 0 down to 1x1, dims max(1, d/2) per
 * step (floor). gpuBytes(data): levels.size > 1
 * or 1x1 -> exact sum of level sizes; single level
 * -> computed full pyramid in pixelFormat. This
 * is the number eviction budgets charge.
 * D-C508-4: LPTC disk-cache codec. 20-byte LE
 * header: magic "LPTC" (0x4354504C), u16 version
 * (FORMAT_VERSION 1, CACHE_VERSION_TAG "v1" --
 * bump on encoder/layout change), u8 wireId, u8
 * flags (bit0 hasAlpha, bit1 isFullyTransparent,
 * bit2 isPreviewMip), u32 width, u32 height, u32
 * levelCount; then per level u32 byteLength + raw
 * blocks. Decode rejects: short header, bad magic/
 * version, unknown or RGBA8 wireId, dims outside
 * 1..16384, levelCount outside 1..16, any level
 * length != exact mipLevelBytes for its dims,
 * truncation, trailing bytes. Hardened vs Android
 * (defects a-c): unknown flag bits rejected,
 * levelCount must equal the FULL pyramid count
 * (no truncated chains), encode validates every
 * level size against dims and rejects RGBA8 /
 * empty / bad dims instead of writing a blob its
 * own decoder would refuse.
 * D-C508-5: fetch/build integration. Compressed
 * cache key "<kind>_v1_<id>_<targetMaxDimension>_
 * <suffix>", kind "texcm" preview / "texc" full.
 * Cache read: decode, then decoded format must
 * equal profile.formatFor(decoded.hasAlpha) or
 * the entry is ignored. Build: profile enabled +
 * compressor present + positive dims -> top-down
 * RGBA scan (hasAlpha = any alpha != 255;
 * isFullyTransparent = alpha channel present, all
 * alpha == 0, non-empty), target =
 * formatFor(hasAlpha); compressed target +
 * non-empty compressor result -> compressed
 * TextureData and disk-cache write; anything else
 * -> uncompressed fromImage path. Compressor
 * results are size-validated level-by-level here
 * (defect e: Android trusted non-empty).
 * D-C508-6: upload plan. Compressed: texture
 * levels = chain size, usage DEFAULT only (never
 * GEN_MIPMAPPABLE), setImage every level top-down,
 * NEVER generateMipmaps (unsupported on compressed
 * formats), staging slab released in the completion
 * callback and also on throw. Uncompressed: levels
 * = max(chain, expectedGpuMipLevels), usage adds
 * GEN_MIPMAPPABLE iff levels > 1, upload level 0
 * top-row-first only, generateMipmaps iff levels
 * > 1. GLES path mirrors the same format choice.
 * D-C508-7: Linux desktop translation. Probe
 * VkPhysicalDeviceFeatures {textureCompressionBC,
 * textureCompressionASTC_LDR, textureCompression
 * ETC2} once per physical device (re-probe on
 * device switch, defect f); Filament Vulkan
 * internal/compressed types BC7 / RGBA_ASTC_4x4 /
 * ETC2_* / RGBA8; encode on a worker pool
 * (QtConcurrent), never the GUI/render thread;
 * disk cache under QStandardPaths CacheLocation;
 * Preferences -> Graphics shows the probed profile
 * as read-only status text (AT-SPI labelled) with
 * an Auto/Off choice, Off == UNCOMPRESSED;
 * keyboard/mouse/multi-window unaffected. No Qt/
 * Filament/Vulkan claim: contract only.
 *
 * Defects in the Android slice, NOT copied:
 * (a) encode() never validates level sizes vs dims;
 * (b) decode() accepts truncated chains (levelCount
 *     below full pyramid) and unknown flag bits;
 * (c) decode() targetMaxDimension unchecked vs dims;
 * (d) mipLevelBytes coerces dims to >=1, hiding 0;
 * (e) compressor output trusted if merely non-empty;
 * (f) profile probed/configured once, no re-probe
 *     on renderer/device recreation;
 * (g) downsample is a plain sRGB-space 2x2 box
 *     average ((sum+2)>>2), no linear-light or
 *     alpha-weighted filtering -- recorded, encoder
 *     quality choice, not silently inherited;
 * (h) native library load failure is silent
 *     (isAvailable false, no diagnostic surface);
 * (i) cache invalidation relies on a manually
 *     bumped version tag only, no encoder-settings
 *     fingerprint in the key.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::texcomp {

inline constexpr int kPrNumber = 391;
inline constexpr int kSliceFiles = 15;
inline constexpr int kAdditions = 2005;
inline constexpr int kDeletions = 141;
inline constexpr int kCommits = 2;
inline constexpr int kDefectCount = 9;
inline constexpr const char* kMergeSha =
    "38a8ddb027fdf09b9da544a37063e16e144e08db";
inline constexpr const char* kHeadSha =
    "53b1c7669f507a3f47d92817c957617de5ce17f3";
inline constexpr int kFormatVersion = 1;
inline constexpr const char* kCacheVersionTag = "v1";
inline constexpr int kHeaderBytes = 20;
inline constexpr int kMaxDimension = 16384;
inline constexpr int kMaxLevels = 16;

/* D-C508-1 */
enum class Format : int {
  Rgba8 = 0, Astc4x4 = 1, Etc2EacRgba8 = 2,
  Etc2Rgb8 = 3, Bc7 = 4,
};
inline constexpr const char* cacheTag(Format f) {
  switch (f) {
    case Format::Rgba8: return "rgba8";
    case Format::Astc4x4: return "astc4x4";
    case Format::Etc2EacRgba8: return "etc2rgba8";
    case Format::Etc2Rgb8: return "etc2rgb8";
    case Format::Bc7: return "bc7";
  }
  return "";
}
inline constexpr int wireId(Format f) { return (int)f; }
inline constexpr int blockBytes(Format f) {
  switch (f) {
    case Format::Rgba8: return 0;
    case Format::Etc2Rgb8: return 8;
    default: return 16;
  }
}
inline constexpr bool isCompressed(Format f) {
  return blockBytes(f) > 0;
}
inline std::optional<Format> fromWireId(int id) {
  if (id < 0 || id > 4) return std::nullopt;
  return (Format)id;
}
/* -1 on invalid dims (defect d not copied). */
inline int64_t mipLevelBytes(Format f, int w, int h) {
  if (w <= 0 || h <= 0) return -1;
  if (!isCompressed(f)) return (int64_t)w * h * 4;
  int64_t bx = (w + 3) / 4, by = (h + 3) / 4;
  return bx * by * blockBytes(f);
}
inline int mipLevelCount(int w, int h) {
  if (w <= 0 || h <= 0) return 0;
  int n = 1;
  while (w > 1 || h > 1) {
    w = w / 2 < 1 ? 1 : w / 2;
    h = h / 2 < 1 ? 1 : h / 2;
    n++;
  }
  return n;
}
/* D-C508-3 */
inline int64_t gpuPyramidBytes(Format f, int w, int h) {
  if (w <= 0 || h <= 0) return -1;
  int64_t sum = 0;
  while (true) {
    sum += mipLevelBytes(f, w, h);
    if (w <= 1 && h <= 1) break;
    w = w / 2 < 1 ? 1 : w / 2;
    h = h / 2 < 1 ? 1 : h / 2;
  }
  return sum;
}
inline int64_t gpuBytes(Format f, int w, int h,
                        const std::vector<size_t>& levels) {
  if (levels.size() > 1 || (w <= 1 && h <= 1)) {
    int64_t sum = 0;
    for (size_t s : levels) sum += (int64_t)s;
    return sum;
  }
  return gpuPyramidBytes(f, w, h);
}

/* D-C508-2 */
struct Profile {
  Format opaque = Format::Rgba8;
  Format alpha = Format::Rgba8;
  bool isEnabled() const {
    return isCompressed(opaque) || isCompressed(alpha);
  }
  Format formatFor(bool hasAlpha) const {
    return hasAlpha ? alpha : opaque;
  }
  std::string cacheKeySuffix() const {
    return std::string(cacheTag(opaque)) + "_" +
           cacheTag(alpha);
  }
};
struct VulkanFeatures {
  bool bc = false, astcLdr = false, etc2 = false;
  /* Filament-level ETC2 split, when probed that way. */
  bool etc2Rgb = false, etc2Rgba = false;
};
inline Profile selectProfile(const VulkanFeatures& v) {
  if (v.bc) return {Format::Bc7, Format::Bc7};
  if (v.astcLdr) return {Format::Astc4x4, Format::Astc4x4};
  bool rgb = v.etc2 || v.etc2Rgb;
  bool rgba = v.etc2 || v.etc2Rgba;
  Profile p;
  p.opaque = rgb ? Format::Etc2Rgb8
             : rgba ? Format::Etc2EacRgba8 : Format::Rgba8;
  p.alpha = rgba ? Format::Etc2EacRgba8 : Format::Rgba8;
  return p;
}
inline bool configureFetcher(const Profile& p,
                             bool compressorAvailable) {
  return p.isEnabled() && compressorAvailable;
}

/* D-C508-5 alpha scan over top-down RGBA8. */
struct AlphaScan { bool hasAlpha, fullyTransparent; };
inline AlphaScan scanAlpha(const std::vector<uint8_t>& rgba,
                           int components) {
  bool hasAlpha = false, hasOpaque = false;
  if (components == 2 || components == 4) {
    for (size_t i = 3; i < rgba.size(); i += 4) {
      if (rgba[i] != 255) hasAlpha = true;
      if (rgba[i] != 0) hasOpaque = true;
    }
  }
  bool ft = (components == 2 || components == 4) &&
            !rgba.empty() && !hasOpaque;
  return {hasAlpha, ft};
}
inline std::string compressedCacheKey(bool isPreview,
    const std::string& id, int targetMaxDimension,
    const Profile& p) {
  return std::string(isPreview ? "texcm" : "texc") + "_" +
         kCacheVersionTag + "_" + id + "_" +
         std::to_string(targetMaxDimension) + "_" +
         p.cacheKeySuffix();
}
/* Compressor result gate (defect e not copied). */
inline bool compressorResultValid(Format f, int w, int h,
    const std::vector<std::vector<uint8_t>>& levels) {
  if (!isCompressed(f) || levels.empty()) return false;
  if ((int)levels.size() != mipLevelCount(w, h))
    return false;
  int lw = w, lh = h;
  for (const auto& l : levels) {
    if ((int64_t)l.size() != mipLevelBytes(f, lw, lh))
      return false;
    lw = lw / 2 < 1 ? 1 : lw / 2;
    lh = lh / 2 < 1 ? 1 : lh / 2;
  }
  return true;
}
enum class BuildPath { Compressed, Uncompressed };
inline BuildPath buildPath(const Profile& p,
    bool compressorAvailable, int w, int h, bool hasAlpha,
    bool compressorResultOk) {
  if (!configureFetcher(p, compressorAvailable) ||
      w <= 0 || h <= 0)
    return BuildPath::Uncompressed;
  if (!isCompressed(p.formatFor(hasAlpha)))
    return BuildPath::Uncompressed;
  return compressorResultOk ? BuildPath::Compressed
                            : BuildPath::Uncompressed;
}

/* D-C508-4 LPTC codec, hardened. */
struct CachedTexture {
  Format format; int width, height;
  bool hasAlpha, fullyTransparent, previewMip;
  std::vector<std::vector<uint8_t>> levels;
};
inline void put32(std::vector<uint8_t>& o, uint32_t v) {
  o.push_back(v & 0xFF); o.push_back((v >> 8) & 0xFF);
  o.push_back((v >> 16) & 0xFF); o.push_back((v >> 24) & 0xFF);
}
inline std::optional<std::vector<uint8_t>> encode(
    const CachedTexture& t) {
  if (!isCompressed(t.format) || t.levels.empty())
    return std::nullopt;
  if (t.width <= 0 || t.height <= 0 ||
      t.width > kMaxDimension || t.height > kMaxDimension)
    return std::nullopt;
  if (!compressorResultValid(t.format, t.width, t.height,
                             t.levels))
    return std::nullopt;
  std::vector<uint8_t> o;
  put32(o, 0x4354504Cu);              /* "LPTC" LE */
  o.push_back(kFormatVersion & 0xFF);
  o.push_back((kFormatVersion >> 8) & 0xFF);
  o.push_back((uint8_t)wireId(t.format));
  o.push_back((t.hasAlpha ? 1 : 0) |
              (t.fullyTransparent ? 2 : 0) |
              (t.previewMip ? 4 : 0));
  put32(o, (uint32_t)t.width);
  put32(o, (uint32_t)t.height);
  put32(o, (uint32_t)t.levels.size());
  for (const auto& l : t.levels) {
    put32(o, (uint32_t)l.size());
    o.insert(o.end(), l.begin(), l.end());
  }
  return o;
}
inline std::optional<CachedTexture> decode(
    const std::vector<uint8_t>& b) {
  if ((int)b.size() < kHeaderBytes) return std::nullopt;
  auto get32 = [&](size_t at) {
    return (uint32_t)b[at] | ((uint32_t)b[at + 1] << 8) |
           ((uint32_t)b[at + 2] << 16) |
           ((uint32_t)b[at + 3] << 24);
  };
  if (get32(0) != 0x4354504Cu) return std::nullopt;
  if ((b[4] | (b[5] << 8)) != kFormatVersion)
    return std::nullopt;
  auto fmt = fromWireId(b[6]);
  if (!fmt || !isCompressed(*fmt)) return std::nullopt;
  int flags = b[7];
  if (flags & ~7) return std::nullopt;   /* defect b */
  int w = (int)get32(8), h = (int)get32(12);
  int count = (int)get32(16);
  if (w <= 0 || h <= 0 || w > kMaxDimension ||
      h > kMaxDimension)
    return std::nullopt;
  if (count <= 0 || count > kMaxLevels)
    return std::nullopt;
  if (count != mipLevelCount(w, h))     /* defect b */
    return std::nullopt;
  CachedTexture t{*fmt, w, h, (flags & 1) != 0,
                  (flags & 2) != 0, (flags & 4) != 0, {}};
  size_t at = kHeaderBytes;
  int lw = w, lh = h;
  for (int i = 0; i < count; i++) {
    if (b.size() - at < 4) return std::nullopt;
    uint32_t len = get32(at); at += 4;
    if (len == 0 ||
        (int64_t)len != mipLevelBytes(*fmt, lw, lh) ||
        b.size() - at < len)
      return std::nullopt;
    t.levels.emplace_back(b.begin() + at,
                          b.begin() + at + len);
    at += len;
    lw = lw / 2 < 1 ? 1 : lw / 2;
    lh = lh / 2 < 1 ? 1 : lh / 2;
  }
  if (at != b.size()) return std::nullopt;  /* trailing */
  return t;
}
/* D-C508-5 cache-read format gate. */
inline bool cacheReadAcceptable(const CachedTexture& t,
                                const Profile& p) {
  return t.format == p.formatFor(t.hasAlpha);
}

/* D-C508-6 upload plan. */
struct UploadPlan {
  int levels; bool genMipmappableUsage;
  int setImageLevels; bool generateMipmaps;
  bool releaseStagingOnThrow;
};
inline UploadPlan uploadPlan(Format f, int chainLevels,
                             int expectedGpuLevels) {
  if (isCompressed(f) && chainLevels > 0)
    return {chainLevels, false, chainLevels, false, true};
  int levels = chainLevels > expectedGpuLevels
                   ? chainLevels : expectedGpuLevels;
  if (levels < 1) levels = 1;
  return {levels, levels > 1, 1, levels > 1, true};
}

/* D-C508-7 plan completeness for the C ABI. */
inline bool planOk(bool probePerDevice, bool workerEncode,
    bool cacheLocation, bool prefsStatus, bool autoOff,
    bool atSpiLabel, bool reProbeOnSwitch,
    bool fallbackRgba8, bool evictionCharged,
    bool noGuiThreadEncode) {
  return probePerDevice && workerEncode && cacheLocation &&
         prefsStatus && autoOff && atSpiLabel &&
         reProbeOnSwitch && fallbackRgba8 &&
         evictionCharged && noGuiThreadEncode;
}

}  // namespace linkpoint::texcomp
