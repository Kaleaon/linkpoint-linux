#pragma once
/* Mirror cycle 584: Android PR #677 "Enforce global
 * multi-grid cache quota with tiered cross-grid and media
 * purging", merge 3bce7eca0055df315963410839052bc54916dd97
 * head 16ebc536b80f2a7bced3d8dd32d0ddddeef2418b base
 * 906752ac59808d556857972eed1b54d83dc83da7, 7 files
 * +802/-44, read exact via PAT gh.py pulls/677+files
 * (GH_LIMIT=10000000, uppercase). Range 764e98e0..3bce7eca
 * ahead 161 (Stitch merge train); #677 is the newest
 * substantive landing, PR #619 fallback not needed. Not
 * shipped: latest release v2.0.0.574 (target ae322363)
 * predates it. Qt-free exact contract, Linux desktop
 * (C++ + Qt6, mouse+keyboard, resizable multi-window, XDG
 * cache/config). Prior CACHE-PARAMETERS bucket contract
 * credited, not duplicated. Qt6 wiring + base linux .so
 * U-66 pending, contract-only, labelled.
 *
 * D-C584-1 global quota: usage is allGridsTotalBytesUsed()
 * (active + every inactive grid under grids/<gridKey>/,
 * isolation preserved), judged against totalLimitBytes.
 * High-water sweep fires when used > round(limit*highRatio)
 * or (force && used > round(limit*lowRatio)); overflow =
 * used - round(limit*lowRatio), floored at 0. limit<=0
 * disables. enforceGlobalBudget recomputes bucket limits
 * first, then reclaims max(0, allGrids - limit) under the
 * purge lock (serialized, never concurrent with a sweep).
 * D-C584-2 three tiers, strict order, early stop:
 * reclaimBytesTiered(bytes<=0)=none; Tier1 inactive grids,
 * Tier2 active external caches, Tier3 active managed disk
 * buckets -- each only while remaining>0, remaining reduced
 * by bytesFreed (floored 0). Tier3 never runs if 1+2 meet
 * the target: active textures/glTF survive a satisfiable
 * deficit. All tiers run outside the manager lock.
 * D-C584-3 Tier1 inactive: grids ordered least-recently-
 * modified first (grid mtime = newest file mtime inside,
 * empty grid = dir mtime; ties by grid key), active grid
 * skipped and re-checked per grid (a switch mid-sweep
 * protects the new active grid). Within a grid, files in
 * CacheBucket.purgePriority order DOWNLOADS, SOUNDS,
 * STREAMING, MESHES_ASSETS, TEXTURES, GLTF_ASSETS; subdirs
 * downloads+downloads_http+downloads_coil, sounds+
 * sound_stage, then streaming/meshes/textures/gltf dir
 * names; files oldest-mtime first merged across a bucket's
 * subdirs; unclaimed dirs/root files last, oldest first.
 * Delete until remaining met; any deletion invalidates the
 * cached inactive-grid summary. Stale-age variant: cutoff
 * = now-maxAge (only if maxAge>0 && cutoff>0), inactive
 * stale (mtime<cutoff) first, then active buckets.
 * D-C584-4 Tier2 external: buckets in purgePriority order,
 * callback (bucket,remaining)->PurgeResult; only DOWNLOADS
 * (http+coil extra) and STREAMING are wired, others return
 * empty; a throwing reclaimer counts empty and the sweep
 * continues. Downloads extra: http cache first, then coil,
 * oldest entries first, capped at remaining. Streaming:
 * key-level removal oldest lastTouch first, never release()
 * the cache; directory trim only when no media session is
 * active, and a trim invalidates the fallback byte count.
 * Defects not copied: Android Coil path clear()s the whole
 * cache regardless of bytesToFree (Linux caps at remaining,
 * oldest-first); OkHttp urls() order is not oldest-first
 * (Linux orders by entry mtime); Android removes SimpleCache
 * keys even during active media (Linux protects active-
 * stream keys, defers if the active set is unknown).
 * D-C584-5 downloads thirds: DOWNLOADS bucket split three
 * non-overlapping shares -- managed disk, downloads_http,
 * downloads_coil -- never above 100% of the bucket (was
 * 166.7%). http=coil=floor(total/3), each 0 when disabled
 * or share < 1 MiB (MIN_DOWNLOAD_CACHE_BYTES); managed =
 * total - http - coil (Android: total-2*floor(total/3),
 * stranding 2/3 when external shares are sub-1MiB -- Linux
 * managed reclaims unused shares; sum == total always).
 * D-C584-6 sweep trigger: onBytesWritten is the single
 * counting point for queued async writes AND synchronous
 * putImmediate fallback writes (exactly once per persisted
 * write, no double count); at >= 8 MiB since last sweep it
 * signals a non-force sweep. Linux carries the overshoot
 * remainder (Android resets to 0, discarding it -- not
 * copied). Hooks attach on start, cleared (null) on detach.
 * requestSweep(force=false) is non-blocking; switching the
 * active grid requests a non-force sweep after the switch.
 * D-C584-7 low-disk + reasons: if minFree>0 and live free
 * < minFree, needed = minFree + min(minFree/6,128MiB)
 * headroom - free, floored 0, reclaimed tiered. Reason
 * precedence: LOW_DISK_SPACE beats CACHE_HIGH_WATER beats
 * forced-sweep reason; a tier freeing 0 files sets no
 * reason. Stale/low-disk/high-water compose in one sweep,
 * bytes/files accumulate across all three.
 * D-C584-8 Qt6/XDG: cache root QStandardPaths::
 * CacheLocation/linkpoint, grids/<gridKey>/ beneath it;
 * quota + bucket toggles in Settings (QSpinBox MiB,
 * keyboard steppers), usage per grid in a QTreeView with
 * AT-SPI names, purge runs on a worker thread (never the
 * GUI thread, never holding the manager lock), progress +
 * result in the status bar; Esc closes Settings without
 * cancelling a running purge; no control deletes the
 * active grid. Persisted XDG keys cache_total_limit_bytes
 * and per-bucket cache_bucket_<name>_enabled.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace linkpoint::multigridquota {
inline constexpr int kCycle=584,kDecisions=8,kTipFiles=7;
inline constexpr int kTipAdd=802,kTipDel=44,kBucketCount=6;
inline constexpr int64_t kMinDownloadCacheBytes=1024*1024;
inline constexpr int64_t kSweepThresholdBytes=8*1024*1024;
inline constexpr int64_t kMaxHeadroomBytes=128*1024*1024;
inline constexpr const char* kMergeSha=
  "3bce7eca0055df315963410839052bc54916dd97";
inline constexpr const char* kHeadSha=
  "16ebc536b80f2a7bced3d8dd32d0ddddeef2418b";
inline constexpr const char* kBaseSha=
  "906752ac59808d556857972eed1b54d83dc83da7";

/* D3 bucket purge order + inactive subdirs. */
enum class Bucket{Downloads,Sounds,Streaming,MeshesAssets,
  Textures,GltfAssets};
