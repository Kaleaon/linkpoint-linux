/* mcp_app_shell_harness — cycle 446 sub-chunk B MCP
 * app-shell contract. Pure; no socket/Qt/session. */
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
 {const int64_t want[]={4,15,25,0,1000,5,2,30,22,40,
   16000,32,512,50,3000,1024,48,40,15,25,20,30,25,50,
   64,256,1024,65535,100,15,6,12,13,30,10,3,3,7,20,25};
  for(int i=0;i<40;i++){int64_t v=-1;
   ck("const rc",lp_mcp_app_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_mcp_app_constant(40,&v),
   LP_INVALID_ARGUMENT);
  ck("const null",lp_mcp_app_constant(0,nullptr),
   LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  const char*strs[]={"Off","Connecting to internet relay\xe2\x80\xa6",
   "Connected via encrypted WSS relay","Disconnected"};
  for(int i=0;i<4;i++){ck("str rc",lp_mcp_app_string(i,&s),LP_OK);
   cks("str val",s,strs[i]);}
  ck("str worker",lp_mcp_app_string(4,&s),LP_OK);
  cks("worker name",s,"linkpoint-mcp-relay-worker");
  ck("str retry",lp_mcp_app_string(5,&s),LP_OK);
  cks("retry name",s,"linkpoint-mcp-relay-retry");
  ck("str hello",lp_mcp_app_string(10,&s),LP_OK);
  cks("hello type",s,"linkpoint_ready");
  ck("str channel",lp_mcp_app_string(15,&s),LP_OK);
  cks("channel",s,"MCP Agent Server");
  ck("str bad",lp_mcp_app_string(42,&s),LP_INVALID_ARGUMENT);}
 /* relay plan */
 {LpMcpRelayPlan p;
  ck("relay invalid rc",lp_mcp_relay_plan(0,0,0,0,0,&p),LP_OK);
  ck("relay invalid throw",p.action,1);
  ck("relay invalid raw",p.use_raw_url,1);
  ck("relay invalid inactive",p.active,0);
  ck("relay dial",lp_mcp_relay_plan(1,0,0,0,3,&p),LP_OK);
  ck("dial action",p.action,2);ck("dial active",p.active,1);
  ck("dial not conn",p.connected,0);
  ck("dial closed noop",lp_mcp_relay_plan(1,1,0,0,0,&p),LP_OK);
  ck("dial closed action",p.action,0);
  ck("open",lp_mcp_relay_plan(2,0,0,0,4,&p),LP_OK);
  ck("open hello",p.action,3);ck("open conn",p.connected,1);
  ck("open reset",p.reset_attempt,1);
  ck("open attempt0",p.attempt_out,0);
  ck("open closed",lp_mcp_relay_plan(2,1,0,0,0,&p),LP_OK);
  ck("open closed 1000",p.close_code,1000);
  for(int o=0;o<3;o++)for(int e=0;e<2;e++){
   ck("msg rc",lp_mcp_relay_plan(3,0,o,e,0,&p),LP_OK);
   ck("msg action",p.action,o==0?4:(o==1?(e?5:6):6));}
  ck("msg closed",lp_mcp_relay_plan(3,1,0,0,0,&p),LP_OK);
  ck("msg closed noop",p.action,0);
  ck("closing",lp_mcp_relay_plan(4,0,0,0,0,&p),LP_OK);
  ck("closing action",p.action,7);
  ck("closing code",p.close_code,1000);
  ck("failure",lp_mcp_relay_plan(5,0,0,0,0,&p),LP_OK);
  ck("failure schedule",p.action,8);
  ck("failure closed",lp_mcp_relay_plan(5,1,0,0,0,&p),LP_OK);
  ck("failure closed noop",p.action,0);
  ck("close",lp_mcp_relay_plan(6,0,0,0,0,&p),LP_OK);
  ck("close action",p.action,9);ck("close inactive",p.active,0);
  const int delays[]={2,2,4,8,16,16,16};
  for(int a=0;a<7;a++){
   ck("reconnect rc",lp_mcp_relay_plan(7,0,0,0,a,&p),LP_OK);
   ck("reconnect delay",p.delay_sec,delays[a]);
   ck("reconnect attempt",p.attempt_out,a+1>5?5:a+1);}
  ck("reconnect closed",lp_mcp_relay_plan(7,1,0,0,0,&p),LP_OK);
  ck("reconnect closed noop",p.action,0);
  ck("relay bad event",lp_mcp_relay_plan(8,0,0,0,0,&p),
   LP_INVALID_ARGUMENT);
  char buf[128];
  ck("status closing",lp_mcp_relay_status(4,1001,nullptr,0,nullptr,buf,128),LP_OK);
  cks("closing text",buf,"Relay closed (1001)");
  ck("status http",lp_mcp_relay_status(5,401,nullptr,0,nullptr,buf,128),LP_OK);
  cks("http text",buf,"Reconnecting (HTTP 401)\xe2\x80\xa6");
  ck("status class",lp_mcp_relay_status(5,0,"SocketTimeoutException",0,nullptr,buf,128),LP_OK);
  cks("class text",buf,"Reconnecting (SocketTimeoutException)\xe2\x80\xa6");
  ck("status noname",lp_mcp_relay_status(5,0,nullptr,0,nullptr,buf,128),LP_OK);
  cks("noname text",buf,"Reconnecting (Network error)\xe2\x80\xa6");
  ck("status retry",lp_mcp_relay_status(6,0,nullptr,8,"Relay closed (1006)",buf,128),LP_OK);
  cks("retry text",buf,"Relay closed (1006) \xc2\xb7 retry in 8s");
  ck("status bad",lp_mcp_relay_status(9,0,nullptr,0,nullptr,buf,128),
   LP_INVALID_ARGUMENT);}
 /* test runner */
 {LpMcpTestSuitePlan p;
  struct{const char*s;int probe;int mask;int cases;int all;} t[]={
   {"all",0,127,12,1},{"all",1,127,13,1},{"",0,127,12,1},
   {"  ALL ",1,127,13,1},{"security",0,1,3,0},
   {"storage",0,2,2,0},{"teleport_history",0,4,1,0},
   {"renderer",0,8,3,0},{"shaders",0,8,3,0},
   {"navigation",0,16,1,0},{"session",0,32,1,0},
   {"networking",0,64,1,0},{"networking",1,64,2,0},
   {"bogus",1,0,0,0},{"security",1,1,3,0}};
  for(auto&x:t){ck("suite rc",lp_mcp_test_suite_plan(x.s,x.probe,&p),LP_OK);
   ck("suite mask",p.mask,x.mask);
   ck("suite cases",p.case_count,x.cases);
   ck("suite all",p.is_all,x.all);}
  const char*suites[]={"security","security","security","storage",
   "storage","teleport_history","renderer","renderer","renderer",
   "navigation","session","networking","networking"};
  for(int i=0;i<13;i++){const char*su,*na;
   ck("case rc",lp_mcp_test_case_info(i,&su,&na),LP_OK);
   cks("case suite",su,suites[i]);ck("case name",na[0]!=0,1);}
  const char*su,*na;
  ck("case bad",lp_mcp_test_case_info(13,&su,&na),LP_INVALID_ARGUMENT);
  LpMcpTestReportPlan r;
  ck("report",lp_mcp_test_report_plan(10,0,2,123,&r),LP_OK);
  ck("report pass w skips",r.all_passed,1);
  ck("report dur",r.duration_ms,123);
  ck("report fail",lp_mcp_test_report_plan(11,1,0,-5,&r),LP_OK);
  ck("report not pass",r.all_passed,0);
  ck("report dur clamp",r.duration_ms,0);
  ck("report empty pass",lp_mcp_test_report_plan(0,0,0,0,&r),LP_OK);
  ck("empty allPassed",r.all_passed,1);
  int32_t st;
  struct{int k;long long a,b,c,d;int want;} pr[]={
   {0,21,0,0,0,1},{0,22,0,0,0,0},{0,43,0,0,0,0},
   {1,1,0,0,0,0},{1,2,0,0,0,1},{1,0,0,0,0,1},
   {2,100,0,0,0,0},{2,0,0,0,0,1},{2,100,-1,0,0,1},
   {3,0,5,3,0,2},{3,1,3,3,0,0},{3,1,4,3,0,1},{3,1,4,0,0,0},
   {4,0,0,0,0,2},{4,1,1,12800,6400,0},{4,1,1,25600,25600,0},
   {4,1,1,25601,0,1},{4,1,0,12800,6400,1},{4,1,1,-1,0,1},
   {5,0,0,0,0,0},{5,1,0,0,0,1},
   {6,0,0,0,0,0},{6,2,0,0,0,1},
   {7,2,1,2,0,0},{7,3,1,2,0,1},
   {8,1,1,0,0,0},{8,0,1,0,0,1},{8,1,0,0,0,1},
   {9,1,1,1,1,0},{9,0,1,1,1,1},{9,1,1,1,0,1}};
  for(auto&x:pr){ck("pred rc",lp_mcp_test_predicate(x.k,x.a,x.b,x.c,x.d,&st),LP_OK);
   ck("pred status",st,x.want);}
  ck("pred bad",lp_mcp_test_predicate(10,0,0,0,0,&st),LP_INVALID_ARGUMENT);}
 /* service plan: all scopes x precedence */
 {LpMcpServicePlan p;
  for(int scope=0;scope<4;scope++){
   ck("svc prefs",lp_mcp_service_plan(0,0,0,0,scope,1,0,0,&p),LP_OK);
   ck("svc scope",p.scope,scope);
   ck("svc bind",p.bind_kind,(scope==1||scope==2)?1:0);
   ck("svc adv",p.advertised_kind,scope==1?1:(scope==2?2:0));
   ck("svc validate",p.validate_public,scope==2?1:0);
   ck("svc relay",p.start_relay,scope==3?1:0);
   ck("svc lanflag",p.lan_flag,(scope==1||scope==2)?1:0);
   ck("svc off label",p.relay_state_off_label,scope==3?0:1);}
  ck("svc extra wins",lp_mcp_service_plan(1,3,1,1,0,0,1,1,&p),LP_OK);
  ck("extra scope",p.scope,3);
  ck("persist public",p.persist_public,1);
  ck("persist relay",p.persist_relay,1);
  ck("svc lan extra",lp_mcp_service_plan(0,0,1,1,3,0,0,0,&p),LP_OK);
  ck("lan extra scope",p.scope,1);
  ck("svc lan extra off",lp_mcp_service_plan(0,0,1,0,3,0,0,0,&p),LP_OK);
  ck("lan off scope",p.scope,0);
  ck("svc public blank",lp_mcp_service_plan(0,0,0,0,2,0,0,0,&p),LP_OK);
  ck("blank no validate",p.validate_public,0);
  ck("svc bad prefs",lp_mcp_service_plan(0,0,0,0,4,0,0,0,&p),
   LP_INVALID_ARGUMENT);}
 /* host plan */
 {LpMcpHostPlan p;
  for(int scope=0;scope<4;scope++)for(int run=0;run<2;run++){
   ck("host scope",lp_mcp_host_plan(0,run,scope,0,&p),LP_OK);
   ck("scope restart",p.restart,run);
   ck("host public",lp_mcp_host_plan(1,run,scope,0,&p),LP_OK);
   ck("public restart",p.restart,(run&&scope==2)?1:0);
   ck("host relay",lp_mcp_host_plan(2,run,scope,0,&p),LP_OK);
   ck("relay restart",p.restart,(run&&scope==3)?1:0);}
  ck("host lan on",lp_mcp_host_plan(3,1,0,1,&p),LP_OK);
  ck("lan on scope",p.scope_out,1);ck("lan on flag",p.lan_flag_out,1);
  ck("host lan off",lp_mcp_host_plan(3,0,1,0,&p),LP_OK);
  ck("lan off scope",p.scope_out,0);ck("lan off restart",p.restart,0);
  ck("host enable",lp_mcp_host_plan(4,0,0,0,&p),LP_OK);
  ck("enable starts",p.start_service,1);
  ck("host disable",lp_mcp_host_plan(5,1,3,0,&p),LP_OK);
  ck("disable stops",p.stop_service,1);
  ck("disable reset relay",p.reset_relay_state,1);
  ck("disable reset status",p.reset_status,1);
  ck("host bad",lp_mcp_host_plan(6,0,0,0,&p),LP_INVALID_ARGUMENT);}
 /* navigation */
 {LpMcpNavPlan p;
  const char*tabs[]={"CHAT","PEOPLE","RADAR","MAP","WORLD","MORE"};
  for(int i=0;i<6;i++){
   ck("nav tab",lp_mcp_nav_plan(tabs[i],nullptr,nullptr,0,nullptr,&p),LP_OK);
   ck("nav tab valid",p.valid,1);ck("nav tab idx",p.tab_out,i);
   ck("nav apply tab",p.apply_tab,1);}
  ck("nav lower",lp_mcp_nav_plan(" chat ",nullptr,nullptr,0,nullptr,&p),LP_OK);
  ck("lower idx",p.tab_out,0);
  ck("nav bad tab",lp_mcp_nav_plan("NOPE",nullptr,nullptr,0,nullptr,&p),LP_OK);
  ck("bad tab invalid",p.valid,0);ck("bad tab err",p.error_kind,1);
  const char*ovs[]={"NONE","SETTINGS","CONTROLS","DEVELOPER_SETTINGS","DIAGNOSTICS","MCP_AGENT"};
  for(int i=0;i<6;i++){
   ck("nav ov",lp_mcp_nav_plan(nullptr,nullptr,nullptr,0,ovs[i],&p),LP_OK);
   ck("ov idx",p.overlay_out,i);ck("ov apply",p.apply_overlay,1);}
  ck("nav bad ov",lp_mcp_nav_plan(nullptr,nullptr,nullptr,0,"X",&p),LP_OK);
  ck("bad ov err",p.error_kind,2);
  ck("nav both bad",lp_mcp_nav_plan("X",nullptr,nullptr,0,"Y",&p),LP_OK);
  ck("tab err first",p.error_kind,1);
  ck("nav more implied",lp_mcp_nav_plan(nullptr,"settings",nullptr,0,nullptr,&p),LP_OK);
  ck("implied flag",p.implied_more_tab,1);
  ck("implied MORE",p.tab_out,5);ck("apply more",p.apply_more,1);
  ck("nav clear more",lp_mcp_nav_plan("WORLD","NONE",nullptr,0,nullptr,&p),LP_OK);
  ck("clear flag",p.clear_more,1);ck("no imply w tab",p.implied_more_tab,0);
  ck("nav blank all",lp_mcp_nav_plan(" ","",nullptr,0," ",&p),LP_OK);
  ck("blank valid",p.valid,1);ck("blank no apply",p.apply_tab+p.apply_more+p.apply_overlay,0);
  ck("nav tool zen",lp_mcp_nav_plan(nullptr,nullptr,"fly",1,nullptr,&p),LP_OK);
  ck("apply tool",p.apply_tool,1);ck("apply zen",p.apply_zen,1);
  ck("shared stamp",p.shared_stamp,1);
  int32_t clear;
  ck("consume match",lp_mcp_nav_consume(1,42,42,&clear),LP_OK);
  ck("consume clears",clear,1);
  ck("consume mismatch",lp_mcp_nav_consume(1,42,43,&clear),LP_OK);
  ck("mismatch keeps",clear,0);
  ck("consume none",lp_mcp_nav_consume(0,42,42,&clear),LP_OK);
  ck("none keeps",clear,0);}
 /* bridge tables */
 {int newcount=0,conncount=0;
  for(int i=0;i<30;i++){LpMcpBridgeTool t;
   ck("tool rc",lp_mcp_bridge_tool_info(i,&t),LP_OK);
   ck("tool index roundtrip",lp_mcp_bridge_tool_index(t.name),i);
   newcount+=t.is_new;conncount+=t.requires_connected;}
  ck("13 new tools",newcount,13);
  ck("connected tools",conncount,8);
  ck("tool unknown",lp_mcp_bridge_tool_index("nope"),-1);
  ck("tool null",lp_mcp_bridge_tool_index(nullptr),-1);
  LpMcpBridgeTool t;
  ck("tool bad",lp_mcp_bridge_tool_info(30,&t),LP_INVALID_ARGUMENT);
  int rnew=0;
  for(int i=0;i<10;i++){const char*uri;int32_t isn;
   ck("res rc",lp_mcp_bridge_resource_info(i,&uri,&isn),LP_OK);
   ck("res prefix",std::strncmp(uri,"linkpoint://",12),0);
   rnew+=isn;}
  ck("3 new resources",rnew,3);
  const int counts[]={6,16,5,3,3,12,6,6,7,20,25,13,6,4,7,7,7,5,4,6};
  for(int g=0;g<20;g++){int32_t n=-1;
   ck("group count rc",lp_mcp_subaction_info(g,-1,nullptr,&n),LP_OK);
   ck("group count",n,counts[g]);
   for(int i=0;i<n;i++){const char*nm;int32_t n2;
    ck("sub rc",lp_mcp_subaction_info(g,i,&nm,&n2),LP_OK);
    ck("sub name",nm[0]!=0,1);}}
  int32_t n;const char*nm;
  ck("group bad",lp_mcp_subaction_info(20,-1,nullptr,&n),LP_INVALID_ARGUMENT);
  ck("sub bad idx",lp_mcp_subaction_info(0,6,&nm,&n),LP_INVALID_ARGUMENT);
  ck("manage action",lp_mcp_subaction_info(0,4,&nm,&n),LP_OK);
  cks("login_saved",nm,"login_saved");
  ck("extra scope",lp_mcp_subaction_info(19,2,&nm,&n),LP_OK);
  cks("mcp_scope",nm,"mcp_scope");}
 /* clamps */
 {int64_t v;
  struct{int k;int has;long long in;long long want;} t[]={
   {0,1,10,32},{0,1,200,200},{0,1,999,512},
   {1,1,10,50},{1,1,1000,1000},{1,1,9999,3000},
   {2,0,0,20},{2,1,0,1},{2,1,99,50},
   {3,0,0,25},{3,1,99,50},{4,0,0,64},{4,1,0,1},{4,1,300,256},
   {5,0,0,20},{5,1,99,30},{6,1,80,1024},{6,1,8765,8765},
   {6,1,70000,65535},{7,1,20000,16000},{7,1,100,100},
   {8,1,2000,1024},{9,1,60,48},{11,1,300,250},
   {12,1,100,63},{13,1,200,127}};
  for(auto&x:t){ck("clamp rc",lp_mcp_clamp_plan(x.k,x.has,x.in,&v),LP_OK);
   ck("clamp val",v,x.want);}
  ck("clamp bad",lp_mcp_clamp_plan(14,1,1,&v),LP_INVALID_ARGUMENT);}
 /* manage */
 {LpMcpManagePlan p;
  ck("mg grid",lp_mcp_manage_plan(0,0,0,0,0,0,0,&p),LP_OK);
  ck("grid poll",p.outcome,3);ck("poll repeats",p.poll_repeats,15);
  ck("poll delay",p.poll_delay_ms,100);
  ck("mg stop grid",lp_mcp_manage_plan(1,1,0,0,0,0,0,&p),LP_OK);
  ck("stop ok",p.outcome,0);
  ck("mg logout disc",lp_mcp_manage_plan(2,0,0,0,0,0,0,&p),LP_OK);
  ck("logout noop",p.outcome,2);
  ck("mg logout conn",lp_mcp_manage_plan(2,1,0,0,0,0,0,&p),LP_OK);
  ck("logout ok",p.outcome,0);
  ck("mg switch nomatch",lp_mcp_manage_plan(3,1,0,1,0,0,0,&p),LP_OK);
  ck("switch err1",p.error_kind,1);
  ck("mg switch tos",lp_mcp_manage_plan(3,1,1,0,0,0,0,&p),LP_OK);
  ck("switch err2",p.error_kind,2);
  ck("mg switch ok",lp_mcp_manage_plan(3,1,1,1,0,0,0,&p),LP_OK);
  ck("switch ok",p.outcome,0);
  ck("mg saved conn",lp_mcp_manage_plan(4,1,1,1,1,0,0,&p),LP_OK);
  ck("saved err4",p.error_kind,4);
  ck("mg saved nomatch",lp_mcp_manage_plan(4,0,0,1,1,0,0,&p),LP_OK);
  ck("saved err1",p.error_kind,1);
  ck("mg saved nopwd",lp_mcp_manage_plan(4,0,1,1,0,0,0,&p),LP_OK);
  ck("saved err3",p.error_kind,3);
  ck("mg saved tos",lp_mcp_manage_plan(4,0,1,0,1,0,0,&p),LP_OK);
  ck("saved err2",p.error_kind,2);
  ck("mg saved ok",lp_mcp_manage_plan(4,0,1,1,1,0,0,&p),LP_OK);
  ck("saved ok",p.outcome,0);ck("saved savepwd",p.save_password,1);
  ck("saved remember",p.remember,1);
  ck("mg cred noname",lp_mcp_manage_plan(5,0,0,1,0,0,1,&p),LP_OK);
  ck("cred err5",p.error_kind,5);
  ck("mg cred nopwd",lp_mcp_manage_plan(5,0,0,1,0,1,0,&p),LP_OK);
  ck("cred err6",p.error_kind,6);
  ck("mg cred tos",lp_mcp_manage_plan(5,0,0,0,0,1,1,&p),LP_OK);
  ck("cred err2",p.error_kind,2);
  ck("mg cred ok",lp_mcp_manage_plan(5,0,0,1,0,1,1,&p),LP_OK);
  ck("cred ok",p.outcome,0);ck("cred nosave",p.save_password,0);
  ck("mg unknown",lp_mcp_manage_plan(-1,0,0,0,0,0,0,&p),LP_OK);
  ck("unknown err7",p.error_kind,7);}
 /* movement */
 {LpMcpMovementPlan p;
  struct{int a;int f,s,u,t,fly;} mv[]={
   {0,1,0,0,0,0},{1,-1,0,0,0,0},{2,-1,0,0,0,0},
   {3,0,1,0,0,0},{4,0,1,0,0,0},{5,0,-1,0,0,0},
   {6,0,-1,0,0,0},{7,0,0,1,0,1},{8,0,0,1,0,1},
   {9,0,0,-1,0,0},{10,0,0,-1,0,0},{11,0,0,0,1,0},
   {12,0,0,0,-1,0},{13,0,0,0,0,1},{14,0,0,0,0,0}};
  for(auto&x:mv){
   ck("move rc",lp_mcp_movement_plan(x.a,1,0,1,0,0,0,&p),LP_OK);
   ck("move f",p.forward,x.f);ck("move s",p.strafe,x.s);
   ck("move u",p.up,x.u);ck("move t",p.turn,x.t);
   ck("move fly",p.fly,x.fly);ck("move err",p.error_kind,0);}
  ck("move stop",lp_mcp_movement_plan(15,1,1,1,1,1000,0,&p),LP_OK);
  ck("stop flag",p.stop,1);ck("stop fly off",p.fly,0);
  ck("move disc",lp_mcp_movement_plan(0,0,0,1,0,0,0,&p),LP_OK);
  ck("disc err1",p.error_kind,1);
  ck("move unknown",lp_mcp_movement_plan(99,1,0,1,0,0,0,&p),LP_OK);
  ck("unknown err2",p.error_kind,2);
  ck("move rlva fly",lp_mcp_movement_plan(13,1,0,0,0,0,0,&p),LP_OK);
  ck("rlva err3",p.error_kind,3);
  ck("move rlva up",lp_mcp_movement_plan(7,1,0,0,0,0,0,&p),LP_OK);
  ck("up rlva err3",p.error_kind,3);
  ck("move timed",lp_mcp_movement_plan(0,1,0,1,1,10,1,&p),LP_OK);
  ck("timed reset",p.timed_reset,1);
  ck("duration clamp lo",p.duration_ms,50);
  ck("hover first",p.hover_applied_first,1);
  ck("move fly timed",lp_mcp_movement_plan(13,1,0,1,1,1000,0,&p),LP_OK);
  ck("fly no timed reset",p.timed_reset,0);
  ck("move untimed",lp_mcp_movement_plan(0,1,0,1,0,0,0,&p),LP_OK);
  ck("untimed no reset",p.timed_reset,0);}
 /* settings / capture / assert */
 {LpMcpSettingsPlan p;
  ck("set empty",lp_mcp_settings_plan(0,1,1,&p),LP_OK);
  ck("empty err3",p.error_kind,3);
  ck("set all",lp_mcp_settings_plan(0xFFF,1,1,&p),LP_OK);
  ck("all applied",p.applied_count,12);
  ck("set bad backend",lp_mcp_settings_plan(0xFFF,0,1,&p),LP_OK);
  ck("backend err1",p.error_kind,1);
  ck("backend none applied",p.applied_count,0);
  ck("set bad preset",lp_mcp_settings_plan(0xFFF,1,0,&p),LP_OK);
  ck("preset err2",p.error_kind,2);
  ck("preset partial",p.applied_count,1);
  ck("set subset",lp_mcp_settings_plan((1<<2)|(1<<5),0,0,&p),LP_OK);
  ck("subset applied",p.applied_count,2);
  ck("set bad mask",lp_mcp_settings_plan(0x1000,1,1,&p),LP_INVALID_ARGUMENT);
  LpMcpCapturePlan c;
  ck("cap full",lp_mcp_capture_plan(1,1,1,1,20000,0,800,600,&c),LP_OK);
  ck("cap image",c.has_image,1);ck("cap scene cap",c.scene_len,16000);
  ck("cap mime default",c.mime_is_default,1);
  ck("cap width",c.width,800);
  ck("cap no snap",lp_mcp_capture_plan(1,1,0,0,100,1,800,600,&c),LP_OK);
  ck("no image",c.has_image,0);ck("no mime",c.mime_present,0);
  ck("no width",c.width,0);
  ck("cap scene off",lp_mcp_capture_plan(0,0,1,1,100,1,10,10,&c),LP_OK);
  ck("scene excluded",c.scene_included,0);
  ck("snap excluded image",c.has_image,0);
  ck("cap empty jpeg",lp_mcp_capture_plan(1,1,1,0,100,1,10,10,&c),LP_OK);
  ck("empty jpeg no image",c.has_image,0);
  LpMcpAssertPlan a;
  for(int m=0;m<128;m++){
   ck("assert rc",lp_mcp_assert_plan(m,&a),LP_OK);
   int n=0;for(int i=0;i<7;i++)if(m&(1<<i))n++;
   ck("assert failures",a.failure_count,n);
   ck("assert passed",a.passed,n==0?1:0);
   ck("assert is_error",a.is_error,n==0?0:1);}
  ck("assert bad",lp_mcp_assert_plan(128,&a),LP_INVALID_ARGUMENT);}
 /* gate plans + kill */
 {LpMcpGatePlan g;
  ck("tp list disc",lp_mcp_teleport_history_plan(0,0,0,0,0,0,&g),LP_OK);
  ck("list always ok",g.outcome,0);
  for(int a=1;a<5;a++){
   ck("tp disc",lp_mcp_teleport_history_plan(a,0,1,1,1,1,&g),LP_OK);
   ck("tp disc err1",g.error_kind,1);}
  ck("tp back rlva",lp_mcp_teleport_history_plan(1,1,0,1,1,1,&g),LP_OK);
  ck("back err2",g.error_kind,2);
  ck("tp back none",lp_mcp_teleport_history_plan(1,1,1,0,1,0,&g),LP_OK);
  ck("back err3",g.error_kind,3);
  ck("tp home landmark",lp_mcp_teleport_history_plan(3,1,0,1,0,0,&g),LP_OK);
  ck("home ok landmark",g.outcome,0);
  ck("tp home blocked",lp_mcp_teleport_history_plan(3,1,0,0,0,0,&g),LP_OK);
  ck("home err2",g.error_kind,2);
  ck("tp recent none",lp_mcp_teleport_history_plan(4,1,1,0,0,0,&g),LP_OK);
  ck("recent err3",g.error_kind,3);
  ck("tp recent ok",lp_mcp_teleport_history_plan(4,1,1,0,1,0,&g),LP_OK);
  ck("recent ok",g.outcome,0);
  ck("tp unknown",lp_mcp_teleport_history_plan(9,1,1,1,1,1,&g),LP_OK);
  ck("tp err4",g.error_kind,4);
  ck("soc presence",lp_mcp_social_plan(0,0,1,0,0,0,&g),LP_OK);
  ck("presence disc ok",g.outcome,0);
  ck("soc presence bad",lp_mcp_social_plan(0,1,0,0,0,0,&g),LP_OK);
  ck("presence err5",g.error_kind,5);
  ck("soc im disc",lp_mcp_social_plan(1,0,0,5,1,1,&g),LP_OK);
  ck("im err1",g.error_kind,1);
  ck("soc im empty",lp_mcp_social_plan(1,1,0,0,1,1,&g),LP_OK);
  ck("im err2",g.error_kind,2);
  ck("soc im notarget",lp_mcp_social_plan(2,1,0,5,0,1,&g),LP_OK);
  ck("im err3",g.error_kind,3);
  ck("soc im rlva",lp_mcp_social_plan(1,1,0,5,1,0,&g),LP_OK);
  ck("im err6",g.error_kind,6);
  ck("soc ok",lp_mcp_social_plan(2,1,0,5,1,1,&g),LP_OK);
  ck("soc ok outcome",g.outcome,0);
  ck("soc unknown",lp_mcp_social_plan(9,1,0,5,1,1,&g),LP_OK);
  ck("soc err4",g.error_kind,4);
  ck("wear disc",lp_mcp_wear_plan(0,0,1,0,0,1,&g),LP_OK);
  ck("wear err1",g.error_kind,1);
  ck("wear noitem",lp_mcp_wear_plan(0,1,0,0,1,1,&g),LP_OK);
  ck("wear err2",g.error_kind,2);
  ck("detach uuid only",lp_mcp_wear_plan(1,1,0,0,1,1,&g),LP_OK);
  ck("detach uuid ok",g.outcome,0);
  ck("detach nothing",lp_mcp_wear_plan(1,1,0,0,0,1,&g),LP_OK);
  ck("detach err2",g.error_kind,2);
  ck("outfit nofolder",lp_mcp_wear_plan(2,1,0,0,0,1,&g),LP_OK);
  ck("outfit err3",g.error_kind,3);
  ck("wear opfail",lp_mcp_wear_plan(0,1,1,0,0,0,&g),LP_OK);
  ck("wear err5",g.error_kind,5);
  ck("wear unknown",lp_mcp_wear_plan(9,1,1,1,0,1,&g),LP_OK);
  ck("wear err4",g.error_kind,4);
  int32_t sw,zm;
  ck("kill conn",lp_mcp_kill_plan(1,&sw,&zm),LP_OK);
  ck("kill stops walk",sw,1);ck("kill zeroes",zm,1);
  ck("kill disc",lp_mcp_kill_plan(0,&sw,&zm),LP_OK);
  ck("kill disc no zero",zm,0);}
 std::printf("mcp_app_shell_harness: %d checks, %d failures\n",
  checks,failures);
 return failures?1:0;
}
