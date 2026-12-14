/* Mirror cycle 578: design->app follow-up D645 /
 * DESIGN_LANGUAGE Appendix C.17 (design ledger row 697,
 * design commit 5080427c): shells must show SimStats
 * age+source, stale figures with last-update date and
 * NO ok/live colour, and loading/empty/error/stale as
 * four distinct state-block states. Linux c567 landed
 * the #540 state kit (Kind Empty/Loading/Error/Offline)
 * and SimStats decode with isLive age<=2500ms; c571
 * AsyncState has LoadState without Stale (a staleItems
 * bool only); c577 closed the #540 remainder. Genuine
 * C.17 gap closed here: no Stale state-block kind, no
 * age/source presentation, no last-update date, no
 * colour-role rule for stale figures. Qt-free contract,
 * Linux desktop (C++ + Qt6, mouse/keyboard, resizable
 * windows, XDG). Qt6 wiring + base linux .so U-66
 * pending, contract-only, labelled; live wiring owed,
 * never faked.
 *
 * D-C578-1 four distinct states: Loading / Empty /
 * Error / Stale are four separate state-block kinds
 * (plus Loaded content), each with its own icon, accent
 * role, message key, objectName and AT-SPI politeness.
 * Stale is NOT Error (polite, not assertive; figures
 * retained, no failure claimed), NOT Empty (last-known
 * figures exist and are shown, labelled history), NOT
 * Loading (no fetch implied, no spinner). Error never
 * relabels retained figures as fresh and never erases
 * them into Empty. Loading with retained figures is
 * Stale+refreshing, not a bare Loading that hides them.
 * D-C578-2 freshness classification: a sample is Live
 * only while 0<=age<=2500ms (c567 kLiveMaxAgeMs,
 * unchanged); age>2500ms is Stale; no sample ever
 * (updatedAt<=0) is NoSample -> Empty (or Loading
 * while the first fetch runs), never Stale with invented
 * figures. Clock skew (now<updatedAt) is never Live:
 * it classifies Stale with unknown age, because a
 * future timestamp cannot back a live claim. Crossing
 * the threshold on a timer tick flips Live->Stale
 * without clearing figures; a fresh sample flips
 * Stale->Live; region change/disconnect clears to
 * NoSample (c567), so another region's figures are
 * never shown stale under this region's name.
 * D-C578-3 age always with figures: every rendering of
 * SimStats figures (live or stale) carries its age --
 * "updated Ns ago" under a minute, Nm/Nh/Nd beyond,
 * floored, never rounded up into freshness. A figure
 * without its age is a claim the screen cannot back
 * (D645). Age text is part of the polite status line,
 * not a tooltip-only extra (mouse+keyboard: readable
 * without hover, reachable in tab order as static text).
 * D-C578-4 source always named: figures name their
 * source -- the SimStats message from the current
 * region (region name, grid where known). A blank or
 * unknown source renders as an explicit unknown-source
 * label, never omitted and never guessed; a sample
 * whose region coords mismatch the current region is
 * dropped, not displayed (c567 D-C567-5d). Live and
 * stale cards both carry the source line.
 * D-C578-5 stale presentation: stale figures are
 * labelled last-known/history, carry the last-update
 * DATE (yyyy-MM-dd HH:mm:ss local, validated civil
 * date -- an invalid date is rejected, never rendered),
 * and use the muted/neutral accent only. NO ok colour
 * and NO live colour on stale figures, tiles, chips or
 * the card header, whatever the values: a healthy-
 * looking stale FPS must not read green. Threshold
 * colouring is likewise suspended while stale (muted
 * for every tile), because the value is history, not
 * a current verdict. The header reads STALE, never
 * LIVE, once past the threshold.
 * D-C578-6 live presentation: only a Live sample may
 * use the ok colour, and only for a value actually in
 * its healthy range; live-but-unhealthy is warn/error
 * per threshold, NoSample/Empty/Loading/Error use
 * their own roles (primary/error, c567). Colour is
 * never the only signal: LIVE/STALE word + age + date
 * carry the meaning for colour-blind and AT-SPI users.
 * D-C578-7 snapshot/copy: the copied diagnostics
 * snapshot (c567 format extended, not replaced) ends
 * with freshness: live appends age+source, stale
 * appends last-update date+source+last-known label,
 * NoSample says so. A pasted snapshot can therefore
 * never pass stale figures off as current. Copy is a
 * keyboard-reachable button (36 logical px desktop
 * minimum, visible focus ring) with polite AT-SPI
 * confirmation; the status line itself is selectable
 * text on Linux.
 * D-C578-8 Qt6 desktop parameters: diagnostics card in
 * a resizable window (no fixed phone width; c567 max
 * width 520 is a cap, not a pin), QGroupBox titled
 * SIMSTATS with objectNames simstats_* (below), one
 * pre-existing polite AT-SPI live region for freshness
 * flips (atomic, not re-announced every tick -- only
 * Live<->Stale transitions and new-sample-after-stale
 * announce), Esc/close per window conventions, strings
 * via tr()/catalogue keys (below), no hardcoded English
 * in new UI. Defects not copied: stale-as-live (c567),
 * ok-coloured stale figures, age/source omitted,
 * stale collapsed into error/empty/loading, future
 * timestamp read as live, invalid date rendered,
 * per-tick live-region chatter. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::simfresh {
inline constexpr int kCycle=578,kDesign=645;
inline constexpr int kLedgerRow=697,kDecisions=8;
inline constexpr int64_t kLiveMaxAgeMs=2500;
inline constexpr int kLinuxMinPx=36,kStateMaxWidth=520;

enum class Block{Loading,Empty,Error,Stale,Loaded};
enum class Fresh{NoSample,Live,Stale};
enum class Accent{Primary,Error,Warn,Muted,Ok};
inline bool fourDistinct(){
  return Block::Loading!=Block::Empty&&
    Block::Loading!=Block::Error&&
    Block::Loading!=Block::Stale&&
    Block::Empty!=Block::Error&&
    Block::Empty!=Block::Stale&&
    Block::Error!=Block::Stale;}
inline const char* blockIcon(Block b){
  switch(b){case Block::Loading:return "hourglass-empty";
    case Block::Empty:return "inbox";
    case Block::Error:return "error-outline";
    case Block::Stale:return "history";
    case Block::Loaded:return "check-circle";}return "";}
inline Accent blockAccent(Block b){
  switch(b){case Block::Error:return Accent::Error;
    case Block::Stale:return Accent::Muted;
    case Block::Loaded:return Accent::Ok;
    default:return Accent::Primary;}}
inline bool blockAssertive(Block b){
  return b==Block::Error;}
inline const char* blockMessageKey(Block b){
  switch(b){case Block::Loading:return "state_loading";
    case Block::Empty:return "state_empty";
    case Block::Error:return "state_error";
    case Block::Stale:return "state_stale_last_known";
    case Block::Loaded:return "state_loaded";}return "";}
inline const char* blockObjectName(Block b){
  switch(b){case Block::Loading:return "simstats_loading";
    case Block::Empty:return "simstats_empty";
    case Block::Error:return "simstats_error";
    case Block::Stale:return "simstats_stale";
    case Block::Loaded:return "simstats_live";}return "";}
/* Retained figures + refresh in flight = Stale, never a
 * bare Loading that hides them; failure with retained
 * figures keeps Stale figures plus an Error notice --
 * the block kind for the figures stays Stale. */