inline constexpr Bucket kPurgeOrder[kBucketCount]={
  Bucket::Downloads,Bucket::Sounds,Bucket::Streaming,
  Bucket::MeshesAssets,Bucket::Textures,Bucket::GltfAssets};
inline const char* bucketName(Bucket b){
  switch(b){case Bucket::Downloads:return "DOWNLOADS";
    case Bucket::Sounds:return "SOUNDS";
    case Bucket::Streaming:return "STREAMING";
    case Bucket::MeshesAssets:return "MESHES_ASSETS";
    case Bucket::Textures:return "TEXTURES";
    case Bucket::GltfAssets:return "GLTF_ASSETS";}return "";}
inline std::vector<std::string> inactiveSubdirs(Bucket b){
  switch(b){
    case Bucket::Downloads:return {"downloads",
      "downloads_http","downloads_coil"};
    case Bucket::Sounds:return {"sounds","sound_stage"};
    case Bucket::Streaming:return {"streaming"};
    case Bucket::MeshesAssets:return {"meshes_assets"};
    case Bucket::Textures:return {"textures"};
    case Bucket::GltfAssets:return {"gltf_assets"};}return {};}
inline bool externalWired(Bucket b){ /* D4 */
  return b==Bucket::Downloads||b==Bucket::Streaming;}

