/* cpu_evict_staging_harness — cycle 442 PR60.
 * Pure contract; no Qt/Filament/Vulkan/GLES verb. */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "linkpoint_base.h"
static int failures=0,checks=0;
static void ck(const char*n,long long got,long long want){checks++;
 int ok=got==want;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %lld want %lld\n",got,want);failures++;}}
static void ckf(const char*n,double got,double want){checks++;
 int ok=std::fabs(got-want)<1e-6;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %f want %f\n",got,want);failures++;}}
static void cks(const char*n,const char*got,const char*want){checks++;
 int ok=got&&std::strcmp(got,want)==0;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got [%s] want [%s]\n",got?got:"(null)",want);failures++;}}
int main(){
 /* pin depth */
 for(int d=0;d<4;d++)for(int op=0;op<3;op++){LpCpuEvictPinPlan p{};
  ck("pin rc",lp_cpu_evict_pin_plan(d,op,&p),LP_OK);
  int want=op==0?d+1:(op==1?(d?d-1:0):d);
  ck("pin depth",p.depth,want);ck("pin pinned",p.pinned,want>0);}
 {LpCpuEvictPinPlan p{};ck("pin end floor",lp_cpu_evict_pin_plan(0,1,&p),LP_OK);
  ck("pin floor 0",p.depth,0);ck("pin bad",lp_cpu_evict_pin_plan(0,9,&p),LP_INVALID_ARGUMENT);
  ck("pin null",lp_cpu_evict_pin_plan(0,0,nullptr),LP_INVALID_ARGUMENT);}
 /* texture consume matrix */
 for(int kind=0;kind<2;kind++)for(int pin=0;pin<2;pin++)
 for(int present=0;present<2;present++)for(int prev=0;prev<2;prev++){
  LpCpuEvictTexturePlan p{};
  ck("tex rc",lp_cpu_evict_texture_plan(kind,pin,present,2432,5000,prev,&p),LP_OK);
  ck("tex removed",p.removed,(!pin&&present)?1:0);
  ck("tex return",p.return_bool,p.removed);
  ck("tex bytes",p.pool_bytes_after,(!pin&&present)?2568:5000);
  ck("tex notify",p.notify_streamer,(!pin&&kind==0)?1:0);
  ck("tex caller gate",p.caller_calls_consume,(kind==0&&!prev)?1:0);}
 {LpCpuEvictTexturePlan p{};
  ck("tex clamp rc",lp_cpu_evict_texture_plan(0,0,1,9999,100,0,&p),LP_OK);
  ck("tex clamp 0",p.pool_bytes_after,0);
  ck("tex bad",lp_cpu_evict_texture_plan(9,0,1,1,1,0,&p),LP_INVALID_ARGUMENT);}
 /* put texture + estimates */
 for(int ep=0;ep<2;ep++)for(int eprev=0;eprev<2;eprev++)for(int iprev=0;iprev<2;iprev++){
  int32_t a=-1;ck("put rc",lp_cpu_evict_put_texture_plan(ep,eprev,iprev,100,1000,&a),LP_OK);
  ck("put action",a,(ep&&!eprev&&iprev)?1:0);}
 {int32_t a;ck("put oversize rc",lp_cpu_evict_put_texture_plan(0,0,0,1001,1000,&a),LP_OK);
  ck("put oversize",a,2);ck("put equal rc",lp_cpu_evict_put_texture_plan(1,1,0,1000,1000,&a),LP_OK);
  ck("put equal store",a,0);}
 {int64_t lv[3]={2304,576,144},out;ck("est tex rc",lp_cpu_evict_estimate_texture(lv,3,&out),LP_OK);
  ck("est tex",out,128+3024);
  int64_t one[1]={2304};ck("est 24 rc",lp_cpu_evict_estimate_texture(one,1,&out),LP_OK);
  ck("est 24x24 2432",out,2432);
  ck("est empty rc",lp_cpu_evict_estimate_texture(nullptr,0,&out),LP_OK);ck("est empty 128",out,128);}
 {int64_t c[12]={24,24,16,72,-1,-1, 3,3,2,3,12,12},out;
  ck("est geom rc",lp_cpu_evict_estimate_geometry(c,2,&out),LP_OK);
  ck("est geom",out,64+(64+136*4)+(64+35*4));}
 /* geometry consume */
 for(int pin=0;pin<2;pin++)for(int present=0;present<2;present++)for(int keep=0;keep<2;keep++){
  int32_t ev[2];LpCpuEvictGeometryPlan p{};int64_t other[2]={100,200};
  ck("geom rc",lp_cpu_evict_geometry_plan(pin,present,keep,1000,300,200,5000,96<<20,24<<20,other,2,ev,&p),LP_OK);
  ck("geom return",p.return_bool,(!pin&&present)?1:0);
  if(!pin&&present&&!keep){ck("geom removed",p.removed_self,1);ck("geom bytes",p.pool_bytes_after,3500);}
  if(!pin&&present&&keep){ck("geom keep self",p.removed_self,0);
   ck("geom packed released",p.packed_released,1);ck("geom keep bytes",p.pool_bytes_after,4500);}
  ck("geom rigged cap",p.rigged_cap,24<<20);}
 { /* rigged cap trims others oldest-first, protect self */
  int32_t ev[4];LpCpuEvictGeometryPlan p{};
  int64_t other[4]={10<<20,10<<20,10<<20,10<<20};
  int64_t pool=(40<<20)+1000;
  ck("rigged trim rc",lp_cpu_evict_geometry_plan(0,1,1,1000,500,0,pool,128<<20,24<<20,other,4,ev,&p),LP_OK);
  ck("rigged trim evicted",p.evicted_others,2);
  ck("rigged trim ev0",ev[0],1);ck("rigged trim ev2",ev[2],0);
  ck("rigged trim <=cap",p.pool_bytes_after<=(24<<20),1);
  /* self over cap removed, still true */
  ck("rigged self rc",lp_cpu_evict_geometry_plan(0,1,1,30<<20,10,10,(30<<20)+20,128<<20,24<<20,nullptr,0,nullptr,&p),LP_OK);
  ck("rigged self removed",p.removed_self,1);ck("rigged self true",p.return_bool,1);
  ck("rigged self bytes",p.pool_bytes_after,0);
  /* min(geom,rigged) */
  ck("rigged min rc",lp_cpu_evict_geometry_plan(0,1,1,100,0,0,100,1<<20,24<<20,nullptr,0,nullptr,&p),LP_OK);
  ck("rigged min cap",p.rigged_cap,1<<20);}
 { /* Android steady-state: 200 tex + 250 meshes -> 0 retained */
  int64_t tex=0,geom=0;
  for(int i=0;i<200;i++){tex+=512LL*512*4+128;LpCpuEvictTexturePlan p{};
   lp_cpu_evict_texture_plan(0,0,1,512LL*512*4+128,tex,0,&p);tex=p.pool_bytes_after;}
  ck("200 tex retained 0",tex,0);
  for(int i=0;i<250;i++){geom+=100000;LpCpuEvictGeometryPlan p{};
   lp_cpu_evict_geometry_plan(0,1,0,60000,40000,0,geom,96<<20,24<<20,nullptr,0,nullptr,&p);geom=p.pool_bytes_after;}
  ck("250 geom retained 0",geom,0);}
 /* ready queue: Android 4096 cap vector */
 {
  LpCpuEvictReadyReq a{1,4,100.f,1,2432,0},b{2,3,50.f,2,2432,0},hi{3,0,1.f,3,2432,0};
  int64_t ev[4];int32_t pe[4],tr[4];LpCpuEvictReadyPlan p{};
  ck("ready a rc",lp_cpu_evict_ready_enqueue(nullptr,0,&a,0,4096,0,ev,pe,tr,4,&p),LP_OK);
  ck("ready a bytes",p.ready_bytes_after,2432);ck("ready a evict",p.evicted_count,0);
  LpCpuEvictReadyReq ex1[1]={a};
  ck("ready b rc",lp_cpu_evict_ready_enqueue(ex1,1,&b,2432,4096,0,ev,pe,tr,4,&p),LP_OK);
  ck("ready b evicts a",ev[0],1);ck("ready b bytes",p.ready_bytes_after,2432);
  ck("ready b pool evict",pe[0],1);ck("ready b track",tr[0],1);
  LpCpuEvictReadyReq ex2[1]={b};
  ck("ready hi rc",lp_cpu_evict_ready_enqueue(ex2,1,&hi,2432,4096,0,ev,pe,tr,4,&p),LP_OK);
  ck("ready hi evicts b",ev[0],2);ck("ready hi bytes",p.ready_bytes_after,2432);
  /* poll drains to 0 */
  LpCpuEvictReadyRemovePlan r{};
  ck("poll rc",lp_cpu_evict_ready_remove(0,2432,2432,1,0,&r),LP_OK);
  ck("poll bytes 0",r.ready_bytes_after,0);}
 { /* oversize single stays over cap (excluded) */
  LpCpuEvictReadyReq big{9,0,0.f,1,100000,0};int64_t ev[1];int32_t pe[1],tr[1];
  LpCpuEvictReadyPlan p{};
  ck("ready big rc",lp_cpu_evict_ready_enqueue(nullptr,0,&big,0,4096,0,ev,pe,tr,1,&p),LP_OK);
  ck("ready big over",p.over_cap,1);ck("ready big bytes",p.ready_bytes_after,100000);
  /* cap floor 1024 */
  LpCpuEvictReadyReq ex[1]={{1,4,9.f,1,2000,1}};
  LpCpuEvictReadyReq nw{2,0,0.f,2,2000,0};
  ck("ready floor rc",lp_cpu_evict_ready_enqueue(ex,1,&nw,2000,10,1,ev,pe,tr,1,&p),LP_OK);
  ck("ready floor evict",ev[0],1);ck("ready pinned no pool evict",pe[0],0);
  ck("ready active track kept",tr[0],0);
  /* replace same id bytes */
  LpCpuEvictReadyReq same{2,0,0.f,3,500,0};
  LpCpuEvictReadyReq ex2[1]={nw};
  ck("ready replace rc",lp_cpu_evict_ready_enqueue(ex2,1,&same,2000,4096,0,ev,pe,tr,1,&p),LP_OK);
  ck("ready replace bytes",p.ready_bytes_after,500);}
 { /* poll lowest ordering tier>dist>gen, exclude */
  LpCpuEvictReadyReq q[4]={{1,2,10.f,5,100,0},{2,4,1.f,1,100,0},{3,4,50.f,2,100,0},{4,4,50.f,9,100,0}};
  int32_t idx;ck("lowest rc",lp_cpu_evict_poll_lowest(q,4,0,&idx),LP_OK);
  ck("lowest gen",idx,3);
  ck("lowest excl rc",lp_cpu_evict_poll_lowest(q,4,4,&idx),LP_OK);ck("lowest excl",idx,2);
  ck("lowest empty rc",lp_cpu_evict_poll_lowest(nullptr,0,0,&idx),LP_OK);ck("lowest empty",idx,-1);}
 for(int op=0;op<3;op++)for(int found=0;found<2;found++)for(int active=0;active<2;active++){
  LpCpuEvictReadyRemovePlan r{};
  ck("remove rc",lp_cpu_evict_ready_remove(op,1000,400,found,active,&r),LP_OK);
  ck("remove bytes",r.ready_bytes_after,op==2?0:(found?600:1000));
  ck("remove track",r.track_removed,(op==1&&!active)?1:0);}
 for(int md=-1;md<3;md++){int32_t a;
  ck("gate rc",lp_cpu_evict_dispatch_gate(md,4095,4096,&a),LP_OK);
  ck("gate allowed",a,md>0?1:0);
  ck("gate eq rc",lp_cpu_evict_dispatch_gate(md,4096,4096,&a),LP_OK);
  ck("gate eq blocked",a,0);}
 /* top-down flip 2x2 Android vector + odd sizes */
 {uint8_t in[16],out[16];int32_t fl;
  for(int i=0;i<8;i++){in[i]=0x11;in[8+i]=0x22;}
  ck("flip rc",lp_cpu_evict_topdown_flip(in,16,2,2,out,&fl),LP_OK);
  ck("flip flipped",fl,1);ck("flip top first",out[0],0x22);ck("flip top last",out[7],0x22);
  ck("flip bottom",out[8],0x11);ck("flip bottom last",out[15],0x11);
  ck("flip h1 rc",lp_cpu_evict_topdown_flip(in,8,2,1,out,&fl),LP_OK);
  ck("flip h1 no",fl,0);ck("flip h1 copy",out[0],0x11);
  ck("flip mismatch rc",lp_cpu_evict_topdown_flip(in,12,2,2,out,&fl),LP_OK);
  ck("flip mismatch no",fl,0);
  uint8_t in3[24],out3[24];for(int i=0;i<24;i++)in3[i]=(uint8_t)(i/8);
  ck("flip 3row rc",lp_cpu_evict_topdown_flip(in3,24,2,3,out3,&fl),LP_OK);
  ck("flip 3row top",out3[0],2);ck("flip 3row mid",out3[8],1);ck("flip 3row bot",out3[16],0);}
 /* descriptor */
 for(int levels=1;levels<4;levels++)for(int prev=0;prev<2;prev++)for(int shared=0;shared<2;shared++){
  LpCpuEvictDescriptorPlan p{};
  ck("desc rc",lp_cpu_evict_descriptor_plan(levels,prev,shared,&p),LP_OK);
  ck("desc staging",p.acquire_from_staging,1);ck("desc direct",p.direct,1);
  ck("desc callback",p.release_in_callback,1);ck("desc no sync",p.release_synchronously,0);
  ck("desc throw release",p.release_on_setimage_throw,1);
  ck("desc single upload D2",p.upload_calls,1);
  ck("desc mips",p.generate_mipmaps,levels>1?1:0);
  ck("desc consume",p.consume_after,prev?0:1);
  ck("desc clear",p.clear_staging_on_destroy,shared?0:1);}
 /* geometry staging matrix */
 for(int kind=0;kind<2;kind++)for(int es3=0;es3<2;es3++)for(int dyn=0;dyn<2;dyn++){
  LpCpuEvictGeomStagePlan p{};
  ck("stage rc",lp_cpu_evict_geom_stage_plan(kind,1,8000,24000,dyn,es3,0,0,&p),LP_OK);
  ck("stage proceed",p.proceed,1);ck("stage stride",p.stride,kind?64:32);
  ck("stage vert",p.vert_bytes,8000LL*(kind?64:32));
  ck("stage idx",p.idx_bytes,48000);ck("stage uint",p.use_uint,0);
  ck("stage dyn",p.dynamic_usage,(kind==0&&dyn)?1:0);
  ck("stage vao",p.vao,es3);ck("stage release order",p.release_order_idx_then_vert,1);
  ck("stage ibo fail",p.delete_vbo_on_ibo_fail,1);}
 {LpCpuEvictGeomStagePlan p{};
  ck("stage uint rc",lp_cpu_evict_geom_stage_plan(0,1,65536,3,0,1,0,0,&p),LP_OK);
  ck("stage uint yes",p.use_uint,1);ck("stage uint idx",p.idx_bytes,12);
  ck("stage es2 rc",lp_cpu_evict_geom_stage_plan(0,1,65536,3,0,0,0,0,&p),LP_OK);
  ck("stage es2 no uint",p.use_uint,0);
  ck("stage empty rc",lp_cpu_evict_geom_stage_plan(0,1,0,3,0,1,0,0,&p),LP_OK);
  ck("stage empty no",p.proceed,0);
  ck("stage legacy rc",lp_cpu_evict_geom_stage_plan(1,0,10,3,0,1,0,0,&p),LP_OK);
  ck("stage legacy proceed",p.proceed,1);ck("stage legacy bytes",p.vert_bytes,0);}
 for(int brig=0;brig<2;brig++)for(int match=0;match<2;match++){
  LpCpuEvictGeomStagePlan p{};
  ck("update rc",lp_cpu_evict_geom_stage_plan(2,1,100,0,0,1,brig,match?100:99,&p),LP_OK);
  ck("update proceed",p.proceed,(!brig&&match)?1:0);
  ck("update bytes",p.vert_bytes,3200);}
 {int32_t j[4]={-1,5,99,31};float w[4]={1,1,2,0},oj[4],ow[4];
  ck("weights rc",lp_cpu_evict_rigged_weights(j,w,31,oj,ow),LP_OK);
  ckf("joint clamp lo",oj[0],0);ckf("joint clamp hi",oj[2],31);
  ckf("weight norm",ow[2],0.5);ckf("weight sum",ow[0]+ow[1]+ow[2]+ow[3],1.0);
  float zero[4]={0,0,0,0};
  ck("weights zero rc",lp_cpu_evict_rigged_weights(nullptr,zero,31,oj,ow),LP_OK);
  ckf("weight fallback",ow[0],1.0);ckf("joint null",oj[3],0);
  float neg[4]={-1,-2,0,0};
  ck("weights neg rc",lp_cpu_evict_rigged_weights(j,neg,-5,oj,ow),LP_OK);
  ckf("joint max neg",oj[1],0);ckf("weight neg fallback",ow[0],1.0);}
 {float mn[3]={-1,-2,-3},mx[3]={1,2,3},c[3],h[3];
  ck("bounds static rc",lp_cpu_evict_bounds(0,mn,mx,c,h),LP_OK);
  ckf("bounds cx",c[0],0);ckf("bounds hx",h[0],1);ckf("bounds hz",h[2],3);
  ck("bounds rigged rc",lp_cpu_evict_bounds(1,mn,mx,c,h),LP_OK);
  ckf("bounds rig hx",h[0],1.5);ckf("bounds rig hz",h[2],4.2);
  float p0[3]={5,5,5};
  ck("bounds point rc",lp_cpu_evict_bounds(0,p0,p0,c,h),LP_OK);ckf("bounds floor",h[0],1e-4);
  ck("bounds rig point rc",lp_cpu_evict_bounds(1,p0,p0,c,h),LP_OK);
  ckf("bounds rig floor xy",h[0],1.0);ckf("bounds rig floor z",h[2],1.2);}
 {int64_t v;ck("idx rc",lp_cpu_evict_index_value(70000,0,&v),LP_OK);ck("idx clamp",v,65535);
  ck("idx uint rc",lp_cpu_evict_index_value(70000,1,&v),LP_OK);ck("idx uint",v,70000);
  ck("idx neg rc",lp_cpu_evict_index_value(-3,0,&v),LP_OK);ck("idx neg",v,0);}
 /* call sites */
 for(int site=0;site<23;site++)for(int pin=0;pin<2;pin++){
  LpCpuEvictCallsitePlan p{};
  ck("site rc",lp_cpu_evict_callsite_plan(site,pin,&p),LP_OK);
  if(site<8){ck("site tex put gated",p.put_or_attach,pin);ck("site tex consume",p.consume_after,1);}
  if(site==8||site==11||site==15||site==18||site==20){
   ck("site hit",p.record_packed_hit,1);ck("site hit consume",p.consume_after,1);}
  if(site==9){ck("site avatar put",p.put_or_attach,pin);ck("site avatar consume",p.consume_after,pin?0:1);}
  if(site==16||site==19||site==21){
   ck("site gles scratch",p.scratch_upload,pin?0:1);
   ck("site gles consume",p.consume_after,pin?0:1);}
  if(site==13||site==17||site==22)ck("site provider no consume",p.consume_after,0);}
 {LpCpuEvictCallsitePlan p{};ck("site bad",lp_cpu_evict_callsite_plan(23,0,&p),LP_INVALID_ARGUMENT);}
 /* trim */
 for(int agg=0;agg<2;agg++){LpCpuEvictTrimPlan p{};
  ck("trim rc",lp_cpu_evict_trim_plan(agg,128<<20,96<<20,&p),LP_OK);
  ck("trim staging",p.clear_staging,1);ck("trim scratch",p.clear_scratch,1);
  ck("trim streamer",p.clear_streamer,agg);
  ck("trim tex target",p.tex_target,agg?0:(64<<20));}
 /* guard audit */
 {int32_t f;const char*good="beginBackendSwapPin consumeAfterGpuUpload "
   "consumeGeometryAfterGpuUpload stagingPool.release(buf) PixelBufferDescriptor "
   "enqueueReadyForGpuBounded DEFAULT_MAX_RIGGED_GEOMETRY_POOL_BYTES geometryScratchPool setImage";
  ck("guard rc",lp_cpu_evict_guard_audit(good,0,&f),LP_OK);
  ck("guard all",f,LP_CPUEVICT_G_ALL);
  const char*bad="attachFilamentTopDownLevel0 ByteBuffer.allocateDirect uploadImage(engine, 0, buf";
  ck("guard bad rc",lp_cpu_evict_guard_audit(bad,0,&f),LP_OK);
  ck("guard bad no slab flag",f&LP_CPUEVICT_G_NO_TOPDOWN_SLAB,0);
  ck("guard bad no alloc flag",f&LP_CPUEVICT_G_NO_ALLOC_DIRECT_STREAMER,0);
  ck("guard bad no single",f&LP_CPUEVICT_G_SINGLE_UPLOAD,0);}
 /* constants + strings */
 {int64_t want[26]={12,807,156,1024,128LL<<20,96LL<<20,24LL<<20,32LL<<20,
   4096,4LL<<20,12LL<<20,2LL<<20,8LL<<20,128,32,64,65535,16,6,8,4,4LL<<20,23,200,250,8000};
  for(int i=0;i<26;i++){int64_t v;ck("const rc",lp_cpu_evict_constant(i,&v),LP_OK);
   ck("const value",v,want[i]);}
  int64_t v;ck("const bad",lp_cpu_evict_constant(26,&v),LP_INVALID_ARGUMENT);}
 {const char*s;ck("str rc",lp_cpu_evict_string(0,&s),LP_OK);
  cks("str 0",s,"SharedTextureStreamer.kt");
  ck("str last rc",lp_cpu_evict_string(23,&s),LP_OK);cks("str last",s,"CpuEvictStaging.cpp");
  ck("str bad",lp_cpu_evict_string(24,&s),LP_INVALID_ARGUMENT);}
 std::printf("%d checks, %d failures\n",checks,failures);
 return failures?1:0;
}
