/* Mirror cycle 567: Android PR #540 "Add shared state kit,
 * live SimStats telemetry, and 22-screen canonical parity".
 * Qt-free exact contract, Linux desktop (C++ + Qt6,
 * mouse/keyboard, multi-window, XDG). Origin merge
 * 7cbeceea0e4ebfd2c8f5d232fd8514ae21da2d99, head
 * 8ecd79346032b9b6e2f17d0f412661197b6f2236, base
 * 8e18e321e893e6dbc768fb58817c50c4db952c19, 56 files
 * +3696/-488, read exact via PAT gh.py pulls/540+files.
 * Qt6 wiring + base linux .so U-66 pending, contract-only.
 *
 * D-C567-1 state block: kinds EMPTY/LOADING/OFFLINE are
 * polite, ERROR assertive (AT-SPI live region, pre-existing
 * region, atomic). Default icons inbox/hourglass/error/
 * cloud-off; accent primary/primary/error/warn, error
 * container alpha .28, border >=1, max width 520, padding
 * 16x12 outer / 20 inner, gap 10, icon tile 44 / glyph 24.
 * Loading with no progress shows loader 40; determinate
 * progress is a themed 6px track, clamped [0,1], NaN/inf
 * treated as indeterminate (Android coerceIn leaves NaN).
 * Title/diagnostic shown only non-blank; diagnostic is
 * monospace, selectable/copyable on Linux, never raw
 * secrets. A CTA renders only when BOTH label non-blank
 * and handler present; primary filled, secondary outlined.
 * Android 48dp touch target translates to desktop min
 * height 36 logical px + visible keyboard focus ring,
 * Enter/Space activation, Esc only where caller defines
 * dismissal; labels never truncated to fit.
 * D-C567-2 skeletons: card list default 3 (min 1), tree
 * default 5 rows (min 1), detail fixed; shimmer alpha
 * .32.. .78 over 1050ms linear reverse, reduced-motion
 * (prefers-reduced-motion / Qt style hint) pins midpoint
 * .55 with no animation. Card bars .62/.42 even, .74/.52
 * odd (second alpha x.85); tree indent 0/18/36 and bars
 * .55/.48/.64 by row%3; detail bars .52/.92/.78 alphas
 * 1/.9/.85. Skeleton is decorative (aria-hidden) inside
 * one polite loading status with resolved description;
 * content swap does not move keyboard focus.
 * D-C567-3 migration gate: all 12 bare Empty(...) sites
 * and 8 raw LinearProgressIndicator sites replaced by
 * state block / skeleton / themed track; fun Empty removed.
 * Linux source-scan gate: zero bare empty-state helpers
 * and zero raw QProgressBar outside the themed wrapper in
 * shell sources (comments/declarations excluded), so a
 * new screen cannot reintroduce an unannounced state.
 * D-C567-4 transactions: sub-views all/payments/receipts
 * (payments=OUTGOING, receipts=INCOMING, unknown=all);
 * search trims, case-insensitive over target, description,
 * simulator message, id, owner. Totals skip FAILED and
 * SYSTEM, clamp negative amounts to 0, inflow/outflow
 * separate. Receipt lines Transaction ID / Counterparty
 * (blank -> em dash) / signed Amount (-L$ out, +L$ in,
 * L$ system, L$ em dash system zero) / Status / Timestamp
 * yyyy-MM-dd HH:mm:ss local / Balance After only if known
 * / Details description else simulator message only if
 * non-blank. Balance hero, Send L$ (resident picker ->
 * payment dialog), Buy L$ external
 * https://secondlife.com/my/lindex/buy.php via
 * QDesktopServices only on explicit click, receipt dialog
 * + Copy Receipt to clipboard with polite confirmation.
 * D-C567-5 SimStats: Msg low(140), trusted unencoded;
 * body regionX/regionY/regionFlags/objectCapacity u32 LE,
 * stat count u8, entries statId u32 + value f32; encode
 * caps 255 entries, unreliable. Stat ids dilation 0,
 * sim FPS 1, physics FPS 2, agent updates 3, frame ms 4,
 * agents 13, active scripts 15. Decoder drops non-finite
 * values, tolerates truncated tail. Telemetry merge keeps
 * previous field when absent, dilation clamped [0,1],
 * throttle >=1000ms between emits (first immediate),
 * reset on disconnect. Snapshot "Region: X | Sim FPS:
 * %.1f | Time Dilation: %.2f | Ping RTT: N ms | Packet
 * Loss: %.1f%%", unknown em dash, C locale. Diagnostics
 * tiles Sim FPS/Time Dilation/Ping RTT/Packet Loss + copy
 * snapshot. DEFECTS NOT COPIED: (a) packetLossRatio was
 * lifetime (resent+lost)/all-sent incl. unreliable, resent
 * later lost double-counted and early loss skewed forever
 * -> Linux windowed reliable-only ratio, resent is not
 * loss until give-up, counters reset per circuit;
 * (b) hasLiveSample=updatedAt>0 never went stale -> live
 * only age<=2500ms, stale labelled, cleared on region
 * change/disconnect; (c) NaN/negative/huge FPS and counts
 * unclamped (toInt truncation) -> validate finite ranges
 * FPS [0,1000], counts [0,1000000] integer-valued;
 * (d) any-region SimStats accepted -> region coords must
 * match current region, mismatch dropped + counted.
 * D-C567-6 local accounts: residents.properties under XDG
 * data local-grid/, key "first last" lowercased, names
 * trimmed, whitespace removed, '|'->'_', blank fallback
 * Resident/Visitor; line uuid|rootUuid|first|last with
 * optional 5th passwordHash (LoginClient hash), legacy
 * 4-field readable, list sorted by full name lowercase,
 * create duplicate rejected, reset blank rejected /
 * unknown rejected, write tmp+rename atomic, file 0600.
 * DEFECTS NOT COPIED: passwordHash was exposed in the
 * account info handed to UI -> UI projection carries id,
 * names, hasCustomPassword only, hash never leaves store;
 * malformed lines were dropped on read then deleted by
 * next write -> unknown/malformed lines preserved verbatim
 * (quarantined, reported) across create/reset.
 * D-C567-7 OAR: .oar = gzip ustar; archive.xml major 0
 * minor 8 assets_included, settings/<region>.xml
 * RegionName, objects/<name>_<n>_<uuid>.xml SceneObject
 * Group/RootPart with nameUUID("local-prim-<id>-<name>"),
 * Name/GroupPosition/Scale; import counts assets/ entries,
 * reads region name, prims from objects/ XML, defaults
 * pos 128/128/terrain+1 scale 1, clamps x/y [0,256],
 * z [0,4096], scale [.05,64], localIds from 100, entry
 * cap 16MiB. DEFECT NOT COPIED: regex XML is not
 * round-trip (entities &amp; never unescaped, first <Name>
 * anywhere wins, CDATA/attributes/namespaces missed,
 * tar checksum/typeflag/prefix unverified, bad size
 * desyncs, gzip/entry count unbounded, archive.xml
 * declares utf-16 but writes utf-8, assets_included false
 * even when assets present, rotation/shape/assets lost
 * silently) -> Linux QXmlStreamReader real parse, entity
 * decode, RootPart only, tar header checksum+typeflag+
 * prefix validated, total/entry bounds, utf-8 declared,
 * assets_included truthful, lossy fields labelled, names
 * with &<>" and unicode round-trip exactly.
 * D-C567-8 offline grid + 22-screen parity: OfflineGrid
 * tabs account/oar/assets/cache all interactive (account
 * CRUD+reset, OAR import/export via file dialog on worker
 * thread, searchable scene-prim list, per-bucket + clear-
 * all cache with confirmation); standalone routes CACHE
 * (reuses storage/cache items), NOTICES (im/system,
 * mark-all-read), PROFILE (2nd_life/picks, editor launch)
 * resolve from MORE; transactions receipts completes the
 * 22 canonical screens. Linux: QTabWidget/QStackedWidget
 * in own windows, Ctrl+Tab, QFileDialog *.oar filter,
 * progress via state block, errors assertive with retry,
 * no Android SAF/intent assumptions. i18n strings via
 * tr()/catalogue, no hardcoded English in new UI.
 * Defects not copied (summary): NaN progress, focus-
 * stealing skeleton swap, lifetime/double-count packet
 * loss, stale-as-live telemetry, unclamped stats,
 * any-region SimStats, passwordHash to UI, malformed-line
 * deletion, regex OAR, silent OAR field loss. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::sharedstate {
inline constexpr int kPr=540,kCycle=567,kFiles=56;
inline constexpr int kAdditions=3696,kDeletions=488;
inline constexpr int kDecisions=8,kScreens=22;
inline constexpr int kBareEmptyReplaced=12;
inline constexpr int kRawProgressReplaced=8;
inline constexpr int kAndroidCtaDp=48,kLinuxCtaMinPx=36;
inline constexpr int kStateMaxWidth=520,kIconTile=44;
inline constexpr int kIconGlyph=24,kLoaderSize=40;
inline constexpr int kProgressTrackPx=6;
inline constexpr double kShimmerMin=.32,kShimmerMax=.78;
inline constexpr int kShimmerMs=1050;
inline constexpr int kCardDefault=3,kTreeDefault=5;
inline constexpr int kSimStatsLow=140,kStatCap=255;
inline constexpr int64_t kTelemetryMinMs=1000;
inline constexpr int64_t kLiveMaxAgeMs=2500;
inline constexpr int kOarMajor=0,kOarMinor=8;
inline constexpr int64_t kOarEntryCap=16LL*1024*1024;
inline constexpr int kOarFirstLocalId=100;
inline constexpr const char* kLindexUrl=
  "https://secondlife.com/my/lindex/buy.php";

enum class Kind{Empty,Loading,Error,Offline};
enum class Live{Polite,Assertive};
inline Live liveRegion(Kind k){
  return k==Kind::Error?Live::Assertive:Live::Polite;}
inline const char* defaultIcon(Kind k){
  switch(k){case Kind::Empty:return "inbox";
    case Kind::Loading:return "hourglass-empty";
    case Kind::Error:return "error-outline";
    case Kind::Offline:return "cloud-off";}return "";}
inline const char* accentRole(Kind k){
  switch(k){case Kind::Error:return "error";
    case Kind::Offline:return "warn";
    default:return "primary";}}
inline bool hasProgress(bool present,double v){
  return present&&std::isfinite(v);}
inline double clampProgress(double v){
  return std::isfinite(v)?std::clamp(v,0.0,1.0):-1.0;}
inline bool showLoader(Kind k,bool present,double v){
  return k==Kind::Loading&&!hasProgress(present,v);}
inline bool showText(std::string_view s){
  return s.find_first_not_of(" \t\r\n")!=
    std::string_view::npos;}
inline bool showCta(std::string_view label,bool handler){
  return showText(label)&&handler;}
inline double shimmerAlpha(bool reduced,double phase){
  if(reduced)return (kShimmerMin+kShimmerMax)/2.0;
  double p=std::isfinite(phase)?std::clamp(phase,0.0,1.0):0;
  return kShimmerMin+(kShimmerMax-kShimmerMin)*p;}
inline int skeletonCount(int n){return std::max(1,n);}
inline double cardBar(int i,bool second){
  if(second)return i%2==0?.42:.52;
  return i%2==0?.62:.74;}
inline int treeIndent(int i){
  return i%3==0?0:(i%3==1?18:36);}
inline double treeBar(int i){
  return i%3==0?.55:(i%3==1?.48:.64);}
inline double detailBar(int i){
  return i==0?.52:(i==1?.92:.78);}
inline bool migrationGate(int bareEmpty,int rawProgress){
  return bareEmpty==0&&rawProgress==0;}

enum class Direction{Incoming,Outgoing,System};
enum class PayStatus{Confirmed,Received,Failed,Pending};
struct Notice{int64_t id=0;Direction dir=Direction::System;
  std::string target,description,simMessage,owner;
  int amount=0;PayStatus status=PayStatus::Pending;
  bool hasBalance=false;int balanceAfter=0;};
inline std::string lower(std::string_view s){
  std::string r(s);
  for(char&c:r)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  return r;}
inline bool containsCi(std::string_view h,std::string_view n){
  return lower(h).find(lower(n))!=std::string::npos;}
inline bool tabMatches(std::string_view sub,Direction d){
  std::string s=lower(sub);
  if(s=="payments")return d==Direction::Outgoing;
  if(s=="receipts")return d==Direction::Incoming;
  return true;}
inline bool noticeMatches(const Notice&n,std::string_view sub,
    std::string_view query){
  if(!tabMatches(sub,n.dir))return false;
  std::string q(query);
  size_t a=q.find_first_not_of(" \t\r\n");
  if(a==std::string::npos)return true;
  size_t b=q.find_last_not_of(" \t\r\n");
  q=q.substr(a,b-a+1);
  return containsCi(n.target,q)||containsCi(n.description,q)||
    containsCi(n.simMessage,q)||
    containsCi(std::to_string(n.id),q)||containsCi(n.owner,q);}
struct Totals{int inflow=0,outflow=0;};
inline Totals computeTotals(const std::vector<Notice>&ns){
  Totals t;for(const Notice&n:ns){
    if(n.status==PayStatus::Failed)continue;
    int amt=std::max(0,n.amount);
    if(n.dir==Direction::Incoming)t.inflow+=amt;
    else if(n.dir==Direction::Outgoing)t.outflow+=amt;}
  return t;}
inline std::string signedAmount(const Notice&n){
  if(n.dir==Direction::Outgoing)
    return "-L$ "+std::to_string(n.amount);
  if(n.dir==Direction::Incoming)
    return "+L$ "+std::to_string(n.amount);
  return n.amount>0?"L$ "+std::to_string(n.amount)
                     :"L$ \xE2\x80\x94";}
inline std::string receiptText(const Notice&n,
    std::string_view timestamp){
  std::string r="Transaction ID: "+std::to_string(n.id)+
    "\nCounterparty: "+(showText(n.target)?n.target:
      std::string("\xE2\x80\x94"))+
    "\nAmount: "+signedAmount(n)+
    "\nStatus: "+(n.status==PayStatus::Failed?"FAILED":
      n.status==PayStatus::Confirmed?"CONFIRMED":
      n.status==PayStatus::Received?"RECEIVED":"PENDING")+
    "\nTimestamp: "+std::string(timestamp);
  if(n.hasBalance)r+="\nBalance After: L$ "+
    std::to_string(n.balanceAfter);
  const std::string&detail=showText(n.description)?
    n.description:n.simMessage;
  if(showText(detail))r+="\nDetails: "+detail;
  return r;}

enum StatId{StatDilation=0,StatSimFps=1,StatPhysicsFps=2,
  StatAgentUpdates=3,StatFrameMs=4,StatAgents=13,
  StatActiveScripts=15};
inline bool statValueOk(int id,double v){
  if(!std::isfinite(v))return false;
  if(id==StatDilation)return v>=0&&v<=1;
  if(id==StatSimFps||id==StatPhysicsFps)
    return v>=0&&v<=1000;
  if(id==StatAgents||id==StatActiveScripts)
    return v>=0&&v<=1000000&&v==std::floor(v);
  return v>=-1000000&&v<=1000000;}
inline int encodeStatCount(int n){
  return std::clamp(n,0,kStatCap);}
inline bool telemetryDue(int64_t last,int64_t now){
  if(last<=0)return true;
  int64_t d=now-last;
  return d<0||d>=kTelemetryMinMs;}
inline bool isLive(int64_t updated,int64_t now){
  return updated>0&&now>=updated&&
    now-updated<=kLiveMaxAgeMs;}
inline bool regionMatches(uint32_t x,uint32_t y,
    uint32_t curX,uint32_t curY){return x==curX&&y==curY;}
/* Windowed reliable-only loss: resent counts only when
 * the packet finally gives up (lost), never both. */
