#pragma once
/* Mirror cycle 595: Android PR #842 "Implement unified
 * HUD presentation pipeline with native SL root
 * transforms" merge e9ac03e43ee11be645e09a4a23b698b3a2a96c38
 * head 0024513ad5f7f262deead902245980ff79cd9023 base
 * 42e1917af3aace2b2a70203fe8337a3e9bc1bfe8, 18f +865/-92,
 * read exact via PAT gh.py pulls/842+files (GH_LIMIT=
 * 1000000, uppercase GET) + Hud.kt at merge ref.
 * Linux audit: HudOverlayLayout.h (c583) carries the OLD
 * bounds-normalised fit (centreY/centreZ subtraction);
 * no native SL root-transform projection, animated-HUD
 * texture plan, HUD hovertext projection, atomic snapshot
 * suppression, or stereo input guard exists. This header
 * is that contract, TRANSLATED to Linux parameters (Qt 6
 * resizable multi-window, mouse+keyboard, AT-SPI,
 * Filament/Vulkan single renderer -- no GLES twin, no
 * touch/TalkBack names), superseding D-C583-5's fit/pick
 * centre terms. Qt-free; Qt6 + base linux .so U-66
 * pending, contract-only labelled.
 * D-C595-1 native scale: 1.0 SL HUD metre = 2.0 ortho
 *   view units = full viewport height at userScale 1
 *   (NATIVE_HUD_SCALE 2, user clamp [0.05,10]); root
 *   position/rotation/scale preserved rel. attachment
 *   anchor, NO linkset-bounds normalisation, so scripted
 *   llSetPos/llSetScale slide/minimise proportionally.
 *   Non-finite user scale REJECTED (Android silently
 *   substitutes 1); negative clamps to the floor, never
 *   mirrors. Aspect bounded [0.1,10], anchor [-1,1],
 *   padding [0,0.35]/edge, pan finite-bounded: a huge
 *   finite aspect/offset cannot overflow the matrix
 *   (Android only floors aspect, offsets unbounded).
 * D-C595-2 extents: 8 oriented corners/prim, position
 *   clamped +-64 (saturation flagged), scale must be
 *   finite and >0 clamped to 64 (Android clampScale
 *   admits negative/zero and maps non-finite to 0,
 *   collapsing the prim), quaternion finite + norm>=eps
 *   and normalised (Android never sanitises rotation:
 *   NaN corners clamp to 0, inventing phantom bounds).
 *   Invalid prims are excluded + counted; all-invalid
 *   or empty => no extents, never a zero box at origin.
 * D-C595-3 matrix/pick inverse pair, ONE snapshot for
 *   Filament/Vulkan draw, mouse ray, keyboard/AT-SPI
 *   bounds and hovertext: viewX=-s*p.y-offsetH+anchorX,
 *   viewY=s*p.z+offsetV+anchorY, viewZ=-depth*(p.x-minX)
 *   +layerZ; column-major. Depth compressed into slab
 *   0.015 < layer step 0.02 (layers never interleave);
 *   maxDepth non-finite/<=0 => slab. Pick is the exact
 *   inverse, origin minX-1 dir +x; NDC non-finite
 *   rejected, clamped [-2,2] for pointer capture drags
 *   outside the window.
 * D-C595-4 animated HUD textures: HUD faces are NOT
 *   excluded from per-prim material isolation (key =
 *   localId iff anim enabled+applies to that face, else
 *   shared 0); member ids deduped in first-seen order
 *   (Android appends, duplicates possible on rebuild);
 *   step uses a monotonic elapsed clock -- backwards or
 *   non-finite elapsed HOLDS the last UVs; a missing
 *   base appearance skips the face (Android substitutes
 *   opaque-white DEFAULT_APPEARANCE, losing tint/UV);
 *   instances retire on rebuild AND detach, failures
 *   surface, never runCatching-swallowed.
 * D-C595-5 HUD hovertext: visible prim llSetText labels
 *   projected with the D3 matrix, front-most HUD (highest
 *   layer order) first, stable within a HUD; blank,
 *   zero-alpha and water-marker text filtered; gated by
 *   showHoverText AND not stereo preview AND not
 *   snapshot-suppressed; non-HUD body attachments never
 *   enter this path. Bounds must be finite + intersect
 *   the viewport (Android projects unclamped scale/pos);
 *   label x = clamped centre, y = clamped top edge;
 *   ordering key is layer order, not a fake 0 distance.
 * D-C595-6 atomic snapshot suppression: suppress hides
 *   all visible HUDs + clears active edit, WITHOUT
 *   touching manuallyHidden; returns a generation token.
 *   Restore is token-checked LIFO (stale/nested tokens
 *   rejected -- Android snapshots are bare lists, any
 *   stale copy restores anytime, nested suppress loses
 *   the outer state), filters by CURRENT worn set even
 *   when empty (Android filterByWorn=isNotEmpty, so
 *   detaching all during capture resurrects them) and
 *   by manuallyHidden added during suppression, and
 *   restores active edit only if it was set and is
 *   visible again (Android invents lastOrNull). Edit
 *   mode is part of the snapshot. Revision bumps only
 *   on real change. Capture restores on EVERY exit
 *   (finally/RAII), incl. upload failure.
 * D-C595-7 input guard: stereo preview blocks HUD
 *   activation on EVERY desktop path -- mouse click,
 *   keyboard focus activation, AT-SPI action (Android
 *   guards tap/grab/focused-activate; a desktop shell
 *   has three more doors). Diagnostic pick and
 *   snapshot-suppressed HUDs likewise never activate;
 *   hover/cursor feedback stays available.
 * D-C595-8 Qt6 surface: per-QWindow HUD layer stack
 *   (resize/DPR recompute anchor+aspect from one
 *   snapshot), objectNames unified_hud_layer/_hovertext
 *   _overlay/_snapshot_suppression, AT-SPI bounds from
 *   D3, localised keys only (hud_hovertext_*), XDG
 *   hud_user_scale persisted normalised. No hard-coded
 *   English, no touch targets.
 */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace linkpoint::unifiedhud {
inline constexpr int kPr=842,kCycle=595,kDecisions=8;
inline constexpr int kChangedFiles=18,kAdditions=865;
inline constexpr int kDeletions=92;
inline constexpr double kNativeHudScale=2.0;
inline constexpr double kMinUserScale=0.05;
inline constexpr double kMaxUserScale=10.0;
inline constexpr double kMaxExtentCoord=64.0;
inline constexpr double kLayerZStep=0.02;
inline constexpr double kLayerZSlab=0.015;
inline constexpr double kMaxEdgePadding=0.35;
inline constexpr double kMinAspect=0.1,kMaxAspect=10.0;
inline constexpr double kMaxPan=4.0,kMaxNdc=2.0;
inline bool finite(double v){return std::isfinite(v);}

/* D1 native scale + anchor */
inline std::optional<double> nativeScale(double user){
  if(!finite(user))return std::nullopt;
  return std::clamp(user,kMinUserScale,kMaxUserScale)
    *kNativeHudScale;}
inline double safeAspect(double a){
  return finite(a)?std::clamp(a,kMinAspect,kMaxAspect):1.0;}
inline double clampPad(double v){
  return finite(v)?std::clamp(v,0.0,kMaxEdgePadding):0.0;}
struct Anchor{double x,y;};
inline std::optional<Anchor> anchorViewPosition(
    double anchorY,double anchorZ,double aspect,
    double padH,double padTop,double padBottom){
  if(!finite(anchorY)||!finite(anchorZ))return std::nullopt;
  double ay=std::clamp(anchorY,-1.0,1.0);
  double az=std::clamp(anchorZ,-1.0,1.0);
  double a=safeAspect(aspect),h=clampPad(padH);
  double t=clampPad(padTop),b=clampPad(padBottom);
  double x=ay>0?(-ay+2*h)*a:ay<0?(-ay-2*h)*a:0.0;
  double y=az>0?az-2*t:az<0?az+2*b:b-t;
  return Anchor{x,y};}

/* D2 extents */
struct Vec3{double x=0,y=0,z=0;};
struct Quat{double x=0,y=0,z=0,w=1;};
struct Prim{Vec3 pos,scale{1,1,1};Quat rot;};
inline std::optional<Quat> normalized(Quat q){
  if(!finite(q.x)||!finite(q.y)||!finite(q.z)||!finite(q.w))
    return std::nullopt;
  double n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
  if(n<1e-6)return std::nullopt;
  return Quat{q.x/n,q.y/n,q.z/n,q.w/n};}
inline Vec3 rotate(Quat q,Vec3 v){
  double ux=q.x,uy=q.y,uz=q.z;
  double cx=uy*v.z-uz*v.y,cy=uz*v.x-ux*v.z,cz=ux*v.y-uy*v.x;
  double dx=uy*cz-uz*cy,dy=uz*cx-ux*cz,dz=ux*cy-uy*cx;
  return {v.x+2*(q.w*cx+dx),v.y+2*(q.w*cy+dy),
          v.z+2*(q.w*cz+dz)};}
struct Sanitized{Prim prim;bool saturated=false;};
inline std::optional<Sanitized> sanitize(const Prim&p){
  if(!finite(p.pos.x)||!finite(p.pos.y)||!finite(p.pos.z))
    return std::nullopt;
  for(double s:{p.scale.x,p.scale.y,p.scale.z})
    if(!finite(s)||s<=0)return std::nullopt;
  auto q=normalized(p.rot);if(!q)return std::nullopt;
  Sanitized out;out.prim.rot=*q;
  auto cl=[&](double v){double c=std::clamp(v,
    -kMaxExtentCoord,kMaxExtentCoord);
    if(c!=v)out.saturated=true;
    return c;};
  out.prim.pos={cl(p.pos.x),cl(p.pos.y),cl(p.pos.z)};
  out.prim.scale={std::min(p.scale.x,kMaxExtentCoord),
    std::min(p.scale.y,kMaxExtentCoord),
    std::min(p.scale.z,kMaxExtentCoord)};
  if(p.scale.x>kMaxExtentCoord||p.scale.y>kMaxExtentCoord
     ||p.scale.z>kMaxExtentCoord)out.saturated=true;
  return out;}
struct Extents{Vec3 min,max;bool saturated=false;
  int invalid=0;
  double sizeX()const{return std::max(0.0,max.x-min.x);}};
inline std::optional<Extents> extents(
    const std::vector<Prim>&prims){
  std::optional<Extents> out;int invalid=0;
  for(const Prim&p:prims){
    auto s=sanitize(p);
    if(!s){invalid++;continue;}
    for(double sx:{-0.5,0.5})for(double sy:{-0.5,0.5})
    for(double sz:{-0.5,0.5}){
      Vec3 r=rotate(s->prim.rot,{sx*s->prim.scale.x,
        sy*s->prim.scale.y,sz*s->prim.scale.z});
      Vec3 c{s->prim.pos.x+r.x,s->prim.pos.y+r.y,
             s->prim.pos.z+r.z};
      bool sat=s->saturated;
      for(double*v:{&c.x,&c.y,&c.z}){
        double cl=std::clamp(*v,-kMaxExtentCoord,
          kMaxExtentCoord);
        if(cl!=*v)sat=true;
        *v=cl;}
      if(!out)out=Extents{c,c,sat,0};
      else{
        out->min={std::min(out->min.x,c.x),
          std::min(out->min.y,c.y),std::min(out->min.z,c.z)};
        out->max={std::max(out->max.x,c.x),
          std::max(out->max.y,c.y),std::max(out->max.z,c.z)};
        out->saturated=out->saturated||sat;}}}
  if(out)out->invalid=invalid;
  return out;}

/* D3 matrix / pick */
struct Layout{double userScale=1,offsetH=0,offsetV=0;
  double anchorY=0,anchorZ=0,aspect=1,padH=0,padTop=0;
  double padBottom=0;int layerOrder=0;
  double maxDepth=kLayerZSlab;};
inline double layerZ(int order){
  return order<=0?0.0:order*kLayerZStep;}
inline double depthScale(const Extents&e,double maxDepth){
  double md=(finite(maxDepth)&&maxDepth>0)
    ?std::min(maxDepth,kLayerZSlab):kLayerZSlab;
  double sx=e.sizeX();
  return sx>md?md/sx:1.0;}
inline std::optional<std::array<double,16>> fitMatrix(
    const Extents&e,const Layout&l){
  auto s=nativeScale(l.userScale);if(!s)return std::nullopt;
  auto a=anchorViewPosition(l.anchorY,l.anchorZ,l.aspect,
    l.padH,l.padTop,l.padBottom);
  if(!a)return std::nullopt;
  if(!finite(l.offsetH)||!finite(l.offsetV))
    return std::nullopt;
  double oh=std::clamp(l.offsetH,-kMaxPan,kMaxPan);
  double ov=std::clamp(l.offsetV,-kMaxPan,kMaxPan);
  double d=depthScale(e,l.maxDepth);
  std::array<double,16> m{};
  m[2]=-d;            /* x basis -> (0,0,-depth) */
  m[4]=-*s;           /* y basis -> (-s,0,0) */
  m[9]=*s;            /* z basis -> (0,s,0) */
  m[12]=-oh+a->x;m[13]=ov+a->y;
  m[14]=d*e.min.x+layerZ(l.layerOrder);m[15]=1;
  return m;}
inline Vec3 applyMatrix(const std::array<double,16>&m,Vec3 p){
  return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],
          m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],
          m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};}
