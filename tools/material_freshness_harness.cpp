/* Mirror cycle 466: PR #120 material pre-compile + freshness. */
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/MaterialFreshness.h"
using namespace linkpoint::matfresh;
namespace fs = std::filesystem;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const std::string&p){std::ifstream f(p,std::ios::binary);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 ck("canonical 20",kCanonicalCount==20);
 ck("direct 13",kDirectLoadCount==13);
 ck("fallback 7",kFallbackCount==7);
 ck("direct+fallback=canonical",kDirectLoadCount+kFallbackCount==kCanonicalCount);
 ck("duplicates removed 12",kDuplicatesRemoved==12);
 ck("renamed in 3",kRenamedIn==3);
 ck("local mats 3",kLocalMatCount==3);
 ck("matc version 81",kMatcVersion==81);
 ck("tests repointed 10",kTestsRepointed==10);
 ck("filament 1.81.0",std::string(kFilamentVersion)=="1.81.0");
 ck("tarball sha256 pinned",std::string(kTarballSha256)=="ce4ee046c9ed7254448bca2a08fd25afce5481ec48d8c457391d19bfddda3a1f");
 ck("cache key pinned",std::string(kCacheKey)=="filament-matc-linux-1.81.0-ce4ee046");
 ck("android flags mobile gles+vulkan",has(kAndroidFlags,"--platform=mobile")&&has(kAndroidFlags,"--api=opengl")&&has(kAndroidFlags,"--api=vulkan")&&has(kAndroidFlags,"--optimize-size"));
 ck("linux flags desktop vulkan only",has(kLinuxFlags,"--platform=desktop")&&has(kLinuxFlags,"--api=vulkan")&&!has(kLinuxFlags,"mobile")&&!has(kLinuxFlags,"opengl"));
 /* canonical table */
 std::set<std::string> names; int direct=0,fallback=0,local=0;
 for(auto&e:kCanonical){names.insert(e.name);
   if(e.mode==LoadMode::Direct)++direct; else ++fallback;
   if(e.local)++local;
   ck(std::string("canonical ")+e.name,find(e.name)==&e);
   ck(std::string("no prefer-source ")+e.name,!prefersSource(e.mode));}
 ck("names unique 20",(int)names.size()==20);
 ck("table direct 13",direct==13);
 ck("table fallback 7",fallback==7);
 ck("table local 3",local==3);
 ck("unknown material absent",find("nope")==nullptr);
 /* the 8 preferSourceOverAsset removals are direct now */
 for(const char*n:{"prim_blend","particle","particle_add","sky","water","underwater","clouds","stars"})
   ck(std::string("direct after removal ")+n,find(n)&&find(n)->mode==LoadMode::Direct);
 for(const char*n:{"beacon","prim_lit_skinned","prim_lit_skinned_mask","prim_unlit_skinned","aurora_sky","god_rays","weather_precip"})
   ck(std::string("fallback only ")+n,find(n)&&find(n)->mode==LoadMode::Fallback);
 for(const char*n:{"prim_lit_skinned_mask","prim_unlit_skinned","weather_precip"})
   ck(std::string("local subset ")+n,find(n)&&find(n)->local);
 /* version check semantics */
 ck("expected 81 from 1.81.0",expectedMatcVersion("1.81.0")==81);
 ck("expected 53 from 1.53.4",expectedMatcVersion("1.53.4")==53);
 ck("expected rejects bare",expectedMatcVersion("81")==-1);
 ck("expected rejects alpha minor",expectedMatcVersion("1.x.0")==-1);
 ck("match exact",matcVersionMatches("1.81.0","81"));
 ck("match strips whitespace",matcVersionMatches("1.81.0"," 81\n"));
 ck("mismatch old matc",!matcVersionMatches("1.81.0","53"));
 ck("mismatch empty",!matcVersionMatches("1.81.0",""));
 ck("mismatch garbage",!matcVersionMatches("1.81.0","v81"));
 /* include expansion predicate */
 std::string t;
 ck("include plain",includeTarget("//!include atmosphere.glsl",&t)&&t=="atmosphere.glsl");
 ck("include indented",includeTarget("  //!include a/b.glsl  ",&t)&&t=="a/b.glsl");
 ck("include tab",includeTarget("//!include\tx.glsl",&t)&&t=="x.glsl");
 ck("include needs token",!includeTarget("//!include",&t));
 ck("include one token only",!includeTarget("//!include a.glsl b.glsl",&t));
 ck("include marker exact",!includeTarget("//!includes a.glsl",&t));
 ck("plain line not include",!includeTarget("material {",&t));
 ck("comment not include",!includeTarget("// include a.glsl",&t));
 /* freshness gate table */
 ck("gate fresh",gate(1,1,3,1,1,1)==Gate::Fresh);
 ck("gate script not exec",gate(0,1,3,1,1,1)==Gate::ScriptNotExec);
 ck("gate version mismatch",gate(1,0,3,1,1,1)==Gate::VersionMismatch);
 ck("gate no sources",gate(1,1,0,1,1,1)==Gate::NoSources);
 ck("gate compile failed",gate(1,1,3,0,1,1)==Gate::CompileFailed);
 ck("gate diff dirty stale",gate(1,1,3,1,0,1)==Gate::DiffDirty);
 ck("gate porcelain untracked stale",gate(1,1,3,1,1,0)==Gate::PorcelainDirty);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1));
 for(int i=0;i<8;i++){int32_t f[8]={1,1,1,1,1,1,1,1};f[i]=0;
   ck("plan rejects missing flag "+std::to_string(i),!planOk(f[0],f[1],f[2],f[3],f[4],f[5],f[6],f[7]));}
 /* real tree: script + docs + sources + compiled bundles */
 std::string script=readf("tools/compile_materials.sh");
 ck("script present",!script.empty());
 ck("script executable",(fs::status("tools/compile_materials.sh").permissions()&fs::perms::owner_exec)!=fs::perms::none);
 ck("script pins 1.81.0",has(script,"FILAMENT_VERSION=\"1.81.0\""));
 ck("script desktop vulkan",has(script,"--platform=desktop")&&has(script,"--api=vulkan")&&has(script,"--optimize-size"));
 ck("script never mobile",!has(script,"\n        --platform=mobile"));
 ck("script version check",has(script,"EXPECTED_MATC_VERSION")&&has(script,"cut -d. -f2"));
 ck("script include expansion",has(script,"expand_includes")&&has(script,"INCLUDE_DIR"));
 ck("script missing include hard error",has(script,"not found"));
 ck("script zero sources hard error",has(script,"No .mat files found"));
 ck("script sha pinned",has(script,kTarballSha256));
 ck("script cache key pinned",has(script,kCacheKey));
 ck("script gate diff",has(script,"git diff --exit-code -- materials/compiled"));
 ck("script gate porcelain",has(script,"git status --porcelain -- materials/compiled"));
 std::string readme=readf("materials/README.md");
 ck("materials readme present",!readme.empty());
 ck("readme canonical only home",has(readme,"only home"));
 ck("readme never copy mobile",has(readme,"Never copy those mobile"));
 ck("readme no CI claim",has(readme,"no CI claim"));
 ck("readme local subset honest",has(readme,"remaining 17"));
 int mats=0,filamats=0;
 for(auto&e:fs::directory_iterator("materials"))
   if(e.path().extension()==".mat")++mats;
 for(auto&e:fs::directory_iterator("materials/compiled"))
   if(e.path().extension()==".filamat")++filamats;
 ck("materials dir 3 .mat",mats==3);
 ck("compiled dir 3 .filamat",filamats==3);
 struct Sz{const char*n;uintmax_t s;};
 for(auto z:std::initializer_list<Sz>{{"prim_lit_skinned_mask",197860},{"prim_unlit_skinned",59336},{"weather_precip",61163}}){
   std::string mat=readf(std::string("materials/")+z.n+".mat");
   ck(std::string("source present ")+z.n,!mat.empty());
   ck(std::string("no boneIndices ")+z.n,!has(mat,"boneIndices"));
   ck(std::string("no boneWeights ")+z.n,!has(mat,"boneWeights"));
   std::string bin=readf(std::string("materials/compiled/")+z.n+".filamat");
   ck(std::string("filamat size ")+z.n,bin.size()==z.s);
   ck(std::string("filamat names material ")+z.n,has(bin,z.n));}
 /* no duplicate .mat outside materials/ (shell trees) */
 int stray=0;
 for(const char*d:{"src","include","tools"})
   for(auto&e:fs::recursive_directory_iterator(d))
     if(e.path().extension()==".mat")++stray;
 ck("no duplicate .mat in src/include/tools",stray==0);
 ck("no android assets tree",!fs::exists("app/src/main/assets/materials"));
 ck("no github workflows claimed",!fs::exists(".github/workflows/ci.yml"));
 /* C ABI */
 int64_t c=0;const char*s=nullptr;int32_t o=0;
 ck("c466 const canonical",lp_c466_matfresh_constant(0,&c)==LP_OK&&c==20);
 ck("c466 const direct",lp_c466_matfresh_constant(1,&c)==LP_OK&&c==13);
 ck("c466 const fallback",lp_c466_matfresh_constant(2,&c)==LP_OK&&c==7);
 ck("c466 const matc",lp_c466_matfresh_constant(3,&c)==LP_OK&&c==81);
 ck("c466 const oob",lp_c466_matfresh_constant(99,&c)==LP_INVALID_ARGUMENT);
 ck("c466 string header",lp_c466_matfresh_string(0,&s)==LP_OK&&has(s,"MaterialFreshness.h"));
 ck("c466 string script",lp_c466_matfresh_string(1,&s)==LP_OK&&has(s,"compile_materials.sh"));
 ck("c466 string sha",lp_c466_matfresh_string(2,&s)==LP_OK&&std::string(s)==kTarballSha256);
 ck("c466 plan",lp_c466_matfresh_plan(1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
 ck("c466 plan rejects",lp_c466_matfresh_plan(1,1,1,0,1,1,1,1,&o)==LP_OK&&o==0);
 ck("c466 gate fresh",lp_c466_matfresh_gate(1,1,3,1,1,1,&o)==LP_OK&&o==(int32_t)Gate::Fresh);
 ck("c466 gate stale",lp_c466_matfresh_gate(1,1,3,1,0,1,&o)==LP_OK&&o==(int32_t)Gate::DiffDirty);
 ck("c466 mode direct idx2",lp_c466_matfresh_mode(2,&o)==LP_OK&&o==(int32_t)LoadMode::Direct);
 ck("c466 mode fallback idx0",lp_c466_matfresh_mode(0,&o)==LP_OK&&o==(int32_t)LoadMode::Fallback);
 ck("c466 mode oob",lp_c466_matfresh_mode(20,&o)==LP_INVALID_ARGUMENT);
 printf("material_freshness_harness: %d [ok] %d failures\n",ok,fail);
 return fail?1:0;
}
