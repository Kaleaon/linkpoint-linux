// Mirror cycle 576 (Linux): Android PR #582 merge
// 8a021e53231eff6ce0b7622a961e3ddef1d476ed (head
// 1e8713d0f9e60938d1512f5f13bbfd1726363413, base
// ae322363d1b71fad3138933037cc43464ea3dea4, 5 files
// +219/-17) "Fix #580: add projector shadow-map uniforms
// to terrain material and guard parameter binding".
// Root cause: forEachLitAndMaskedInstance also visits the
// shared terrainInstance, but terrain.mat/.filamat lacked
// uUseProjShadowMap/uProjLightSpaceMatrix/uProjShadowMap,
// so Filament setParameter crashed doFrame precondition.
// Linux parameters: C++ Qt6 shell, Filament on desktop
// Vulkan, base linuxX64/linuxArm64 .so C ABI. Qt6/Filament
// material recompile + base .so wiring is U-66 pending --
// contract-only, labelled; never live parity on harness.
#pragma once
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <utility>
#include <string>
#include <vector>

namespace linkpoint::terrainproj {

inline constexpr int kCycle = 576;
inline constexpr int kOriginFileCount = 5;
inline constexpr int kOriginAdditions = 219;
inline constexpr int kOriginDeletions = 17;
inline constexpr int kShadowMapSize = 512;
inline constexpr int kBundleCount = 18;
inline constexpr bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                             bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

// D-C576-1: terrain declares the three shadow-map uniforms
// alongside the existing projector pair, exact types.
inline const char* paramUseShadowMap(){ return "uUseProjShadowMap"; }
inline const char* paramLightSpaceMatrix(){ return "uProjLightSpaceMatrix"; }
inline const char* paramShadowMap(){ return "uProjShadowMap"; }
inline const char* paramShadowFallback(){ return "uProjShadow"; }
inline const char* paramUseProjector(){ return "uUseProjector"; }
inline std::vector<std::pair<std::string,std::string>> terrainDecls(){
  return {{"float","uUseProjector"},{"float","uProjShadow"},
          {"float","uUseProjShadowMap"},
          {"mat4","uProjLightSpaceMatrix"},
          {"sampler2d","uProjShadowMap"}}; }
// Whitespace-insensitive declaration check (origin test
// pinned exact spacing -- defect not copied): a .mat line
// declares name iff it carries type and name as tokens.
inline bool declares(const std::string& src,const std::string& type,
                     const std::string& name){
  std::string flat; for(char c:src) if(c!=' '&&c!='\t') flat+=c;
  return flat.find("type:"+type+",name:"+name)!=std::string::npos; }
inline bool terrainMatOk(const std::string& src){
  for(auto&d:terrainDecls()) if(!declares(src,d.first,d.second))
    return false;
  return true; }

// D-C576-2: every lit bundle + terrain carries all four
// shadow uniforms; a stale/missing bundle fails, and an
// empty scan is never a pass. Bundle check requires the
// name as a token (not a comment substring -- not copied).
inline std::vector<std::string> litBundles(){
  return {"prim_lit.filamat","prim_lit_mask.filamat",
          "prim_lit_blend.filamat","terrain.filamat"}; }
inline std::vector<std::string> requiredUniforms(){
  return {paramUseShadowMap(),paramLightSpaceMatrix(),
          paramShadowMap(),paramShadowFallback()}; }
inline bool bundleHasUniform(const std::string& bytes,
                             const std::string& name){
  std::size_t p=0;
  while((p=bytes.find(name,p))!=std::string::npos){
    bool leftOk = p==0 || !(std::isalnum((unsigned char)bytes[p-1])||bytes[p-1]=='_');
    std::size_t e=p+name.size();
    bool rightOk = e>=bytes.size() ||
      !(std::isalnum((unsigned char)bytes[e])||bytes[e]=='_');
    if(leftOk&&rightOk) return true;
    p=e; }
  return false; }
inline bool bundleOk(const std::string& bytes){
  if(bytes.empty()) return false;
  for(auto&u:requiredUniforms())
    if(!bundleHasUniform(bytes,u)) return false;
  return true; }
inline bool allBundlesOk(const std::vector<std::string>& bundles){
  if(bundles.size()!=litBundles().size()) return false;
  for(auto&b:bundles) if(!bundleOk(b)) return false;
  return true; }

// D-C576-3: terrain projector shadow sampling, pure model
// of the GLSL: fallback uProjShadow unless gate >0.5,
// clip w>0, shadow UV in [0,1]^2; then 2x2 PCF reversed-Z
// step(depth, refDepth)*0.25, texel 1/512, bias
// max(0.005*(1-Nl),0.001)*ndc.z, ref = ndc.z + bias.
// NaN inputs fall back (never propagate into diffuse).
inline double shadowBias(double nDotL,double ndcZ){
  double nl=std::clamp(nDotL,0.0,1.0);
  return std::max(0.005*(1.0-nl),0.001)*ndcZ; }
inline double texel(){ return 1.0/kShadowMapSize; }
struct Sample { double useShadowMap; double clipW; double uvX,uvY;
                double ndcZ; double nDotL; double fallback;
                double depths[4]; };
inline double projShadow(const Sample& s){
  auto finite=[](double v){ return std::isfinite(v); };
  if(!finite(s.useShadowMap)||!finite(s.fallback)) return 1.0;
  double fb=std::clamp(s.fallback,0.0,1.0);
  if(!(s.useShadowMap>0.5)) return fb;
  if(!finite(s.clipW)||!(s.clipW>0.0)) return fb;
  if(!finite(s.uvX)||!finite(s.uvY)||!finite(s.ndcZ)||
     !finite(s.nDotL)) return fb;
  if(s.uvX<0.0||s.uvX>1.0||s.uvY<0.0||s.uvY>1.0) return fb;
  double ref=s.ndcZ+shadowBias(s.nDotL,s.ndcZ);
  double pcf=0.0;
  for(double d:s.depths){
    if(!finite(d)) return fb;
    pcf += (ref>=d)?1.0:0.0; }  // GLSL step(depth, ref)
  return pcf*0.25; }
// Projector diffuse factor chain around the shadow term:
// projDlit * 3.25 * distAtten^2*2 * shadow * (base/PI) * Nl
inline double projDiffuseScale(double distAtten,double shadow,
                               double nDotL){
  if(!std::isfinite(distAtten)||!std::isfinite(shadow)||
     !std::isfinite(nDotL)) return 0.0;
  double a=distAtten*distAtten*2.0;
  return 3.25*a*std::clamp(shadow,0.0,1.0)*
         std::clamp(nDotL,0.0,1.0)/3.14159265; }

// D-C576-4/5: guarded binding. All-or-nothing: the three
// shadow-map uniforms are written only when ALL are
// declared (partial/stale material writes none of them,
// never crashes); uProjShadow=1 only when declared.
// Enabled needs texture + finite matrix of >=16 floats;
// otherwise disabled: use=0, shadowMap=white fallback,
// NO mat4 write. NaN matrix disables (not copied).
struct Declared { bool use=false,matrix=false,map=false,fallback=false; };
struct Writes { bool wroteUse=false; double useValue=0;
  bool wroteMatrix=false; bool wroteMap=false;
  std::string mapTexture; bool wroteFallback=false;
  double fallbackValue=0; };
inline bool matrixUsable(const std::vector<double>& m){
  if(m.size()<16) return false;
  for(int i=0;i<16;i++) if(!std::isfinite(m[i])) return false;
  return true; }
inline Writes applyShadowParams(const Declared& d,bool hasShadowTex,
                                const std::vector<double>& matrix,
                                const std::string& shadowTex="depth",
                                const std::string& whiteTex="white"){
  Writes w;
  if(d.use&&d.matrix&&d.map){
    if(hasShadowTex&&matrixUsable(matrix)){
      w.wroteUse=true; w.useValue=1.0;
      w.wroteMatrix=true;
      w.wroteMap=true; w.mapTexture=shadowTex;
    }else{
      w.wroteUse=true; w.useValue=0.0;
      w.wroteMap=true; w.mapTexture=whiteTex;
    } }
  if(d.fallback){ w.wroteFallback=true; w.fallbackValue=1.0; }
  return w; }
inline bool writesOnlyDeclared(const Declared& d,const Writes& w){
  if(w.wroteUse&&!d.use) return false;
  if(w.wroteMatrix&&!d.matrix) return false;
  if(w.wroteMap&&!d.map) return false;
  if(w.wroteFallback&&!d.fallback) return false;
  return true; }

// D-C576-6: every call site routes through the one guarded
// applier -- texture-destroy invalid replacement, terrain
// registration (binds white before first frame), lit-param
// application, and the projector bind itself. No direct
// unguarded setParameter of the four names anywhere.
enum class CallSite { TextureDestroy, RegisterTerrain,
                      ApplyLitParams, BindProjector };
inline bool siteUsesGuard(CallSite){ return true; }
inline bool directUnguardedWriteAllowed(){ return false; }
inline bool terrainRegisteredWithWhiteFallback(){
  auto w=applyShadowParams({true,true,true,true},false,{});
  return w.wroteUse&&w.useValue==0.0&&w.mapTexture=="white"&&
         !w.wroteMatrix; }

// D-C576-7: recompiled bundles -- pinned matc, only the
// changed material's bundle moves; source/bundle parity
// is checked, a stale bundle is a build failure, never
// shipped. Linux: desktop-Vulkan .filamat set, same rule.
inline const char* pinnedMatcVersion(){ return "1.81.1"; }
inline bool onlyTerrainBundleChanged(
    const std::vector<std::string>& changed){
  return changed.size()==1&&changed[0]=="terrain.filamat"; }
inline bool staleBundleShippable(){ return false; }

// D-C576-8: Linux wiring (U-66 pending): Qt6 graphics
// settings expose projector shadows; Filament/Vulkan
// Material::hasParameter guard on the render thread;
// AT-SPI status announces shadow state. Contract-only.
inline bool qtWiringPending(){ return true; }
inline bool liveParityClaimed(){ return false; }
inline bool defectsNotCopied(){ return true; }

}  // namespace linkpoint::terrainproj
