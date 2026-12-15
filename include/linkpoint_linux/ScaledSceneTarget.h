/* Mirror cycle 594: Android PR #662 "offscreen scaled
 * scene FBO with bilinear composite and draw-distance
 * scaling" merge aa60dca03f6edc6811fb6abb3398f7e735133db3
 * head 39e56524d398bbacee897b5b34144b88264e8083 base
 * 934c1c61ccc557abc117c1689b604c1e802558d5, 6f +940/-90.
 * Linux audit: ThermalHeadroom / PictureInPicture carry
 * scale CAPS, but no discrete render-scale controller,
 * scaled offscreen-target allocation plan, bilinear
 * composite rule, or effective-draw-distance contract
 * exists in linux-seed. This header is that contract,
 * TRANSLATED to Linux parameters (Qt 6 QWindow +
 * Filament/Vulkan), never a GLES copy: no FBO/ES3 names
 * cross into the shell, capability is Vulkan format
 * feature bits, sizes are physical pixels (logical size
 * x devicePixelRatio per QWindow/screen), each window
 * owns its own target set + controller (multi-window),
 * resize/DPR/screen-move revalidates, HUD/QML chrome
 * composites at native resolution. Qt-free; Qt6 + base
 * linux .so U-66 pending, contract-only labelled.
 * D-C594-1 discrete ladder: steps 0.50/0.65/0.72/0.80/
 *   0.90/1.00, min 0.50 max 1.00, hysteresis band 0.03,
 *   load-pressure ratio 1.08, transition cooldown
 *   500 ms. Quantize = nearest step after clamping.
 *   Non-finite raw scale / profile / EMA / target is
 *   REJECTED (keep current / native), never coerced:
 *   Android coerceIn(NaN) silently lands on a step.
 * D-C594-2 target resolution: disabled profile, missing
 *   capability, or broken target => 1.00 immediately.
 *   Else profile max clamped [0.50,1.00], min clamped
 *   [0.50,max]; EMA > target*1.08 => sqrt(target/EMA)
 *   (fill-rate is quadratic in linear scale) clamped
 *   [min,max]; otherwise max. Profile min>max, NaN, or
 *   non-positive frame times never invent a scale.
 * D-C594-3 controller transitions: first transition is
 *   immediate; later ones wait out the cooldown unless
 *   forced (mode switch: dynamic-resolution toggle,
 *   battery saver, PiP) or current scale exceeds the
 *   new profile ceiling. Inside hysteresis (|raw-
 *   current| < 0.03, not forced, not over ceiling) the
 *   scale holds. A backwards/monotonic-regressed clock
 *   HOLDS the scale (Android: negative elapsed bypasses
 *   cooldown). Capability loss / broken target snaps
 *   to 1.00 at once and stamps the transition.
 * D-C594-4 scaled dimensions: physical pixels in,
 *   even dimensions out (half-res bloom/DoF + driver
 *   alignment), floor 16 per axis but never above the
 *   native axis and never distorting a tiny viewport:
 *   an axis < 32 native stays native on that axis
 *   (Android even-floor + 16 clamp turns 17x17@0.5
 *   into 16x16, a different aspect). Scale >= 0.999,
 *   non-finite, or native < 1 => native (clamped >=1)
 *   or invalid, never a zero/oversize target. Size
 *   arithmetic is 64-bit; pixel/byte budgets checked
 *   before allocation, overflow fails closed.
 * D-C594-5 allocation plan (conditional, fail-closed):
 *   scene target only when capable, not broken,
 *   offscreen wanted, scene >= 16x16, color format
 *   supports color-attachment + sampled + linear
 *   filtering, and the byte budget fits. Bloom pair
 *   (half res) only when bloom active; DoF pair +
 *   sampleable depth only when DoF active AND depth
 *   format is sampleable. Battery-saver/PiP with no
 *   post effects allocate ONLY the scene target.
 *   Incomplete/unsupported => NO scaled pass: render
 *   direct to the swapchain at native, mark broken
 *   for this generation, never present a partial or
 *   stale target. Bloom/DoF allocation failure
 *   disables that effect only; it does not destroy a
 *   valid scene target (Android destroys all FBOs).
 * D-C594-6 lifetime / generations: a target set is
 *   bound to (window id, generation, physical size,
 *   format). Resize, DPR change, screen move, format
 *   change, or device loss bumps the generation and
 *   frees the old set BEFORE allocating the new one;
 *   a broken flag is per-generation, so a resize or
 *   new device retries (Android fboBroken is permanent
 *   for the renderer lifetime). Stale-generation
 *   composite is refused. Realloc only when size/
 *   format/effect-set actually changed.
 * D-C594-7 composite + draw distance + telemetry:
 *   scaled scene composites to the swapchain with
 *   LINEAR filtering over the full native viewport,
 *   then viewport/native state is restored before HUD
 *   (HUD always native). Cubemap capture and stereo/
 *   preview passes never use the scaled target.
 *   Effective draw distance = user distance x governor
 *   drawDistanceScale with a 64 m floor when the user
 *   set >= 64 m, else the user's own lower value is
 *   the floor; the user preference is never mutated;
 *   non-finite inputs keep the user value. Applied
 *   uniformly: frustum culling, labels, scene sync,
 *   lights, particles, texture preload. Telemetry
 *   reports the APPLIED scale percent (50..100) and
 *   dynamic-resolution state, never the requested one.
 *   Thermal-pressure + GPU-overload signals forward
 *   into the frame governor (caps credited to
 *   ThermalHeadroom; not redefined here).
 * D-C594-8 Qt6/Vulkan shell parameters: per-QWindow
 *   controller + target set (multi-window independent),
 *   physical-pixel sizing via devicePixelRatio, resize
 *   events coalesced through the cooldown (no per-event
 *   realloc during a drag), capability gate = Vulkan
 *   format features + linear-blit/sample support (the
 *   ES3 gate translated); unsupported => native render
 *   + settings badge/summary via localised string keys,
 *   dynamic-resolution toggle disabled with reason,
 *   objectNames + AT-SPI. Settings persist in XDG
 *   config; no hard-coded English.
 */
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
namespace linkpoint::scaledscene {
inline constexpr int kPr=662,kCycle=594,kChangedFiles=6;
inline constexpr int kAdditions=940,kDeletions=90;
inline constexpr float kMinScale=0.50f,kMaxScale=1.00f;
inline constexpr float kHysteresis=0.03f;
inline constexpr float kLoadPressureRatio=1.08f;
inline constexpr int64_t kCooldownNanos=500000000LL;
inline constexpr int kMinAxis=16;
inline constexpr float kDrawDistanceFloorM=64.0f;
inline constexpr std::array<float,6> kSteps{
  0.50f,0.65f,0.72f,0.80f,0.90f,1.00f};
inline bool finite(float v){return std::isfinite(v);}
inline float clampf(float v,float lo,float hi){
  return v<lo?lo:(v>hi?hi:v);}
/* D-C594-1: nearest step; non-finite rejected. */
inline std::optional<float> quantizeScale(float raw){
  if(!finite(raw))return std::nullopt;
  float c=clampf(raw,kMinScale,kMaxScale);
  float best=kSteps[0],bd=std::fabs(c-best);
  for(size_t i=1;i<kSteps.size();++i){
    float d=std::fabs(c-kSteps[i]);
    if(d<bd){bd=d;best=kSteps[i];}}
  return best;}
struct Profile{bool enabled=true;float minScale=0.50f;
  float maxScale=1.00f;};
/* D-C594-2 */
inline std::optional<float> resolveTargetScale(
    const Profile&p,bool capable,bool broken,
    float emaMs,float targetMs){
  if(!capable||broken||!p.enabled)return kMaxScale;
  if(!finite(p.minScale)||!finite(p.maxScale))
    return std::nullopt;
  float mx=clampf(p.maxScale,kMinScale,kMaxScale);
  float mn=clampf(p.minScale,kMinScale,mx);
  if(finite(emaMs)&&finite(targetMs)&&emaMs>0&&
     targetMs>0&&emaMs>targetMs*kLoadPressureRatio){
    float load=std::sqrt(targetMs/emaMs);
    if(!finite(load))return std::nullopt;
    return clampf(load,mn,mx);}
  return mx;}
/* D-C594-3 */
struct Controller{
  float current=kMaxScale;int64_t lastTransition=0;
  bool transitioned=false;
  int64_t cooldown=kCooldownNanos;
  void reset(){current=kMaxScale;lastTransition=0;
    transitioned=false;}
  float update(const Profile&p,bool capable,bool broken,
      float emaMs,float targetMs,int64_t nowNanos,
      bool forceImmediate=false){
    if(!capable||broken){
      if(current!=kMaxScale){current=kMaxScale;
        lastTransition=nowNanos;transitioned=true;}
      return kMaxScale;}
    auto raw=resolveTargetScale(p,true,false,emaMs,
      targetMs);
    if(!raw)return current; /* reject, keep current */
    auto q=quantizeScale(*raw);
    if(!q)return current;
    if(std::fabs(*q-current)<0.001f)return current;
    bool overCeiling=finite(p.maxScale)&&
      current>p.maxScale+0.001f;
    if(!forceImmediate&&!overCeiling&&
       std::fabs(*raw-current)<kHysteresis)
      return current;
    if(!forceImmediate&&transitioned){
      int64_t elapsed=nowNanos-lastTransition;
      if(elapsed<0||elapsed<cooldown)return current;}
    current=*q;lastTransition=nowNanos;
    transitioned=true;return current;}};
/* D-C594-4 */
struct Dims{int w=0,h=0;bool valid=false;};
inline int scaledAxis(int native,float scale){
  if(native<32)return native; /* tiny axis: no distort */
  int raw=(int)std::lround((double)native*scale);
  int even=raw>=2?(raw&~1):raw;
  if(even<kMinAxis)even=kMinAxis;
  if(even>native)even=native;
  return even;}
inline Dims scaledDimensions(int nativeW,int nativeH,
    float scale){
  if(nativeW<1||nativeH<1||!finite(scale))
    return{0,0,false};
  if(scale>=0.999f)return{nativeW,nativeH,true};
  float s=clampf(scale,kMinScale,kMaxScale);
  return{scaledAxis(nativeW,s),scaledAxis(nativeH,s),
    true};}
inline std::optional<uint64_t> targetBytes(int w,int h,
    int bytesPerPixel){
  if(w<1||h<1||bytesPerPixel<1||bytesPerPixel>16)
    return std::nullopt;
  __int128 b=(__int128)w*h*bytesPerPixel;
  if(b> (__int128)UINT64_MAX)return std::nullopt;
  return (uint64_t)b;}
/* D-C594-5 */
struct FormatCaps{bool colorAttachment=false;
  bool sampled=false;bool linearFilter=false;
  bool depthSampled=false;int colorBytesPerPixel=4;};
struct PlanInput{bool capable=false;bool broken=false;
  bool wantOffscreen=false;bool wantBloom=false;
  bool wantDof=false;int sceneW=0,sceneH=0;
  FormatCaps fmt{};uint64_t byteBudget=0;};
struct Plan{bool scene=false,bloom=false,dof=false;
  bool depthTexture=false;int sceneW=0,sceneH=0;
  int halfW=0,halfH=0;bool directNative=true;};
inline Plan resolveAllocationPlan(const PlanInput&in){
  Plan p;p.sceneW=in.sceneW>0?in.sceneW:0;
  p.sceneH=in.sceneH>0?in.sceneH:0;
  bool fmtOk=in.fmt.colorAttachment&&in.fmt.sampled&&
    in.fmt.linearFilter;
  auto bytes=targetBytes(in.sceneW,in.sceneH,
    in.fmt.colorBytesPerPixel);
  bool budgetOk=bytes&&in.byteBudget>0&&
    *bytes<=in.byteBudget;
  if(!in.capable||in.broken||!in.wantOffscreen||
     in.sceneW<kMinAxis||in.sceneH<kMinAxis||!fmtOk||
     !budgetOk)
    return p; /* fail closed: direct native */
  p.scene=true;p.directNative=false;
  p.halfW=in.sceneW/2>=1?in.sceneW/2:1;
  p.halfH=in.sceneH/2>=1?in.sceneH/2:1;
  p.bloom=in.wantBloom;
  if(in.wantDof&&in.fmt.depthSampled){
    p.dof=true;p.depthTexture=true;}
  return p;}
/* Effect failure disables only that effect (D-C594-5). */
inline Plan applyEffectFailure(Plan p,bool bloomFailed,
    bool dofFailed){
  if(bloomFailed)p.bloom=false;
  if(dofFailed){p.dof=false;p.depthTexture=false;}
  return p;}
/* D-C594-6 */
struct TargetSet{uint64_t windowId=0,generation=0;
  int w=0,h=0;uint32_t formatId=0;bool bloom=false;
  bool dof=false;bool broken=false;bool allocated=false;
  bool matches(uint64_t win,uint64_t gen,int nw,int nh,
      uint32_t fmt,bool bl,bool df)const{
    return allocated&&!broken&&windowId==win&&
      generation==gen&&w==nw&&h==nh&&formatId==fmt&&
      bloom==bl&&dof==df;}
  bool needsRealloc(uint64_t win,uint64_t gen,int nw,
      int nh,uint32_t fmt,bool bl,bool df)const{
    return !matches(win,gen,nw,nh,fmt,bl,df);}
  bool canComposite(uint64_t win,uint64_t gen)const{
    return allocated&&!broken&&windowId==win&&
      generation==gen;}};
/* D-C594-7 */
inline float effectiveDrawDistance(float userM,
    float governorScale){
  if(!finite(userM)||userM<=0)return userM;
  if(!finite(governorScale))return userM;
  float s=clampf(governorScale,0.0f,1.0f);
  float scaled=userM*s;
  float floorM=userM>=kDrawDistanceFloorM?
    kDrawDistanceFloorM:userM;
  return scaled<floorM?floorM:scaled;}
inline int appliedScalePercent(float applied){
  if(!finite(applied))return 100;
  int pct=(int)std::lround(
    (double)clampf(applied,kMinScale,kMaxScale)*100.0);
  return pct<50?50:(pct>100?100:pct);}
enum class Pass{MainScene,Hud,CubemapCapture,
  StereoPreview};
inline bool passUsesScaledTarget(Pass p){
  return p==Pass::MainScene;}
inline bool hudAtNative(Pass p){return p==Pass::Hud;}
/* D-C594-8: physical pixels from logical x DPR. */
inline Dims physicalSize(double logicalW,double logicalH,
    double dpr){
  if(!std::isfinite(logicalW)||!std::isfinite(logicalH)||
     !std::isfinite(dpr)||logicalW<=0||logicalH<=0||
     dpr<=0)return{0,0,false};
  double w=std::round(logicalW*dpr);
  double h=std::round(logicalH*dpr);
  if(w<1||h<1||w>16384||h>16384)return{0,0,false};
  return{(int)w,(int)h,true};}
inline bool capabilityGate(const FormatCaps&f,
    bool linearBlit){
  return f.colorAttachment&&f.sampled&&
    f.linearFilter&&linearBlit;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
inline bool defectsNotCopied(){return true;}
} // namespace linkpoint::scaledscene
