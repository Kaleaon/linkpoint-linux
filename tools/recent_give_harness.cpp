#include "linkpoint_linux/RecentGive.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::recentgive;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
static Item mk(const char*id,const char*name,int type,int eff,int64_t created,int64_t mask=0xE000){
 Item it;it.id=id;it.name=name;it.assetType=type;it.effectiveType=eff;
 it.creationDate=created;it.ownerMask=mask;return it;}
int main(){
 ck("pr files",kPrFiles==14);ck("pr add",kPrAdd==1459);ck("pr del",kPrDel==271);
 ck("merge sha len",std::strlen(kMergeSha)==40);
 ck("head sha len",std::strlen(kHeadSha)==40);
 ck("base sha len",std::strlen(kBaseSha)==40);
 ck("perm transfer",kPermTransfer==0x2000);ck("perm copy",kPermCopy==0x8000);
 ck("dialog offered",kDialogInventoryOffered==4);
 // windows/cutoff
 ck("dur since-login null",windowDurationSec(TimeWindow::SinceLogin)==-1);
 ck("dur 24h",windowDurationSec(TimeWindow::Last24h)==86400);
 ck("dur 7d",windowDurationSec(TimeWindow::Last7d)==604800);
 ck("dur 30d",windowDurationSec(TimeWindow::Last30d)==2592000);
 ck("cutoff since-login",cutoffEpochSec(TimeWindow::SinceLogin,2000000,1500000)==1500000);
 ck("cutoff since-login unknown 0",cutoffEpochSec(TimeWindow::SinceLogin,2000000,std::nullopt)==0);
 ck("cutoff 24h",cutoffEpochSec(TimeWindow::Last24h,2000000,std::nullopt)==2000000-86400);
 ck("cutoff clamp 0",cutoffEpochSec(TimeWindow::Last30d,100,std::nullopt)==0);
 ck("cutoff clamp intmax",cutoffEpochSec(TimeWindow::SinceLogin,0,(int64_t)INT32_MAX+99)==INT32_MAX);
 ck("cutoff neg login clamp",cutoffEpochSec(TimeWindow::SinceLogin,0,-5)==0);
 // chips exact order/types
 const int want[9]={5,6,3,7,0,20,21,10,1};
 for(int i=0;i<9;i++){char b[32];snprintf(b,sizeof b,"chip %d type",i);
  ck(b,kChips[i].assetType==want[i]);}
 ck("chip labels",std::strcmp(kChips[0].label,"Clothing")==0&&
    std::strcmp(kChips[8].label,"Sound")==0);
 // items
 auto a=mk("a","Alpha shirt",5,5,1000);
 auto b=mk("b","beta Box",6,6,3000);
 auto c=mk("c","Gamma note",7,7,2000);c.description="shopping list";
 auto link=mk("l","Link to shirt",24,5,4000);
 auto trash=mk("t","Old shirt",5,5,5000);trash.inTrash=true;
 auto dup=mk("a","Alpha shirt copy",5,5,1000);
 std::vector<Item> all={a,b,c,link,trash,dup};
 // recent
 {auto r=recentItems(all,0,{}, "");ck("recent dedupe+trash+link out",r.size()==3);
  ck("recent newest first",r[0].id=="b"&&r[1].id=="c"&&r[2].id=="a");}
 {auto r=recentItems(all,2000,{}, "");ck("recent cutoff inclusive",r.size()==2&&r[1].id=="c");}
 {auto r=recentItems(all,2001,{}, "");ck("recent cutoff excludes",r.size()==1);}
 {auto r=recentItems(all,0,{5},"");ck("recent type filter",r.size()==1&&r[0].id=="a");}
 {auto r=recentItems(all,0,{5,6},"");ck("recent multi-type OR",r.size()==2);}
 {auto r=recentItems(all,0,{}," SHIRT ");ck("recent query trim/case",r.size()==1);}
 {auto r=recentItems(all,0,{},"shopping");ck("recent query desc",r.size()==1&&r[0].id=="c");}
 {auto r=recentItems(all,0,{},"",SortOrder::NameAsc);
  ck("recent name asc",r[0].id=="a"&&r[2].id=="c");}
 {auto r=recentItems({},0,{},"");ck("recent empty",r.empty());}
 // filterAndSort / search
 {auto r=filterAndSort(all,{6,7},SortOrder::NameAsc);
  ck("filterAndSort types",r.size()==2&&r[0].id=="b");}
 {auto r=filterAndSort(all,{},SortOrder::NewestFirst);
  ck("filterAndSort no filter",r.size()==6&&r[0].id=="t");}
 {auto r=searchItems(all,"  ",{},false,SortOrder::NameAsc);
  ck("search blank empty",r.empty());}
 {auto r=searchItems(all,"shirt",{},false,SortOrder::NameAsc);
  ck("search excl trash",r.size()==2);}
 {auto r=searchItems(all,"shirt",{},true,SortOrder::NameAsc);
  ck("search incl trash",r.size()==3);}
 {auto r=searchItems(all,"shirt",{5},true,SortOrder::NewestFirst);
  ck("search type+sort",r.size()==3&&r[0].id=="t");}
 // sort tiebreak
 {auto x=mk("x2","same",6,6,100),y=mk("x1","Same",6,6,100);
  auto r=sortItems({x,y},SortOrder::NewestFirst);
  ck("sort id tiebreak",r[0].id=="x1");}
 // unloaded / visible plan
 ck("unloaded count",unloadedFolderCount(10,7)==3);
 ck("unloaded floor 0",unloadedFolderCount(5,9)==0);
 {auto p=visiblePlan(ViewMode::Recent,"",false,3);
  ck("plan recent",p.isRecentView&&!p.foldersVisible&&p.showUnloaded);}
 {auto p=visiblePlan(ViewMode::All,"",false,0);
  ck("plan all browse",!p.isRecentView&&p.foldersVisible&&!p.isGlobalSearch&&!p.showUnloaded);}
 {auto p=visiblePlan(ViewMode::All,"",true,0);
  ck("plan all types hide folders",!p.foldersVisible);}
 {auto p=visiblePlan(ViewMode::All,"box",false,0);
  ck("plan all search global",p.isGlobalSearch&&p.foldersVisible);}
 {auto p=visiblePlan(ViewMode::All,"box",true,1);
  ck("plan search types hide folders",!p.foldersVisible&&p.showUnloaded);}
 // relative age buckets exact
 ck("age unknown 0",relativeAge(0,1000).unit==AgeUnit::Unknown);
 ck("age unknown neg",relativeAge(-9,1000).unit==AgeUnit::Unknown);
 ck("age just now 59",relativeAge(941,1000).unit==AgeUnit::JustNow);
 ck("age future just now",relativeAge(2000,1000).unit==AgeUnit::JustNow);
 {auto g=relativeAge(940,1000);ck("age 1m",g.unit==AgeUnit::Minutes&&g.value==1);}
 {auto g=relativeAge(10000000-3599,10000000);ck("age 59m",g.unit==AgeUnit::Minutes&&g.value==59);}
 {auto g=relativeAge(10000000-3600,10000000);ck("age 1h",g.unit==AgeUnit::Hours&&g.value==1);}
 {auto g=relativeAge(10000000-86399,10000000);ck("age 23h",g.unit==AgeUnit::Hours&&g.value==23);}
 {auto g=relativeAge(10000000-86400,10000000);ck("age 1d",g.unit==AgeUnit::Days&&g.value==1);}
 {auto g=relativeAge(10000000-29*86400,10000000);ck("age 29d",g.unit==AgeUnit::Days&&g.value==29);}
 {auto g=relativeAge(10000000-30*86400,10000000);ck("age 1mo",g.unit==AgeUnit::Months&&g.value==1);}
 {auto g=relativeAge(100000000-400*86400,100000000);ck("age 13mo",g.unit==AgeUnit::Months&&g.value==13);}
 // give caps
 {auto g=giveCaps(a);ck("caps copy+trans give",g.canGive&&!g.isNoCopy);}
 {auto n=mk("n","NoCopy",6,6,1,0x6000);auto g=giveCaps(n);
  ck("caps nocopy give",g.canGive&&g.isNoCopy);}
 {auto n=mk("n","NoTrans",6,6,1,0xC000);auto g=giveCaps(n);
  ck("caps notrans no give",!g.canGive&&!g.isNoCopy);}
 {auto g=giveCaps(link);ck("caps link no give",!g.canGive);}
 {auto g=giveCaps(trash);ck("caps trash no give",!g.canGive);}
 {auto g=folderGiveCaps();ck("caps folder",!g.canGive&&!g.isNoCopy);}
 // gate order
 ck("gate ok",giveGate(true,true,false,a,true)==GiveGate::Ok);
 ck("gate not connected first",giveGate(false,false,true,link,false)==GiveGate::NotConnected);
 ck("gate invalid recipient",giveGate(true,false,false,a,true)==GiveGate::InvalidRecipient);
 ck("gate self",giveGate(true,true,true,a,true)==GiveGate::SelfRecipient);
 ck("gate link before trash",giveGate(true,true,false,link,true)==GiveGate::Link);
 {auto n=mk("n","NoTrans",6,6,1,0xC000);n.inTrash=true;
  ck("gate notrans before trash",giveGate(true,true,false,n,true)==GiveGate::NoTransfer);}
 ck("gate trash",giveGate(true,true,false,trash,true)==GiveGate::InTrash);
 ck("gate no circuit last",giveGate(true,true,false,a,false)==GiveGate::NoCircuit);
 // offer plan
 {auto p=offerPlan(a);ck("offer dialog",p.dialog==4);
  ck("offer bucket",p.bucketAssetType==5&&p.bucketItemId=="a");
  ck("offer text name",p.text=="Alpha shirt");
  ck("offer copy no confirm/remove",!p.needsConfirm&&!p.removeLocalAfterSend);}
 {auto n=mk("n","Gift",6,6,1,0x6000);auto p=offerPlan(n);
  ck("offer nocopy confirm+remove+restore",
     p.needsConfirm&&p.removeLocalAfterSend&&p.restoreOnDecline);}
 // resident suggestions
 {auto r=residentSuggestions({"n1","self"},{"n1","f1"},{"s1","f1"},
     std::optional<std::string>("u1"),"self");
  ck("suggest order dedupe self-out",
     r.size()==4&&r[0]=="n1"&&r[1]=="f1"&&r[2]=="s1"&&r[3]=="u1");}
 {auto r=residentSuggestions({},{},{},std::nullopt,"self");
  ck("suggest empty",r.empty());}
 {auto r=residentSuggestions({"","a"},{},{},
     std::optional<std::string>("a"),"self");
  ck("suggest uuid dup dropped",r.size()==1);}
 // C ABI
 {int64_t v=0;ck("abi const ok",lp_c499_recent_constant(0,&v)==LP_OK&&v==86400);
  ck("abi const 1",lp_c499_recent_constant(1,&v)==LP_OK&&v==4);
  ck("abi const bad",lp_c499_recent_constant(99,&v)!=LP_OK);
  ck("abi const null",lp_c499_recent_constant(0,nullptr)!=LP_OK);}
 {const char*s=nullptr;ck("abi string ok",lp_c499_recent_string(0,&s)==LP_OK&&s!=nullptr);
  ck("abi string bad",lp_c499_recent_string(9,&s)!=LP_OK);}
 {int32_t o=-1;ck("abi decision cutoff",
   lp_c499_recent_decision(1,2000000,0,0,&o)==LP_OK&&o==2000000-86400);
  ck("abi decision null",lp_c499_recent_decision(1,0,0,0,nullptr)!=LP_OK);}
 {int32_t o=0;ck("abi plan all",
   lp_c499_recent_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
  ck("abi plan one false",
   lp_c499_recent_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);}
 ck("planOk direct",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(0,1,1,1,1,1,1,1,1,1));
 printf("%s recent_give %s\n",fails?"[FAIL]":"[ok]","summary");
 return fails?1:0;
}
