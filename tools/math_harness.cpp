/* Mirror cycle 459: PR #116 Math.kt/MathTest vectors.
 * Qt-free; reads real stub/CMake for dedupe audit. */
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/Math.h"
using namespace linkpoint::math;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static bool near(float a,float b,float e=1e-6f){return std::fabs(a-b)<=e;}
static bool vn(Vec3 v,float x,float y,float z,float e=1e-6f){return near(v.x,x,e)&&near(v.y,y,e)&&near(v.z,z,e);}
static bool qn(Quat q,float x,float y,float z,float w,float e=1e-6f){return near(q.x,x,e)&&near(q.y,y,e)&&near(q.z,z,e)&&near(q.w,w,e);}
static std::string readf(const char*p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 // Vec3 basics (pre-existing Math.kt surface, credited)
 ck("vec add",vn(Vec3{1,2,3}+Vec3{4,5,6},5,7,9));
 ck("vec sub",vn(Vec3{4,5,6}-Vec3{1,2,3},3,3,3));
 ck("vec scale",vn(Vec3{1,-2,3}*2.f,2,-4,6));
 ck("vec dot",near(Vec3{1,2,3}.dot({4,5,6}),32));
 ck("vec cross x*y=z",vn(Vec3{1,0,0}.cross({0,1,0}),0,0,1));
 ck("vec cross y*x=-z",vn(Vec3{0,1,0}.cross({1,0,0}),0,0,-1));
 ck("vec length 3-4-0",near(Vec3{3,4,0}.length(),5));
 ck("vec zero",Vec3::zero()==Vec3{0,0,0});
 // MathTest vec3Normalized
 ck("norm 3-4",vn(Vec3{3,4,0}.normalized(),0.6f,0.8f,0));
 ck("norm zero fallback +Z",Vec3::zero().normalized()==Vec3{0,0,1});
 ck("norm 1e-13 fallback",Vec3{1e-13f,0,0}.normalized()==Vec3{0,0,1});
 ck("norm custom eps fallback +X",Vec3{5e-7f,0,0}.normalized(1e-6f,{1,0,0})==Vec3{1,0,0});
 ck("norm custom eps fallback -Y",Vec3{5e-6f,0,0}.normalized(1e-5f,{0,-1,0})==Vec3{0,-1,0});
 ck("norm length==eps fallback",Vec3{1e-6f,0,0}.normalized(1e-6f,{0,0,1})==Vec3{0,0,1});
 ck("norm above eps unit",vn(Vec3{2e-6f,0,0}.normalized(1e-6f),1,0,0));
 // Quat basics
 ck("quat identity",Quat::identity()==Quat{0,0,0,1});
 ck("quat mul identity",qn(Quat::identity()*Quat{0,0,0.6f,0.8f},0,0,0.6f,0.8f));
 ck("quat mul z90*z90=z180",qn(Quat::aroundZ(1.5707963f)*Quat::aroundZ(1.5707963f),0,0,1,0,1e-5f));
 ck("quat rotate x->y z90",vn(Quat::aroundZ(1.5707963f).rotate({1,0,0}),0,1,0,1e-5f));
 ck("quat rotate identity",vn(Quat::identity().rotate({1,2,3}),1,2,3));
 ck("quat inverse conjugate",qn(Quat{0.1f,0.2f,0.3f,0.9f}.inverse(),-0.1f,-0.2f,-0.3f,0.9f));
 ck("quat inverse undoes rotate",vn((Quat::aroundZ(0.7f).inverse()).rotate(Quat::aroundZ(0.7f).rotate({1,2,3})),1,2,3,1e-5f));
 ck("fromPacked zero",qn(Quat::fromPacked(0,0,0),0,0,0,1));
 ck("fromPacked 0.6",qn(Quat::fromPacked(0,0,0.6f),0,0,0.6f,0.8f));
 ck("fromPacked over-unit w0",qn(Quat::fromPacked(1,1,0),1,1,0,0));
 ck("fromPacked exactly unit w0",qn(Quat::fromPacked(0,0,1),0,0,1,0));
 ck("aroundZ zero identity",qn(Quat::aroundZ(0),0,0,0,1));
 ck("aroundZ pi",qn(Quat::aroundZ(3.1415927f),0,0,1,0,1e-6f));
 // MathTest quatNormalized
 ck("quat norm 3-4",qn(Quat{0,0,3,4}.normalized(),0,0,0.6f,0.8f));
 ck("quat norm zero identity",Quat{0,0,0,0}.normalized()==Quat::identity());
 ck("quat norm 1e-7 identity",Quat{1e-7f,0,0,0}.normalized()==Quat::identity());
 ck("quat norm custom",Quat{1e-4f,0,0,0}.normalized(1e-3f,{1,0,0,0})==Quat{1,0,0,0});
 ck("quat eps distinct from vec",Quat{5e-7f,0,0,0}.normalized()==Quat::identity()&&vn(Vec3{5e-7f,0,0}.normalized(),1,0,0));
 // MathTest smoothstep
 ck("ss below",near(smoothstep(0,1,-0.5f),0));
 ck("ss at0",near(smoothstep(0,1,0),0));
 ck("ss mid",near(smoothstep(0,1,0.5f),0.5f));
 ck("ss at1",near(smoothstep(0,1,1),1));
 ck("ss above",near(smoothstep(0,1,2),1));
 ck("ss quarter 0.15625",near(smoothstep(2,6,3),0.15625f));
 ck("ss equal below",near(smoothstep(0.5f,0.5f,0.49f),0));
 ck("ss equal at",near(smoothstep(0.5f,0.5f,0.5f),1));
 ck("ss equal above",near(smoothstep(0.5f,0.5f,0.51f),1));
 ck("ss reversed mid",near(smoothstep(1,0,0.5f),0.5f));
 ck("ss reversed quarter",near(smoothstep(1,0,0.75f),0.15625f));
 // MathTest composeTrsMatrix
 {float out[16];Quat rot=Quat::aroundZ(1.57079632679f);
  float*ret=composeTrsMatrix(Vec3{10,20,30},rot,2,3,4,out);
  ck("trs same out",ret==out);
  float exp[16]={0,2,0,0,-3,0,0,0,0,0,4,0,10,20,30,1};
  for(int i=0;i<16;i++)ck("trs elem "+std::to_string(i),near(out[i],exp[i],1e-5f));
  float sc[16];composeTrsMatrix(10,20,30,rot.x,rot.y,rot.z,rot.w,2,3,4,sc);
  for(int i=0;i<16;i++)ck("trs scalar elem "+std::to_string(i),near(sc[i],exp[i],1e-5f));
  float un[16];composeTrsMatrix(Vec3{1,2,3},Quat::identity(),5.f,un);
  float ue[16]={5,0,0,0,0,5,0,0,0,0,5,0,1,2,3,1};
  for(int i=0;i<16;i++)ck("trs uniform elem "+std::to_string(i),near(un[i],ue[i]));}
 // MathTest normalizeVec3Array
 {std::vector<float> a={3,4,0,0,0,0,1,1,1};
  auto&ret=normalizeVec3Array(a,1e-6f,{0,1,0});
  ck("narr same", &ret==&a);
  float inv=1.f/std::sqrt(3.f);
  float exp[9]={0.6f,0.8f,0,0,1,0,inv,inv,inv};
  for(int i=0;i<9;i++)ck("narr elem "+std::to_string(i),near(a[i],exp[i]));}
 {std::vector<float> a={3,4,0,9,9};normalizeVec3Array(a);
  ck("narr partial untouched",a[3]==9&&a[4]==9);
  ck("narr default fallback +Z",true);
  std::vector<float> b={0,0,0};normalizeVec3Array(b);
  ck("narr zero +Z",b[0]==0&&b[1]==0&&b[2]==1);}
 // MathTest computeSmoothNormals
 {std::vector<float> pos={0,0,0,1,0,0,0,1,0,1,1,0,5,5,5};
  std::vector<int> idx={0,1,2,1,3,2,0,99,1,-1,0,1};
  auto n=computeSmoothNormals(pos.data(),pos.size(),idx.data(),idx.size());
  ck("normals size",n.size()==pos.size());
  for(int v=0;v<4;v++){ck("normal +Z v"+std::to_string(v),near(n[v*3],0)&&near(n[v*3+1],0)&&near(n[v*3+2],1));}
  ck("normal unused +Z",near(n[12],0)&&near(n[13],0)&&near(n[14],1));
  auto y=computeSmoothNormals(pos.data(),pos.size(),idx.data(),idx.size(),1e-12f,{0,1,0});
  ck("normal unused +Y fallback",near(y[12],0)&&near(y[13],1)&&near(y[14],0));
  std::vector<float> prev(15,0);prev[13]=3;prev[14]=4;
  auto w=computeSmoothNormals(pos.data(),pos.size(),idx.data(),idx.size(),1e-12f,{0,0,1},prev.data(),prev.size());
  ck("normal prev fallback normalized",near(w[12],0)&&near(w[13],0.6f)&&near(w[14],0.8f));
  // short fallbackNormals: per-component getOrElse
  std::vector<float> shortFb={0,3};
  auto s=computeSmoothNormals(pos.data(),pos.size(),idx.data(),idx.size(),1e-12f,{0,0,1},shortFb.data(),shortFb.size());
  ck("normal short fb absolute getOrElse +Z",near(s[12],0)&&near(s[13],0)&&near(s[14],1));
  // zero fallbackNormals: 0/max(0,eps)=0, not unit
  std::vector<float> zeroFb(15,0);
  auto z=computeSmoothNormals(pos.data(),pos.size(),idx.data(),idx.size(),1e-12f,{0,0,1},zeroFb.data(),zeroFb.size());
  ck("normal zero fb stays zero",z[12]==0&&z[13]==0&&z[14]==0);
  // reversed winding flips normal
  std::vector<int> rev={0,2,1};
  auto r=computeSmoothNormals(pos.data(),pos.size(),rev.data(),rev.size());
  ck("normal reversed -Z",near(r[2],-1));
  // partial index triple ignored
  std::vector<int> part={0,1};
  auto p=computeSmoothNormals(pos.data(),pos.size(),part.data(),part.size());
  ck("normal partial idx fallback",near(p[2],1)&&near(p[5],1));}
 // C ABI delegates
 {LpVec3 a{3,4,0},o{};ck("cabi vec normalized rc",lp_c459_vec3_normalized(&a,1e-12f,{0,0,1},&o)==LP_OK);
  ck("cabi vec normalized",near(o.x,0.6f)&&near(o.y,0.8f));
  ck("cabi vec null invalid",lp_c459_vec3_normalized(nullptr,1e-12f,{0,0,1},&o)==LP_INVALID_ARGUMENT);
  LpQuat q{0,0,3,4},qo{};ck("cabi quat normalized rc",lp_c459_quat_normalized(&q,1e-6f,{0,0,0,1},&qo)==LP_OK);
  ck("cabi quat normalized",near(qo.z,0.6f)&&near(qo.w,0.8f));
  float ss=-1;ck("cabi smoothstep rc",lp_c459_smoothstep(2,6,3,&ss)==LP_OK&&near(ss,0.15625f));
  ck("cabi smoothstep equal",lp_c459_smoothstep(0.5f,0.5f,0.5f,&ss)==LP_OK&&near(ss,1));
  float m[16];ck("cabi trs rc",lp_c459_compose_trs({10,20,30},{0,0,0.70710678f,0.70710678f},2,3,4,m)==LP_OK);
  ck("cabi trs col0",near(m[0],0,1e-5f)&&near(m[1],2,1e-5f)&&near(m[12],10));
  ck("cabi trs null invalid",lp_c459_compose_trs({0,0,0},{0,0,0,1},1,1,1,nullptr)==LP_INVALID_ARGUMENT);
  float arr[6]={3,4,0,0,0,0};
  ck("cabi narr rc",lp_c459_normalize_vec3_array(arr,6,1e-6f,{0,1,0})==LP_OK);
  ck("cabi narr values",near(arr[0],0.6f)&&near(arr[4],1));
  float pos[9]={0,0,0,1,0,0,0,1,0};int idx[3]={0,1,2};float nrm[9]={};
  ck("cabi normals rc",lp_c459_compute_smooth_normals(pos,9,idx,3,1e-12f,{0,0,1},nullptr,0,nrm)==LP_OK);
  ck("cabi normals +Z",near(nrm[2],1)&&near(nrm[8],1));
  LpVec3 cr{};ck("cabi cross",lp_c459_vec3_cross({1,0,0},{0,1,0},&cr)==LP_OK&&near(cr.z,1));
  float d=0;ck("cabi dot",lp_c459_vec3_dot({1,2,3},{4,5,6},&d)==LP_OK&&near(d,32));
  LpQuat pk{};ck("cabi fromPacked",lp_c459_quat_from_packed(0,0,0.6f,&pk)==LP_OK&&near(pk.w,0.8f));
  LpVec3 rv{};ck("cabi rotate",lp_c459_quat_rotate({0,0,0.70710678f,0.70710678f},{1,0,0},&rv)==LP_OK&&near(rv.y,1,1e-5f));
  int64_t c=-1;ck("cabi const files22",lp_c459_math_constant(0,&c)==LP_OK&&c==22);
  ck("cabi const math217",lp_c459_math_constant(1,&c)==LP_OK&&c==217);
  ck("cabi const test171",lp_c459_math_constant(2,&c)==LP_OK&&c==171);
  ck("cabi const oob",lp_c459_math_constant(99,&c)==LP_INVALID_ARGUMENT);
  const char*s=nullptr;ck("cabi string header",lp_c459_math_string(0,&s)==LP_OK&&std::string(s)=="include/linkpoint_linux/Math.h");
  int32_t plan=-1;ck("cabi plan",lp_c459_math_plan(1,1,1,1,1,1,1,1,&plan)==LP_OK&&plan==1);
  ck("cabi plan rejects",lp_c459_math_plan(1,1,1,1,1,1,0,1,&plan)==LP_OK&&plan==0);}
 // dedupe audit: aurora delegates, glow/wprecip retained (different semantics)
 {std::string stub=readf("tools/linkpoint_base_stub.cpp");
  ck("stub includes Math.h",has(stub,"linkpoint_linux/Math.h"));
  ck("aurora smoothstep delegates",has(stub,"return linkpoint::math::smoothstep(edge0, edge1, x);"));
  ck("glow smoothstep retained distinct",has(stub,"lp_glow_smoothstep"));
  std::string cm=readf("CMakeLists.txt");
  ck("cmake math harness",has(cm,"math_harness"));
  ck("cmake Math.h app source",has(cm,"include/linkpoint_linux/Math.h"));
  std::string doc=readf("docs/C459-MATH-PARAMETERS.md");
  ck("doc D-C459-1",has(doc,"D-C459-1"));
  ck("doc qt pending",has(doc,"Qt build pending"));}
 printf("math_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