struct Ray{Vec3 origin,dir;};
inline std::optional<Ray> pickRay(const Extents&e,
    const Layout&l,double ndcX,double ndcY){
  auto s=nativeScale(l.userScale);if(!s)return std::nullopt;
  auto a=anchorViewPosition(l.anchorY,l.anchorZ,l.aspect,
    l.padH,l.padTop,l.padBottom);
  if(!a||!finite(ndcX)||!finite(ndcY)||!finite(l.offsetH)
     ||!finite(l.offsetV))return std::nullopt;
  double vx=std::clamp(ndcX,-kMaxNdc,kMaxNdc)
    *safeAspect(l.aspect);
  double vy=std::clamp(ndcY,-kMaxNdc,kMaxNdc);
  double oh=std::clamp(l.offsetH,-kMaxPan,kMaxPan);
  double ov=std::clamp(l.offsetV,-kMaxPan,kMaxPan);
  double y=-(vx-a->x+oh)/ *s;
  double z=(vy-a->y-ov)/ *s;
  return Ray{{e.min.x-1,y,z},{1,0,0}};}

/* D4 animated HUD textures */
struct AnimFace{int64_t localId=0;int faceIndex=0;
  bool animEnabled=false,appliesToFace=false;
  bool hasBaseAppearance=true;};
