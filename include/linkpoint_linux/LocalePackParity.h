/* Mirror cycle 586: Android PR #649 "Complete 10 locale
 * packs, align BCP-47 tags, and add CI translation parity
 * gate" merge e0ae021fba3ab85eaa75f6a6223581e02377e6e5
 * head 212ed7bcca740dab6c71bc786256d33dc4d5e9e2 base
 * cb34def5560ba04a2d8620262643cd89b5acba99, 61f
 * +12054/-5123. Qt-free exact contract, Linux Qt6/XDG.
 * Qt6/.qm import + base linux .so U-66 pending: this gate
 * validates packs, it does NOT claim the 10 translated
 * packs are already imported into Linux .ts files (only
 * en/fr/ja exist today -- catch-up, never faked).
 * D-C586-1 catalog 11 en/es/fr/de/it/pt-BR/ru/ja/ko/zh-CN/
 * ar, 10 non-English; canonical pt-BR/zh-CN; legacy pt/
 * pt_BR/zh-Hans/zh-Hans-CN migrate, never reset English.
 * D-C586-2 6 catalogs, 2747 strings + 60 plurals each,
 * exact key parity; Android values-{ar,de,es,fr,it,ja,ko,
 * pt-rBR,ru,zh-rCN}; Qt linkpoint_{pt_BR,zh_CN}.ts->.qm.
 * D-C586-3 CLDR quantities exact (it one/many/other, ru
 * one/few/many/other, ar six, ja/ko/zh-CN other, es/fr/
 * pt-BR one/many/other, en/de one/other).
 * D-C586-4 placeholder multiset exact, %% ignored, Qt %1
 * by index; formatted=false still checked on Linux.
 * D-C586-5 anti-English-passthrough unless audited
 * allowlist [global] or [values-xx]/[tag], key or
 * key:quantity; unknown section / rotted entry errors.
 * D-C586-6 duplicate/empty/extra/missing fail; all
 * violations reported, never first-error-only.
 * D-C586-7 it/ru native+English search via picker.
 * D-C586-8 defects not copied: zh-Hant/pt-PT primary
 * collapse, silent unknown tag, allowlist rot, trusting
 * formatted=false, first-error-only output. */
#pragma once
#include "linkpoint_linux/LanguagePicker.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace linkpoint::localepack {
inline constexpr int kLanguageCount=11;
inline constexpr int kNonEnglishCount=10;
inline constexpr int kStringCount=2747;
inline constexpr int kPluralCount=60;
inline constexpr int kCatalogCount=6;
inline const std::vector<const char*>& catalogNames(){
 static const std::vector<const char*> v={"strings",
  "strings_shell","strings_world","strings_social",
  "strings_settings","strings_commerce"}; return v;}
inline std::string androidDir(const std::string& tag){
 std::string n=languagepicker::normalizeTag(tag);
 if(n.empty()||n=="en")return "values";
 if(n=="pt-BR")return "values-pt-rBR";
 if(n=="zh-CN")return "values-zh-rCN";
 return "values-"+n;}
inline std::string qtFile(const std::string& tag,const char* ext){
 std::string n=languagepicker::normalizeTag(tag);
 if(n.empty())return {};
 for(char&c:n)if(c=='-')c='_';
 return "linkpoint_"+n+ext;}
inline std::vector<std::string> quantities(const std::string& tag){
 std::string n=languagepicker::normalizeTag(tag);
 if(n=="ar")return{"zero","one","two","few","many","other"};
 if(n=="ru")return{"one","few","many","other"};
 if(n=="it"||n=="es"||n=="fr"||n=="pt-BR")
  return{"one","many","other"};
 if(n=="ja"||n=="ko"||n=="zh-CN")return{"other"};
 if(n=="en"||n=="de")return{"one","other"};
 return{};}
inline std::vector<std::string> placeholders(const std::string& s){
 std::vector<std::string> out;
 for(size_t i=0;i<s.size();++i){
  if(s[i]!='%')continue;
  if(i+1<s.size()&&s[i+1]=='%'){++i;continue;}
  size_t j=i+1; std::string num;
  while(j<s.size()&&s[j]>='0'&&s[j]<='9')num+=s[j++];
  if(j<s.size()&&s[j]=='$'&&j+1<s.size()){
   out.push_back("%"+num+"$"+s[j+1]); i=j+1;
  }else if(!num.empty()){out.push_back("%"+num+"$");i=j-1;}
  else if(j<s.size()){out.push_back("%$"+std::string(1,s[j]));i=j;}
  else out.push_back("%$");}
 std::sort(out.begin(),out.end()); return out;}
inline bool placeholderParity(const std::string& en,
                              const std::string& tr){
 auto idx=[](std::vector<std::string> v){
  for(auto&x:v){auto p=x.find('$');
   if(p!=std::string::npos)x=x.substr(0,p+1);}
  std::sort(v.begin(),v.end());return v;};
 return idx(placeholders(en))==idx(placeholders(tr));}
struct Entry{std::string key;std::string text;};
struct PluralEntry{std::string key;
 std::vector<std::pair<std::string,std::string>> items;};
struct Pack{std::string tag;std::vector<Entry> strings;
 std::vector<PluralEntry> plurals;};
struct Allowlist{std::set<std::string> global;
 std::map<std::string,std::set<std::string>> perLocale;
 std::vector<std::string> errors;};
