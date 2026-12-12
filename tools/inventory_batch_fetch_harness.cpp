#include "linkpoint_linux/InventoryBatchFetch.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::invbatch;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
static IdList ids(int a,int b){IdList v;for(int i=a;i<b;i++){char s[16];snprintf(s,sizeof s,"f%d",i);v.push_back(s);}return v;}
int main(){
 ck("pr files",kPrFiles==13);ck("pr add",kPrAdd==796);ck("pr del",kPrDel==217);
 ck("merge sha len",std::strlen(kMergeSha)==40);
 ck("head sha len",std::strlen(kHeadSha)==40);
 ck("base sha len",std::strlen(kBaseSha)==40);
 ck("batch size 12",kBatchSize==12);ck("sort order 1",kSortOrder==1);
 ck("http timeout 60s",kHttpTimeoutMs==60000);
 ck("caps wait 3s",kCapsWaitMs==3000);
 ck("cap name",std::strcmp(kCapName,"FetchInventoryDescendents2")==0);
 ck("content type",std::strcmp(kContentType,"application/llsd+xml")==0);
 ck("err no cap",std::strstr(kErrNoCap,"does not offer")!=nullptr);
 ck("err missing",std::strstr(kErrMissing,"did not return")!=nullptr);
 ck("defects 9",kDefectCount==9);
 // distinct / chunk
 {auto d=distinctIds({"a","b","a","c","b"});
  ck("distinct size",d.size()==3);
  ck("distinct order",d[0]=="a"&&d[1]=="b"&&d[2]=="c");}
 ck("distinct empty",distinctIds({}).empty());
 {auto c=chunkIds(ids(0,50));
  ck("50 folders 5 chunks",c.size()==5);
  ck("chunk sizes",c[0].size()==12&&c[3].size()==12&&c[4].size()==2);
  ck("chunk order kept",c[1][0]=="f12"&&c[4][1]=="f49");}
 ck("chunk empty none",chunkIds({}).empty());
 ck("chunk exactly 12",chunkIds(ids(0,12)).size()==1);
 ck("chunk 13 two",chunkIds(ids(0,13)).size()==2);
 ck("post count 0",postCountFor(0)==0);
 ck("post count 1",postCountFor(1)==1);
 ck("post count 12",postCountFor(12)==1);
 ck("post count 50",postCountFor(50)==5);
 // request entry
 {auto r=makeRequest("fold","agent");
  ck("req folder",r.folderId=="fold");ck("req owner agent",r.ownerId=="agent");
  ck("req fetch folders",r.fetchFolders);ck("req fetch items",r.fetchItems);
  ck("req sort 1",r.sortOrder==1);}
 // chunk plan / fallback
 {auto p=planChunk({"a","b","c"},{"a","b","c"},true);
  ck("full return no missing",p.missing.empty()&&p.retries.empty()&&!p.throwMissing);}
 {auto p=planChunk({"a","b","c"},{"a"},true);
  ck("partial missing bc",p.missing.size()==2&&p.missing[0]=="b"&&p.missing[1]=="c");
  ck("partial retries bc",p.retries==p.missing);ck("partial no throw yet",!p.throwMissing);}
 {auto p=planChunk({"a"},{},true);
  ck("singleton missing throws",p.throwMissing&&p.retries.empty());}
 {auto p=planChunk({"a","b"},{"a"},false);
  ck("best-effort missing tolerated",p.missing.size()==1&&p.retries.empty()&&!p.throwMissing);}
 {auto p=planChunk({"a","b"},{},true);
  ck("none returned retries all",p.retries.size()==2);}
 ck("retries all return ok",outcomeAfterRetries({"b","c"},{"b","c"})==FetchOutcome::Ok);
 ck("retry still missing throws",outcomeAfterRetries({"b","c"},{"b"})==FetchOutcome::MissingFolder);
 ck("no retries ok",outcomeAfterRetries({},{})==FetchOutcome::Ok);
 // ensure gate
 ck("ensure all loaded",ensureGate({"a","b"},{"a","b"},false,false)==EnsureGate::AlreadyLoaded);
 ck("ensure empty loaded",ensureGate({},{},false,false)==EnsureGate::AlreadyLoaded);
 ck("ensure disconnected",ensureGate({"a"},{},false,true)==EnsureGate::NotConnected);
 ck("ensure no cap",ensureGate({"a"},{},true,false)==EnsureGate::NoCap);
 ck("ensure fetch",ensureGate({"a","b"},{"a"},true,true)==EnsureGate::Fetch);
 {auto u=unloadedOf({"a","b","a","c"},{"b"});
  ck("unloaded dedupe+filter",u.size()==2&&u[0]=="a"&&u[1]=="c");}
 // BFS wave: root + 4 + 12 + 33 = 50 known -> one wave, 5 posts
 {ChildMap kids;IdList d1,d2;
  for(int i=0;i<4;i++){char s[16];snprintf(s,sizeof s,"c%d",i);d1.push_back(s);}
  kids.push_back({"rlv",d1});
  for(int i=0;i<4;i++){IdList sub;
   for(int j=0;j<3;j++){char s[16];snprintf(s,sizeof s,"s%d_%d",i,j);sub.push_back(s);d2.push_back(s);}
   kids.push_back({d1[i],sub});}
  int leaf=0;
  for(auto&s:d2){IdList lf;int n=(leaf<9)?3:2;leaf++;
   for(int j=0;j<n;j++){char b[24];snprintf(b,sizeof b,"%s_l%d",s.c_str(),j);lf.push_back(b);}
   kids.push_back({s,lf});}
  std::set<Id> expanded,discovered{"rlv"};
  auto wave=bfsWave({"rlv"},kids,expanded,discovered);
  ck("bfs wave 50",wave.size()==50);
  ck("bfs wave root first",wave[0]=="rlv");
  ck("bfs level order",wave[1]=="c0"&&wave[5]=="s0_0");
  ck("bfs 5 posts",postCountFor((int)wave.size())==5);
  ck("bfs next frontier empty",nextFrontier(wave,kids,discovered).empty());}
 // BFS waves with discovery after fetch + cycle safety
 {ChildMap known{{"r",{"a","b"}}};
  std::set<Id> expanded,discovered{"r"};
  auto w1=bfsWave({"r"},known,expanded,discovered);
  ck("wave1 known only",w1.size()==3);
  ChildMap updated{{"r",{"a","b"}},{"a",{"a1"}},{"b",{"r"}}};
  auto nf=nextFrontier(w1,updated,discovered);
  ck("next frontier new only",nf.size()==1&&nf[0]=="a1");
  auto w2=bfsWave(nf,updated,expanded,discovered);
  ck("wave2 leaf",w2.size()==1&&w2[0]=="a1");
  ck("expanded once",expanded.size()==4);}
 // wear fetch decision
 ck("wear both batch",wearFetch("o","cof",true,{})==WearFetch::BatchBoth);
 ck("wear outfit only",wearFetch("o","cof",true,{"cof"})==WearFetch::OutfitOnly);
 ck("wear cof only",wearFetch("o","cof",true,{"o"})==WearFetch::CofOnly);
 ck("wear none",wearFetch("o","cof",true,{"o","cof"})==WearFetch::None);
 ck("wear no cof",wearFetch("o","",false,{})==WearFetch::OutfitOnly);
 ck("wear cof==outfit",wearFetch("o","o",true,{})==WearFetch::OutfitOnly);
 ck("wear proceed outfit landed",wearProceedAfterBatchFailure("o",{"o"}));
 ck("wear retry outfit missing",!wearProceedAfterBatchFailure("o",{"cof"}));
 // outfit screen selection
 {auto v=outfitScreenFolders("cof",true,"my",true,true,{});
  ck("screen both order",v.size()==2&&v[0]=="cof"&&v[1]=="my");}
 {auto v=outfitScreenFolders("cof",true,"my",true,true,{"cof"});
  ck("screen skip loaded",v.size()==1&&v[0]=="my");}
 {auto v=outfitScreenFolders("cof",true,"my",true,false,{"cof","my"});
  ck("screen refresh all",v.size()==2);}
 {auto v=outfitScreenFolders("",false,"my",true,true,{});
  ck("screen null cof skipped",v.size()==1&&v[0]=="my");}
 ck("screen empty no fetch",outfitScreenFolders("",false,"",false,true,{}).empty());
 ck("screen all loaded empty",outfitScreenFolders("cof",true,"my",true,true,{"cof","my"}).empty());
 // known ids
 {auto k=knownIds({"a"},{"cat1"},{"item1","item2"});
  ck("known returned+child+items",k.size()==4&&k.count("cat1")&&k.count("item2"));
  ck("known excludes unreturned",!k.count("missing"));}
 // C ABI
 {int64_t v=0;ck("abi const batch",lp_c500_batch_constant(0,&v)==LP_OK&&v==12);
  ck("abi const timeout",lp_c500_batch_constant(1,&v)==LP_OK&&v==60000);
  ck("abi const bad",lp_c500_batch_constant(99,&v)!=LP_OK);
  ck("abi const null",lp_c500_batch_constant(0,nullptr)!=LP_OK);}
 {const char*s=nullptr;ck("abi string ok",lp_c500_batch_string(0,&s)==LP_OK&&s!=nullptr);
  ck("abi string bad",lp_c500_batch_string(9,&s)!=LP_OK);}
 {int32_t o=-1;ck("abi decision posts50",lp_c500_batch_decision(50,0,0,0,&o)==LP_OK&&o==5);
  ck("abi decision posts0",lp_c500_batch_decision(0,0,0,0,&o)==LP_OK&&o==0);
  ck("abi decision null",lp_c500_batch_decision(1,0,0,0,nullptr)!=LP_OK);}
 {int32_t o=0;ck("abi plan all",lp_c500_batch_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
  ck("abi plan one false",lp_c500_batch_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);}
 ck("planOk direct",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(0,1,1,1,1,1,1,1,1,1));
 printf("%s inventory_batch_fetch %s\n",fails?"[FAIL]":"[ok]","summary");
 return fails?1:0;
}
