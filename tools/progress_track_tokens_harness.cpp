#include "linkpoint_linux/ProgressTrackTokens.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace linkpoint::progresstrack;
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void ckd(const char*n,double got,double want){
  ck(n,std::fabs(got-want)<=1e-9?1:0,1);}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static void ckshape(const char*n,Shape s,ShapeKind k,double r){
  ck(n,(s.kind==k&&std::fabs(s.radius-r)<=1e-9)?1:0,1);}
int main(){
  ck("cycle",kCycle,581);ck("pr",kPr,640);ck("decisions",kDecisions,8);
  ck("pr files",kPrFiles,8);ck("pr add",kPrAdd,246);ck("pr del",kPrDel,95);
  ck("packs",kLayoutPacks,21);ck("palettes",kPalettes,62);
  cks("merge sha",kMergeSha,"e63c6fe31efaf29da8879e1543ecf967faad897e");
  cks("head sha",kHeadSha,"0219763a89afa51eaf920b1938afc80971bd9270");
  cks("base sha",kBaseSha,"e0929e22a441adff029bda546979da04e0205bbb");
  /* D1 trackShapeFor exact table */
  ckshape("flat rect",trackShapeFor(CardStyle::Flat,12),ShapeKind::Rectangle,0);
  ckshape("flat rect 0",trackShapeFor(CardStyle::Flat,0),ShapeKind::Rectangle,0);
  ckshape("cap pill",trackShapeFor(CardStyle::Cap,2),ShapeKind::Rounded,999);
  ckshape("tonal pill",trackShapeFor(CardStyle::Tonal,0),ShapeKind::Rounded,999);
  ckshape("chamfer floor4",trackShapeFor(CardStyle::Chamfer,2),ShapeKind::CutCorner,4);
  ckshape("chamfer corner",trackShapeFor(CardStyle::Chamfer,6),ShapeKind::CutCorner,6);
  ckshape("box zero rect",trackShapeFor(CardStyle::Box,0),ShapeKind::Rectangle,0);
  ckshape("box corner",trackShapeFor(CardStyle::Box,3),ShapeKind::Rounded,3);
  ckshape("rule zero rect",trackShapeFor(CardStyle::Rule,0),ShapeKind::Rectangle,0);
  ckshape("rule corner",trackShapeFor(CardStyle::Rule,2),ShapeKind::Rounded,2);
  ckshape("quiet zero rect",trackShapeFor(CardStyle::Quiet,0),ShapeKind::Rectangle,0);
  ckshape("quiet corner",trackShapeFor(CardStyle::Quiet,4),ShapeKind::Rounded,4);
  ckshape("soft pill at10",trackShapeFor(CardStyle::Soft,10),ShapeKind::Rounded,999);
  ckshape("soft pill above",trackShapeFor(CardStyle::Soft,14),ShapeKind::Rounded,999);
  ckshape("soft floor6",trackShapeFor(CardStyle::Soft,2),ShapeKind::Rounded,6);
  ckshape("soft corner",trackShapeFor(CardStyle::Soft,8),ShapeKind::Rounded,8);
  /* hardened non-finite/negative */
  const double nan=std::numeric_limits<double>::quiet_NaN();
  ckshape("box nan rect",trackShapeFor(CardStyle::Box,nan),ShapeKind::Rectangle,0);
  ckshape("soft nan floor6",trackShapeFor(CardStyle::Soft,nan),ShapeKind::Rounded,6);
  ckshape("chamfer neg floor4",trackShapeFor(CardStyle::Chamfer,-3),ShapeKind::CutCorner,4);
  ckshape("rule neg rect",trackShapeFor(CardStyle::Rule,-1),ShapeKind::Rectangle,0);
  ck("sharp rect",sharpPackIsRectangle(CardStyle::Flat,0),1);
  ck("chamfer not rect",sharpPackIsRectangle(CardStyle::Chamfer,4),0);
  ckd("paint pill clamp",paintRadius({ShapeKind::Rounded,999},6),3);
  ckd("paint rect",paintRadius({ShapeKind::Rectangle,0},6),0);
  ckd("paint small",paintRadius({ShapeKind::Rounded,2},16),2);
  ckd("paint nan height",paintRadius({ShapeKind::Rounded,999},nan),0);
  /* D2 tokens */
  ckd("border floor1",resolveControlBorderWidth(0.5),1);
  ckd("border keep",resolveControlBorderWidth(1.5),1.5);
  ckd("border nan",resolveControlBorderWidth(nan),1);
  ckd("border neg",resolveControlBorderWidth(-2),1);
  {auto t=resolveTokens(CardStyle::Chamfer,6,2);
   ckshape("resolved shape",t.progressTrackShape,ShapeKind::CutCorner,6);
   ckd("resolved border",t.controlBorderWidth,2);}
  /* D3 linear track */
  LookTokens look=resolveTokens(CardStyle::Soft,12,1.5);
  {auto p=linearTrack(look,false,Shape{},0.5);
   ckshape("linear default shape",p.shape,ShapeKind::Rounded,999);
   ckd("linear border look",p.borderWidth,1.5);
   ckd("linear height6",p.height,6);ckd("linear fill",p.fillFraction,0.5);
   ck("linear draw",p.drawFill,1);}
  {auto p=linearTrack(look,true,{ShapeKind::Rectangle,0},0.5);
   ckshape("linear explicit wins",p.shape,ShapeKind::Rectangle,0);}
  {auto p=linearTrack(look,false,Shape{},0);
   ck("linear zero no fill",p.drawFill,0);ckd("linear zero frac",p.fillFraction,0);}
  {auto p=linearTrack(look,false,Shape{},1.7);
   ckd("linear clamp hi",p.fillFraction,1);}
  {auto p=linearTrack(look,false,Shape{},-0.2);
   ckd("linear clamp lo",p.fillFraction,0);ck("linear clamp no draw",p.drawFill,0);}
  {auto p=linearTrack(look,false,Shape{},nan);
   ckd("linear nan zero",p.fillFraction,0);}
  {LookTokens thin=look;thin.controlBorderWidth=0.25;
   ckd("linear border floored",linearTrack(thin,false,Shape{},0.5).borderWidth,1);}
  /* D4 stacked */
  {auto p=stackedTrack(look,false,Shape{},{0.5,0.25,0.25},200);
   ckshape("stacked default shape",p.shape,ShapeKind::Rounded,999);
   ckd("stacked height16",p.height,16);ckd("stacked border",p.borderWidth,1.5);
   ck("stacked segs", (long long)p.segmentWidths.size(),3);
   ckd("stacked seg0",p.segmentWidths[0],100);
   ckd("stacked seg1",p.segmentWidths[1],50);
   ckd("stacked seg2",p.segmentWidths[2],50);}
  {auto p=stackedTrack(look,false,Shape{},{0.001,0,0.5},200);
   ckd("stacked min seg",p.segmentWidths[0],3);
   ckd("stacked zero seg",p.segmentWidths[1],0);
   ckd("stacked after min",p.segmentWidths[2],100);}
  {auto p=stackedTrack(look,false,Shape{},{0.9,0.9},100);
   double total=p.segmentWidths[0]+p.segmentWidths[1];
   ck("stacked overflow clamped",total<=100.0,1);
   ckd("stacked overflow total",total,100);}
  {auto p=stackedTrack(look,false,Shape{},{nan,0.5},100);
   ckd("stacked nan seg",p.segmentWidths[0],0);
   ckd("stacked nan next",p.segmentWidths[1],50);}
  /* D5 sites */
  ckd("cache stacked h",siteHeight(TrackSite::CacheStacked),16);
  ckd("cache bucket h",siteHeight(TrackSite::CacheBucket),6);
  ckd("teleport h",siteHeight(TrackSite::Teleport),6);
  for(auto s:{TrackSite::CacheStacked,TrackSite::CacheBucket,TrackSite::Teleport}){
    ck("site look token",siteUsesLookToken(s),1);
    ckshape("site shape token",siteTrack(look,s,0.5).shape,ShapeKind::Rounded,999);}
  /* D6 state primitives */
  {auto p=stateBlock(look,StateKind::Error);
   ck("state error card",p.themedCard,1);
   ck("state error container",p.container==ColorRole::Error,1);
   ckd("state error alpha",p.containerAlpha,0.28);
   ck("state error border",p.hasBorder,1);
   ckd("state error border w",p.borderWidth,1.5);
   ckd("state error border alpha",p.borderAlpha,0.45);
   ck("state error no default border",p.useDefaultBorder,0);
   ck("state error accent",p.accentBar==ColorRole::Error,1);
   ck("state error content",p.content==ColorRole::OnSurface,1);
   ckd("state max width",p.maxWidth,520);
   ckd("state icon box",p.iconBox,44);ckd("state icon",p.iconSize,24);
   ckd("state icon tint",p.iconTintAlpha,0.14);
   ck("state icon badge",p.iconUsesBadgeShape,1);
   ck("state diag tile",p.diagnosticUsesTileShape,1);
   ckd("state diag border",p.diagnosticBorderWidth,1.5);}
  for(auto k:{StateKind::Empty,StateKind::Loading}){
    auto p=stateBlock(look,k);
    ck("state plain default border",p.useDefaultBorder,1);
    ck("state plain no accent",p.accentBar==ColorRole::None,1);
    ck("state plain default container",p.container==ColorRole::None,1);
    ck("state plain no explicit border",p.hasBorder,0);}
  {auto p=stateBlock(look,StateKind::Offline);
   ck("state offline warn accent",p.accentBar==ColorRole::Warn,1);
   ck("state offline default border",p.useDefaultBorder,1);}
  {LookTokens nb=look;nb.hasCardBorder=false;
   auto p=stateBlock(nb,StateKind::Error);
   ck("state error borderless pack",p.hasBorder,0);
   ck("state error borderless accent kept",p.accentBar==ColorRole::Error,1);}
  ck("accent empty primary",stateAccent(StateKind::Empty)==ColorRole::Primary,1);
  ck("accent loading primary",stateAccent(StateKind::Loading)==ColorRole::Primary,1);
  ck("accent error",stateAccent(StateKind::Error)==ColorRole::Error,1);
  ck("accent offline warn",stateAccent(StateKind::Offline)==ColorRole::Warn,1);
  ckd("skeleton frac floor",skeletonBarFraction(0.01),0.05);
  ckd("skeleton frac keep",skeletonBarFraction(0.6),0.6);
  ckd("skeleton frac ceil",skeletonBarFraction(2),1);
  ckd("skeleton frac nan",skeletonBarFraction(nan),0.05);
  {auto p=skeletonCardList(0);
   ck("skeleton count floor",p.count,1);ck("skeleton card",p.themedCard,1);
   ckd("skeleton avatar",p.avatarBox,36);
   ck("skeleton avatar badge",p.avatarUsesBadgeShape,1);}
  ck("skeleton count keep",skeletonCardList(4).count,4);
  {auto p=skeletonDetail();
   ck("detail card",p.themedCard,1);ckd("detail tile h",p.tileHeight,28);
   ck("detail tiles tile shape",p.tilesUseTileShape,1);
   ckd("detail second alpha",p.secondTileAlphaScale,0.85);}
  /* D7 async + destination */
  {auto p=asyncFailureCard(look);
   ck("async card",p.themedCard,1);ck("async error trio",p.errorTrio,1);
   ck("async border",p.hasBorder,1);ckd("async border w",p.borderWidth,1.5);
   ckd("async border alpha",p.borderAlpha,0.45);
   ck("async no default border",p.useDefaultBorder,0);}
  {LookTokens nb=look;nb.hasCardBorder=false;
   ck("async borderless pack",asyncFailureCard(nb).hasBorder,0);}
  {auto e=inlineStatusBanner(look,true);auto s=inlineStatusBanner(look,false);
   ck("banner error trio",e.errorTrio,1);ck("banner success primary",s.errorTrio,0);
   ck("banner border",e.hasBorder&&s.hasBorder,1);
   ckd("banner alpha",s.borderAlpha,0.45);}
  ck("destination cards",kDestinationCards,6);
  ck("severity badges",kSeverityBadges,3);
  ck("zero raw surface files",kMigratedFilesZeroRawSurface,2);
  {LookTokens bar=look;bar.cardAccentBarWidth=4;
   auto p=compactCardPadding(bar);
   ckd("compact start accent",p.start,8);ckd("compact end",p.end,12);
   ckd("compact top",p.top,8);ckd("compact bottom",p.bottom,8);}
  {auto p=compactCardPadding(look);ckd("compact start plain",p.start,12);}
  {auto in=flowCard(look,true);auto out=flowCard(look,false);
   ck("inflow accent ok",in.accentOk,1);ck("outflow no accent",out.accentOk,0);
   ck("flow ellipsis",in.labelEllipsis&&in.amountEllipsis&&out.labelEllipsis,1);
   ck("flow maxlines",in.maxLines,1);}
  /* D8 + ABI */
  cks("a11y key",progressA11yKey(),"progress_track");
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan not ok",planOk(1,1,1,1,1,1,1,1,1,0),0);
  {int64_t v=0;ck("abi constant status",lp_c581_progresstrack_constant(0,&v),LP_OK);
   ck("abi cycle",v,581);
   ck("abi constant pr status",lp_c581_progresstrack_constant(1,&v),LP_OK);
   ck("abi pr",v,640);
   ck("abi constant oob",lp_c581_progresstrack_constant(99,&v),LP_INVALID_ARGUMENT);
   ck("abi constant null",lp_c581_progresstrack_constant(0,nullptr),LP_INVALID_ARGUMENT);}
  {const char*s=nullptr;
   ck("abi string status",lp_c581_progresstrack_string(1,&s),LP_OK);
   cks("abi harness name",s?s:"","progress_track_tokens_harness");
   ck("abi string oob",lp_c581_progresstrack_string(99,&s),LP_INVALID_ARGUMENT);}
  for(int k=0;k<4;k++){int32_t o=0;
    ck("abi decision status",lp_c581_progresstrack_decision(k,&o),LP_OK);
    ck("abi decision true",o,1);}
  {int32_t o=0;ck("abi decision oob",lp_c581_progresstrack_decision(99,&o),LP_INVALID_ARGUMENT);
   ck("abi plan status",lp_c581_progresstrack_plan(1,1,1,1,1,1,1,1,1,1,&o),LP_OK);
   ck("abi plan true",o,1);
   ck("abi plan false status",lp_c581_progresstrack_plan(1,1,1,1,1,1,1,1,1,0,&o),LP_OK);
   ck("abi plan false",o,0);}
  std::printf("%d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
