/* rlva_engine_harness — mirror cycle 456.
 * Android PR #114 RLVa (merge ed89d920, feature
 * ec4793eb, HEAD 5cec0993): RlvaSharedFolderAnd
 * VisionTest + RlvaUiGatesTest cases as vectors
 * over the real RlvaEngine.h plus the C456
 * contract. No Qt/session surface in src/ yet;
 * no socket verb. CONTRACT CHECK ONLY. */
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/RlvaEngine.h"
using namespace linkpoint::rlva;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void ckf(const char* n, double got, double want) {
  checks++; int ok = std::fabs(got - want) < 1e-3;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %f want %f\n", got, want);
    failures++; } }
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got [%s] want [%s]\n",
    got.c_str(), want); failures++; } }
static std::string slurp(const std::string& p) {
  std::ifstream in(p); std::stringstream ss;
  ss << in.rdbuf(); return ss.str(); }
static int has(const std::string& h, const char* n) {
  return h.find(n) != std::string::npos ? 1 : 0; }

static Inventory sample() {
  Inventory inv; inv.hasRoot = true; inv.rootId = "root";
  inv.folders = {
    {"root","0","My Inventory"}, {"rlv","root","#RLV"},
    {"outfits","rlv","Outfits"}, {"formal","outfits","Formal"},
    {"casual","outfits","Casual"}, {"dot","rlv",".Private"},
    {"inside","dot","SecretFormal"}, {"empty","rlv","Empty"}};
  inv.items["formal"] = {
    {"shirt","formal","Silk Shirt",5,"a1"},
    {"jacket","formal","Velvet Jacket",5,"a2"},
    {"note","formal","Readme",7,"a3"}};
  inv.items["casual"] = {
    {"cuff","casual","Wrist Cuff",6,"a4"},
    {"shoes","casual","Boots",5,"a5"}};
  inv.items["dot"] = {{"hidden","dot","Hidden Collar",6,"a6"}};
  return inv; }

