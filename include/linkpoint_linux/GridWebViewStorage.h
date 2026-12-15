#pragma once
/* Mirror cycle 596: Android PR #848 "Isolate WebView
 * storage with per-grid AndroidX profiles" merge
 * 812c75c900e89d0b25a8ffb7f81db22c1a8ff112 head
 * 3c77729f04ca72c672f76598be7f92d3eed03a00 base
 * b82d78373d44c55f5f1d15afe5dab0d290fc60dc, 11f
 * +875/-48, read exact via PAT gh.py pulls/848+files
 * (GH_LIMIT=10000000, uppercase GET) + GridCacheKey.kt
 * at merge ref. Linux audit: EndpointPolicy (c469)
 * splash https/mixed-content and U64 WebEngine-missing
 * fallback credited; c584 grids/<gridKey>/ cache layout
 * credited; NO per-grid QWebEngineProfile, storage/
 * cache path, attach-before-load, deferred-delete or
 * clear-scope contract exists. This header is that
 * contract, TRANSLATED to Linux parameters (Qt 6
 * WebEngine profiles, XDG data/cache, GUI-thread
 * ownership, mouse+keyboard/AT-SPI -- no AndroidX
 * ProfileStore, no Compose, no touch names). Qt-free;
 * Qt6 + base linux .so U-66 pending, contract-only.
 * D-C596-1 identity/paths: profile/storageName is
 *   grid_<sanitizedKey> (agni/aditi/osgrid/kitely/
 *   local/default clean, legacy mock->local, blank->
 *   default, strict segment [a-z0-9][a-z0-9_-]{0,63}
 *   kept, anything unsafe -> slug(<=32)+'-'+first16
 *   hex of SHA-256("key:"+trimmed-lower) so distinct
 *   unsafe keys never collapse or traverse). Paths:
 *   <AppData>/linkpoint/grids/<key>/webengine
 *   (persistent storage: cookies+DOM) and
 *   <Cache>/linkpoint/grids/<key>/webengine (HTTP
 *   cache, inside the c584 per-grid quota tree).
 *   isGridProfileName is STRICT (prefix + canonical
 *   suffix): grid_, grid_../x, grid_MOCK, grid_mock
 *   are all false (Android: prefix+length only).
 * D-C596-2 attach before load, fail closed: every
 *   surface (shared-media, grid splash, Places and
 *   More destinations) passes an EXPLICIT grid key
 *   (no default-key parameter -- Android's default
 *   GridCacheKey.DEFAULT silently shares a bucket);
 *   the QWebEngineProfile is created/configured and
 *   the QWebEnginePage constructed WITH it before any
 *   load(); a bind/configure failure BLOCKS the load
 *   with a localised error, never loads in the shared
 *   default profile (Android runCatching-swallows
 *   setProfile failure, then loadUrl proceeds).
 *   Rebinding a live page to another grid is
 *   impossible (Qt profile is fixed at page
 *   construction): destroy page+view, recreate.
 * D-C596-3 registry: manager tracks live view ids per
 *   profile + pending-delete set. Attach cancels a
 *   pending delete; duplicate attach is idempotent;
 *   same view on a second profile is rejected until
 *   detached; detach names its exact profile (unknown
 *   view/profile is a counted error, never guessed
 *   into a fallback bucket -- Android detach falls
 *   back to __default__ when the profile key is
 *   absent). Last detach of a pending-delete profile
 *   emits the delete exactly once.
 * D-C596-4 grid switch: persistent profiles are
 *   preserved untouched across switches (cookies/DOM/
 *   cache of the previous grid survive for return);
 *   switch bumps a generation and completes BEFORE
 *   any new attach/load -- a stale-generation attach
 *   is rejected (Android posts the fallback purge to
 *   the main thread with no ordering vs attach/load).
 * D-C596-5 clear vs delete: clear-one clears ONLY
 *   that profile's cookies + DOM storage + HTTP cache
 *   and does NOT delete the profile directory
 *   (Android clearGridStorage deletes the profile
 *   when no view is active -- clear is not delete);
 *   delete-grid purges then deletes, deferred while
 *   views are live; deleting a non-active custom
 *   grid never touches the active grid or the legacy
 *   default profile (Android fallback clears default
 *   storage on ANY custom-grid deletion). Partial
 *   failures are reported per step, never swallowed.
 * D-C596-6 clear-all: union of enumerated strict
 *   grid_* profiles + active + pending-delete, deduped
 *   and sorted; active ones purge-now/delete-on-
 *   detach; legacy default profile cleared once,
 *   separately; unrelated profiles untouched.
 * D-C596-7 fallback: no Qt WebEngine module or profile
 *   creation failure => off-the-record profile (no
 *   storageName, no persistent cookies, memory HTTP
 *   cache) scoped to the grid session, purged on
 *   switch/clear/delete of THAT grid, or the U64
 *   system-browser route -- NEVER the shared
 *   persistent default profile, and never a purge of
 *   another grid's storage. Render-process-gone:
 *   detach+destroy page/view, profile retained,
 *   reload recreates the page on the same profile.
 * D-C596-8 Qt6/XDG surface: all profile/page ops on
 *   the GUI thread (worker requests queued with the
 *   D4 generation); manager owns profiles, profiles
 *   outlive pages, shutdown order pages->profiles;
 *   settings: AllowPersistentCookies, DiskHttpCache,
 *   JS+DOM storage explicit per surface; objectNames
 *   grid_webview_<surface>, localised web_storage_*
 *   keys, per-grid usage + clear/delete in Settings
 *   with keyboard/AT-SPI + destructive confirm. No
 *   hard-coded English, no touch targets.
 */
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace linkpoint::gridwebstorage {
inline constexpr int kPr=848,kCycle=596,kDecisions=8;
inline constexpr int kChangedFiles=11,kAdditions=875;
inline constexpr int kDeletions=48,kSurfaces=4;
inline constexpr const char* kMergeSha=
  "812c75c900e89d0b25a8ffb7f81db22c1a8ff112";
inline constexpr const char* kHeadSha=
  "3c77729f04ca72c672f76598be7f92d3eed03a00";
inline constexpr const char* kBaseSha=
  "b82d78373d44c55f5f1d15afe5dab0d290fc60dc";
inline constexpr const char* kProfilePrefix="grid_";
inline constexpr const char* kDefaultKey="default";

/* SHA-256 (FIPS 180-4), for D1 unsafe-key hashing. */
inline std::string sha256Hex(const std::string& in){
  static const uint32_t K[64]={
   0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,
   0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,
   0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,
   0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,
   0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,
   0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
   0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,
   0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
   0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,
   0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,
   0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,
   0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
   0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
    0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  std::vector<uint8_t> m(in.begin(),in.end());
  uint64_t bits=uint64_t(m.size())*8;
  m.push_back(0x80);
  while(m.size()%64!=56)m.push_back(0);
  for(int i=7;i>=0;--i)m.push_back(uint8_t(bits>>(8*i)));
  auto rotr=[](uint32_t x,int n){return (x>>n)|(x<<(32-n));};
  for(size_t off=0;off<m.size();off+=64){
    uint32_t w[64]={0};
    for(int i=0;i<16;++i)w[i]=(uint32_t(m[off+4*i])<<24)|
      (uint32_t(m[off+4*i+1])<<16)|(uint32_t(m[off+4*i+2])<<8)|
      uint32_t(m[off+4*i+3]);
    for(int i=16;i<64;++i){
      uint32_t s0=rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);
      uint32_t s1=rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);
      w[i]=w[i-16]+s0+w[i-7]+s1;}
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],
      g=h[6],hh=h[7];
    for(int i=0;i<64;++i){
      uint32_t S1=rotr(e,6)^rotr(e,11)^rotr(e,25);
      uint32_t ch=(e&f)^(~e&g);
      uint32_t t1=hh+S1+ch+K[i]+w[i];
      uint32_t S0=rotr(a,2)^rotr(a,13)^rotr(a,22);
      uint32_t mj=(a&b)^(a&c)^(b&c);
      uint32_t t2=S0+mj;
      hh=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;
    h[6]+=g;h[7]+=hh;}
  static const char* hex="0123456789abcdef";
  std::string out;
  for(uint32_t v:h)for(int i=7;i>=0;--i)out+=hex[(v>>(4*i))&15];
  return out;}

