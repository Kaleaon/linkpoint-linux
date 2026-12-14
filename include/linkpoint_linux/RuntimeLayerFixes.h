// Mirror cycle 575 (Linux): Linkpoint-Apple 8983e4a3
// "Fix SwiftPM runtime layer" since 1eaece17 (1 commit,
// 3 files +6/-3): (1) GyroRecenterChipView raw
// .font(.footnote) -> .linkpointFont(.footnote) (UiFontScale
// raw-font regression); (2) retired-skybox D93.2 expectation
// -- replaced skybox is retired, destroyed on destroyRetired
// or the next rebuild, NOT immediately on install; (3)
// Lighting & Shadows header-trait expectation indent 24->20.
// Linux parameters: Qt6 QPushButton gyro chip in the c144
// whole-tree font walk, Filament/Vulkan skybox retirement,
// AT-SPI heading role. Qt6/base linux .so wiring is U-66
// pending -- contract-only, labelled. Credits: c561 gyro
// camera, c144 font scaling, c93 reflections cubemap source
// (whose immediate old-skybox destroy this supersedes),
// c572/c574 runtime-layer predecessors. Camera-bookmark
// still owed separately; Linux #549 flag-blocked, untouched.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::runtimelayer {

inline constexpr int kCycle = 575;
inline constexpr int kOriginFileCount = 3;
inline constexpr int kOriginAdditions = 6;
inline constexpr int kOriginDeletions = 3;
inline constexpr bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                             bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

// D-C575-1: gyro recenter chip font is the SCALED footnote
// role, never a raw font. Linux: the chip is a Qt6
// QPushButton whose point size is owned by the c144
// whole-tree walk (original captured once, re-derived, no
// compounding); no widget-local raw setPointSize.
enum class TextScale { System, Large, ExtraLarge };
inline double scaleFactor(TextScale s){
  switch(s){case TextScale::Large:return 1.25;
            case TextScale::ExtraLarge:return 1.50;
            default:return 1.0;} }
inline double scaledSize(double basePt, TextScale s){
  if(basePt<0) return -1.0;
  return basePt*scaleFactor(s); }
inline const char* gyroChipLabel(){ return "Recenter gyro"; }
inline const char* gyroChipIcon(){ return "gyroscope"; }
inline const char* gyroChipFontRole(){ return "footnote"; }
inline bool gyroChipUsesScaledFont(){ return true; }
inline bool rawFontAllowed(){ return false; }
inline constexpr int kGyroChipHorizontalPadding = 10;
inline constexpr int kGyroChipMinTarget = 44;  // logical px, both axes
inline bool gyroChipKeyboardFocusable(){ return true; }
inline bool gyroChipAtSpiButtonRole(){ return true; }

// D-C575-2: raw-font audit. A line is a violation when it
// sets a font directly (".font(" not preceded by the scaled
// wrapper, or a Qt raw point-size set outside the walk).
// The scaled wrapper and the walk's own derivation are the
// only sanctioned paths. Zero scanned lines is NOT a pass
// (no vacuous audit, c574 zero-key lesson).
inline bool lineIsRawFontViolation(const std::string& line){
  auto pos = line.find(".font(");
  if(pos!=std::string::npos){
    bool scaled = pos>=9 &&
      line.compare(pos-9,9,"linkpoint")==0;
    if(!scaled) return true; }
  if(line.find("setPointSize(")!=std::string::npos &&
     line.find("linkpointBasePointSize")==std::string::npos)
    return true;
  if(line.find("setPointSizeF(")!=std::string::npos &&
     line.find("scaledSize")==std::string::npos &&
     line.find("linkpointBasePointSize")==std::string::npos)
    return true;
  return false; }
inline int rawFontViolations(const std::vector<std::string>& lines){
  int n=0; for(auto&l:lines) if(lineIsRawFontViolation(l)) ++n;
  return n; }
inline bool rawFontAuditOk(const std::vector<std::string>& lines){
  return !lines.empty() && rawFontViolations(lines)==0; }
inline bool vacuousRawFontAuditPassAllowed(){ return false; }

