#pragma once
/* SnapshotPreview — mirror cycle 492 (Linux): Android
 * PR #301 snapshot preview sheet + J2K Photo Album
 * upload (merge f1e2af0f2b6736062b53c935f2b5ca667f671090,
 * head 486311da, base 164de5e8, 11 files +1791/-99).
 * Exact via PAT gh.py: SnapshotCapture geometry/J2K/save,
 * SnapshotPreviewSheet state, ViewerSession
 * requestSnapshotUploadQuote, strings, both test files.
 * Qt-free contract; Qt6 wiring PENDING (labelled) — no
 * snapshot dialog surface exists in src/ yet.
 * Linux params (TRANSLATE, never copy touch sheet):
 * non-modal QDialog/QDockWidget beside the viewport,
 * mouse+keyboard (Tab order, Enter=primary, Esc=close
 * unless Uploading, Ctrl+S save), QComboBox presets,
 * QLineEdit maxLength, QCheckBox hide-HUD, AT-SPI
 * names, XDG Pictures dir, worker-thread encode.
 * Never invent protocol behaviour. */
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::snap {
inline constexpr int kPrFiles=11,kPrAdditions=1791;
inline constexpr int kPrDeletions=99,kPrCommits=18;
inline constexpr int kMaxName=63,kMaxDescription=127;
inline constexpr int kPhotoAlbumType=15; /* typeDefault */
inline constexpr int kAssetTypeCode=0,kInvTypeCode=15;
inline constexpr int kNextOwnerMask=581632;
inline constexpr int kSlMaxDimension=1024,kMinMaxDim=4;
inline constexpr int kJpegQuality=95,kComponents=3;
inline constexpr int kNewStrings=25,kRemovedStrings=2;
inline constexpr double kAspectEpsilon=1e-3;
inline const char* kAssetType="texture";
inline const char* kInventoryType="snapshot";
inline const char* kDefaultDescription=
  "Snapshot from Linkpoint";
inline const char* kDestinationLabel="Photo Album";
inline const char* kJ2kFileName="snapshot.j2c";
/* D-C492-1 catalogue: 4 resolutions, 2 local formats,
 * 2 framing modes (Android enums exact). */
enum class Resolution{Native,Hd1080p,Square1080,HiRes2k};
struct ResInfo{const char*label;int w,h;};
inline ResInfo resInfo(Resolution r){
  switch(r){
    case Resolution::Native:return{"Screen",0,0};
    case Resolution::Hd1080p:return{"1080p",1920,1080};
    case Resolution::Square1080:
      return{"1:1 Square",1080,1080};
    case Resolution::HiRes2k:
      return{"Hi-Res 2K",2048,2048};}
  return{"Screen",0,0};}
inline constexpr int kResolutionCount=4;
enum class Format{Jpeg,Png};
struct FmtInfo{const char*label,*mime,*ext;};
inline FmtInfo fmtInfo(Format f){
  return f==Format::Jpeg
    ?FmtInfo{"JPEG","image/jpeg","jpg"}
    :FmtInfo{"PNG","image/png","png"};}
enum class Framing{Crop,Fit};
inline const char* framingLabel(Framing f){
  return f==Framing::Crop?"Crop":"Fit";}
/* D-C492-2 geometry (pure, Android formulas exact).
 * computeTargetDimensions: Native/non-positive preset
 * keeps source (each axis coerced >=1). */
struct Dims{int w,h;};
inline Dims targetDimensions(int sw,int sh,Resolution r){
  int w=std::max(sw,1),h=std::max(sh,1);
  ResInfo i=resInfo(r);
  if(r==Resolution::Native||i.w<=0||i.h<=0)return{w,h};
  return{i.w,i.h};}
struct Rect{int left,top,w,h;};
/* Largest centred crop matching target aspect; nullopt
 * where Android require() throws (non-positive dims). */
inline std::optional<Rect> centerCrop(
    int sw,int sh,int tw,int th){
  if(sw<=0||sh<=0||tw<=0||th<=0)return std::nullopt;
  double sr=(double)sw/sh,tr=(double)tw/th;
  if(std::abs(sr-tr)<=kAspectEpsilon)
    return Rect{0,0,sw,sh};
  if(sr>tr){
    int cw=std::clamp((int)std::lround(sh*tr),1,sw);
    return Rect{std::max((sw-cw)/2,0),0,cw,sh};}
  int ch=std::clamp((int)std::lround(sw/tr),1,sh);
  return Rect{0,std::max((sh-ch)/2,0),sw,ch};}
/* Centred fit placement; bars are BLACK on Android
 * (canvas.drawColor(Color.BLACK)) and baked in. */
inline std::optional<Rect> fitPlacement(
    int sw,int sh,int tw,int th){
  if(sw<=0||sh<=0||tw<=0||th<=0)return std::nullopt;
  double sr=(double)sw/sh,tr=(double)tw/th;
  int fw,fh;
  if(sr>tr){fw=tw;
    fh=std::clamp((int)std::lround(tw/sr),1,th);}
  else{fh=th;
    fw=std::clamp((int)std::lround(th*sr),1,tw);}
  return Rect{std::max((tw-fw)/2,0),
              std::max((th-fh)/2,0),fw,fh};}
/* Frame plan: identity when target invalid or already
 * exact (caller must NOT free result==source); else
 * crop-then-scale or scale-then-letterbox, freeing
 * only intermediates it allocated. */
struct FramePlan{bool identity,freeIntermediate,
  blackBars;Rect rect;Dims out;};
inline FramePlan framePlan(int sw,int sh,int tw,int th,
                           Framing f){
  if(tw<=0||th<=0||(tw==sw&&th==sh))
    return{true,false,false,{0,0,sw,sh},{sw,sh}};
  if(f==Framing::Crop){
    auto c=centerCrop(sw,sh,tw,th);
    Rect r=c?*c:Rect{0,0,sw,sh};
    bool full=r.left==0&&r.top==0&&r.w==sw&&r.h==sh;
    return{false,!full&&(r.w!=tw||r.h!=th),false,r,
           {tw,th}};}
  auto p=fitPlacement(sw,sh,tw,th);
  Rect r=p?*p:Rect{0,0,tw,th};
  return{false,!(sw==r.w&&sh==r.h),true,r,{tw,th}};}
/* D-C492-3 J2K upload dimensions: clamp maxDimension
 * to [4,1024], proportional pre-scale (round, clamp
 * [1,max]) BEFORE power-of-two snap so wide/tall
 * presets keep aspect, then nearest POT per axis
 * (J2kEncoder resizeToPowerOfTwo; Android vectors:
 * 1024x576->1024x512, 461x1024->512x1024). */
inline int clampMaxDim(int m){
  return std::clamp(m,kMinMaxDim,kSlMaxDimension);}
inline int nearestPot(int v,int maxDim){
  if(v<=kMinMaxDim)return kMinMaxDim;
  int lo=kMinMaxDim;
  while(lo*2<=v&&lo*2<=maxDim)lo*=2;
  int hi=std::min(lo*2,maxDim);
  return (v-lo<hi-v)?lo:hi;}
inline Dims j2kDimensions(int sw,int sh,Resolution r,
                          int maxDim=kSlMaxDimension){
  Dims t=targetDimensions(sw,sh,r);
  int m=clampMaxDim(maxDim);
  int longest=std::max(t.w,t.h),w=t.w,h=t.h;
  if(longest>m){double s=(double)m/longest;
    w=std::clamp((int)std::lround(t.w*s),1,m);
    h=std::clamp((int)std::lround(t.h*s),1,m);}
  return{nearestPot(w,m),nearestPot(h,m)};}
inline bool isPot(int v){return v>0&&(v&(v-1))==0;}
/* Encode plan/errors: ARGB->RGB (alpha dropped),
 * 3 components, snapshot.j2c, POT resize, off the
 * UI thread. Codestream must start SOC FF4F + SIZ
 * FF51 — never JPEG FFD8, never PNG 89504E47. */
enum class EncodeError{None,BadDimensions,
  PixelsTooSmall,Recycled,EncoderProducedNothing};
inline EncodeError encodeCheck(int w,int h,
    std::size_t pixelCount,bool recycled,
    bool encoderProduced){
  if(recycled)return EncodeError::Recycled;
  if(w<=0||h<=0)return EncodeError::BadDimensions;
  if(pixelCount<(std::size_t)w*(std::size_t)h)
    return EncodeError::PixelsTooSmall;
  if(!encoderProduced)
    return EncodeError::EncoderProducedNothing;
  return EncodeError::None;}
inline bool isJ2cCodestream(const uint8_t*b,
                            std::size_t n){
  return n>=4&&b[0]==0xFF&&b[1]==0x4F&&
         b[2]==0xFF&&b[3]==0x51;}
inline bool looksJpeg(const uint8_t*b,std::size_t n){
  return n>=2&&b[0]==0xFF&&b[1]==0xD8;}
inline bool looksPng(const uint8_t*b,std::size_t n){
  return n>=4&&b[0]==0x89&&b[1]==0x50&&
         b[2]==0x4E&&b[3]==0x47;}
inline void argbToRgb(uint32_t px,uint8_t out[3]){
  out[0]=(uint8_t)((px>>16)&0xFF);
  out[1]=(uint8_t)((px>>8)&0xFF);
  out[2]=(uint8_t)(px&0xFF);}
/* D-C492-4 local save + naming. Save is FULL preset
 * resolution (not J2K-clamped), quality 95, caller
 * bitmap never freed; nullopt on recycled/empty.
 * Linux destination: XDG Pictures/Linkpoint. */
inline bool saveAllowed(bool recycled,int w,int h){
  return !recycled&&w>0&&h>0;}
inline std::string sanitizeName(const std::string&raw){
  return raw.substr(0,kMaxName);}
inline std::string sanitizeDescription(
    const std::string&raw){
  return raw.substr(0,kMaxDescription);}
inline std::string trim(const std::string&s){
  std::size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a]))a++;
  while(b>a&&std::isspace((unsigned char)s[b-1]))b--;
  return s.substr(a,b-a);}
