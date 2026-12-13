#pragma once
/* Mirror cycle 531 (Linux): Android PR #379 unified shape-editor
 * state, wearable load safety, sex-filtered sliders, hover preview.
 * Contract only: Qt6 dock/dialogs + base linux .so + live grid U-66.
 * D-C531-1..7; defects in origin not copied (see docs/C531). */
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::shapeeditorstate {
inline constexpr int kPr = 379;
inline constexpr const char* kMergeShaShort = "531c9dc7";
inline constexpr int kStandardParamCount = 249;
inline constexpr int kIdxMale = 31;       /* id=80 */
inline constexpr int kMaleParamId = 80;
inline constexpr int kIdxHover = 248;     /* id=11001 */
inline constexpr int kHoverParamId = 11001;
inline constexpr double kHoverMin = -2.0, kHoverMax = 2.0;
inline constexpr std::size_t kMaxReason = 256;
inline constexpr std::size_t kMaxQuery = 128;

inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }

/* D-C531-1: sex derivation + filtering. matchesSex: "male" only for
 * male, "female" only for female, anything else (incl. empty) both. */
inline bool isMaleWeight(double w){ return std::isfinite(w) && w >= 0.5; }
inline bool isMaleAvatar(const std::vector<std::uint8_t>& p){
  /* Wire byte at IDX_MALE over 0..1; short array => female (origin),
   * callers must not treat that as authoritative (hydrated gate). */
  return p.size() > (std::size_t)kIdxMale && p[kIdxMale] >= 128; }
inline std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s; }
inline std::string trim(const std::string& s){
  std::size_t a=0,b=s.size();
  while(a<b && std::isspace((unsigned char)s[a])) a++;
  while(b>a && std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a); }
inline bool matchesSex(const std::string& sex,bool isMale){
  std::string s=lower(trim(sex));
  if(s=="male") return isMale;
  if(s=="female") return !isMale;
  return true; }
inline const char* sexFilterCaptionKey(bool isMale){
  return isMale ? "settings_outfits_appearance_showing_male_sliders"
                : "settings_outfits_appearance_showing_female_sliders"; }

struct SliderSpec{
  int id=0; int paramIndex=-1; std::string label, category, sex;
  int slot=0; /* WearableType ordinal; 0 == Shape in this contract */
};
inline constexpr int kSlotShape = 0;
inline bool matchesAvatarSex(const SliderSpec& s,bool isMale){
  return matchesSex(s.sex,isMale); }
inline std::vector<SliderSpec> filterSlidersForSex(
    const std::vector<SliderSpec>& in,bool isMale){
  std::vector<SliderSpec> out;
  for(auto& s:in) if(matchesAvatarSex(s,isMale)) out.push_back(s);
  return out; }
inline std::vector<SliderSpec> filterSlidersForParams(
    const std::vector<SliderSpec>& in,
    const std::vector<std::uint8_t>& p){
  return filterSlidersForSex(in,isMaleAvatar(p)); }
inline std::vector<SliderSpec> slidersForSlotAndSex(
    const std::vector<SliderSpec>& all,int slot,bool isMale){
  std::vector<SliderSpec> in;
  for(auto& s:all) if(s.slot==slot) in.push_back(s);
  return filterSlidersForSex(in,isMale); }

/* D-C531-2: visible derivation keyed (slot,category,query,isMale).
 * Non-blank query searches label/category case-insensitively across
 * the slot (category ignored); Shape+blank filters category; other
 * slots show all. Slot always in key: no stale Shape list. */
