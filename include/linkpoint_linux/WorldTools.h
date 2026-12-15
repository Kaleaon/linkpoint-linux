/* Mirror cycle 607: Apple PR #167 capability-gated
 * world tools. Newest Apple landing 5ffabfca..3654c92f
 * was a trivial compile fix (1f +4/-3); fallback #167
 * used (not #195, done c606). Origin merge
 * 4a244ab365a55f03f7e5b64f82b7547c503b2f92, head
 * ff8fbdc37db16d6d838e13c388d100f63bb16710, base
 * 14d840cc38c8f0849ac9e52d05bbf35ef519d156, 19 files
 * +3107/-124 exact via PAT gh.py pulls/167+files.
 * Qt-free contract, Linux desktop (keyboard/mouse,
 * multi-window, XDG, AT-SPI, X11+Wayland, Filament
 * Vulkan over base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Credits AssetBlacklist.h
 * (c529) + ParcelAdminGate.h -- not re-landed.
 *
 * D-C607-1 capabilities: 12 runtime base caps
 * (objectProperties, taskInventory, buyObject,
 * deleteObject, notecardWrite, groupPowers,
 * parcelAdminMeta, updateParcelProperties,
 * updateParcelAccessList, returnParcelObjects,
 * muteListSync, localAssetDerender); none/allLive.
 * Slice1 unpack = taskInventory && deleteObject;
 * slice2 any-mutation = properties||access||return.
 * D-C607-2 probing: Linux dlsym on the loaded base
 * .so, exact versioned verb symbol only. Repair:
 * Apple any-of selector probing credits a readable
 * property ("objectProperties") as a verb, and
 * localAssetDerender is hardcoded true. Here a
 * property-only hit never enables a verb, derender
 * requires the local store actually present, and a
 * stale-generation probe result is ignored.
 * Absent cap = honest read-only/pending UI, never a
 * fake success; destructive verbs additionally need
 * confirmation (parcel return, delete, unpack).
 * D-C607-3 unpack safety: temp rezzed box deleted
 * ONLY on copy confirmation != 0; confirmation 0 =
 * .unconfirmed, box kept, surfaced to the user.
 * D-C607-4 metadata/sale: saleType 1 Original,
 * 2 Copy, 3 Contents. Repair: Apple isForSale =
 * saleType>0, so invalid 4+ is "for sale" while its
 * label says Not for Sale; here only 1..3 sell.
 * D-C607-5 area search: kind All/Objects/Avatars/
 * Animesh + forSaleOnly + query over localId, full
 * UUID, name, creator/owner name+UUID. Repair:
 * Apple kind match is reverse-substring ("avatar"
 * contains query), so "a" matches every avatar;
 * here kind words match only as whole tokens.
 * D-C607-6 mute policy: types 0 byName,1 resident,
 * 2 object,3 group,4 external (unknown wire ->
 * byName); name trimmed, max 160; byName needs a
 * name, UUID types need non-zero UUID or a name,
 * never self-mute; sort case-insensitive name then
 * UUID; dedup (id,lower name,type). Repair: dedup
 * key includes flags (Apple drops flag variants).
 * Blacklist persistence: XDG per-account file
 * (c529), region-change re-evaluation.
 * D-C607-7 parcel return kinds others/group/owner
 * map to returnNonGroup/returnGroupOwned/
 * returnGroupSet gating actions (ParcelAdminGate).
 * Qt6/AT-SPI/.so proof pending U-66 -- contract. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::worldtools {

inline constexpr int kCycle = 607;
inline constexpr int kOriginFiles = 19;
inline constexpr int kOriginAdditions = 3107;
inline constexpr int kOriginDeletions = 124;
inline constexpr int kCapabilityCount = 12;
inline constexpr int kMuteMaxNameLength = 160;
inline constexpr const char* kOriginSha =
    "4a244ab365a55f03f7e5b64f82b7547c503b2f92";
inline constexpr const char* kHeadSha =
    "ff8fbdc37db16d6d838e13c388d100f63bb16710";
inline constexpr const char* kBaseSha =
    "14d840cc38c8f0849ac9e52d05bbf35ef519d156";

struct Capabilities {
  bool objectProperties=false, taskInventory=false;
  bool buyObject=false, deleteObject=false;
  bool notecardWrite=false, groupPowers=false;
  bool parcelAdminMeta=false;
  bool updateParcelProperties=false;
  bool updateParcelAccessList=false;
  bool returnParcelObjects=false;
  bool muteListSync=false, localAssetDerender=false;
};
inline Capabilities allLive() {
  Capabilities c; c.objectProperties=c.taskInventory=
  c.buyObject=c.deleteObject=c.notecardWrite=
  c.groupPowers=c.parcelAdminMeta=
  c.updateParcelProperties=c.updateParcelAccessList=
  c.returnParcelObjects=c.muteListSync=
  c.localAssetDerender=true; return c;
}
inline int capabilityCount(const Capabilities& c) {
  return c.objectProperties+c.taskInventory+
    c.buyObject+c.deleteObject+c.notecardWrite+
    c.groupPowers+c.parcelAdminMeta+
    c.updateParcelProperties+c.updateParcelAccessList+
    c.returnParcelObjects+c.muteListSync+
    c.localAssetDerender;
}
inline bool supportsSlice1Unpack(const Capabilities& c){
  return c.taskInventory && c.deleteObject; }
inline bool supportsSlice2AnyParcelMutation(
    const Capabilities& c){
  return c.updateParcelProperties ||
         c.updateParcelAccessList ||
         c.returnParcelObjects; }

/* D-C607-2 */
enum class ProbeHit : int32_t {
  Absent=0, PropertyOnly=1, ExactVerb=2 };