/* Quote-path cleaning: trim, truncate, blank name
 * falls back to the timestamped default. */
inline std::string cleanQuoteName(
    const std::string&raw,const std::string&fallback){
  std::string c=sanitizeName(trim(raw));
  return c.empty()?fallback:c;}
inline std::string cleanQuoteDescription(
    const std::string&raw){
  return sanitizeDescription(trim(raw));}
/* defaultSnapshotName shape (caller formats local
 * time yyyyMMdd_HHmmss): "Linkpoint Snapshot ...". */
inline bool defaultNameShape(const std::string&s){
  const std::string p="Linkpoint Snapshot ";
  if(s.rfind(p,0)!=0||s.size()!=p.size()+15)
    return false;
  for(std::size_t i=p.size();i<s.size();i++){
    if(i==p.size()+8){if(s[i]!='_')return false;}
    else if(!std::isdigit((unsigned char)s[i]))
      return false;}
  return true;}
/* sanitizeFileNamePrefix exact: disallowed runs->_,
 * whitespace runs->_ (already _), trim _/. ends,
 * take 63, blank -> Linkpoint_<timestamp>. */
inline std::string sanitizeFilePrefix(
    const std::string&raw,const std::string&stamp){
  std::string t=trim(raw),o;
  for(char c:t){
    bool ok=std::isalnum((unsigned char)c)||
      c=='.'||c=='_'||c=='-'||c==' ';
    o+=ok?c:'_';}
  std::string o2;bool inWs=false;
  for(char c:o){
    if(c==' '){if(!inWs)o2+='_';inWs=true;}
    else{o2+=c;inWs=false;}}
  std::size_t a=0,b=o2.size();
  while(a<b&&(o2[a]=='_'||o2[a]=='.'))a++;
  while(b>a&&(o2[b-1]=='_'||o2[b-1]=='.'))b--;
  std::string r=o2.substr(a,b-a).substr(0,kMaxName);
  return r.empty()?"Linkpoint_"+stamp:r;}