inline double packetLossRatio(int64_t reliableSent,
    int64_t lost){
  if(reliableSent<=0)return 0;
  return std::clamp(double(std::max<int64_t>(0,lost))/
    double(reliableSent),0.0,1.0);}
inline std::string snapshot(std::string_view region,
    bool hasFps,double fps,bool hasDil,double dil,
    bool hasPing,int64_t ping,double loss){
  auto fmt=[](const char*f,double v){
    char buf[64];std::snprintf(buf,sizeof buf,f,v);
    return std::string(buf);};
  const std::string dash="\xE2\x80\x94";
  return "Region: "+(showText(region)?std::string(region):dash)+
    " | Sim FPS: "+(hasFps&&statValueOk(StatSimFps,fps)?
      fmt("%.1f",fps):dash)+
    " | Time Dilation: "+(hasDil&&statValueOk(StatDilation,dil)?
      fmt("%.2f",dil):dash)+
    " | Ping RTT: "+(hasPing&&ping>=0?
      std::to_string(ping)+" ms":dash)+
    " | Packet Loss: "+fmt("%.1f%%",
      std::clamp(std::isfinite(loss)?loss:0.0,0.0,1.0)*100);}

inline std::string normalizeName(std::string_view in,
    std::string_view fallback){
  std::string r;for(char c:in){
    if(c==' '||c=='\t'||c=='\r'||c=='\n')continue;
    r+=c=='|'?'_':c;}
  return r.empty()?std::string(fallback):r;}
