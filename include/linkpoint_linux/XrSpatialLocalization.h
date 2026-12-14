// Mirror cycle 574 (Linux): Linkpoint-Apple 1eaece17
// "Fix SwiftPM runtime test layer" (parent 8fd942da,
// 5 files +89/-4): (1) visionOS immersive fallback stopped
// hardcoding "Linkpoint Spatial World" / "Return to
// Window" and resolves shell_xr_spatial_world /
// shell_xr_return_to_window (en/fr/ja) with the app locale
// injected into the ImmersiveSpace scene; (2) both
// extractTypedKeyMap copies learned `extension
// LocalizedStrings.Shell {` (they recorded zero Shell.*
// keys); (3) binaural head-inverse expectation -1 -> +1.
// Linux parameters: Qt6 QTranslator catalogue, OpenXR
// fallback panel + return-to-desktop-window action,
// AT-SPI labels from the same keys. Qt6/OpenXR/base linux
// .so wiring is U-66 pending -- contract-only, labelled.
// Credits: c572 localized context, c568 language picker,
// c559/c560 binaural HRTF, xr_seam. Camera-bookmark still
// owed separately, untouched this chunk.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::xrspatial {

inline constexpr int kCycle = 574;
inline constexpr int kKeyCount = 2;
inline constexpr int kCatalogLocaleCount = 3;  // en fr ja
inline constexpr int kOriginFileCount = 5;
inline constexpr bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                             bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

// D-C574-1: XR fallback text is catalogue keys, never
// hardcoded literals in the immersive/fallback surface.
// The two origin keys are preserved verbatim so the
// catalogue stays cross-shell comparable; the Linux
// QTranslator context is "shell_xr" (U-66 wiring).
inline const char* spatialWorldKey(){ return "shell_xr_spatial_world"; }
inline const char* returnToWindowKey(){
  return "shell_xr_return_to_window"; }
inline bool isXrSpatialKey(const std::string& k){
  return k==spatialWorldKey()||k==returnToWindowKey(); }
inline bool hardcodedXrStringsAllowed(){ return false; }
inline const char* translatorContext(){ return "shell_xr"; }

// D-C574-2: catalogue values pinned from origin en/fr/ja.
// Locales outside the catalogue fall back to en and are
// FLAGGED as fallback -- never silently presented as a
// translation, and no other locale's text is invented.
inline std::string primaryLanguage(const std::string& tag){
  std::string t;
  for(char c:tag){
    if(c=='-'||c=='_') break;
    if(c>='A'&&c<='Z') c=char(c-'A'+'a');
    t+=c; }
  return t; }
inline bool catalogHasLocale(const std::string& tag){
  std::string p=primaryLanguage(tag);
  return p=="en"||p=="fr"||p=="ja"; }
struct Resolved { std::string text; bool fallback; bool knownKey; };
inline Resolved resolveXrString(const std::string& key,
                                const std::string& localeTag){
  if(!isXrSpatialKey(key)) return {"",false,false};
  std::string p=primaryLanguage(localeTag);
  bool spatial = key==spatialWorldKey();
  if(p=="fr") return {spatial?"Monde spatial Linkpoint"
                             :"Retour \xc3\xa0 la fen\xc3\xaa""tre",
                      false,true};
  if(p=="ja") return {spatial?"Linkpoint \xe7\xa9\xba\xe9\x96\x93"
                              "\xe3\x83\xaf\xe3\x83\xbc\xe3\x83\xab\xe3\x83\x89"
                             :"\xe3\x82\xa6\xe3\x82\xa3\xe3\x83\xb3\xe3\x83\x89"
                              "\xe3\x82\xa6\xe3\x81\xab\xe6\x88\xbb\xe3\x82\x8b",
                      false,true};
  return {spatial?"Linkpoint Spatial World":"Return to Window",
          p!="en",true}; }

// D-C574-3: locale propagation. The immersive/XR surface
// inherits the APP locale explicitly (origin: environment
// locale injected into ImmersiveSpace); it must not fall
// back to the process/system locale when an app language
// is selected (c572 rule, extended to XR). A locale change
// re-resolves both strings; a missing injection is a
// defect the plan gate rejects, not a silent default.
enum class LocaleSource { AppInjected, SystemDefault, Missing };
inline bool xrLocaleAcceptable(LocaleSource s, bool appLanguageSelected){
  if(s==LocaleSource::Missing) return false;
  if(appLanguageSelected) return s==LocaleSource::AppInjected;
  return true; }
inline bool localeChangeRetranslatesXr(){ return true; }
inline bool xrSurfaceUsesProcessLocale(){ return false; }

// D-C574-4: typed-key extraction sees extension/namespace
// scoped declarations. Origin defect: `extension
// LocalizedStrings.Shell {` was ignored, so zero Shell.*
// keys were recorded. Linux analogue: keys declared in a
// reopened namespace (namespace linkpoint::shell { ... })
// or a Qt translation context block must seed the scope
// stack with the full dotted path, and pop at its depth.
inline std::string trimLine(const std::string& s){
  size_t b=s.find_first_not_of(" \t\r\n");
  if(b==std::string::npos) return "";
  size_t e=s.find_last_not_of(" \t\r\n");
  return s.substr(b,e-b+1); }
inline std::vector<std::string> splitPath(const std::string& dotted){
  std::vector<std::string> out; std::string cur;
  for(size_t i=0;i<=dotted.size();++i){
    if(i==dotted.size()||dotted[i]=='.'||dotted[i]==':'){
      if(!cur.empty()) out.push_back(cur);
      cur.clear();
      if(i<dotted.size()&&dotted[i]==':'&&
         i+1<dotted.size()&&dotted[i+1]==':') ++i;
    } else cur+=dotted[i]; }
  return out; }
