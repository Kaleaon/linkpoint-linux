#pragma once
/* Mirror cycle 540: Android PR #329 "Unify avatar texture
 * slot registry with on-demand BoM legacy baking" (merge
 * 7041e78bb11814fef710af677f57d21b000fda26, head
 * f06b32f0e8546b78b0c8b48b24f9dd8b0d724160, base
 * 9173f6b607fa0c8a9dee3f5484a37abcd70b1d20, 6 files
 * +639/-95, read exact via PAT gh.py GET pulls/329+files
 * GH_LIMIT=1000000 uppercase; LegacyBakingPipeline.kt and
 * AvatarAppearance.kt at head for contributing order and
 * sentinels). Qt-free exact contract, Linux desktop
 * (resizable multi-window, keyboard-first, XDG config,
 * Filament Vulkan over linkpoint-base linuxX64/linuxArm64
 * .so C ABI) -- translation, never copy. Credits c488
 * (bakedIndexToSlot pin), c501 (hidden classic slots),
 * c531/c538 (BoM card/revision/take-off), c536 (bake
 * coordinator/mutex/CAS). This chunk is ONLY the registry
 * + 11-channel layer table + hash-v2 + on-demand BoM
 * decision + scoped slot resolution; compositing/J2K/
 * upload stay with the bake pipeline. Camera-bookmark
 * untouched (closed c525; brief's owed note is stale).
 *
 * D-C540-1: canonical 45-slot registry exact. EBaked
 * TextureIndex 0..10 (HEAD UPPER LOWER EYES SKIRT HAIR
 * LEFTARM LEFTLEG AUX1 AUX2 AUX3); ETextureIndex 0..44,
 * NUM_INDICES=45; 34 wearable slots over the 15 textured
 * wearable types, each (teIndex, type, bakedIndex,
 * isAlphaMask, label) in Android registry order; lookups
 * slotByIndex / wearableSlotsFor(type) /
 * wearableSlotsForBakedLayer(baked) /
 * wearableSlotsFor(baked,type), all empty/null out of
 * range, never wrapping. 34 wearable + 11 baked cover
 * 0..44 with zero gaps/collisions. Corrected editor
 * indices (VisualParams derived from the registry, the
 * pre-#329 hand list was shifted): SOCKS 12, JACKET
 * 13/14, GLOVES 15, UNDERSHIRT 16, UNDERPANTS 17,
 * ALPHA 21..25 (lower/upper/head/eyes/hair), TATTOO
 * 26..28, UNIVERSAL 29..39; SHOES 7, SKIRT 18 (fixes
 * the c490 Linux pin kTeSkirt=7 in AppearanceWire.h --
 * 7 is lower_shoes). Editor catalog is DERIVED from the
 * registry (groupBy type), never a second hand list.
 * Linux: constexpr table, Qt editor model reads the same
 * table the baker reads (one source, keyboard-navigable
 * slot list, AT-SPI label = entry label).
 * D-C540-2: 11-channel BakedTextureLayer exact, in
 * bakeIndex order 0..10, textureEntrySlot =
 * bakedIndexToSlot(bakeIndex) = 8,9,10,11,19,20,40,41,
 * 42,43,44 (c488 pin, cross-checked), UNIVERSAL on every
 * channel, isBomOnly == (bakeIndex>=6), baseRgba HEAD/
 * UPPER/LOWER 224,184,152,255, EYES 120,150,180,255,
 * SKIRT/LEFTARM/LEFTLEG/AUX1..3 0,0,0,0, HAIR
 * 96,72,52,255. Contributing order exact (composite
 * order): HEAD SKIN HAIR TATTOO UNIVERSAL ALPHA; UPPER
 * SKIN TATTOO UNIVERSAL UNDERSHIRT GLOVES SHIRT JACKET
 * ALPHA; LOWER SKIN TATTOO UNIVERSAL UNDERPANTS SOCKS
 * SHOES PANTS JACKET ALPHA; EYES EYES UNIVERSAL ALPHA;
 * SKIRT SKIRT UNIVERSAL; HAIR HAIR UNIVERSAL ALPHA;
 * LEFTARM/LEFTLEG/AUX1..3 UNIVERSAL only. textureSlots
 * derived flatMap(contributing -> slotsFor(baked,type)):
 * HEAD 0,26,29,23; UPPER 5,27,30,16,15,1,13,22; LOWER
 * 6,28,31,17,12,7,2,14,21; EYES 3,34,24; SKIRT 18,32;
 * HAIR 4,33,25; LEFTARM 35; LEFTLEG 36; AUX1 37;
 * AUX2 38; AUX3 39 (34 total, each wearable slot once).
 * D-C540-3: legacy bake hash version exact.
 * HASH_VERSION_PREFIX="linkpoint-legacy-bake-v2" (was
 * v1); a v1-prefixed cache entry is stale and must never
 * be served (misaligned-slot bakes); computeAllHashes
 * covers bake indices 0..10 in order. Linux: prefix is
 * the first hash input, then bakeIndex byte, then
 * contributing wearables in D-C540-2 order; the MD5/UUID
 * wire form stays base-side (U-67 note), this contract
 * pins version acceptance + index coverage only.
 * D-C540-4: on-demand BoM decision exact. A BoM-only
 * channel (6..10) composites/uploads ONLY when a worn
 * UNIVERSAL wearable supplies >=1 valid texture for
 * THAT channel's universal slot; otherwise it is
 * assigned IMG_INVISIBLE with no J2K encode and no HTTP
 * upload, and the hash+texture are recorded so the
 * channel is not re-decided until the hash changes.
 * Same invisible/no-upload outcome when scoped layer
 * inputs come back empty. SKIRT counts as present when
 * a skirt is worn OR a valid universal skirt texture
 * exists. buildBakedTextureEntry: missing BoM-only, or
 * missing skirt with no skirt present, defaults to
 * IMG_INVISIBLE; other missing classic channels stay
 * absent. Android test vectors: non-BoM avatar uploads
 * exactly the 4 classic cache-miss layers, SKIRT+6..10
 * invisible, zero extra uploads; universal LEFTARM+
 * AUX2 composite, LEFTLEG/AUX1/AUX3+unworn SKIRT
 * invisible; RebakeAvatarTextures targets BoM channels.
 * Linux: decision is a pure function over (layer,
 * validUniversal, skirtPresent, inputsEmpty, missing
 * reason); encode/upload run on the c536 bake worker,
 * never the GUI thread.
 * D-C540-5: scoped slot resolution exact.
 * collectWearableLayerInputs resolves ONLY slots in
 * wearableSlotsFor(layer.bakeIndex, type) per
 * contributing type (never the layer's whole slot list
 * against every wearable); isAlphaMask comes from the
 * slot entry, not from type==ALPHA; unset textures
 * (NULL_ID, IMG_DEFAULT_AVATAR) are skipped. A texture
 * is valid for on-demand purposes iff !isUnsetTexture
 * && !isInvisibleTexture (IMG_INVISIBLE or
 * IMG_TRANSPARENT). Parsed-wearable cache key is
 * assetId, falling back to itemId when assetId is
 * NULL_ID. Linux: same scoping in the Qt-free resolver;
 * fetch/parse stays behind the ViewerAsset cap seam.
 * D-C540-6: sentinels. IMG_DEFAULT_AVATAR
 * c228d1cf-4b5d-4ba8-84f4-899a0796aa97, IMG_TRANSPARENT
 * 8dcd4a48-2d37-4909-9f78-f7a9eb4ef903, NULL_ID all-zero.
 * IMG_INVISIBLE: official indra_constants value is
 * 3a367d1c-bef1-6d43-7595-e88c1e3aadb3 (already
 * LP_IMG_INVISIBLE_ID in linkpoint_base.h); Android's
 * 38b86f85-2575-52a9-a531-23108d8da837 is
 * IMG_ALPHA_GRAD_2D. Linux assigns the official value
 * and recognises BOTH as invisible on read (peer bakes
 * from Android carry the alias).
 * D-C540-7: Linux translation. Qt6 wearable editor is a
 * resizable dock/dialog, slot list keyboard-traversable
 * with AT-SPI labels from the registry, no touch-only
 * affordance; registry/layers are compile-time data (no
 * new XDG keys, nothing persisted); Filament Vulkan face
 * binder consumes textureEntrySlot + invisible decision
 * from this same table; base .so exposes the C540 ABI.
 * D-C540-8: defects recorded, not copied: (a) HEAD
 * contributing list contains HAIR, whose only slot maps
 * to BAKED_HAIR, so wearableSlotsFor(HEAD,HAIR) is
 * always empty -- dead entry kept in the order pin for
 * parity, flagged, contributes nothing. (b) Android
 * IMG_INVISIBLE is the alpha-gradient UUID (D-C540-6).
 * (c) buildBakedTextureEntry defaults ANY missing
 * BoM-only channel to invisible, masking upload/composite
 * failure as intentional emptiness; Linux distinguishes
 * missing-because-empty (invisible) from missing-because-
 * failed (absent + retry). (d) hasValidTextureForLayer
 * re-walks/fetches universal wearables per channel
 * (skirt + 6..10) relying on the parsed cache, and runs
 * for SKIRT before the bake loop; Linux resolves the
 * universal texture map once per bake. (e) cache-hit
 * short-circuits before the BoM-validity check, so a
 * cached BoM texture is served on hash equality alone;
 * Linux keeps hash equality as the gate deliberately
 * (hash covers contributing set) and records it.
 * (f) empty-BoM recording writes lastBakeCacheHashes, so
 * a later identical-hash bake never rechecks validity;
 * Linux records the decision reason beside the hash.
 * (g) WEARABLE_SLOTS order is neither teIndex nor type
 * order (skin/hair/eyes first); editor derivation
 * therefore groups -- Linux pins both orders explicitly
 * instead of assuming sorted. (h) source-string/count
 * tests in origin; Linux behavioural harness. */
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>
namespace linkpoint::texslot {
inline constexpr int kPrFiles=6,kPrAdd=639,kPrDel=95;
inline constexpr const char* kMergeSha=
  "7041e78bb11814fef710af677f57d21b000fda26";
inline constexpr const char* kHeadSha=
  "f06b32f0e8546b78b0c8b48b24f9dd8b0d724160";
inline constexpr const char* kBaseSha=
  "9173f6b607fa0c8a9dee3f5484a37abcd70b1d20";
inline constexpr int kDefectCount=8;
/* D-C540-1 baked + texture indices */
inline constexpr int kBakedHead=0,kBakedUpper=1,
  kBakedLower=2,kBakedEyes=3,kBakedSkirt=4,kBakedHair=5,
  kBakedLeftArm=6,kBakedLeftLeg=7,kBakedAux1=8,
  kBakedAux2=9,kBakedAux3=10,kBakedCount=11;
inline constexpr int kNumIndices=45;
inline constexpr std::array<int,11> kBakedIndexToSlot=
  {8,9,10,11,19,20,40,41,42,43,44};
inline std::optional<int> bakedIndexToSlot(int i){
  if(i<0||i>=kBakedCount) return std::nullopt;
  return kBakedIndexToSlot[(size_t)i];}
enum class WearableType{ Skin,Hair,Eyes,Shirt,Pants,Shoes,
  Socks,Jacket,Gloves,Undershirt,Underpants,Skirt,Tattoo,
  Alpha,Universal };
inline constexpr int kTexturedTypeCount=15;
struct WearableSlotEntry{ int teIndex; WearableType type;
  int bakedIndex; bool isAlphaMask; const char* label; };
inline constexpr std::array<WearableSlotEntry,34>
kWearableSlots={{
  {0,WearableType::Skin,0,false,"Head Texture"},
  {5,WearableType::Skin,1,false,"Upper Body Texture"},
  {6,WearableType::Skin,2,false,"Lower Body Texture"},
  {4,WearableType::Hair,5,false,"Hair Texture"},
  {3,WearableType::Eyes,3,false,"Iris Texture"},
  {1,WearableType::Shirt,1,false,"Shirt Fabric"},
  {2,WearableType::Pants,2,false,"Pants Fabric"},
  {7,WearableType::Shoes,2,false,"Shoes Fabric"},
  {12,WearableType::Socks,2,false,"Socks Fabric"},
  {13,WearableType::Jacket,1,false,"Upper Jacket Fabric"},
  {14,WearableType::Jacket,2,false,"Lower Jacket Fabric"},
  {15,WearableType::Gloves,1,false,"Gloves Fabric"},
  {16,WearableType::Undershirt,1,false,"Undershirt Fabric"},
  {17,WearableType::Underpants,2,false,"Underpants Fabric"},
  {18,WearableType::Skirt,4,false,"Skirt Fabric"},
  {26,WearableType::Tattoo,0,false,"Head Tattoo"},
  {27,WearableType::Tattoo,1,false,"Upper Body Tattoo"},
  {28,WearableType::Tattoo,2,false,"Lower Body Tattoo"},
  {23,WearableType::Alpha,0,true,"Head Alpha"},
  {22,WearableType::Alpha,1,true,"Upper Body Alpha"},
  {21,WearableType::Alpha,2,true,"Lower Body Alpha"},
  {24,WearableType::Alpha,3,true,"Eye Alpha"},
  {25,WearableType::Alpha,5,true,"Hair Alpha"},
  {29,WearableType::Universal,0,false,"Head Universal"},
  {30,WearableType::Universal,1,false,"Upper Body Universal"},
  {31,WearableType::Universal,2,false,"Lower Body Universal"},
  {32,WearableType::Universal,4,false,"Skirt Universal"},
  {33,WearableType::Universal,5,false,"Hair Universal"},
  {34,WearableType::Universal,3,false,"Eyes Universal"},
  {35,WearableType::Universal,6,false,"Left Arm Universal"},
  {36,WearableType::Universal,7,false,"Left Leg Universal"},
  {37,WearableType::Universal,8,false,"Aux 1 Universal"},
  {38,WearableType::Universal,9,false,"Aux 2 Universal"},
  {39,WearableType::Universal,10,false,"Aux 3 Universal"},
}};
inline std::optional<WearableSlotEntry> slotByIndex(int te){
  for(auto&e:kWearableSlots) if(e.teIndex==te) return e;
  return std::nullopt;}
inline std::vector<WearableSlotEntry> wearableSlotsFor(
    WearableType t){
  std::vector<WearableSlotEntry> o;
  for(auto&e:kWearableSlots) if(e.type==t) o.push_back(e);
  return o;}
inline std::vector<WearableSlotEntry>
wearableSlotsForBakedLayer(int baked){
  std::vector<WearableSlotEntry> o;
  for(auto&e:kWearableSlots)
    if(e.bakedIndex==baked) o.push_back(e);
  return o;}
inline std::vector<WearableSlotEntry> wearableSlotsFor(
    int baked,WearableType t){
  std::vector<WearableSlotEntry> o;
  for(auto&e:kWearableSlots)
    if(e.bakedIndex==baked&&e.type==t) o.push_back(e);
  return o;}
/* editor catalog derived from registry (D-C540-1) */
inline std::vector<int> editorSlotsFor(WearableType t){
  std::vector<int> o;
  for(auto&e:wearableSlotsFor(t)) o.push_back(e.teIndex);
  return o;}
inline bool registryCoversAllIndices(){
  std::array<int,45> seen{};
  for(auto&e:kWearableSlots){
    if(e.teIndex<0||e.teIndex>=45) return false;
    if(++seen[(size_t)e.teIndex]>1) return false;}
  for(int s:kBakedIndexToSlot){
    if(s<0||s>=45) return false;
    if(++seen[(size_t)s]>1) return false;}
  for(int n:seen) if(n!=1) return false;
  return true;}
/* D-C540-2 layers */
struct BakedLayer{ int bakeIndex; int textureEntrySlot;
  std::vector<WearableType> contributing;
  std::array<int,4> baseRgba; bool isBomOnly; };
inline std::vector<BakedLayer> bakedLayers(){
  using W=WearableType;
  return {
    {0,8,{W::Skin,W::Hair,W::Tattoo,W::Universal,W::Alpha},
      {224,184,152,255},false},
    {1,9,{W::Skin,W::Tattoo,W::Universal,W::Undershirt,
      W::Gloves,W::Shirt,W::Jacket,W::Alpha},
      {224,184,152,255},false},
    {2,10,{W::Skin,W::Tattoo,W::Universal,W::Underpants,
      W::Socks,W::Shoes,W::Pants,W::Jacket,W::Alpha},
      {224,184,152,255},false},
    {3,11,{W::Eyes,W::Universal,W::Alpha},
      {120,150,180,255},false},
    {4,19,{W::Skirt,W::Universal},{0,0,0,0},false},
    {5,20,{W::Hair,W::Universal,W::Alpha},
      {96,72,52,255},false},
    {6,40,{W::Universal},{0,0,0,0},true},
    {7,41,{W::Universal},{0,0,0,0},true},
    {8,42,{W::Universal},{0,0,0,0},true},
    {9,43,{W::Universal},{0,0,0,0},true},
    {10,44,{W::Universal},{0,0,0,0},true},
  };}
inline std::optional<BakedLayer> layerFromBakeIndex(int i){
  for(auto&l:bakedLayers()) if(l.bakeIndex==i) return l;
  return std::nullopt;}
inline std::vector<int> textureSlots(const BakedLayer& l){
  std::vector<int> o;
  for(auto t:l.contributing)
    for(auto&e:wearableSlotsFor(l.bakeIndex,t))
      o.push_back(e.teIndex);
  return o;}
inline std::vector<WearableSlotEntry> textureSlotsFor(
    const BakedLayer& l,WearableType t){
  return wearableSlotsFor(l.bakeIndex,t);}
/* D-C540-3 hash version */
inline constexpr const char* kHashVersionPrefix=
  "linkpoint-legacy-bake-v2";
inline constexpr const char* kHashVersionPrefixV1=
  "linkpoint-legacy-bake-v1";
inline bool hashPrefixCurrent(const std::string& p){
  return p==kHashVersionPrefix;}
inline std::vector<int> allHashBakeIndices(){
  std::vector<int> o;
  for(auto&l:bakedLayers()) o.push_back(l.bakeIndex);
  return o;}
/* D-C540-6 sentinels */
inline constexpr const char* kNullId=
  "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kImgDefaultAvatar=
  "c228d1cf-4b5d-4ba8-84f4-899a0796aa97";
inline constexpr const char* kImgInvisible=
  "3a367d1c-bef1-6d43-7595-e88c1e3aadb3";
inline constexpr const char* kImgInvisibleAndroidAlias=
  "38b86f85-2575-52a9-a531-23108d8da837";
inline constexpr const char* kImgTransparent=
  "8dcd4a48-2d37-4909-9f78-f7a9eb4ef903";
inline bool isUnsetTexture(const std::string& id){
  return id==kNullId||id==kImgDefaultAvatar;}
inline bool isInvisibleTexture(const std::string& id){
  return id==kImgInvisible||id==kImgInvisibleAndroidAlias
    ||id==kImgTransparent;}
inline bool isValidBakeTexture(const std::string& id){
  return !isUnsetTexture(id)&&!isInvisibleTexture(id);}
/* D-C540-5 scoped resolution */
struct WornTextures{ std::string assetId; std::string itemId;
  std::vector<std::pair<int,std::string>> bySlot; };
inline std::string parsedCacheKey(const WornTextures& w){
  return w.assetId!=kNullId?w.assetId:w.itemId;}
inline bool hasValidTextureForLayer(const BakedLayer& l,
    WearableType t,const std::vector<WornTextures>& worn){
  auto slots=textureSlotsFor(l,t);
  if(slots.empty()||worn.empty()) return false;
  for(auto&w:worn) for(auto&e:slots)
    for(auto&kv:w.bySlot)
      if(kv.first==e.teIndex&&isValidBakeTexture(kv.second))
        return true;
  return false;}
struct LayerInput{ int teIndex; bool isAlphaMask;
  std::string textureId; };
inline std::vector<LayerInput> collectLayerInputs(
    const BakedLayer& l,
    const std::vector<std::pair<WearableType,
      std::vector<WornTextures>>>& byType){
  std::vector<LayerInput> o;
  for(auto t:l.contributing){
    auto slots=textureSlotsFor(l,t);
    if(slots.empty()) continue;
    for(auto&bt:byType) if(bt.first==t)
      for(auto&w:bt.second) for(auto&e:slots)
        for(auto&kv:w.bySlot)
          if(kv.first==e.teIndex
             &&!isUnsetTexture(kv.second))
            o.push_back({e.teIndex,e.isAlphaMask,kv.second});
  }
  return o;}
/* D-C540-4 on-demand decision */
enum class BakeDecision{ CompositeUpload,
  AssignInvisibleNoUpload, AbsentRetry };
inline bool skirtPresent(bool skirtWorn,
    bool validUniversalSkirt){
  return skirtWorn||validUniversalSkirt;}
inline BakeDecision decideLayer(const BakedLayer& l,
    bool validUniversal,bool inputsEmpty){
  if(l.isBomOnly&&(!validUniversal||inputsEmpty))
    return BakeDecision::AssignInvisibleNoUpload;
  return BakeDecision::CompositeUpload;}
enum class MissingReason{ Empty, Failed };
/* face texture for a missing baked entry; nullopt=absent */
inline std::optional<std::string> missingBakedFace(
    const BakedLayer& l,bool skirtIsPresent,
    MissingReason why){
  if(why==MissingReason::Failed) return std::nullopt;
  if(l.isBomOnly) return std::string(kImgInvisible);
  if(l.bakeIndex==kBakedSkirt&&!skirtIsPresent)
    return std::string(kImgInvisible);
  return std::nullopt;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
}  // namespace linkpoint::texslot
