/* Mirror cycle 540 harness: PR #329 texture slot registry
 * / BoM baking. Behavioural, no source-string checks. */
#include "linkpoint_linux/TextureSlotRegistry.h"
#include "linkpoint_linux/AppearanceWire.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::texslot;
static int fails=0;
static void ck(const char* n,bool ok){
  printf("[%s] %s\n",ok?"ok":"FAIL",n); if(!ok) fails++;}
static bool eqv(const std::vector<int>& a,
    std::initializer_list<int> b){
  return a==std::vector<int>(b);}
int main(){
  ck("pr shape",kPrFiles==6&&kPrAdd==639&&kPrDel==95);
  ck("merge sha",std::strcmp(kMergeSha,
    "7041e78bb11814fef710af677f57d21b000fda26")==0);
  ck("head sha",std::strcmp(kHeadSha,
    "f06b32f0e8546b78b0c8b48b24f9dd8b0d724160")==0);
  ck("base sha",std::strcmp(kBaseSha,
    "9173f6b607fa0c8a9dee3f5484a37abcd70b1d20")==0);
  ck("defects 8",kDefectCount==8);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)
    &&!planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 registry */
  ck("num indices 45",kNumIndices==45);
  ck("34 wearable slots",kWearableSlots.size()==34);
  ck("15 textured types",kTexturedTypeCount==15);
  ck("covers 0..44 no collision",registryCoversAllIndices());
  ck("baked to slot table",eqv(
    std::vector<int>(kBakedIndexToSlot.begin(),
      kBakedIndexToSlot.end()),
    {8,9,10,11,19,20,40,41,42,43,44}));
  ck("bakedIndexToSlot oob",!bakedIndexToSlot(-1)
    &&!bakedIndexToSlot(11)&&bakedIndexToSlot(6)==40);
  ck("c488 pin agrees",linkpoint::appwire::kBakedIndexToSlot
    ==kBakedIndexToSlot);
  ck("shoes 7 skirt 18",slotByIndex(7)->type
      ==WearableType::Shoes
    &&slotByIndex(18)->type==WearableType::Skirt);
  ck("c490 pin fixed",linkpoint::appwire::kTeSkirt==18
    &&linkpoint::appwire::kTeShoes==7);
  ck("baked slots not wearable",!slotByIndex(8)
    &&!slotByIndex(44)&&!slotByIndex(45)
    &&!slotByIndex(-1));
  ck("socks 12",eqv(editorSlotsFor(WearableType::Socks),{12}));
  ck("jacket 13/14",eqv(editorSlotsFor(WearableType::Jacket),
    {13,14}));
  ck("gloves 15",eqv(editorSlotsFor(WearableType::Gloves),
    {15}));
  ck("undershirt 16",eqv(
    editorSlotsFor(WearableType::Undershirt),{16}));
  ck("underpants 17",eqv(
    editorSlotsFor(WearableType::Underpants),{17}));
  ck("alpha editor order",eqv(
    editorSlotsFor(WearableType::Alpha),{23,22,21,24,25}));
  ck("tattoo 26..28",eqv(editorSlotsFor(WearableType::Tattoo),
    {26,27,28}));
  ck("universal 29..39",eqv(
    editorSlotsFor(WearableType::Universal),
    {29,30,31,32,33,34,35,36,37,38,39}));
  ck("skin editor",eqv(editorSlotsFor(WearableType::Skin),
    {0,5,6}));
  ck("alpha masks only alpha",[&]{
    for(auto&e:kWearableSlots)
      if(e.isAlphaMask!=(e.type==WearableType::Alpha))
        return false;
    return true;}());
  ck("labels non-empty",[&]{
    for(auto&e:kWearableSlots)
      if(!e.label||!e.label[0]) return false;
    return true;}());
  ck("slots for baked head",wearableSlotsForBakedLayer(0)
    .size()==4);
  ck("slots for baked aux3",wearableSlotsForBakedLayer(10)
    .size()==1);
  ck("slots for baked oob",wearableSlotsForBakedLayer(11)
    .empty()&&wearableSlotsForBakedLayer(-1).empty());
  ck("scoped jacket upper/lower",
    wearableSlotsFor(1,WearableType::Jacket).size()==1
    &&wearableSlotsFor(1,WearableType::Jacket)[0].teIndex==13
    &&wearableSlotsFor(2,WearableType::Jacket)[0].teIndex==14);
  /* D2 layers */
  auto layers=bakedLayers();
  ck("11 layers",layers.size()==11);
  ck("bake indices 0..10",eqv(allHashBakeIndices(),
    {0,1,2,3,4,5,6,7,8,9,10}));
  ck("layer slots = bakedIndexToSlot",[&]{
    for(auto&l:layers)
      if(bakedIndexToSlot(l.bakeIndex)!=l.textureEntrySlot)
        return false;
    return true;}());
  ck("universal every channel",[&]{
    for(auto&l:layers){ bool f=false;
      for(auto t:l.contributing)
        if(t==WearableType::Universal) f=true;
      if(!f) return false;} return true;}());
  ck("bomOnly >=6",[&]{
    for(auto&l:layers)
      if(l.isBomOnly!=(l.bakeIndex>=6)) return false;
    return true;}());
  ck("head slots",eqv(textureSlots(layers[0]),{0,26,29,23}));
  ck("upper slots",eqv(textureSlots(layers[1]),
    {5,27,30,16,15,1,13,22}));
  ck("lower slots",eqv(textureSlots(layers[2]),
    {6,28,31,17,12,7,2,14,21}));
  ck("eyes slots",eqv(textureSlots(layers[3]),{3,34,24}));
  ck("skirt slots",eqv(textureSlots(layers[4]),{18,32}));
  ck("hair slots",eqv(textureSlots(layers[5]),{4,33,25}));
  ck("bom slots",eqv(textureSlots(layers[6]),{35})
    &&eqv(textureSlots(layers[7]),{36})
    &&eqv(textureSlots(layers[8]),{37})
    &&eqv(textureSlots(layers[9]),{38})
    &&eqv(textureSlots(layers[10]),{39}));
  ck("derived total 34 unique",[&]{
    std::array<int,45> seen{}; int n=0;
    for(auto&l:layers) for(int s:textureSlots(l)){
      if(++seen[(size_t)s]>1) return false;
      n++;}
    return n==34;}());
  ck("base rgba",layers[0].baseRgba
      ==std::array<int,4>{224,184,152,255}
    &&layers[3].baseRgba==std::array<int,4>{120,150,180,255}
    &&layers[4].baseRgba==std::array<int,4>{0,0,0,0}
    &&layers[5].baseRgba==std::array<int,4>{96,72,52,255}
    &&layers[10].baseRgba==std::array<int,4>{0,0,0,0});
  ck("head hair dead entry (defect a)",
    textureSlotsFor(layers[0],WearableType::Hair).empty());
  ck("layer oob",!layerFromBakeIndex(11)
    &&!layerFromBakeIndex(-1)&&layerFromBakeIndex(6)
      ->textureEntrySlot==40);
  /* D3 hash */
  ck("hash v2",std::strcmp(kHashVersionPrefix,
    "linkpoint-legacy-bake-v2")==0);
  ck("v1 stale",!hashPrefixCurrent(kHashVersionPrefixV1)
    &&hashPrefixCurrent(kHashVersionPrefix)
    &&!hashPrefixCurrent(""));
  /* D6 sentinels */
  ck("unset",isUnsetTexture(kNullId)
    &&isUnsetTexture(kImgDefaultAvatar)
    &&!isUnsetTexture(kImgInvisible));
  ck("invisible both ids",isInvisibleTexture(kImgInvisible)
    &&isInvisibleTexture(kImgInvisibleAndroidAlias)
    &&isInvisibleTexture(kImgTransparent)
    &&!isInvisibleTexture(kImgDefaultAvatar));
  ck("official invisible id",std::strcmp(kImgInvisible,
    "3a367d1c-bef1-6d43-7595-e88c1e3aadb3")==0);
  ck("valid bake texture",isValidBakeTexture(
      "11111111-2222-3333-4444-555555555555")
    &&!isValidBakeTexture(kNullId)
    &&!isValidBakeTexture(kImgTransparent));
  /* D5 scoped resolution */
  const std::string real="11111111-2222-3333-4444-555555555555";
  WornTextures uni{kNullId,"item-1",{{35,real},{38,real}}};
  ck("cache key item fallback",parsedCacheKey(uni)=="item-1");
  uni.assetId="asset-1";
  ck("cache key asset",parsedCacheKey(uni)=="asset-1");
  ck("valid universal leftarm",hasValidTextureForLayer(
    layers[6],WearableType::Universal,{uni}));
  ck("no valid universal leftleg (scoped)",
    !hasValidTextureForLayer(layers[7],
      WearableType::Universal,{uni}));
  ck("valid universal aux2",hasValidTextureForLayer(
    layers[9],WearableType::Universal,{uni}));
  WornTextures uniInv{"a","i",{{36,kImgTransparent}}};
  ck("invisible universal not valid",
    !hasValidTextureForLayer(layers[7],
      WearableType::Universal,{uniInv}));
  ck("empty worn not valid",!hasValidTextureForLayer(
    layers[6],WearableType::Universal,{}));
  /* collect: jacket upper slot only on UPPER, alpha mask
   * from entry, unset skipped, other-type slots ignored */
  std::vector<std::pair<WearableType,
    std::vector<WornTextures>>> worn={
    {WearableType::Jacket,{{"a","i",{{13,real},{14,real}}}}},
    {WearableType::Alpha,{{"a","i",{{22,real},{21,real}}}}},
    {WearableType::Shirt,{{"a","i",{{1,kNullId}}}}},
    {WearableType::Skin,{{"a","i",{{5,real},{0,real}}}}},
  };
  auto inputs=collectLayerInputs(layers[1],worn);
  ck("scoped inputs count",inputs.size()==3);
  ck("scoped inputs slots/order",inputs.size()==3
    &&inputs[0].teIndex==5&&inputs[1].teIndex==13
    &&inputs[2].teIndex==22);
  ck("alpha mask from entry",inputs.size()==3
    &&!inputs[0].isAlphaMask&&!inputs[1].isAlphaMask
    &&inputs[2].isAlphaMask);
  /* D4 on-demand decision + Android vectors */
  ck("bom empty invisible no upload",decideLayer(layers[6],
    false,false)==BakeDecision::AssignInvisibleNoUpload);
  ck("bom valid composites",decideLayer(layers[6],true,
    false)==BakeDecision::CompositeUpload);
  ck("bom valid but inputs empty invisible",
    decideLayer(layers[8],true,true)
      ==BakeDecision::AssignInvisibleNoUpload);
  ck("classic always composites",decideLayer(layers[1],
    false,true)==BakeDecision::CompositeUpload);
  ck("skirt present logic",skirtPresent(true,false)
    &&skirtPresent(false,true)&&!skirtPresent(false,false));
  ck("missing bom empty invisible",missingBakedFace(
    layers[7],false,MissingReason::Empty)
      ==std::optional<std::string>(kImgInvisible));
  ck("missing bom failed absent (defect c)",
    !missingBakedFace(layers[7],false,MissingReason::Failed));
  ck("missing skirt unworn invisible",missingBakedFace(
    layers[4],false,MissingReason::Empty).has_value());
  ck("missing skirt worn absent",!missingBakedFace(
    layers[4],true,MissingReason::Empty));
  ck("missing classic absent",!missingBakedFace(layers[0],
    false,MissingReason::Empty));
  /* non-BoM vector: 6..10 + skirt invisible, 0,1,2,3,5 bake */
  ck("non-bom vector",[&]{
    int uploads=0,invis=0;
    for(auto&l:layers){
      if(l.bakeIndex==4){ invis++; continue; }
      if(decideLayer(l,false,false)
          ==BakeDecision::AssignInvisibleNoUpload) invis++;
      else uploads++;}
    return uploads==5&&invis==6;}());
  /* ABI */
  { int64_t v=0;
    ck("abi constant pr",lp_c540_texslot_constant(0,&v)==LP_OK
      &&v==329);
    ck("abi constant files",lp_c540_texslot_constant(1,&v)
      ==LP_OK&&v==6);
    ck("abi constant add",lp_c540_texslot_constant(2,&v)
      ==LP_OK&&v==639);
    ck("abi constant del",lp_c540_texslot_constant(3,&v)
      ==LP_OK&&v==95);
    ck("abi constant defects",lp_c540_texslot_constant(4,&v)
      ==LP_OK&&v==8);
    ck("abi constant cycle",lp_c540_texslot_constant(5,&v)
      ==LP_OK&&v==540);
    ck("abi constant oob",lp_c540_texslot_constant(6,&v)
      ==LP_INVALID_ARGUMENT);
    ck("abi constant null",lp_c540_texslot_constant(0,nullptr)
      ==LP_INVALID_ARGUMENT);
    const char* s=nullptr;
    ck("abi string header",lp_c540_texslot_string(0,&s)==LP_OK
      &&s&&std::strstr(s,"TextureSlotRegistry.h")!=nullptr);
    ck("abi string harness",lp_c540_texslot_string(1,&s)==LP_OK
      &&s&&std::strcmp(s,"texture_slot_registry_harness")==0);
    ck("abi string docs",lp_c540_texslot_string(2,&s)==LP_OK
      &&s&&std::strstr(s,"C540")!=nullptr);
    ck("abi string symbol",lp_c540_texslot_string(3,&s)==LP_OK
      &&s&&std::strcmp(s,"wearableSlotsFor")==0);
    ck("abi string oob",lp_c540_texslot_string(4,&s)
      ==LP_INVALID_ARGUMENT);
    int32_t out=-1;
    /* decision: bakeIndex -> textureEntrySlot, -1 oob */
    ck("abi decision head",lp_c540_texslot_decision(0,&out)
      ==LP_OK&&out==8);
    ck("abi decision leftarm",lp_c540_texslot_decision(6,&out)
      ==LP_OK&&out==40);
    ck("abi decision aux3",lp_c540_texslot_decision(10,&out)
      ==LP_OK&&out==44);
    ck("abi decision oob",lp_c540_texslot_decision(11,&out)
      ==LP_OK&&out==-1);
    ck("abi plan",lp_c540_texslot_plan(1,1,1,1,1,1,1,1,1,1,
      &out)==LP_OK&&out==1);
    ck("abi plan false",lp_c540_texslot_plan(0,1,1,1,1,1,1,1,
      1,1,&out)==LP_OK&&out==0);
  }
  printf("%s %d failures\n",fails?"FAIL":"PASS",fails);
  return fails?1:0;
}