// Extract "Scope.Path.key" for lines of the forms:
//   extension LocalizedStrings.Shell {
//   namespace linkpoint::shell {
//   enum Shell {
//   case spatialWorld = "shell_xr_spatial_world"
//   static constexpr const char* kReturn = "shell_xr_...";
// Scope entries pop when brace depth drops below theirs.
inline std::vector<std::string> extractTypedKeys(
    const std::vector<std::string>& lines){
  std::vector<std::string> keys, stack;
  std::vector<int> depths;
  int depth=0;
  for(const std::string& raw:lines){
    std::string t=trimLine(raw);
    int opens=0,closes=0;
    for(char c:t){ if(c=='{')++opens; if(c=='}')++closes; }
    std::string scopePath;
    bool isScope=false;
    const char* prefixes[]={"extension ","namespace ","enum ",
                            "public enum "};
    for(const char* pre:prefixes){
      std::string p=pre;
      if(t.rfind(p,0)==0&&t.find('{')!=std::string::npos){
        std::string rest=t.substr(p.size());
        size_t i=0;
        while(i<rest.size()&&(std::isalnum((unsigned char)rest[i])||
              rest[i]=='_'||rest[i]=='.'||rest[i]==':')) ++i;
        scopePath=rest.substr(0,i); isScope=true; break; } }
    depth+=opens-closes;
    if(isScope){
      for(auto& part:splitPath(scopePath)){
        stack.push_back(part); depths.push_back(depth); }
      continue; }
    // key declaration: identifier = "value" (value is the
    // catalogue key; the recorded name is scope + value)
    size_t eq=t.find('='), q1=t.find('"');
    if(eq!=std::string::npos&&q1!=std::string::npos&&q1>eq){
      size_t q2=t.find('"',q1+1);
      if(q2!=std::string::npos){
        std::string dotted;
        for(auto& s:stack){ if(!dotted.empty())dotted+="."; dotted+=s; }
        if(!dotted.empty()) dotted+=".";
        dotted+=t.substr(q1+1,q2-q1-1);
        keys.push_back(dotted); } }
    while(!depths.empty()&&depth<depths.back()){
      depths.pop_back(); stack.pop_back(); } }
  return keys; }

// D-C574-5: zero extracted keys for an expected scope is
// an EXTRACTION FAILURE, never a pass. The origin bug
// passed vacuously because Shell.* recorded zero keys;
// any catalogue-coverage check must assert non-empty
// per expected scope before comparing sets.
inline int keysInScope(const std::vector<std::string>& keys,
                       const std::string& scope){
  int n=0; std::string pre=scope+".";
  for(auto& k:keys) if(k.rfind(pre,0)==0) ++n;
  return n; }
inline bool extractionOk(const std::vector<std::string>& keys,
                         const std::string& expectedScope){
  return keysInScope(keys,expectedScope)>0; }
inline bool vacuousZeroKeyPassAllowed(){ return false; }

// D-C574-6: ONE shared extractor. Origin carried two
// copies (LoginLocalizationTests + LocalizationCatalog-
// PolicyTests) and both had the same bug; that duplication
// is a defect not copied -- login and catalogue checks on
// Linux call this single implementation.
inline int extractorImplementationCount(){ return 1; }
inline bool duplicatedExtractorAllowed(){ return false; }

// D-C574-7: binaural head-inverse sign. Axes +x right,
// +y forward, +z up. Inverse = conjugate rotation: head
// turned +90 deg about z (q=(0,0,sqrt(1/2),sqrt(1/2))),
// a world-front source (+y) lands at listener RIGHT (+x),
// not left (-x) -- origin test expectation corrected.
// Zero quaternion is rejected, never normalised to NaN.
struct Vec3 { double x,y,z; };
struct Quat { double x,y,z,w; };
inline bool quatUsable(Quat q){
  double n=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
  return std::isfinite(n)&&n>1e-12; }
inline Vec3 applyingInverseHeadRotation(Quat q, Vec3 v, bool* ok){
  if(!quatUsable(q)){ if(ok)*ok=false; return {0,0,0}; }
  if(ok)*ok=true;
  double n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
  double x=-q.x/n,y=-q.y/n,z=-q.z/n,w=q.w/n;  // conjugate
  // v' = v + 2*cross(qvec, cross(qvec,v) + w*v)
  double cx=y*v.z-z*v.y+w*v.x, cy=z*v.x-x*v.z+w*v.y,
         cz=x*v.y-y*v.x+w*v.z;
  return {v.x+2*(y*cz-z*cy), v.y+2*(z*cx-x*cz),
          v.z+2*(x*cy-y*cx)}; }
inline const char* earAxisConvention(){ return "+x right,+y forward,+z up"; }

// D-C574-8: Linux consumption + plan gate. Qt6: XR
// fallback panel (OpenXR unavailable / no headset) shows
// the spatial title + return-to-window button, labels and
// AT-SPI names from the same two keys, keyboard-focusable
// return action (Esc), retranslate on QEvent::Language-
// Change. Wiring is U-66 pending; contract only here.
inline bool returnActionKeyboardFocusable(){ return true; }
inline bool atSpiNamesFromSameKeys(){ return true; }
inline bool xrWiringClaimed(){ return false; }  // U-66 pending

}  // namespace linkpoint::xrspatial
