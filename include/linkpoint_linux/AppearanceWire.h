#pragma once
/* AppearanceWire — mirror cycle 488 (Linux): PR #148
 * "Fix appearance wire encoding, legacy bake sync, and
 * AvatarAppearance decoding" (merge f512f59a, 8 files
 * +556/-69; 5 prod + 3 test). Credits c422/c423 wearables/
 * COF, c449 vectors, c476 link-fetch, c479 SSA shape save,
 * c486 shape editor — this is only the #148 delta, no dup.
 * Qt-free contract; Qt6/QObject circuit + base linux .so
 * wiring PENDING (labelled, not claimed). Linux params:
 * std::atomic gates, value types, no Android coroutines. */
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
namespace linkpoint::appwire {
inline constexpr int kPrFiles=8,kPrAdditions=556,kPrDeletions=69;
inline constexpr int kProdFiles=5,kTestFiles=3;
inline constexpr int kMsgAgentSetAppearance=84;   /* Low */
inline constexpr int kMsgAvatarAppearance=158;    /* Low */
inline constexpr int kMsgAgentWearablesUpdate=382;/* Low, sim-only */
inline constexpr int kMsgAgentIsNowWearing=383;   /* Low */
inline constexpr int kMsgAgentCachedTextureResponse=385; /* Low */
/* Cycle 489 reconciliation pin (verify-already, no ABI
 * change): kIdxHeight is the WIRE byte index, not the
 * avatar_lad param id. Official viewer avatar_lad.xml
 * group="0" params ID-sorted: 249 unique ids, Height
 * id=33 has exactly 25 group-0 ids below it -> index 25.
 * 33 as an index conflates id with wire position. */
inline constexpr int kIdxHeight=25;               /* id=33 */
inline constexpr int kHeightParamId=33;
inline constexpr const char* kImgDefaultAvatar=
  "c228d1cf-4b5d-4ba8-84f4-899a0796aa97";
inline constexpr const char* kNullUuid=
  "00000000-0000-0000-0000-000000000000";
/* D-C488-1 baked index (EBakedTextureIndex 0..10) -> TE slot.
 * Cycle 489 pin vs official viewer llavatarappearancedefines.h
 * ETextureIndex count: HEAD/UPPER/LOWER/EYES_BAKED=8/9/10/11,
 * then SOCKS12 JACKET13/14 GLOVES15 UNDERSHIRT16 UNDERPANTS17
 * SKIRT18 SKIRT_BAKED19 HAIR_BAKED20, ALPHA21..25, TATTOO26..28,
 * UNIVERSAL_TATTOO29..39, LEFT_ARM_BAKED40 LEFT_LEG41 AUX1 42
 * AUX2 43 AUX3 44 (TEX_NUM_INDICES=45). The divergent list
 * [8,9,10,11,12,19,20,21,22,23,24] is wrong: 12=lower_socks,
 * 21..24=alpha layers, and it drops skirt/hair offset. */
/* Cycle 490 classic TE slot pin (ETextureIndex 0..7):
 * HEAD_BODYPAINT0 SHIRT1 PANTS2 EYES3 HAIR4
 * UPPER_BODYPAINT5 LOWER_BODYPAINT6 SHOES7 (SKIRT is 18;
 * c490 pinned kTeSkirt=7 in error, fixed cycle 540
 * against PR #329's registry). Shirt/pants
 * are 1/2 and bodypaint 5/6 — the swapped assignment
 * (shirt/pants=5/6, bodypaint=1/2) seen in Apple shells
 * (fixed s1126) must never land here. These constants
 * were ABSENT on Linux (not swapped); pinned now. */
inline constexpr int kTeHeadBodypaint=0,kTeShirt=1,
  kTePants=2,kTeEyes=3,kTeHair=4,kTeUpperBodypaint=5,
  kTeLowerBodypaint=6,kTeShoes=7,kTeSkirt=18;
inline constexpr std::array<int,4> kClassicTeSlots=
  {kTeShirt,kTePants,kTeUpperBodypaint,kTeLowerBodypaint};
inline bool isClassicTeSlot(int s){
  return s==kTeShirt||s==kTePants||
         s==kTeUpperBodypaint||s==kTeLowerBodypaint;}
inline constexpr std::array<int,11> kBakedIndexToSlot=
  {8,9,10,11,19,20,40,41,42,43,44};
inline std::optional<int> bakedIndexToSlot(int i){
  if(i<0||i>=(int)kBakedIndexToSlot.size()) return std::nullopt;
  return kBakedIndexToSlot[(size_t)i];}
inline bool isUnsetTexture(const std::string& id){
  return id==kNullUuid||id==kImgDefaultAvatar;}
/* D-C488-2 size estimate: absent height -> default;
 * else z = 1.10 + (byte/255)*1.30, x/y fixed. */
struct Vec3{float x,y,z;};
inline constexpr Vec3 kDefaultAvatarSize{0.45f,0.6f,1.75f};
inline Vec3 estimateAvatarSize(const std::vector<uint8_t>& p){
  if((int)p.size()<=kIdxHeight) return kDefaultAvatarSize;
  float n=p[kIdxHeight]/255.0f;
  return {kDefaultAvatarSize.x,kDefaultAvatarSize.y,1.10f+n*1.30f};}
/* D-C488-3 outgoing plan: AgentSetAppearance reliable +
 * zeroCoded=true; every other outgoing defaults false.
 * Client NEVER sends simulator-only 382; transmit worn
 * wearables = AgentIsNowWearing only (+serial increment). */
struct OutgoingPlan{int id;bool reliable;bool zeroCoded;};
inline OutgoingPlan agentSetAppearancePlan(){
  return {kMsgAgentSetAppearance,true,true};}
inline OutgoingPlan defaultPlan(int id){return {id,true,false};}
inline bool clientMaySend(int id){return id!=kMsgAgentWearablesUpdate;}
inline int transmitWornPlanId(){return kMsgAgentIsNowWearing;}
/* simulator-only mock builder cap (kept for mocks only) */
inline size_t simWearablesUpdateCount(size_t n){return std::min<size_t>(n,255);}
/* D-C488-4 wearables-request once gate: CAS false->true at
 * enterSimulator / movement-complete / foreground paths,
 * only while !synced; reset on logout/resetSession. */
struct WearablesGate{
  std::atomic<bool> synced{false};
  std::atomic<bool> requestSent{false};
  bool tryRequest(){
    if(synced.load()) return false;
    bool exp=false;
    return requestSent.compare_exchange_strong(exp,true);}
  void reset(){synced.store(false);requestSent.store(false);}
  void markSynced(){synced.store(true);}};
/* D-C488-5 cached-texture merge: only self or NULL agent;
 * NULL/unset texture preserves known bake (never clears);
 * waiter completes, else (self/NULL + circuit) triggers
 * initial AgentSetAppearance. */
struct CachedEntry{int textureIndex;std::string textureId;
  std::string hostName;};
struct CachedMerge{bool accepted;bool triggerAppearance;
  int stored;};
inline CachedMerge mergeCached(
    std::map<int,std::string>& lastBaked,
    const std::string& agentId,const std::string& selfId,
    const std::vector<CachedEntry>& entries,
    bool hasWaiter,bool hasCircuit){
  bool mine=(agentId==selfId||agentId==kNullUuid);
  int stored=0;
  if(mine) for(auto&e:entries)
    if(e.textureId!=kNullUuid&&!isUnsetTexture(e.textureId)){
      lastBaked[e.textureIndex]=e.textureId;stored++;}
  return {mine,(!hasWaiter&&mine&&hasCircuit),stored};}
/* CachedTextureResponse entry guard: >=17 bytes remain
 * (16 UUID + 1 index); hostName str1 optional thereafter. */
inline bool cachedEntryReadable(size_t remaining){
  return remaining>=17;}
inline bool cachedHostReadable(size_t remainingAfterIndex){
  return remainingAfterIndex>=1;}
/* D-C488-6 build TE faces: default face = IMG_DEFAULT_AVATAR
 * white/1/1/0; cached bake fills slot only when no existing
 * non-unset explicit face; unknown bake index skipped. */
struct Face{std::string textureId;float r,g,b,a,su,sv,rot;};
inline Face defaultFace(){return {kImgDefaultAvatar,1,1,1,1,1,1,0};}
inline std::map<int,Face> buildFaces(
    std::map<int,Face> explicitFaces,
    const std::map<int,std::string>& lastBaked){
  for(auto&[idx,tex]:lastBaked){
    auto slot=bakedIndexToSlot(idx); if(!slot) continue;
    if(tex==kNullUuid||isUnsetTexture(tex)) continue;
    auto it=explicitFaces.find(*slot);
    bool has=it!=explicitFaces.end()&&!isUnsetTexture(it->second.textureId);
    if(!has) explicitFaces[*slot]={tex,1,1,1,1,1,1,0};}
  return explicitFaces;}
inline bool hasNewCachedBake(
    const std::optional<std::map<int,Face>>& existing,
    const std::map<int,std::string>& lastBaked){
  for(auto&[idx,tex]:lastBaked){
    auto slot=bakedIndexToSlot(idx); if(!slot) continue;
    if(tex==kNullUuid||isUnsetTexture(tex)) continue;
    if(!existing) return true;
    auto it=existing->find(*slot);
    if(it==existing->end()||isUnsetTexture(it->second.textureId))
      return true;}
  return false;}
/* TE bytes: reuse stored bytes iff no new cached bake and
 * stored non-empty; else rebuild+serialize. Params: explicit
 * non-empty > existing non-empty > defaults. WearableData:
 * bake-cache hashes sorted by baked index ascending. */
inline bool reuseTextureEntryBytes(bool newBake,size_t stored){
  return !newBake&&stored>0;}
inline int paramsSource(bool explicitNonEmpty,bool existingNonEmpty){
  return explicitNonEmpty?2:(existingNonEmpty?1:0);}
inline std::vector<std::pair<int,std::string>> wearableData(
    const std::map<int,std::string>& hashes){
  return {hashes.begin(),hashes.end()};} /* map = sorted */
/* Rebake shortcut: empty worn + (no forced indices or no
 * upload cap) -> cancel job, sendAgentSetAppearance, return.
 * Upload cap = UploadBakedTexture or NewFileAgentInventory
 * non-blank. No UpdateAvatarAppearance cap on wearables
 * update -> syncAppearanceToGrid. */
inline bool rebakeShortcut(bool wornEmpty,bool forcedEmpty,
    bool hasUploadCap){
  return wornEmpty&&(forcedEmpty||!hasUploadCap);}
inline bool hasUploadCap(const std::string& a,const std::string& b){
  return !a.empty()||!b.empty();}
inline bool syncOnWearablesUpdate(bool hasSsaCap,bool hasCircuit){
  return !hasSsaCap&&hasCircuit;}
/* D-C488-7 AvatarAppearance decode guards: VisualParam
 * count clamped to remaining; AppearanceData 9 B/item
 * (u8 ver + s32 cof + u32), first item wins; AppearanceHover
 * 12 B/item (vec3), first wins; AttachmentBlock 17 B/item
 * (UUID + u8 point). Truncated tails break, never throw. */
struct AppearanceDecode{int params;int appVer;int cofVer;
  bool hasHover;int attachments;size_t consumed;};
inline AppearanceDecode decodeAppearanceTail(
    const std::vector<uint8_t>& b){
  size_t p=0; AppearanceDecode d{0,0,0,false,0,0};
  auto rem=[&]{return b.size()-p;};
  if(rem()>=1){int cnt=b[p++];int act=std::min<int>(cnt,(int)rem());
    d.params=act;p+=(size_t)act;}
  if(rem()>=1){int cnt=b[p++];
    for(int i=0;i<cnt;i++){if(rem()<9)break;
      int v=b[p];int32_t c=(int32_t)((uint32_t)b[p+1]|
        ((uint32_t)b[p+2]<<8)|((uint32_t)b[p+3]<<16)|
        ((uint32_t)b[p+4]<<24));
      if(i==0){d.appVer=v;d.cofVer=c;} p+=9;}}
  if(rem()>=1){int cnt=b[p++];
    for(int i=0;i<cnt;i++){if(rem()<12)break;
      if(i==0)d.hasHover=true;
      p+=12;}}
  if(rem()>=1){int cnt=b[p++];
    for(int i=0;i<cnt;i++){if(rem()<17)break;
      d.attachments++;p+=17;}}
  d.consumed=p; return d;}
inline bool planOk(bool wire,bool gate,bool merge,bool decode){
  return wire&&gate&&merge&&decode;}
/* Defects NOT copied (recorded): estimateAvatarSize linear
 * 1.10..2.40 diverges from computeAvatarSize used elsewhere
 * (two size truths); agentWearablesUpdate builder re-added
 * client-side (sim-only by comment only, no type guard);
 * cached hostName runCatching str1 can misalign following
 * entries on corrupt length; requestSent latch never
 * re-arms if request lost/sync never arrives (only reset);
 * waiter-less cached response re-sends AgentSetAppearance
 * on every response (no dedupe); TE rebuild resets explicit
 * face colour/scale/rotation to white/1/1/0 for filled
 * slots and drops stored-byte fidelity when new bake;
 * attachments point is raw u8 (no AttachmentPoint range
 * check); PR body claims WearableData/385 decode as new —
 * both pre-existed, actual delta is above. */
} // namespace linkpoint::appwire
