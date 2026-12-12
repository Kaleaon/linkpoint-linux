/* Mirror cycle 468: PR #122 ShellChromeState/ThemedToolPanel. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/ShellChrome.h"
using namespace linkpoint::shellchrome;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const std::string&p){std::ifstream f(p,std::ios::binary);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 ck("files 9",kFiles==9); ck("additions 2249",kAdditions==2249);
 ck("deletions 2702",kDeletions==2702);
 ck("chromes 17",kChromes==17); ck("tabs 6",kTabs==6);
 ck("callbacks 5",kCallbacks==5);
 ck("matrix 56x17=952",kPalettes==56&&kMatrix==952);
 ck("merge sha",std::string(kMergeSha)=="34ca9f657e12c16ea4b6c12e98e3ae0d9ef0a3cf");
 ck("head sha",std::string(kHeadSha)=="6e7104717337a0f3e78217bec73da70e23eae13c");
 ck("wide breakpoint 680",kWideBreakpointDp==680&&!isWide(679)&&isWide(680)&&isWide(1920));
 ck("min target 48",kMinTargetDp==48);
 ck("close default 24",kCloseDefaultDp==24);
 ck("elevations 6/8",kTonalElevationDp==6&&kShadowElevationDp==8);
 /* tabs + tags */
 const char* labels[]={"Chat","People","Radar","Map","World","More"};
 const char* tags[]={"nav_tab_chat","nav_tab_people","nav_tab_radar","nav_tab_map","nav_tab_world","nav_tab_more"};
 for(int i=0;i<6;i++){ck(std::string("tab label ")+labels[i],std::string(tabLabel((Tab)i))==labels[i]);
  ck(std::string("tab tag ")+tags[i],navTabTag((Tab)i)==tags[i]);}
 /* state completeness + callback routing */
 {ShellChromeState s; ck("empty state incomplete",!s.complete());
  int hits=0; Tab got=Tab::Chat;
  s.title="T";s.subtitle="sub";s.balance="L$ 1";s.selectedTab=Tab::Map;s.isWide=true;s.snack=7;s.host=9;
  s.onSelectTab=[&](Tab t){got=t;++hits;};
  s.onOpenBalance=[&]{++hits;};s.onOpenMyProfile=[&]{++hits;};
  s.onOpenAppearance=[&]{++hits;};s.onLogout=[&]{++hits;};
  ck("full state complete",s.complete());
  s.onSelectTab(Tab::Radar);s.onOpenBalance();s.onOpenMyProfile();s.onOpenAppearance();s.onLogout();
  ck("5 callbacks fire",hits==5&&got==Tab::Radar);
  ck("state fields kept",s.title=="T"&&s.balance=="L$ 1"&&s.selectedTab==Tab::Map&&s.isWide&&s.snack==7&&s.host==9);}
 /* scaffold bottom-bar truth table */
 ck("bar absent never",!bottomBarVisible(false,true,false,false)&&!bottomBarVisible(false,false,false,false));
 ck("bar narrow shown",bottomBarVisible(true,true,false,false));
 ck("bar wide hidden default",!bottomBarVisible(true,true,true,false));
 ck("bar wide shown if hideOnWide false",bottomBarVisible(true,false,true,false));
 ck("bar ime hides narrow",!bottomBarVisible(true,true,false,true));
 ck("bar ime hides wide-allowed",!bottomBarVisible(true,false,true,true));
 ck("subtitle blank hidden",!subtitleShown("")&&!subtitleShown("  \t\n"));
 ck("subtitle text shown",subtitleShown("Resident")&&subtitleShown(" x "));
 /* dispatch table */
 int root=0,design=0,classic=0,scaf=0,head=0,nav=0,icons=0;
 for(auto&d:kDispatch){if(d.file==ShellFile::Root)++root;else if(d.file==ShellFile::DesignPack)++design;else ++classic;
  scaf+=d.scaffold;head+=d.headerRow;nav+=d.navTabItem;icons+=d.iconsDirect;
  ck(std::string("dispatch ")+d.shell,dispatchFor(d.chrome)==&d);}
 ck("shell files 8/4/5",root==8&&design==4&&classic==5);
 ck("scaffold 16/17 (LCARS excepted)",scaf==16&&!dispatchFor(Chrome::LcarsSplitFrame)->scaffold);
 ck("header row 14/17",head==14&&!dispatchFor(Chrome::BottomDock)->headerRow&&!dispatchFor(Chrome::M3Expressive)->headerRow&&!dispatchFor(Chrome::Win95Classic)->headerRow);
 ck("nav tab item 16/17 (M3 excepted)",nav==16&&!dispatchFor(Chrome::M3Expressive)->navTabItem);
 ck("icons direct 3",icons==3&&dispatchFor(Chrome::BottomDock)->iconsDirect&&dispatchFor(Chrome::M3Expressive)->iconsDirect&&dispatchFor(Chrome::Win95Classic)->iconsDirect);
 ck("dispatch invalid null",dispatchFor((Chrome)0)==nullptr&&dispatchFor((Chrome)18)==nullptr);
 /* panel table invariants across 17 (x56 palettes = matrix) */
 int beveled=0,icon18=0,iconDef=0,spines=0,doubleDiv=0,noDiv=0,badges=0,below=0,elev=0;
 for(auto&p:kPanel){
  ck("panel chrome in range",(int32_t)p.chrome>=1&&(int32_t)p.chrome<=17);
  if(p.closeStyle==CloseStyle::BeveledSquare){++beveled;ck("beveled icon 13",p.closeIconDp==13);}
  else if(p.closeIconDp==18)++icon18;
  else {++iconDef;ck("default close icon null->24",p.closeIconDp==0&&effectiveCloseIconDp(p)==24);}
  if(p.spine!=Spine::None)++spines;
  if(p.divider==Divider::DoubleEditorial)++doubleDiv;
  if(p.divider==Divider::None)++noDiv;
  if(p.badge!=Badge::None)++badges;
  if(p.subtitlePlace==SubtitlePlace::BelowHeader)++below;
  if(p.elevated)++elev;
 }
 ck("beveled close 2 (winamp/win95)",beveled==2&&panelStyle(Chrome::WinampClassic)->closeStyle==CloseStyle::BeveledSquare&&panelStyle(Chrome::Win95Classic)->closeStyle==CloseStyle::BeveledSquare);
 ck("18dp close icon 7 packs",icon18==7);
 ck("default close icon 8 packs",iconDef==8);
 ck("spines 2",spines==2&&panelStyle(Chrome::LcarsSplitFrame)->spine==Spine::LcarsElbow&&panelStyle(Chrome::LeftRail)->spine==Spine::ArtDecoRule);
 ck("double divider 1 editorial",doubleDiv==1&&panelStyle(Chrome::BottomEditorial)->divider==Divider::DoubleEditorial);
 ck("no divider 3",noDiv==3&&panelStyle(Chrome::LcarsSplitFrame)->divider==Divider::None&&panelStyle(Chrome::TopPivot)->divider==Divider::None&&panelStyle(Chrome::Win95Classic)->divider==Divider::None);
 ck("badges 6",badges==6);
 ck("subtitle below 4",below==4);
 ck("elevated 5",elev==5&&panelStyle(Chrome::BottomDock)->elevated&&panelStyle(Chrome::OrbitalHud)->elevated&&panelStyle(Chrome::FrutigerAero)->elevated&&panelStyle(Chrome::MacAqua)->elevated&&panelStyle(Chrome::M3Expressive)->elevated);
 ck("top strip pivot 4 pip 2 else 0",panelStyle(Chrome::TopPivot)->topStripDp==4&&panelStyle(Chrome::PipBoy)->topStripDp==2&&panelStyle(Chrome::BottomTerminal)->topStripDp==0&&panelStyle(Chrome::MacAqua)->topStripDp==0);
 ck("panel invalid null",panelStyle((Chrome)0)==nullptr&&panelStyle((Chrome)99)==nullptr);
 /* spot token rows */
 {auto*p=panelStyle(Chrome::LcarsSplitFrame);
  ck("lcars shape asym 24",p->shape==ShapeKind::LcarsAsym&&p->radiusDp==24);
  ck("lcars black 94 no border",p->container==ColorRole::Black&&p->containerAlphaMilli==940&&p->borderWidthMilli==0);
  ck("lcars header accent pad",p->headerBg==HeaderBg::Accent&&p->headerPad.l==12&&p->headerPad.t==6);
  ck("lcars title upper bold 1.6",p->titleFormat==Format::Upper&&p->titleWeight==Weight::Bold&&p->titleSpacingMilli==1600);
  ck("lcars body 12/8",p->bodyPad.l==12&&p->bodySpacingDp==8);}
 {auto*p=panelStyle(Chrome::BottomTerminal);auto*q=panelStyle(Chrome::PipBoy);
  ck("terminal border 1 accent70",p->borderWidthMilli==1000&&p->borderAlphaMilli==700);
  ck("pip border 1.5 accent85 brackets",q->borderWidthMilli==1500&&q->borderAlphaMilli==850&&q->surfaceMod==SurfaceMod::PipBrackets);
  ck("terminal bracket+slash formats",p->titleFormat==Format::BracketUpper&&p->subtitleFormat==Format::SlashSlash);}
 {auto*p=panelStyle(Chrome::TopPivot);
  ck("pivot rectangle surface97",p->shape==ShapeKind::Rectangle&&p->containerAlphaMilli==970);
  ck("pivot lower headline light",p->titleFormat==Format::Lower&&p->titleClass==TitleClass::HeadlineSmall&&p->titleWeight==Weight::Light);
  ck("pivot body 14x10 spacing10",p->bodyPad.l==14&&p->bodyPad.t==10&&p->bodySpacingDp==10);}
 {auto*p=panelStyle(Chrome::StargateCommand);
  ck("stargate chamfer8 border1.25/65",p->shape==ShapeKind::Chamfered&&p->radiusDp==8&&p->borderWidthMilli==1250&&p->borderAlphaMilli==650);
  ck("stargate divider 1.25 chevron",p->dividerThickMilli==1250&&p->badge==Badge::StargateChevron);}
 {auto*p=panelStyle(Chrome::LiquidGlass);
  ck("liquid transparent no border cornerLarge",p->container==ColorRole::Transparent&&p->borderWidthMilli==0&&p->radiusDp==-1&&p->surfaceMod==SurfaceMod::LiquidGlass);}
 {auto*p=panelStyle(Chrome::CompactDock);
  ck("compact cornerMedium border.75/65",p->radiusDp==-2&&p->borderWidthMilli==750&&p->borderAlphaMilli==650);}
 {auto*p=panelStyle(Chrome::Win95Classic);
  ck("win95 outer3 accent header single-line sub",p->outerDp==3&&p->headerBg==HeaderBg::Accent&&p->subtitleSingleLine);
  ck("win95 bevel surface",p->surfaceMod==SurfaceMod::BevelFrame);}
 {auto*p=panelStyle(Chrome::MacAqua);
  ck("mac aqua pinstripe traffic spacing10",p->headerBg==HeaderBg::MacAquaPinstripe&&p->badge==Badge::MacAquaTrafficLights&&p->headerSpacingDp==10&&p->subtitleSingleLine);}
 {auto*p=panelStyle(Chrome::FrutigerAero);
  ck("frutiger white42 border gloss14",p->borderRole==ColorRole::White&&p->borderAlphaMilli==420&&p->radiusDp==14&&p->surfaceMod==SurfaceMod::AeroGloss);}
 {auto*p=panelStyle(Chrome::PspXmb);
  ck("psp primary36 border dot",p->borderRole==ColorRole::Primary&&p->borderAlphaMilli==360&&p->badge==Badge::PspDot);}
 {auto*p=panelStyle(Chrome::WinampClassic);
  ck("winamp black weight bar below-pad 10x3",p->titleWeight==Weight::Black&&p->badge==Badge::WinampBar&&p->subtitleBelowPad.l==10&&p->subtitleBelowPad.t==3);}
 /* formatters */
 ck("format identity",formatText(Format::Identity,"World Tools")=="World Tools");
 ck("format upper",formatText(Format::Upper,"World")=="WORLD");
 ck("format lower",formatText(Format::Lower,"World")=="world");
 ck("format bracket",formatText(Format::BracketUpper,"chat")=="[ CHAT ]");
 ck("format diamond",formatText(Format::DiamondUpper,"chat")=="\xE2\x97\x86 CHAT");
 ck("format slash",formatText(Format::SlashSlash,"sub")=="// sub");
 /* plan gate */
 ck("plan all true",planOk(1,1,1,1,1,1,1,1));
 ck("plan any false fails",!planOk(0,1,1,1,1,1,1,1)&&!planOk(1,1,1,1,1,1,1,0)&&!planOk(1,1,0,1,1,1,1,1));
 /* C ABI */
 {int64_t v=0;ck("c468 constant chromes",lp_c468_shellchrome_constant(0,&v)==LP_OK&&v==17);
  ck("c468 constant matrix",lp_c468_shellchrome_constant(1,&v)==LP_OK&&v==952);
  ck("c468 constant tabs",lp_c468_shellchrome_constant(2,&v)==LP_OK&&v==6);
  ck("c468 constant callbacks",lp_c468_shellchrome_constant(3,&v)==LP_OK&&v==5);
  ck("c468 constant bad index",lp_c468_shellchrome_constant(9,&v)!=LP_OK);
  ck("c468 constant null out",lp_c468_shellchrome_constant(0,nullptr)!=LP_OK);}
 {const char*s=nullptr;ck("c468 string header",lp_c468_shellchrome_string(0,&s)==LP_OK&&std::string(s)=="include/linkpoint_linux/ShellChrome.h");
  ck("c468 string harness",lp_c468_shellchrome_string(1,&s)==LP_OK&&std::string(s)=="shell_chrome_harness");
  ck("c468 string doc",lp_c468_shellchrome_string(2,&s)==LP_OK&&std::string(s)=="docs/C468-SHELL-CHROME-PARAMETERS.md");
  ck("c468 string bad",lp_c468_shellchrome_string(3,&s)!=LP_OK);}
 {int32_t o=-1;ck("c468 plan ok",lp_c468_shellchrome_plan(1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
  ck("c468 plan not ok",lp_c468_shellchrome_plan(1,1,1,0,1,1,1,1,&o)==LP_OK&&o==0);
  ck("c468 plan null",lp_c468_shellchrome_plan(1,1,1,1,1,1,1,1,nullptr)!=LP_OK);}
 {int32_t o=-1;ck("c468 close winamp 13",lp_c468_shellchrome_close_size(13,&o)==LP_OK&&o==13);
  ck("c468 close lcars 18",lp_c468_shellchrome_close_size(3,&o)==LP_OK&&o==18);
  ck("c468 close dock default 24",lp_c468_shellchrome_close_size(1,&o)==LP_OK&&o==24);
  ck("c468 close bad chrome",lp_c468_shellchrome_close_size(0,&o)!=LP_OK&&lp_c468_shellchrome_close_size(18,&o)!=LP_OK);}
 {int32_t o=-1;ck("c468 bar narrow",lp_c468_shellchrome_bottom_bar(1,1,0,0,&o)==LP_OK&&o==1);
  ck("c468 bar wide hidden",lp_c468_shellchrome_bottom_bar(1,1,1,0,&o)==LP_OK&&o==0);
  ck("c468 bar ime hidden",lp_c468_shellchrome_bottom_bar(1,0,0,1,&o)==LP_OK&&o==0);}
 /* source/doc pins */
 std::string hdr=readf("include/linkpoint_linux/ShellChrome.h");
 std::string doc=readf("docs/C468-SHELL-CHROME-PARAMETERS.md");
 std::string base=readf("include/linkpoint_base.h");
 ck("header D-C468-1..6",has(hdr,"D-C468-1")&&has(hdr,"D-C468-6"));
 ck("header contract-only honest",has(hdr,"contract-only honestly")&&has(hdr,"no Qt build"));
 ck("header credits c348/370",has(hdr,"cycle-348/370"));
 ck("doc exists + matrix",has(doc,"952")&&has(doc,"tool_panel_close"));
 ck("doc desktop translation",has(doc,"QDockWidget")&&has(doc,"QMainWindow")&&has(doc,"freedesktop"));
 ck("doc catch-up Qt",has(doc,"Catch-up")||has(doc,"catch-up"));
 ck("base C468 section",has(base,"lp_c468_shellchrome_plan"));
 printf("%s %d/%d checks passed\n",fail?"FAIL":"PASS",ok,ok+fail);
 return fail?1:0;
}
