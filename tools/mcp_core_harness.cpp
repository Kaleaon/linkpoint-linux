/* mcp_core_harness — cycle 445 sub-chunk A core MCP
 * relay/protocol/policy contract. Pure; no socket/Qt. */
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
int main(){
 {const int64_t want[]={8765,65536,5,60000,8,55000,32,
   45000,100,48,40,160,120,10,12,16,32,4,3,7,3,30,10,4,
   443,80,64,4096,128,20250326};
  for(int i=0;i<30;i++){int64_t v=-1;
   ck("const rc",lp_mcp_core_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_mcp_core_constant(30,&v),
   LP_INVALID_ARGUMENT);
  ck("const null",lp_mcp_core_constant(0,nullptr),
   LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  ck("str rc",lp_mcp_core_string(2,&s),LP_OK);
  cks("version 1.1.0",s,"1.1.0");
  ck("str proto",lp_mcp_core_string(0,&s),LP_OK);
  cks("protocol",s,"2025-03-26");
  ck("str bad",lp_mcp_core_string(21,&s),LP_INVALID_ARGUMENT);}
 /* scopes/profiles/categories/permissions */
 {const char*lab[]={"Device Only (127.0.0.1)",
   "Private Wi-Fi / LAN","Public / Tunnel Direct",
   "Internet WSS Relay"};
  for(int i=0;i<4;i++){const char*l,*sm;
   ck("scope rc",lp_mcp_scope_info(i,&l,&sm),LP_OK);
   cks("scope label",l,lab[i]);ck("scope summary",sm[0]!=0,1);}
  const char*l,*sm;
  ck("scope bad",lp_mcp_scope_info(4,&l,&sm),
   LP_INVALID_ARGUMENT);
  const char*pl[]={"Safe Default","Guided (Ask)",
   "Full App & Test Mode"};
  for(int i=0;i<3;i++){ck("profile rc",
    lp_mcp_profile_info(i,&l,&sm),LP_OK);
   cks("profile label",l,pl[i]);}
  ck("profile bad",lp_mcp_profile_info(3,&l,&sm),
   LP_INVALID_ARGUMENT);
  const char*cl[]={"Read-Only Inspection",
   "App Control & Navigation","App Testing & QA",
   "Navigation & Camera","Social & Avatar",
   "Weather & Photography","World Building"};
  for(int i=0;i<7;i++)cks("cat label",
   lp_mcp_category_label(i),cl[i]);
  ck("cat bad",lp_mcp_category_label(7)==nullptr,1);
  const char*pm[]={"Off","Ask","Allow"};
  for(int i=0;i<3;i++)cks("perm label",
   lp_mcp_permission_label(i),pm[i]);
  ck("perm bad",lp_mcp_permission_label(-1)==nullptr,1);}
 /* catalog: names, category/default/floor tallies */
 {const char*names[]={"get_avatar_status",
   "get_nearby_avatars","search_scene_objects",
   "get_recent_chat","get_inventory_summary",
   "get_camera_and_weather","get_app_state",
   "get_app_diagnostics","list_saved_accounts",
   "navigate_app","manage_session",
   "configure_viewer_settings","capture_viewport_and_scene",
   "run_app_test_suite","assert_app_state",
   "walk_to_position","control_movement","stop_movement",
   "teleport_to_slurl","teleport_history_action",
   "sit_or_stand","set_camera_preset","send_local_chat",
   "send_social_message","wear_or_detach_inventory",
   "apply_avatar_pose","set_weather","set_cinematic_look",
   "rez_prim","rename_object"};
  int catn[7]={0},permn[3]={0},floors=0,props=0,reqs=0;
  for(int i=0;i<30;i++){LpMcpToolInfo t;
   ck("tool rc",lp_mcp_tool_info(i,&t),LP_OK);
   cks("tool name",t.name,names[i]);
   ck("tool index",lp_mcp_tool_index(names[i]),i);
   catn[t.category]++;permn[t.default_permission]++;
   floors+=t.require_confirmation_floor;
   props+=t.prop_count;reqs+=t.required_count;
   for(int j=0;j<t.prop_count;j++){const char*pn,*pt;
    int32_t rq;ck("prop rc",
     lp_mcp_tool_prop(i,j,&pn,&pt,&rq),LP_OK);
    ck("prop type known",
     !std::strcmp(pt,"string")||!std::strcmp(pt,"number")||
     !std::strcmp(pt,"integer")||!std::strcmp(pt,"boolean"),1);}}
  const int wc[]={9,3,3,7,4,2,2};
  for(int i=0;i<7;i++)ck("cat tally",catn[i],wc[i]);
  ck("default ALLOW tally",permn[2],12);
  ck("default ASK tally",permn[1],16);
  ck("default OFF tally",permn[0],2);
  ck("floor tally",floors,2);
  ck("prop total",props,84);
  ck("required total",reqs,16);
  ck("tool unknown",lp_mcp_tool_index("nope"),-1);
  ck("tool null",lp_mcp_tool_index(nullptr),-1);
  LpMcpToolInfo t;
  ck("tool bad",lp_mcp_tool_info(30,&t),LP_INVALID_ARGUMENT);
  const char*pn,*pt;int32_t rq;
  ck("prop oob",lp_mcp_tool_prop(0,0,&pn,&pt,&rq),
   LP_INVALID_ARGUMENT);
  /* spot props */
  int ms=lp_mcp_tool_index("manage_session");
  ck("manage props",lp_mcp_tool_prop(ms,3,&pn,&pt,&rq),LP_OK);
  cks("manage prop3",pn,"password");ck("pw optional",rq,0);
  ck("manage prop0",lp_mcp_tool_prop(ms,0,&pn,&pt,&rq),LP_OK);
  cks("action",pn,"action");ck("action required",rq,1);
  int wk=lp_mcp_tool_index("walk_to_position");
  lp_mcp_tool_info(wk,&t);ck("walk req 2",t.required_count,2);
  int rz=lp_mcp_tool_index("rez_prim");
  lp_mcp_tool_info(rz,&t);ck("rez floor",t.require_confirmation_floor,1);
  ck("rez off",t.default_permission,LP_MCP_PERM_OFF);}
 /* resources + prompts */
 {const char*u,*n,*m;
  for(int i=0;i<10;i++){ck("res rc",
    lp_mcp_resource_info(i,&u,&n,&m),LP_OK);
   ck("res uri prefix",
    std::strncmp(u,"linkpoint://",12)==0,1);
   cks("res mime",m,"application/json");}
  ck("res bad",lp_mcp_resource_info(10,&u,&n,&m),
   LP_INVALID_ARGUMENT);
  lp_mcp_resource_info(0,&u,&n,&m);
  cks("res0",u,"linkpoint://session/status");
  const char*d,*tpl;
  const char*pn2[]={"tour_guide","photo_director",
   "safety_check","run_full_app_qa"};
  for(int i=0;i<4;i++){ck("prompt rc",
    lp_mcp_prompt_info(i,&n,&d,&tpl),LP_OK);
   cks("prompt name",n,pn2[i]);ck("tpl nonempty",tpl[0]!=0,1);}
  ck("prompt bad",lp_mcp_prompt_info(4,&n,&d,&tpl),
   LP_INVALID_ARGUMENT);}
 /* schema plan */
 {LpMcpSchemaPlan sp;
  ck("schema empty",lp_mcp_schema_plan(0,0,&sp),LP_OK);
  ck("empty props key",sp.has_properties,1);
  ck("empty no required",sp.has_required,0);
  ck("schema req",lp_mcp_schema_plan(3,1,&sp),LP_OK);
  ck("has required",sp.has_required,1);
  ck("schema bad",lp_mcp_schema_plan(1,2,&sp),
   LP_INVALID_ARGUMENT);
  ck("schema neg",lp_mcp_schema_plan(-1,0,&sp),
   LP_INVALID_ARGUMENT);}
 /* host class */
 {struct{const char*h;int priv,ll,meta,loop;} cases[]={
   {"10.0.0.5",1,0,0,0},{"172.15.0.1",0,0,0,0},
   {"172.16.0.1",1,0,0,0},{"172.31.255.1",1,0,0,0},
   {"172.32.0.1",0,0,0,0},{"192.168.1.9",1,0,0,0},
   {"192.169.1.9",0,0,0,0},{"169.254.1.1",0,1,0,0},
   {"169.254.169.254",0,1,1,0},
   {"metadata.google.internal",0,0,1,0},
   {"metadata.goog",0,0,1,0},{"100.100.100.200",0,0,1,0},
   {"fd00:ec2::254",0,0,1,0},{"127.0.0.1",0,0,0,1},
   {"localhost",0,0,0,1},{"::1",0,0,0,1},
   {"8.8.8.8",0,0,0,0},{"999.1.1.1",0,0,0,0},
   {"example.org",0,0,0,0}};
  for(auto&c:cases){int32_t a,b,d,e;
   ck("hostclass rc",lp_mcp_host_class(c.h,&a,&b,&d,&e),LP_OK);
   ck("private",a,c.priv);ck("linklocal",b,c.ll);
   ck("metadata",d,c.meta);ck("loopback",e,c.loop);}
  int32_t a,b,d,e;
  ck("hostclass null",lp_mcp_host_class(nullptr,&a,&b,&d,&e),
   LP_INVALID_ARGUMENT);}
 /* URL validation */
 {char norm[256],host[128],reason[256];LpMcpUrlResult r;
  auto v=[&](int kind,const char*url){
   return lp_mcp_validate_url(kind,url,&r,norm,sizeof norm,
    host,sizeof host,reason,sizeof reason);};
  ck("relay wss rc",v(0,"wss://relay.example.org/room"),LP_OK);
  ck("relay wss valid",r.valid,1);ck("wss port",r.port,443);
  ck("wss tls",r.is_tls,1);cks("wss host",host,"relay.example.org");
  cks("wss norm",norm,"wss://relay.example.org/room");
  cks("valid reason empty",reason,"");
  v(0,"wss://relay.example.org:8443/r");ck("wss port8443",r.port,8443);
  v(0,"ws://127.0.0.1:18777/r");ck("ws loop valid",r.valid,1);
  ck("ws port",r.port,18777);ck("ws no tls",r.is_tls,0);
  v(0,"ws://localhost/r");ck("ws localhost",r.valid,1);
  ck("ws default 80",r.port,80);
  v(0,"ws://[::1]/r");ck("ws v6 loop",r.valid,1);
  cks("v6 host",host,"::1");
  v(0,"ws://relay.example.org/r");ck("ws public invalid",r.valid,0);
  ck("ws reason",std::strstr(reason,"loopback")!=nullptr,1);
  v(0,"");ck("empty invalid",r.valid,0);
  cks("empty reason",reason,"Enter a wss:// WebSocket relay URL.");
  v(0,"   ");ck("blank invalid",r.valid,0);
  v(0,"https://relay.example.org");ck("https relay invalid",r.valid,0);
  v(0,"wss://user:pass@relay.example.org/r");
  ck("userinfo invalid",r.valid,0);
  cks("userinfo reason",reason,
   "Relay URL must not embed credentials.");
  v(0,"wss://169.254.169.254/r");ck("metadata ip invalid",r.valid,0);
  v(0,"wss://metadata.google.internal/r");
  ck("metadata name invalid",r.valid,0);
  v(0,"wss://169.254.9.9/r");ck("linklocal invalid",r.valid,0);
  v(0,"wss://100.100.100.200/r");ck("alibaba meta invalid",r.valid,0);
  v(0,"wss:///r");ck("no host invalid",r.valid,0);
  v(0,"not a url");ck("malformed invalid",r.valid,0);
  v(0,"  wss://relay.example.org/r  ");
  ck("trimmed valid",r.valid,1);
  cks("trimmed norm",norm,"wss://relay.example.org/r");
  /* public endpoint */
  v(1,"https://my-phone.example.org");
  ck("public valid",r.valid,1);
  cks("public /mcp appended",norm,
   "https://my-phone.example.org/mcp");
  ck("public 443",r.port,443);ck("public tls",r.is_tls,1);
  v(1,"https://my-phone.example.org/");
  cks("slash /mcp",norm,"https://my-phone.example.org/mcp");
  v(1,"https://my-phone.example.org/custom");
  cks("custom path kept",norm,
   "https://my-phone.example.org/custom");
  v(1,"http://192.168.1.20:8765");
  ck("http LAN valid",r.valid,1);ck("http LAN port",r.port,8765);
  v(1,"http://10.1.2.3/mcp");ck("http 10 valid",r.valid,1);
  v(1,"http://172.20.0.4/mcp");ck("http 172.20 valid",r.valid,1);
  v(1,"http://127.0.0.1/mcp");ck("http loop valid",r.valid,1);
  v(1,"http://example.org/mcp");ck("http public invalid",r.valid,0);
  ck("http reason https",std::strstr(reason,"https")!=nullptr,1);
  v(1,"http://8.8.8.8/mcp");ck("http public ip invalid",r.valid,0);
  v(1,"https://user@example.org/mcp");
  ck("public userinfo invalid",r.valid,0);
  v(1,"https://metadata.goog/mcp");
  ck("public metadata invalid",r.valid,0);
  v(1,"ftp://example.org");ck("ftp invalid",r.valid,0);
  ck("bad kind",v(2,"wss://x.example"),LP_INVALID_ARGUMENT);
  ck("null url",lp_mcp_validate_url(0,nullptr,&r,norm,
   sizeof norm,host,sizeof host,reason,sizeof reason),
   LP_INVALID_ARGUMENT);}
 /* frame plan */
 {LpMcpFramePlan f;
  auto fp=[&](int parse,int type,int payload,int tp,int tv,
    int allow,int corr,int resp){
   return lp_mcp_frame_plan(parse,type,payload,tp,tv,allow,
    corr,resp,&f);};
  fp(0,0,0,0,0,0,0,0);ck("malformed rejected",f.outcome,2);
  ck("parse code",f.error_code,-32700);
  fp(1,1,0,0,0,0,0,0);ck("ping reply",f.outcome,0);
  ck("ping pong",f.reply_is_pong,1);
  fp(1,2,0,0,0,0,0,0);ck("pong no reply",f.outcome,1);
  fp(1,3,0,0,0,0,0,0);ck("relay_ack no reply",f.outcome,1);
  fp(1,0,1,0,0,0,1,1);ck("envelope no token",f.outcome,2);
  ck("envelope unauth code",f.error_code,-32001);
  ck("error wrapped corr",f.wrap_correlation,1);
  ck("no dispatch",f.dispatch_rpc,0);
  fp(1,0,1,1,1,0,1,1);ck("envelope ok reply",f.outcome,0);
  ck("envelope dispatch",f.dispatch_rpc,1);
  ck("reply wrapped",f.wrap_correlation,1);
  fp(1,0,1,1,1,0,0,1);ck("no corr unwrapped",f.wrap_correlation,0);
  fp(1,0,1,1,1,0,1,0);ck("envelope notif no reply",f.outcome,1);
  fp(1,0,0,0,0,0,0,1);ck("direct unauth rejected",f.outcome,2);
  fp(1,0,0,1,1,0,0,1);ck("direct with token ok",f.outcome,0);
  ck("direct strips auth",f.strip_auth_fields,1);
  fp(1,0,0,0,0,1,0,1);ck("allow unenveloped ok",f.outcome,0);
  fp(1,0,0,1,0,1,0,1);ck("allow but bad token",f.outcome,2);
  fp(1,0,0,0,0,1,0,0);ck("direct notif",f.outcome,1);
  ck("frame bad type",fp(1,9,0,0,0,0,0,0),
   LP_INVALID_ARGUMENT);
  char buf[128];
  lp_mcp_client_name("  Relay Bot  ","Internet Relay Client",
   buf,sizeof buf);cks("client trimmed",buf,"Relay Bot");
  lp_mcp_client_name("   ","Internet Relay Client",buf,
   sizeof buf);cks("client fallback",buf,"Internet Relay Client");
  lp_mcp_client_name(nullptr,"Internet Relay Client",buf,
   sizeof buf);cks("client null fallback",buf,
   "Internet Relay Client");
  std::string longname(60,'x');
  lp_mcp_client_name(longname.c_str(),"fb",buf,sizeof buf);
  ck("client take48",(long long)std::strlen(buf),48);}
 /* token verify */
 {int32_t ok;
  lp_mcp_verify_raw_token("0123456789abcdef",
   "0123456789abcdef",&ok);ck("token match",ok,1);
  lp_mcp_verify_raw_token("0123456789abcdef",
   " 0123456789abcdef ",&ok);ck("token trimmed",ok,1);
  lp_mcp_verify_raw_token("0123456789abcdef",
   "0123456789abcdeg",&ok);ck("token mismatch",ok,0);
  lp_mcp_verify_raw_token("0123456789abcdef","short",&ok);
  ck("token length",ok,0);
  lp_mcp_verify_raw_token("0123456789abcdef","",&ok);
  ck("token blank",ok,0);
  lp_mcp_verify_raw_token("0123456789abcdef",nullptr,&ok);
  ck("token null",ok,0);
  lp_mcp_verify_bearer("0123456789abcdef",
   "Bearer 0123456789abcdef",&ok);ck("bearer ok",ok,1);
  lp_mcp_verify_bearer("0123456789abcdef",
   "bearer 0123456789abcdef",&ok);
  ck("bearer case sensitive",ok,0);
  lp_mcp_verify_bearer("0123456789abcdef",
   "0123456789abcdef",&ok);ck("bearer prefix required",ok,0);
  lp_mcp_verify_bearer("0123456789abcdef",nullptr,&ok);
  ck("bearer null",ok,0);}
 /* auth rate limit 5/60s */
 {LpMcpAuthBucket b{0,0};int32_t lim;
  for(int i=1;i<=4;i++){lp_mcp_auth_record_failure(&b,1000);
   ck("failures count",b.failures,i);
   ck("not blocked yet",b.blocked_until_ms,0);}
  lp_mcp_auth_is_rate_limited(&b,1000,&lim);
  ck("4 fails not limited",lim,0);
  lp_mcp_auth_record_failure(&b,1000);
  ck("5th blocks",b.blocked_until_ms,61000);
  lp_mcp_auth_is_rate_limited(&b,60999,&lim);
  ck("limited in window",lim,1);
  lp_mcp_auth_is_rate_limited(&b,61000,&lim);
  ck("unlocked at expiry",lim,0);
  ck("bucket cleared",b.failures,0);
  ck("blocked cleared",b.blocked_until_ms,0);
  LpMcpAuthBucket b2{0,0};
  for(int i=0;i<6;i++)lp_mcp_auth_record_failure(&b2,5000);
  ck("6th extends block",b2.blocked_until_ms,65000);}
 /* host / origin allowlists */
 {int32_t a;
  auto ha=[&](const char*h,const char*adv,const char*bind,
    int scope,const char*csv){
   lp_mcp_host_allowed(h,adv,bind,scope,csv,&a);return a;};
  ck("host loopback",ha("127.0.0.1:8765","127.0.0.1",
   "127.0.0.1",0,""),1);
  ck("host localhost",ha("localhost","127.0.0.1",
   "127.0.0.1",0,""),1);
  ck("host v6",ha("[::1]:8765","127.0.0.1","127.0.0.1",0,""),1);
  ck("host evil",ha("evil.example","127.0.0.1",
   "127.0.0.1",0,""),0);
  ck("host blank",ha("","127.0.0.1","127.0.0.1",0,""),0);
  ck("host null",ha(nullptr,"127.0.0.1","127.0.0.1",0,""),0);
  ck("host advertised",ha("192.168.1.20:8765","192.168.1.20",
   "0.0.0.0",1,""),1);
  ck("host LAN private bind-any",ha("192.168.1.99",
   "192.168.1.20","0.0.0.0",1,""),1);
  ck("host LAN private bind-loop",ha("192.168.1.99",
   "127.0.0.1","127.0.0.1",1,""),0);
  ck("host public ip LAN",ha("8.8.8.8","192.168.1.20",
   "0.0.0.0",1,""),0);
  ck("host tunnel allowed",ha("mcp.linkpoint.example",
   "127.0.0.1","127.0.0.1",2,"mcp.linkpoint.example"),1);
  ck("host tunnel wrong scope",ha("mcp.linkpoint.example",
   "127.0.0.1","127.0.0.1",0,"mcp.linkpoint.example"),0);
  ck("host tunnel case",ha("MCP.Linkpoint.Example:443",
   "127.0.0.1","127.0.0.1",2,"mcp.linkpoint.example"),1);
  auto oa=[&](const char*o,const char*adv,const char*csv){
   lp_mcp_origin_allowed(o,adv,csv,&a);return a;};
  ck("origin loop",oa("http://127.0.0.1:8765","127.0.0.1",""),1);
  ck("origin localhost",oa("http://localhost:3000",
   "127.0.0.1",""),1);
  ck("origin evil",oa("https://evil.example","127.0.0.1",""),0);
  ck("origin null literal",oa("null","127.0.0.1",""),0);
  ck("origin no scheme",oa("127.0.0.1","127.0.0.1",""),0);
  ck("origin advertised",oa("http://192.168.1.20:8765",
   "192.168.1.20",""),1);
  ck("origin public listed",oa("https://mcp.example.org",
   "127.0.0.1","mcp.example.org"),1);
  ck("origin path stripped",oa("http://localhost:8765/x",
   "127.0.0.1",""),1);}
 /* endpoint url */
 {char buf[256];
  lp_mcp_endpoint_url(0,"127.0.0.1",8765,nullptr,buf,sizeof buf);
  cks("endpoint loop",buf,"http://127.0.0.1:8765/mcp");
  lp_mcp_endpoint_url(2,"127.0.0.1",8765,
   "https://mcp.linkpoint.example/mcp",buf,sizeof buf);
  cks("endpoint public",buf,"https://mcp.linkpoint.example/mcp");
  lp_mcp_endpoint_url(2,"127.0.0.1",8765,"  ",buf,sizeof buf);
  cks("endpoint blank public falls back",buf,
   "http://127.0.0.1:8765/mcp");
  lp_mcp_endpoint_url(3,"127.0.0.1",8765,
   "https://x.example/mcp",buf,sizeof buf);
  cks("relay scope not public url",buf,
   "http://127.0.0.1:8765/mcp");}
 /* http plan order */
 {LpMcpHttpPlan p;
  auto hp=[&](const char*m,const char*path,int host,int op,
    int oo,int rl,int auth,int big){
   lp_mcp_http_plan(m,path,host,op,oo,rl,auth,big,&p);};
  hp("POST","/mcp",0,0,1,0,1,0);ck("bad host 403",p.status,403);
  hp("POST","/mcp",1,1,0,0,1,0);ck("bad origin 403",p.status,403);
  hp("POST","/mcp",1,0,1,1,0,0);ck("rate 429",p.status,429);
  ck("retry after 60",p.retry_after_sec,60);
  hp("POST","/mcp",1,0,1,0,0,0);ck("auth 401",p.status,401);
  ck("records failure",p.record_auth_failure,1);
  hp("GET","/health",1,0,1,0,1,0);
  ck("health 200",p.status,200);ck("health action",p.action,1);
  ck("auth success clears",p.clear_auth_failures,1);
  hp("POST","/health",1,0,1,0,1,0);ck("health POST 404",p.status,404);
  hp("POST","/other",1,0,1,0,1,0);ck("path 404",p.status,404);
  hp("GET","/mcp",1,0,1,0,1,0);ck("method 405",p.status,405);
  hp("POST","/mcp",1,0,1,0,1,1);ck("too large 413",p.status,413);
  hp("GET","/mcp",1,0,1,0,1,1);
  ck("405 before 413",p.status,405);
  hp("POST","/mcp?x=1",1,0,1,0,1,0);
  ck("query stripped dispatch",p.action,2);
  ck("dispatch 200",p.status,200);
  hp("POST","/mcp",0,1,0,1,0,1);
  ck("host checked first",p.status,403);}
 /* rpc plan */
 {LpMcpRpcPlan r;
  lp_mcp_rpc_plan(0,1,"initialize",&r);
  ck("rpc parse err kind",r.kind,2);ck("rpc parse code",
   r.error_code,-32700);
  lp_mcp_rpc_plan(1,1,"",&r);ck("missing method",r.error_code,-32600);
  lp_mcp_rpc_plan(1,0,"",&r);
  ck("missing method beats notif",r.error_code,-32600);
  lp_mcp_rpc_plan(1,0,"tools/list",&r);
  ck("no id notification",r.kind,1);
  lp_mcp_rpc_plan(1,1,"notifications/initialized",&r);
  ck("notifications/ no reply",r.kind,1);
  const char*methods[]={"initialize","ping","tools/list",
   "tools/call","resources/list","resources/read",
   "prompts/list","prompts/get"};
  for(int i=0;i<8;i++){lp_mcp_rpc_plan(1,1,methods[i],&r);
   ck("rpc result kind",r.kind,0);
   ck("rpc handler",r.handler,i+1);}
  lp_mcp_rpc_plan(1,1,"bogus/method",&r);
  ck("method not found",r.error_code,-32601);}
 /* content plan */
 {LpMcpContentPlan c;
  lp_mcp_content_plan(0,nullptr,nullptr,&c);
  ck("text block",c.text_blocks,1);ck("no image",c.image_blocks,0);
  cks("resource mime json",c.resource_mime_type,
   "application/json");
  lp_mcp_content_plan(0,"aGVsbG8=",nullptr,&c);
  ck("image block",c.image_blocks,1);
  cks("image mime default jpeg",c.image_mime_type,"image/jpeg");
  lp_mcp_content_plan(0,"aGVsbG8=","image/png",&c);
  cks("image mime kept",c.image_mime_type,"image/png");
  lp_mcp_content_plan(0,"  ",nullptr,&c);
  ck("blank image no block",c.image_blocks,0);
  lp_mcp_content_plan(1,nullptr,nullptr,&c);
  cks("error resource mime",c.resource_mime_type,"text/plain");}
 /* profiles + set permission */
 {int32_t perm;
  for(int i=0;i<30;i++){LpMcpToolInfo t;
   lp_mcp_tool_info(i,&t);
   lp_mcp_profile_permission(0,i,&perm);
   ck("safe=default",perm,t.default_permission);
   lp_mcp_profile_permission(1,i,&perm);
   int want=(t.category==0||
     !std::strcmp(t.name,"stop_movement"))?2:
     (t.require_confirmation_floor?0:1);
   ck("interactive profile",perm,want);
   lp_mcp_profile_permission(2,i,&perm);
   ck("full profile",perm,
    t.require_confirmation_floor?1:2);}
  ck("profile bad",lp_mcp_profile_permission(3,0,&perm),
   LP_INVALID_ARGUMENT);
  int32_t eff,clear;
  int rz=lp_mcp_tool_index("rez_prim");
  lp_mcp_set_permission_plan(rz,LP_MCP_PERM_ALLOW,&eff,&clear);
  ck("floor clamps ALLOW->ASK",eff,LP_MCP_PERM_ASK);
  ck("floor clears session",clear,1);
  int ga=lp_mcp_tool_index("get_avatar_status");
  lp_mcp_set_permission_plan(ga,LP_MCP_PERM_ALLOW,&eff,&clear);
  ck("allow kept",eff,LP_MCP_PERM_ALLOW);
  ck("allow keeps session",clear,0);
  lp_mcp_set_permission_plan(ga,LP_MCP_PERM_ASK,&eff,&clear);
  ck("ask clears session",clear,1);
  lp_mcp_set_permission_plan(-1,LP_MCP_PERM_ALLOW,&eff,&clear);
  ck("unknown tool OFF",eff,LP_MCP_PERM_OFF);}
 /* audit redaction + caps */
 {char buf[256];
  lp_mcp_summarize_entry("password","\"hunter2\"",buf,sizeof buf);
  cks("password redacted",buf,"password=[REDACTED]");
  lp_mcp_summarize_entry("bearerToken","\"abc\"",buf,sizeof buf);
  cks("token redacted",buf,"bearerToken=[REDACTED]");
  lp_mcp_summarize_entry("PASSWORD","\"x\"",buf,sizeof buf);
  cks("password ci",buf,"PASSWORD=[REDACTED]");
  lp_mcp_summarize_entry("query","\"club\"",buf,sizeof buf);
  cks("plain entry",buf,"query=\"club\"");
  std::string big(80,'y');
  lp_mcp_summarize_entry("query",big.c_str(),buf,sizeof buf);
  ck("value take48",(long long)std::strlen(buf),6+48);
  LpMcpAuditPlan ap;
  lp_mcp_audit_plan(50,200,130,0,&ap);
  ck("client take40",ap.client_len,40);
  ck("summary take160",ap.summary_len,160);
  ck("note take120",ap.note_len,120);
  ck("ring first",ap.kept_entries,1);
  lp_mcp_audit_plan(1,1,1,99,&ap);
  ck("ring cap 100",ap.kept_entries,100);
  lp_mcp_audit_plan(1,1,1,150,&ap);
  ck("ring stays 100",ap.kept_entries,100);
  ck("audit neg",lp_mcp_audit_plan(-1,0,0,0,&ap),
   LP_INVALID_ARGUMENT);}
 std::printf("%s: %d checks, %d failures\n",
  failures?"FAIL":"PASS",checks,failures);
 return failures?1:0;
}
