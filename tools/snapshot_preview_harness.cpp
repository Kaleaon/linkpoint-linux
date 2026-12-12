/* snapshot_preview_harness — cycle 492 PR #301. */
#include "linkpoint_base.h"
#include "linkpoint_linux/SnapshotPreview.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::snap;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++; if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void cks(const char*n,const std::string&got,
                const char*want){
  ck(n,got==want?1:0,1);}
int main(){
  ck("pr files",kPrFiles,11);ck("pr add",kPrAdditions,1791);
  ck("pr del",kPrDeletions,99);ck("pr commits",kPrCommits,18);
  ck("max name",kMaxName,63);
  ck("max desc",kMaxDescription,127);
  ck("photo album",kPhotoAlbumType,15);
  ck("asset code",kAssetTypeCode,0);
  ck("inv code",kInvTypeCode,15);
  ck("next owner",kNextOwnerMask,581632);
  ck("max dim",kSlMaxDimension,1024);
  ck("jpeg q",kJpegQuality,95);
  ck("components",kComponents,3);
  ck("new strings",kNewStrings,25);
  ck("removed strings",kRemovedStrings,2);
  ck("defects",kDefectCount,8);
  ck("asset type",std::strcmp(kAssetType,"texture"),0);
  ck("inv type",std::strcmp(kInventoryType,"snapshot"),0);
  ck("dest",std::strcmp(kDestinationLabel,"Photo Album"),0);
  /* catalogue */
  ck("res count",kResolutionCount,4);
  ck("native w",resInfo(Resolution::Native).w,0);
  ck("hd w",resInfo(Resolution::Hd1080p).w,1920);
  ck("hd h",resInfo(Resolution::Hd1080p).h,1080);
  ck("sq w",resInfo(Resolution::Square1080).w,1080);
  ck("2k w",resInfo(Resolution::HiRes2k).w,2048);
  cks("screen label",resInfo(Resolution::Native).label,"Screen");
  cks("hd label",resInfo(Resolution::Hd1080p).label,"1080p");
  cks("sq label",resInfo(Resolution::Square1080).label,"1:1 Square");
  cks("2k label",resInfo(Resolution::HiRes2k).label,"Hi-Res 2K");
  cks("jpeg mime",fmtInfo(Format::Jpeg).mime,"image/jpeg");
  cks("png ext",fmtInfo(Format::Png).ext,"png");
  cks("crop label",framingLabel(Framing::Crop),"Crop");
  cks("fit label",framingLabel(Framing::Fit),"Fit");
  /* target dimensions */
  auto d=targetDimensions(800,600,Resolution::Native);
  ck("native keeps w",d.w,800);ck("native keeps h",d.h,600);
  d=targetDimensions(800,600,Resolution::Hd1080p);
  ck("hd target w",d.w,1920);ck("hd target h",d.h,1080);
  d=targetDimensions(0,-5,Resolution::Native);
  ck("coerce w",d.w,1);ck("coerce h",d.h,1);
  /* center crop: Android vectors exact */
  auto c=centerCrop(1920,1080,1080,1080);
  ck("crop sq left",c->left,420);ck("crop sq top",c->top,0);
  ck("crop sq w",c->w,1080);ck("crop sq h",c->h,1080);
  c=centerCrop(1080,2400,1920,1080);
  ck("crop hd left",c->left,0);ck("crop hd w",c->w,1080);
  ck("crop hd h",c->h,608);
  ck("crop hd top",c->top,(2400-608)/2);
  c=centerCrop(2400,1080,2048,2048);
  ck("crop 2k left",c->left,660);ck("crop 2k w",c->w,1080);
  c=centerCrop(1920,1080,1920,1080);
  ck("crop same left",c->left,0);ck("crop same w",c->w,1920);
  ck("crop bad src",centerCrop(0,10,10,10).has_value()?1:0,0);
  ck("crop bad tgt",centerCrop(10,10,0,10).has_value()?1:0,0);
  /* fit placement: Android vector exact */
  auto f=fitPlacement(1080,2400,1920,1080);
  ck("fit w",f->w,486);ck("fit h",f->h,1080);
  ck("fit left",f->left,(1920-486)/2);ck("fit top",f->top,0);
  f=fitPlacement(1920,1080,1080,1080);
  ck("fit wide w",f->w,1080);ck("fit wide h",f->h,608);
  ck("fit wide top",f->top,(1080-608)/2);
  ck("fit bad",fitPlacement(-1,10,10,10).has_value()?1:0,0);
  /* frame plan ownership */
  auto p=framePlan(800,600,800,600,Framing::Crop);
  ck("frame identity",p.identity?1:0,1);
  ck("frame identity no free",p.freeIntermediate?1:0,0);
  p=framePlan(800,600,0,0,Framing::Fit);
  ck("frame invalid identity",p.identity?1:0,1);
  p=framePlan(1920,1080,1080,1080,Framing::Crop);
  ck("frame crop out",p.out.w,1080);
  ck("frame crop exact no free",p.freeIntermediate?1:0,0);
  p=framePlan(1920,1080,1080,608,Framing::Crop);
  ck("frame crop frees intermediate",p.freeIntermediate?1:0,1);
  ck("frame crop no bars",p.blackBars?1:0,0);
  p=framePlan(1080,2400,1920,1080,Framing::Fit);
  ck("frame fit bars",p.blackBars?1:0,1);
  ck("frame fit rect w",p.rect.w,486);
  /* J2K dimensions: Android vectors exact */
  d=j2kDimensions(1920,1080,Resolution::Hd1080p);
  ck("j2k hd w",d.w,1024);ck("j2k hd h",d.h,512);
  d=j2kDimensions(1920,1080,Resolution::Square1080);
  ck("j2k sq w",d.w,1024);ck("j2k sq h",d.h,1024);
  d=j2kDimensions(1920,1080,Resolution::HiRes2k);
  ck("j2k 2k w",d.w,1024);ck("j2k 2k h",d.h,1024);
  d=j2kDimensions(1080,2400,Resolution::Native);
  ck("j2k native w",d.w,512);ck("j2k native h",d.h,1024);
  d=j2kDimensions(30,20,Resolution::Native);
  ck("j2k small pot w",isPot(d.w)?1:0,1);
  ck("j2k small pot h",isPot(d.h)?1:0,1);
  ck("clamp max lo",clampMaxDim(1),4);
  ck("clamp max hi",clampMaxDim(4096),1024);
  ck("clamp max mid",clampMaxDim(512),512);
  ck("pot 576",nearestPot(576,1024),512);
  ck("pot 461",nearestPot(461,1024),512);
  ck("pot floor",nearestPot(1,1024),4);
  ck("pot exact",nearestPot(256,1024),256);
  /* encode checks + codestream markers */
  ck("enc ok",(int)encodeCheck(16,16,256,false,true),
     (int)EncodeError::None);
  ck("enc recycled",(int)encodeCheck(16,16,256,true,true),
     (int)EncodeError::Recycled);
  ck("enc bad dims",(int)encodeCheck(0,16,0,false,true),
     (int)EncodeError::BadDimensions);
  ck("enc pixels",(int)encodeCheck(16,16,100,false,true),
     (int)EncodeError::PixelsTooSmall);
  ck("enc nothing",(int)encodeCheck(16,16,256,false,false),
     (int)EncodeError::EncoderProducedNothing);
  const uint8_t j2c[6]={0xFF,0x4F,0xFF,0x51,0x00,0x2F};
  ck("j2c soc siz",isJ2cCodestream(j2c,6)?1:0,1);
  ck("j2c not jpeg",looksJpeg(j2c,6)?1:0,0);
  ck("j2c not png",looksPng(j2c,6)?1:0,0);
  const uint8_t jpg[2]={0xFF,0xD8};
  ck("jpeg detected",looksJpeg(jpg,2)?1:0,1);
  ck("jpeg not j2c",isJ2cCodestream(jpg,2)?1:0,0);
  const uint8_t png[4]={0x89,0x50,0x4E,0x47};
  ck("png detected",looksPng(png,4)?1:0,1);
  uint8_t rgb[3];argbToRgb(0xFF336699u,rgb);
  ck("rgb r",rgb[0],0x33);ck("rgb g",rgb[1],0x66);
  ck("rgb b",rgb[2],0x99);
  argbToRgb(0x00112233u,rgb);
  ck("rgb alpha dropped",rgb[0],0x11);
  /* naming / save */
  ck("save ok",saveAllowed(false,100,100)?1:0,1);
  ck("save recycled",saveAllowed(true,100,100)?1:0,0);
  ck("save empty",saveAllowed(false,0,100)?1:0,0);
  ck("name trunc",(long long)sanitizeName(
     std::string(100,'A')).size(),63);
  ck("desc trunc",(long long)sanitizeDescription(
     std::string(200,'B')).size(),127);
  cks("quote name trim",cleanQuoteName("  Sunset  ","FB"),
      "Sunset");
  cks("quote name blank fb",cleanQuoteName("   ","FB"),"FB");
  cks("quote desc trim",cleanQuoteDescription("  hi "),"hi");
  ck("default shape",defaultNameShape(
     "Linkpoint Snapshot 20261212_092200")?1:0,1);
  ck("default shape bad",defaultNameShape(
     "Linkpoint Snapshot 2026")?1:0,0);
  cks("prefix clean",sanitizeFilePrefix(
      "My Snap! 2026","TS"),"My_Snap__2026");
  cks("prefix blank",sanitizeFilePrefix("!!!","20261212"),
      "Linkpoint_20261212");
  cks("prefix dots",sanitizeFilePrefix("..a.b..","TS"),"a.b");
  ck("prefix trunc",(long long)sanitizeFilePrefix(
     std::string(100,'x'),"TS").size(),63);
  /* two-step flow */
  Flow fl;
  ck("flow idle",(int)fl.state,(int)UploadState::Idle);
  ck("confirm from idle no-op",
     (int)fl.confirm(true),(int)UploadState::Idle);
  ck("no confirm calls",fl.confirmCalls,0);
  fl.requestQuote(true,10);
  ck("quoted",(int)fl.state,(int)UploadState::Quoted);
  ck("quote price",fl.quote.uploadPrice,10);
  ck("quote no charge",fl.charged?1:0,0);
  ck("quote zero step2",fl.confirmCalls,0);
  fl.confirm(true);
  ck("uploaded",(int)fl.state,(int)UploadState::Uploaded);
  ck("confirm once",fl.confirmCalls,1);
  ck("charged after confirm",fl.charged?1:0,1);
  fl.confirm(true);ck("reconfirm no-op",fl.confirmCalls,1);
  Flow bad;bad.requestQuote(false,0,"Insufficient funds");
  ck("quote failed",(int)bad.state,(int)UploadState::Failed);
  cks("failure msg",bad.failure,"Insufficient funds");
  ck("failed never confirms",bad.confirmCalls,0);
  Flow cf;cf.requestQuote(true,10);cf.confirm(false,"");
  ck("confirm failed",(int)cf.state,(int)UploadState::Failed);
  cks("unknown error fb",cf.failure,"Unknown error");
  /* invalidate rules */
  ck("invalidate quoted",
     (int)invalidateQuote(UploadState::Quoted),
     (int)UploadState::Idle);
  ck("invalidate encoding",
     (int)invalidateQuote(UploadState::EncodingAndQuoting),
     (int)UploadState::Idle);
  ck("invalidate failed",
     (int)invalidateQuote(UploadState::Failed),
     (int)UploadState::Idle);
  ck("invalidate uploading kept",
     (int)invalidateQuote(UploadState::Uploading),
     (int)UploadState::Uploading);
  ck("invalidate uploaded kept",
     (int)invalidateQuote(UploadState::Uploaded),
     (int)UploadState::Uploaded);
  Flow ed;ed.requestQuote(true,10);ed.edit();
  ck("edit invalidates",(int)ed.state,(int)UploadState::Idle);
  /* busy/dismiss/fee */
  ck("busy encoding",isBusy(UploadState::EncodingAndQuoting)?1:0,1);
  ck("busy uploading",isBusy(UploadState::Uploading)?1:0,1);
  ck("not busy quoted",isBusy(UploadState::Quoted)?1:0,0);
  ck("dismiss uploading",canDismiss(UploadState::Uploading)?1:0,0);
  ck("dismiss quoted",canDismiss(UploadState::Quoted)?1:0,1);
  ck("fee pending",(int)feeLabel(UploadState::Idle,0),
     (int)FeeLabel::Pending);
  ck("fee quoted",(int)feeLabel(UploadState::Quoted,10),
     (int)FeeLabel::Quoted);
  ck("fee free",(int)feeLabel(UploadState::Quoted,0),
     (int)FeeLabel::Free);
  ck("fee paid",(int)feeLabel(UploadState::Uploaded,10),
     (int)FeeLabel::Paid);
  /* gating */
  ck("notice none",(int)uploadNotice(true,true),
     (int)Notice::None);
  ck("notice disc",(int)uploadNotice(false,true),
     (int)Notice::Disconnected);
  ck("notice region",(int)uploadNotice(true,false),
     (int)Notice::Region);
  ck("upload enabled",uploadEnabled(true,true,true,false,
     UploadState::Idle)?1:0,1);
  ck("upload no cap",uploadEnabled(true,false,true,false,
     UploadState::Idle)?1:0,0);
  ck("upload busy",uploadEnabled(true,true,true,false,
     UploadState::Uploading)?1:0,0);
  ck("upload retaking",uploadEnabled(true,true,true,true,
     UploadState::Idle)?1:0,0);
  ck("save enabled",saveEnabled(true,false,false,
     UploadState::Quoted)?1:0,1);
  ck("save uploading",saveEnabled(true,false,false,
     UploadState::Uploading)?1:0,0);
  ck("plan ok",planOk(1,1,1,1,1,1,1)?1:0,1);
  ck("plan missing",planOk(1,1,1,1,1,1,0)?1:0,0);
  /* C ABI */
  int64_t v=0;const char*s=nullptr;int32_t o=0;
  ck("abi const",lp_c492_snap_constant(0,&v),LP_OK);
  ck("abi const files",(long long)v,11);
  ck("abi const oob",lp_c492_snap_constant(99,&v),
     LP_INVALID_ARGUMENT);
  ck("abi string",lp_c492_snap_string(1,&s),LP_OK);
  cks("abi harness name",s?s:"","snapshot_preview_harness");
  ck("abi j2k",lp_c492_snap_j2k(1920,1080,1,&o),LP_OK);
  ck("abi j2k packed",o,1024*4096+512);
  ck("abi plan",lp_c492_snap_plan(1,1,1,1,1,1,1,&o),LP_OK);
  ck("abi plan ok",o,1);
  std::printf("%d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
