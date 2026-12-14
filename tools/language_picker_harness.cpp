#include "linkpoint_linux/LanguagePicker.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  using namespace linkpoint::languagepicker;
  ck("pr",569,569); ck("cycle",568,568);
  ck("catalog 9",(long long)catalog().size(),9);
  const char* tags[]={"en","es","fr","de","pt","ja","ko","zh-Hans","ar"};
  const char* codes[]={"EN","ES","FR","DE","PT","JA","KO","ZH","AR"};
  for(int i=0;i<9;++i){cks("tag order",catalog()[i].tag,tags[i]);
    cks("pill code",catalog()[i].shortCode,codes[i]);
    ck("autonym nonempty",catalog()[i].nativeName[0]!=0,1);
    ck("keywords nonempty",!catalog()[i].keywords.empty(),1);}
  ck("rtl only ar",catalog()[8].isRtl&&!catalog()[0].isRtl&&!catalog()[5].isRtl,1);
  cks("system tag empty",systemDefaultTag(),"");
  cks("default en",defaultLanguage().tag,"en");
  /* normalize */
  cks("norm null-ish",""+normalizeTag(""),"");
  cks("norm blank",normalizeTag("   "),"");
  cks("norm en-US",normalizeTag("en-US"),"en");
  cks("norm es-MX",normalizeTag("es-MX"),"es");
  cks("norm pt_BR",normalizeTag("pt_BR"),"pt");
  cks("norm zh-CN",normalizeTag("zh-CN"),"zh-Hans");
  cks("norm zh-Hans-CN",normalizeTag("zh-Hans-CN"),"zh-Hans");
  cks("norm ar-SA",normalizeTag("ar-SA"),"ar");
  cks("norm unknown",normalizeTag("xx-UNKNOWN"),"");
  cks("norm case",normalizeTag("ZH-hans"),"zh-Hans");
  cks("norm trim",normalizeTag(" ja "),"ja");
  ck("unknown flagged",normalizeFlagged("xx").unknown,1);
  ck("blank not unknown",normalizeFlagged("").unknown,0);
  ck("known not unknown",normalizeFlagged("fr").unknown,0);
  ck("byTag empty null",byTag("")==nullptr,1);
  /* resolve/pill/system name/rtl */
  cks("resolve selected",resolveActive("ja","fr-FR").tag,"ja");
  cks("resolve system",resolveActive("","fr-FR").tag,"fr");
  cks("resolve fallback",resolveActive("","xx-YY").tag,"en");
  cks("resolve unknown sel->system",resolveActive("xx","de").tag,"de");
  cks("pill FR system",pillCode("","fr-FR"),"FR");
  cks("pill AR selected",pillCode("ar","en-US"),"AR");
  cks("pill ZH",pillCode("zh-CN","en"),"ZH");
  cks("sysname es",systemDefaultNativeName("es-MX",""),catalog()[1].nativeName);
  cks("sysname display fallback",systemDefaultNativeName("it-IT","Italiano"),"Italiano");
  cks("sysname empty fallback",systemDefaultNativeName("it",""),"English");
  ck("rtl ar",isRtlLanguage("ar","en-US"),1);
  ck("rtl en over ar sys",isRtlLanguage("en","ar"),0);
  ck("rtl ja no",isRtlLanguage("ja","en"),0);
  ck("rtl system ar",isRtlLanguage("","ar-EG"),1);
  ck("rtl unsupported fa",isRtlLanguage("","fa-IR"),1);
  ck("rtl unsupported he",isRtlLanguage("","he"),1);
  ck("ltr unsupported it",isRtlLanguage("","it-IT"),0);
  /* filter */
  {auto r=filterLanguages("","System default","en-US");
   ck("filter empty system",r.showSystem,1);
   ck("filter empty all",(long long)r.languages.size(),9);}
  {auto r=filterLanguages("  ","System default","en");
   ck("filter blank all",(long long)r.languages.size(),9);}
  {auto r=filterLanguages("nihongo","System default","en-US");
   ck("filter nihongo no sys",r.showSystem,0);
   ck("filter nihongo 1",(long long)r.languages.size(),1);
   cks("filter nihongo ja",r.languages[0]->tag,"ja");}
  {auto r=filterLanguages("spanish","System default","en");
   ck("filter spanish es",(long long)r.languages.size(),1);
   cks("filter spanish tag",r.languages[0]->tag,"es");}
  {auto r=filterLanguages("espanol","System default","en");
   ck("filter folded espanol",(long long)r.languages.size(),1);}
  {auto r=filterLanguages("francais","System default","en");
   ck("filter folded francais",(long long)r.languages.size(),1);
   cks("filter francais fr",r.languages[0]->tag,"fr");}
  {auto r=filterLanguages("arabic","System default","en");
   ck("filter arabic",(long long)r.languages.size(),1);
   cks("filter arabic ar",r.languages[0]->tag,"ar");}
  {auto r=filterLanguages("system","System default","en");
   ck("filter system row",r.showSystem,1);}
  {auto r=filterLanguages("zzzz","System default","en");
   ck("filter none empty",r.empty(),1);}
  {auto r=filterLanguages("ZH","System default","en");
   ck("filter code ZH",(long long)r.languages.size(),1);}
  {auto r=filterLanguages("chinese","System default","en");
   ck("filter chinese",(long long)r.languages.size(),1);}
  /* picker/pill/settings pins */
  cks("pill name",pillObjectName(),"login_language_button");
  cks("sheet name",sheetObjectName(),"language_picker_sheet");
  cks("search name",searchObjectName(),"language_sheet_search");
  cks("panel name",panelObjectName(),"settings_language_panel");
  cks("change name",changeObjectName(),"settings_language_picker_button");
  cks("row system",rowObjectName(""),"language_option_system");
  cks("row zh",rowObjectName("zh-Hans"),"language_option_zh-Hans");
  ck("picker maxw",pickerMaxWidth(),640);
  ck("desktop row",desktopRowMinHeight(),36);
  ck("android touch",androidTouchMinDp(),48);
  ck("query resets",queryResetsOnOpen(),1);
  ck("esc no change",escDismissesWithoutChange(),1);
  ck("selected normalized",selectedUsesNormalized("zh-CN","zh-Hans"),1);
  ck("selected mismatch",selectedUsesNormalized("ja","ko"),0);
  ck("notif index",settingsNotificationsIndex(),4);
  ck("conn index",settingsConnectionIndex(),5);
  cks("summary system",settingsSummary("","es-MX","System default (%1)"),
      std::string("System default (")+catalog()[1].nativeName+")");
  cks("summary selected",settingsSummary("ja","en","System default (%1)"),
      catalog()[5].nativeName);
  /* persistence/apply */
  cks("pref key",prefKey(),"app_language_tag");
  cks("legacy key",legacyPrefKey(),"app_locale_tags");
  cks("initial stored",initialTag("ja","fr"),"ja");
  cks("initial legacy",initialTag("","pt-BR"),"pt");
  cks("initial none",initialTag("",""),"");
  ck("writes both",writesBothKeys(),1);
  ck("bundled",allLocalesBundled(),1);
  ck("live retranslate",liveRetranslateNoRestart(),1);
  cks("qm ja",translatorFile("ja"),"linkpoint_ja.qm");
  cks("qm system",translatorFile(""),"");
  cks("qm zh",translatorFile("zh-CN"),"linkpoint_zh-Hans.qm");
  /* typed blocker precedence */
  ck("blocker working",loginBlocker(true,"",false,false,false,false,"",false,false,"").present,1);
  cks("blocker working key",loginBlocker(true,"Bob",true,false,true,false,"",false,false,"").key,"shell_login_blocker_signing_in");
  cks("blocker name+pass",loginBlocker(false,"",false,false,true,false,"",false,false,"").key,"shell_login_blocker_enter_name_and_password");
  cks("blocker name",loginBlocker(false," ",true,false,true,false,"",false,false,"").key,"shell_login_blocker_enter_name");
  cks("blocker pass",loginBlocker(false,"Bob",false,false,true,false,"",false,false,"").key,"shell_login_blocker_enter_password");
  ck("blocker pass optional",loginBlocker(false,"Bob",false,true,true,false,"",false,false,"").present,0);
  cks("blocker start",loginBlocker(false,"Bob",true,false,false,false,"",false,false,"").key,"shell_login_blocker_invalid_start_location");
  cks("blocker mfa",loginBlocker(false,"Bob",true,false,true,true," ",false,false,"").key,"shell_login_blocker_enter_mfa_code");
  {auto b=loginBlocker(false,"Bob",true,false,true,false,"",true,false,"Agni");
   cks("blocker grid tos",b.key,"shell_login_blocker_accept_grid_tos");
   cks("blocker grid arg",b.arg,"Agni");}
  cks("blocker plain tos",loginBlocker(false,"Bob",true,false,true,false,"",true,false,"").key,"shell_login_blocker_accept_tos");
  ck("blocker tos accepted",loginBlocker(false,"Bob",true,false,true,false,"",true,true,"Agni").present,0);
  ck("blocker none",loginBlocker(false,"Bob",true,false,true,false,"",false,false,"").present,0);
  ck("locale count",localeCount(),9);
  ck("plan",planOk(true,true,true,true,true,true,true,true,true,true),1);
  ck("plan neg",planOk(true,true,true,true,true,true,true,true,true,false),0);
  /* ABI */
  {int64_t v=0;ck("abi const rc",lp_c568_language_constant(0,&v),LP_OK);
   ck("abi const pr",(long long)v,569);
   ck("abi const bad",lp_c568_language_constant(99,&v),LP_INVALID_ARGUMENT);
   ck("abi const null",lp_c568_language_constant(0,nullptr),LP_INVALID_ARGUMENT);}
  {const char*s=nullptr;ck("abi str rc",lp_c568_language_string(1,&s),LP_OK);
   cks("abi str harness",s,"language_picker_harness");
   ck("abi str bad",lp_c568_language_string(9,&s),LP_INVALID_ARGUMENT);}
  for(int k=0;k<4;++k){int32_t o=0;
    ck("abi decision rc",lp_c568_language_decision(k,&o),LP_OK);
    ck("abi decision true",o,1);}
  {int32_t o=0;ck("abi decision bad",lp_c568_language_decision(9,&o),LP_INVALID_ARGUMENT);
   ck("abi plan rc",lp_c568_language_plan(1,1,1,1,1,1,1,1,1,1,&o),LP_OK);
   ck("abi plan true",o,1);
   ck("abi plan neg rc",lp_c568_language_plan(1,1,1,1,1,1,1,1,1,0,&o),LP_OK);
   ck("abi plan false",o,0);}
  std::printf("%d checks, %d bad\n",ok,bad);
  return bad?1:0;
}