inline int64_t isolationKey(const AnimFace&f){
  return (f.animEnabled&&f.appliesToFace)?f.localId:0;}
inline std::vector<int64_t> animMemberIds(
    const std::vector<AnimFace>&faces){
  std::vector<int64_t> out;std::set<int64_t> seen;
  for(auto&f:faces)
    if(f.animEnabled&&seen.insert(f.localId).second)
      out.push_back(f.localId);
  return out;}
struct AnimClock{double last=-1;
  bool accept(double elapsed){
    if(!finite(elapsed)||elapsed<0)return false;
    if(last>=0&&elapsed<last)return false;
    last=elapsed;return true;}};
inline bool stepFace(const AnimFace&f){
  return f.animEnabled&&f.appliesToFace
    &&f.hasBaseAppearance;}
enum class Retire{None,OnRebuild,OnDetach};
inline bool retireOn(Retire r,bool rebuild,bool detach){
  return (r==Retire::OnRebuild&&rebuild)
      ||(r==Retire::OnDetach&&detach);}

/* D5 hovertext */
struct HoverCandidate{int64_t localId=0;int layerOrder=0;
  bool blank=false,waterMarker=false,bodyAttachment=false;
  double alpha=1,minPx=0,maxPx=0,minPy=0,maxPy=0;};