/* D1 global quota evaluation. */
struct QuotaEval{bool fires=false;int64_t overflow=0;
  int64_t highWater=0,lowWater=0;};
inline QuotaEval evalQuota(int64_t limit,int64_t allGridsUsed,
    double highRatio,double lowRatio,bool force){
  QuotaEval e;if(limit<=0)return e;
  e.highWater=int64_t(std::llround(double(limit)*highRatio));
  e.lowWater=int64_t(std::llround(double(limit)*lowRatio));
  e.fires=allGridsUsed>e.highWater
    ||(force&&allGridsUsed>e.lowWater);
  if(e.fires)e.overflow=std::max<int64_t>(0,
    allGridsUsed-e.lowWater);
  return e;}
inline int64_t enforceOverflow(int64_t limit,
    int64_t allGridsUsed){
  return std::max<int64_t>(0,allGridsUsed-limit);}

/* D2 tiered reclaim plan over pre-measured tier yields. */
struct PurgeResult{int64_t files=0,bytes=0;
  PurgeResult& operator+=(const PurgeResult&o){
    files+=o.files;bytes+=o.bytes;return *this;}};
struct TierPlan{PurgeResult total;int tiersRun=0;
  int64_t remaining=0;};
inline TierPlan planTiered(int64_t bytesToFree,
    PurgeResult tier1,PurgeResult tier2,PurgeResult tier3){
  TierPlan p;if(bytesToFree<=0)return p;
  int64_t rem=bytesToFree;
  auto run=[&](PurgeResult r){++p.tiersRun;p.total+=r;
    rem=std::max<int64_t>(0,rem-r.bytes);};
  run(tier1);if(rem>0)run(tier2);if(rem>0)run(tier3);
  p.remaining=rem;return p;}

/* D3 inactive grid/file ordering. */
struct GridInfo{std::string key;int64_t newestFileMtime;
  int64_t dirMtime;bool hasFiles;};
inline int64_t gridMtime(const GridInfo&g){
  return g.hasFiles?g.newestFileMtime:g.dirMtime;}
inline std::vector<std::string> orderedInactiveGrids(
    std::vector<GridInfo> grids,const std::string&activeKey){
  std::vector<GridInfo> in;
  for(auto&g:grids)if(g.key!=activeKey)in.push_back(g);
  std::sort(in.begin(),in.end(),[](const GridInfo&a,
      const GridInfo&b){int64_t ma=gridMtime(a),
      mb=gridMtime(b);if(ma!=mb)return ma<mb;
      return a.key<b.key;});
  std::vector<std::string> out;
  for(auto&g:in)out.push_back(g.key);
  return out;}
struct FileInfo{std::string path;Bucket bucket;bool claimed;
  int64_t mtime;int64_t size;};
inline std::vector<FileInfo> orderedInactiveFiles(
    std::vector<FileInfo> files){
  std::vector<FileInfo> out;
  for(Bucket b:kPurgeOrder){std::vector<FileInfo> bf;
    for(auto&f:files)if(f.claimed&&f.bucket==b)bf.push_back(f);
    std::sort(bf.begin(),bf.end(),[](const FileInfo&a,
      const FileInfo&c){if(a.mtime!=c.mtime)
      return a.mtime<c.mtime;
      return a.path<c.path;});
    out.insert(out.end(),bf.begin(),bf.end());}
  std::vector<FileInfo> extra;
  for(auto&f:files)if(!f.claimed)extra.push_back(f);
  std::sort(extra.begin(),extra.end(),[](const FileInfo&a,
    const FileInfo&c){if(a.mtime!=c.mtime)
    return a.mtime<c.mtime;
      return a.path<c.path;});
  out.insert(out.end(),extra.begin(),extra.end());return out;}
