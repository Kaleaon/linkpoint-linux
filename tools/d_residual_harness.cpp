/* d_residual_harness — cycle 448 sub-chunk D residual
 * contract. Pure; no Qt/Filament/GL/socket. */
#include <cstdio>
#include <cstring>
#include <cmath>
#include "linkpoint_base.h"
static int failures=0,checks=0;
static void ck(const char*n,long long got,long long want){
 checks++;int ok=got==want;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %lld want %lld\n",got,want);
  failures++;}}
static void ckf(const char*n,float got,float want){
 checks++;int ok=std::fabs(got-want)<1e-5f;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %f want %f\n",got,want);
  failures++;}}
static void cks(const char*n,const char*got,const char*want){
 checks++;int ok=got&&std::strcmp(got,want)==0;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got [%s] want [%s]\n",
  got?got:"(null)",want);failures++;}}
int main(){
 {const int64_t want[]={10,15,18,32,38,6,40,65,50,25,10,
   1,1,8,5,3,3,2,17,16};
  for(int i=0;i<20;i++){int64_t v=-1;
   ck("const rc",lp_c448_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_c448_constant(20,&v),
   LP_INVALID_ARGUMENT);
  ck("const null",lp_c448_constant(0,nullptr),
   LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  for(int i=0;i<29;i++){ck("str rc",lp_c448_string(i,&s),LP_OK);
   ck("str nonempty",s&&s[0]?1:0,1);}
  ck("str bad",lp_c448_string(29,&s),LP_INVALID_ARGUMENT);
  lp_c448_string(0,&s);cks("worn",s,"WornWearable");
  lp_c448_string(17,&s);cks("blend",s,"prim_blend");
  lp_c448_string(19,&s);cks("upper",s,"UPPER_BAKED");}
 /* WornWearable + recentLocations */
 for(int code=-2;code<=18;code++){
  LpC448WornWearable w{};std::snprintf(w.item_id,64,"item");
  std::snprintf(w.asset_id,64,"asset");w.wearable_code=code;
  int32_t valid,bp,bom;
  ck("worn rc",lp_worn_wearable_plan(&w,&valid,&bp,&bom),LP_OK);
  ck("worn valid",valid,(code>=0&&code<=16)?1:0);
  ck("worn bodypart",bp,(code>=0&&code<=3)?1:0);
  ck("worn bom",bom,(code==13||code==14||code==16)?1:0);}
 {LpC448WornWearable w{};w.wearable_code=5;int32_t a,b,c;
  lp_worn_wearable_plan(&w,&a,&b,&c);ck("worn empty ids",a,0);
  std::snprintf(w.item_id,64,"i");
  lp_worn_wearable_plan(&w,&a,&b,&c);ck("worn empty asset",a,0);
  ck("worn null",lp_worn_wearable_plan(nullptr,&a,&b,&c),
   LP_INVALID_ARGUMENT);}
 for(int back=0;back<3;back++)for(int fwd=0;fwd<3;fwd++)
  for(int rec=0;rec<5;rec++){int32_t cb,cf,rc;
   ck("tpstate rc",lp_teleport_state_plan(back,fwd,rec,
    &cb,&cf,&rc),LP_OK);
   ck("can back",cb,back>0);ck("can fwd",cf,fwd>0);
   ck("recent kept",rc,rec);}
 {int32_t a,b,c;ck("tpstate neg",
   lp_teleport_state_plan(-1,0,0,&a,&b,&c),
   LP_INVALID_ARGUMENT);}
 /* Hud scale clamp signed */
 {const float in[][3]={{0,0,0},{-0.f,1e-5f,-1e-5f},
   {1e-4f,-1e-4f,2.f},{9.9e-5f,-9.9e-5f,-3.f},
   {0.5f,-0.5f,1e-3f}};
  const float want[][3]={{1e-4f,1e-4f,1e-4f},
   {1e-4f,1e-4f,-1e-4f},{1e-4f,-1e-4f,2.f},
   {1e-4f,-1e-4f,-3.f},{0.5f,-0.5f,1e-3f}};
  for(int i=0;i<5;i++){float out[3];
   ck("clamp rc",lp_hud_clamp_scale3(in[i],out),LP_OK);
   for(int a=0;a<3;a++)ckf("clamp axis",out[a],want[i][a]);}
  float out[3];ck("clamp null",
   lp_hud_clamp_scale3(nullptr,out),LP_INVALID_ARGUMENT);}
 /* Hud mesh pick: unit triangle in yz plane x=0,
  * ray +x from origin offset; identity rotation */
 {const float pos[]={0,-0.5f,-0.5f, 0,0.5f,-0.5f, 0,0,0.5f};
  const float uv[]={0,0, 1,0, 0.5f,1};
  const int32_t idx[]={0,1,2};
  const float rot[]={1,0,0,0,1,0,0,0,1};
  const float scale[]={2,2,2};
  const float prim[]={1,0,0};
  const float origin[]={0,0,0};
  const float dir[]={1,0,0};
  LpHudMeshPick p;
  ck("hudpick rc",lp_hud_mesh_pick(origin,dir,prim,rot,scale,
   pos,9,uv,6,idx,3,&p),LP_OK);
  ck("hudpick hit",p.hit,1);ck("hudpick tri",p.tri_index,0);
  ckf("hudpick depth",p.depth,1.f);
  ckf("hudpick hudx",p.hud_pos[0],1.f);
  ckf("hudpick hudy",p.hud_pos[1],0.f);
  ckf("hudpick bary sum",p.bu+p.bv<=1.f?1.f:0.f,1.f);
  ckf("hudpick u in",p.u>=0&&p.u<=1?1.f:0.f,1.f);
  ckf("hudpick v in",p.v>=0&&p.v<=1?1.f:0.f,1.f);
  /* uv missing -> fallback clamp(bu),clamp(bv) */
  ck("hudpick nouv rc",lp_hud_mesh_pick(origin,dir,prim,rot,
   scale,pos,9,nullptr,0,idx,3,&p),LP_OK);
  ck("hudpick nouv hit",p.hit,1);
  ckf("hudpick fallback u",p.u,p.bu);
  ckf("hudpick fallback v",p.v,p.bv);
  /* truncated uv also fallback */
  lp_hud_mesh_pick(origin,dir,prim,rot,scale,pos,9,uv,3,idx,3,&p);
  ckf("hudpick trunc uv fallback",p.u,p.bu);
  /* out-of-bounds index triangle skipped */
  const int32_t bad[]={0,1,9};
  lp_hud_mesh_pick(origin,dir,prim,rot,scale,pos,9,uv,6,bad,3,&p);
  ck("hudpick oob miss",p.hit,0);
  const int32_t neg[]={0,1,-1};
  lp_hud_mesh_pick(origin,dir,prim,rot,scale,pos,9,uv,6,neg,3,&p);
  ck("hudpick neg miss",p.hit,0);
  /* ray away misses */
  const float away[]={-1,0,0};
  lp_hud_mesh_pick(origin,away,prim,rot,scale,pos,9,uv,6,idx,3,&p);
  ck("hudpick away miss",p.hit,0);
  /* nearest depth wins: two triangles x=0 and x=-0.25 local */
  const float pos2[]={0,-0.5f,-0.5f,0,0.5f,-0.5f,0,0,0.5f,
   -0.25f,-0.5f,-0.5f,-0.25f,0.5f,-0.5f,-0.25f,0,0.5f};
  const float uv2[]={0,0,1,0,0.5f,1,0,0,1,0,0.5f,1};
  const int32_t idx2[]={0,1,2,3,4,5};
  lp_hud_mesh_pick(origin,dir,prim,rot,scale,pos2,18,uv2,12,
   idx2,6,&p);
  ck("hudpick nearest tri",p.tri_index,1);
  ckf("hudpick nearest depth",p.depth,0.5f);
  /* zero scale clamped, no NaN depth */
  const float zs[]={0,0,0};
  lp_hud_mesh_pick(origin,dir,prim,rot,zs,pos,9,uv,6,idx,3,&p);
  ck("hudpick zero-scale finite",
   std::isfinite(p.depth)?1:0,1);
  ck("hudpick null",lp_hud_mesh_pick(nullptr,dir,prim,rot,
   scale,pos,9,uv,6,idx,3,&p),LP_INVALID_ARGUMENT);}
 /* LlMesh skin alt */
 for(int names=0;names<5;names++)
  for(int inv=0;inv<5;inv++)
   for(int altp=0;altp<2;altp++)
    for(int alt=0;alt<5;alt++){int32_t sv,ak;
     ck("skin rc",lp_llmesh_skin_plan(names,inv,altp,alt,
      &sv,&ak),LP_OK);
     ck("skin valid",sv,inv==names);
     ck("alt kept",ak,(inv==names&&altp&&alt==names)?1:0);}
 /* LlMesh face + triangles */
 for(int bytes=0;bytes<30;bytes++){int32_t n,skip;
  lp_llmesh_face_plan(bytes,&n,&skip);
  ck("face n",n,bytes/6);ck("face skip",skip,bytes/6<=0);}
 {const uint16_t idx[]={0,1,2, 0,1,9, 3,4,5, 0,1};
  uint16_t out[16];int32_t n;
  ck("tris rc",lp_llmesh_filter_triangles(idx,11,6,out,16,&n),
   LP_OK);
  ck("tris kept count",n,6);
  const uint16_t want[]={0,1,2,3,4,5};
  for(int i=0;i<6;i++)ck("tris val",out[i],want[i]);
  /* boundary: index == n invalid, n-1 valid */
  const uint16_t b[]={5,5,5, 6,0,0};
  lp_llmesh_filter_triangles(b,6,6,out,16,&n);
  ck("tris boundary",n,3);
  lp_llmesh_filter_triangles(idx,11,0,out,16,&n);
  ck("tris n=0",n,0);
  ck("tris null count",
   lp_llmesh_filter_triangles(idx,3,6,out,16,nullptr),
   LP_INVALID_ARGUMENT);}
 /* normals / positions */
 {const uint16_t mid[]={32767,32767,65535};float o[3];
  lp_llmesh_decode_normal(mid,o);
  ckf("normal z dominant",o[2]>0.99f?1.f:0.f,1.f);
  const uint16_t zero[]={32767,32767,32767};
  /* near-zero vector: len tiny but >1e-6 maybe; use exact
   * midpoint-ish check finite + unit */
  lp_llmesh_decode_normal(zero,o);
  float len=std::sqrt(o[0]*o[0]+o[1]*o[1]+o[2]*o[2]);
  ckf("normal unit or fallback",len,1.f);
  const uint16_t px[]={65535,0,0};
  lp_llmesh_decode_normal(px,o);ckf("normal +x",o[0],0.57735027f);
  ckf("normal +x y",o[1],-0.57735027f);
  const uint16_t diag[]={65535,65535,32767};
  lp_llmesh_decode_normal(diag,o);
  ckf("normal diag x",o[0],0.70710678f);
  const uint16_t pin[]={0,65535,32767};
  const float mn[]={-0.5f,-1,0},mx[]={0.5f,1,2};float po[3];
  lp_llmesh_decode_position(pin,mn,mx,po);
  ckf("pos min",po[0],-0.5f);ckf("pos max",po[1],1.f);
  ckf("pos mid",po[2],0.999985f);}
 /* SceneStore traversal */
 { /* diamond + cycle: 1->2,1->3,2->4,3->4,4->2 */
  const int64_t par[]={1,1,2,3,4};
  const int64_t chi[]={2,3,4,4,2};
  int64_t out[16];int32_t n;
  ck("collect rc",lp_scene_collect_subtree(1,par,chi,5,
   out,16,&n),LP_OK);
  ck("collect count",n,4);
  ck("collect root first",out[0],1);
  int seen4=0;for(int i=0;i<n;i++)if(out[i]==4)seen4++;
  ck("collect diamond once",seen4,1);
  ck("removal rc",lp_scene_removal_orphans(1,par,chi,5,
   out,16,&n),LP_OK);
  ck("removal count",n,3); /* 2,3,4 (cycle back to 2 visited) */
  lp_scene_removal_orphans(99,par,chi,5,out,16,&n);
  ck("removal empty",n,0);
  lp_scene_collect_subtree(7,par,chi,5,out,16,&n);
  ck("collect leaf",n,1);ck("collect leaf id",out[0],7);}
 { /* chain depth: removal caps at depth<=8 iterations
    * (9 frontier levels: children .. depth 9) */
  int64_t par[20],chi[20];
  for(int i=0;i<20;i++){par[i]=i;chi[i]=i+1;}
  int64_t out[32];int32_t n;
  lp_scene_removal_orphans(0,par,chi,20,out,32,&n);
  ck("removal depth cap count",n,9);
  ck("removal depth last",out[n-1],9);
  lp_scene_collect_subtree(0,par,chi,20,out,32,&n);
  ck("collect chain all",n,21);}
 /* WorldPicker */
 for(int hp=0;hp<2;hp++)for(int hit=0;hit<2;hit++){
  int32_t src;lp_picker_transform_plan(hp,hit,&src);
  ck("transform source",src,(hp&&hit)?1:0);}
 {float half[3],pad,tri[3];
  const float sc[]={2,4,10};
  lp_picker_half_extents(1,0,sc,0,0,0,half,&pad,tri);
  ckf("avatar hx",half[0],0.32f);ckf("avatar hy",half[1],0.38f);
  ckf("avatar hz clamp hi",half[2],2.f);
  const float sc2[]={1,1,0.2f};
  lp_picker_half_extents(1,1,sc2,0,0,0,half,&pad,tri);
  ckf("avatar hz clamp lo",half[2],0.3f);
  ckf("avatar triScale rigged raw",tri[0],1.f);
  lp_picker_half_extents(0,1,sc,0,0,0,half,&pad,tri);
  ckf("rigged hx",half[0],1.5f);ckf("rigged hy",half[1],1.5f);
  ckf("rigged hz",half[2],1.8f);ckf("rigged tri",tri[2],1.f);
  lp_picker_half_extents(0,0,sc,0,0,0,half,&pad,tri);
  ckf("pad plain",pad,0.5f);ckf("plain hx",half[0],1.f);
  ckf("plain tri scale",tri[1],4.f);
  lp_picker_half_extents(0,0,sc,0.001f,0,0,half,&pad,tri);
  ckf("pad shear",pad,0.65f);ckf("shear hx",half[0],1.3f);
  lp_picker_half_extents(0,0,sc,0,0,-0.001f,half,&pad,tri);
  ckf("pad radius",pad,0.65f);
  lp_picker_half_extents(0,0,sc,1e-4f,0,0,half,&pad,tri);
  ckf("pad at eps not over",pad,0.5f);
  const float tiny[]={0.001f,-0.001f,0};
  lp_picker_half_extents(0,0,tiny,0,0,0,half,&pad,tri);
  for(int i=0;i<3;i++)ckf("half floor",half[i],0.025f);
  const float neg[]={-2,-4,-10};
  lp_picker_half_extents(0,0,neg,0,0,0,half,&pad,tri);
  ckf("half abs",half[2],5.f);}
 /* renderer isRigged gates: exhaustive */
 for(int mask=0;mask<512;mask++){
  int av=mask&1,prim=mask&2,mesh=mask&4,root=mask&8,
   hud=mask&16,anim=mask&32,dec=mask&64,skin=mask&128,
   rig=mask&256;int32_t out;
  lp_renderer_is_rigged(av,prim,mesh,root,hud,anim,dec,
   skin,rig,&out);
  int want=(!av&&prim&&mesh&&((root&&!hud)||anim)&&
   dec&&skin&&rig)?1:0;
  ck("isRigged gate",out,want);}
 /* pick transform kinds */
 {struct{int root,hud,owner,ok,rig,isroot,rel,want;}cs[]={
   {0,0,0,0,0,0,0,0},{1,1,1,1,1,1,1,1},{1,0,0,1,0,1,1,0},
   {1,0,1,0,1,1,1,4},{1,0,1,1,1,0,0,2},
   {1,0,1,1,0,1,0,3},{1,0,1,1,0,0,1,3},
   {1,0,1,1,0,0,0,4}};
  for(auto&c:cs){int32_t k;
   lp_renderer_pick_transform_plan(c.root,c.hud,c.owner,
    c.ok,c.rig,c.isroot,c.rel,&k);
   ck("pick transform kind",k,c.want);}}
 /* cpu faces */
 {int32_t kind;float h;
  lp_renderer_cpu_faces_plan(1,1,1,1,1,1,0,1.8f,1,&kind,&h);
  ck("faces avatar none",kind,0);
  lp_renderer_cpu_faces_plan(0,0,1,1,1,1,0,1.8f,1,&kind,&h);
  ck("faces nonprim none",kind,0);
  lp_renderer_cpu_faces_plan(0,1,0,1,1,1,0,1.8f,1,&kind,&h);
  ck("faces undecoded none",kind,0);
  lp_renderer_cpu_faces_plan(0,1,1,1,1,1,0,1.8f,9,&kind,&h);
  ck("faces skinned owner",kind,2);ckf("pose owner h",h,1.8f);
  lp_renderer_cpu_faces_plan(0,1,1,1,1,0,1,0,9,&kind,&h);
  ck("faces skinned animesh",kind,2);ckf("animesh h clamp hi",h,3.f);
  lp_renderer_cpu_faces_plan(0,1,1,1,1,0,1,0,0.1f,&kind,&h);
  ckf("animesh h clamp lo",h,0.5f);
  lp_renderer_cpu_faces_plan(0,1,1,0,1,1,0,1.8f,1,&kind,&h);
  ck("faces no skin raw",kind,1);
  lp_renderer_cpu_faces_plan(0,1,1,1,0,1,0,1.8f,1,&kind,&h);
  ck("faces no rigged raw",kind,1);
  lp_renderer_cpu_faces_plan(0,1,1,1,1,0,0,0,1,&kind,&h);
  ck("faces unattached raw",kind,1);}
 /* media / baked by faceIndex */
 {const int32_t media[]={10,-1,30};int32_t pres,id;
  lp_renderer_media_id(media,3,2,-1,&pres,&id);
  ck("media present",pres,1);ck("media id",id,30);
  lp_renderer_media_id(media,3,1,-1,&pres,&id);
  ck("media null filtered",pres,0);
  lp_renderer_media_id(media,3,5,-1,&pres,&id);
  ck("media oob",pres,0);
  lp_renderer_media_id(media,3,-1,-1,&pres,&id);
  ck("media neg",pres,0);
  const int32_t table[]={100,101,102};int32_t slot;
  lp_renderer_baked_slot(table,3,1,999,&slot);
  ck("baked slot",slot,101);
  lp_renderer_baked_slot(table,3,7,999,&slot);
  ck("baked fallback UPPER",slot,999);
  lp_renderer_baked_slot(table,3,-2,999,&slot);
  ck("baked neg fallback",slot,999);}
 /* priority */
 {int32_t set,pri;const int32_t none[]={0,0,0};
  const int32_t blend[]={0,1,0};
  lp_renderer_priority_plan(0,none,3,&set,&pri);
  ck("pri opaque set",set,1);ck("pri opaque",pri,0);
  lp_renderer_priority_plan(0,blend,3,&set,&pri);
  ck("pri blend",pri,1);
  lp_renderer_priority_plan(1,blend,3,&set,&pri);
  ck("pri hud unset",set,0);
  lp_renderer_priority_plan(0,none,0,&set,&pri);
  ck("pri empty opaque",pri,0);}
 for(int hash=-5;hash<50;hash++)for(int en=0;en<2;en++){
  int32_t out;lp_gles_signature_skinning(hash,en,&out);
  ck("gles sig",out,hash*31+en);}
 /* HudRenderer */
 for(int mask=0;mask<32;mask++){
  int faces=mask&1,sculpt=mask&2,mesh=mask&4,
   mf=mask&8,sf=mask&16;int32_t inc,skip;
  lp_hud_renderer_faces_plan(faces,sculpt,mesh,mf,sf,
   &inc,&skip);
  int failed=sculpt&&(mesh?mf:sf);
  ck("hudr skip",skip,faces?0:1);
  ck("hudr incomplete",inc,(!faces&&!failed)?1:0);}
 {int32_t size,placed;
  const int32_t f1[]={0,2,5};
  lp_hud_appearances_plan(f1,3,&size,&placed);
  ck("apps size",size,6);ck("apps placed",placed,3);
  const int32_t f2[]={-3,-1};
  lp_hud_appearances_plan(f2,2,&size,&placed);
  ck("apps neg size",size,1);ck("apps neg placed",placed,0);
  const int32_t f3[]={-1,0,3};
  lp_hud_appearances_plan(f3,3,&size,&placed);
  ck("apps mixed size",size,4);ck("apps mixed placed",placed,2);
  lp_hud_appearances_plan(nullptr,0,&size,&placed);
  ck("apps empty",size,0);}
 /* shader skinning weights + joints */
 {float out[4];int32_t ident;
  const float w[]={1,1,2,0};
  lp_skin_weights_plan(w,out,&ident);
  ck("skin not identity",ident,0);
  ckf("skin w0",out[0],0.25f);ckf("skin w2",out[2],0.5f);
  ckf("skin sum",out[0]+out[1]+out[2]+out[3],1.f);
  const float z[]={0,0,0,0};
  lp_skin_weights_plan(z,out,&ident);
  ck("skin zero identity",ident,1);
  const float tiny[]={1e-5f,0,0,0};
  lp_skin_weights_plan(tiny,out,&ident);
  ck("skin at eps identity",ident,1);
  const float over[]={2e-5f,0,0,0};
  lp_skin_weights_plan(over,out,&ident);
  ck("skin over eps",ident,0);ckf("skin over norm",out[0],1.f);
  const float neg[]={-1,0,0,0};
  lp_skin_weights_plan(neg,out,&ident);
  ck("skin neg identity",ident,1);}
 for(int j=-3;j<20;j++)for(int mx=1;mx<17;mx+=5){
  int32_t idx;lp_skin_joint_index((float)j,mx,&idx);
  int want=j<0?0:(j>mx-1?mx-1:j);
  ck("joint clamp",idx,want);}
 {int32_t idx;ck("joint bad max",
   lp_skin_joint_index(0,0,&idx),LP_INVALID_ARGUMENT);
  lp_skin_joint_index(2.6f,10,&idx);ck("joint rounds",idx,3);
  lp_skin_joint_index(2.4f,10,&idx);ck("joint trunc",idx,2);}
 std::printf("d_residual_harness: %d/%d [ok]\n",
  checks-failures,checks);
 return failures?1:0;
}
