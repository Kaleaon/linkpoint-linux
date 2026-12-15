/* Mirror cycle 606 harness: FocusWrappers. */
#include <cmath>
#include <cstdio>
#include <string>
#include "linkpoint_linux/FocusWrappers.h"
#include "linkpoint_base.h"
using namespace linkpoint::focuswrap;
static int ok=0, fail=0;
static void ck(const char* n,long long got,long long want){ if(got==want){ok++;std::printf("  [ok] %s\n",n);} else {fail++;std::printf("  [FAIL] %s got=%lld want=%lld\n",n,got,want);} }
int main(){
  ck("cycle", kCycle, 606);
  ck("origin files", kOriginFiles, 34);
  ck("origin +892", kOriginAdditions, 892);
  ck("origin -259", kOriginDeletions, 259);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("default ring x10", (long long)(kDefaultRingWidth*10), 20);
  ck("default halo x10", (long long)(kDefaultHaloWidth*10), 10);
  ck("max ring", (long long)kMaxRingWidth, 8);
  ck("max halo", (long long)kMaxHaloWidth, 4);
  ck("corner radius", (long long)kDefaultCornerRadius, 8);
  ck("apple window radius", kAppleWindowRadius, 12);
  ck("total default", (long long)(totalStrokeWidth()*10), 40);
  ck("total 3/1.5", (long long)(totalStrokeWidth(3.0,1.5)*10), 60);
  ck("total -2/0", (long long)(totalStrokeWidth(-2.0,0.0)*10), 40);
  ck("total nan/inf", (long long)(totalStrokeWidth(NAN,INFINITY)*10), 40);
  ck("total 100/100", (long long)(totalStrokeWidth(100.0,100.0)*10), 160);
  ck("total 8/4", (long long)(totalStrokeWidth(8.0,4.0)*10), 160);
  ck("total 2/1", (long long)(totalStrokeWidth(2.0,1.0)*10), 40);
  ck("total 1/0.5 floored", (long long)(totalStrokeWidth(1.0,0.5)*10), 40);
  ck("total 5/2", (long long)(totalStrokeWidth(5.0,2.0)*10), 90);
  ck("total -inf/-inf", (long long)(totalStrokeWidth(-INFINITY,-INFINITY)*10), 40);
  ck("san default ring", (long long)(sanitizedWidths(2.0,1.0).ring*10), 20);
  ck("san default halo", (long long)(sanitizedWidths(2.0,1.0).halo*10), 10);
  ck("san clamp hi ring", (long long)(sanitizedWidths(100.0,100.0).ring*10), 80);
  ck("san clamp hi halo", (long long)(sanitizedWidths(100.0,100.0).halo*10), 40);
  ck("san floor ring", (long long)(sanitizedWidths(0.0,0.0).ring*10), 20);
  ck("san floor halo", (long long)(sanitizedWidths(0.0,0.0).halo*10), 10);
  ck("san nan ring", (long long)(sanitizedWidths(NAN,NAN).ring*10), 20);
  ck("san nan halo", (long long)(sanitizedWidths(NAN,NAN).halo*10), 10);
  ck("san mid ring", (long long)(sanitizedWidths(3.5,1.5).ring*10), 35);
  ck("san mid halo", (long long)(sanitizedWidths(3.5,1.5).halo*10), 15);
  ck("corner 12", (long long)cornerRadius(12.0), 12);
  ck("corner 0", (long long)cornerRadius(0.0), 0);
  ck("corner neg", (long long)cornerRadius(-3.0), 8);
  ck("corner nan", (long long)cornerRadius(NAN), 8);
  ck("hdr none", resolvedHeaderFocus(false,false), 0);
  ck("hdr kb", resolvedHeaderFocus(true,false), 1);
  ck("hdr a11y", resolvedHeaderFocus(false,true), 1);
  ck("hdr both", resolvedHeaderFocus(true,true), 1);
  ck("prov none", (long long)headerFocus(false,false), 0);
  ck("prov kb", (long long)headerFocus(true,false), 1);
  ck("prov a11y", (long long)headerFocus(false,true), 2);
  ck("prov both", (long long)headerFocus(true,true), 3);
  ck("suppress with ring", shouldSuppressSystemFocusEffect(true), 1);
  ck("no suppress without ring", shouldSuppressSystemFocusEffect(false), 0);
  ck("native suppress ok", suppressNativeFocusRect(true,true,true), 1);
  ck("native no painter", suppressNativeFocusRect(false,true,true), 0);
  ck("native disabled", suppressNativeFocusRect(true,false,true), 0);
  ck("native hidden", suppressNativeFocusRect(true,true,false), 0);
  ck("app-wide refused", appWideSuppressionAllowed(), 0);
  ck("wrapper ring Button", wrapperRendersRing(Wrapper::Button), 1);
  ck("wrapper suppress Button", wrapperSuppressesNative(Wrapper::Button), 1);
  ck("wrapper ring Surface", wrapperRendersRing(Wrapper::Surface), 1);
  ck("wrapper suppress Surface", wrapperSuppressesNative(Wrapper::Surface), 1);
  ck("wrapper ring Header", wrapperRendersRing(Wrapper::Header), 1);
  ck("wrapper suppress Header", wrapperSuppressesNative(Wrapper::Header), 1);
  ck("bare no ring", wrapperRendersRing(Wrapper::Bare), 0);
  ck("bare no suppress", wrapperSuppressesNative(Wrapper::Bare), 0);
  ck("surface valid", surfaceValid({true,true,true}), 1);
  ck("surface no focus", surfaceValid({false,true,true}), 0);
  ck("surface no name", surfaceValid({true,false,true}), 0);
  ck("surface no activation", surfaceValid({true,true,false}), 0);
  ck("header valid", headerValid({true,true,true}), 1);
  ck("header no role", headerValid({true,false,true}), 0);
  ck("header no ring", headerValid({true,true,false}), 0);
  ck("zero shift inset", zeroLayoutShift(true,false), 1);
  ck("layout reserve refused", zeroLayoutShift(true,true), 0);
  ck("non-inset refused", zeroLayoutShift(false,false), 0);
  ck("audit bare focusable", (long long)auditLine("x.focusable()",false,false), 1);
  ck("audit bare paired same scope", (long long)auditLine("x.focusable()",true,false), 0);
  ck("audit suppressed no ring", (long long)auditLine("x.focusEffectDisabled(true)",false,false), 2);
  ck("audit suppressed paired", (long long)auditLine("x.focusEffectDisabled(true)",true,false), 0);
  ck("audit policy file exempt", (long long)auditLine("x.focusable()",false,true), 0);
  ck("audit adoption ring", (long long)auditLine("linkpointFocusRing(isFocused: f)",false,false), 3);
  ck("audit adoption header", (long long)auditLine("linkpointFocusableHeader(isFocused: f)",false,false), 3);
  ck("audit adoption surface", (long long)auditLine("linkpointFocusableSurface()",false,false), 3);
  ck("audit adoption button", (long long)auditLine("LinkpointFocusableButtonStyle()",false,false), 3);
  ck("audit adoption linux", (long long)auditLine("installFocusRing(w)",false,false), 3);
  ck("audit qt bare", (long long)auditLine("w->setFocusPolicy(Qt::StrongFocus)",false,false), 1);
  ck("audit clean line", (long long)auditLine("label.setText(name)",false,false), 0);
  ck("window pairing refused", windowPairingAllowed(), 0);
  ck("defects not copied", defectsNotCopied(), 1);
  { int64_t v=0; ck("abi constant cycle", lp_c606_focuswrap_constant(1,&v)==LP_OK && v==606, 1);
    ck("abi constant files", lp_c606_focuswrap_constant(2,&v)==LP_OK && v==34, 1);
    ck("abi constant bad", lp_c606_focuswrap_constant(99,&v)==LP_INVALID_ARGUMENT, 1);
    ck("abi constant null", lp_c606_focuswrap_constant(1,nullptr)==LP_INVALID_ARGUMENT, 1);
    const char* s=nullptr; ck("abi string header", lp_c606_focuswrap_string(0,&s)==LP_OK && std::string(s).find("FocusWrappers")!=std::string::npos, 1);
    ck("abi string bad", lp_c606_focuswrap_string(9,&s)==LP_INVALID_ARGUMENT, 1);
    int32_t d=0; for(int k=0;k<4;k++){ ck("abi decision", lp_c606_focuswrap_decision(k,&d)==LP_OK && d==1, 1); }
    ck("abi decision bad", lp_c606_focuswrap_decision(9,&d)==LP_INVALID_ARGUMENT, 1);
    ck("abi plan all", lp_c606_focuswrap_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK && d==1, 1);
    ck("abi plan missing", lp_c606_focuswrap_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK && d==0, 1);
  }
  std::printf("focus_wrappers: %d ok, %d fail\n", ok, fail);
  return fail?1:0; }