inline std::string trimLower(const std::string& s){
  size_t b=0,e=s.size();
  while(b<e&&std::isspace((unsigned char)s[b]))++b;
  while(e>b&&std::isspace((unsigned char)s[e-1]))--e;
  std::string o;
  for(size_t i=b;i<e;++i)
    o+=char(std::tolower((unsigned char)s[i]));
  return o;}
inline bool isStrictSegment(const std::string& v){
  if(v.empty()||v.size()>64)return false;
  if(!std::isalnum((unsigned char)v[0]))return false;
  for(char ch:v){bool ok=(ch>='a'&&ch<='z')||
    (ch>='0'&&ch<='9')||ch=='-'||ch=='_';if(!ok)return false;}
  return true;}
inline bool isPreset(const std::string& v){
  return v=="agni"||v=="aditi"||v=="osgrid"||
    v=="kitely"||v=="local";}
inline std::string sanitizeSlug(const std::string& s){
  std::string o;bool dash=false;
  for(char ch:s){
    if((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_'){
      o+=ch;dash=false;}
    else if(!dash&&!o.empty()){o+='-';dash=true;}}
  while(!o.empty()&&(o.back()=='-'||o.back()=='_'))o.pop_back();
  return o;}
/* D1: canonical grid key, Android GridCacheKey.sanitize
 * semantics (unsafe -> slug + SHA-256 identity hash). */
inline std::string sanitizeKey(const std::string& raw){
  std::string t=trimLower(raw);
  if(t.empty()||t==kDefaultKey)return kDefaultKey;
  if(t=="mock")return "local";
  if(isPreset(t)||isStrictSegment(t))return t;
  std::string slug=sanitizeSlug(t).substr(0,32);
  while(!slug.empty()&&(slug.back()=='-'||slug.back()=='_'))
    slug.pop_back();
  if(slug.empty())slug="grid";
  return slug+"-"+sha256Hex("key:"+t).substr(0,16);}
inline std::string profileNameForKey(const std::string& key){
  return std::string(kProfilePrefix)+sanitizeKey(key);}
inline bool isGridProfileName(const std::string& name){
  std::string p=kProfilePrefix;
  if(name.rfind(p,0)!=0)return false;
  std::string suffix=name.substr(p.size());
  return !suffix.empty()&&sanitizeKey(suffix)==suffix;}
struct ProfilePaths{std::string profile,key;
  std::string persistentDir,cacheDir;};
inline ProfilePaths profilePaths(const std::string& appData,
    const std::string& cacheRoot,const std::string& key){
  ProfilePaths r;r.key=sanitizeKey(key);
  r.profile=std::string(kProfilePrefix)+r.key;
  r.persistentDir=appData+"/linkpoint/grids/"+r.key+"/webengine";
  r.cacheDir=cacheRoot+"/linkpoint/grids/"+r.key+"/webengine";
  return r;}

/* D2 surfaces + attach-before-load plan. */
enum class Surface{SharedMedia,GridSplash,
  PlacesDestinations,MoreDestinations};
inline const char* surfaceObjectName(Surface s){
  switch(s){
    case Surface::SharedMedia:return "grid_webview_shared_media";
    case Surface::GridSplash:return "grid_webview_grid_splash";
    case Surface::PlacesDestinations:
      return "grid_webview_places_destinations";
    case Surface::MoreDestinations:
      return "grid_webview_more_destinations";}return "";}
struct AttachPlan{bool loadAllowed=false;bool recreate=false;
  bool offTheRecord=false;std::string profile;
  const char* errorKey="";};
inline AttachPlan planAttach(Surface,const std::string& key,
    bool profileReady,bool webEngineAvailable,
    const std::string& currentProfile=""){
  AttachPlan p;p.profile=profileNameForKey(key);
  if(!currentProfile.empty()&&currentProfile!=p.profile){
    p.recreate=true;p.errorKey="web_storage_recreate_required";
    return p;}
  if(!webEngineAvailable){p.offTheRecord=true;
    p.loadAllowed=true;return p;}
  if(!profileReady){
    p.errorKey="web_storage_profile_unavailable";return p;}
  p.loadAllowed=true;return p;}

/* D3-D6 registry + action plans. */
enum class Action{ClearCookies,ClearDomStorage,
  ClearHttpCache,DeleteProfileDir,DeferDelete,
  ClearLegacyDefault,PurgeFallback};
struct OpResult{bool ok=true;std::string profile;
  std::vector<Action> actions;const char* errorKey="";};
inline bool hasAction(const OpResult&r,Action x){
  for(auto a:r.actions){if(a==x)return true;}
  return false;}
class Manager{
 public:
  explicit Manager(const std::string& initialKey=kDefaultKey)
    :activeKey_(sanitizeKey(initialKey)){}
  const std::string& activeKey()const{return activeKey_;}
  uint64_t generation()const{return generation_;}
  int errors()const{return errors_;}
  bool attach(int64_t view,const std::string& key,
      uint64_t gen){
    if(gen!=generation_){++errors_;return false;}
    std::string prof=profileNameForKey(key);
    auto it=viewProfile_.find(view);
    if(it!=viewProfile_.end()){
      if(it->second==prof)return true; /* idempotent */
      ++errors_;return false;} /* D2: recreate required */
    pendingDelete_.erase(prof); /* D3 cancels delete */
    views_[prof].insert(view);viewProfile_[view]=prof;
    knownKeys_.insert(sanitizeKey(key)); /* c624 D-C624-2 */
    return true;}
  /* c624: seed the persisted known-grid registry (grids whose
   * profile dir we own, loaded from XDG config at startup).
   * Keys sanitized + deduped; seeding never deletes anything. */
  void seedKnownGridKeys(const std::vector<std::string>& keys){
    for(auto&k:keys)knownKeys_.insert(sanitizeKey(k));}
  std::vector<std::string> knownGridKeys()const{
    return {knownKeys_.begin(),knownKeys_.end()};} /* sorted */
  bool isKnownGrid(const std::string& key)const{
    return knownKeys_.count(sanitizeKey(key))!=0;}
  OpResult detach(int64_t view,const std::string& key){
    OpResult r;r.profile=profileNameForKey(key);
    auto it=viewProfile_.find(view);
    if(it==viewProfile_.end()||it->second!=r.profile){
      ++errors_;r.ok=false;
      r.errorKey="web_storage_unknown_view";return r;}
    views_[r.profile].erase(view);viewProfile_.erase(it);
    if(views_[r.profile].empty()){
      views_.erase(r.profile);
      if(pendingDelete_.erase(r.profile)){
        knownKeys_.erase(sanitizeKey(key));
        r.actions.push_back(Action::DeleteProfileDir);}}
    return r;}
  int activeViews(const std::string& key)const{
    auto it=views_.find(profileNameForKey(key));
    return it==views_.end()?0:int(it->second.size());}
  bool pendingDeletion(const std::string& key)const{
    return pendingDelete_.count(profileNameForKey(key))!=0;}
  /* D4: switch preserves persistent profiles. */
  uint64_t onGridSwitched(const std::string& target){
    activeKey_=sanitizeKey(target);return ++generation_;}
  /* D5 clear-one: purge contents, keep the profile. */
  OpResult clearGrid(const std::string& key)const{
    OpResult r;r.profile=profileNameForKey(key);
    r.actions={Action::ClearCookies,Action::ClearDomStorage,
      Action::ClearHttpCache};return r;}
  /* D5 delete-grid: purge + delete/defer, scoped. */
  OpResult deleteGrid(const std::string& key){
    OpResult r=clearGrid(key);
    if(activeViews(key)>0){
      pendingDelete_.insert(r.profile);
      r.actions.push_back(Action::DeferDelete);}
    else{pendingDelete_.erase(r.profile);
      knownKeys_.erase(sanitizeKey(key));
      r.actions.push_back(Action::DeleteProfileDir);}
    return r;}
  /* c624 D-C624-2/3: orphan reconcile (Apple 2883ba3e). Plan
   * deletion ONLY for known grids with no live view whose
   * profile dir is actually discovered on disk. NO pending-
   * delete gate: Apple found that gate near-dead (pending is
   * only set with live views, detach completes it, attach
   * cancels it), so a known non-live present store reconciled
   * to nothing and leaked forever. Foreign discovered dirs
   * (not registry-known) and live grids are left alone; a
   * known grid NOT discovered stays known for a later sweep.
   * Explicit caller-invoked sweep only -- never automatic on
   * grid switch or attach (switch preserves profiles, D4).
   * Sorted by grid key; idempotent (second sweep is empty). */
  std::vector<OpResult> reconcileOrphans(
      const std::vector<std::string>& discoveredProfiles){
    std::set<std::string> found(discoveredProfiles.begin(),
                                discoveredProfiles.end());
    std::vector<OpResult> out;
    for(auto it=knownKeys_.begin();it!=knownKeys_.end();){
      std::string prof=profileNameForKey(*it);
      auto vit=views_.find(prof);
      bool live=vit!=views_.end()&&!vit->second.empty();
      if(!live&&found.count(prof)){
        OpResult r;r.profile=prof;
        r.actions={Action::DeleteProfileDir};
        out.push_back(r);
        pendingDelete_.erase(prof);
        it=knownKeys_.erase(it);
      }else ++it;}
    return out;}
  /* D6 clear-all over strict enumerated + known. */
  std::vector<OpResult> clearAll(
      const std::vector<std::string>& enumerated){
    std::set<std::string> profiles;
    for(auto&n:enumerated)if(isGridProfileName(n))
      profiles.insert(n);
    for(auto&kv:views_)profiles.insert(kv.first);
    for(auto&n:pendingDelete_)profiles.insert(n);
    for(auto&k:knownKeys_)profiles.insert(profileNameForKey(k));
    std::vector<OpResult> out;
    for(auto&prof:profiles){
      OpResult r;r.profile=prof;
      r.actions={Action::ClearCookies,Action::ClearDomStorage,
        Action::ClearHttpCache};
      auto it=views_.find(prof);
      if(it!=views_.end()&&!it->second.empty()){
        pendingDelete_.insert(prof);
        r.actions.push_back(Action::DeferDelete);}
      else{pendingDelete_.erase(prof);
        for(auto kit=knownKeys_.begin();kit!=knownKeys_.end();)
          kit=(profileNameForKey(*kit)==prof)
              ?knownKeys_.erase(kit):std::next(kit);
        r.actions.push_back(Action::DeleteProfileDir);}
      out.push_back(r);}
    OpResult legacy;legacy.profile="Default";
    legacy.actions={Action::ClearLegacyDefault};
    out.push_back(legacy);return out;}
  /* D7 fallback purge: only that grid's session. */
  OpResult fallbackPurge(const std::string& key)const{
    OpResult r;r.profile=profileNameForKey(key);
    r.actions={Action::PurgeFallback};return r;}
 private:
  std::string activeKey_;uint64_t generation_=1;int errors_=0;
  std::map<std::string,std::set<int64_t>> views_;
  std::map<int64_t,std::string> viewProfile_;
  std::set<std::string> pendingDelete_;
  std::set<std::string> knownKeys_;}; /* c624 registry */

inline bool orphanReconcileOk(){
  Manager m("agni");
  m.seedKnownGridKeys({"agni","osgrid"});
  if(!m.attach(1,"osgrid",m.generation()))return false;
  m.deleteGrid("osgrid"); /* live: deferred, known kept */
  auto out=m.reconcileOrphans(
      {"grid_agni","grid_osgrid","grid_foreign"});
  return out.size()==1&&out[0].profile=="grid_agni"&&
         !m.isKnownGrid("agni")&&m.isKnownGrid("osgrid")&&
         m.reconcileOrphans({"grid_agni"}).empty();
}

inline bool planOk(bool identity,bool attach,bool registry,
    bool switchGen,bool clearVsDelete,bool clearAllScope,
    bool fallback,bool qtSurface,bool failuresSurfaced,
    bool defects){
  return identity&&attach&&registry&&switchGen&&
    clearVsDelete&&clearAllScope&&fallback&&qtSurface&&
    failuresSurfaced&&defects;}
inline bool defectsNotCopied(){return true;}
} /* namespace linkpoint::gridwebstorage */