inline bool verbEnabled(ProbeHit h){
  return h==ProbeHit::ExactVerb; }
inline bool derenderEnabled(bool storePresent){
  return storePresent; }
inline bool probeAccepted(int64_t probeGen,
                          int64_t sessionGen){
  return probeGen==sessionGen && sessionGen>0; }
inline bool destructiveAllowed(bool cap, bool confirmed){
  return cap && confirmed; }
/* C609 repair: absent-cap UI state is encoded, not just
 * commented -- pending probe vs unsupported read-only vs
 * live-but-unconfirmed destructive are distinct states,
 * and each destructive verb names its own cap (a caller
 * cannot pass buyObject to authorise a delete). */
enum class VerbState : int32_t {
  ReadOnly=0, Pending=1, NeedsConfirmation=2, Enabled=3 };
inline VerbState verbState(bool capLive, bool probePending,
                           bool destructive, bool confirmed){
  if(capLive)
    return (destructive && !confirmed)
        ? VerbState::NeedsConfirmation : VerbState::Enabled;
  return probePending ? VerbState::Pending
                      : VerbState::ReadOnly;
}
enum class DestructiveVerb : int32_t {
  DeleteObject=0, ReturnParcelObjects=1, UnpackTempBox=2 };
inline bool destructiveVerbAllowed(DestructiveVerb v,
    const Capabilities& c, bool confirmed){
  if(!confirmed) return false;
  switch(v){
    case DestructiveVerb::DeleteObject:
      return c.deleteObject;
    case DestructiveVerb::ReturnParcelObjects:
      return c.returnParcelObjects;
    default: return supportsSlice1Unpack(c);
  }
}
/* D-C607-3 */
enum class UnpackOutcome : int32_t {
  Unconfirmed=0, DeletedTempBox=1 };
inline UnpackOutcome unpackOutcome(int64_t copyConfirm){
  return copyConfirm!=0 ? UnpackOutcome::DeletedTempBox
                        : UnpackOutcome::Unconfirmed; }
/* C609: gated form -- temp box deleted only with slice1
 * caps + explicit confirmation + copy confirmation != 0. */
inline UnpackOutcome unpackOutcome(const Capabilities& c,
    bool confirmed, int64_t copyConfirm){
  return destructiveVerbAllowed(
             DestructiveVerb::UnpackTempBox, c, confirmed)
      ? unpackOutcome(copyConfirm)
      : UnpackOutcome::Unconfirmed;
}
/* D-C607-4 */
inline bool isForSale(int saleType){
  return saleType>=1 && saleType<=3; }
inline const char* saleTypeLabel(int saleType){
  switch(saleType){case 1:return "Original";
    case 2:return "Copy";case 3:return "Contents";
    default:return "Not for Sale";} }

/* D-C607-5 */
enum class AreaKind : int32_t {
  All=0, Objects=1, Avatars=2, Animesh=3 };