/* D-C492-5 two-step quote/confirm. Step 1 NEVER
 * charges: quote only (asset texture, inventory
 * snapshot, codes 0/15, folder typeDefault 15 =
 * Photo Album, nextOwnerMask 581632). Step 2 is an
 * explicit second action sending the J2C bytes
 * once. Failure/cancel never confirm. */
enum class UploadState{Idle,EncodingAndQuoting,
  Quoted,Uploading,Uploaded,Failed};
inline bool isBusy(UploadState s){
  return s==UploadState::EncodingAndQuoting||
         s==UploadState::Uploading;}
inline bool canDismiss(UploadState s){
  return s!=UploadState::Uploading;}
/* Edit/retake/framing/resolution invalidate ONLY
 * Quoted/EncodingAndQuoting/Failed -> Idle. */
inline UploadState invalidateQuote(UploadState s){
  return (s==UploadState::Quoted||
          s==UploadState::EncodingAndQuoting||
          s==UploadState::Failed)
    ?UploadState::Idle:s;}
struct Quote{int uploadPrice=0;bool hasFolder=false;};
struct Flow{
  UploadState state=UploadState::Idle;
  Quote quote;int confirmCalls=0;bool charged=false;
  std::string failure;
  /* Step 1: encode + quote. ok=false -> Failed. */
  UploadState requestQuote(bool ok,int price,
      const std::string&err=""){
    state=UploadState::EncodingAndQuoting;
    if(!ok){state=UploadState::Failed;
      failure=err.empty()?"Unknown error":err;
      return state;}
    quote={price,true};
    state=UploadState::Quoted;return state;}
  /* Step 2: only from Quoted, exactly once. */
  UploadState confirm(bool ok,
      const std::string&err=""){
    if(state!=UploadState::Quoted)return state;
    state=UploadState::Uploading;confirmCalls++;
    if(!ok){state=UploadState::Failed;
      failure=err.empty()?"Unknown error":err;
      return state;}
    charged=true;state=UploadState::Uploaded;
    return state;}
  void edit(){state=invalidateQuote(state);}};