inline std::vector<SliderSpec> visibleSliders(
    const std::vector<SliderSpec>& all,int slot,
    const std::string& selectedCategory,const std::string& query,
    bool isMale){
  auto slotSliders=slidersForSlotAndSex(all,slot,isMale);
  std::string q=lower(trim(query.substr(0,kMaxQuery)));
  std::vector<SliderSpec> out;
  if(!q.empty()){
    for(auto& s:slotSliders)
      if(lower(s.label).find(q)!=std::string::npos ||
         lower(s.category).find(q)!=std::string::npos) out.push_back(s);
  } else if(slot==kSlotShape){
    for(auto& s:slotSliders) if(s.category==selectedCategory) out.push_back(s);
  } else out=slotSliders;
  return out; }
inline std::map<std::string,std::vector<SliderSpec>> grouped(
    const std::vector<SliderSpec>& in){
  std::map<std::string,std::vector<SliderSpec>> out;
  for(auto& s:in) out[s.category].push_back(s);
  return out; }
inline std::map<std::string,std::vector<SliderSpec>> visibleGroupedSliders(
    const std::vector<SliderSpec>& all,int slot,
    const std::string& selectedCategory,const std::string& query,
    bool isMale){
  return grouped(visibleSliders(all,slot,selectedCategory,query,isMale)); }

/* D-C531-3: hover. Byte 127/128 neutral 0; else -2+byte/255*4
 * clamped. Absent index => 0. Preview: edited hover (index or id)
 * or no edited spec recomputes Z, preserving X/Y; any other slider
 * preserves whole previous vector (no clobber). */
inline double hoverHeightZ(const std::vector<std::uint8_t>& p){
  if(p.size()<=(std::size_t)kIdxHover) return 0.0;
  int raw=p[kIdxHover];
  if(raw==127||raw==128) return 0.0;
  return std::clamp(-2.0+(raw/255.0)*4.0,kHoverMin,kHoverMax); }
struct Vec3{ double x=0,y=0,z=0; };
inline Vec3 resolvePreviewHoverHeight(
    const std::optional<SliderSpec>& edited,
    const std::vector<std::uint8_t>& p,Vec3 prev){
  if(edited && edited->paramIndex!=kIdxHover &&
     edited->id!=kHoverParamId) return prev;
  return {prev.x,prev.y,hoverHeightZ(p)}; }
struct PreviewPlan{
  bool apply=false; Vec3 hover; bool authoritative=false;
  bool preserveTextureEntry=true; int appearanceVersion=1,cofVersion=1;
};
/* Hardened: origin pushed empty textureEntry + version defaults 1
 * when no previous appearance; here no self / no previous => no
 * apply, and texture entry is always preserved by caller. */
inline PreviewPlan planShapePreview(bool hasSelf,bool hasPrevious,
    const std::optional<SliderSpec>& edited,
    const std::vector<std::uint8_t>& p,Vec3 prevHover,
    int prevAppearanceVersion,int prevCofVersion,bool authoritative){
  PreviewPlan r;
  if(!hasSelf||!hasPrevious) return r;
  r.apply=true; r.authoritative=authoritative;
  r.hover=resolvePreviewHoverHeight(edited,p,prevHover);
  r.appearanceVersion=std::max(1,prevAppearanceVersion);
  r.cofVersion=std::max(1,prevCofVersion);
  return r; }

/* D-C531-4: wearable load lifecycle. Failed fetch NEVER fabricates
 * a default wearable; in-place Save blocked unless Loaded. */
enum class LoadKind{None,Loading,Loaded,LoadFailed};
struct Wearable{
  std::string name;
  std::map<int,std::uint8_t> overrides; /* paramIndex -> byte */
  std::vector<std::uint8_t> applyTo(std::vector<std::uint8_t> p) const{
    if(p.size()<(std::size_t)kStandardParamCount)
      p.resize(kStandardParamCount,128);
    for(auto& kv:overrides)
      if(kv.first>=0&&kv.first<kStandardParamCount) p[kv.first]=kv.second;
    return p; }
};
struct LoadState{ LoadKind kind=LoadKind::None; std::string reason; };
inline bool canSaveWearableInPlace(LoadKind load,bool slotDirty,
    bool canModify,bool hasCap,bool saving,bool syncActive){
  return load==LoadKind::Loaded && slotDirty && canModify && hasCap &&
         !saving && !syncActive; }
