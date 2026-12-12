#include "linkpoint_linux/MouselookPitch.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::mlpitch;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
static bool feq(float a,float b){return std::fabs(a-b)<1e-5f;}
static LpCameraRigState rigIn(int32_t mode,float pitch){
 LpCameraRigState s; lp_camera_rig_default_state(&s);
 s.mode=mode; s.pitch=pitch; return s;}
int main(){
 ck("slice files 4",kSliceFiles==4);
 ck("delta commits 10",kDeltaCommits==10);
 ck("delta files 31",kDeltaFiles==31);
 ck("commit len",std::strlen(kAndroidCommit)==40);
 ck("orbit min",feq(kOrbitPitchMin,-0.45f));
 ck("pitch max",feq(kPitchMax,1.42f));
 ck("ml min",feq(kMouselookPitchMin,-1.42f));
 ck("enter limit",feq(kEnterMouselookLimit,1.2f));
 ck("drag yaw scale",feq(kDragYawPerPx,0.006f));
 ck("drag pitch scale",feq(kDragPitchPerPx,0.004f));
 ck("defects 9",kDefectCount==9);
 // D-C504-1 conversion matrix
 ck("orbit->ml negates",feq(convertOnModeChange(Mode::Orbit,Mode::Mouselook,0.32f),-0.32f));
 ck("ml->orbit negates",feq(convertOnModeChange(Mode::Mouselook,Mode::Orbit,-0.32f),0.32f));
 ck("ml->focus negates",feq(convertOnModeChange(Mode::Mouselook,Mode::Focus,-0.32f),0.32f));
 ck("ml->pan negates",feq(convertOnModeChange(Mode::Mouselook,Mode::FreePan,-0.32f),0.32f));
 ck("focus->ml negates",feq(convertOnModeChange(Mode::Focus,Mode::Mouselook,0.32f),-0.32f));
 ck("pan->ml negates",feq(convertOnModeChange(Mode::FreePan,Mode::Mouselook,0.32f),-0.32f));
 ck("orbit->focus keeps",feq(convertOnModeChange(Mode::Orbit,Mode::Focus,0.32f),0.32f));
 ck("focus->pan keeps",feq(convertOnModeChange(Mode::Focus,Mode::FreePan,0.32f),0.32f));
 ck("pan->orbit keeps",feq(convertOnModeChange(Mode::FreePan,Mode::Orbit,-0.2f),-0.2f));
 ck("same ml no-op",feq(convertOnModeChange(Mode::Mouselook,Mode::Mouselook,-0.32f),-0.32f));
 ck("same orbit no-op",feq(convertOnModeChange(Mode::Orbit,Mode::Orbit,0.32f),0.32f));
 ck("enter clamp -1.2",feq(convertOnModeChange(Mode::Orbit,Mode::Mouselook,1.4f),-1.2f));
 ck("enter clamp +1.2",feq(convertOnModeChange(Mode::Orbit,Mode::Mouselook,-1.4f),1.2f));
 ck("leave clamp -0.45",feq(convertOnModeChange(Mode::Mouselook,Mode::Orbit,0.9f),-0.45f));
 ck("leave clamp 1.42",feq(convertOnModeChange(Mode::Mouselook,Mode::Orbit,-1.42f),1.42f));
 ck("roundtrip inside overlap",feq(convertOnModeChange(Mode::Mouselook,Mode::Orbit,convertOnModeChange(Mode::Orbit,Mode::Mouselook,0.32f)),0.32f));
 ck("roundtrip lossy high (defect2)",feq(convertOnModeChange(Mode::Mouselook,Mode::Orbit,convertOnModeChange(Mode::Orbit,Mode::Mouselook,1.4f)),1.2f));
 // look direction preserved across boundary (Android vectors)
 ck("orbit 0.32 looks down",lookDirectionZ(Mode::Orbit,0.32f)<0);
 ck("ml -0.32 looks down",lookDirectionZ(Mode::Mouselook,-0.32f)<0);
 ck("ml 0.32 looks up",lookDirectionZ(Mode::Mouselook,0.32f)>0);
 ck("focus 0.32 looks down",lookDirectionZ(Mode::Focus,0.32f)<0);
 ck("pan -0.32 looks up",lookDirectionZ(Mode::FreePan,-0.32f)>0);
 // D-C504-2 orbit normalized in all modes
 for(int m=0;m<4;m++){
   float before=lookDirectionZ((Mode)m,0.0f);
   float after=lookDirectionZ((Mode)m,orbitPitch((Mode)m,0.0f,0.2f));
   ck("orbit +0.2 tilts look up all modes",after>before);}
 ck("orbit orbit-mode subtracts",feq(orbitPitch(Mode::Orbit,0.2f,0.1f),0.1f));
 ck("orbit ml adds",feq(orbitPitch(Mode::Mouselook,0.2f,0.1f),0.3f));
 ck("orbit focus subtracts",feq(orbitPitch(Mode::Focus,0.2f,0.1f),0.1f));
 ck("orbit pan subtracts",feq(orbitPitch(Mode::FreePan,0.2f,0.1f),0.1f));
 ck("orbit floor orbit -0.45",feq(orbitPitch(Mode::Orbit,0.2f,5.0f),-0.45f));
 ck("orbit ceil orbit 1.42",feq(orbitPitch(Mode::Orbit,0.2f,-5.0f),1.42f));
 ck("orbit floor ml -1.42",feq(orbitPitch(Mode::Mouselook,-1.2f,-5.0f),-1.42f));
 ck("orbit ceil ml 1.42",feq(orbitPitch(Mode::Mouselook,1.2f,5.0f),1.42f));
 ck("orbit exceeds entry bound (defect3)",orbitPitch(Mode::Mouselook,1.2f,0.2f)>1.2f);
 // D-C504-3 drag uniform
 ck("drag dy-60 delta +0.24",feq(dragPitchDelta(-60.0f),0.24f));
 ck("drag dy+60 delta -0.24",feq(dragPitchDelta(60.0f),-0.24f));
 ck("drag dx-60 yaw +0.36",feq(dragYawDelta(-60.0f),0.36f));
 for(int m=0;m<3;m++){int mode=m==2?1:m; // orbit,focus,ml
   float before=lookDirectionZ((Mode)mode,0.0f);
   float after=lookDirectionZ((Mode)mode,dragOrbitPitch((Mode)mode,0.0f,-60.0f));
   ck("drag up tilts look up",after>before);}
 // D-C504-4 capture
 ck("capture ml negates",feq(captureOrbitPitch(Mode::Mouselook,-0.35f),0.35f));
 ck("capture orbit keeps",feq(captureOrbitPitch(Mode::Orbit,0.35f),0.35f));
 ck("capture focus keeps",feq(captureOrbitPitch(Mode::Focus,0.35f),0.35f));
 ck("capture clamp high",feq(captureOrbitPitch(Mode::Mouselook,-1.42f),1.42f));
 ck("capture clamp low",feq(captureOrbitPitch(Mode::Mouselook,0.9f),-0.45f));
 ck("capture ml coupled",!captureDecouples(Mode::Mouselook));
 ck("capture orbit coupled",!captureDecouples(Mode::Orbit));
 ck("capture focus decouples",captureDecouples(Mode::Focus));
 ck("capture pan decouples",captureDecouples(Mode::FreePan));
 // D-C504-5/6 raw + sit force
 ck("raw restore ml pitch kept",feq(rawRestorePitch(-0.38f),-0.38f));
 ck("raw restore unclamped kept",feq(rawRestorePitch(2.5f),2.5f));
 ck("sit force from orbit",feq(forceMouselookPitch(Mode::Orbit,0.32f),-0.32f));
 ck("sit force idempotent",feq(forceMouselookPitch(Mode::Mouselook,-0.32f),-0.32f));
 ck("sit force clamp already ml",feq(forceMouselookPitch(Mode::Mouselook,1.42f),1.2f));
 ck("sit force clamp entering",feq(forceMouselookPitch(Mode::Orbit,-1.42f),1.2f));
 // defect 1 sanitization (Linux, not copied)
 ck("nan pitch sanitized",feq(convertOnModeChange(Mode::Orbit,Mode::Mouselook,NAN),0.0f));
 ck("inf delta sanitized",feq(orbitPitch(Mode::Orbit,0.2f,INFINITY),0.2f));
 ck("nan raw sanitized",feq(rawRestorePitch(NAN),0.0f));
 // C415 stub integration: transitions convert exactly once
 {auto s=rigIn(LP_CAMERA_RIG_ORBIT,0.32f);LpCameraRigState o;
  lp_camera_rig_toggle_mouselook(&s,&o);
  ck("stub toggle enter mode",o.mode==LP_CAMERA_RIG_MOUSELOOK);
  ck("stub toggle enter pitch -0.32",feq(o.pitch,-0.32f));
  lp_camera_rig_toggle_mouselook(&o,&o);
  ck("stub toggle exit pitch 0.32",feq(o.pitch,0.32f));}
 {auto s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.32f);LpCameraRigState o;
  lp_camera_rig_pan(&s,0.5f,0.0f,&o);
  ck("stub pan from ml mode",o.mode==LP_CAMERA_RIG_FREE_PAN);
  ck("stub pan from ml pitch 0.32",feq(o.pitch,0.32f));}
 {auto s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.32f);LpCameraRigState o;
  lp_camera_rig_enter_camera_only_orbit(&s,&o);
  ck("stub focus from ml pitch 0.32",feq(o.pitch,0.32f));
  s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.32f);
  lp_camera_rig_enter_movement_follow(&s,0.4f,&o);
  ck("stub follow from ml pitch 0.32",feq(o.pitch,0.32f));
  s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.32f);
  lp_camera_rig_enter_camera_only_pan(&s,&o);
  ck("stub pan-enter from ml pitch 0.32",feq(o.pitch,0.32f));}
 {auto s=rigIn(LP_CAMERA_RIG_ORBIT,0.32f);s.distance=1.3f;LpCameraRigState o;
  lp_camera_rig_zoom(&s,-0.5f,&o);
  ck("stub zoom-in ml pitch -0.32",o.mode==LP_CAMERA_RIG_MOUSELOOK&&feq(o.pitch,-0.32f));
  lp_camera_rig_zoom(&o,0.5f,&o);
  ck("stub zoom-out orbit pitch 0.32",o.mode==LP_CAMERA_RIG_ORBIT&&feq(o.pitch,0.32f));}
 {auto s=rigIn(LP_CAMERA_RIG_FREE_PAN,0.32f);LpCameraRigState o;
  lp_camera_rig_cycle_mode(&s,1,0.0f,&o);
  ck("stub cycle pan->ml pitch -0.32",o.mode==LP_CAMERA_RIG_MOUSELOOK&&feq(o.pitch,-0.32f));
  lp_camera_rig_cycle_mode(&o,1,0.0f,&o);
  ck("stub cycle ml->orbit pitch 0.32",o.mode==LP_CAMERA_RIG_ORBIT&&feq(o.pitch,0.32f));}
 {auto s=rigIn(LP_CAMERA_RIG_ORBIT,0.0f);LpCameraRigState o;
  lp_camera_rig_orbit(&s,0.0f,0.2f,&o);
  ck("stub orbit orbit-mode -0.2",feq(o.pitch,-0.2f));
  s=rigIn(LP_CAMERA_RIG_MOUSELOOK,0.0f);
  lp_camera_rig_orbit(&s,0.0f,0.2f,&o);
  ck("stub orbit ml +0.2",feq(o.pitch,0.2f));
  s=rigIn(LP_CAMERA_RIG_ORBIT,0.0f);
  lp_camera_rig_handle_drag(&s,0.0f,-60.0f,&o);
  ck("stub drag up orbit pitch -0.24",feq(o.pitch,-0.24f));
  s=rigIn(LP_CAMERA_RIG_MOUSELOOK,0.0f);
  lp_camera_rig_handle_drag(&s,0.0f,-60.0f,&o);
  ck("stub drag up ml pitch +0.24",feq(o.pitch,0.24f));}
 {auto s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.35f);s.yaw=0.5f;
  LpCameraSnapAngle a;lp_camera_rig_capture_custom_angle(&s,0.5f,&a);
  ck("stub capture ml pitch 0.35",feq(a.pitch_rad,0.35f));
  ck("stub capture ml coupled",a.decouples_avatar==0);
  LpCameraRigState o;auto d=rigIn(LP_CAMERA_RIG_ORBIT,0.0f);
  lp_camera_rig_snap_to_custom_angle(&d,&a,0.5f,&o);
  ck("stub snap restores orbit 0.35",o.mode==LP_CAMERA_RIG_ORBIT&&feq(o.pitch,0.35f));}
 {auto s=rigIn(LP_CAMERA_RIG_MOUSELOOK,-0.32f);LpCameraRigState o;
  lp_camera_rig_snap_to_preset(&s,LP_CAMERA_SNAP_BEHIND,0.0f,&o);
  ck("stub snap preset raw pitch",feq(o.pitch,0.32f));}
 // C504 ABI
 {int64_t v=0;ck("abi const files",lp_c504_mlpitch_constant(0,&v)==LP_OK&&v==4);
  ck("abi const defects",lp_c504_mlpitch_constant(1,&v)==LP_OK&&v==9);
  ck("abi const delta",lp_c504_mlpitch_constant(2,&v)==LP_OK&&v==31);
  ck("abi const bad",lp_c504_mlpitch_constant(99,&v)==LP_INVALID_ARGUMENT);
  ck("abi const null",lp_c504_mlpitch_constant(0,nullptr)==LP_INVALID_ARGUMENT);}
 {const char*s=nullptr;ck("abi str",lp_c504_mlpitch_string(1,&s)==LP_OK&&std::strcmp(s,"mouselook_pitch_harness")==0);
  ck("abi str bad",lp_c504_mlpitch_string(9,&s)==LP_INVALID_ARGUMENT);}
 {int32_t out=0;ck("abi decision convert",lp_c504_mlpitch_decision(0,1,320,0,&out)==LP_OK&&out==-320);
  ck("abi decision leave ml",lp_c504_mlpitch_decision(1,0,-320,0,&out)==LP_OK&&out==320);
  ck("abi decision orbit-focus keeps",lp_c504_mlpitch_decision(0,2,320,0,&out)==LP_OK&&out==320);
  ck("abi decision bad",lp_c504_mlpitch_decision(9,0,0,0,&out)==LP_INVALID_ARGUMENT);}
 {int32_t out=0;ck("abi plan ok",lp_c504_mlpitch_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK&&out==1);
  ck("abi plan missing",lp_c504_mlpitch_plan(1,1,1,1,1,1,1,1,1,0,&out)==LP_OK&&out==0);}
 ck("planOk all",planOk(true,true,true,true,true,true,true,true,true,true));
 ck("planOk missing",!planOk(true,true,true,true,true,true,true,true,true,false));
 printf("mouselook_pitch_harness: %s\n",fails?"FAIL":"PASS");
 return fails?1:0;
}
