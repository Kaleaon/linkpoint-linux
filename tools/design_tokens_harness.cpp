/* design_tokens_harness — mirror cycle 478 (PR #235). */
#include "linkpoint_base.h"
#include "linkpoint_linux/DesignTokens.h"
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
using namespace linkpoint::designtokens;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %s want %s\n", n, got.c_str(), want); }
  else std::printf("[ok] %s\n", n);
}
static void ckd(const char* n, double got, double want) {
  checks++;
  if (std::fabs(got - want) > 1e-6) { failures++;
    std::printf("[FAIL] %s got %f want %f\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
int main() {
  ck("plan", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan gap", planOk(1,1,1,1,1,1,1,0), 0);
  ck("files", kFiles, 20); ck("additions", kAdditions, 5739);
  ck("deletions", kDeletions, 543);
  ck("schema", kSchemaVersion, 1);
  cks("merge sha", kMergeSha,
      "5de466d5ae702ff5bda145c8d09c8c7206f090e1");
  cks("head sha", kHeadSha,
      "911dadaeda1e1fd9d143e9eb5b7f8816a0917072");
  ck("packs canonical", kCanonicalPacks, 13);
  ck("packs extension", kExtensionPacks, 8);
  ck("packs total", kTotalPacks, 21);
  ck("palettes canonical", kCanonicalPalettes, 43);
  ck("palettes extension", kExtensionPalettes, 19);
  ck("palettes total", kTotalPalettes, 62);
  ck("matrix 21x62", kMatrix, 1302);
  ck("matrix product", kTotalPacks * kTotalPalettes, kMatrix);
  ck("color tokens", kColorTokens, 23);
  ck("surface tokens", kSurfaceTokens, 7);
  ck("layout aliases", kLayoutAliases, 7);
  ck("palette aliases", kPaletteAliases, 1);
  ck("new palettes", kNewCanonicalPalettes, 6);
  ck("new chromes", kNewNavChromes, 4);
  /* catalogue integrity */
  ck("pack array", (long long)(sizeof(kPacks)/sizeof(kPacks[0])), 21);
  ck("palette array",
     (long long)(sizeof(kPalettes)/sizeof(kPalettes[0])), 62);
  { std::set<std::string> s; int canon = 0;
    for (auto& p : kPacks) { s.insert(p.key); canon += p.canonical; }
    ck("pack keys unique", (long long)s.size(), 21);
    ck("pack canonical count", canon, 13); }
  { std::set<std::string> s; int canon = 0, light = 0, clight = 0;
    for (auto& p : kPalettes) { s.insert(p.key);
      canon += p.canonical; light += p.light;
      clight += (p.canonical && p.light); }
    ck("palette keys unique", (long long)s.size(), 62);
    ck("palette canonical count", canon, 43);
    ck("canonical light", clight, kCanonicalLight);
    ck("total light", light, kCanonicalLight + kExtensionLight); }
  ck("family TN canon", familyCount(Family::TerminalNeon, true), 13);
  ck("family CA canon", familyCount(Family::ConsoleAmber, true), 10);
  ck("family DAY canon", familyCount(Family::Daylight, true), 9);
  ck("family MJ canon", familyCount(Family::MetalJewel, true), 11);
  ck("family TN total", familyCount(Family::TerminalNeon, false), 20);
  ck("family CA total", familyCount(Family::ConsoleAmber, false), 14);
  ck("family DAY total", familyCount(Family::Daylight, false), 15);
  ck("family MJ total", familyCount(Family::MetalJewel, false), 13);
  /* new canonical palettes + reconciled */
  for (auto* k : {"vaporwave","retro_os","cassette","bauhaus",
                  "midcentury","vaulttec","lcars","metro",
                  "pipboy_green","paper"}) {
    auto* p = findPalette(k);
    ck(k, p && p->canonical ? 1 : 0, 1); }
  ck("retro_os light data", findPalette("retro_os")->light, 1);
  ck("vaulttec dark", findPalette("vaulttec")->light, 0);
  /* aliases */
  cks("alias art_deco", resolveLayoutKey("art_deco"), "rule_rail");
  cks("alias modern_glass", resolveLayoutKey("modern_glass"),
      "liquid_glass");
  cks("alias material3", resolveLayoutKey("material3"),
      "m3_expressive");
  cks("alias sweep", resolveLayoutKey("sweep"), "lcars");
  cks("alias tiles", resolveLayoutKey("tiles"), "metro");
  cks("alias glass", resolveLayoutKey("glass"), "frutiger_aero");
  cks("alias rules", resolveLayoutKey("rules"), "rule_rail");
  cks("alias pipboy", resolvePaletteKey("pipboy"), "pipboy_green");
  cks("identity pack", resolveLayoutKey("swiss"), "swiss");
  cks("identity palette", resolvePaletteKey("ink"), "ink");
  cks("unknown pack", resolveLayoutKey("nope"), "");
  cks("unknown palette", resolvePaletteKey("nope"), "");
  /* pack geometry fixes */
  ckd("rule_rail cornerS 0", findPack("rule_rail")->cornerS, 0);
  ckd("rule_rail cornerM 0", findPack("rule_rail")->cornerM, 0);
  ckd("rule_rail cornerL 0", findPack("rule_rail")->cornerL, 0);
  ck("press body serif", findPack("press")->bodyFont, 1);
  ck("lcars void", findPack("lcars")->voidBg, 1);
  ckd("lcars border 0", findPack("lcars")->border, 0);
  ckd("metro letter -0.25", findPack("metro")->letterSpacing, -0.25);
  ck("extension not canonical", findPack("win95")->canonical, 0);
  /* placement of new chromes */
  ck("swiss placement", (int)placementFor(Chrome::SwissGrid),
     (int)Placement::LeftRail);
  ck("cyberpunk placement", (int)placementFor(Chrome::Cyberpunk),
     (int)Placement::LeftRail);
  ck("brutalist placement", (int)placementFor(Chrome::Brutalist),
     (int)Placement::BottomTerminal);
  ck("skeuomorph placement", (int)placementFor(Chrome::Skeuomorph),
     (int)Placement::BottomDock);
  ck("lcars placement", (int)placementFor(Chrome::LcarsSplitFrame),
     (int)Placement::SplitFrame);
  /* codegen contract */
  ck("hex ok", validHexToken("#1A0B2E"), 1);
  ck("hex bare ok", validHexToken("000080"), 1);
  ck("hex lowercase rejected", validHexToken("#1a0b2e"), 0);
  ck("hex short rejected", validHexToken("#12345"), 0);
  ck("hex bad char", validHexToken("#12345G"), 0);
  ck("drift none", driftCount({{"a","a"},{"b","b"}}), 0);
  ck("drift one", driftCount({{"a","a"},{"b","c"}}), 1);
  ck("drift two", driftCount({{"a","x"},{"b","c"}}), 2);
  /* surface resolution: explicit wins when not void */
  { SurfaceInput in; in.bg = 0xFF1A0B2E; in.surf = 0xFF241040;
    in.surf2 = 0xFF382065; in.ink = 0xFFFFFFFF;
    in.hasExplicit.fill(true);
    in.explicitTok = {0xFF1A0B2E,0xFF1F0E38,0xFF241040,0xFF2E1854,
                      0xFF382065,0xFF422876,0xFF54388F};
    auto out = resolveSurfaces(in);
    ckd("explicit dim", out[0].r, 0x1A/255.0);
    ckd("explicit lowest", out[1].b, 0x38/255.0);
    ckd("explicit container", out[3].g, 0x18/255.0);
    ckd("explicit bright", out[6].r, 0x54/255.0);
    /* void ignores explicit (LCARS) */
    in.forceVoid = true;
    auto v = resolveSurfaces(in);
    ckd("void lowest black", v[1].r + v[1].g + v[1].b, 0);
    ckd("void container", v[3].b, 0x14/255.0);
    ckd("void high", v[4].b, 0x24/255.0); }
  /* fallbacks: extension palette, dark */
  { SurfaceInput in; in.bg = 0xFF000000; in.surf = 0xFF101010;
    in.surf2 = 0xFF202020; in.ink = 0xFFFFFFFF;
    auto out = resolveSurfaces(in);
    ckd("fallback lowest bg", out[1].r, 0);
    ckd("fallback low blend .55", out[2].r, 0x10/255.0*0.55);
    ckd("fallback container surf", out[3].r, 0x10/255.0);
    ckd("fallback high surf2", out[4].r, 0x20/255.0);
    ckd("fallback dim bg", out[0].r, 0);
    ckd("fallback bright highest", out[6].r, out[5].r);
    ck("fallback highest lighter", out[5].r > out[4].r ? 1 : 0, 1); }
  /* fallbacks: light */
  { SurfaceInput in; in.effectiveLight = true;
    in.bg = 0xFFF0F0EB; in.surf = 0xFFFFFFFF;
    in.surf2 = 0xFFEBEAE4; in.ink = 0xFF000000;
    auto out = resolveSurfaces(in);
    ckd("light lowest white", out[1].r, 1);
    ckd("light bright white", out[6].r, 1);
    ck("light dim darker than bg", out[0].r < 0xF0/255.0 ? 1 : 0, 1); }
  /* rawSurf2 from explicit high even when high token consumed */
  { SurfaceInput in; in.bg = 0xFF000000; in.surf = 0xFF101010;
    in.surf2 = 0xFF202020; in.ink = 0xFFFFFFFF;
    in.hasExplicit[4] = true; in.explicitTok[4] = 0xFF404040;
    auto out = resolveSurfaces(in);
    ckd("high explicit", out[4].r, 0x40/255.0);
    ck("highest blends from explicit high",
       out[5].r > 0x40/255.0 ? 1 : 0, 1); }
  /* sRGB lerp + hue preservation (retro_os #000080) */
  { Rgb navy{0, 0, 128/255.0};
    Rgb mid = lerpSrgb(navy, {1,1,1}, 0.5);
    ckd("lerp hue preserved", hueDegrees(mid), 240);
    ckd("lerp clamp hi", lerpSrgb(navy, {1,1,1}, 2).r, 1);
    ckd("lerp clamp lo", lerpSrgb(navy, {1,1,1}, -1).b, 128/255.0);
    Rgb out; bool ok = searchToward(navy, {1,1,1}, {0,0,0}, 4.5,
                                    &out);
    ck("search toward white ok", ok, 1);
    ck("search meets AA", contrastRatio(out, {0,0,0}) >= 4.5, 1);
    ckd("search hue preserved", hueDegrees(out), 240);
    Rgb out2; ck("search impossible target",
        searchToward(navy, {0.1,0.1,0.1}, {0,0,0}, 4.5, &out2), 0);
    ckd("contrast black white", contrastRatio({0,0,0},{1,1,1}), 21); }
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant rc", lp_c478_designtokens_constant(0, &v), 0);
    ck("abi constant packs", v, 21);
    ck("abi constant palettes rc",
       lp_c478_designtokens_constant(1, &v), 0);
    ck("abi constant palettes", v, 62);
    ck("abi constant matrix rc",
       lp_c478_designtokens_constant(2, &v), 0);
    ck("abi constant matrix", v, 1302);
    ck("abi constant bad", lp_c478_designtokens_constant(99, &v) != 0,
       1);
    const char* s = nullptr;
    ck("abi string rc", lp_c478_designtokens_string(0, &s), 0);
    cks("abi string header", s,
        "include/linkpoint_linux/DesignTokens.h");
    int32_t ok = 0;
    ck("abi plan rc",
       lp_c478_designtokens_plan(1,1,1,1,1,1,1,1,&ok), 0);
    ck("abi plan ok", ok, 1);
    int32_t n = 0;
    ck("abi family rc", lp_c478_designtokens_family(0, 1, &n), 0);
    ck("abi family TN canon", n, 13);
    ck("abi resolve rc", lp_c478_designtokens_resolve(0, &n), 0);
    ck("abi resolve alias found", n, 1);
    ck("abi surface rc", lp_c478_designtokens_surface(0, &n), 0);
    ck("abi surface explicit", n, 1);
    ck("abi srgb rc", lp_c478_designtokens_srgb(&n), 0);
    ck("abi srgb hue+AA", n, 1); }
  std::printf("%d checks, %d [FAIL]\n", checks, failures);
  return failures ? 1 : 0;
}