inline bool canSaveAsCopy(LoadKind load,bool hasCap,bool saving){
  /* LoadFailed keeps Save-As-Copy enabled (origin banner contract). */
  return load!=LoadKind::Loading && hasCap && !saving; }

/* D-C531-5: unified editor state shared by studio/sliders/appearance
 * tabs (one model, multi-window). Clean editors hydrate from
 * appearanceRevision; any dirty slot blocks clobber. */
enum class SyncKind{Idle,Uploading,Baking,Succeeded,Failed};
struct EditorState{
  bool hydrated=false, dirty=false, syncPending=false;
  std::vector<std::uint8_t> baseline, params =
      std::vector<std::uint8_t>(kStandardParamCount,128);
  bool hasBaseline=false;
  std::int64_t lastRevision=-1;
  std::map<int,LoadState> loadStates;
  std::map<int,Wearable> saved, draft;
  std::set<int> dirtySlots;
  bool isMale() const { return isMaleAvatar(params); }
  bool hasAnyDirty() const { return dirty||!dirtySlots.empty(); }
  bool canRevert() const {
    return hydrated&&hasBaseline&&params!=baseline; }
  LoadKind loadKind(int slot) const {
    auto it=loadStates.find(slot);
    return it==loadStates.end()?LoadKind::None:it->second.kind; }
  const Wearable* activeWearable(int slot) const {
    auto d=draft.find(slot); if(d!=draft.end()) return &d->second;
    auto s=saved.find(slot); return s==saved.end()?nullptr:&s->second; }
  bool isSlotDirty(int slot) const { return dirtySlots.count(slot)>0; }

