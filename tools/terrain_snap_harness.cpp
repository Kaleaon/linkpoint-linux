#include "linkpoint_linux/TerrainSnap.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static void ckd(const char*n,double got,double want,double eps){
  ck(n,std::fabs(got-want)<=eps?1:0,1);}
using namespace linkpoint::terrainsnap;
/* Synthetic sloped terrain: height varies along +x. */
static double terrain(const Vec3d&d){return 2.0*std::sin(d.x*6.0)+0.8;}
static Vec3d tangentX(const Vec3d&pos){
  Vec3d dir=pos.normalized(kUp);
  Vec3d t{1.0-dir.x*dir.x,-dir.x*dir.y,-dir.x*dir.z};
  return t.normalized(Vec3d{1,0,0});}
static AvatarState spawn(){
  Vec3d dir=kUp;double r=kDefaultRadius+terrain(dir);
  return {dir*r,0.0,0.0,true};}
static AvatarState step(const AvatarState&s,const MoveInput&in,double dt){
  return tick(s,in,dt,kDefaultRadius,terrain,tangentX(s.position),
              Vec3d{0,0,1});}
static double groundR(const AvatarState&s){
  return kDefaultRadius+terrain(s.position.normalized(kUp));}
int main(){
  ck("cycle",kCycle,580);ck("pr",kPr,588);ck("decisions",kDecisions,8);
  ckd("walk speed",kWalkSpeed,6.0,0);ckd("fly speed",kFlySpeed,14.0,0);
  ckd("jump speed",kJumpSpeed,4.5,0);ckd("gravity",kGravity,9.81,0);
  ckd("radius",kDefaultRadius,64.0,0);
  ckd("fly lift",kFlySpeed*kFlyLiftFactor,8.4,1e-12);
  ck("min px",kLinuxMinPx,36);
  /* D1 wasGrounded table */
  ck("was grounded walk",wasGrounded(true,false),1);
  ck("was grounded fly clears",wasGrounded(true,true),0);
  ck("was airborne",wasGrounded(false,false),0);
  ck("was airborne fly",wasGrounded(false,true),0);
  /* D6 dt/pitch clamps */
  ckd("dt clamp hi",clampDt(1.0),0.1,0);
  ckd("dt clamp lo",clampDt(-1.0),0.0,0);
  ckd("dt passthrough",clampDt(1.0/60),1.0/60,1e-15);
  ckd("dt nan rejected",clampDt(std::numeric_limits<double>::quiet_NaN()),0.0,0);
  ckd("pitch clamp hi",clampPitch(9.0),1.4,0);
  ckd("pitch clamp lo",clampPitch(-9.0),-1.4,0);
  {auto s=spawn();auto t=step(s,MoveInput{0,1,0,0,false,false},0.0);
   ck("dt0 noop grounded",t.grounded,1);
   ckd("dt0 noop pos",t.position.length(),s.position.length(),0);}
  {auto s=spawn();MoveInput in;in.forward=std::numeric_limits<double>::quiet_NaN();
   auto t=step(s,in,1.0/60);
   ck("nan input noop",t.grounded,1);
   ckd("nan input pos finite",t.position.length(),s.position.length(),0);}
  /* D2 grounded snap direct: downhill (pos above new
   * ground) and uphill (pos below) both project. */
  for(double off:{-2.0,-0.5,0.5,2.0}){
    Vec3d dir=Vec3d{0.3,1,0}.normalized(kUp);
    double gr=kDefaultRadius+terrain(dir);
    auto t=radialTick(dir*(gr+off),true,MoveInput{},1.0/60,
                      kDefaultRadius,terrain,0.0,0.0);
    ck("snap grounded",t.grounded,1);
    ckd("snap on surface",t.position.length(),gr,1e-9);
    ckd("snap vel zero",t.radialVelocity,0.0,0);}
  /* D3 jump direct: underground clamp before impulse */
  {Vec3d dir=Vec3d{0.3,1,0}.normalized(kUp);
   double gr=kDefaultRadius+terrain(dir);double dt=1.0/120;
   MoveInput in;in.jump=true;
   auto t=radialTick(dir*(gr-1.0),true,in,dt,kDefaultRadius,terrain,0.0,0.0);
   ck("jump leaves ground",t.grounded,0);
   ckd("jump vel gravity same tick",t.radialVelocity,
       kJumpSpeed-kGravity*dt,1e-12);
   ck("jump above terrain",t.position.length()>gr,1);}
  /* D3 airborne jump: no impulse */
  {auto s=spawn();s.grounded=false;s.position=s.position*1.05;
   s.radialVelocity=-1.0;MoveInput in;in.jump=true;
   auto t=step(s,in,1.0/60);
   ck("airborne jump no impulse",t.radialVelocity<0.0,1);
   ck("airborne jump stays airborne",t.grounded,0);}
  /* D4 fly direct: lift, hover, clamp never grounded */
  {Vec3d dir=kUp;double gr=kDefaultRadius+terrain(dir);
   MoveInput in;in.fly=true;in.jump=true;
   auto t=radialTick(dir*gr,true,in,1.0/60,kDefaultRadius,terrain,0.0,0.0);
   ck("fly not grounded",t.grounded,0);
   ckd("fly lift vel",t.radialVelocity,8.4,1e-12);
   ck("fly rises",t.position.length()>gr,1);
   MoveInput hov;hov.fly=true;
   auto h=radialTick(dir*(gr-1.0),false,hov,1.0/60,kDefaultRadius,terrain,0.0,0.0);
   ck("fly clamp not grounded",h.grounded,0);
   ckd("fly clamp on surface",h.position.length(),gr,1e-9);
   ckd("fly hover vel",h.radialVelocity,0.0,0);}
  /* D5 landing: falling clamps+grounds, rising clamps only */
  {Vec3d dir=kUp;double gr=kDefaultRadius+terrain(dir);
   auto f=radialTick(dir*(gr+0.01),false,MoveInput{},1.0/60,
                     kDefaultRadius,terrain,-3.0,0.0);
   ck("falling lands grounded",f.grounded,1);
   ckd("landing vel zero",f.radialVelocity,0.0,0);
   ckd("landing on surface",f.position.length(),gr,1e-9);
   auto r=radialTick(dir*(gr-0.5),false,MoveInput{},1.0/60,
                     kDefaultRadius,terrain,2.0,0.0);
   ck("rising into slope not grounded",r.grounded,0);
   ck("rising vel kept",r.radialVelocity>0.0,1);
   ck("rising not underground",r.position.length()>=gr-1e-9,1);}
  /* D7 walking 60/120 FPS across slopes */
  for(int fps:{60,120}){
    auto s=spawn();double dt=1.0/fps;
    double prevH=terrain(s.position.normalized(kUp));
    bool up=false,down=false,allG=true,allSurf=true,allVel=true;
    MoveInput in;in.forward=1.0;
    for(int i=0;i<fps*15;++i){s=step(s,in,dt);
      allG=allG&&s.grounded;
      allSurf=allSurf&&std::fabs(s.position.length()-groundR(s))<=1e-9;
      allVel=allVel&&s.radialVelocity==0.0;
      double h=terrain(s.position.normalized(kUp));
      if(h>prevH+1e-4)up=true;
      if(h<prevH-1e-4)down=true;
      prevH=h;}
    ck(fps==60?"walk60 grounded":"walk120 grounded",allG,1);
    ck(fps==60?"walk60 surface":"walk120 surface",allSurf,1);
    ck(fps==60?"walk60 vel0":"walk120 vel0",allVel,1);
    ck(fps==60?"walk60 uphill":"walk120 uphill",up,1);
    ck(fps==60?"walk60 downhill":"walk120 downhill",down,1);}
  /* D7 downhill + uphill jump taps */
  for(int mode=0;mode<2;++mode){
    auto s=spawn();double dt=1.0/120;
    double prevH=terrain(s.position.normalized(kUp));bool found=false;
    MoveInput in;in.forward=1.0;
    for(int i=0;i<120*15&&!found;++i){s=step(s,in,dt);
      double h=terrain(s.position.normalized(kUp));
      if(mode==0?h<prevH-1e-4:h>prevH+1e-4)found=true;
      prevH=h;}
    ck(mode==0?"downhill found":"uphill found",found,1);
    MoveInput j;j.forward=1.0;j.jump=true;
    auto js=step(s,j,dt);
    ck(mode==0?"downhill jump leaves":"uphill jump leaves",js.grounded,0);
    ck(mode==0?"downhill jump vel":"uphill jump vel",js.radialVelocity>0.0,1);
    ck(mode==0?"downhill jump above":"uphill jump above",
       js.position.length()>groundR(js),1);
    bool landed=false;auto cur=js;
    for(int i=0;i<120*3&&!landed;++i){cur=step(cur,in,dt);
      if(cur.grounded)landed=true;}
    ck(mode==0?"downhill jump lands":"uphill jump lands",landed,1);
    ckd(mode==0?"downhill land vel":"uphill land vel",cur.radialVelocity,0.0,0);}
  /* D7 fly-off mid-air */
  {auto s=spawn();double dt=1.0/60;bool neverG=true;
   MoveInput up;up.fly=true;up.jump=true;
   for(int i=0;i<30;++i){s=step(s,up,dt);neverG=neverG&&!s.grounded;}
   ck("fly up never grounded",neverG,1);
   MoveInput hov;hov.fly=true;auto h=step(s,hov,dt);
   ck("hover not grounded",h.grounded,0);
   ckd("hover vel",h.radialVelocity,0.0,0);
   double peak=h.position.length()-groundR(h);
   ck("fly gained altitude",peak>2.0,1);
   auto fall=step(h,MoveInput{},dt);
   ck("flyoff no snap",fall.grounded,0);
   ck("flyoff still high",fall.position.length()-groundR(fall)>1.5,1);
   ck("flyoff gravity",fall.radialVelocity<0.0,1);
   int ticks=1;auto cur=fall;
   while(!cur.grounded&&ticks<60*5){cur=step(cur,MoveInput{},dt);++ticks;}
   ck("flyoff lands",cur.grounded,1);
   ck("flyoff multi tick",ticks>10,1);
   ckd("flyoff land vel",cur.radialVelocity,0.0,0);
   ckd("flyoff land surface",cur.position.length(),groundR(cur),1e-9);}
  /* D7 flying along terrain never grounded/clips */
  {auto s=spawn();double dt=1.0/60;bool neverG=true,neverUnder=true;
   MoveInput in;in.forward=1.0;in.fly=true;
   for(int i=0;i<60*5;++i){s=step(s,in,dt);
     neverG=neverG&&!s.grounded;
     neverUnder=neverUnder&&s.position.length()>=groundR(s)-1e-9;}
   ck("fly along never grounded",neverG,1);
   ck("fly along never underground",neverUnder,1);}
  /* D8 Linux expression */
  cks("grounded key",groundedKey(true),"world_grounded");
  cks("airborne key",groundedKey(false),"world_airborne");
  ck("announce transition",announceTransition(true,false),1);
  ck("announce steady",announceTransition(true,true),0);
  cks("object name",actionObjectName("jump"),"world_move_jump");
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan not ok",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0;ck("abi const rc",lp_c580_terrainsnap_constant(0,&v),LP_OK);
   ck("abi const cycle",v,580);
   ck("abi const bad",lp_c580_terrainsnap_constant(99,&v)!=LP_OK,1);
   ck("abi const null",lp_c580_terrainsnap_constant(0,nullptr)!=LP_OK,1);}
  {const char*s=nullptr;ck("abi str rc",lp_c580_terrainsnap_string(1,&s),LP_OK);
   cks("abi str harness",s?s:"","terrain_snap_harness");}
  for(int k=0;k<4;++k){int32_t o=0;
    ck("abi decision rc",lp_c580_terrainsnap_decision(k,&o),LP_OK);
    ck("abi decision true",o,1);}
  {int32_t o=0;ck("abi plan rc",
     lp_c580_terrainsnap_plan(1,1,1,1,1,1,1,1,1,1,&o),LP_OK);
   ck("abi plan true",o,1);}
  std::printf("terrain_snap: %d ok, %d fail\n",ok,bad);
  return bad?1:0;
}
