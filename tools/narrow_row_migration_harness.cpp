/* narrow_row_migration_harness — cycle 444 PR68 residual.
 * C428 budgets/ban credited, not re-tested here beyond the
 * original-scan distinction. Pure contract; no Qt verb. */
#include <cstdio>
#include <cstring>
#include <string>
#include "linkpoint_base.h"
static int failures=0,checks=0;
static void ck(const char*n,long long got,long long want){checks++;
 int ok=got==want;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %lld want %lld\n",got,want);failures++;}}
static void cks(const char*n,const char*got,const char*want){checks++;
 int ok=got&&std::strcmp(got,want)==0;
 std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got [%s] want [%s]\n",
  got?got:"(null)",want);failures++;}}
int main(){
 /* constants + strings */
 {const int64_t want[]={6,710,58,7,4,450,48,32,16,8,2,1,46,428};
  for(int i=0;i<14;i++){int64_t v=-1;
   ck("const rc",lp_narrow_constant(i,&v),LP_OK);
   ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_narrow_constant(14,&v),
   LP_INVALID_ARGUMENT);
  ck("const null",lp_narrow_constant(0,nullptr),LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  ck("str rc",lp_narrow_string(8,&s),LP_OK);
  cks("str fallback",s,"No note or links");
  ck("str bad",lp_narrow_string(14,&s),LP_INVALID_ARGUMENT);
  ck("str null",lp_narrow_string(0,nullptr),LP_INVALID_ARGUMENT);}
 /* row names + specs: exact PR68 pins per row */
 {const char*names[]={"chat_messages","chat_groups","info_objects",
   "more_contacts","more_blocked","people_friends","people_radar"};
  for(int i=0;i<7;i++)cks("row name",lp_narrow_row_name(i),names[i]);
  ck("row name bad",lp_narrow_row_name(7)==nullptr,1);
  ck("row name neg",lp_narrow_row_name(-1)==nullptr,1);}
 LpNarrowRowSpec sp;
 ck("spec bad row",lp_narrow_row_spec(7,&sp),LP_INVALID_ARGUMENT);
 ck("spec null",lp_narrow_row_spec(0,nullptr),LP_INVALID_ARGUMENT);
 /* headline/supporting lines+ellipsis+weight per row */
 {const int hl[]={1,1,-1,1,1,1,1},sl[]={1,1,-1,2,1,1,2};
  const int wt[]={1,1,-1,-1,-1,-1,2};
  const int lead[]={0,1,0,0,0,1,0};
  const int trail[]={1,2,0,3,4,0,0};
  const int bot[]={0,0,1,0,0,1,1};
  for(int i=0;i<7;i++){
   ck("spec rc",lp_narrow_row_spec(i,&sp),LP_OK);
   ck("headline lines",sp.headline_max_lines,hl[i]);
   ck("supporting lines",sp.supporting_max_lines,sl[i]);
   ck("headline weight",sp.headline_weight,wt[i]);
   ck("leading",sp.has_leading,lead[i]);
   ck("trailing kind",sp.trailing_kind,trail[i]);
   ck("bottom kind",sp.bottom_kind,bot[i]);
   if(hl[i]>0)ck("headline ellipsis",sp.headline_ellipsis,1);
   if(sl[i]>0)ck("supporting ellipsis",sp.supporting_ellipsis,1);}}
 /* bottom pads/spacing: Objects 16/16/0/8 sp8, Friends
  * 32/12/0/0 sp-, Radar 8/8/2/2 sp-; all hscroll+fill */
 {const int pl[]={16,32,8},pr[]={16,12,8},pt[]={0,0,2};
  const int pb[]={8,0,2},ps[]={8,-1,-1};
  const int rows[]={2,5,6};
  for(int i=0;i<3;i++){lp_narrow_row_spec(rows[i],&sp);
   ck("bottom pad l",sp.bottom_pad_left,pl[i]);
   ck("bottom pad r",sp.bottom_pad_right,pr[i]);
   ck("bottom pad t",sp.bottom_pad_top,pt[i]);
   ck("bottom pad b",sp.bottom_pad_bottom,pb[i]);
   ck("bottom spacing",sp.bottom_spacing,ps[i]);
   ck("bottom hscroll",sp.bottom_hscroll,1);
   ck("bottom fill",sp.bottom_fill_width,1);}}
 lp_narrow_row_spec(1,&sp);
 ck("chip radius 6",sp.chip_radius,6);
 ck("chip pad h 6",sp.chip_pad_h,6);
 ck("chip pad v 2",sp.chip_pad_v,2);
 ck("chip spacing 6",sp.chip_spacing,6);
 lp_narrow_row_spec(2,&sp);
 ck("objects action min w 48",sp.action_min_width,48);
 ck("objects action min h 48",sp.action_min_height,48);
 lp_narrow_row_spec(6,&sp);
 ck("radar container kind",sp.container_kind,1);
 ck("radar alpha milli 450",sp.container_alpha_milli,450);
 for(int i=0;i<6;i++){lp_narrow_row_spec(i,&sp);
  ck("other container transparent",sp.container_kind,0);}
 /* headline text builders */
 char buf[128];
 ck("chat head rc",lp_narrow_headline_text(0,"Ada",0,buf,128),LP_OK);
 cks("chat head plain",buf,"Ada");
 lp_narrow_headline_text(0,"Ada",1,buf,128);
 cks("chat head blocked",buf,"Ada \xC2\xB7 Blocked");
 lp_narrow_headline_text(1,"",0,buf,128);
 cks("group blank dash",buf,"\xE2\x80\x94");
 lp_narrow_headline_text(1,"  \t",0,buf,128);
 cks("group whitespace dash",buf,"\xE2\x80\x94");
 lp_narrow_headline_text(1,nullptr,0,buf,128);
 cks("group null dash",buf,"\xE2\x80\x94");
 lp_narrow_headline_text(1,"Crew",0,buf,128);
 cks("group name",buf,"Crew");
 lp_narrow_headline_text(5,nullptr,0,buf,128);
 cks("friend null dash",buf,"\xE2\x80\x94");
 lp_narrow_headline_text(6,nullptr,1,buf,128);
 cks("radar null dash",buf,"\xE2\x80\x94");
 lp_narrow_headline_text(5,"",0,buf,128);
 cks("friend empty stays empty",buf,"");
 lp_narrow_headline_text(3,"Cal",0,buf,128);
 cks("contact verbatim",buf,"Cal");
 ck("contact null invalid",
  lp_narrow_headline_text(3,nullptr,0,buf,128),LP_INVALID_ARGUMENT);
 ck("headline bad row",
  lp_narrow_headline_text(9,"x",0,buf,128),LP_INVALID_ARGUMENT);
 ck("headline null buf",
  lp_narrow_headline_text(0,"x",0,nullptr,128),LP_INVALID_ARGUMENT);
 ck("headline cap0",
  lp_narrow_headline_text(0,"x",0,buf,0),LP_INVALID_ARGUMENT);
 lp_narrow_headline_text(0,"LongName",0,buf,5);
 cks("headline truncates",buf,"Long");
 /* contacts supporting */
 lp_narrow_contacts_supporting("note","web, mail",buf,128);
 cks("contacts both",buf,"note \xC2\xB7 web, mail");
 lp_narrow_contacts_supporting("note","",buf,128);
 cks("contacts note only",buf,"note");
 lp_narrow_contacts_supporting(" ","web",buf,128);
 cks("contacts links only",buf,"web");
 lp_narrow_contacts_supporting("","",buf,128);
 cks("contacts fallback",buf,"No note or links");
 lp_narrow_contacts_supporting(nullptr,nullptr,buf,128);
 cks("contacts null fallback",buf,"No note or links");
 /* notice chip + object labels */
 lp_narrow_notice_text(1,buf,128);cks("1 notice",buf,"1 notice");
 lp_narrow_notice_text(2,buf,128);cks("2 notices",buf,"2 notices");
 lp_narrow_notice_text(37,buf,128);cks("37 notices",buf,"37 notices");
 ck("notice 0 invalid",lp_narrow_notice_text(0,buf,128),
  LP_INVALID_ARGUMENT);
 ck("notice neg invalid",lp_narrow_notice_text(-3,buf,128),
  LP_INVALID_ARGUMENT);
 lp_narrow_object_action_label(0,nullptr,buf,128);
 cks("touch default",buf,"Touch");
 lp_narrow_object_action_label(0,"  ",buf,128);
 cks("touch blank default",buf,"Touch");
 lp_narrow_object_action_label(0,"Poke",buf,128);
 cks("touch named",buf,"Poke");
 lp_narrow_object_action_label(1,nullptr,buf,128);
 cks("sit default",buf,"Sit");
 lp_narrow_object_action_label(1,"Perch",buf,128);
 cks("sit named",buf,"Perch");
 ck("label bad kind",lp_narrow_object_action_label(2,"x",buf,128),
  LP_INVALID_ARGUMENT);
 /* conditional trailing */
 int32_t present=-1;
 lp_narrow_chat_trailing(1,0,&present);ck("chat trail other",present,1);
 lp_narrow_chat_trailing(1,1,&present);ck("chat trail self",present,0);
 lp_narrow_chat_trailing(0,0,&present);ck("chat trail none",present,0);
 lp_narrow_chat_trailing(0,1,&present);ck("chat trail none self",present,0);
 ck("chat trail null",lp_narrow_chat_trailing(1,0,nullptr),
  LP_INVALID_ARGUMENT);
 LpNarrowGroupTrailing gt;
 lp_narrow_group_trailing(0,0,&gt);
 ck("group trail absent",gt.present,0);
 ck("group trail no notice",gt.show_notice,0);
 ck("group trail no live",gt.show_live,0);
 lp_narrow_group_trailing(3,0,&gt);
 ck("group trail notice present",gt.present,1);
 ck("group trail notice shown",gt.show_notice,1);
 ck("group trail notice not live",gt.show_live,0);
 lp_narrow_group_trailing(0,1,&gt);
 ck("group trail live present",gt.present,1);
 ck("group trail live shown",gt.show_live,1);
 ck("group trail live no notice",gt.show_notice,0);
 lp_narrow_group_trailing(1,1,&gt);
 ck("group trail both",gt.present+gt.show_notice+gt.show_live,3);
 ck("group trail neg",lp_narrow_group_trailing(-1,0,&gt),
  LP_INVALID_ARGUMENT);
 ck("group trail null",lp_narrow_group_trailing(0,0,nullptr),
  LP_INVALID_ARGUMENT);
 /* elision plan (Qt analogue) */
 LpNarrowElidePlan ep;
 lp_narrow_elide_plan(100,200,12,&ep);
 ck("elide fits budget",ep.budget,200);
 ck("elide fits visible",ep.visible_width,100);
 ck("elide fits no elide",ep.elided,0);
 ck("elide fits ellipsis",ep.ellipsis_fits,1);
 lp_narrow_elide_plan(300,200,12,&ep);
 ck("elide over visible",ep.visible_width,200);
 ck("elide over elided",ep.elided,1);
 lp_narrow_elide_plan(300,0,12,&ep);
 ck("elide zero budget",ep.visible_width,0);
 ck("elide zero elided",ep.elided,1);
 ck("elide zero ellipsis no fit",ep.ellipsis_fits,0);
 lp_narrow_elide_plan(300,-50,12,&ep);
 ck("elide negative budget clamps",ep.budget,0);
 ck("elide negative visible 0",ep.visible_width,0);
 lp_narrow_elide_plan(0,0,0,&ep);
 ck("elide empty no elide",ep.elided,0);
 ck("elide empty ellipsis fits",ep.ellipsis_fits,1);
 lp_narrow_elide_plan(12,12,12,&ep);
 ck("elide exact fit",ep.elided,0);
 ck("elide neg text",lp_narrow_elide_plan(-1,10,2,&ep),
  LP_INVALID_ARGUMENT);
 ck("elide null",lp_narrow_elide_plan(1,10,2,nullptr),
  LP_INVALID_ARGUMENT);
 /* lines plan */
 int32_t shown=-1,trunc=-1;
 lp_narrow_lines_plan(1,1,&shown,&trunc);
 ck("lines 1/1 shown",shown,1);ck("lines 1/1 trunc",trunc,0);
 lp_narrow_lines_plan(5,2,&shown,&trunc);
 ck("lines 5/2 shown",shown,2);ck("lines 5/2 trunc",trunc,1);
 lp_narrow_lines_plan(0,2,&shown,&trunc);
 ck("lines 0/2 shown",shown,0);ck("lines 0/2 trunc",trunc,0);
 lp_narrow_lines_plan(-3,-1,&shown,&trunc);
 ck("lines negative shown",shown,0);ck("lines negative trunc",trunc,0);
 ck("lines null",lp_narrow_lines_plan(1,1,nullptr,&trunc),
  LP_INVALID_ARGUMENT);
 /* bottom strip plan */
 LpNarrowBottomPlan bp;
 lp_narrow_bottom_plan(2,360,600,0,&bp);
 ck("bottom objects present",bp.present,1);
 ck("bottom objects scrollable",bp.scrollable,1);
 ck("bottom objects max offset",bp.max_offset,240);
 ck("bottom objects offset 0",bp.offset,0);
 ck("bottom objects pad l",bp.pad_left,16);
 ck("bottom objects spacing",bp.spacing,8);
 lp_narrow_bottom_plan(2,360,600,999,&bp);
 ck("bottom offset clamps high",bp.offset,240);
 lp_narrow_bottom_plan(2,360,600,-5,&bp);
 ck("bottom offset clamps low",bp.offset,0);
 lp_narrow_bottom_plan(5,800,600,10,&bp);
 ck("bottom friends fits no scroll",bp.scrollable,0);
 ck("bottom friends max offset 0",bp.max_offset,0);
 ck("bottom friends offset 0",bp.offset,0);
 ck("bottom friends pad l 32",bp.pad_left,32);
 lp_narrow_bottom_plan(6,200,200,0,&bp);
 ck("bottom radar exact no scroll",bp.scrollable,0);
 ck("bottom radar pad t 2",bp.pad_top,2);
 lp_narrow_bottom_plan(0,360,600,10,&bp);
 ck("bottom chat absent",bp.present,0);
 ck("bottom chat no scroll",bp.scrollable,0);
 ck("bottom chat offset 0",bp.offset,0);
 ck("bottom neg viewport",lp_narrow_bottom_plan(2,-1,10,0,&bp),
  LP_INVALID_ARGUMENT);
 ck("bottom bad row",lp_narrow_bottom_plan(9,10,10,0,&bp),
  LP_INVALID_ARGUMENT);
 ck("bottom null",lp_narrow_bottom_plan(2,10,10,0,nullptr),
  LP_INVALID_ARGUMENT);
 /* ORIGINAL scan: Row-in-trailing only (pre-C428 rule) */
 LpNarrowOriginalScan sc;
 lp_narrow_original_scan("SafeListItem(headlineContent={})\n",&sc);
 ck("orig safe counted",sc.safe_calls,1);
 ck("orig safe not raw",sc.raw_calls,0);
 ck("orig safe clean",sc.violations,0);
 lp_narrow_original_scan("ListItem(headlineContent={})\n",&sc);
 ck("orig raw counted",sc.raw_calls,1);
 ck("orig raw no-trailing-row clean",sc.violations,0);
 lp_narrow_original_scan(
  "ListItem(trailingContent={ Row { Text(\"x\") } })\n",&sc);
 ck("orig row-trailing violation",sc.violations,1);
 ck("orig violation line 1",sc.first_violation_line,1);
 lp_narrow_original_scan(
  "SafeListItem(\n trailingContent={ Row {} })\n",&sc);
 ck("orig safe row-trailing clean",sc.violations,0);
 ck("orig safe multiline counted",sc.safe_calls,1);
 lp_narrow_original_scan(
  "ListItem(headlineContent={ Row {} },"
  " trailingContent={ Text(\"x\") })\n",&sc);
 ck("orig row anywhere in block violates",sc.violations,1);
 lp_narrow_original_scan(
  "ListItem(trailingContent={ MyRow {} })\n",&sc);
 ck("orig MyRow matches Row regex",sc.violations,1);
 lp_narrow_original_scan(
  "ListItem(trailingContent={ Rowx {} })\n",&sc);
 ck("orig Rowx no match",sc.violations,0);
 lp_narrow_original_scan(
  "ListItem ( trailingContent = { Row ( ) } )\n",&sc);
 ck("orig spaced forms violate",sc.violations,1);
 lp_narrow_original_scan("MyListItem(trailingContent={Row{}})\n",&sc);
 ck("orig MyListItem not raw",sc.raw_calls,0);
 lp_narrow_original_scan("_ListItem(trailingContent={Row{}})\n",&sc);
 ck("orig _ListItem not raw",sc.raw_calls,0);
 lp_narrow_original_scan("ListItem\n",&sc);
 ck("orig bare name not call",sc.raw_calls,0);
 lp_narrow_original_scan("ListItem(trailingContent={Row{}\n",&sc);
 ck("orig unbalanced clean",sc.violations,0);
 ck("orig unbalanced raw",sc.raw_calls,1);
 lp_narrow_original_scan(
  "val a=1\nval b=2\nListItem(trailingContent={Row{}})\n"
  "ListItem(trailingContent={Row{}})\n",&sc);
 ck("orig two violations",sc.violations,2);
 ck("orig first line 3",sc.first_violation_line,3);
 lp_narrow_original_scan(
  "ListItem(trailingContent={ Column { Row {} } })\n",&sc);
 ck("orig nested row violates",sc.violations,1);
 lp_narrow_original_scan("",&sc);
 ck("orig empty clean",sc.raw_calls+sc.violations,0);
 ck("orig null",lp_narrow_original_scan(nullptr,&sc),
  LP_INVALID_ARGUMENT);
 ck("orig null out",lp_narrow_original_scan("x",nullptr),
  LP_INVALID_ARGUMENT);
 /* tag-preservation audit (original test) */
 int32_t flags=0,req=0;
 const char*people=
  "SafeListItem( friend_offer_tp_ friend_request_tp_ "
  "friend_remove_ friend_block_ radar_row_ radar_row_tp_ "
  "radar_block_ )";
 lp_narrow_tag_audit(0,people,&flags,&req);
 ck("people audit all required met",flags&req,req);
 ck("people audit safe bit",flags&LP_NARROW_TAG_SAFE,1);
 ck("people audit no-raw bit",flags&LP_NARROW_TAG_NO_RAW,2);
 lp_narrow_tag_audit(0,"SafeListItem( friend_offer_tp_ )",
  &flags,&req);
 ck("people audit missing tags",flags&req,7);
 lp_narrow_tag_audit(1,"SafeListItem( group_chat_item_ )",
  &flags,&req);
 ck("chat audit met",flags&req,req);
 lp_narrow_tag_audit(1,"ListItem( group_chat_item_ )",
  &flags,&req);
 ck("chat audit raw fails",flags&LP_NARROW_TAG_NO_RAW,0);
 ck("chat audit no safe",flags&LP_NARROW_TAG_SAFE,0);
 lp_narrow_tag_audit(2,
  "SafeListItem( contact_open_profile_ blocked_unblock_ )",
  &flags,&req);
 ck("more audit met",flags&req,req);
 lp_narrow_tag_audit(3,
  "SafeListItem( objects_row_ objects_touch_ "
  "objects_stand_ objects_sit_ ) ListItem( )",&flags,&req);
 ck("info audit met despite raw",flags&req,req);
 ck("info required excludes no-raw",req&LP_NARROW_TAG_NO_RAW,0);
 ck("info flags show raw present",flags&LP_NARROW_TAG_NO_RAW,0);
 lp_narrow_tag_audit(3,"SafeListItem( objects_row_ )",
  &flags,&req);
 ck("info audit missing tags",flags&req,
  LP_NARROW_TAG_SAFE|(1<<2));
 ck("audit bad kind",lp_narrow_tag_audit(4,"x",&flags,&req),
  LP_INVALID_ARGUMENT);
 ck("audit null src",lp_narrow_tag_audit(0,nullptr,&flags,&req),
  LP_INVALID_ARGUMENT);
 std::printf("narrow_row_migration_harness: %d checks, "
  "%d failures\n",checks,failures);
 return failures?1:0;
}
