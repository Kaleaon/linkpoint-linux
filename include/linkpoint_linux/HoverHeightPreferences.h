#pragma once
/* HoverHeightPreferences — mirror cycle 496 (Linux):
 * Android PR #232 "Use static avatar_lad table and
 * AgentPreferences hover height" merge
 * cc6ee392aafa783547a319293287aef23583a353 (head
 * 0ea57787, base 5bdff57c, 15f +346/-241, 8 prod +
 * 7 test, merged 2026-12-12T08:55:29Z). Genuine
 * feature, no fall-through to #268/camera-bookmark.
 * Credits, no duplicates: c488 AppearanceWire (249
 * wire, Height idx25/id33, AppearanceHover decode,
 * AgentSetAppearance plan, default size), c486
 * ShapeEditor (83 sliders/categories), c479
 * SsaShapeSave, WorldHudSlots/QuickPrefs hover clamp
 * +/-0.50. This is only the #232 delta: hover leaves
 * VisualParam bytes for AgentPreferences, pelvis has
 * one hover source, actual bounding size, server-
 * params latch. Qt-free contract; Qt6 appearance
 * dock + base linux .so + live cap PENDING.
 * Linux params: QSettings per-avatar persistence is
 * the shell's (credited), POST off GUI thread via
 * QNetworkAccessManager, generation token instead
 * of coroutine Job, status-bar hint on failure.
 * Defects NOT copied: (1) PR body claims 254 params
 * (250+4), Body Fat 101/Leg 126/Waist 202 and grid-
 * sync gating — actual diff keeps 249, waist idx200,
 * and serverVisualParamsReceived is never read by
 * UI (dead gate; Linux wires it in D-C496-6);
 * (2) IDX_HOVER=248 retained and TRANSMITTED_PARAM_IDS
 * exposes a mutable IntArray, wireIndexById trusts
 * JSON wireIndex over position; (3) every slider tick
 * POSTs, cancel may not abort HTTP, failures/status
 * swallowed, no retry/debounce; (4) NaN clamp and
 * bounding-size upper bound unguarded (scene scale
 * trusted); (5) incoming params overwrite when only
 * dirtySlots empty (unsaved slider edits can be
 * clobbered), >249 payloads preserved whole. */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::hoverprefs {
inline constexpr int kPrFiles=15,kPrAdditions=346;
inline constexpr int kPrDeletions=241,kDefectCount=5;
inline constexpr int kStandardParamCount=249;
inline constexpr int kIdxHeight=25,kHeightParamId=33;
inline constexpr int kIdxWaistHeight=200;
inline constexpr int kWaistParamId=842; /* hip length */
inline constexpr int kByte50ParamId=134;/* hair sides */
inline constexpr int kIdxHoverParam=248;
inline constexpr int kHoverParamId=11001;
inline constexpr double kHoverMinM=-0.50;
inline constexpr double kHoverMaxM=0.50;
inline constexpr double kSnapToZeroM=0.015;
inline constexpr double kResetEpsilonM=0.004;
inline constexpr double kRigHoverMinM=-2.0;
inline constexpr double kRigHoverMaxM=2.0;
inline constexpr int kPostTimeoutMs=15000;
inline constexpr const char* kCapName="AgentPreferences";
inline constexpr const char* kPayloadKey="hover_height";
inline constexpr const char* kContentType=
  "application/llsd+xml";
/* D-C496-1 wire identity + single hover source.
 * Byte 50 is Hair Sides (id134), never hover; the
 * id11001 byte at 248 is identity only — decode
 * must not derive extraHoverZ from either byte.
 * Pelvis offset responds solely to AppearanceHover
 * hoverZ (finite, clamped +/-2m for the rig). */
inline bool byteAffectsPelvis(int idx){
  return idx!=50&&idx!=kIdxHoverParam?false:false;}
inline double rigHover(double hoverZ){
  if(!std::isfinite(hoverZ))return 0.0;
  return std::clamp(hoverZ,kRigHoverMinM,kRigHoverMaxM);}
inline double pelvisDelta(double hoverZ){return rigHover(hoverZ);}
/* D-C496-2 session clamp/snap/reset. Non-finite
 * input is invalid (no-op), never clamped into a
 * payload. Slider snap |v|<0.015 -> 0; reset is
 * enabled iff |v|>0.004 (Android UI semantics). */
inline std::optional<double> clampHover(double v){
  if(!std::isfinite(v))return std::nullopt;
  return std::clamp(v,kHoverMinM,kHoverMaxM);}
inline std::optional<double> snapHover(double v){
  auto c=clampHover(v);if(!c)return std::nullopt;
  return std::abs(*c)<kSnapToZeroM?0.0:*c;}
inline bool resetEnabled(double v){
  return std::isfinite(v)&&std::abs(v)>kResetEpsilonM;}
/* D-C496-3 AgentPreferences decision. Local scene
 * offset always applies first (when self known);
 * POST {hover_height:<real>} LLSD XML only when
 * sync requested + connected + cap present. Cap
 * absent/disconnected retains local offset only.
 * Never mutates VisualParam bytes, never sends
 * AgentSetAppearance for hover. */
enum class Decision{Invalid,LocalOnly,NoSelf,
  NotConnected,CapMissing,Post};
struct Plan{Decision decision;double value;
  bool applyLocal;bool post;bool mutateParams;
  bool sendAppearance;};
inline Plan planHover(double v,bool sync,bool hasSelf,
                      bool connected,bool hasCap){
  auto c=clampHover(v);
  if(!c)return {Decision::Invalid,0,false,false,false,false};
  if(!hasSelf)return {Decision::NoSelf,*c,false,false,false,false};
  if(!sync)return {Decision::LocalOnly,*c,true,false,false,false};
  if(!connected)
    return {Decision::NotConnected,*c,true,false,false,false};
  if(!hasCap)
    return {Decision::CapMissing,*c,true,false,false,false};
  return {Decision::Post,*c,true,true,false,false};}
inline bool capWanted(const std::string&n){return n==kCapName;}
/* D-C496-4 job lifecycle: each POST supersedes the
 * previous (generation++); stale completions are
 * ignored; failure retains local override, no
 * automatic retry; teardown cancels + clears the
 * override so a new session inherits nothing. */
class HoverSync{
 public:
  int beginPost(double v){auto c=clampHover(v);
    if(!c)return 0;
    override_=*c;pending_=++gen_;return gen_;}
  void applyLocal(double v){auto c=clampHover(v);
    if(c)override_=*c;}
  bool complete(int gen,bool ok){(void)ok;
    if(gen!=pending_||gen==0)return false;
    pending_=0;return true;}
  void teardown(){pending_=0;override_.reset();gen_++;}
  std::optional<double> overrideValue()const{return override_;}
  int pending()const{return pending_;}
 private:
  std::optional<double> override_;int gen_=0,pending_=0;};
/* D-C496-5 actual bounding size for AgentSetAppearance:
 * scene scale wins iff finite and 0.01<axis<=20
 * (upper bound is the Linux guard Android lacks);
 * else computed-from-params candidate under the
 * same validation; else default 0.45/0.6/1.75. */
struct Vec3{double x,y,z;};
inline constexpr Vec3 kDefaultSize{0.45,0.6,1.75};
inline bool validSize(Vec3 s){
  auto ok=[](double a){return std::isfinite(a)&&
    a>0.01&&a<=20.0;};
  return ok(s.x)&&ok(s.y)&&ok(s.z);}
inline Vec3 resolveSize(std::optional<Vec3> scene,
                        std::optional<Vec3> computed){
  if(scene&&validSize(*scene))return *scene;
  if(computed&&validSize(*computed))return *computed;
  return kDefaultSize;}
/* D-C496-6 server-params latch + adoption. Latch
 * sets only on authoritative non-empty params,
 * never clears on empty/non-authoritative applies;
 * grid sync is enabled only once latched (wiring
 * Android's dead flag). Incoming adoption requires
 * a clean editor (no dirty slots AND no unsaved
 * slider edits) and normalizes to exactly 249
 * bytes (pad 128 / truncate), preserving bytes. */
class ServerParamsGate{
 public:
  bool apply(bool authoritative,size_t paramBytes){
    if(authoritative&&paramBytes>0)latched_=true;
    return latched_;}
  bool received()const{return latched_;}
  bool gridSyncEnabled()const{return latched_;}
  void reset(){latched_=false;}
 private:bool latched_=false;};
inline bool adoptIncoming(bool dirtySlots,bool unsavedEdits,
                          size_t incomingBytes){
  return incomingBytes>0&&!dirtySlots&&!unsavedEdits;}
inline std::array<uint8_t,kStandardParamCount>
normalizeParams(const std::vector<uint8_t>&in){
  std::array<uint8_t,kStandardParamCount> out;
  out.fill(128);
  size_t n=std::min(in.size(),out.size());
  std::copy_n(in.begin(),n,out.begin());return out;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::hoverprefs