int main() {
  /* C456 contract constants/strings */
  { const int64_t want[] = {17,1417,74,470,185,44,331,97,
      10,94,150,120,6400,31,38,128,0};
    for (int i = 0; i < 17; i++) { int64_t v = -1;
      ck("const rc", lp_c456_rlva_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c456_rlva_constant(17, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c456_rlva_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 34; i++) {
      ck("str rc", lp_c456_rlva_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c456_rlva_string(34, &s),
      LP_INVALID_ARGUMENT);
    lp_c456_rlva_string(0, &s); cks("root name", s, "#RLV");
    lp_c456_rlva_string(18, &s); cks("anon name", s, "A resident");
    lp_c456_rlva_string(33, &s);
    cks("harness name", s, "rlva_engine_harness"); }
  /* C ABI pure functions */
  { double a; ck("alpha rc", lp_c456_sphere_alpha(
      1,1,5,0.1,0.8,3,&a), LP_OK); ckf("alpha mid", a, 0.45);
    lp_c456_sphere_alpha(0,1,5,0.1,0.8,3,&a);
    ckf("alpha inactive", a, 0);
    ck("alpha null", lp_c456_sphere_alpha(
      1,0,1,0,1,0,nullptr), LP_INVALID_ARGUMENT);
    double d, lo, hi;
    lp_c456_camera_clamp(1,2,1,5,7.5,&d,&lo,&hi);
    ckf("clamp hi", d, 5); ckf("clamp lo bound", lo, 2);
    ckf("clamp hi bound", hi, 5);
    lp_c456_camera_clamp(0,0,0,0,100,&d,&lo,&hi);
    ckf("clamp max64", d, 64); ckf("clamp min1.2", lo, 1.2);
    lp_c456_camera_clamp(1,10,1,5,7,&d,&lo,&hi);
    ckf("clamp min>max lo=hi", lo, 5); ckf("clamp min>max", d, 5);
    int32_t mode;
    lp_c456_camera_zoom(1,2,1,5,5,0,10,&d,&mode);
    ckf("zoom capped", d, 5); ck("zoom orbit", mode, 0);
    lp_c456_camera_zoom(1,2,1,5,5,0,-10,&d,&mode);
    ckf("zoom floored", d, 2); ck("zoom no mouselook", mode, 0);
    lp_c456_camera_zoom(0,0,0,0,1.2,0,-1,&d,&mode);
    ck("zoom mouselook", mode, 1);
    lp_c456_camera_zoom(0,0,1,0.0,0,1,1,&d,&mode);
    ck("zoom hi0 stays mouselook", mode, 1);
    lp_c456_camera_zoom(1,3,1,4,0,1,1,&d,&mode);
    ckf("zoom exit clamped 2.5->3", d, 3); ck("zoom exit", mode, 0);
    ck("zoom bad mode", lp_c456_camera_zoom(
      0,0,0,0,1,2,1,&d,&mode), LP_INVALID_ARGUMENT);
    int32_t ok;
    lp_c456_touch_allowed(1,1.5,5,0,&ok); ck("touch far", ok, 0);
    lp_c456_touch_allowed(1,1.5,1.0,0,&ok); ck("touch near", ok, 1);
    lp_c456_touch_allowed(1,1.5,1.5005,0,&ok);
    ck("touch tolerance", ok, 1);
    lp_c456_touch_allowed(1,1.5,5,1,&ok); ck("touch hud", ok, 1);
    lp_c456_touch_allowed(0,0,500,0,&ok); ck("touch nolimit", ok, 1);
    int32_t dig;
    lp_c456_worn_digit(0,0,&dig); ck("digit 0", dig, 0);
    lp_c456_worn_digit(2,0,&dig); ck("digit 1", dig, 1);
    lp_c456_worn_digit(2,1,&dig); ck("digit 2", dig, 2);
    lp_c456_worn_digit(2,2,&dig); ck("digit 3", dig, 3);
    ck("digit bad", lp_c456_worn_digit(1,2,&dig),
      LP_INVALID_ARGUMENT);
    int32_t v;
    lp_c456_is_hud(30,&v); ck("hud 30 no", v, 0);
    lp_c456_is_hud(31,&v); ck("hud 31", v, 1);
    lp_c456_is_hud(38,&v); ck("hud 38", v, 1);
    lp_c456_is_hud(39,&v); ck("hud 39 no", v, 0);
    lp_c456_attach_point(1,&v); ck("attach replace 0", v, 0);
    lp_c456_attach_point(0,&v); ck("attach over 0x80", v, 128);
    lp_c456_rlva_plan(1,1,1,1,1,1,1,1,1,&ok);
    ck("plan ok", ok, 1);
    for (int i = 0; i < 9; i++) {
      int32_t a9[9] = {1,1,1,1,1,1,1,1,1}; a9[i] = 0;
      lp_c456_rlva_plan(a9[0],a9[1],a9[2],a9[3],a9[4],
        a9[5],a9[6],a9[7],a9[8],&ok);
      ck("plan each required", ok, 0); } }
  /* Shared folder lookup + getinvworn (Android exact) */
  { Engine rlva(true); Inventory inv = sample();
    ck("resolve root", rlva.resolveSharedFolder(inv,"")!=nullptr,1);
    cks("resolve formal",
      rlva.resolveSharedFolder(inv,"outfits/formal")->name,
      "Formal");
    ck("resolve dot null",
      rlva.resolveSharedFolder(inv,".Private")==nullptr,1);
    ck("resolve inside dot null",
      rlva.resolveSharedFolder(inv,".Private/SecretFormal")
        ==nullptr,1);
    ck("resolve missing null",
      rlva.resolveSharedFolder(inv,"Nope")==nullptr,1);
    cks("getinv root",
      rlva.querySharedFolderReply(inv,"",false,{}),
      "Empty,Outfits");
    cks("getinv outfits",
      rlva.querySharedFolderReply(inv,"Outfits",false,{}),
      "Casual,Formal");
    cks("getinv missing",
      rlva.querySharedFolderReply(inv,"Nope",false,{}), "");
    cks("getinvworn none",
      rlva.querySharedFolderReply(inv,"",true,{}),
      "|01,Empty|00,Outfits|01");
    cks("getinvworn partial",
      rlva.querySharedFolderReply(inv,"Outfits",true,{"shirt"}),
      "|02,Casual|10,Formal|20");
    cks("getinvworn formal all",
      rlva.querySharedFolderReply(inv,"Outfits",true,
        {"shirt","jacket"}), "|02,Casual|10,Formal|30");
    cks("getinvworn all",
      rlva.querySharedFolderReply(inv,"",true,
        {"shirt","jacket","cuff","shoes"}),
      "|03,Empty|00,Outfits|03");
    /* worn via link target id */
    cks("getinvworn link target",
      rlva.querySharedFolderReply(inv,"Outfits",true,{"a1"}),
      "|02,Casual|10,Formal|20");
    cks("findfolder &&",
      rlva.findSharedFolderPath(inv,"outfits&&form"),
      "Outfits/Formal");
    cks("findfolder dot excluded",
      rlva.findSharedFolderPath(inv,"secret"), "");
    cks("findfolder empty criteria",
      rlva.findSharedFolderPath(inv,""), "");
    cks("findfolder casual",
      rlva.findSharedFolderPath(inv,"CASUAL"), "Outfits/Casual");
    /* collect: recursive vs not, dot excluded */
    auto rec = rlva.collectSharedFolderItems(inv,"Outfits",true);
    ck("collect recursive count", (long long)rec.size(), 4);
    auto flat = rlva.collectSharedFolderItems(inv,"Outfits",false);
    ck("collect flat count", (long long)flat.size(), 0);
    auto formal = rlva.collectSharedFolderItems(
      inv,"Outfits/Formal",false);
    ck("collect formal count", (long long)formal.size(), 2);
    cks("collect formal path", formal[0].first, "outfits/formal");
    auto rootRec = rlva.collectSharedFolderItems(inv,"",true);
    ck("collect root recursive no dot",
      (long long)rootRec.size(), 4);
    ck("collect missing empty",
      (long long)rlva.collectSharedFolderItems(inv,"Nope",true)
        .size(), 0);
    cks("format reply plain",
      Engine::formatSharedFolderReply(
        {"Outfits",".Private","Empty"}, false), "Empty,Outfits");
    cks("format reply worn",
      Engine::formatSharedFolderReply({"Outfits"}, true),
      "|00,Outfits|00"); }
  /* Effects parse + folder locks (Android exact) */
  { Engine rlva(true);
    auto eff = rlva.processCommand("collar","Collar",
      "@findfolder:outfits&&formal=77,attach:Outfits/Formal=force,"
      "attachover:Outfits/Casual=force,detach:Outfits/Formal=force");
    ck("effects count", (long long)eff.size(), 4);
    ck("findfolder kind", (long long)eff[0].kind,
      (long long)EffectKind::FindSharedFolder);
    ck("findfolder channel", eff[0].channel, 77);
    cks("findfolder criteria", eff[0].message, "outfits&&formal");
    ck("attach kind", (long long)eff[1].kind,
      (long long)EffectKind::AttachSharedFolder);
    ck("attach recursive", eff[1].recursive, 0);
    ck("attach replace", eff[1].replaceExisting, 1);
    ck("attachover replace", eff[2].replaceExisting, 0);
    ck("detach kind", (long long)eff[3].kind,
      (long long)EffectKind::DetachSharedFolder);
    auto eff2 = rlva.processCommand("collar","Collar",
      "@attachall:A=force,attachallover:B=FORCE,detachall:C=force,"
      "getinvworn:D=9,getinv=3");
    ck("attachall recursive", eff2[0].recursive, 1);
    ck("attachall replace", eff2[0].replaceExisting, 1);
    ck("attachallover recursive", eff2[1].recursive, 1);
    ck("attachallover replace", eff2[1].replaceExisting, 0);
    ck("detachall recursive", eff2[2].recursive, 1);
    ck("getinvworn worn flag", eff2[3].includeWornState, 1);
    ck("getinv channel", eff2[4].channel, 3);
    ck("can detach before lock",
      rlva.canDetachSharedFolder("Outfits/Formal"), 1);
    rlva.processCommand("collar","Collar",
      "@detach:Outfits=n,attach:Outfits/Casual=n");
    ck("detach lock parent", rlva.canDetachSharedFolder("Outfits"),0);
    ck("detach lock child",
      rlva.canDetachSharedFolder("Outfits/Formal"), 0);
    ck("folder locked", rlva.isFolderLocked("Outfits/Formal"), 1);
    ck("attach lock casual",
      rlva.canAttachSharedFolder("Outfits/Casual"), 0);
    ck("attach formal free",
      rlva.canAttachSharedFolder("Outfits/Formal"), 1);
    rlva.processCommand("collar","Collar",
      "@detach:Outfits=y,attach:Outfits/Casual=y");
    ck("detach unlocked",
      rlva.canDetachSharedFolder("Outfits/Formal"), 1);
    ck("attach unlocked",
      rlva.canAttachSharedFolder("Outfits/Casual"), 1);
    ck("folder unlocked", rlva.isFolderLocked("Outfits/Formal"),0);
    /* sharedwear/sharedunwear global + prefix */
    rlva.processCommand("c2","C2","@sharedwear=n");
    ck("sharedwear global", rlva.canAttachSharedFolder("A/B"), 0);
    rlva.processCommand("c2","C2","@sharedwear=y,sharedunwear:A=n");
    ck("sharedwear cleared", rlva.canAttachSharedFolder("A/B"), 1);
    ck("sharedunwear prefix", rlva.canDetachSharedFolder("A/B"), 0);
    ck("sharedunwear other", rlva.canDetachSharedFolder("X"), 1);
    /* non-force attachover maps to attach restriction */
    rlva.processCommand("c3","C3","@attachover:Outfits=n");
    ck("attachover=n locks attach",
      rlva.canAttachSharedFolder("Outfits/Formal"), 0);
    rlva.clearAll();
    ck("clear unlocks", rlva.canAttachSharedFolder("Outfits"), 1); }
  /* Opt-in, gates, exceptions, sphere (Android exact) */
  { Engine rlva(false);
    rlva.processCommand("collar","Collar",
      "@showinv=n,showworldmap=n,tplure=n,fartouch:1.5=n,"
      "setenv=n,setsphere=n");
    ck("disabled showinv", rlva.canOpenInventory(), 1);
    ck("disabled map", rlva.canOpenWorldMap(), 1);
    ck("disabled tplure", rlva.canAcceptTeleportLure("x"), 1);
    float v; ck("disabled fartouch", rlva.maxTouchDistance(&v), 0);
    ck("disabled setenv", rlva.canSetEnvironment(), 1);
    ck("disabled sphere", rlva.visionSphereState().active, 0);
    ck("disabled count", rlva.activeCount(), 0);
    rlva.enabled = true;
    rlva.processCommand("collar","Collar",
      "@showinv=n,showworldmap=n,tplure=n,tplure:trusted=add,"
      "fartouch:1.5=n,camdistmin:2.0=n,camdistmax:5.0=n,setenv=n,"
      "setsphere=n,setsphere_distmin:1.0=force,"
      "setsphere_distmax:5.0=force,setsphere_valuemin:0.1=force,"
      "setsphere_valuemax:0.8=force,setsphere_tint:0.2/0.0/0.4=force");
    ck("showinv locked", rlva.canOpenInventory(), 0);
    ck("map locked", rlva.canOpenWorldMap(), 0);
    ck("tplure stranger", rlva.canAcceptTeleportLure("stranger"),0);
    ck("tplure trusted exception",
      rlva.canAcceptTeleportLure("trusted"), 1);
    ck("tplure no sender", rlva.canAcceptTeleportLure(), 0);
    ck("fartouch has", rlva.maxTouchDistance(&v), 1);
    ckf("fartouch 1.5", v, 1.5);
    ck("cammin has", rlva.minCameraDistance(&v), 1);
    ckf("cammin 2", v, 2.0);
    ck("cammax has", rlva.maxCameraDistance(&v), 1);
    ckf("cammax 5", v, 5.0);
    ck("setenv locked", rlva.canSetEnvironment(), 0);
    auto lim = rlva.cameraLimits();
    ckf("rig clamp 7.5->5", lim.clampDistance(7.5f), 5.0);
    ckf("rig zoom cap", lim.zoom(5,0,10).first, 5.0);
    ckf("rig zoom floor", lim.zoom(5,0,-10).first, 2.0);
    auto sphere = rlva.visionSphereState();
    ck("sphere active", sphere.active, 1);
    ckf("sphere tint r", sphere.tintRed, 0.2);
    ckf("sphere tint b", sphere.tintBlue, 0.4);
    ckf("sphere alpha dmin", sphere.computeOverlayAlpha(1), 0.1);
    ckf("sphere alpha mid", sphere.computeOverlayAlpha(3), 0.45);
    ckf("sphere alpha dmax", sphere.computeOverlayAlpha(5), 0.8);
    rlva.clearAll();
    ck("clear showinv", rlva.canOpenInventory(), 1);
    ck("clear tplure", rlva.canAcceptTeleportLure("stranger"), 1);
    ck("clear fartouch", rlva.maxTouchDistance(&v), 0);
    ck("clear cammin", rlva.minCameraDistance(&v), 0);
    ck("clear cammax", rlva.maxCameraDistance(&v), 0);
    ck("clear setenv", rlva.canSetEnvironment(), 1);
    ck("clear sphere", rlva.visionSphereState().active, 0);
    ckf("clear alpha",
      rlva.visionSphereState().computeOverlayAlpha(5), 0); }
  /* UI-gate test vector: camdist + sphere, then clear */
  { Engine rlva(true);
    rlva.processCommand("blind","Blindfold",
      "@camdistmin:1.5=n,camdistmax:3.0=n,setsphere=n,"
      "setsphere_distmin:0.5=force,setsphere_distmax:3.0=force,"
      "setsphere_valuemax:0.9=force");
    auto lim = rlva.cameraLimits();
    ckf("blind clamp to 3", lim.clampDistance(7.5f), 3.0);
    ck("blind sphere", rlva.visionSphereState().active, 1);
    ck("blind alpha >0.8",
      rlva.visionSphereState().computeOverlayAlpha(3) > 0.8f, 1);
    rlva.clearAll();
    ck("blind cleared sphere", rlva.visionSphereState().active, 0);
    auto lim2 = rlva.cameraLimits();
    ckf("blind zoom after clear",
      lim2.zoom(3,0,5).first, 8.0); }
  /* More gates + normalize + aggregation + clear */
  { Engine rlva(true);
    rlva.processCommand("o1","Obj",
      "@shownames=n,showloc=n,showminimap=n,fly=n,tploc=n,"
      "sendim=n,sendim:friend=add,recvim=n");
    ck("shownames", rlva.canShowNames(), 0);
    ck("showloc", rlva.canShowLocation(), 0);
    ck("minimap", rlva.canShowMinimap(), 0);
    ck("fly", rlva.canFly(), 0);
    ck("tploc", rlva.canTeleportLocation(), 0);
    ck("teleportHome tploc", rlva.canTeleportHome(), 0);
    ck("sendim stranger", rlva.canSendIm("x"), 0);
    ck("sendim friend", rlva.canSendIm("friend"), 1);
    ck("recvim", rlva.canReceiveIm("friend"), 0);
    ck("sendchat free", rlva.canSendChat(0), 1);
    ck("sendchat nonzero always", rlva.canSendChat(5), 1);
    rlva.processCommand("o1","Obj","@sendchat=n");
    ck("sendchat locked", rlva.canSendChat(0), 0);
    ck("sendchat nonzero still", rlva.canSendChat(5), 1);
    /* normalize: /Outfits/Formal/ == outfits/formal */
    rlva.processCommand("o2","Obj2","@detach:/Outfits/=n");
    ck("normalize slashes",
      rlva.canDetachSharedFolder("outfits/formal"), 0);
    /* fartouch bare = 1.5, min across objects */
    Engine r2(true);
    r2.processCommand("a","A","@fartouch=n");
    float v; r2.maxTouchDistance(&v); ckf("fartouch bare", v, 1.5);
    r2.processCommand("b","B","@fartouch:0.5=n,camzoommax:4=n,"
      "camzoommin:1=n,camdistmax:9=n");
    r2.maxTouchDistance(&v); ckf("fartouch min", v, 0.5);
    r2.maxCameraDistance(&v); ckf("cammax min zoom alias", v, 4);
    r2.minCameraDistance(&v); ckf("cammin zoom alias", v, 1);
    /* sphere aggregation across objects */
    Engine r3(true);
    r3.processCommand("a","A","@setsphere:1/8=n,"
      "setsphere_valuemin:0.2=force");
    r3.processCommand("b","B","@setsphere=n,"
      "setsphere_distmax:4=force,setsphere_tint:1/0/0=force,"
      "setsphere_mode:2=force");
    auto agg = r3.visionSphereState();
    ck("agg active", agg.active, 1);
    ckf("agg distmin min", agg.distMinMeters, 0);
    ckf("agg distmax min", agg.distMaxMeters, 4);
    ckf("agg valuemin max", agg.valueMin, 0.2);
    ckf("agg tint last", agg.tintRed, 1);
    ck("agg mode last", agg.mode, 2);
    r3.processCommand("a","A","@setsphere=y");
    ck("sphere one released still active",
      r3.visionSphereState().active, 1);
    r3.releaseObject("b");
    ck("sphere all released", r3.visionSphereState().active, 0);
    /* setsphere single option = distmax, floor 0.1 */
    Engine r4(true);
    r4.processCommand("a","A","@setsphere:0.05=n");
    ckf("sphere single distmax floor",
      r4.visionSphereState().distMaxMeters, 0.1);
    r4.processCommand("a","A","@clear:sphere");
    ck("clear sphere option", r4.visionSphereState().active, 0);
    /* version / getstatus replies */
    auto eff = r4.processCommand("a","A",
      "@version=2222,versionnum=7,showinv=n,getstatus=9");
    ck("version effects", (long long)eff.size(), 3);
    cks("version string", eff[0].message,
      "RestrainedLove viewer v2.9.28 (Linkpoint RLVa 2.4.2)");
    cks("versionnum", eff[1].message, "2092800");
    cks("getstatus", eff[2].message, "/showinv");
    ck("active count", r4.activeCount(), 1);
    auto rest = r4.activeRestrictions();
    ck("restrictions size", (long long)rest.size(), 1);
    cks("restriction behaviour", rest[0].behaviour, "showinv");
    /* non-command ignored */
    ck("non-command", (long long)r4.processCommand(
      "a","A","hello").size(), 0); }
  /* File checks: header/docs/CMake, no Qt claim */
  { std::string hdr = slurp(
      "include/linkpoint_linux/RlvaEngine.h");
    ck("hdr exists", hdr.empty() ? 0 : 1, 1);
    const char* needles[] = {"canOpenInventory",
      "canOpenWorldMap","canAcceptTeleportLure",
      "canSetEnvironment","canAttachSharedFolder",
      "visionSphereState","querySharedFolderReply",
      "findSharedFolderPath","collectSharedFolderItems",
      "computeOverlayAlpha","isHudPoint","touchAllowed",
      "CONTRACT ONLY"};
    for (auto n : needles) ck("hdr needle", has(hdr, n), 1);
    std::string cm = slurp("CMakeLists.txt");
    ck("cmake target", has(cm, "rlva_engine_harness"), 1);
    ck("cmake hdr", has(cm, "RlvaEngine.h"), 1);
    std::string doc = slurp("docs/C456-RLVA-PARAMETERS.md");
    ck("doc exists", doc.empty() ? 0 : 1, 1);
    ck("doc D-C456", has(doc, "D-C456-1"), 1);
    ck("doc emergency", has(doc, "Emergency Clear"), 1);
    std::string base = slurp("include/linkpoint_base.h");
    ck("base C456", has(base, "lp_c456_rlva_plan"), 1); }
  std::printf("%s: %d checks, %d failures\n",
    failures ? "FAIL" : "PASS", checks, failures);
  return failures ? 1 : 0; }
