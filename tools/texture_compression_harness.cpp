#include "linkpoint_linux/TextureCompression.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::texcomp;
static int fails = 0;
static void ck(const char* n, bool c) {
  printf("%s %s\n", c ? "[ok]" : "[FAIL]", n);
  if (!c) fails++;
}
int main() {
  ck("pr 391", kPrNumber == 391);
  ck("slice files 15", kSliceFiles == 15);
  ck("additions 2005", kAdditions == 2005);
  ck("deletions 141", kDeletions == 141);
  ck("commits 2", kCommits == 2);
  ck("defects 9", kDefectCount == 9);
  ck("merge len", std::strlen(kMergeSha) == 40);
  ck("head len", std::strlen(kHeadSha) == 40);
  ck("version 1", kFormatVersion == 1);
  ck("header 20", kHeaderBytes == 20);

  /* D-C508-1 registry */
  ck("tag rgba8", std::strcmp(cacheTag(Format::Rgba8), "rgba8") == 0);
  ck("tag astc", std::strcmp(cacheTag(Format::Astc4x4), "astc4x4") == 0);
  ck("tag etc2rgba", std::strcmp(cacheTag(Format::Etc2EacRgba8), "etc2rgba8") == 0);
  ck("tag etc2rgb", std::strcmp(cacheTag(Format::Etc2Rgb8), "etc2rgb8") == 0);
  ck("tag bc7 linux", std::strcmp(cacheTag(Format::Bc7), "bc7") == 0);
  ck("wire ids", wireId(Format::Rgba8) == 0 && wireId(Format::Astc4x4) == 1 &&
     wireId(Format::Etc2EacRgba8) == 2 && wireId(Format::Etc2Rgb8) == 3 &&
     wireId(Format::Bc7) == 4);
  ck("block bytes", blockBytes(Format::Rgba8) == 0 &&
     blockBytes(Format::Astc4x4) == 16 && blockBytes(Format::Etc2Rgb8) == 8 &&
     blockBytes(Format::Bc7) == 16);
  ck("fromWireId ok", fromWireId(2) == Format::Etc2EacRgba8);
  ck("fromWireId unknown", !fromWireId(9));
  ck("fromWireId negative", !fromWireId(-1));
  ck("mip rgba 64x32", mipLevelBytes(Format::Rgba8, 64, 32) == 8192);
  ck("mip astc 64x32", mipLevelBytes(Format::Astc4x4, 64, 32) == 2048);
  ck("mip etc2rgb 64x32", mipLevelBytes(Format::Etc2Rgb8, 64, 32) == 1024);
  ck("mip bc7 odd 5x3", mipLevelBytes(Format::Bc7, 5, 3) == 32);
  ck("mip 1x1 astc", mipLevelBytes(Format::Astc4x4, 1, 1) == 16);
  ck("mip zero invalid", mipLevelBytes(Format::Astc4x4, 0, 8) == -1);
  ck("mip negative invalid", mipLevelBytes(Format::Rgba8, 8, -2) == -1);

  /* D-C508-3 pyramid + eviction */
  ck("levels 1x1", mipLevelCount(1, 1) == 1);
  ck("levels 64x64", mipLevelCount(64, 64) == 7);
  ck("levels 5x3", mipLevelCount(5, 3) == 3);
  ck("levels invalid", mipLevelCount(0, 4) == 0);
  ck("pyramid rgba 2x2", gpuPyramidBytes(Format::Rgba8, 2, 2) == 20);
  ck("pyramid astc 4x4", gpuPyramidBytes(Format::Astc4x4, 4, 4) == 48);
  ck("gpuBytes multi sum", gpuBytes(Format::Astc4x4, 4, 4, {16, 16, 16}) == 48);
  ck("gpuBytes single pyramid",
     gpuBytes(Format::Rgba8, 2, 2, {16}) == 20);
  ck("gpuBytes 1x1 sum", gpuBytes(Format::Astc4x4, 1, 1, {16}) == 16);

  /* D-C508-2 profile selection */
  { auto p = selectProfile({true, true, true, true, true});
    ck("bc wins desktop", p.opaque == Format::Bc7 && p.alpha == Format::Bc7);
    ck("bc suffix", p.cacheKeySuffix() == "bc7_bc7");
    ck("bc enabled", p.isEnabled()); }
  { auto p = selectProfile({false, true, true, true, true});
    ck("astc second", p.opaque == Format::Astc4x4 && p.alpha == Format::Astc4x4); }
  { auto p = selectProfile({false, false, true, false, false});
    ck("etc2 pair", p.opaque == Format::Etc2Rgb8 && p.alpha == Format::Etc2EacRgba8);
    ck("etc2 suffix", p.cacheKeySuffix() == "etc2rgb8_etc2rgba8");
    ck("formatFor opaque", p.formatFor(false) == Format::Etc2Rgb8);
    ck("formatFor alpha", p.formatFor(true) == Format::Etc2EacRgba8); }
  { auto p = selectProfile({false, false, false, false, true});
    ck("etc2 rgba only", p.opaque == Format::Etc2EacRgba8 &&
       p.alpha == Format::Etc2EacRgba8); }
  { auto p = selectProfile({false, false, false, true, false});
    ck("etc2 rgb only alpha falls back", p.opaque == Format::Etc2Rgb8 &&
       p.alpha == Format::Rgba8 && p.isEnabled()); }
  { auto p = selectProfile({});
    ck("uncompressed fallback", !p.isEnabled() &&
       p.cacheKeySuffix() == "rgba8_rgba8"); }
  ck("configure needs compressor",
     !configureFetcher(selectProfile({true}), false));
  ck("configure ok", configureFetcher(selectProfile({true}), true));
  ck("configure uncompressed no",
     !configureFetcher(selectProfile({}), true));

  /* D-C508-5 scan / key / build path */
  ck("scan opaque", !scanAlpha({1,2,3,255, 4,5,6,255}, 4).hasAlpha);
  ck("scan alpha", scanAlpha({1,2,3,128}, 4).hasAlpha);
  ck("scan fully transparent",
     scanAlpha({0,0,0,0, 0,0,0,0}, 4).fullyTransparent);
  ck("scan no alpha channel",
     !scanAlpha({1,2,3,0}, 3).fullyTransparent);
  ck("scan empty not transparent", !scanAlpha({}, 4).fullyTransparent);
  { Profile p{Format::Bc7, Format::Bc7};
    ck("key full", compressedCacheKey(false, "abc", 1024, p) ==
       "texc_v1_abc_1024_bc7_bc7");
    ck("key preview", compressedCacheKey(true, "abc", 256, p) ==
       "texcm_v1_abc_256_bc7_bc7"); }
  { std::vector<std::vector<uint8_t>> good(3, std::vector<uint8_t>(16));
    ck("compressor result valid", compressorResultValid(Format::Bc7, 4, 4, good));
    good[1].pop_back();
    ck("compressor result bad size rejected",
       !compressorResultValid(Format::Bc7, 4, 4, good));
    ck("compressor result empty rejected",
       !compressorResultValid(Format::Bc7, 4, 4, {}));
    ck("compressor result truncated rejected",
       !compressorResultValid(Format::Bc7, 4, 4,
           {std::vector<uint8_t>(16)})); }
  { Profile p{Format::Bc7, Format::Bc7};
    ck("build compressed", buildPath(p, true, 64, 64, false, true) ==
       BuildPath::Compressed);
    ck("build bad result falls back",
       buildPath(p, true, 64, 64, false, false) == BuildPath::Uncompressed);
    ck("build no compressor falls back",
       buildPath(p, false, 64, 64, false, true) == BuildPath::Uncompressed);
    ck("build bad dims falls back",
       buildPath(p, true, 0, 64, false, true) == BuildPath::Uncompressed); }
  { Profile p{Format::Etc2Rgb8, Format::Rgba8};
    ck("build alpha uncompressed target",
       buildPath(p, true, 64, 64, true, true) == BuildPath::Uncompressed); }

  /* D-C508-4 codec */
  CachedTexture t{Format::Bc7, 4, 4, true, false, false,
                  {std::vector<uint8_t>(16, 1),
                   std::vector<uint8_t>(16, 2),
                   std::vector<uint8_t>(16, 3)}};
  auto blob = encode(t);
  ck("encode ok", blob.has_value());
  ck("encode size", blob && blob->size() == 20 + 3 * (4 + 16));
  ck("encode magic LPTC", blob && (*blob)[0] == 'L' && (*blob)[1] == 'P' &&
     (*blob)[2] == 'T' && (*blob)[3] == 'C');
  { auto d = blob ? decode(*blob) : std::nullopt;
    ck("decode roundtrip", d && d->format == Format::Bc7 && d->width == 4 &&
       d->hasAlpha && !d->fullyTransparent && d->levels.size() == 3 &&
       d->levels[2][0] == 3);
    Profile p{Format::Bc7, Format::Bc7};
    ck("cache read acceptable", d && cacheReadAcceptable(*d, p));
    Profile q{Format::Astc4x4, Format::Astc4x4};
    ck("cache read format mismatch rejected",
       d && !cacheReadAcceptable(*d, q)); }
  { CachedTexture bad = t; bad.format = Format::Rgba8;
    ck("encode rgba8 rejected", !encode(bad)); }
  { CachedTexture bad = t; bad.levels[0].pop_back();
    ck("encode bad level size rejected (defect a)", !encode(bad)); }
  { CachedTexture bad = t; bad.levels.pop_back();
    ck("encode truncated chain rejected", !encode(bad)); }
  { auto b = *blob; b[0] = 'X';
    ck("decode bad magic", !decode(b)); }
  { auto b = *blob; b[4] = 9;
    ck("decode bad version", !decode(b)); }
  { auto b = *blob; b[6] = 0;
    ck("decode rgba8 wire rejected", !decode(b)); }
  { auto b = *blob; b[6] = 42;
    ck("decode unknown wire rejected", !decode(b)); }
  { auto b = *blob; b[7] |= 0x40;
    ck("decode unknown flags rejected (defect b)", !decode(b)); }
  { auto b = *blob; b.push_back(0);
    ck("decode trailing rejected", !decode(b)); }
  { auto b = *blob; b.pop_back();
    ck("decode truncated rejected", !decode(b)); }
  { auto b = *blob; b[16] = 2;  /* levelCount below pyramid */
    ck("decode short chain rejected (defect b)", !decode(b)); }
  ck("decode short header", !decode({1, 2, 3}));

  /* D-C508-6 upload plan */
  { auto u = uploadPlan(Format::Bc7, 7, 7);
    ck("upload compressed levels", u.levels == 7 && u.setImageLevels == 7);
    ck("upload compressed no gen", !u.generateMipmaps && !u.genMipmappableUsage);
    ck("upload staging release on throw", u.releaseStagingOnThrow); }
  { auto u = uploadPlan(Format::Rgba8, 1, 7);
    ck("upload rgba levels max", u.levels == 7 && u.setImageLevels == 1);
    ck("upload rgba gen", u.generateMipmaps && u.genMipmappableUsage); }
  { auto u = uploadPlan(Format::Rgba8, 1, 1);
    ck("upload rgba 1x1 no gen", u.levels == 1 && !u.generateMipmaps); }

  /* D-C508-7 + C ABI */
  ck("plan ok", planOk(true,true,true,true,true,true,true,true,true,true));
  ck("plan needs reprobe",
     !planOk(true,true,true,true,true,true,false,true,true,true));
  { int64_t v = 0;
    ck("abi constant pr", lp_c508_texcomp_constant(0, &v) == LP_OK && v == 391);
    ck("abi constant defects", lp_c508_texcomp_constant(3, &v) == LP_OK && v == 9);
    ck("abi constant oob", lp_c508_texcomp_constant(99, &v) != LP_OK);
    const char* s = nullptr;
    ck("abi string header", lp_c508_texcomp_string(0, &s) == LP_OK &&
       std::strstr(s, "TextureCompression.h") != nullptr);
    int32_t out = -1;
    ck("abi decision bc", lp_c508_texcomp_decision(1,0,0,0,&out) == LP_OK && out == 4);
    ck("abi decision astc", lp_c508_texcomp_decision(0,1,0,0,&out) == LP_OK && out == 1);
    ck("abi decision etc2", lp_c508_texcomp_decision(0,0,1,1,&out) == LP_OK && out == 3);
    ck("abi decision none", lp_c508_texcomp_decision(0,0,0,0,&out) == LP_OK && out == 0);
    ck("abi plan", lp_c508_texcomp_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan incomplete",
       lp_c508_texcomp_plan(1,1,1,1,1,1,0,1,1,1,&out) == LP_OK && out == 0); }

  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