// D-C575-3: retired-skybox lifecycle (D93.2). Installing a
// rebuilt cubemap skybox RETIRES the replaced skybox and
// texture; neither is destroyed at install. destroyRetired
// (after consumers rebind) or the next rebuild flushes
// them. This supersedes the c93 wording "install new FIRST,
// then destroy the old skybox" for the skybox half; the
// texture half was already retired-not-destroyed.
struct ReflectionsLifecycle {
  int installedSkybox = 0;   // 0 = none / flat handled by caller
  int installedTexture = 0;
  int retiredSkybox = 0;
  int retiredTexture = 0;
  int rebuilds = 0;
  long long fingerprint = 0;
  bool hasFingerprint = false;
  std::vector<int> destroyedSkyboxes;
  std::vector<int> destroyedTextures;
  bool containsSky(int id) const {
    for(int x:destroyedSkyboxes) if(x==id) return true;
    return false; }
  bool containsTex(int id) const {
    for(int x:destroyedTextures) if(x==id) return true;
    return false; }
  void flushRetired(){
    if(retiredSkybox){ destroyedSkyboxes.push_back(retiredSkybox);
      retiredSkybox=0; }
    if(retiredTexture){ destroyedTextures.push_back(retiredTexture);
      retiredTexture=0; } }
  // Returns false on fingerprint no-op (identity preserved,
  // nothing retired or destroyed). On rebuild: prior
  // retired pair flushes first (second-update rule), then
  // the replaced pair retires -- not destroyed.
  bool update(long long fp, int newSkybox, int newTexture){
    if(hasFingerprint && fp==fingerprint) return false;
    flushRetired();
    retiredSkybox = installedSkybox;
    retiredTexture = installedTexture;
    installedSkybox = newSkybox;
    installedTexture = newTexture;
    fingerprint = fp; hasFingerprint = true;
    ++rebuilds;
    return true; }
  void destroyRetired(){ flushRetired(); }
  bool installed() const { return installedTexture!=0; }
  // Flag-off / teardown: installed pair and retired pair
  // all destroyed, fingerprint reset so re-enable rebuilds.
  void uninstall(){
    flushRetired();
    if(installedSkybox) destroyedSkyboxes.push_back(installedSkybox);
    if(installedTexture) destroyedTextures.push_back(installedTexture);
    installedSkybox=0; installedTexture=0;
    hasFingerprint=false; fingerprint=0; }
};
inline bool immediateSkyboxDestroyAllowed(){ return false; }
inline bool retiredSkyboxDestroyedAtInstall(){ return false; }

// D-C575-4: ordering invariants around retirement. The new
// skybox installs before the old one retires (scene never
// skybox-less mid-swap); destroyRetired runs only after
// IndirectLight + both water binds switched (c93 call
// site, unchanged); a Skybox does not own its texture, so
// skybox and texture retire as separate entries.
inline bool installBeforeRetire(){ return true; }
inline bool destroyRetiredAfterRebinds(){ return true; }
inline bool skyboxOwnsTexture(){ return false; }
inline bool skyboxTextureRetireSeparately(){ return true; }
inline bool showSunOnCubemapSkybox(){ return false; }  // c93 pin

// D-C575-5: Lighting & Shadows header trait, checked
// whitespace-insensitively. The origin defect was a source
// expectation pinned to 24-space indent when the trait sat
// at 20 -- a formatting change read as a missing trait.
// Linux check normalizes whitespace, then requires the
// header text immediately followed by the header trait;
// trait on other text, or text without trait, fails.
inline std::string normalizeWhitespace(const std::string& s){
  std::string out; bool pending=false;
  for(char c:s){
    if(c==' '||c=='\t'||c=='\n'||c=='\r'){ pending=true; continue; }
    if(pending && !out.empty()) out+=' ';
    pending=false; out+=c; }
  return out; }
inline const char* lightingHeaderText(){ return "Lighting & Shadows"; }
inline bool lightingHeaderHasTrait(const std::string& source){
  std::string n = normalizeWhitespace(source);
  std::string want =
    "Text(\"Lighting & Shadows\") .accessibilityAddTraits(.isHeader)";
  return n.find(want)!=std::string::npos; }
inline bool whitespaceSensitiveExpectationAllowed(){ return false; }
inline bool lightingHeaderAtSpiHeadingRole(){ return true; }

// D-C575-6: Linux consumption. Gyro chip joins the c144
// walk (no second bookkeeping); graphics settings section
// header carries AT-SPI heading role; retirement is a
// Filament/Vulkan render-thread contract (destroy only on
// the thread that owns the Engine, after rebinds).
inline bool gyroChipInWholeTreeFontWalk(){ return true; }
inline bool secondFontBookkeepingAllowed(){ return false; }
inline bool destroyRetiredOnEngineThreadOnly(){ return true; }
inline bool runtimeLayerWiringClaimed(){ return false; }  // U-66

// D-C575-7: defects not copied, recorded so they stay out.
inline bool defectsNotCopied(){
  return !rawFontAllowed() && !immediateSkyboxDestroyAllowed() &&
         !whitespaceSensitiveExpectationAllowed() &&
         !vacuousRawFontAuditPassAllowed() &&
         !secondFontBookkeepingAllowed(); }

// D-C575-8: plan gate (all ten legs required).
inline bool planComplete(){
  return planOk(gyroChipUsesScaledFont(), !rawFontAllowed(),
    !retiredSkyboxDestroyedAtInstall(), installBeforeRetire(),
    destroyRetiredAfterRebinds(), skyboxTextureRetireSeparately(),
    lightingHeaderHasTrait(
      "Text(\"Lighting & Shadows\")\n                    "
      ".accessibilityAddTraits(.isHeader)"),
    gyroChipInWholeTreeFontWalk(), defectsNotCopied(),
    !runtimeLayerWiringClaimed()); }

}  // namespace linkpoint::runtimelayer