/* Fee/confirm labels: pending before quote, quoted
 * L$n, free when price<=0, paid after upload. */
enum class FeeLabel{Pending,Quoted,Free,Paid};
inline FeeLabel feeLabel(UploadState s,int price){
  if(s==UploadState::Uploaded)return FeeLabel::Paid;
  if(s==UploadState::Quoted)
    return price>0?FeeLabel::Quoted:FeeLabel::Free;
  return FeeLabel::Pending;}
/* D-C492-6 gating + desktop translation plan.
 * Upload needs CONNECTED + non-blank
 * NewFileAgentInventory cap; notices distinguish
 * disconnected vs region-unavailable. Hide-HUD:
 * selectHud(null) during capture/retake, restore
 * immediately after. Overlay closes on zen mode,
 * DISCONNECTED, LOGGING_OUT; Back/Esc closes. */
enum class Notice{None,Disconnected,Region};
inline Notice uploadNotice(bool connected,
                           bool capPresent){
  if(!connected)return Notice::Disconnected;
  if(!capPresent)return Notice::Region;
  return Notice::None;}
inline bool uploadEnabled(bool connected,
    bool capPresent,bool validBitmap,bool retaking,
    UploadState s){
  return connected&&capPresent&&validBitmap&&
         !retaking&&!isBusy(s);}
inline bool saveEnabled(bool validBitmap,bool retaking,
                        bool saving,UploadState s){
  return validBitmap&&!retaking&&!saving&&
         s!=UploadState::Uploading;}
struct QtPlan{bool dialog,dockable,keyboard,atSpi,
  xdgPictures,workerEncode,hideHudRestore;};
inline bool planOk(bool a,bool b,bool c,bool d,
                   bool e,bool f,bool g){
  QtPlan p{a,b,c,d,e,f,g};
  return p.dialog&&p.dockable&&p.keyboard&&p.atSpi&&
         p.xdgPictures&&p.workerEncode&&
         p.hideHudRestore;}
/* Defects NOT copied (recorded): (a) Android take()
 * truncates UTF-16 units, can split a surrogate —
 * Linux truncates codepoints; (b) sheet truncates
 * untrimmed while quote path trims first; (c)
 * invalidate during EncodingAndQuoting does not
 * cancel the coroutine, a stale quote can land —
 * Linux uses a generation token; (d) price<=0
 * (incl. negative) reads Free; (e) FIT black bars
 * baked into upload; (f) POT snap distorts aspect
 * (576->512); (g) no quote expiry; (h) default
 * name uses local time, no zone marker. */
inline constexpr int kDefectCount=8;
} // namespace linkpoint::snap