  EditorState onAppearanceUpdate(
      const std::optional<std::vector<std::uint8_t>>& incoming,
      std::int64_t revision) const {
    if(!incoming||incoming->empty()) return *this;
    std::vector<std::uint8_t> padded=*incoming;
    if(padded.size()<(std::size_t)kStandardParamCount)
      padded.resize(kStandardParamCount,128);
    EditorState r=*this;
    if(!hydrated){
      r.hydrated=true; r.baseline=padded; r.hasBaseline=true;
      r.params=padded; r.lastRevision=revision; return r; }
    if(!hasAnyDirty()&&revision!=lastRevision){
      r.baseline=padded; r.hasBaseline=true; r.params=padded;
      r.lastRevision=revision; }
    return r; }
  EditorState onSyncStarted() const {
    EditorState r=*this; r.syncPending=true; return r; }
  EditorState onSyncedToGrid() const {
    EditorState r=*this; r.baseline=params; r.hasBaseline=true;
    r.dirty=false; r.dirtySlots.clear(); r.syncPending=false;
    return r; }
  /* Dirty clears only on Succeeded for an in-flight sync; Failed
   * preserves edits; Uploading/Baking keep pending. Hardened: Idle
   * after pending clears pending (origin left it stuck true). */
  EditorState onSyncStateChanged(SyncKind s) const {
    if(s==SyncKind::Succeeded) return syncPending?onSyncedToGrid():*this;
    EditorState r=*this;
    if(s==SyncKind::Failed||s==SyncKind::Idle) r.syncPending=false;
    return r; }
  EditorState onWearableLoading(int slot) const {
    EditorState r=*this; r.loadStates[slot]={LoadKind::Loading,""};
    return r; }
  EditorState onWearableLoaded(int slot,const Wearable& w) const {
    EditorState r=*this;
    auto synced=w.applyTo(hasBaseline?baseline:params);
    r.hydrated=true;
    if(!hasAnyDirty()){ r.baseline=synced; r.hasBaseline=true;
                        r.params=synced; }
    /* Hardened: origin overwrote draft+baseline even when dirty. */
    r.loadStates[slot]={LoadKind::Loaded,""};
    r.saved[slot]=w;
    if(!isSlotDirty(slot)) r.draft[slot]=w;
    return r; }
  EditorState onWearableLoadFailed(int slot,std::string reason="") const {
    EditorState r=*this;
    if(reason.size()>kMaxReason) reason.resize(kMaxReason);
    r.loadStates[slot]={LoadKind::LoadFailed,reason};
    /* Hardened: origin erased saved wearable; keep it for retry /
     * Save-As-Copy. Clean draft drops, dirty draft preserved. */
    if(!isSlotDirty(slot)) r.draft.erase(slot);
    return r; }
  EditorState onWearableEdited(int slot,
      const std::optional<Wearable>& next,
      std::vector<std::uint8_t> nextParams) const {
    EditorState r=*this; r.params=std::move(nextParams);
    r.dirty=true; r.dirtySlots.insert(slot);
    if(next) r.draft[slot]=*next;
    return r; }
  EditorState onWearableSaved(int slot,
      const std::optional<Wearable>& w) const {
    EditorState r=*this; r.dirtySlots.erase(slot);
    r.dirty=!r.dirtySlots.empty();
    /* Hardened: baseline advances only when nothing else dirty
     * (origin baselined other slots' unsaved edits too). */
    if(r.dirtySlots.empty()){ r.baseline=params; r.hasBaseline=true; }
    if(w){ r.loadStates[slot]={LoadKind::Loaded,""};
           r.saved[slot]=*w; r.draft[slot]=*w; }
    return r; }
  EditorState onWearableDiscarded(int slot) const {
    EditorState r=*this;
    /* Restore only this slot's override bytes (saved, else
     * baseline), preserving other slots' edits; origin rebuilt
     * whole params from baseline. */
    auto base=hasBaseline?baseline:params;
    auto it=saved.find(slot);
    if(it!=saved.end()){
      for(auto& kv:it->second.overrides)
        if(kv.first>=0&&kv.first<(int)r.params.size()&&
           kv.first<(int)base.size()) r.params[kv.first]=base[kv.first];
      r.draft[slot]=it->second;
    } else r.draft.erase(slot);
    r.dirtySlots.erase(slot); r.dirty=!r.dirtySlots.empty();
    return r; }
  EditorState restoreSlotSnapshot(int slot,
      const std::optional<Wearable>& prev,
      std::vector<std::uint8_t> prevParams,bool wasDirty) const {
    EditorState r=*this; r.params=std::move(prevParams);
    if(wasDirty) r.dirtySlots.insert(slot); else r.dirtySlots.erase(slot);
    r.dirty=!r.dirtySlots.empty();
    if(prev) r.draft[slot]=*prev; else r.draft.erase(slot);
    return r; }
};

/* D-C531-6: banner / retry presentation keys (i18n catalogue). */
inline const char* loadErrorBannerKey(){ return "appearance_load_error_banner"; }
inline const char* loadRetryKey(){ return "appearance_load_retry_button"; }
inline const char* syncRetryKey(){ return "shape_studio_sync_retry"; }
inline bool showLoadBanner(LoadKind k){ return k==LoadKind::LoadFailed; }
inline bool showSyncProgress(SyncKind s){
  return s==SyncKind::Uploading||s==SyncKind::Baking; }

/* D-C531-7: Linux/Qt6 translation — dockable appearance panel +
 * shape dialog share one EditorState model across windows; QSlider
 * rows keyboard-first (arrows/PgUp/PgDn, focus survives slot switch,
 * search field Ctrl+F), AT-SPI caption = sexFilterCaptionKey,
 * inline banner + Retry button (Enter/Space), Save/Save-As-Copy
 * enablement from canSave*, XDG/QSettings no new keys, Filament
 * Vulkan preview via planShapePreview. No touch/Compose copy. */
} // namespace linkpoint::shapeeditorstate
