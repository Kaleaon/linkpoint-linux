#pragma once
/* Mirror cycle 583: Android 764e98e0 "feat(viewer): add
 * HUD overlay layout settings and padding configuration".
 * Qt-free exact contract, Linux desktop (C++ + Qt6,
 * mouse+keyboard, resizable multi-window, XDG config).
 * Range 906752ac..764e98e0 ahead 9 (PR #615 PlanetRenderer
 * perf, PR #637 teardown hardening, tip direct feat);
 * tip 764e98e0dbb5ac7a6b9874a4cdd124138e926502, parent
 * c2e179b2e4fe8f541df4f9c7e96d1c561be5dc0a, 40 files
 * +3734/-282, read exact via PAT gh.py (GH_LIMIT=10000000,
 * uppercase). Bounded chunk = the titled HUD overlay
 * layout/padding surface only; the BoM-layer, StreamPlayer
 * and VoiceApm parts of that dump, and PR #615/#637, are
 * queued separately, not mirrored here. Not shipped:
 * latest release v2.0.0.574 predates the tip. Qt6 wiring +
 * base linux .so U-66 pending, contract-only, labelled.
 *
 * D-C583-1 presets (exact): none 0/0/0, compact
 * .04/.06/.08, comfortable .08/.12/.16, safe_inset
 * .14/.18/.22 (horizontal/top/bottom). fromKey is
 * case-insensitive; Linux also trims (Android does not --
 * defect not copied); unknown/empty -> no preset.
 * D-C583-2 settings: globalScale default 1, clamp
 * [.50,1.75]; paddings default 0, clamp [0,.30] (the
 * settings cap; renderer cap .35 in D5); non-finite ->
 * default per field. isDefault uses abs() on every field
 * (Android's bare "< eps" calls negative padding default
 * -- defect not copied). Percents = round(normalized*100).
 * D-C583-3 matchingPreset: all three paddings within
 * .006 of a preset (scale ignored, as Android); else
 * custom (null + Custom badge). withPreset replaces only
 * paddings, preserves scale. Reset = all defaults.
 * D-C583-4 anchorViewPosition(anchorY,anchorZ,aspect,
 * padH,padTop,padBottom): padding clamped [0,.35],
 * non-finite -> 0; x: anchorY>0 -> (-anchorY+2*padH)*aspect,
 * anchorY<0 -> (-anchorY-2*padH)*aspect, 0 -> 0;
 * y: anchorZ>0 -> anchorZ-2*padTop, anchorZ<0 ->
 * anchorZ+2*padBottom, 0 -> padBottom-padTop (centred
 * HUDs re-centre between unequal top/bottom padding).
 * Zero padding reduces to (-anchorY*aspect, anchorZ).
 * Aspect: finite values floor at .1; non-finite -> 1
 * (Android coerceAtLeast propagates NaN -- not copied).
 * D-C583-5 fit/pick share the padded anchor: fit viewX =
 * -s*(p.y-centreY)-offsetH+anchorViewX, viewY =
 * s*(p.z-centreZ)+offsetV+anchorViewY; pick is its exact
 * inverse (ray origin y/z, dir +x). Same padding triple
 * must reach Filament/Vulkan draw, ray picking and the
 * AT-SPI bounds -- one snapshot, never three reads.
 * D-C583-6 effective scale: per-HUD raw * global, clamped
 * [.25,2.5] (MultiHudState defaults); setGlobalLayout
 * clamps scale to that range, padding to [0,.35],
 * non-finite scale -> 1, padding -> 0, and reports
 * changed only on a real difference (no re-layout churn).
 * D-C583-7 2D cockpit insets: extra inset = round(pad*80)
 * logical px, 0..24 at the .30 settings cap, added to
 * the existing 8/12px gutters (never replacing them);
 * safe-rect guide inset = max(minInset, dim*pad) clamped
 * to half the dimension (Android can invert the rect on
 * tiny windows -- defect not copied).
 * D-C583-8 Qt6 controls: QSlider scale .50..1.75 in 24
 * steps of .05, padding sliders 0..30% in 14 steps of
 * .02; preset radio chips + Custom badge; Reset button;
 * live preview with AT-SPI description carrying the four
 * percents; objectNames <prefix>_controls/_preview/
 * _global_scale_slider/_padding_{horizontal,top,bottom}_
 * slider/_preset_<key>/_padding_custom_badge/_reset_button;
 * shared by QuickPrefs dock and Settings panel (one
 * state, two surfaces). Persisted XDG keys exactly
 * hud_global_scale, hud_padding_horizontal, hud_padding_top,
 * hud_padding_bottom; writes are normalized first and a
 * no-change update writes nothing. Keyboard: sliders
 * arrow/Home/End, chips arrow+Space, Esc closes the
 * panel without reverting (changes apply live, as
 * Android). Strings: 12 hud_layout_* keys + menu entry.
 */
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
namespace linkpoint::hudlayout {
inline constexpr int kCycle=583,kDecisions=8,kTipFiles=40;
inline constexpr int kTipAdd=3734,kTipDel=282,kPresetCount=4;
inline constexpr const char* kTipSha=
  "764e98e0dbb5ac7a6b9874a4cdd124138e926502";
inline constexpr const char* kParentSha=
  "c2e179b2e4fe8f541df4f9c7e96d1c561be5dc0a";
inline constexpr double kDefaultScale=1.0,kMinScale=0.50;
inline constexpr double kMaxScale=1.75,kMaxPadding=0.30;
inline constexpr double kMaxEdgePadding=0.35;
inline constexpr double kEpsilon=0.001,kPresetTolerance=0.006;
inline constexpr double kInsetMultiplier=80.0;
inline constexpr double kEffMin=0.25,kEffMax=2.5;
inline constexpr int kScaleSteps=24,kPaddingSteps=14;
inline constexpr int kStringKeys=13;

enum class Preset{None,Compact,Comfortable,SafeInset};
struct PresetDef{Preset id;const char* key;double h,top,bottom;};
inline constexpr PresetDef kPresets[]={
  {Preset::None,"none",0,0,0},
  {Preset::Compact,"compact",0.04,0.06,0.08},
  {Preset::Comfortable,"comfortable",0.08,0.12,0.16},
  {Preset::SafeInset,"safe_inset",0.14,0.18,0.22}};
inline std::string trimLower(std::string s){
  auto b=s.find_first_not_of(" \t\r\n");
  if(b==std::string::npos)return "";
  auto e=s.find_last_not_of(" \t\r\n");
  s=s.substr(b,e-b+1);
  for(char&c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  return s;}
inline bool presetFromKey(const std::string&key,Preset&out){
  std::string k=trimLower(key);
  for(auto&p:kPresets)if(k==p.key){out=p.id;return true;}
  return false;}

struct Settings{double globalScale=1,horizontal=0,top=0,bottom=0;};
inline double clampPad(double v,double cap){
  return std::isfinite(v)?std::clamp(v,0.0,cap):0.0;}
inline Settings normalized(Settings s){
  s.globalScale=std::isfinite(s.globalScale)
    ?std::clamp(s.globalScale,kMinScale,kMaxScale):kDefaultScale;
  s.horizontal=clampPad(s.horizontal,kMaxPadding);
  s.top=clampPad(s.top,kMaxPadding);
  s.bottom=clampPad(s.bottom,kMaxPadding);
  return s;}
inline bool isDefault(Settings s){
  return std::abs(s.globalScale-kDefaultScale)<kEpsilon
    &&std::abs(s.horizontal)<kEpsilon
    &&std::abs(s.top)<kEpsilon&&std::abs(s.bottom)<kEpsilon;}
inline int percent(double v){return int(std::lround(v*100.0));}
inline bool matchingPreset(Settings s,Preset&out){
  Settings n=normalized(s);
  for(auto&p:kPresets)
    if(std::abs(n.horizontal-p.h)<=kPresetTolerance
      &&std::abs(n.top-p.top)<=kPresetTolerance
      &&std::abs(n.bottom-p.bottom)<=kPresetTolerance){
      out=p.id;return true;}
  return false;}
inline Settings withPreset(Settings s,Preset id){
  for(auto&p:kPresets)if(p.id==id){
    s.horizontal=p.h;s.top=p.top;s.bottom=p.bottom;}
  return s;}
inline Settings resetSettings(){return Settings{};}

struct Anchor{double x,y;};
inline double safeAspect(double a){
  return std::isfinite(a)?std::max(a,0.1):1.0;}
inline Anchor anchorViewPosition(double anchorY,double anchorZ,
    double aspect,double padH,double padTop,double padBottom){
  double a=safeAspect(aspect);
  double h=clampPad(padH,kMaxEdgePadding);
  double t=clampPad(padTop,kMaxEdgePadding);
  double b=clampPad(padBottom,kMaxEdgePadding);
  double x=anchorY>0?(-anchorY+2*h)*a
          :anchorY<0?(-anchorY-2*h)*a:0.0;
  double y=anchorZ>0?anchorZ-2*t
          :anchorZ<0?anchorZ+2*b:b-t;
  return {x,y};}
/* D5 fit/pick inverse pair (s = fit scale, already > 0). */
struct ViewPt{double x,y;};
inline ViewPt fitPoint(double py,double pz,double centreY,
    double centreZ,double s,double offsetH,double offsetV,
    Anchor anchor){
  return {-s*(py-centreY)-offsetH+anchor.x,
           s*(pz-centreZ)+offsetV+anchor.y};}
inline ViewPt pickPoint(double viewX,double viewY,double centreY,
    double centreZ,double s,double offsetH,double offsetV,
    Anchor anchor){
  return {centreY-(viewX-anchor.x+offsetH)/s,
          centreZ+(viewY-anchor.y-offsetV)/s};}

/* D6 global layout state. */
struct GlobalLayout{double scale=1,h=0,top=0,bottom=0;
  bool set(double gs,double ph,double pt,double pb){
    double ns=std::isfinite(gs)?std::clamp(gs,kEffMin,kEffMax):1.0;
    double nh=clampPad(ph,kMaxEdgePadding);
    double nt=clampPad(pt,kMaxEdgePadding);
    double nb=clampPad(pb,kMaxEdgePadding);
    bool changed=ns!=scale||nh!=h||nt!=top||nb!=bottom;
    scale=ns;h=nh;top=nt;bottom=nb;return changed;}
  double effectiveScale(double raw)const{
    if(!std::isfinite(raw))return std::clamp(scale,kEffMin,kEffMax);
    return std::clamp(raw*scale,kEffMin,kEffMax);}};

/* D7 2D insets. */
inline int extraInsetPx(double pad){
  return int(std::lround(normalized({1,pad,0,0}).horizontal
    *kInsetMultiplier));}
inline double safeRectInset(double dim,double pad,double minInset){
  if(!std::isfinite(dim)||dim<=0)return 0;
  double want=std::max(std::isfinite(minInset)?minInset:0.0,
    dim*clampPad(pad,kMaxEdgePadding));
  return std::min(want,dim/2.0);}

/* D8 slider quantization + persistence keys. */
inline double quantizeScale(double v){
  if(!std::isfinite(v))return kDefaultScale;
  double step=(kMaxScale-kMinScale)/(kScaleSteps+1); /* .05 */
  return std::clamp(kMinScale+std::lround(
    (std::clamp(v,kMinScale,kMaxScale)-kMinScale)/step)*step,
    kMinScale,kMaxScale);}
inline double quantizePadding(double v){
  double step=kMaxPadding/(kPaddingSteps+1); /* .02 grid:
    Compose steps=14 intermediate stops over 0..0.30 */
  double c=clampPad(v,kMaxPadding);
  return std::clamp(std::lround(c/step)*step,0.0,kMaxPadding);}
inline const char* xdgKey(int i){
  static const char* k[]={"hud_global_scale",
    "hud_padding_horizontal","hud_padding_top",
    "hud_padding_bottom"};
  return (i>=0&&i<4)?k[i]:"";}
inline bool defectsNotCopied(){
  Preset p;Settings neg{1,-0.2,0,0};
  Anchor nanA=anchorViewPosition(1,1,
    std::numeric_limits<double>::quiet_NaN(),0,0,0);
  return presetFromKey("  COMPACT ",p)&&p==Preset::Compact
    &&!isDefault(neg)&&std::isfinite(nanA.x)
    &&safeRectInset(100,0.35,8)==35
    &&safeRectInset(20,0.35,16)==10;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
    bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j&&defectsNotCopied();}
} /* namespace linkpoint::hudlayout */
