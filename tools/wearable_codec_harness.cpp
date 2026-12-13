/* Mirror cycle 530 harness: canonical wearable codec. */
#include "linkpoint_linux/WearableCodec.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::wearablecodec;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) { return std::fabs(a - b) < 1e-4; }
static SliderSpec spec(int id, double mn, double mx,
                       WearableType t = WearableType::Shape,
                       int idx = -1, double def = 0.5) {
  SliderSpec s; s.id = id; s.wearableParamId = id; s.paramIndex = idx;
  s.type = t; s.valueMin = mn; s.valueMax = mx; s.defaultNormalized = def;
  return s;
}
int main() {
  ck("pr 332", kPr == 332);
  ck("merge short", std::strcmp(kMergeShaShort, "629029d6") == 0);
  ck("versions", kFormatVersion == 22 && kMinVersion == 16);
  ck("slider counts", kShapeSliders == 83 && kNonUnitSliders == 64);
  ck("standard params", kStandardParamCount == 249);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
     !planOk(1,1,1,1,1,1,1,1,1,0));

  /* bounds */
  auto height = spec(33, -2.3, 2.0, WearableType::Shape, 0);
  ck("height min raw", near(normalizedToWearableFloat(height, 0), -2.3));
  ck("height max raw", near(normalizedToWearableFloat(height, 1), 2.0));
  ck("height mid raw", near(normalizedToWearableFloat(height, 0.5), -0.15));
  ck("height inverse", near(wearableFloatToNormalized(height, -0.15), 0.5));
  ck("norm clamp hi", near(normalizedToWearableFloat(height, 2), 2.0));
  ck("norm clamp lo", near(normalizedToWearableFloat(height, -1), -2.3));
  ck("raw clamp hi", near(wearableFloatToNormalized(height, 99), 1));
  ck("raw clamp lo", near(wearableFloatToNormalized(height, -99), 0));
  ck("nan norm default", near(normalizedToWearableFloat(height,
     std::nan("")), -0.15));
  ck("nan raw default", near(wearableFloatToNormalized(height,
     std::nan("")), 0.5));
  auto skin = hydrate(spec(110, 9, 9, WearableType::Skin),
                      std::make_pair(0.0, 0.1));
  ck("skin hydrated bounds", near(skin.valueMax, 0.1));
  ck("skin raw not unit", near(normalizedToWearableFloat(skin, 1), 0.1));
  auto shoe = hydrate(spec(654, 9, 9, WearableType::Clothing),
                      std::make_pair(0.0, 2.0));
  ck("shoe hydrated", near(normalizedToWearableFloat(shoe, 0.5), 1.0));
  auto absent = hydrate(spec(999, 9, 9), std::nullopt);
  ck("absent wire fallback", absent.valueMin == 0 && absent.valueMax == 1);
  ck("hydrate param id", absent.wearableParamId == 999);
  auto bad = spec(1, 2, 2);
  ck("invalid span norm", near(normalizedToWearableFloat(bad, 0.25), 0.25));
  ck("invalid span raw", near(wearableFloatToNormalized(bad, 2), 0.5));

  /* lookup precedence */
  std::vector<SliderSpec> specs = {
      spec(656, 0, 1, WearableType::Clothing),
      spec(656, -1, 3, WearableType::Shape),
      spec(675, 0, 5, WearableType::Hair)};
  ck("shared id shape precedence",
     sliderById(specs, 656)->type == WearableType::Shape);
  ck("typed lookup clothing",
     sliderById(specs, 656, WearableType::Clothing)->valueMax == 1);
  ck("typed lookup miss", !sliderById(specs, 656, WearableType::Skin));
  ck("untyped nonshape", sliderById(specs, 675)->valueMax == 5);
  ck("lookup miss", !sliderById(specs, 4242));

  /* parse */
  std::string body =
      "LLWearable version 22\nMy Shape\ndesc line\n"
      "\tpermissions 0\n\t{\n\t\tbase_mask\t7fffffff\n"
      "\t\towner_mask\t00004000\n\t\tgroup_mask\t00000000\n"
      "\t\teveryone_mask\t00000000\n\t\tnext_owner_mask\t00082000\n"
      "\t\tcreator_id\tAAAAAAAA-AAAA-AAAA-AAAA-AAAAAAAAAAAA\n"
      "\t\towner_id\t11111111-1111-1111-1111-111111111111\n"
      "\t\tlast_owner_id\t" + std::string(kNullUuid) + "\n"
      "\t\tgroup_id\t" + std::string(kNullUuid) + "\n\t}\n"
      "\tsale_info\t0\n\t{\n\t\tsale_type\tnot\n\t\tsale_price\t10\n\t}\n"
      "type 0\nparameters 3\n33 -0.150000\n646 1.500000\n33 0.500000\n"
      "textures 2\n0 " + std::string(kNullUuid) +
      "\n1 CCCCCCCC-0000-4000-8000-000000000001\n";
  auto w = parse(body);
  ck("parse ok", w.has_value());
  ck("parse name", w && w->name == "My Shape");
  ck("parse desc", w && w->description == "desc line");
  ck("parse version", w && w->version == 22);
  ck("parse type", w && w->typeCode == 0);
  ck("parse masks", w && w->permissions.baseMask == 0x7fffffffu &&
     w->permissions.ownerMask == 0x4000u &&
     w->permissions.nextOwnerMask == 0x82000u);
  ck("parse creator lower", w && w->permissions.creatorId ==
     "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
  ck("parse sale", w && w->saleInfo.saleType == "not" &&
     w->saleInfo.salePrice == 10);
  ck("dup param overwrite in place", w && w->parameters.size() == 2 &&
     w->parameters[0].first == 33 && near(w->parameters[0].second, 0.5));
  ck("param order kept", w && w->parameters[1].first == 646);
  ck("null texture kept", w && w->textures.size() == 2 &&
     w->textures[0].second == kNullUuid);
  ck("texture lower", w && w->textures[1].second ==
     "cccccccc-0000-4000-8000-000000000001");
  ck("baking filter null", w && textureUuidsForBaking(*w).size() == 1);
  for (int v = 16; v <= 22; v++) {
    auto pv = parse("LLWearable version " + std::to_string(v) +
                    "\nN\n\ntype 0\nparameters 0\ntextures 0\n");
    ck("version accepted", pv && pv->version == v);
  }
  ck("version 15 rejected", !parse("LLWearable version 15\nN\n"));
  ck("version 23 rejected", !parse("LLWearable version 23\nN\n"));
  ck("version junk rejected", !parse("LLWearable version x\nN\n"));
  ck("empty rejected", !parse(""));
  ck("bad header rejected", !parse("Wearable 22\nN\n"));
  auto bom = parse(std::string("\xEF\xBB\xBF") + body + "\0\0");
  ck("bom+nul stripped", bom && bom->name == "My Shape");
  auto crlf = parse("LLWearable version 20\r\nCRLF Name\r\n\r\n"
                    "type 0\r\nparameters 1\r\n33 1.0\r\ntextures 0\r\n");
  ck("crlf parse", crlf && crlf->name == "CRLF Name" &&
     near(crlf->parameter(33).value_or(0), 1.0));
  auto tricky = parse("LLWearable version 22\npermissionsXYZ\n"
                      "typewriter desc\ntype 0\nparameters 0\ntextures 0\n");
  ck("section prefix name kept", tricky &&
     tricky->name == "permissionsXYZ" &&
     tricky->description == "typewriter desc");
  auto nodesc = parse("LLWearable version 22\nOnly Name\n"
                      "\tpermissions 0\n\t{\n\t}\ntype 0\n"
                      "parameters 0\ntextures 0\n");
  ck("no desc section not eaten", nodesc &&
     nodesc->name == "Only Name" && nodesc->description.empty());
  auto nanp = parse("LLWearable version 22\nN\n\ntype 0\n"
                    "parameters 3\n1 nan\n2 inf\n3 1.5\ntextures 0\n");
  ck("nonfinite params rejected", nanp && nanp->parameters.size() == 1);
  auto lying = parse("LLWearable version 22\nN\n\ntype 0\n"
                     "parameters 99\n1 1.0\n");
  ck("lying count bounded", lying && lying->parameters.size() == 1);
  auto negsale = parse("LLWearable version 22\nN\n\n"
                       "\tsale_info\t0\n\t{\n\t\tsale_type\tcopy\n"
                       "\t\tsale_price\t-5\n\t}\ntype 0\n"
                       "parameters 0\ntextures 0\n");
  ck("negative sale clamped", negsale && negsale->saleInfo.salePrice == 0);

  /* serialize */
  std::string ser = w ? serialize(*w) : "";
  ck("serialize v22", ser.rfind("LLWearable version 22\n", 0) == 0);
  ck("serialize no blank line",
     ser.find("desc line\n\tpermissions 0\n") != std::string::npos);
  ck("serialize sale tab",
     ser.find("\tsale_info\t0\n") != std::string::npos);
  ck("serialize raw float", ser.find("33 0.500000\n") != std::string::npos);
  ck("serialize null texture",
     ser.find(std::string("0 ") + kNullUuid) != std::string::npos);
  auto rt = parse(ser);
  ck("roundtrip params", rt && rt->parameters == w->parameters);
  ck("roundtrip textures", rt && rt->textures == w->textures);
  ck("roundtrip name desc", rt && rt->name == w->name &&
     rt->description == w->description);
  Wearable old; old.version = 16; old.name = "A\nB"; old.description = "x\ry";
  std::string oser = serialize(old);
  ck("serialize upgrades v22", oser.rfind("LLWearable version 22\n", 0) == 0);
  ck("serialize sanitizes lines",
     oser.find("A B\nx y\n\tpermissions") != std::string::npos);
  Wearable nanw; nanw.setParameter(1, std::nan(""));
  nanw.setParameter(2, 1.0);
  ck("serialize omits nonfinite",
     serialize(nanw).find("parameters 1\n2 1.000000") != std::string::npos);
  ck("legacy delegates", legacySerialize(*w) == ser &&
     legacyParse(body)->name == "My Shape");

  /* slider mapping */
  Wearable base; base.setParameter(33, -0.15); base.setParameter(777, 9);
  ck("read slider", near(readSliderNormalized(base, height), 0.5));
  ck("read slider missing default",
     near(readSliderNormalized(base, spec(34, -1, 1)), 0.5));
  auto edited = withSliderNormalized(base, height, 1.0);
  ck("with slider raw", near(edited.parameter(33).value_or(0), 2.0));
  ck("with slider preserves others",
     near(edited.parameter(777).value_or(0), 9));
  ck("with slider v22", edited.version == 22);
  std::vector<uint8_t> visual(249, 0); visual[0] = 255;
  auto fromVisual = withVisualParams(base, visual, {height});
  ck("withVisualParams raw",
     near(fromVisual.parameter(33).value_or(0), 2.0));
  ck("withVisualParams preserves",
     near(fromVisual.parameter(777).value_or(0), 9));
  auto applied = applyToVisualParams(edited, {}, {height},
                                     std::vector<uint8_t>(249, 7));
  ck("apply pads 249", applied.size() == 249 && applied[1] == 7);
  ck("apply byte max", applied[0] == 255);
  Wearable mid; mid.setParameter(33, -0.15);
  auto appliedMid = applyToVisualParams(mid, std::vector<uint8_t>(300, 3),
                                        {height});
  ck("apply preserves extra", appliedMid.size() == 300 &&
     appliedMid[299] == 3);
  ck("apply byte mid trunc", appliedMid[0] == 127);
  auto def = createDefault(0, "Def", "d", {height, skin});
  ck("createDefault height raw",
     near(def.parameter(33).value_or(0), -0.15));
  ck("createDefault skin raw", near(def.parameter(110).value_or(0), 0.05));
  /* 83-slider style sweep: non-unit bounds survive round-trip */
  {
    std::vector<SliderSpec> many;
    for (int i = 0; i < 83; i++)
      many.push_back(spec(1000 + i, i < 64 ? -2.0 : 0.0,
                          i < 64 ? 2.0 : 1.0, WearableType::Shape, i % 249));
    Wearable sw = createDefault(0, "Sweep", "", many);
    for (size_t i = 0; i < many.size(); i++)
      sw = withSliderNormalized(sw, many[i], (i % 4) * 0.3);
    auto re = parse(serialize(sw));
    bool ok = re && re->parameters.size() == 83;
    if (ok)
      for (size_t i = 0; i < many.size(); i++)
        ok = ok && near(readSliderNormalized(*re, many[i]), (i % 4) * 0.3);
    ck("83 slider sweep roundtrip", ok);
  }

  /* C ABI */
  std::int64_t cv = 0; const char* cs = nullptr; std::int32_t dv = 0;
  ck("abi constant", lp_c530_wearable_constant(0, &cv) == LP_OK && cv == 332);
  ck("abi constant version",
     lp_c530_wearable_constant(1, &cv) == LP_OK && cv == 22);
  ck("abi constant bad", lp_c530_wearable_constant(99, &cv) != LP_OK);
  ck("abi string", lp_c530_wearable_string(0, &cs) == LP_OK &&
     std::strcmp(cs, "include/linkpoint_linux/WearableCodec.h") == 0);
  ck("abi decision v16", lp_c530_wearable_decision(16, &dv) == LP_OK && dv == 1);
  ck("abi decision v15", lp_c530_wearable_decision(15, &dv) == LP_OK && dv == 0);
  ck("abi plan", lp_c530_wearable_plan(1,1,1,1,1,1,1,1,1,1,&dv) == LP_OK && dv == 1);
  ck("abi plan false",
     lp_c530_wearable_plan(1,1,1,1,1,1,1,1,1,0,&dv) == LP_OK && dv == 0);

  printf("%s wearable_codec_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
