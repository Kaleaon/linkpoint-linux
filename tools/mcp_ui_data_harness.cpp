/* mcp_ui_data_harness — cycle 447 sub-chunk C MCP
 * UI/data + D teleport/inventory contract. Pure. */
#include <cstdio>
#include <cstring>
#include <string>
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
static LpTeleportEntry te(const char*r,int64_t h,float x,float y,
 float z,int64_t ts){LpTeleportEntry e{};std::snprintf(
 e.region_name,sizeof e.region_name,"%s",r);
 e.region_handle=h;e.x=x;e.y=y;e.z=z;e.timestamp_ms=ts;return e;}
static LpInvItem ii(const char*id,const char*asset,int at,int inv,
 int flags){LpInvItem i{};std::snprintf(i.id,sizeof i.id,"%s",id);
 if(asset){std::snprintf(i.asset_id,sizeof i.asset_id,"%s",asset);
  i.has_asset_id=1;}
 i.asset_type=at;i.inv_type=inv;i.flags=flags;return i;}
int main(){
 {const int64_t want[]={4,3,48,16,6,8,512,32,2,200,260,220,
   180,150,216,460,16,12,840,64,36,48,420,10,96,30,60,24,25,
   49,56,57,38,20,10,6,18,12,1,0};
  for(int i=0;i<40;i++){int64_t v=-1;
   ck("const rc",lp_mcp_ui_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_mcp_ui_constant(40,&v),
   LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  for(int i=0;i<62;i++){ck("str rc",lp_mcp_ui_string(i,&s),LP_OK);
   ck("str nonempty",s&&s[0]?1:0,1);}
  ck("str bad",lp_mcp_ui_string(62,&s),LP_INVALID_ARGUMENT);
  lp_mcp_ui_string(36,&s);cks("mcp title",s,"MCP Agent Server");
  lp_mcp_ui_string(40,&s);
  cks("world subtitle",s,"Photo, Stats, Teleports, Gestures, Search & Camera");}
 /* scope/profile rows */
 {const char*tags[]={"mcp_scope_loopback","mcp_scope_lan",
   "mcp_scope_remote_public","mcp_scope_internet_relay"};
  for(int i=0;i<4;i++){LpMcpUiRow r;char tag[64];
   ck("scope rc",lp_mcp_ui_scope_row(i,&r,tag,64),LP_OK);
   ck("scope icon",r.icon,i);ck("scope min",r.min_height,48);
   ck("scope icon size",r.icon_size,16);ck("scope spacing",r.spacing,6);
   cks("scope tag",tag,tags[i]);}
  LpMcpUiRow r;char tag[64];
  ck("scope bad",lp_mcp_ui_scope_row(4,&r,tag,64),LP_INVALID_ARGUMENT);
  const char*pt[]={"mcp_profile_safe_default",
   "mcp_profile_interactive_ask","mcp_profile_full_app_test"};
  for(int i=0;i<3;i++){ck("profile rc",
    lp_mcp_ui_profile_row(i,&r,tag,64),LP_OK);
   ck("profile min",r.min_height,48);ck("profile spacing",r.spacing,8);
   cks("profile tag",tag,pt[i]);}}
 /* display URL */
 {char b[256];
  auto du=[&](int scope,int run,const char*ep,const char*rp,
   const char*ps,const char*rs){
   lp_mcp_ui_display_url(scope,run,ep,rp,ps,rs,8765,b,256);
   return std::string(b);};
  cks("relay stored",du(3,0,nullptr,nullptr,nullptr,
   "wss://r.example/mcp-relay").c_str(),"wss://r.example/mcp-relay");
  cks("relay placeholder",du(3,1,"http://127.0.0.1:8765/mcp",
   nullptr,nullptr,"").c_str(),
   "wss://your-relay.example.com/mcp-relay");
  cks("remote running public",du(2,1,"http://127.0.0.1:8765/mcp",
   "https://t.example/mcp","https://old.example/mcp",nullptr).c_str(),
   "https://t.example/mcp");
  cks("remote blank running falls stored",du(2,1,"x","",
   "https://old.example/mcp",nullptr).c_str(),
   "https://old.example/mcp");
  cks("remote placeholder",du(2,0,nullptr,nullptr,nullptr,
   nullptr).c_str(),"https://your-tunnel.example.com/mcp");
  cks("lan running",du(1,1,"http://192.168.1.5:8765/mcp",nullptr,
   nullptr,nullptr).c_str(),"http://192.168.1.5:8765/mcp");
  cks("lan stopped",du(1,0,nullptr,nullptr,nullptr,nullptr).c_str(),
   "http://0.0.0.0:8765/mcp");
  cks("loop stopped",du(0,0,nullptr,nullptr,nullptr,nullptr).c_str(),
   "http://127.0.0.1:8765/mcp");
  int show=-1;
  lp_mcp_ui_show_loopback(1,"http://127.0.0.1:8765/mcp",
   "wss://r.example/mcp-relay",&show);ck("show loopback",show,1);
  lp_mcp_ui_show_loopback(1,"http://127.0.0.1:8765/mcp",
   "http://127.0.0.1:8765/mcp",&show);ck("hide same loopback",show,0);
  lp_mcp_ui_show_loopback(0,"a","b",&show);ck("hide stopped",show,0);}
 /* status summary + url field */
 {char b[256];
  lp_mcp_ui_status_summary(2,3,"Connected via encrypted WSS relay",
   nullptr,b,256);
  cks("running relay",b,"Running \xc2\xb7 Internet WSS Relay (Connected via encrypted WSS relay)");
  lp_mcp_ui_status_summary(2,0,nullptr,nullptr,b,256);
  cks("running loop",b,"Running \xc2\xb7 Device Only (127.0.0.1)");
  lp_mcp_ui_status_summary(1,0,nullptr,nullptr,b,256);
  cks("starting",b,"Starting MCP server...");
  lp_mcp_ui_status_summary(3,0,nullptr,"bind failed",b,256);
  cks("failed",b,"Failed: bind failed");
  lp_mcp_ui_status_summary(0,0,nullptr,nullptr,b,256);
  cks("stopped",b,"Stopped \xc2\xb7 Toggle on to control & test Linkpoint via MCP");
  for(int scope=0;scope<4;scope++)for(int blank=0;blank<2;blank++)
   for(int valid=0;valid<2;valid++){LpMcpUiUrlField f;
    ck("urlfield rc",lp_mcp_ui_url_field(scope,blank,valid,&f),LP_OK);
    ck("show public",f.show_public,scope==2);
    ck("show relay",f.show_relay,scope==3);
    ck("banner",f.security_banner,scope>=2);
    ck("is error",f.is_error,(!blank&&!valid)?1:0);
    ck("apply",f.apply_enabled,valid);
    ck("support",f.support_kind,blank?0:(valid?2:1));
    ck("label kind",f.endpoint_label_kind,scope==3);
    ck("snippet",f.snippet_kind,scope==3);
    ck("validate kind",f.validate_kind,scope==3?0:1);}
  /* reuse cycle-445 validation as the UI does */
  LpMcpUrlResult vr;char norm[256],host[128],reason[256];
  ck("445 public valid rc",lp_mcp_validate_url(1,
   "https://tunnel.example.com", &vr,norm,256,host,128,reason,256),
   LP_OK);
  ck("445 public valid",vr.valid,1);
  cks("445 public normalized",norm,"https://tunnel.example.com/mcp");
  lp_mcp_validate_url(0,"wss://relay.example.com/mcp-relay",&vr,
   norm,256,host,128,reason,256);ck("445 relay valid",vr.valid,1);
  lp_mcp_validate_url(0,"ws://relay.example.com/mcp-relay",&vr,
   norm,256,host,128,reason,256);ck("445 relay cleartext invalid",
   vr.valid,0);}
 /* teleport entry labels/match/same-spot */
 {LpTeleportEntry e=te("Ahern",111,128.9f,64.2f,30.0f,1000);
  char c[64],d[192];
  lp_teleport_entry_labels(&e,c,64,d,192);
  cks("coords",c,"(128, 64, 30)");cks("display",d,"Ahern (128, 64, 30)");
  LpTeleportEntry neg=te("Neg",0,-1.5f,-0.5f,0.9f,0);
  lp_teleport_entry_labels(&neg,c,64,d,192);
  cks("coords trunc zero",c,"(-1, 0, 0)");
  const char*yes[]={"","  ","ahern","AHER","128, 64","128/64/30",
   "ahern/128/64/30","64, 30"};
  for(auto q:yes){int m=0;lp_teleport_matches_query(&e,q,&m);
   ck("match yes",m,1);}
  const char*no[]={"xyz","129","ahern/129","128,64"};
  for(auto q:no){int m=1;lp_teleport_matches_query(&e,q,&m);
   ck("match no",m,0);}
  int same=0;
  LpTeleportEntry near=te("Other",111,129.9f,64.2f,30.0f,2000);
  lp_teleport_same_spot(&e,&near,&same);ck("same handle near",same,1);
  LpTeleportEntry edge=te("Ahern",111,130.9f,64.2f,30.0f,0);
  lp_teleport_same_spot(&e,&edge,&same);ck("same exactly 2m",same,1);
  LpTeleportEntry far=te("Ahern",111,131.0f,64.2f,30.0f,0);
  lp_teleport_same_spot(&e,&far,&same);ck("far not same",same,0);
  LpTeleportEntry dh=te("Ahern",222,128.9f,64.2f,30.0f,0);
  lp_teleport_same_spot(&e,&dh,&same);ck("diff handle",same,0);
  LpTeleportEntry nh=te("AHERN",0,128.9f,64.2f,30.0f,0);
  lp_teleport_same_spot(&e,&nh,&same);ck("zero handle name ci",same,1);
  LpTeleportEntry nn=te("Elsewhere",0,128.9f,64.2f,30.0f,0);
  lp_teleport_same_spot(&e,&nn,&same);ck("zero handle diff name",same,0);}
 /* merge/filter */
 {LpTeleportEntry in[]={te("B",2,10,10,10,200),
    te("A",1,10,10,10,300),te("  ",3,0,0,0,999),
    te("A",1,11,10,10,250)};
  LpTeleportEntry ex[]={te("C",3,50,50,50,100),
    te("B",2,10.5f,10,10,150)};
  LpTeleportEntry out[40];int n=0;
  lp_teleport_merge_recent(in,4,ex,2,32,out,40,&n);
  ck("merge count",n,3);
  cks("merge newest first",out[0].region_name,"A");
  ck("merge newest ts",out[0].timestamp_ms,300);
  cks("merge second",out[1].region_name,"B");
  cks("merge third",out[2].region_name,"C");
  lp_teleport_merge_recent(in,4,ex,2,2,out,40,&n);
  ck("merge cap2",n,2);
  lp_teleport_merge_recent(in,4,ex,2,0,out,40,&n);
  ck("merge cap0",n,0);
  /* stable tie: equal ts keeps incoming order */
  LpTeleportEntry tie[]={te("First",1,0,0,0,500),
    te("Second",2,100,100,100,500)};
  lp_teleport_merge_recent(tie,2,nullptr,0,32,out,40,&n);
  cks("tie stable 1",out[0].region_name,"First");
  cks("tie stable 2",out[1].region_name,"Second");
  /* 40 distinct -> cap 32 */
  LpTeleportEntry many[40];
  for(int i=0;i<40;i++){char rn[16];
   std::snprintf(rn,16,"R%d",i);
   many[i]=te(rn,1000+i,(float)(i*10),0,0,1000+i);}
  lp_teleport_merge_recent(many,40,nullptr,0,32,out,40,&n);
  ck("merge max32",n,32);cks("merge max newest",out[0].region_name,"R39");
  int idx[40];
  lp_teleport_filter(many,40,"",idx,40,&n);ck("filter blank all",n,40);
  lp_teleport_filter(many,40,"r1",idx,40,&n);
  ck("filter r1 count",n,11); /* R1,R10..R19 */
  LpTeleportEntry fe[]={te("Ahern",1,128,64,30,1),
    te("Ahern",1,10,10,10,2),te("Beta",2,128,64,30,3)};
  lp_teleport_filter(fe,3,"ahern 128",idx,40,&n);
  ck("filter tokens all",n,1);ck("filter token idx",idx[0],0);
  lp_teleport_filter(fe,3,"  ahern   128/64 ",idx,40,&n);
  ck("filter ws tokens",n,1);
  lp_teleport_filter(fe,3,"nomatch",idx,40,&n);ck("filter none",n,0);}
 /* age */
 {char b[64];int64_t now=10000000000LL;
  auto age=[&](int64_t ts){lp_recent_teleport_age(ts,now,b,64);
   return std::string(b);};
  cks("age zero",age(0).c_str(),"");
  cks("age neg",age(-5).c_str(),"");
  cks("age future",age(now+60000).c_str(),"Just now");
  cks("age 59s",age(now-59000).c_str(),"Just now");
  cks("age 1m",age(now-60000).c_str(),"1m ago");
  cks("age 59m",age(now-59*60000).c_str(),"59m ago");
  cks("age 1h",age(now-3600000).c_str(),"1h ago");
  cks("age 23h",age(now-23*3600000LL).c_str(),"23h ago");
  cks("age 1d",age(now-24*3600000LL).c_str(),"1d ago");
  cks("age 30d",age(now-30*24*3600000LL).c_str(),"30d ago");}
 /* codec */
 {LpTeleportEntry e[]={te("Ahern",111,128.0f,64.5f,30.25f,1000),
    te("Pipe|Back\\Slash",0,1,2,3,2000)};
  char buf[1024];int len=0;
  lp_recent_teleport_encode(e,2,buf,1024,&len);
  cks("encode exact",buf,
   "Ahern|111|128.0|64.5|30.25|1000\nPipe\\pBack\\\\Slash|0|1.0|2.0|3.0|2000");
  ck("encode len",len,(long long)std::strlen(buf));
  LpTeleportEntry out[40];int n=0;
  lp_recent_teleport_decode(buf,out,40,&n);
  ck("decode count",n,2);
  cks("decode newest region",out[0].region_name,"Pipe|Back\\Slash");
  ck("decode handle",out[1].region_handle,111);
  ck("decode x100",(long long)(out[1].x*100),12800);
  lp_recent_teleport_decode(nullptr,out,40,&n);ck("decode null",n,0);
  lp_recent_teleport_decode("  \n ",out,40,&n);ck("decode blank",n,0);
  lp_recent_teleport_decode(
   "Good|7|1|2|3|500\nBad|xx|1|2|3|400\nShort|1|2\n"
   "|7|1|2|3|300\nExtra|8|4|5|6|600|ignored\n"
   "NoTs|9|1|2|3|oops\nBadX|9|zz|2|3|700\n"
   "  Trimmed  |10|1|2|3|800",out,40,&n);
  ck("decode skips",n,4);
  cks("decode trimmed newest",out[0].region_name,"Trimmed");
  cks("decode extra parts",out[1].region_name,"Extra");
  ck("decode bad ts zero",out[3].timestamp_ms,0);
  /* encode take 32 */
  LpTeleportEntry many[40];
  for(int i=0;i<40;i++){char rn[16];std::snprintf(rn,16,"R%d",i);
   many[i]=te(rn,i,0,0,0,i);}
  static char big[8192];
  lp_recent_teleport_encode(many,40,big,8192,&len);
  int lines=1;for(char*p=big;*p;p++)if(*p=='\n')lines++;
  ck("encode take32 lines",lines,32);
  /* newline in region removed on encode */
  LpTeleportEntry nl[]={te("A\nB",1,0,0,0,1)};
  lp_recent_teleport_encode(nl,1,buf,1024,&len);
  cks("encode newline removed",buf,"AB|1|0.0|0.0|0.0|1");
  /* unesc unknown escape drops backslash */
  lp_recent_teleport_decode("A\\qB|1|0|0|0|5",out,40,&n);
  cks("unesc unknown",out[0].region_name,"AqB");}
 /* dropdown/banner */
 {for(int eo=-1;eo<=1;eo++)for(int internal=0;internal<2;internal++)
   for(int trig=0;trig<2;trig++){LpTeleportDropdownPlan p;
    lp_teleport_dropdown_plan(eo,internal,trig,3,2,1,1,&p);
    ck("dd expanded",p.is_expanded,eo>=0?eo:internal);
    ck("dd chevron",p.chevron_deg,p.is_expanded?180:0);
    ck("dd state list",p.state,0);
    ck("dd close",p.show_close,trig?0:1);
    ck("dd clear all",p.show_clear_all,1);
    ck("dd search clear",p.show_search_clear,1);}
  LpTeleportDropdownPlan p;
  lp_teleport_dropdown_plan(-1,0,1,0,0,0,1,&p);
  ck("dd empty state",p.state,1);ck("dd empty subtitle",p.trigger_subtitle_kind,0);
  ck("dd empty no clear",p.show_clear_all,0);
  lp_teleport_dropdown_plan(-1,1,1,5,0,1,0,&p);
  ck("dd nomatch state",p.state,2);ck("dd show all",p.show_all_count,5);
  for(int has=0;has<2;has++)for(int silent=0;silent<2;silent++)
   for(int failed=0;failed<2;failed++)for(int rm=0;rm<2;rm++){
    LpTeleportBannerPlan bp;
    lp_teleport_banner_plan(has,silent,failed,rm,&bp);
    ck("banner show",bp.show,(has&&(!silent||failed))?1:0);
    ck("banner enter",bp.enter_kind,rm?0:1);
    ck("banner exit",bp.exit_kind,rm?0:1);
    ck("banner enter ms",bp.enter_fade_ms,200);
    ck("banner exit ms",bp.exit_fade_ms,260);
    ck("banner progress",bp.progress_ms,rm?0:220);
    ck("banner snap",bp.progress_snap,rm);
    ck("banner logo anim",bp.logo_animated,failed?0:1);
    ck("banner logo tint",bp.logo_error_tint,failed);}}
 /* root overlay/nav/split */
 {LpRootOverlayPlan p;
  auto ov=[&](int pend,int disc,const char*t,const char*m,
   const char*o){lp_root_mcp_overlay_plan(pend,disc,t,m,o,&p);
   return p.show;};
  ck("ov none pending",ov(0,0,"CHAT",nullptr,nullptr),0);
  ck("ov chat shows",ov(2,0,"CHAT",nullptr,nullptr),1);
  ck("ov queue",p.queue_count,2);ck("ov maxw",p.max_width,460);
  ck("ov world suppressed",ov(1,0,"WORLD",nullptr,nullptr),0);
  ck("ov more mcp suppressed",ov(1,0,"MORE","MCP_AGENT",nullptr),0);
  ck("ov more other shows",ov(1,0,"MORE","SETTINGS",nullptr),1);
  ck("ov login mcp suppressed",ov(1,1,nullptr,nullptr,"MCP_AGENT"),0);
  ck("ov login other shows",ov(1,1,nullptr,nullptr,"SETTINGS"),1);
  ck("ov disconnected world tab shows",ov(1,1,"WORLD",nullptr,nullptr),1);
  LpRootNavPlan np;
  lp_root_nav_plan(0,4,0,0,&np); /* WORLD tab index 4 */
  ck("nav tab world apply",np.apply,1);ck("nav tab world zen keep",np.zen_out,-1);
  lp_root_nav_plan(0,0,0,0,&np);
  ck("nav tab chat zen clear",np.zen_out,0);
  lp_root_nav_plan(0,-1,0,0,&np);
  ck("nav tab unmatched",np.apply,0);ck("nav consume always",np.consume,1);
  lp_root_nav_plan(1,0,0,1,&np);
  ck("nav zen on force world",np.force_world,1);ck("nav zen out",np.zen_out,1);
  lp_root_nav_plan(1,0,0,0,&np);
  ck("nav zen off",np.zen_out,0);ck("nav zen off no force",np.force_world,0);
  lp_root_nav_plan(2,0,1,0,&np);
  ck("nav more null clears",np.clear_more,1);ck("nav more null no apply",np.apply,0);
  lp_root_nav_plan(2,3,0,0,&np);ck("nav more apply",np.apply,1);
  lp_root_nav_plan(3,-1,0,0,&np);ck("nav tool unmatched consume",np.consume,1);
  lp_root_nav_plan(4,4,0,0,&np);
  ck("nav overlay diagnostics direct",np.diagnostics_direct,1);
  lp_root_nav_plan(4,5,0,0,&np);
  ck("nav overlay mcp",np.apply,1);ck("nav overlay mcp not diag",np.diagnostics_direct,0);
  for(int w:{0,839,840,841,1920})for(int en=0;en<2;en++)
   for(int zen=0;zen<2;zen++){LpRootSplitPlan sp;
    lp_root_split_plan(1,0,zen,w,en,1,1,&sp);
    ck("split use",sp.use_split,(!zen&&w>=840&&en)?1:0);
    ck("split expand",sp.show_expand,(!zen&&w>=840&&!en)?1:0);
    ck("split weights",sp.world_weight_pct+sp.pane_weight_pct,100);
    ck("split keep ready",sp.keep_world_ready,1);
    ck("split banners",sp.banners_shown,zen?0:1);}
  LpRootSplitPlan sp;
  lp_root_split_plan(0,1,0,1920,1,0,1,&sp);
  ck("split radar autopilot hidden",sp.autopilot_shown,0);
  ck("split not world",sp.use_split,0);ck("keep bg off",sp.keep_world_ready,0);}
 /* prefs */
 {int scope=-1,flag=-1;char b[600];
  const char*names[]={"LOOPBACK","LAN","REMOTE_PUBLIC","INTERNET_RELAY"};
  for(int i=0;i<4;i++){lp_prefs_mcp_scope_get(names[i],0,&scope);
   ck("prefs scope saved",scope,i);
   lp_prefs_mcp_scope_set(i,&flag);
   ck("prefs scope lan flag",flag,(i==1||i==2)?1:0);}
  lp_prefs_mcp_scope_get(nullptr,1,&scope);ck("prefs legacy lan",scope,1);
  lp_prefs_mcp_scope_get(nullptr,0,&scope);ck("prefs legacy loop",scope,0);
  lp_prefs_mcp_scope_get("bogus",1,&scope);ck("prefs bogus falls lan",scope,1);
  lp_prefs_mcp_scope_get("lan",0,&scope);ck("prefs lowercase not parsed",scope,0);
  lp_prefs_mcp_url_store("  https://x.example/mcp  ",b,600);
  cks("prefs url trim",b,"https://x.example/mcp");
  std::string long_url(600,'a');
  lp_prefs_mcp_url_store(long_url.c_str(),b,600);
  ck("prefs url take512",(long long)std::strlen(b),512);
  lp_prefs_mcp_url_store(nullptr,b,600);cks("prefs url null",b,"");
  lp_prefs_recent_teleport_key("Agni",b,600);
  cks("recent key",b,"recent_teleports_agni");
  lp_prefs_recent_teleport_key("",b,600);
  cks("recent key blank",b,"recent_teleports_default");
  lp_prefs_recent_teleport_key("  My Grid! #1 ",b,600);
  cks("recent key sanitize",b,"recent_teleports_my_grid___1");
  lp_prefs_recent_teleport_key("a.b-c_d",b,600);
  cks("recent key keep punct",b,"recent_teleports_a.b-c_d");}
 /* inventory labels/tap/wearable */
 {char b[128];
  struct{int t;const char*l;} labels[]={{0,"Texture"},{1,"Sound"},
   {2,"Calling card"},{3,"Landmark"},{5,"Clothing"},{6,"Object"},
   {7,"Notecard"},{10,"Script"},{13,"Body part"},{20,"Animation"},
   {21,"Gesture"},{24,"Link"},{25,"Folder link"},{49,"Mesh"},
   {56,"Settings"},{57,"Material"},{99,"Item (99)"},{-1,"Item (-1)"}};
  for(auto&x:labels){lp_inv_asset_label(x.t,b,128);
   cks("asset label",b,x.l);}
  lp_inv_link_label(24,5,24,b,128);cks("clothing link",b,"Clothing link");
  lp_inv_link_label(24,24,24,b,128);cks("plain link",b,"Link");
  lp_inv_link_label(24,57,24,b,128);cks("material link",b,"Material link");
  lp_inv_link_label(25,25,25,b,128);cks("folder link label",b,"Folder link");
  lp_inv_link_label(5,5,5,b,128);cks("direct label",b,"Clothing");
  for(int t=-2;t<60;t++){int yes=0,dec=-1;
   lp_inv_wearable_or_attachable(t,&yes);
   ck("wearable eff",yes,(t==5||t==13||t==6)?1:0);
   lp_inv_primary_tap(t,&dec);
   ck("primary tap",dec,t==3?0:t==7?1:t==0?2:3);}}
 /* link resolution */
 {LpInvItem items[]={
   ii("link1","cloth1",24,18,4),ii("cloth1",nullptr,5,18,4),
   ii("link2","link1",24,18,4),ii("orphan","missing",24,22,0),
   ii("nullasset",nullptr,24,7,0),
   ii("cycleA","cycleB",24,18,1),ii("cycleB","cycleA",24,18,1),
   ii("folderlink","cloth1",25,0,0)};
  int idx=-1,type=-1,code=-2;char b[128];
  lp_inv_find_item(items,8,"cloth1",&idx);ck("find",idx,1);
  lp_inv_find_item(items,8,"nope",&idx);ck("find miss",idx,-1);
  lp_inv_resolve_item(items,8,0,&idx);ck("resolve link",idx,1);
  lp_inv_resolve_item(items,8,2,&idx);ck("resolve chain",idx,1);
  lp_inv_resolve_item(items,8,3,&idx);ck("resolve orphan self",idx,3);
  lp_inv_resolve_item(items,8,4,&idx);ck("resolve null self",idx,4);
  lp_inv_resolve_item(items,8,5,&idx);ck("resolve cycle returns A",idx,5);
  lp_inv_resolve_item(items,8,7,&idx);ck("folder link not followed",idx,7);
  lp_inv_link_target_id(items,8,2,b,128);cks("target chain",b,"cloth1");
  lp_inv_link_target_id(items,8,3,b,128);cks("target unloaded",b,"missing");
  lp_inv_link_target_id(items,8,4,b,128);cks("target null self",b,"nullasset");
  lp_inv_link_target_id(items,8,5,b,128);cks("target cycle",b,"cycleA");
  lp_inv_link_target_id(items,8,1,b,128);cks("target direct",b,"cloth1");
  lp_inv_effective_asset_type(items,8,0,&type);ck("eff resolved",type,5);
  lp_inv_effective_asset_type(items,8,3,&type);ck("eff inv22 mesh",type,49);
  lp_inv_effective_asset_type(items,8,4,&type);ck("eff inv7",type,7);
  /* invType fallback map, unresolved link */
  struct{int inv;int flags;int want;} fb[]={{0,0,0},{15,0,0},{1,0,1},
   {2,0,2},{3,0,3},{6,0,6},{17,0,6},{7,0,7},{10,0,10},
   {18,0,5},{18,1,13},{18,2,13},{18,3,13},{18,4,5},{18,16,5},
   {18,17,5},{18,0x104,5},{19,0,20},{20,0,21},{22,0,49},
   {25,0,56},{26,0,57},{99,0,24},{24,0,24}};
  for(auto&x:fb){LpInvItem one[]={ii("L","missing",24,x.inv,x.flags)};
   lp_inv_effective_asset_type(one,1,0,&type);
   ck("eff fallback",type,x.want);}
  lp_inv_resolve_wearable(items,8,0,&code);ck("wearable resolved",code,4);
  lp_inv_resolve_wearable(items,8,3,&code);ck("wearable none",code,-1);
  struct{int at;int inv;int flags;int want;} wr[]={
   {5,18,0,0},{13,18,1,1},{5,18,16,16},{5,18,17,-1},
   {24,18,0,-1},{24,18,1,1},{24,18,16,16},{24,18,17,-1},
   {24,7,4,-1},{6,6,4,-1}};
  for(auto&x:wr){LpInvItem one[]={ii("L","missing",x.at,x.inv,x.flags)};
   lp_inv_resolve_wearable(one,1,0,&code);
   ck("wearable resolve",code,x.want);}
  const char*lab=nullptr;int bp=-1,bom=-1;
  const char*wl[]={"Shape","Skin","Hair","Eyes","Shirt","Pants",
   "Shoes","Socks","Jacket","Gloves","Undershirt","Underpants",
   "Skirt","Alpha Mask","Tattoo","Physics","Universal BoM"};
  for(int i=0;i<17;i++){lp_inv_wearable_info(i,&lab,&bp,&bom);
   cks("wearable label",lab,wl[i]);ck("wearable bp",bp,i<=3);
   ck("wearable bom",bom,(i==13||i==14||i==16)?1:0);}
  ck("wearable info bad",lp_inv_wearable_info(17,&lab,&bp,&bom),
   LP_INVALID_ARGUMENT);}
 /* login/world/bom/breadcrumbs */
 {const char*title=nullptr;int back=-1,content=-1;
  const char*titles[]={"","Settings","Controls & Keybindings",
   "Developer Settings","Diagnostics & Bug Reports","MCP Agent Server"};
  const int backs[]={0,0,1,1,4,0};
  for(int i=0;i<6;i++){lp_login_overlay_plan(i,&title,&back,&content);
   cks("overlay title",title,titles[i]);ck("overlay back",back,backs[i]);
   ck("overlay content",content,i);}
  int upd=-1,mh=0,sp=0;
  lp_world_tools_plan(95,&upd,&mh,&sp);ck("stats under 96",upd,0);
  lp_world_tools_plan(96,&upd,&mh,&sp);ck("stats at 96",upd,1);
  ck("tools max height",mh,420);ck("tools spacing",sp,10);
  LpBomWorn worn[3]{};LpBomLive live[3]{};LpBomEntry out[8];
  auto setid=[](char*dst,const char*s){
   std::snprintf(dst,64,"%s",s);};
  setid(worn[0].id,"w1");setid(worn[0].target_id,"t1");
  worn[0].is_wearable=1;worn[0].slot_code=14;
  worn[0].effective_type=5;
  setid(worn[1].id,"w2");setid(worn[1].target_id,"w2");
  worn[1].is_wearable=0;worn[1].slot_code=4;
  setid(worn[2].id,"w3");setid(worn[2].target_id,"t3");
  worn[2].is_wearable=1;worn[2].slot_code=-1;
  worn[2].effective_type=13;worn[2].resolved_name_blank=1;
  setid(live[0].item_id,"t1");live[0].slot_code=14;
  setid(live[1].item_id,"live1");live[1].slot_code=13;
  live[1].loaded_found=1;live[1].loaded_name_blank=0;
  setid(live[2].item_id,"live2");live[2].slot_code=4;
  live[2].loaded_found=0;
  int n=0,bom=0;
  lp_bom_entries_plan(worn,3,live,3,out,8,&n,&bom);
  ck("bom entries",n,4);ck("bom count",bom,2);
  ck("bom first slot",out[0].slot_code,14);
  ck("bom body part label kind",out[1].label_kind,1);
  ck("bom name fallback item",out[1].name_source,1);
  ck("bom live loaded name",out[2].name_source,2);
  ck("bom live slot label name",out[3].name_source,3);
  char b[256];lp_bom_summary(4,2,1,b,256);
  cks("bom summary",b,"4 wearables (2 BoM layers) \xc2\xb7 1 classic slot(s) BoM-active");
  int kept=0,start=0;
  lp_bug_breadcrumbs_plan(0,0,100,&kept,&start);
  ck("crumbs default kept",kept,30);ck("crumbs start",start,70);
  lp_bug_breadcrumbs_plan(1,0,10,&kept,&start);ck("crumbs clamp low",kept,1);
  lp_bug_breadcrumbs_plan(1,999,100,&kept,&start);
  ck("crumbs clamp 60",kept,60);ck("crumbs clamp start",start,40);
  lp_bug_breadcrumbs_plan(1,30,5,&kept,&start);
  ck("crumbs fewer",kept,5);ck("crumbs fewer start",start,0);}
 std::printf("mcp_ui_data_harness: %d checks, %d failures\n",
  checks,failures);
 return failures?1:0;
}