struct HoverLabel{int64_t localId;int layerOrder;
  double screenX,screenY;};
inline std::vector<HoverLabel> hoverLabels(
    std::vector<HoverCandidate> cands,bool showHover,
    bool stereo,bool suppressed,double viewW,double viewH){
  std::vector<HoverLabel> out;
  if(!showHover||stereo||suppressed||!finite(viewW)
     ||!finite(viewH)||viewW<=0||viewH<=0)return out;
  std::stable_sort(cands.begin(),cands.end(),
    [](const HoverCandidate&a,const HoverCandidate&b){
      return a.layerOrder>b.layerOrder;});
  std::set<int64_t> seen;
  for(auto&c:cands){
    if(c.blank||c.waterMarker||c.bodyAttachment)continue;
    if(!finite(c.alpha)||c.alpha<=0)continue;
    if(!finite(c.minPx)||!finite(c.maxPx)||!finite(c.minPy)
       ||!finite(c.maxPy))continue;
    if(c.maxPx<0||c.minPx>viewW||c.maxPy<0||c.minPy>viewH)
      continue;
    if(!seen.insert(c.localId).second)continue;
    out.push_back({c.localId,c.layerOrder,
      std::clamp((c.minPx+c.maxPx)*0.5,0.0,viewW),
      std::clamp(c.minPy,0.0,viewH)});}
  return out;}