/* Delete oldest-first until target met (D3/D4 cap). */
inline PurgeResult reclaimOldest(
    const std::vector<FileInfo>&ordered,int64_t bytesToFree){
  PurgeResult r;if(bytesToFree<=0)return r;
  int64_t rem=bytesToFree;
  for(auto&f:ordered){if(rem<=0)break;
    ++r.files;r.bytes+=std::max<int64_t>(0,f.size);
    rem=std::max<int64_t>(0,rem-std::max<int64_t>(0,f.size));}
  return r;}
inline bool staleCutoff(int64_t nowMs,int64_t maxAgeMs,
    int64_t&cutoff){cutoff=nowMs-maxAgeMs;
  return maxAgeMs>0&&cutoff>0;}
inline bool isStale(int64_t mtime,int64_t cutoff){
  return mtime<cutoff;}

/* D4 streaming protection (defect not copied). */
enum class StreamingAction{KeyRemoval,DirTrim,Defer};
inline StreamingAction streamingAction(bool cacheActive,
    bool mediaActive,bool activeKeysKnown){
  if(cacheActive)
    return (mediaActive&&!activeKeysKnown)
      ?StreamingAction::Defer:StreamingAction::KeyRemoval;
  return mediaActive?StreamingAction::Defer
    :StreamingAction::DirTrim;}

/* D5 downloads thirds. */
struct DownloadsShares{int64_t managed=0,http=0,coil=0;};
inline DownloadsShares downloadsShares(int64_t total,
    bool enabled){
  DownloadsShares s;if(total<=0)return s;
  int64_t share=enabled?total/3:0;
  s.http=s.coil=(share>=kMinDownloadCacheBytes)?share:0;
  s.managed=total-s.http-s.coil;return s;}

/* D6 sweep trigger, single counting point. */
struct SweepCounter{int64_t sinceSweep=0;int signals=0;
  bool recordPersisted(int64_t bytes){
    if(bytes<=0)return false;
    sinceSweep+=bytes;
    if(sinceSweep>=kSweepThresholdBytes){
      sinceSweep%=kSweepThresholdBytes;++signals;return true;}
    return false;}};

/* D7 low-disk + reason precedence. */
inline int64_t lowDiskNeeded(int64_t minFree,int64_t freeNow){
  if(minFree<=0||freeNow>=minFree)return 0;
  int64_t head=std::min(minFree/6,kMaxHeadroomBytes);
  return std::max<int64_t>(0,minFree+head-freeNow);}
enum class Reason{None,Forced,HighWater,LowDisk};
inline Reason reasonFor(bool lowDiskFreed,bool highWaterFreed,
    bool forcedFreed){
  if(lowDiskFreed)return Reason::LowDisk;
  if(highWaterFreed)return Reason::HighWater;
  if(forcedFreed)return Reason::Forced;
  return Reason::None;}

/* D8 XDG keys. */
inline const char* xdgKey(int i){
  static const char* k[]={"cache_total_limit_bytes",
    "cache_bucket_downloads_enabled",
    "cache_bucket_streaming_enabled"};
  return (i>=0&&i<3)?k[i]:"";}
inline bool defectsNotCopied(){
  auto small=downloadsShares(2*kMinDownloadCacheBytes,true);
  SweepCounter c;c.recordPersisted(kSweepThresholdBytes+5);
  std::vector<FileInfo> coil={{"a",Bucket::Downloads,true,1,
    100},{"b",Bucket::Downloads,true,2,100},
    {"c",Bucket::Downloads,true,3,100}};
  auto capped=reclaimOldest(coil,150);
  return small.managed==2*kMinDownloadCacheBytes
    &&small.http==0&&c.sinceSweep==5
    &&capped.files==2&&capped.bytes==200
    &&streamingAction(true,true,false)==StreamingAction::Defer
    &&streamingAction(true,true,true)
      ==StreamingAction::KeyRemoval;}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
    bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j&&defectsNotCopied();}
} /* namespace linkpoint::multigridquota */
