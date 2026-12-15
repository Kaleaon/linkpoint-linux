/* Mirror cycle 605 harness: MultiplatformBuildConfig. */
#include <cstdio>
#include <string>
#include "linkpoint_linux/MultiplatformBuildConfig.h"
#include "linkpoint_base.h"
using namespace linkpoint::multibuild;
static int ok=0, fail=0;
static void ck(const char* n,long long got,long long want){ if(got==want){ok++;std::printf("  [ok] %s\n",n);} else {fail++;std::printf("  [FAIL] %s got=%lld want=%lld\n",n,got,want);} }
int main(){
  ck("cycle", kCycle, 605);
  ck("origin files", kOriginFiles, 34);
  ck("origin +2192", kOriginAdditions, 2192);
  ck("origin -1755", kOriginDeletions, 1755);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("a11y controls", kA11yControls, 16);
  ck("arch count", kArchCount, 2);
  ck("x64 known", archKnown(Arch::X64), 1);
  ck("arm64 known", archKnown(Arch::Arm64), 1);
  ck("unknown refused", archKnown(Arch::Unknown), 0);
  ck("base required", sliceRequired(SliceKind::Base), 1);
  ck("filament required", sliceRequired(SliceKind::Filament), 1);
  ck("webrtc not required", sliceRequired(SliceKind::WebRtc), 0);
  ck("slice name x64 base", sliceName(Arch::X64,SliceKind::Base)=="linuxX64/base", 1);
  ck("slice name arm filament", sliceName(Arch::Arm64,SliceKind::Filament)=="linuxArm64/filament", 1);
  ck("slice name webrtc", sliceName(Arch::X64,SliceKind::WebRtc)=="linuxX64/webrtc", 1);
  ck("staged patch refused", stagedPatchAllowed(), 0);
  ck("skip branch refused", skipBranchAllowed(), 0);
  ck("fallback viewport refused", fallbackViewportAllowed(), 0);
  ck("gate both success", gatePasses(Job::Success,Job::Success), 1);
  ck("gate x64 skip fails", gatePasses(Job::Skipped,Job::Success), 0);
  ck("gate arm skip fails", gatePasses(Job::Success,Job::Skipped), 0);
  ck("gate failure fails", gatePasses(Job::Failure,Job::Success), 0);
  ck("gate cancelled fails", gatePasses(Job::Success,Job::Cancelled), 0);
  ck("gate both skip fails", gatePasses(Job::Skipped,Job::Skipped), 0);
  ck("search path existing", searchPathValid(true), 1);
  ck("search path nonexistent refused", searchPathValid(false), 0);
  ck("voice available", voiceFor(true)==Voice::Available, 1);
  ck("voice labelled unavailable", voiceFor(false)==Voice::LabelledUnavailable, 1);
  ck("voice gap labelled not silent", voiceGapSilent(false,true), 0);
  ck("voice gap unlabelled silent", voiceGapSilent(false,false), 1);
  ck("voice present no gap", voiceGapSilent(true,false), 0);
  ck("controls X11", controlsCompiled(Display::X11), 1);
  ck("gui mounts X11", guiMountsCompiled(Display::X11), 1);
  ck("logic tests X11", logicTestsCompiled(Display::X11), 1);
  ck("controls Wayland", controlsCompiled(Display::Wayland), 1);
  ck("gui mounts Wayland", guiMountsCompiled(Display::Wayland), 1);
  ck("logic tests Wayland", logicTestsCompiled(Display::Wayland), 1);
  ck("controls headless excluded", controlsCompiled(Display::HeadlessTest), 0);
  ck("gui headless excluded", guiMountsCompiled(Display::HeadlessTest), 0);
  ck("logic headless kept", logicTestsCompiled(Display::HeadlessTest), 1);
  ck("clipboard qt bridge", clipboardAllowed(Clipboard::QtBridge), 1);
  ck("clipboard duplicate refused", clipboardAllowed(Clipboard::DuplicateFallback), 0);
  ck("xr full offered", immersiveOffered({true,true,true}), 1);
  ck("xr no runtime", immersiveOffered({false,true,true}), 0);
  ck("xr no prim binding", immersiveOffered({true,false,true}), 0);
  ck("xr no head pose", immersiveOffered({true,true,false}), 0);
  ck("xr none", immersiveOffered({false,false,false}), 0);
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan all", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan missing 0", planOk(0,1,1,1,1,1,1,1,1,1), 0);
  ck("plan missing 1", planOk(1,0,1,1,1,1,1,1,1,1), 0);
  ck("plan missing 2", planOk(1,1,0,1,1,1,1,1,1,1), 0);
  ck("plan missing 3", planOk(1,1,1,0,1,1,1,1,1,1), 0);
  ck("plan missing 4", planOk(1,1,1,1,0,1,1,1,1,1), 0);
  ck("plan missing 5", planOk(1,1,1,1,1,0,1,1,1,1), 0);
  ck("plan missing 6", planOk(1,1,1,1,1,1,0,1,1,1), 0);
  ck("plan missing 7", planOk(1,1,1,1,1,1,1,0,1,1), 0);
  ck("plan missing 8", planOk(1,1,1,1,1,1,1,1,0,1), 0);
  ck("plan missing 9", planOk(1,1,1,1,1,1,1,1,1,0), 0);

  { Slice full[]={{Arch::X64,SliceKind::Base,true},{Arch::X64,SliceKind::Filament,true},{Arch::Arm64,SliceKind::Base,true},{Arch::Arm64,SliceKind::Filament,true}};
    ck("all slices ok", requireAllSlices(full,4,true).ok, 1);
    ck("all slices no missing", requireAllSlices(full,4,true).missing.empty(), 1);
    ck("pin bump not required", pinBumpRequired(requireAllSlices(full,4,true)), 0);
    Slice noArmBase[]={{Arch::X64,SliceKind::Base,true},{Arch::X64,SliceKind::Filament,true},{Arch::Arm64,SliceKind::Filament,true}};
    ck("missing arm base fails", requireAllSlices(noArmBase,3,true).ok, 0);
    ck("missing named arm base", requireAllSlices(noArmBase,3,true).missing=="linuxArm64/base", 1);
    ck("pin bump required", pinBumpRequired(requireAllSlices(noArmBase,3,true)), 1);
    Slice noX64Fil[]={{Arch::X64,SliceKind::Base,true},{Arch::Arm64,SliceKind::Base,true},{Arch::Arm64,SliceKind::Filament,true}};
    ck("missing x64 filament named", requireAllSlices(noX64Fil,3,true).missing=="linuxX64/filament", 1);
    Slice absent[]={{Arch::X64,SliceKind::Base,false},{Arch::X64,SliceKind::Filament,true},{Arch::Arm64,SliceKind::Base,true},{Arch::Arm64,SliceKind::Filament,true}};
    ck("present false fails", requireAllSlices(absent,4,true).ok, 0);
    ck("empty fails closed", requireAllSlices(full,0,true).ok, 0);
    ck("requireAll false still enforced", requireAllSlices(noArmBase,3,false).ok, 0);
  }
  { Metadata m{Arch::X64,true,true,true,false,true};
    ck("metadata x64 valid", metadataValid(m), 1);
    m.arch=Arch::Arm64; ck("metadata arm valid", metadataValid(m), 1);
    m.arch=Arch::Unknown; ck("metadata unknown arch", metadataValid(m), 0);
    m={Arch::X64,false,true,true,false,true}; ck("metadata no categories", metadataValid(m), 0);
    m={Arch::X64,true,false,true,false,true}; ck("metadata no icon", metadataValid(m), 0);
    m={Arch::X64,true,true,false,false,true}; ck("metadata no exec", metadataValid(m), 0);
    m={Arch::X64,true,true,true,true,true}; ck("metadata foreign keys refused", metadataValid(m), 0);
    m={Arch::X64,true,true,true,false,false}; ck("metadata floors undeclared", metadataValid(m), 0);
  }
  { int64_t v=0; ck("abi constant cycle", lp_c605_multibuild_constant(1,&v)==LP_OK && v==605, 1);
    ck("abi constant files", lp_c605_multibuild_constant(2,&v)==LP_OK && v==34, 1);
    ck("abi constant bad", lp_c605_multibuild_constant(99,&v)==LP_INVALID_ARGUMENT, 1);
    ck("abi constant null", lp_c605_multibuild_constant(1,nullptr)==LP_INVALID_ARGUMENT, 1);
    const char* s=nullptr; ck("abi string header", lp_c605_multibuild_string(0,&s)==LP_OK && std::string(s).find("MultiplatformBuildConfig")!=std::string::npos, 1);
    ck("abi string bad", lp_c605_multibuild_string(9,&s)==LP_INVALID_ARGUMENT, 1);
    int32_t d=0; for(int k=0;k<4;k++){ ck("abi decision", lp_c605_multibuild_decision(k,&d)==LP_OK && d==1, 1); }
    ck("abi decision bad", lp_c605_multibuild_decision(9,&d)==LP_INVALID_ARGUMENT, 1);
    ck("abi plan all", lp_c605_multibuild_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK && d==1, 1);
    ck("abi plan missing", lp_c605_multibuild_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK && d==0, 1);
  }

  std::printf("multiplatform_build_config: %d ok, %d fail\n", ok, fail);
  return fail?1:0; }
