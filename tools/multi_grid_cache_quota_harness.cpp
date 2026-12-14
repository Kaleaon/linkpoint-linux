#include "linkpoint_linux/MultiGridCacheQuota.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
using namespace linkpoint::multigridquota;
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  ck("cycle",kCycle,584);ck("decisions",kDecisions,8);
  ck("tip files",kTipFiles,7);ck("tip add",kTipAdd,802);
  ck("tip del",kTipDel,44);ck("buckets",kBucketCount,6);
  cks("merge sha",kMergeSha,"3bce7eca0055df315963410839052bc54916dd97");
  cks("head sha",kHeadSha,"16ebc536b80f2a7bced3d8dd32d0ddddeef2418b");
  cks("base sha",kBaseSha,"906752ac59808d556857972eed1b54d83dc83da7");
  ck("min download",kMinDownloadCacheBytes,1048576);
  ck("sweep threshold",kSweepThresholdBytes,8388608);
  ck("max headroom",kMaxHeadroomBytes,134217728);
  /* D3 purge order + subdirs + wiring */
  const char* names[6]={"DOWNLOADS","SOUNDS","STREAMING",
    "MESHES_ASSETS","TEXTURES","GLTF_ASSETS"};
  const int subn[6]={3,2,1,1,1,1};
  for(int i=0;i<6;++i){cks("purge order",bucketName(kPurgeOrder[i]),names[i]);
    ck("subdir count",(long long)inactiveSubdirs(kPurgeOrder[i]).size(),subn[i]);
    ck("external wired",externalWired(kPurgeOrder[i]),
      (i==0||i==2)?1:0);}
  cks("dl sub0",inactiveSubdirs(Bucket::Downloads)[0],"downloads");
  cks("dl sub1",inactiveSubdirs(Bucket::Downloads)[1],"downloads_http");
  cks("dl sub2",inactiveSubdirs(Bucket::Downloads)[2],"downloads_coil");
  cks("snd sub1",inactiveSubdirs(Bucket::Sounds)[1],"sound_stage");
  cks("stream sub",inactiveSubdirs(Bucket::Streaming)[0],"streaming");
  /* D1 quota: Android test shape 100k limit, 120k all grids */
  {auto e=evalQuota(100000,120000,0.9,0.7,false);
   ck("quota fires",e.fires,1);ck("high water",e.highWater,90000);
   ck("low water",e.lowWater,70000);ck("overflow",e.overflow,50000);}
  {auto e=evalQuota(100000,80000,0.9,0.7,false);
   ck("under high no fire",e.fires,0);ck("no overflow",e.overflow,0);}
  {auto e=evalQuota(100000,80000,0.9,0.7,true);
   ck("force fires",e.fires,1);ck("force overflow",e.overflow,10000);}
  {auto e=evalQuota(100000,70000,0.9,0.7,true);
   ck("force at low no fire",e.fires,0);}
  {auto e=evalQuota(0,999999,0.9,0.7,true);
   ck("zero limit disables",e.fires,0);}
  {auto e=evalQuota(-5,999999,0.9,0.7,true);
   ck("neg limit disables",e.fires,0);}
  ck("enforce overflow",enforceOverflow(100000,120000),20000);
  ck("enforce under",enforceOverflow(100000,90000),0);
  ck("enforce equal",enforceOverflow(100000,100000),0);
  /* D2 tiers */
  {auto p=planTiered(50000,{10,50000},{5,5000},{5,5000});
   ck("tier1 only",p.tiersRun,1);ck("tier1 bytes",p.total.bytes,50000);
   ck("tier1 remaining",p.remaining,0);}
  {auto p=planTiered(26666,{1,10000},{2,16666},{9,99999});
   ck("tier1+2 no tier3",p.tiersRun,2);
   ck("tier1+2 bytes",p.total.bytes,26666);ck("tier files",p.total.files,3);}
  {auto p=planTiered(30000,{1,10000},{1,5000},{2,15000});
   ck("all tiers",p.tiersRun,3);ck("all bytes",p.total.bytes,30000);}
  {auto p=planTiered(30000,{1,10000},{0,0},{1,5000});
   ck("shortfall remaining",p.remaining,15000);}
  {auto p=planTiered(0,{1,1},{1,1},{1,1});
   ck("zero target no tiers",p.tiersRun,0);}
  {auto p=planTiered(-100,{1,1},{1,1},{1,1});
   ck("neg target no tiers",p.tiersRun,0);}
  {auto p=planTiered(100,{1,500},{1,500},{1,500});
   ck("overshoot stops",p.tiersRun,1);ck("overshoot rem",p.remaining,0);}
  /* D3 grid ordering: LRM first, active skipped, ties by key */
  {std::vector<GridInfo> g={{"agni",1000,500,true},
     {"aditi",5000,500,true},{"osgrid",9000,500,true}};
   auto o=orderedInactiveGrids(g,"osgrid");
   ck("inactive count",(long long)o.size(),2);
   cks("oldest grid first",o[0],"agni");cks("newer second",o[1],"aditi");}
  {std::vector<GridInfo> g={{"b-grid",0,700,false},
     {"a-grid",0,700,false},{"act",0,100,false}};
   auto o=orderedInactiveGrids(g,"act");
   cks("tie by key a",o[0],"a-grid");cks("tie by key b",o[1],"b-grid");}
  {GridInfo empty{"e",99999,123,false};
   ck("empty grid dir mtime",gridMtime(empty),123);
   GridInfo full{"f",456,123,true};
   ck("full grid file mtime",gridMtime(full),456);}
  /* D3 file ordering: bucket priority, oldest in bucket, extras last */
  {std::vector<FileInfo> f={
     {"tex_old",Bucket::Textures,true,100,10},
     {"dl_new",Bucket::Downloads,true,900,10},
     {"dl_old",Bucket::Downloads,true,200,10},
     {"extra_ancient",Bucket::Textures,false,1,10},
     {"gltf",Bucket::GltfAssets,true,50,10},
     {"stream",Bucket::Streaming,true,300,10}};
   auto o=orderedInactiveFiles(f);
   cks("dl oldest first",o[0].path,"dl_old");
   cks("dl second",o[1].path,"dl_new");
   cks("stream third",o[2].path,"stream");
   cks("tex fourth",o[3].path,"tex_old");
   cks("gltf fifth",o[4].path,"gltf");
   cks("extra last",o[5].path,"extra_ancient");
   auto r=reclaimOldest(o,25);
   ck("reclaim files",r.files,3);ck("reclaim bytes",r.bytes,30);
   auto r0=reclaimOldest(o,0);ck("reclaim zero",r0.files,0);}
  /* stale */
  {int64_t cut=0;ck("stale cutoff ok",staleCutoff(100000,30000,cut),1);
   ck("cutoff value",cut,70000);ck("stale before",isStale(69999,cut),1);
   ck("not stale at",isStale(70000,cut),0);
   ck("zero maxage off",staleCutoff(100000,0,cut),0);
   ck("cutoff underflow off",staleCutoff(1000,30000,cut),0);}
  /* D4 streaming action */
  ck("cache key removal",int(streamingAction(true,false,false)),
    int(StreamingAction::KeyRemoval));
  ck("cache media known keys",int(streamingAction(true,true,true)),
    int(StreamingAction::KeyRemoval));
  ck("cache media unknown defer",int(streamingAction(true,true,false)),
    int(StreamingAction::Defer));
  ck("dir trim idle",int(streamingAction(false,false,false)),
    int(StreamingAction::DirTrim));
  ck("dir trim media defer",int(streamingAction(false,true,false)),
    int(StreamingAction::Defer));
  /* D5 thirds */
  for(int64_t total:{3*kMinDownloadCacheBytes,
      3*kMinDownloadCacheBytes+1,100*kMinDownloadCacheBytes,
      2*kMinDownloadCacheBytes,kMinDownloadCacheBytes,int64_t(1),int64_t(0)}){
    auto s=downloadsShares(total,true);
    ck("shares sum total",s.managed+s.http+s.coil,total>0?total:0);
    ck("shares within bucket",s.managed+s.http+s.coil<=total?1:0,1);}
  {auto s=downloadsShares(90*kMinDownloadCacheBytes,true);
   ck("third http",s.http,30*kMinDownloadCacheBytes);
   ck("third coil",s.coil,30*kMinDownloadCacheBytes);
   ck("third managed",s.managed,30*kMinDownloadCacheBytes);}
  {auto s=downloadsShares(90*kMinDownloadCacheBytes,false);
   ck("disabled http 0",s.http,0);ck("disabled coil 0",s.coil,0);
   ck("disabled managed all",s.managed,90*kMinDownloadCacheBytes);}
  {auto s=downloadsShares(2*kMinDownloadCacheBytes,true);
   ck("sub-min http 0",s.http,0);
   ck("sub-min managed reclaims",s.managed,2*kMinDownloadCacheBytes);}
  {auto s=downloadsShares(0,true);ck("zero total",s.managed,0);}
  /* D6 sweep counter: putImmediate 13MiB signals, 5MiB no
   * double count, +4MiB crosses (Android test shape) */
  {SweepCounter c;
   ck("13MiB signals",c.recordPersisted(13*1024*1024),1);
   ck("signals 1",c.signals,1);
   ck("overshoot carried",c.sinceSweep,5*1024*1024);
   SweepCounter d;
   ck("5MiB no signal",d.recordPersisted(5*1024*1024),0);
   ck("5+4 crosses",d.recordPersisted(4*1024*1024),1);
   ck("zero bytes ignored",d.recordPersisted(0),0);
   ck("neg bytes ignored",d.recordPersisted(-9),0);}
  /* D7 low disk + reasons */
  ck("low disk needed",lowDiskNeeded(600000,500000),200000);
  ck("low disk headroom cap",
    lowDiskNeeded(6*kMaxHeadroomBytes*2,0),
    6*kMaxHeadroomBytes*2+kMaxHeadroomBytes);
  ck("free enough",lowDiskNeeded(600000,600000),0);
  ck("minfree zero off",lowDiskNeeded(0,0),0);
  ck("reason lowdisk wins",int(reasonFor(true,true,true)),
    int(Reason::LowDisk));
  ck("reason highwater",int(reasonFor(false,true,true)),
    int(Reason::HighWater));
  ck("reason forced",int(reasonFor(false,false,true)),
    int(Reason::Forced));
  ck("reason none",int(reasonFor(false,false,false)),
    int(Reason::None));
  /* D8 keys + defects + plan */
  cks("xdg0",xdgKey(0),"cache_total_limit_bytes");
  cks("xdg1",xdgKey(1),"cache_bucket_downloads_enabled");
  cks("xdg oob",xdgKey(9),"");cks("xdg neg",xdgKey(-1),"");
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan missing",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* C ABI */
  {int64_t v=0;ck("abi const rc",lp_c584_multigridquota_constant(0,&v),LP_OK);
   ck("abi const cycle",v,584);
   ck("abi const oob",lp_c584_multigridquota_constant(99,&v),
     LP_INVALID_ARGUMENT);
   ck("abi const null",lp_c584_multigridquota_constant(0,nullptr),
     LP_INVALID_ARGUMENT);
   const char*s=nullptr;
   ck("abi str rc",lp_c584_multigridquota_string(1,&s),LP_OK);
   cks("abi str harness",s?s:"","multi_grid_cache_quota_harness");
   int32_t d=0;
   for(int k=0;k<4;++k){ck("abi decision rc",
     lp_c584_multigridquota_decision(k,&d),LP_OK);
     ck("abi decision true",d,1);}
   ck("abi decision oob",lp_c584_multigridquota_decision(9,&d),
     LP_INVALID_ARGUMENT);
   int32_t p=0;
   ck("abi plan rc",lp_c584_multigridquota_plan(1,1,1,1,1,1,1,1,1,1,&p),LP_OK);
   ck("abi plan true",p,1);}
  std::printf("multi_grid_cache_quota: %d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