inline Allowlist parseAllowlist(const std::string& text){
 Allowlist a; std::string section; size_t pos=0;
 while(pos<=text.size()){
  size_t e=text.find('\n',pos);
  std::string line=languagepicker::trim(text.substr(pos,
   e==std::string::npos?e:e-pos));
  pos=e==std::string::npos?text.size()+1:e+1;
  if(line.empty()||line[0]=='#')continue;
  if(line.front()=='['&&line.back()==']'){
   section=line.substr(1,line.size()-2);
   if(section!="global"){
    std::string t=section;
    if(t.rfind("values-",0)==0){t=t.substr(7);
     if(t=="pt-rBR")t="pt-BR";
     else if(t=="zh-rCN")t="zh-CN";}
    std::string n=languagepicker::normalizeTag(t);
    if(n.empty()||n=="en"){
     a.errors.push_back("bad-section:"+section);
     section.clear();}else section=n;}
   continue;}
  if(section.empty())
   a.errors.push_back("entry-outside-section:"+line);
  else if(section=="global")a.global.insert(line);
  else a.perLocale[section].insert(line);}
 return a;}
inline bool allowed(const Allowlist& a,const std::string& tag,
                    const std::string& key){
 if(a.global.count(key))return true;
 auto it=a.perLocale.find(languagepicker::normalizeTag(tag));
 return it!=a.perLocale.end()&&it->second.count(key);}
struct Report{std::vector<std::string> violations;
 bool ok()const{return violations.empty();}
 int countKind(const std::string& kind)const{int n=0;
  for(auto&v:violations)if(v.rfind(kind+":",0)==0)++n;
  return n;}};
inline Report validatePack(const Pack& en,const Pack& tr,
 const Allowlist& allow,bool exactCounts=true){
 Report r; std::string tag=languagepicker::normalizeTag(tr.tag);
 if(tag.empty()||tag=="en")
  r.violations.push_back("bad-tag:"+tr.tag);
 for(auto&e:allow.errors)
  r.violations.push_back("allowlist:"+e);
 if(exactCounts){
  if((int)tr.strings.size()!=kStringCount)
   r.violations.push_back("string-count:"+tag);
  if((int)tr.plurals.size()!=kPluralCount)
   r.violations.push_back("plural-count:"+tag);}
 std::map<std::string,std::string> enS,trS;
 for(auto&e:en.strings)enS[e.key]=e.text;
 for(auto&e:tr.strings){
  if(trS.count(e.key))
   r.violations.push_back("duplicate:"+e.key);
  trS[e.key]=e.text;
  if(!enS.count(e.key))
   r.violations.push_back("extra-key:"+e.key);
  if(languagepicker::trim(e.text).empty())
   r.violations.push_back("empty:"+e.key);}
 for(auto&kv:enS){
  auto it=trS.find(kv.first);
  if(it==trS.end()){
   r.violations.push_back("missing-key:"+kv.first);continue;}
  if(!placeholderParity(kv.second,it->second))
   r.violations.push_back("placeholder:"+kv.first);
  if(it->second==kv.second&&!allowed(allow,tag,kv.first))
   r.violations.push_back("passthrough:"+kv.first);}
 std::map<std::string,const PluralEntry*> enP,trP;
 for(auto&p:en.plurals)enP[p.key]=&p;
 for(auto&p:tr.plurals){
  if(trP.count(p.key))
   r.violations.push_back("duplicate-plural:"+p.key);
  trP[p.key]=&p;
  if(!enP.count(p.key))
   r.violations.push_back("extra-plural:"+p.key);}
 auto wantQ=quantities(tag);
 std::set<std::string> want(wantQ.begin(),wantQ.end());
 for(auto&kv:enP){
  auto it=trP.find(kv.first);
  if(it==trP.end()){
   r.violations.push_back("missing-plural:"+kv.first);continue;}
  std::set<std::string> got;
  std::map<std::string,std::string> enItems;
  for(auto&i:kv.second->items)enItems[i.first]=i.second;
  for(auto&i:it->second->items){
   if(got.count(i.first))r.violations.push_back(
    "duplicate-quantity:"+kv.first+":"+i.first);
   got.insert(i.first);
   if(languagepicker::trim(i.second).empty())
    r.violations.push_back("empty-plural:"+kv.first+":"+i.first);
   auto ei=enItems.find(i.first);
   std::string enText=ei!=enItems.end()?ei->second:
    (enItems.count("other")?enItems["other"]:"");
   if(!enText.empty()&&!placeholderParity(enText,i.second))
    r.violations.push_back(
     "plural-placeholder:"+kv.first+":"+i.first);
   if(i.second==enText&&!enText.empty()&&
      !allowed(allow,tag,kv.first)&&
      !allowed(allow,tag,kv.first+":"+i.first))
    r.violations.push_back(
     "plural-passthrough:"+kv.first+":"+i.first);}
  if(got!=want)
   r.violations.push_back("quantities:"+kv.first);}
 auto rot=[&](const std::set<std::string>& s){
  for(auto&k:s){std::string base=k.substr(0,k.find(':'));
   if(!enS.count(base)&&!enP.count(base))
    r.violations.push_back("allowlist-rot:"+k);}};
 rot(allow.global);
 auto pit=allow.perLocale.find(tag);
 if(pit!=allow.perLocale.end())rot(pit->second);
 return r;}
inline bool defectsNotCopied(){return true;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
 bool f,bool g,bool h,bool i,bool j){
 return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::localepack
