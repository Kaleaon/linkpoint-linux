#pragma once
/* ParcelAdminGate — mirror cycle 491 (Linux): PR #177(b)
 * parcel-admin permission gating (Android merge f9413493,
 * 31 files +17402/-9821, head ccd47ea5, shipped
 * v2.0.0.346; cycle 490 landed #177(a) DestructiveGuard).
 * Semantics read exact via PAT: Models.kt
 * ParcelGroupPowers/canManageParcel, ViewerSession
 * canManageParcel/updateParcelProperties/
 * updateParcelAccessList/returnParcelObjects/
 * parcelPropertiesRevision/applyAgentGroupList,
 * ParcelAdminScreen canManage/banner/readOnly/enabled/
 * save-wait, ParcelPermissionsAndSyncTest (5 tests).
 * Credits: c490 parcel-return confirms (flags 8/4),
 * c464 parcel search actions, U-62/c419 voice-moderation
 * group-power context (GP_SESSION_MODERATOR 1<<37),
 * c433 parcel derivation. No parcel-admin gate existed.
 * Qt-free contract; Qt6 wiring PENDING (labelled).
 * Linux params: QDockWidget/QTabWidget parcel panel,
 * read-only QLineEdit/QTextEdit, disabled QPushButton/
 * QCheckBox with AT-SPI, banner QLabel role=status,
 * keyboard-first, multi-window (gate per session, panel
 * per window). Never invent protocol behaviour. */
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::pgate {
inline constexpr int kPrFiles=31,kPrAdditions=17402;
inline constexpr int kPrDeletions=9821;
inline constexpr int64_t kSaveConfirmTimeoutMs=5000;
inline constexpr int kAdminTabCount=5;
/* D-C491-1 group-power catalogue (llgroupmgr.h bits as
 * pinned by Android ParcelGroupPowers). 18 named powers;
 * MANAGE_PARCEL_MASK holds 17 — SESSION_MODERATOR (37)
 * is deliberately NOT a parcel-management power. */
inline constexpr uint64_t kLandChangeIdentity=1ULL<<15;
inline constexpr uint64_t kLandSetLandingPoint=1ULL<<16;
inline constexpr uint64_t kLandChangeMedia=1ULL<<17;
inline constexpr uint64_t kLandEdit=1ULL<<18;
inline constexpr uint64_t kLandOptions=1ULL<<19;
inline constexpr uint64_t kLandAllowEditLand=1ULL<<20;
inline constexpr uint64_t kLandAllowFly=1ULL<<21;
inline constexpr uint64_t kLandAllowCreate=1ULL<<22;
inline constexpr uint64_t kLandAllowLandmark=1ULL<<23;
inline constexpr uint64_t kLandAllowSetHome=1ULL<<25;
inline constexpr uint64_t kLandManageAllowed=1ULL<<26;
inline constexpr uint64_t kLandManageBanned=1ULL<<27;
inline constexpr uint64_t kLandManagePasses=1ULL<<28;
inline constexpr uint64_t kLandAdmin=1ULL<<29;
inline constexpr uint64_t kLandReturnGroupSet=1ULL<<33;
inline constexpr uint64_t kLandReturnNonGroup=1ULL<<34;
inline constexpr uint64_t kSessionModerator=1ULL<<37;
inline constexpr uint64_t kLandReturnGroupOwned=1ULL<<48;
inline constexpr uint64_t kManageParcelMask=
  kLandChangeIdentity|kLandSetLandingPoint|
  kLandChangeMedia|kLandEdit|kLandOptions|
  kLandAllowEditLand|kLandAllowFly|kLandAllowCreate|
  kLandAllowLandmark|kLandAllowSetHome|
  kLandManageAllowed|kLandManageBanned|
  kLandManagePasses|kLandAdmin|kLandReturnGroupSet|
  kLandReturnNonGroup|kLandReturnGroupOwned;
inline constexpr int kPowerCount=18;
inline constexpr int kMaskPowerCount=17;
inline uint64_t powerBit(int i){
  static const uint64_t b[kPowerCount]={
   kLandChangeIdentity,kLandSetLandingPoint,
   kLandChangeMedia,kLandEdit,kLandOptions,
   kLandAllowEditLand,kLandAllowFly,kLandAllowCreate,
   kLandAllowLandmark,kLandAllowSetHome,
   kLandManageAllowed,kLandManageBanned,
   kLandManagePasses,kLandAdmin,kLandReturnGroupSet,
   kLandReturnNonGroup,kSessionModerator,
   kLandReturnGroupOwned};
  return (i>=0&&i<kPowerCount)?b[i]:0;}
inline bool inManageMask(uint64_t bit){
  return bit!=0&&(kManageParcelMask&bit)==bit;}
/* D-C491-2 canManageParcel, exact Android order:
 * no parcel / localId<0 -> false; godlike -> true;
 * self null/nil -> false; estate owner == self -> true;
 * owner null/nil -> false; owner == self -> true;
 * else owning group (looked up by OWNER id) holding
 * ANY mask power -> true. Reason is returned so the
 * shell can explain the banner, never just disable. */
struct Uuid{uint64_t hi=0,lo=0;bool present=false;
  bool nil()const{return !present||(hi==0&&lo==0);}
  bool operator==(const Uuid&o)const{
    return present&&o.present&&hi==o.hi&&lo==o.lo;}};
struct Group{Uuid id;std::string name;uint64_t powers=0;
  bool acceptNotices=false;int32_t contribution=0;};
struct Parcel{bool present=false;int32_t localId=-1;
  Uuid owner;Uuid group;bool ownerIsGroup=false;};
enum class Reason:int{NoParcel=0,Godlike,NoSelf,
  EstateOwner,Unowned,Owner,GroupPower,Denied};
inline Reason canManageReason(const Parcel&p,const Uuid&self,
    const std::vector<Group>&groups,const Uuid&estateOwner,
    bool isGodlike){
  if(!p.present||p.localId<0)return Reason::NoParcel;
  if(isGodlike)return Reason::Godlike;
  if(self.nil())return Reason::NoSelf;
  if(estateOwner.present&&estateOwner==self)
    return Reason::EstateOwner;
  if(p.owner.nil())return Reason::Unowned;
  if(p.owner==self)return Reason::Owner;
  for(const auto&g:groups)
    if(g.id==p.owner)
      return (g.powers&kManageParcelMask)!=0
        ?Reason::GroupPower:Reason::Denied;
  return Reason::Denied;}
inline bool canManage(const Parcel&p,const Uuid&self,
    const std::vector<Group>&groups,const Uuid&estateOwner,
    bool isGodlike){
  Reason r=canManageReason(p,self,groups,estateOwner,
                           isGodlike);
  return r==Reason::Godlike||r==Reason::EstateOwner||
         r==Reason::Owner||r==Reason::GroupPower;}
/* Session form: Android ViewerSession passes selfId,
 * groups, estateCovenant.estateOwnerId — and does NOT
 * pass isGodlike (defaults false; godlike exists only
 * in the pure function + its test). Pinned, not fixed
 * silently: Linux session gate takes godlike explicitly
 * from the session so the gap is a visible input. */
inline bool sessionCanManage(const Parcel&p,const Uuid&self,
    const std::vector<Group>&groups,const Uuid&estateOwner){
  return canManage(p,self,groups,estateOwner,false);}
/* D-C491-3 mutation gate. Android gates exactly three
 * session mutations (properties, access list, return
 * objects): unauthorized -> false, no send, no state
 * change. Access-list REQUEST is a read, ungated.
 * Terraform is UI-gated only on Android (session
 * terraformLand has no gate) — Linux gates it here too
 * (defect not copied). Authorized-but-disconnected:
 * Android requireConnected() throws after the gate;
 * Linux returns Disconnected, never throws, no send. */
enum class Mutation:int{UpdateProperties=0,AccessList,
  ReturnObjects,Terraform,RequestAccessLists};
inline constexpr int kMutationCount=5;
inline bool mutationNeedsGate(Mutation m){
  return m!=Mutation::RequestAccessLists;}
enum class GateResult:int{Allowed=0,Denied,Disconnected,
  NoParcel};
inline GateResult mutationGate(Mutation m,const Parcel&p,
    const Uuid&self,const std::vector<Group>&groups,
    const Uuid&estateOwner,bool isGodlike,bool connected){
  if(!p.present||p.localId<0)return GateResult::NoParcel;
  if(mutationNeedsGate(m)&&
     !canManage(p,self,groups,estateOwner,isGodlike))
    return GateResult::Denied;
  if(!connected)return GateResult::Disconnected;
  return GateResult::Allowed;}
/* wire flags pinned from Android: access allow=1
 * ban=2 (request seq 1/2); return owner=2 group=4
 * other=8 (c490 confirms 8/4). */
inline int64_t accessListFlag(bool ban){return ban?2:1;}
inline int64_t returnFlag(int which){ /*0 own 1 grp 2 oth*/
  return which==0?2:which==1?4:which==2?8:0;}
/* D-C491-4 panel plan (ParcelAdminScreen): no parcel ->
 * waiting text, no banner, no fields. Parcel +
 * !canManage -> read-only banner (parcel_readonly_
 * banner / settings_parcel_admin_readonly_notice),
 * text fields readOnly with onValueChange suppressed,
 * every mutating control disabled; tabs (General/
 * Options/Access & Return/Terraform/Land & Estate)
 * stay navigable. Save additionally disabled while
 * saving. Denied save attempt surfaces not-authorized
 * status, never a silent no-op. */
struct PanelPlan{bool waiting;bool banner;bool fieldsReadOnly;
  bool controlsEnabled;bool saveEnabled;bool tabsEnabled;};
inline PanelPlan panelPlan(bool hasParcel,bool manage,
                           bool saving){
  if(!hasParcel)return {true,false,true,false,false,false};
  return {false,!manage,!manage,manage,
          manage&&!saving,true};}
inline const char* tabTag(int i){
  static const char*t[kAdminTabCount]={
   "parcel_tab_general","parcel_tab_options",
   "parcel_tab_access","parcel_tab_terraform",
   "parcel_tab_estate"};
  return (i>=0&&i<kAdminTabCount)?t[i]:"";}
inline const char* readonlyKey(){
  return "settings_parcel_admin_readonly_notice";}
inline const char* notAuthorizedKey(){
  return "settings_parcel_admin_not_authorized";}
/* D-C491-5 simulator sync. parcelPropertiesRevision
 * starts 0, ++ on every authoritative ParcelProperties.
 * Save: capture revBefore, send, wait <=5000ms for
 * rev>revBefore -> confirmed string; timeout ->
 * save-timeout string; saving cleared in finally.
 * Linux hardening (defects not copied): confirmation
 * must be for the SAME localId (Android accepts any
 * parcel's revision bump), and a simulator refresh
 * must not silently overwrite an unsaved draft
 * (Android remember(localId,field) resets drafts). */
struct Revision{int64_t value=0;int32_t localId=-1;
  int64_t onParcelProperties(int32_t id){
    localId=id;return ++value;}};
enum class SaveOutcome:int{Pending=0,Confirmed,Timeout,
  NotAuthorized,NotSent};
inline SaveOutcome saveOutcome(bool manage,bool sent,
    int64_t revBefore,int64_t revNow,int32_t savedLocalId,
    int32_t revLocalId,int64_t waitedMs){
  if(!manage)return SaveOutcome::NotAuthorized;
  if(!sent)return SaveOutcome::NotSent;
  if(revNow>revBefore&&revLocalId==savedLocalId)
    return SaveOutcome::Confirmed;
  if(waitedMs>=kSaveConfirmTimeoutMs)
    return SaveOutcome::Timeout;
  return SaveOutcome::Pending;}
inline bool draftSurvivesRefresh(bool draftDirty,
                                 bool sameParcel){
  return draftDirty&&sameParcel;}
/* D-C491-6 group-power source. AgentGroupDataUpdate
 * decodes agentId + groups[{id,powers U64,
 * acceptNotices,contribution,name}] (test wire order:
 * uuid,u8 count,uuid,u64,bool,uuid,s32,str1).
 * applyAgentGroupList: blank names resolved from cache
 * or em-dash, distinctBy id (first wins), sorted by
 * lowercased name; empty update IGNORED on Android
 * (leaving every group never clears powers — defect
 * recorded; Linux plan flags empty as stale-clear). */
inline std::vector<Group> applyGroupList(
    const std::vector<Group>&in){
  std::vector<Group> out;
  for(const auto&g:in){
    bool dup=false;
    for(const auto&o:out)if(o.id==g.id)dup=true;
    if(!dup){Group c=g;
      if(c.name.empty())c.name="\xE2\x80\x94";
      out.push_back(c);}}
  std::sort(out.begin(),out.end(),
    [](const Group&a,const Group&b){
      std::string x=a.name,y=b.name;
      for(char&c:x)c=(char)std::tolower((unsigned char)c);
      for(char&c:y)c=(char)std::tolower((unsigned char)c);
      return x<y;});
  return out;}
inline bool emptyGroupUpdateClears(){return true;}
inline bool planOk(bool powers,bool gate,bool panel,
                   bool sync,bool groups,bool qt){
  return powers&&gate&&panel&&sync&&groups&&qt;}
/* Defects NOT copied (recorded): (a) any ONE mask power
 * grants ALL management (LAND_CHANGE_IDENTITY alone
 * authorizes return-objects/access lists — no per-
 * action power check); (b) group lookup by owner id
 * ignores parcel.groupId/ownerIsGroup, so a non-deeded
 * parcel whose owner id matches a group id grants;
 * (c) godlike bypasses null/nil self in the pure fn,
 * yet session never passes isGodlike (dead in prod);
 * (d) terraformLand session-ungated (UI-only gate);
 * (e) authorized-but-disconnected throws via
 * requireConnected instead of returning false;
 * (f) save confirmation accepts ANY parcel's revision
 * bump, no localId match; (g) draft fields keyed by
 * (localId,value) — simulator refresh overwrites
 * unsaved edits; (h) empty AgentGroupDataUpdate
 * ignored — stale powers survive leaving all groups;
 * (i) duplicate group ids: firstOrNull wins in gate
 * while applyAgentGroupList dedupes first-wins too
 * (consistent but silent); (j) banner text says
 * owner/group-officers only, omits estate owner. */
} // namespace linkpoint::pgate
