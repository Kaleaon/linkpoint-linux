/* Mirror cycle 564 harness: PR #538 EEP Settings. No sockets. */
#include "linkpoint_linux/EepSettings.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::eepsettings;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 538", kPr == 538);
  ck("cycle 564", kCycle == 564);
  ck("files 26", kFiles == 26);
  ck("additions 1987", kAdditions == 1987);
  ck("deletions 23", kDeletions == 23);
  ck("asset settings 56", kAssetSettings == 56);
  ck("timeout 30000", kTimeoutMs == 30000);
  ck("max concurrent 4", kMaxConcurrent == 4);
  ck("cache 2MiB", kMaxCacheBytes == 2097152);
  ck("day length default", kDefaultDayLength == 14400.0);
  ck("day offset default", kDefaultDayOffset == 57600.0);
  ck("strings 25", kStringCount == 25);
  ck("locales 9", kLocaleCount == 9);
  /* D1 fetcher */
  ck("query param", std::strcmp(queryParam(), "settings_id") == 0);
  ck("accept llsd", std::strcmp(acceptHeader(),
     "application/llsd+xml") == 0);
  ck("cache prefix", std::strcmp(cachePrefix(), "settings") == 0);
  ck("config ok", fetcherConfigOk(4, kMaxCacheBytes));
  ck("config zero concurrent rejected", !fetcherConfigOk(0, 1));
  ck("config zero bytes rejected", !fetcherConfigOk(4, 0));
  ck("config negative rejected", !fetcherConfigOk(-1, -5));
  ck("cap https ok", capabilityOk("https://sim.example/cap"));
  ck("cap blank rejected", !capabilityOk("  "));
  ck("cap junk rejected", !capabilityOk("ViewerAsset"));
  ck("zero uuid rejected",
     !assetIdOk("00000000-0000-0000-0000-000000000000"));
  ck("empty uuid rejected", !assetIdOk(""));
  ck("real uuid ok",
     assetIdOk("123e4567-e89b-12d3-a456-426614174000"));
  ck("estimate sky", estimateBytes(Kind::Sky, 0) == 2048);
  ck("estimate water", estimateBytes(Kind::Water, 0) == 1024);
  ck("estimate day 1 frame",
     estimateBytes(Kind::DayCycle, 0) == 1024 + 2048);
  ck("estimate day 4 frames",
     estimateBytes(Kind::DayCycle, 4) == 1024 + 4 * 2048);
  ck("missing viewerasset msg", std::string(missingViewerAsset())
     .find("ViewerAsset") != std::string::npos);
  /* D2 parser */
  ck("type sky", kindFromType(" sky ") == Kind::Sky);
  ck("type SKY upper", kindFromType("SKY") == Kind::Sky);
  ck("type water", kindFromType("Water") == Kind::Water);
  ck("type daycycle", kindFromType("daycycle") == Kind::DayCycle);
  ck("type day_cycle", kindFromType("day_cycle") == Kind::DayCycle);
  ck("type junk unknown", kindFromType("material") == Kind::Unknown);
  ck("infer frames", inferKind({"frames"}) == Kind::DayCycle);
  ck("infer tracks only", inferKind({"tracks"}) == Kind::DayCycle);
  ck("infer water fog", inferKind({"water_fog_color"}) == Kind::Water);
  ck("infer water camel", inferKind({"waterFogColor"}) == Kind::Water);
  ck("infer sky sunlight", inferKind({"sunlight_color"}) == Kind::Sky);
  ck("infer sky horizon", inferKind({"blueHorizon"}) == Kind::Sky);
  ck("infer none unknown", inferKind({"name"}) == Kind::Unknown);
  ck("sky params ok", payloadAcceptable(Kind::Sky,
     {"type", "name", "sunlight_color"}, false, false));
  ck("sky type-only rejected", !payloadAcceptable(Kind::Sky,
     {"type"}, false, false));
  ck("sky type+name rejected (defect fix)",
     !payloadAcceptable(Kind::Sky, {"type", "name"}, false, false));
  ck("water type+name rejected", !payloadAcceptable(Kind::Water,
     {"type", "name"}, false, false));
  ck("day frames ok", payloadAcceptable(Kind::DayCycle,
     {"type"}, true, false));
  ck("day tracks ok", payloadAcceptable(Kind::DayCycle,
     {"type"}, false, true));
  ck("day empty rejected", !payloadAcceptable(Kind::DayCycle,
     {"type", "name"}, false, false));
  ck("unknown rejected", !payloadAcceptable(Kind::Unknown,
     {"x"}, true, true));
  ck("default sky name",
     sanitiseName("  ", Kind::Sky) == "Linkpoint Sky");
  ck("default water name",
     sanitiseName("", Kind::Water) == "Linkpoint Water");
  ck("default day name",
     sanitiseName("", Kind::DayCycle) == "Linkpoint Day Cycle");
  ck("name kept", sanitiseName("Alpine Dawn", Kind::Sky) ==
     "Alpine Dawn");
  ck("name control stripped",
     sanitiseName("A\x01" "B", Kind::Sky) == "AB");
  ck("positive finite", positiveFinite(100.0, 14400.0) == 100.0);
  ck("positive finite zero fallback",
     positiveFinite(0.0, 14400.0) == 14400.0);
  ck("positive finite nan fallback",
     positiveFinite(NAN, 14400.0) == 14400.0);
  ck("finite offset kept", finiteOrDefault(-5.0, 57600.0) == -5.0);
  ck("offset normalised wrap",
     std::fabs(normaliseOffset(57600.0, 14400.0)) < 1e-9);
  ck("offset normalised negative",
     std::fabs(normaliseOffset(-3600.0, 14400.0) - 10800.0) < 1e-9);
  ck("offset normalised in range",
     std::fabs(normaliseOffset(3600.0, 14400.0) - 3600.0) < 1e-9);
  /* D3 local apply */
  ApplyInput in;
  ck("local ok", applyLocalDecision(in) == ApplyResult::Ok);
  in.canSetEnvBefore = false;
  ck("local rlva before", applyLocalDecision(in) ==
     ApplyResult::RlvaBlocked);
  in.canSetEnvBefore = true; in.canSetEnvAfterFetch = false;
  ck("local rlva after fetch", applyLocalDecision(in) ==
     ApplyResult::RlvaBlocked);
  in.canSetEnvAfterFetch = true; in.canSetEnvAtInstall = false;
  ck("local rlva at install", applyLocalDecision(in) ==
     ApplyResult::RlvaBlocked);
  in.canSetEnvAtInstall = true; in.hasViewerAsset = false;
  ck("local no cap", applyLocalDecision(in) ==
     ApplyResult::NoViewerAsset);
  ck("rlva notice exact", std::strcmp(rlvaNotice(),
     "Environment changes are restricted by RLVa") == 0);
  ck("sky replaces sky only", replacedSlots(Kind::Sky) == 1);
  ck("water replaces water only", replacedSlots(Kind::Water) == 2);
  ck("day replaces cycle", replacedSlots(Kind::DayCycle) == 4);
  ck("sky preserves water", preservesOpposite(Kind::Sky));
  ck("water preserves sky", preservesOpposite(Kind::Water));
  ck("day preserves neither", !preservesOpposite(Kind::DayCycle));
  /* D4 grid apply */
  ApplyInput g; g.parcelLocalId = 12;
  ck("grid parcel ok", applyGridDecision(g) == ApplyResult::Ok);
  ck("parcel url", parcelUrl("https://x/ExtEnvironment", 12) ==
     "https://x/ExtEnvironment?parcelid=12");
  ck("region url bare", parcelUrl("https://x/E", -2) == "https://x/E");
  g.connected = false;
  ck("grid disconnected", applyGridDecision(g) ==
     ApplyResult::NotConnected);
  g.connected = true; g.hasExtEnvironment = false;
  ck("grid no ext cap before fetch", applyGridDecision(g) ==
     ApplyResult::NoExtEnvironment);
  g.hasExtEnvironment = true; g.parcelLocalId = -1;
  ck("grid bad parcel", applyGridDecision(g) ==
     ApplyResult::BadParcel);
  g.parcelLocalId = 12; g.confirmed = false;
  ck("grid unconfirmed", applyGridDecision(g) ==
     ApplyResult::Unconfirmed);
  g.confirmed = true; g.canSetEnvAtInstall = false;
  ck("grid rlva recheck", applyGridDecision(g) ==
     ApplyResult::RlvaBlocked);
  ck("grid success parcel", gridSuccess(true) ==
     "Applied EEP environment to parcel");
  ck("grid success region", gridSuccess(false) ==
     "Applied EEP environment to region");
  ck("grid http failure", gridHttpFailure(403) ==
     "ExtEnvironment update failed (HTTP 403)");
  /* D5 inventory */
  ck("flags 0 sky", inferFromFlags(0) == Kind::Sky);
  ck("flags 1 water", inferFromFlags(1) == Kind::Water);
  ck("flags 2 day", inferFromFlags(2) == Kind::DayCycle);
  ck("flags high bits masked", inferFromFlags(0x100 | 1) ==
     Kind::Water);
  ck("flags 3 unknown not sky", inferFromFlags(3) == Kind::Unknown);
  ck("flags 255 unknown", inferFromFlags(255) == Kind::Unknown);
  Item a; a.id = "1"; a.name = "Lagoon"; a.effectiveType = 56;
  a.assetId = "aa"; a.flags = 1;
  ck("cached kind wins", inferKind(a, true, Kind::Sky) == Kind::Sky);
  ck("uncached flags kind", inferKind(a, false, Kind::Sky) ==
     Kind::Water);
  Item b; b.id = "2"; b.name = "alpine"; b.effectiveType = 56;
  b.assetId = "bb"; b.description = "Dawn sky";
  Item c; c.id = "3"; c.name = "Texture"; c.effectiveType = 0;
  c.assetId = "cc";
  Item d; d.id = "4"; d.name = "Alpine copy"; d.effectiveType = 56;
  d.assetId = "bb";
  Item e; e.id = "5"; e.name = "Trashed"; e.effectiveType = 56;
  e.assetId = "ee"; e.inTrash = true;
  auto all = collectSettings({a, b, c, d, e}, "");
  ck("collect settings only+trash+dedupe", all.size() == 2);
  ck("collect sorted by name", all[0].name == "alpine" &&
     all[1].name == "Lagoon");
  ck("collect query desc", collectSettings({a, b}, "dawn").size() == 1);
  ck("collect query case", collectSettings({a, b}, "LAGOON").size() == 1);
  ck("collect query miss", collectSettings({a, b}, "zzz").empty());
  ck("collect include trash",
     collectSettings({e}, "", false).size() == 1);
  /* D6 picker */
  ck("filter all sky", filterMatches(Filter::All, Kind::Sky));
  ck("filter all unknown hidden",
     !filterMatches(Filter::All, Kind::Unknown));
  ck("filter sky", filterMatches(Filter::Sky, Kind::Sky) &&
     !filterMatches(Filter::Sky, Kind::Water));
  ck("filter day", filterMatches(Filter::DayCycle, Kind::DayCycle));
  ck("active phototools", isActive("aa", "aa", ""));
  ck("active fixed", isActive("aa", "", "aa"));
  ck("active none", !isActive("aa", "bb", "cc"));
  ck("active zero never", !isActive(
     "00000000-0000-0000-0000-000000000000", 
     "00000000-0000-0000-0000-000000000000", ""));
  ck("preset chip no active", presetChipSelected(false, true));
  ck("preset chip suppressed by active",
     !presetChipSelected(true, true));
  ck("row enabled", rowEnabled(false, false));
  ck("row rlva disabled", !rowEnabled(true, false));
  ck("row loading disabled", !rowEnabled(false, true));
  ck("filter tag day", std::strcmp(filterTag(Filter::DayCycle),
     "my_environments_filter_day_cycle") == 0);
  ck("supporting breadcrumb",
     supportingLine("Sky", "Environments").find("Environments") !=
     std::string::npos);
  ck("supporting no breadcrumb no dot",
     supportingLine("Sky", "") == "Sky");
  /* D7 actions */
  ck("action local visible",
     actionVisible(Action::ApplyLocal, true, false));
  ck("action parcel needs parcel",
     !actionVisible(Action::ApplyParcel, true, false) &&
     actionVisible(Action::ApplyParcel, true, true));
  ck("action caps gate",
     !actionVisible(Action::OpenEditor, false, true));
  ck("action local rlva disabled",
     !actionEnabled(Action::ApplyLocal, true));
  ck("action shared rlva disabled",
     !actionEnabled(Action::UseShared, true));
  ck("use shared gated whole", !useSharedAllowed(true) &&
     useSharedAllowed(false));
  ck("confirm body", confirmBody("Alpine", "My Parcel") ==
     "Apply \"Alpine\" to My Parcel? Visitors on this parcel "
     "will see this environment.");
  PendingEditor p; p.hasItem = true; p.open = true;
  ck("pending item consume once", p.consumeItem() && !p.consumeItem());
  ck("pending open consume once", p.consumeOpen() && !p.consumeOpen());
  /* ABI */
  std::int64_t v = 0;
  ck("abi const pr", lp_c564_eep_constant(0, &v) == LP_OK && v == 538);
  ck("abi const cycle", lp_c564_eep_constant(1, &v) == LP_OK && v == 564);
  ck("abi const asset", lp_c564_eep_constant(2, &v) == LP_OK && v == 56);
  ck("abi const bad", lp_c564_eep_constant(99, &v) != LP_OK);
  ck("abi const null", lp_c564_eep_constant(0, nullptr) != LP_OK);
  const char* s = nullptr;
  ck("abi string header", lp_c564_eep_string(0, &s) == LP_OK &&
     std::string(s).find("EepSettings.h") != std::string::npos);
  ck("abi string harness", lp_c564_eep_string(1, &s) == LP_OK &&
     std::string(s) == "eep_settings_harness");
  ck("abi string bad", lp_c564_eep_string(99, &s) != LP_OK);
  std::int32_t dec = 0;
  ck("abi decision fetcher", lp_c564_eep_decision(0, &dec) == LP_OK && dec == 1);
  ck("abi decision parser", lp_c564_eep_decision(1, &dec) == LP_OK && dec == 1);
  ck("abi decision apply", lp_c564_eep_decision(2, &dec) == LP_OK && dec == 1);
  ck("abi decision picker", lp_c564_eep_decision(3, &dec) == LP_OK && dec == 1);
  ck("abi decision bad", lp_c564_eep_decision(99, &dec) != LP_OK);
  std::int32_t ok = 0;
  ck("abi plan ok", lp_c564_eep_plan(1,1,1,1,1,1,1,1,1,1,&ok) == LP_OK && ok == 1);
  ck("abi plan missing", lp_c564_eep_plan(1,1,1,1,1,1,1,1,1,0,&ok) == LP_OK && ok == 0);
  ck("planOk direct", planOk(1,1,1,1,1,1,1,1,1,1));
  printf("%d failures\n", fails);
  return fails ? 1 : 0;
}