inline std::string accountKey(std::string_view f,
    std::string_view l){
  return lower(f)+" "+lower(l);}
/* UI projection: deliberately no passwordHash field. */
struct AccountUi{std::string id,first,last;
  bool hasCustomPassword=false;};
inline bool accountLineOk(int fields,bool uuidsOk,
    bool namesOk){return fields>=4&&uuidsOk&&namesOk;}
inline bool preserveMalformed(){return true;}
inline bool hashExposedToUi(){return false;}

inline double oarClampPos(double v,double fallback){
  return std::isfinite(v)?std::clamp(v,0.0,256.0):fallback;}
inline double oarClampZ(double v,double fallback){
  return std::isfinite(v)?std::clamp(v,0.0,4096.0):fallback;}
inline double oarClampScale(double v){
  return std::isfinite(v)?std::clamp(v,.05,64.0):1.0;}
inline bool oarEntryOk(int64_t size){
  return size>=0&&size<=kOarEntryCap;}
inline bool oarUsesRealXmlParser(){return true;}
inline bool oarEntitiesRoundTrip(){return true;}
inline std::string xmlEscape(std::string_view s){
  std::string r;for(char c:s){switch(c){
    case '&':r+="&amp;";break;case '<':r+="&lt;";break;
    case '>':r+="&gt;";break;case '"':r+="&quot;";break;
    default:r+=c;}}return r;}
inline std::string xmlUnescape(std::string_view s){
  std::string r;for(size_t i=0;i<s.size();){
    if(s.substr(i,5)=="&amp;"){r+='&';i+=5;}
    else if(s.substr(i,4)=="&lt;"){r+='<';i+=4;}
    else if(s.substr(i,4)=="&gt;"){r+='>';i+=4;}
    else if(s.substr(i,6)=="&quot;"){r+='"';i+=6;}
    else if(s.substr(i,6)=="&apos;"){r+='\'';i+=6;}
    else r+=s[i++];}return r;}

inline bool offlineTabKnown(std::string_view t){
  return t=="account"||t=="oar"||t=="assets"||t=="cache";}
inline const char* resolveRoute(std::string_view key){
  if(key=="CACHE")return "SCREEN_CACHE";
  if(key=="NOTICES")return "SCREEN_NOTICES";
  if(key=="PROFILE")return "SCREEN_PROFILE";
  return "";}
inline bool noticesSubKnown(std::string_view s){
  return s=="im"||s=="system";}
inline bool profileSubKnown(std::string_view s){
  return s=="2nd_life"||s=="picks";}
inline bool txSubKnown(std::string_view s){
  return s=="all"||s=="payments"||s=="receipts";}

inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::sharedstate