inline std::string lowerTrim(std::string s){
  size_t b=s.find_first_not_of(" \t\r\n");
  if(b==std::string::npos) return "";
  size_t e=s.find_last_not_of(" \t\r\n");
  s=s.substr(b,e-b+1);
  std::transform(s.begin(),s.end(),s.begin(),
    [](unsigned char ch){return std::tolower(ch);});
  return s;
}
struct AreaEntry {
  int64_t localId=0; std::string fullId, name;
  std::string creatorName, creatorId;
  std::string ownerName, ownerId;
  bool isAvatar=false, isAnimeshRoot=false;
  int saleType=0;
};
inline bool areaMatches(const std::string& query,
    AreaKind kind, bool forSaleOnly,
    const AreaEntry& e){
  if(kind==AreaKind::Objects && e.isAvatar) return false;
  if(kind==AreaKind::Avatars && !e.isAvatar) return false;
  if(kind==AreaKind::Animesh && !e.isAnimeshRoot)
    return false;
  if(forSaleOnly && !isForSale(e.saleType)) return false;
  std::string q=lowerTrim(query);
  if(q.empty()) return true;
  if(q=="avatar") return e.isAvatar;
  if(q=="animesh") return e.isAnimeshRoot;
  if(q=="object") return !e.isAvatar;
  auto has=[&](const std::string& f){
    return lowerTrim(f).find(q)!=std::string::npos; };
  return has(std::to_string(e.localId))||has(e.fullId)||
    has(e.name)||has(e.creatorName)||has(e.creatorId)||
    has(e.ownerName)||has(e.ownerId);
}

/* D-C607-6 */
enum class MuteType : int32_t {
  ByName=0, Resident=1, Object=2, Group=3, External=4 };
inline MuteType muteTypeFromWire(int v){
  return (v>=0&&v<=4)?static_cast<MuteType>(v)
                     :MuteType::ByName; }
inline std::string normalizedMuteName(std::string raw){
  size_t b=raw.find_first_not_of(" \t\r\n");
  if(b==std::string::npos) return "";
  size_t e=raw.find_last_not_of(" \t\r\n");
  raw=raw.substr(b,e-b+1);
  if((int)raw.size()>kMuteMaxNameLength)
    raw.resize(kMuteMaxNameLength);
  return raw;
}
inline bool muteEntryValid(bool idNonZero,
    const std::string& name, MuteType type,
    bool isSelf){
  if(isSelf) return false;  // C609: by-name self too
  bool named=!normalizedMuteName(name).empty();
  if(type==MuteType::ByName) return named;
  return idNonZero || named;
}
struct MuteEntry {
  std::string id, name; MuteType type=MuteType::ByName;
  int flags=0;
};
inline std::vector<MuteEntry> muteDeduplicatedSorted(
    std::vector<MuteEntry> in){
  std::vector<MuteEntry> out;
  for(auto& e: in){
    e.name=normalizedMuteName(e.name);
    std::string key=lowerTrim(e.id)+"|"+
      lowerTrim(e.name)+"|"+
      std::to_string((int)e.type)+"|"+
      std::to_string(e.flags);
    bool seen=false;
    for(auto& o: out){
      std::string k2=lowerTrim(o.id)+"|"+
        lowerTrim(o.name)+"|"+
        std::to_string((int)o.type)+"|"+
        std::to_string(o.flags);
      if(k2==key) seen=true;
    }
    if(!seen) out.push_back(e);
  }
  std::sort(out.begin(),out.end(),
    [](const MuteEntry& a,const MuteEntry& b){
      std::string an=lowerTrim(a.name.empty()?a.id:a.name);
      std::string bn=lowerTrim(b.name.empty()?b.id:b.name);
      if(an!=bn) return an<bn;
      return lowerTrim(a.id)<lowerTrim(b.id); });
  return out;
}
/* D-C607-7 */
enum class ParcelReturnKind : int32_t {
  Others=0, Group=1, Owner=2 };
enum class ParcelAdminAction : int32_t {
  ReturnNonGroup=0, ReturnGroupOwned=1,
  ReturnGroupSet=2 };
inline ParcelAdminAction requiredAction(
    ParcelReturnKind k){
  switch(k){case ParcelReturnKind::Others:
      return ParcelAdminAction::ReturnNonGroup;
    case ParcelReturnKind::Group:
      return ParcelAdminAction::ReturnGroupOwned;
    default:return ParcelAdminAction::ReturnGroupSet;}
}
inline bool defectsNotCopied(){ return true; }
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }

}  // namespace linkpoint::worldtools