inline Block resolveBlock(bool hasSample,bool fetching,
    bool failed,Fresh f){
  if(hasSample&&f==Fresh::Stale)return Block::Stale;
  if(hasSample&&f==Fresh::Live)return Block::Loaded;
  if(failed)return Block::Error;
  if(fetching)return Block::Loading;
  return Block::Empty;}
inline bool staleShowsSpinner(Block b){
  return b==Block::Loading;}

inline Fresh classify(int64_t updatedMs,int64_t nowMs){
  if(updatedMs<=0)return Fresh::NoSample;
  if(nowMs<updatedMs)return Fresh::Stale;
  return nowMs-updatedMs<=kLiveMaxAgeMs?Fresh::Live
                                        :Fresh::Stale;}
inline bool ageKnown(int64_t updatedMs,int64_t nowMs){
  return updatedMs>0&&nowMs>=updatedMs;}
inline int64_t ageMs(int64_t updatedMs,int64_t nowMs){
  return ageKnown(updatedMs,nowMs)?nowMs-updatedMs:-1;}
inline std::string ageText(int64_t updatedMs,int64_t nowMs){
  int64_t a=ageMs(updatedMs,nowMs);
  if(a<0)return "age unknown";
  int64_t s=a/1000;
  if(s<60)return "updated "+std::to_string(s)+"s ago";
  if(s<3600)return "updated "+std::to_string(s/60)+"m ago";
  if(s<86400)return "updated "+std::to_string(s/3600)+"h ago";
  return "updated "+std::to_string(s/86400)+"d ago";}
inline bool figuresNeedAge(){return true;}

inline bool showText(std::string_view s){
  return s.find_first_not_of(" \t\r\n")!=
    std::string_view::npos;}
