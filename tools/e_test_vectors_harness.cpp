/* e_test_vectors_harness — cycle 449 sub-chunk E
 * tests-only exact vectors. Pure; no Qt/socket. */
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
static void cks(const char*n,const char*got,const char*want){
 checks++;int ok=got&&std::strcmp(got,want)==0;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got [%s] want [%s]\n",
  got?got:"(null)",want);failures++;}}
static void ckf(const char*n,float got,float want){
 checks++;int ok=std::fabs(got-want)<1e-3f;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %f want %f\n",got,want);
  failures++;}}
int main(){
 {const int64_t want[]={11,1076,606,155,117,52,49,47,25,
   17,1,2,5,5,60000,128,14,10,0,1};
  for(int i=0;i<20;i++){int64_t v=-1;
   ck("const rc",lp_c449_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_c449_constant(20,&v),
   LP_INVALID_ARGUMENT);
  ck("const null",lp_c449_constant(0,nullptr),
   LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  for(int i=0;i<32;i++){ck("str rc",lp_c449_string(i,&s),LP_OK);
   ck("str nonempty",s&&s[0]?1:0,1);}
  ck("str bad",lp_c449_string(32,&s),LP_INVALID_ARGUMENT);
  lp_c449_string(0,&s);cks("outfit file",s,
   "OutfitWearablesAndAttachmentTest");
  lp_c449_string(9,&s);cks("session excluded",s,"SessionTest");
  lp_c449_string(11,&s);cks("declutter trigger",s,
   "world_tools_teleport_history_trigger");
  lp_c449_string(23,&s);cks("dropActive",s,"dropActive");}
 /* AgentWearablesUpdate serial 4: shape/skin/undershirt */
 {int32_t codes[]={0,1,10};int32_t valid,distinct;
  ck("update rc",lp_c449_wearables_update_plan(4,codes,3,
   &valid,&distinct),LP_OK);
  ck("update valid",valid,1);ck("worn size 3",distinct,3);
  int32_t bad[]={0,17};
  lp_c449_wearables_update_plan(4,bad,2,&valid,&distinct);
  ck("bad code invalid",valid,0);
  int32_t dup[]={0,0,1};
  lp_c449_wearables_update_plan(5,dup,3,&valid,&distinct);
  ck("dup distinct",distinct,2);}
 /* wear outfit replace: ids = UUID suffixes from fixture */
 {LpC449Item worn[]={{10,10,0,0},{11,11,0,1},{19,19,0,10}};
  LpC449Item cofAtt[]={{13,13,1,0}}; /* link13->target13 */
  LpC449Item outfit[]={{22,12,0,14},{24,14,1,0}};
  int64_t detach[4],rez[4];int32_t points[4];
  int32_t dc,rc,wc;LpC449Item wearing[8];
  ck("wear rc",lp_c449_wear_outfit_plan(worn,3,cofAtt,1,
   outfit,2,1,detach,4,&dc,rez,points,4,&rc,wearing,8,&wc),
   LP_OK);
  ck("detach count",dc,1);ck("detach unwrapped target",
   (long long)detach[0],13);
  ck("rez count",rc,1);ck("rez unwrapped ring",
   (long long)rez[0],14);ck("rez 0x80",points[0],0x80);
  ck("wearing count",wc,3);
  /* shape, skin preserved; undershirt dropped; tattoo in */
  int has[17]={0};
  for(int i=0;i<wc;i++)has[wearing[i].code]=1;
  ck("shape kept",has[0],1);ck("skin kept",has[1],1);
  ck("undershirt dropped",has[10],0);ck("tattoo worn",has[14],1);
  for(int i=0;i<wc;i++)if(wearing[i].code==14)
   ck("tattoo target",(long long)wearing[i].target_id,12);
  /* takeoff: shape blocked, tattoo allowed */
  int32_t allowed,oc;LpC449Item out[8];
  lp_c449_takeoff_plan(0,wearing,wc,&allowed,out,8,&oc);
  ck("bodypart takeoff blocked",allowed,0);ck("unchanged",oc,3);
  lp_c449_takeoff_plan(14,wearing,wc,&allowed,out,8,&oc);
  ck("tattoo takeoff allowed",allowed,1);ck("after count",oc,2);
  int codes2[2]={out[0].code,out[1].code};
  ck("after shape+skin",codes2[0]+codes2[1],1);
  /* save outfit unwraps COF links */
  LpC449Item cof[]={{10,10,0,0},{13,13,1,0},{12,12,0,14}};
  /* model link id distinct from target for shape */
  cof[0].id=10010;cof[2].id=10012;
  int64_t targets[4];int32_t tc;
  lp_c449_save_link_targets(cof,3,targets,4,&tc);
  ck("save targets",tc,3);
  ck("shape target linked",(long long)targets[0],10);
  int link_leaked=0;
  for(int i=0;i<tc;i++)if(targets[i]==10010)link_leaked=1;
  ck("no link-to-link",link_leaked,0);}
 /* mesh: corrupt tri dropped, normals, broken alt bind */
 {int32_t idx[]={0,99,2,0,1,2};int32_t out[6],oc;
  lp_c449_mesh_triangles(idx,6,3,out,6,&oc);
  ck("only intact tri",oc,3);
  ck("idx0",out[0],0);ck("idx1",out[1],1);ck("idx2",out[2],2);
  int32_t neg[]={0,-1,2,2,1,0};
  lp_c449_mesh_triangles(neg,6,3,out,6,&oc);
  ck("negative dropped",oc,3);ck("kept unshifted",out[0],2);
  /* u16 normal (0.2,0.2,0.8) approx then normalize */
  float raw[3];
  int enc[3]={32768+6553,32768+6553,32768+26214};
  for(int i=0;i<3;i++)raw[i]=enc[i]/65535.f*2.f-1.f;
  float n[3];lp_c449_normalize_normal(raw[0],raw[1],raw[2],n);
  ckf("normal unit",std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]),1.f);
  ck("normal z largest",n[2]>n[0]&&n[2]>n[1]?1:0,1);
  float z[3];lp_c449_normalize_normal(0,0,0,z);
  ckf("zero normal",z[0]+z[1]+z[2],0.f);
  int32_t alt3[]={3};int32_t skin,alt;
  lp_c449_alt_bind_plan(1,alt3,1,&skin,&alt);
  ck("skin retained",skin,1);ck("alt null",alt,0);
  int32_t alt16[]={16};
  lp_c449_alt_bind_plan(1,alt16,1,&skin,&alt);
  ck("alt kept when 16",alt,1);
  int32_t alt2[]={16,16};
  lp_c449_alt_bind_plan(1,alt2,2,&skin,&alt);
  ck("alt count mismatch dropped",alt,0);}
 /* HUD pick zero-scale + malformed indices/short UVs */
 {float goodPos[]={-.5f,-.5f,-.5f,-.5f,.5f,-.5f,
   -.5f,.5f,.5f,-.5f,-.5f,-.5f,-.5f,.5f,.5f,-.5f,-.5f,.5f};
  float goodUv[]={0,0,1,0,1,1,0,0,1,1,0,1};
  int32_t goodIdx[]={0,1,2,3,4,5};
  float badPos[]={-.5f,-.5f,-.5f,-.5f,.5f,-.5f,-.5f,.5f,.5f};
  float shortUv[]={0,0};
  int32_t badIdx[]={0,99,2,0,1,2};
  LpC449HudPrim prims[2];
  prims[0]={1,{0,0,0},goodPos,18,goodUv,12,goodIdx,6};
  prims[1]={2,{0.05f,0.4f,0.4f},badPos,9,shortUv,2,badIdx,6};
  float origin[3]={-1,0,0},dir[3]={1,0,0};
  int64_t hitId;int32_t hit;
  ck("hud rc",lp_c449_hud_pick(origin,dir,prims,2,&hitId,&hit),
   LP_OK);
  ck("hud hit",hit,1);ck("hud valid prim",(long long)hitId,2);
  ck("hud only zero",lp_c449_hud_pick(origin,dir,prims,1,
   &hitId,&hit),LP_OK);
  ck("zero-scale no hit",hit,0);}
 /* SceneStore multi-hop kill + picker */
 {int64_t parents[]={10,11},children[]={11,12};
  int64_t animesh[]={12},spatial[]={10,11,12};
  int64_t removed[8];int32_t rc,ar,sr;
  lp_c449_kill_cleanup(10,parents,children,2,animesh,1,
   spatial,3,removed,8,&rc,&ar,&sr);
  ck("removed 3 hops",rc,3);ck("animesh cleaned",ar,0);
  ck("spatial cleaned",sr,0);
  int32_t pick,rig,prov;
  lp_c449_picker_plan(0,100,100,1,0,0.4f,0,&pick,&rig,&prov);
  ck("posed hat pickable",pick,1);ck("provider used",prov,1);
  lp_c449_picker_plan(100,100,100,1,0,0.4f,0,&pick,&rig,&prov);
  ck("mouselook own skipped",pick,0);
  lp_c449_picker_plan(0,100,100,1,1,0.01f,1,&pick,&rig,&prov);
  ck("rigged shirt pickable",pick,1);ck("rigged geom",rig,1);}
 /* MCP server residual */
 {int32_t st;
  lp_c449_mcp_auth_status(1,1,1,0,0,&st);ck("allowlisted 200",st,200);
  lp_c449_mcp_auth_status(1,0,1,0,0,&st);ck("unlisted 403",st,403);
  for(int i=0;i<5;i++){
   lp_c449_mcp_auth_status(1,1,0,i,0,&st);
   ck("bad bearer 401",st,401);}
  lp_c449_mcp_auth_status(1,1,1,5,0,&st);ck("locked 429",st,429);
  lp_c449_mcp_auth_status(1,1,1,5,59000,&st);ck("still locked",st,429);
  lp_c449_mcp_auth_status(1,1,1,5,65000,&st);ck("unlocked 200",st,200);
  char buf[256];int32_t valid;
  lp_c449_mcp_url_plan(0,"ws://relay.example.com/mcp",&valid,buf,256);
  ck("ws public invalid",valid,0);
  lp_c449_mcp_url_plan(1,"https://169.254.169.254/latest",&valid,buf,256);
  ck("metadata invalid",valid,0);
  lp_c449_mcp_url_plan(0,"wss://user:pass@relay.example.com/ws",
   &valid,buf,256);ck("userinfo invalid",valid,0);
  lp_c449_mcp_url_plan(1,"https://my-phone.example.org",&valid,buf,256);
  ck("public valid",valid,1);
  cks("normalized /mcp",buf,"https://my-phone.example.org/mcp");
  lp_c449_mcp_url_plan(1,"https://mcp.linkpoint.example/mcp",
   &valid,buf,256);ck("tunnel url valid",valid,1);
  cks("tunnel url kept",buf,"https://mcp.linkpoint.example/mcp");
  int32_t reply,rej,exec;const char*type;
  lp_c449_relay_frame_plan(0,&reply,&rej,&exec,&type);
  ck("ping reply",reply,1);cks("pong",type,"pong");
  lp_c449_relay_frame_plan(1,&reply,&rej,&exec,&type);
  ck("bad envelope rejected",rej,1);ck("bridge untouched",exec,0);
  lp_c449_relay_frame_plan(2,&reply,&rej,&exec,&type);
  ck("good reply",reply,1);cks("mcp_response",type,"mcp_response");
  ck("bridge exec 1",exec,1);
  const char*allow[]={"navigate_app","manage_session",
   "run_app_test_suite"};
  for(auto t:allow){int32_t perm;
   lp_c449_profile_permission(t,&perm);ck("profile ALLOW",perm,0);}
  const char*ask[]={"rez_prim","rename_object"};
  for(auto t:ask){int32_t perm;
   lp_c449_profile_permission(t,&perm);ck("floor ASK",perm,1);}
  char red[256];
  lp_c449_audit_redact(
   "manage_session action=login_credentials password=SuperSecretPassword123",
   red,256);
  ck("secret absent",std::strstr(red,"SuperSecretPassword123")?0:1,1);
  ck("redacted present",std::strstr(red,"password=[REDACTED]")?1:0,1);
  int32_t blocks,second;
  lp_c449_image_content_plan(1,&blocks,&second);
  ck("image blocks 2",blocks,2);ck("second image",second,1);}
 /* Prefs migration + catalog (c447 prefs pinned) */
 {int32_t scope,lan;
  lp_prefs_mcp_scope_get(nullptr,1,&scope);
  ck("legacy lan -> LAN",scope,LP_MCP_SCOPE_LAN);
  lp_prefs_mcp_scope_set(LP_MCP_SCOPE_INTERNET_RELAY,&lan);
  ck("relay clears lan",lan,0);
  lp_prefs_mcp_scope_set(LP_MCP_SCOPE_REMOTE_PUBLIC,&lan);
  ck("remote sets lan",lan,1);
  char buf[256];
  lp_prefs_mcp_url_store("  https://linkpoint.example.com/mcp  ",
   buf,256);cks("public url trimmed",buf,
   "https://linkpoint.example.com/mcp");
  lp_prefs_mcp_url_store("  wss://relay.example.com/ws  ",buf,256);
  cks("relay url trimmed",buf,"wss://relay.example.com/ws");
  const char*tools[]={"get_app_state","get_app_diagnostics",
   "list_saved_accounts","navigate_app","manage_session",
   "configure_viewer_settings","capture_viewport_and_scene",
   "run_app_test_suite","assert_app_state","control_movement",
   "teleport_history_action","send_social_message",
   "wear_or_detach_inventory"};
  for(auto t:tools){int32_t has;
   lp_c449_catalog_has(0,t,&has);ck("catalog tool",has,1);}
  const char*res[]={"linkpoint://app/state",
   "linkpoint://app/diagnostics","linkpoint://app/render-stats"};
  for(auto r:res){int32_t has;
   lp_c449_catalog_has(1,r,&has);ck("catalog resource",has,1);}
  int32_t has;lp_c449_catalog_has(0,"nope",&has);
  ck("catalog absent",has,0);}
 /* .mat scans */
 {int32_t match;char mb[64];
  const char*frag[]={"getUV0","getUV1","getColor",
   "getWorldPosition","getWorldTangentFrame",
   "getWorldViewVector","getWorldNormalVector",
   "getNormalizedViewportCoord"};
  for(auto f:frag){char code[128];
   std::snprintf(code,128,"void materialVertex(inout MaterialVertexInputs material){ %s(); }",f);
   lp_c449_mat_scan(code,0,&match,mb,64);
   ck("frag helper caught",match,1);cks("helper name",mb,f);}
  lp_c449_mat_scan("material.uv0; material.uv1;",0,&match,mb,64);
  ck("uv fields pass",match,0);
  lp_c449_mat_scan("// getUV0()\nmaterial.uv0;",0,&match,mb,64);
  ck("comment stripped",match,0);
  const char*res[]={"active","input","output","filter",
   "common","partition","resource","superp","sample",
   "subroutine","patch","fixed","half","sizeof","cast",
   "namespace","using","asm","class","union","enum",
   "typedef","template","this","packed","inline",
   "noinline","public","static","extern","external",
   "interface","long","short","double","unsigned","goto",
   "volatile","hvec2","hvec3","hvec4","dvec2","dvec3",
   "dvec4","fvec2","fvec3","fvec4"};
  for(auto r:res){char code[128];
   std::snprintf(code,128,"float %s;",r);
   lp_c449_mat_scan(code,1,&match,mb,64);
   ck("reserved caught",match,1);cks("reserved name",mb,r);}
  lp_c449_mat_scan("float dropActive;",1,&match,mb,64);
  ck("dropActive passes",match,0);
  lp_c449_mat_scan("/* active */ float dropActive;",1,&match,mb,64);
  ck("block comment stripped",match,0);
  int32_t ok;
  lp_c449_weather_mat_plan(0,
   "material.uv0 material.uv1 dropActive",
   "dropActive", &ok);ck("weather mat ok",ok,1);
  lp_c449_weather_mat_plan(1,
   "material.uv0 material.uv1 dropActive",
   "dropActive",&ok);ck("flipUV fails",ok,0);}
 /* Inventory link vectors (c447 functions pinned) */
 {char buf[64];int32_t yes,decision;
  lp_inv_asset_label(LP_ASSET_LINK,buf,64);cks("Link",buf,"Link");
  lp_inv_asset_label(LP_ASSET_LINK_FOLDER,buf,64);
  cks("Folder link",buf,"Folder link");
  lp_inv_asset_label(LP_ASSET_MATERIAL,buf,64);
  cks("Material",buf,"Material");
  lp_inv_link_label(24,7,7,buf,64);
  cks("Notecard link",buf,"Notecard link");
  lp_inv_link_label(24,5,-1,buf,64);
  cks("Clothing link",buf,"Clothing link");
  lp_inv_wearable_or_attachable(5,&yes);
  ck("cloth link wearable",yes,1);
  lp_inv_wearable_or_attachable(7,&yes);
  ck("notecard not wearable",yes,0);
  lp_inv_primary_tap(7,&decision);
  ck("notecard reader tap",decision,1);
  lp_inv_primary_tap(-1,&decision);
  ck("unresolved texture sheet",decision,3);}
 /* Teleport crystal banner vectors */
 {int32_t show,enter,exit_;
  lp_c449_banner_plan(0,0,0,0,&show,&enter,&exit_);
  ck("null hidden",show,0);
  lp_c449_banner_plan(1,1,0,0,&show,&enter,&exit_);
  ck("silent initiating hidden",show,0);
  lp_c449_banner_plan(1,1,1,0,&show,&enter,&exit_);
  ck("silent failed shown",show,1);
  lp_c449_banner_plan(1,0,0,0,&show,&enter,&exit_);
  ck("banner remote shown",show,1);
  lp_c449_banner_plan(1,0,0,1,&show,&enter,&exit_);
  ck("reduced enter none",enter,1);ck("reduced exit none",exit_,1);
  lp_c449_banner_plan(1,0,0,0,&show,&enter,&exit_);
  ck("animated enter",enter,0);ck("animated exit",exit_,0);}
 /* RecentTeleportCodec + filter fixtures (c447 pinned) */
 {LpTeleportEntry in[3]={};
  std::snprintf(in[0].region_name,128,"Ahern | Hub");
  in[0].region_handle=101;in[0].x=128;in[0].y=128;in[0].z=30;
  in[0].timestamp_ms=1000;
  in[1]=in[0];in[1].x=128.4f;in[1].y=128.2f;
  in[1].timestamp_ms=2000;
  std::snprintf(in[2].region_name,128,"Sandbox \\ Plaza");
  in[2].region_handle=202;in[2].x=64;in[2].y=192;in[2].z=24;
  in[2].timestamp_ms=5000;
  char enc[1024];int32_t len;
  lp_recent_teleport_encode(in,3,enc,1024,&len);
  LpTeleportEntry dec[8];int32_t dc;
  lp_recent_teleport_decode(enc,dec,8,&dc);
  ck("codec dedupe size",dc,2);
  cks("codec newest first",dec[0].region_name,"Sandbox \\ Plaza");
  ck("codec handle",(long long)dec[0].region_handle,202);
  cks("codec pipe escaped",dec[1].region_name,"Ahern | Hub");
  ck("codec nearby ts",(long long)dec[1].timestamp_ms,2000);
  /* lifecycle filter fixture */
  LpTeleportEntry plaza={},nearby={},sky={},daboom={};
  auto fill=[](LpTeleportEntry&e,const char*n,int64_t h,
   float x,float y,float z,int64_t ts){
   std::snprintf(e.region_name,128,"%s",n);
   e.region_handle=h;e.x=x;e.y=y;e.z=z;e.timestamp_ms=ts;};
  fill(plaza,"Ahern",100,128,128,30,1000);
  fill(nearby,"Ahern",100,128.5f,128.4f,30,2000);
  fill(sky,"Ahern",100,128,128,450,3000);
  fill(daboom,"Da Boom",200,64,96,25,4000);
  LpTeleportEntry incoming[2]={daboom,nearby};
  LpTeleportEntry existing[2]={sky,plaza};
  LpTeleportEntry merged[8];int32_t mc;
  lp_teleport_merge_recent(incoming,2,existing,2,32,
   merged,8,&mc);
  ck("merge size 3",mc,3);
  cks("merge[0] Da Boom",merged[0].region_name,"Da Boom");
  ckf("merge[1] sky z",merged[1].z,450);
  ck("merge[2] nearby ts",(long long)merged[2].timestamp_ms,2000);
  int32_t idx[8],fc;
  lp_teleport_filter(merged,mc,"  ",idx,8,&fc);ck("blank all",fc,3);
  lp_teleport_filter(merged,mc,"ahern",idx,8,&fc);
  ck("ahern 2",fc,2);ck("ahern first sky",idx[0],1);
  lp_teleport_filter(merged,mc,"ahern 450",idx,8,&fc);
  ck("ahern 450 one",fc,1);
  lp_teleport_filter(merged,mc,"64/96/25",idx,8,&fc);
  ck("coords one",fc,1);ck("coords daboom",idx[0],0);
  lp_teleport_filter(merged,mc,"nonexistent",idx,8,&fc);
  ck("nonexistent empty",fc,0);}
 std::printf("e_test_vectors_harness: %d checks, %d failures\n",
  checks,failures);
 return failures?1:0;
}
