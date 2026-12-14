#include "linkpoint_linux/SurfaceInfo.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static bool near(float a,float b){return std::fabs(a-b)<1e-5f;}
static float getF(const unsigned char*b,int o){
 float v;std::memcpy(&v,b+o,4);return v;}
int main(){
 using namespace linkpoint::surfaceinfo;
 ck("pr",kPr,815);ck("cycle",kCycle,592);
 ck("files",kChangedFiles,17);ck("additions",kAdditions,597);
 ck("deletions",kDeletions,160);ck("block bytes",kBlockBytes,64);
 ck("with count",kWithCountBytes,65);
 /* D-C592-2 uv=TE, st=raw */
 auto s=fromRawPick(0.25f,0.75f,{0.125f,0.875f,9},3,
   {10,20,30},{0,0,2},{0,3,0});
 ck("pick present",s.has_value(),1);
 ck("uv is TE x",near(s->uv.x,0.125f),1);
 ck("uv is TE y",near(s->uv.y,0.875f),1);
 ck("uv z zero",s->uv.z==0,1);
 ck("st is raw s",near(s->st.x,0.25f),1);
 ck("st is raw t",near(s->st.y,0.75f),1);
 ck("st z zero",s->st.z==0,1);
 ck("face",s->faceIndex,3);
 ck("normal unit",near(s->normal.z,1),1);
 ck("binormal unit",near(s->binormal.y,1),1);
 ck("frame available",s->frameAvailable,1);
 ck("binormal not fallback",s->binormalFallback,0);
 /* D-C592-1 wire order offsets: count0 uv1 st13 face25
    pos29 normal41 binormal53 */
 auto b=serialize(*s);
 ck("count byte",b[0],1);
 ck("wire uv x",near(getF(b.data(),1),0.125f),1);
 ck("wire uv y",near(getF(b.data(),5),0.875f),1);
 ck("wire st x",near(getF(b.data(),13),0.25f),1);
 ck("wire st y",near(getF(b.data(),17),0.75f),1);
 ck("wire face",b[25],3);ck("wire face hi",b[26]+b[27]+b[28],0);
 ck("wire pos x",near(getF(b.data(),29),10),1);
 ck("wire pos y",near(getF(b.data(),33),20),1);
 ck("wire pos z",near(getF(b.data(),37),30),1);
 ck("wire normal z",near(getF(b.data(),49),1),1);
 ck("wire binormal y",near(getF(b.data(),57),1),1);
 ck("wire size",(long long)b.size(),65);
 /* old order would put face at 1: retired */
 ck("old order absent",b[1]!=3&&!near(getF(b.data(),1),3),1);
 /* centre default flagged */
 auto c=centreDefault(2,{1,2,3});
 ck("centre uv",near(c.uv.x,0.5f)&&near(c.uv.y,0.5f),1);
 ck("centre st",near(c.st.x,0.5f)&&near(c.st.y,0.5f),1);
 ck("centre frame flagged off",c.frameAvailable,0);
 ck("centre normal zero",c.normal.isZero(),1);
 /* fail closed inputs */
 const float nan=std::numeric_limits<float>::quiet_NaN();
 const float inf=std::numeric_limits<float>::infinity();
 ck("nan raw rejected",!fromRawPick(nan,0,{0,0,0},0,{0,0,0},{0,0,1},{0,1,0}),1);
 ck("inf te rejected",!fromRawPick(0,0,{inf,0,0},0,{0,0,0},{0,0,1},{0,1,0}),1);
 ck("nan pos rejected",!fromRawPick(0,0,{0,0,0},0,{nan,0,0},{0,0,1},{0,1,0}),1);
 ck("neg face rejected",!fromRawPick(0,0,{0,0,0},-1,{0,0,0},{0,0,1},{0,1,0}),1);
 auto zf=fromRawPick(0,0,{0,0,0},0,{0,0,0},{0,0,0},{0,1,0});
 ck("zero normal frame off",zf&&!zf->frameAvailable,1);
 ck("zero normal clears binormal",zf&&zf->binormal.isZero(),1);
 /* D-C592-3 triangle: unit tri in xy, uv = xy */
 std::array<Vec3,3> pos{{{0,0,0},{1,0,0},{0,1,0}}};
 std::array<std::array<float,2>,3> uvs{{{0,0},{1,0},{0,1}}};
 auto f=triangleFrame(pos,nullptr,&uvs,0.5f,0.25f,0.25f,{1,1,1});
 ck("tri available",f.available,1);
 ck("tri normal z",near(f.normal.z,1),1);
 ck("tri binormal +y (dP/dv)",near(f.binormal.y,1),1);
 ck("tri binormal not fallback",f.binormalFallback,0);
 ck("tri orthogonal",near(f.normal.dot(f.binormal),0),1);
 /* vertex normals win over geometric */
 std::array<Vec3,3> norms{{{1,0,0},{1,0,0},{1,0,0}}};
 auto f2=triangleFrame(pos,&norms,&uvs,0.5f,0.25f,0.25f,{1,1,1});
 ck("vertex normal x",near(f2.normal.x,1),1);
 ck("binormal ortho to x",near(f2.binormal.dot(f2.normal),0),1);
 /* inverse scale: normal (1,1,0)/scale(2,1,1) -> norm */
 std::array<Vec3,3> norms2{{{1,1,0},{1,1,0},{1,1,0}}};
 auto f3=triangleFrame(pos,&norms2,nullptr,1,0,0,{2,1,1});
 ck("inverse-scale normal",near(f3.normal.x,0.4472136f)&&near(f3.normal.y,0.8944272f),1);
 ck("no uv fallback flagged",f3.binormalFallback,1);
 ck("fallback unit",near(f3.binormal.length(),1),1);
 ck("fallback ortho",near(f3.binormal.dot(f3.normal),0),1);
 /* degenerate / fail closed */
 std::array<Vec3,3> deg{{{0,0,0},{1,0,0},{2,0,0}}};
 auto fd=triangleFrame(deg,nullptr,&uvs,0.5f,0.25f,0.25f,{1,1,1});
 ck("degenerate unavailable",fd.available,0);
 ck("degenerate zero",fd.normal.isZero()&&fd.binormal.isZero(),1);
 ck("zero scale rejected",!triangleFrame(pos,nullptr,&uvs,1,0,0,{0,1,1}).available,1);
 ck("nan scale rejected",!triangleFrame(pos,nullptr,&uvs,1,0,0,{nan,1,1}).available,1);
 ck("nan bary rejected",!triangleFrame(pos,nullptr,&uvs,nan,0,0,{1,1,1}).available,1);
 std::array<std::array<float,2>,3> baduv{{{0,0},{nan,0},{0,1}}};
 auto fb=triangleFrame(pos,nullptr,&baduv,0.5f,0.25f,0.25f,{1,1,1});
 ck("nan uv fallback not measured",fb.available&&fb.binormalFallback,1);
 std::array<std::array<float,2>,3> flatuv{{{0,0},{1,0},{2,0}}};
 ck("det0 uv fallback",triangleFrame(pos,nullptr,&flatuv,0.5f,0.25f,0.25f,{1,1,1}).binormalFallback,1);
 /* scaled edges geometric normal still z */
 ck("scaled geo normal",near(triangleFrame(pos,nullptr,&uvs,0.5f,0.25f,0.25f,{2,3,4}).normal.z,1),1);
 /* D-C592-4 box */
 struct BW{int axis,sign;float nx,ny,nz,bx,by,bz;};
 const BW bws[]={{2,1,0,0,1,0,1,0},{2,-1,0,0,-1,0,1,0},
  {0,1,1,0,0,0,0,1},{0,-1,-1,0,0,0,0,1},
  {1,1,0,1,0,0,0,1},{1,-1,0,-1,0,0,0,1}};
 for(auto&w:bws){auto bf=boxFrame(w.axis,w.sign);
  ck("box available",bf.available,1);
  ck("box normal",bf.normal==Vec3(w.nx,w.ny,w.nz),1);
  ck("box binormal",bf.binormal==Vec3(w.bx,w.by,w.bz),1);
  ck("box ortho",near(bf.normal.dot(bf.binormal),0),1);}
 ck("box bad axis",!boxFrame(3,1).available,1);
 ck("box bad sign",!boxFrame(0,0).available,1);
 /* D-C592-5 rotation 90deg about z: x->y */
 float h=0.70710678f;
 Vec3 r=rotate({1,0,0},{0,0,h,h});
 ck("rotate x to y",near(r.x,0)&&near(r.y,1),1);
 ck("rotate identity",rotate({1,2,3},{0,0,0,1})==Vec3(1,2,3),1);
 ck("rotate zero quat closed",rotate({1,0,0},{0,0,0,0}).isZero(),1);
 ck("rotate nan quat closed",rotate({1,0,0},{nan,0,0,1}).isZero(),1);
 auto rf=rotateFrame(boxFrame(0,1),{0,0,h,h});
 ck("frame rotated normal y",rf.available&&near(rf.normal.y,1),1);
 ck("frame rotated binormal z",near(rf.binormal.z,1),1);
 ck("rotate unavailable stays",!rotateFrame(Frame{},{0,0,0,1}).available,1);
 /* D-C592-6 threading */
 TouchThread t;
 ck("begin no prev",!t.begin(*s),1);
 auto s2=fromRawPick(0.5f,0.5f,{0.5f,0.5f,0},1,{0,0,0},{1,0,0},{0,0,1});
 auto prev=t.begin(*s2);
 ck("prev degrab is old face",prev&&prev->faceIndex==3,1);
 ck("prev keeps old frame",prev&&near(prev->normal.z,1),1);
 auto upd=t.update(*s);
 ck("update carries surface",upd&&upd->faceIndex==3,1);
 auto end=t.end();
 ck("end same surface",end&&end->faceIndex==3&&near(end->normal.z,1),1);
 ck("end clears",!t.end(),1);
 ck("update without active",!t.update(*s),1);
 /* ABI */
 {int64_t v=0;const char*str=nullptr;int32_t dd=0;
  ck("abi const pr",lp_c592_surfaceinfo_constant(0,&v)==LP_OK&&v==815,1);
  ck("abi const cycle",lp_c592_surfaceinfo_constant(1,&v)==LP_OK&&v==592,1);
  ck("abi const block",lp_c592_surfaceinfo_constant(2,&v)==LP_OK&&v==64,1);
  ck("abi const bad",lp_c592_surfaceinfo_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c592_surfaceinfo_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c592_surfaceinfo_string(0,&str)==LP_OK&&
     std::string(str)=="include/linkpoint_linux/SurfaceInfo.h",1);
  ck("abi string 1",lp_c592_surfaceinfo_string(1,&str)==LP_OK&&
     std::string(str)=="surface_info_harness",1);
  ck("abi string 3",lp_c592_surfaceinfo_string(3,&str)==LP_OK&&
     std::string(str)=="SurfaceInfo",1);
  ck("abi string bad",lp_c592_surfaceinfo_string(9,&str)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c592_surfaceinfo_decision(k,&dd)==LP_OK&&dd==1,1);
  ck("abi decision bad",lp_c592_surfaceinfo_decision(9,&dd)!=LP_OK,1);
  ck("abi plan all",lp_c592_surfaceinfo_plan(1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
  ck("abi plan one off",lp_c592_surfaceinfo_plan(1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