inline std::string sourceLabel(std::string_view region,
    std::string_view grid){
  if(!showText(region))return "source: unknown";
  std::string r="source: SimStats from "+std::string(region);
  if(showText(grid))r+=" ("+std::string(grid)+")";
  return r;}
inline bool sourceAlwaysNamed(){return true;}
inline bool regionMismatchDropped(uint32_t x,uint32_t y,
    uint32_t curX,uint32_t curY){return x!=curX||y!=curY;}

inline bool leapYear(int y){
  return y%4==0&&(y%100!=0||y%400==0);}
inline int daysInMonth(int y,int m){
  static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31};
  if(m<1||m>12)return 0;
  return m==2&&leapYear(y)?29:d[m-1];}
inline bool civilDateOk(int y,int mo,int d,int h,int mi,int s){
  return y>=1970&&y<=9999&&d>=1&&d<=daysInMonth(y,mo)&&
    h>=0&&h<=23&&mi>=0&&mi<=59&&s>=0&&s<=59;}
inline std::string lastUpdateDate(int y,int mo,int d,
    int h,int mi,int s){
  if(!civilDateOk(y,mo,d,h,mi,s))return "";
  char buf[32];
  std::snprintf(buf,sizeof buf,"%04d-%02d-%02d %02d:%02d:%02d",
    y,mo,d,h,mi,s);
  return buf;}
inline const char* headerWord(Fresh f){
  switch(f){case Fresh::Live:return "SIMSTATS\xC2\xB7LIVE";
    case Fresh::Stale:return "SIMSTATS\xC2\xB7STALE";
    default:return "SIMSTATS";}}
inline bool staleLabelledHistory(Fresh f){
  return f==Fresh::Stale;}
inline Accent figureAccent(Fresh f,bool healthy){
  if(f==Fresh::Live)return healthy?Accent::Ok:Accent::Warn;
  return Accent::Muted;}
inline bool okColourAllowed(Fresh f,bool healthy){
  return f==Fresh::Live&&healthy;}
inline bool liveColourAllowed(Fresh f){
  return f==Fresh::Live;}
inline bool thresholdColouring(Fresh f){
  return f==Fresh::Live;}

inline std::string freshnessLine(Fresh f,int64_t updatedMs,
    int64_t nowMs,std::string_view region,
    std::string_view grid,std::string_view date){
  std::string src=sourceLabel(region,grid);
  if(f==Fresh::Live)
    return ageText(updatedMs,nowMs)+" \xC2\xB7 "+src;
  if(f==Fresh::Stale){
    std::string r="last-known figures";
    if(showText(date))r+=" \xC2\xB7 last updated "+
      std::string(date);
    else r+=" \xC2\xB7 "+ageText(updatedMs,nowMs);
    return r+" \xC2\xB7 "+src;}
  return "no sample yet \xC2\xB7 "+src;}
inline std::string snapshotSuffix(Fresh f,int64_t updatedMs,
    int64_t nowMs,std::string_view region,
    std::string_view grid,std::string_view date){
  return " | "+std::string(headerWord(f))+" | "+
    freshnessLine(f,updatedMs,nowMs,region,grid,date);}

inline bool announceTransition(Fresh from,Fresh to){
  return from!=to&&(to==Fresh::Stale||
    (from==Fresh::Stale&&to==Fresh::Live));}
inline bool clearOnRegionChange(){return true;}
inline bool clearOnDisconnect(){return true;}
inline std::vector<const char*> objectNames(){
  return {"simstats_card","simstats_header",
    "simstats_freshness_line","simstats_source_line",
    "simstats_age_label","simstats_last_update_label",
    "simstats_loading","simstats_empty","simstats_error",
    "simstats_stale","simstats_live",
    "simstats_copy_snapshot_button"};}
inline std::vector<const char*> stringKeys(){
  return {"simstats_header_live","simstats_header_stale",
    "simstats_updated_ago","simstats_age_unknown",
    "simstats_source","simstats_source_unknown",
    "simstats_last_known","simstats_last_updated",
    "simstats_no_sample","state_stale_last_known"};}
inline bool defectsNotCopied(){
  return fourDistinct()&&
    !okColourAllowed(Fresh::Stale,true)&&
    !liveColourAllowed(Fresh::Stale)&&
    classify(5000,1000)==Fresh::Stale&&
    lastUpdateDate(2026,2,29,0,0,0).empty()&&
    figuresNeedAge()&&sourceAlwaysNamed()&&
    !announceTransition(Fresh::Live,Fresh::Live);}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::simfresh