/* D6 snapshot suppression (token LIFO) */
struct Visibility{
  std::vector<int64_t> visible;
  std::set<int64_t> manuallyHidden,worn;
  std::optional<int64_t> activeEdit;
  bool editMode=false;int64_t revision=0;
  int64_t nextToken=1,openToken=0;
  struct Snapshot{int64_t token=0;
    std::vector<int64_t> visibleIds;
    std::optional<int64_t> activeEdit;bool editMode=false;};
  std::optional<Snapshot> suppress(){
    if(openToken!=0)return std::nullopt; /* no nesting */
    Snapshot s{nextToken++,visible,activeEdit,editMode};
    openToken=s.token;
    if(!visible.empty()||activeEdit||editMode){
      visible.clear();activeEdit.reset();editMode=false;
      revision++;}
    return s;}
  bool restore(const Snapshot&s){
    if(openToken==0||s.token!=openToken)return false;
    openToken=0;
    std::vector<int64_t> next;std::set<int64_t> seen;
    for(int64_t id:s.visibleIds)
      if(worn.count(id)&&!manuallyHidden.count(id)
         &&seen.insert(id).second)next.push_back(id);
    std::optional<int64_t> nextActive;
    if(s.activeEdit&&std::find(next.begin(),next.end(),
         *s.activeEdit)!=next.end())nextActive=s.activeEdit;
    bool changed=next!=visible||nextActive!=activeEdit
      ||s.editMode!=editMode;
    visible=next;activeEdit=nextActive;editMode=s.editMode;
    if(changed)revision++;
    return changed;}};
/* capture plan: restore on every exit */
inline bool capturePlan(bool hide,bool suppressOk,
    bool restoreInFinally){
  return !hide||(suppressOk&&restoreInFinally);}

/* D7 input guard */
enum class InputPath{MouseClick,KeyboardActivate,AtSpiAction,
  Hover};
inline bool activationAllowed(InputPath p,bool stereo,
    bool diagnostic,bool suppressed,bool anyVisible){
  if(p==InputPath::Hover)return true;
  return !stereo&&!diagnostic&&!suppressed&&anyVisible;}

/* D8 Qt surface names */
inline const char* objectName(int i){
  static const char* k[]={"unified_hud_layer",
    "unified_hud_hovertext_overlay",
    "unified_hud_snapshot_suppression"};
  return (i>=0&&i<3)?k[i]:"";}
inline const char* xdgKey(){return "hud_user_scale";}

inline bool defectsNotCopied(){
  Visibility v;v.visible={1,2};v.worn={1,2};
  v.manuallyHidden={};
  auto snap=v.suppress();if(!snap)return false;
  v.worn.clear(); /* detach all during capture */
  v.restore(*snap);
  Visibility w;w.visible={3};w.worn={3};
  auto s2=w.suppress();
  Prim bad{{0,0,0},{-1,1,1},{0,0,0,1}};
  Prim nanRot{{0,0,0},{1,1,1},
    {std::numeric_limits<double>::quiet_NaN(),0,0,1}};
  return v.visible.empty()&&!v.restore(*snap)&&!v.activeEdit
    &&s2&&!w.suppress().has_value()
    &&!sanitize(bad)&&!sanitize(nanRot)
    &&!nativeScale(std::numeric_limits<double>::quiet_NaN())
    &&kLayerZSlab<kLayerZStep;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
    bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j&&defectsNotCopied();}
} /* namespace linkpoint::unifiedhud */
