/* Mirror cycle 565: Android PR #573 "test(app): add layered
 * Robolectric Compose UI tests and GMD instrumentation suite".
 * Qt-free exact contract, Linux desktop (C++ + Qt6, keyboard-first,
 * XDG). Origin merge 16c066df4497cf47fbd6687eb3d7c5b2b345c194,
 * head 73e314cbbe56135592a8302557fb07b2c1168d2b, base
 * 8e18e321e893e6dbc768fb58817c50c4db952c19, 17 files +4040/-295,
 * read exact via PAT gh.py pulls/573+files GH_LIMIT=5000000.
 * Also landed since #538, queued not folded: #540 shared-state
 * kit/SimStats, #537 wearable UDP persistence. Credits: SLURL
 * desktop handlers, ChatLinks, DesignTokens pipboy/swiss,
 * build_manifest/version_metadata harnesses. Qt6 wiring + base
 * linux .so U-66 pending, contract-only labelled. Camera-
 * bookmark + Linux #549 (c557) still owed separately.
 *
 * D-C565-1 layers: origin pairs fast JVM Robolectric Compose
 * tests (sdk=35, TestLinkpointApp) with Gradle Managed Device
 * pixel6Api34Atd (Pixel 6, API 34, aosp-atd, swiftshader) +
 * native JNI smoke. Linux translation, never a copy: L1 headless
 * Qt Test under QT_QPA_PLATFORM=offscreen (widgets/QML, AT-SPI
 * semantics tree), L2 compositor instrumentation under Xvfb /
 * headless Weston (real X11/Wayland, keyboard focus, D-Bus
 * second-instance activation), L3 native .so smoke (dlopen +
 * dlsym + lifecycle, Vulkan lavapipe), L4 live OpenSim gate
 * separate. A test needing network/socket belongs ONLY to L4;
 * L1-L3 are hermetic. Unavailable layer is an explicit failure
 * in CI, never a silent pass (origin preflight skip is the one
 * sanctioned skip, D-C565-8).
 * D-C565-2 testable app seam: origin makes LinkpointApp open,
 * extracts protected open initNativeGraphics() (Filament.init +
 * MobileMaterialCompiler) and TestLinkpointApp no-ops it while
 * bugReporter/host/Coil stay wired. Linux: LinkpointApplication
 * initNativeGraphics() virtual; TestApplication overrides to
 * no-op (no Filament/Vulkan, no base .so load) while prefs,
 * bug reporter, image cache and host stay wired. Production
 * MUST init; test MUST NOT; services wired in both.
 * D-C565-3 pinned offline deps: robolectric 4.14.1, android-all
 * 15-robolectric-12650502-i7 via robolectricSdk configuration +
 * prepareRobolectricDependencies Sync + offline arg provider
 * (-Drobolectric.offline=true, dependency.dir), androidx test
 * core-ktx 1.6.1 / ext-junit 1.2.1 / runner 1.6.2 / rules 1.6.1,
 * compose ui-test-junit4 + ui-test-manifest (debug), strict
 * dependency verification (keyring+metadata). Linux: Qt6/CMake
 * FetchContent or system packages pinned exact (no latest, no
 * +/range), prepared into build dir before test run, tests run
 * offline (no download at test time), checksums verified.
 * unitTests includeAndroidResources+returnDefaultValues, heap
 * 2g, forks cores/2 min 1, timeout 5min -> Linux: resources
 * (.qm/.desktop/icons) on the test path, stub defaults labelled,
 * per-harness timeout, parallel ctest bounded.
 * D-C565-4 deep-link tests: MainActivity startup, secondlife://
 * and https://maps.secondlife.com/secondlife/ SLURLs route into
 * Prefs.startLocation, PresenceWidgetDeepLink -> PEOPLE /
 * PeopleHubTab.FRIENDS, onNewIntent voice routing. Linux:
 * .desktop MimeType=x-scheme-handler/secondlife;sl;hop, argv
 * %u on first launch, D-Bus activation (second instance) for
 * subsequent links incl. voice action; startLocation persisted
 * in XDG config. Hardened: other schemes, embedded credentials,
 * control chars and oversize links rejected, never persisted.
 * D-C565-5 login UI semantics: LinkpointApp(host)+LoginScreen
 * via createComposeRule, semantics, credential text input,
 * password visibility toggle, live layout-pack chrome switch
 * pipboy->swiss. Linux: Qt Test keyClicks keyboard-first,
 * accessibleName/role on every control (AT-SPI), password
 * echoMode Password by default, toggle is explicit and
 * re-masks on focus loss, layout-pack switch preserves typed
 * credentials + focus and never submits.
 * D-C565-6 manifest components: origin instrumentation covers
 * app, MainActivity+Compose+SLURL, ViewerService,
 * LocalGridService, McpBridgeService, voice/chat receivers
 * (RemoteInput), mute/away tiles, PresenceGlanceWidgetReceiver,
 * FileProvider shared/updates/bug_reports. Linux equivalents:
 * linkpoint.desktop (Exec %u, handlers), D-Bus service file,
 * systemd --user units for local-grid/MCP bridge (opt-in),
 * notification actions (reply/mute/away) via
 * org.freedesktop.Notifications, XDG data dirs
 * shared/updates/bug_reports with traversal-proof joins.
 * D-C565-7 native smoke: NativeTextureCompressor.isAvailable +
 * compressMipChain ASTC_4X4/ETC2_EAC_RGBA8/ETC2_RGB8,
 * liblinkpoint_voice_apm.so load + symbol probe + audio
 * factory lifecycle. Linux: base linuxX64/linuxArm64 .so +
 * voice APM .so dlopen(RTLD_NOW), required symbols probed,
 * texture mip-chain byte sizes exact per format, factory
 * create/destroy idempotent, unavailable reported as
 * unavailable (U-66) never faked as pass.
 * D-C565-8 CI gate: app-instrumentation job (needs preflight,
 * ubuntu, timeout 60min, KVM chmod if present, JDK21, SDK37,
 * cache read-only on PR, --dependency-verification=strict,
 * JUnit report always) + required context "verify / Android
 * App Instrumentation & JNI Tests" in ruleset + guardrails;
 * docs-only preflight skip still reports. Linux: required
 * ctest layers L1+L3 every PR, L2 under Xvfb/Weston, lavapipe
 * software Vulkan, cache read-only on PR, report always
 * uploaded, skip only when preflight proves no app/core change
 * and skip is reported as skipped, not passed.
 * Defects NOT copied: silent layer skip, runtime dep download,
 * unpinned versions, test app skipping service wiring, deep
 * link persisting unvalidated input, password shown by
 * default, native-unavailable counted as pass. */
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::layeredtest {
inline constexpr int kPr = 573, kCycle = 565, kFiles = 17;
inline constexpr int kAdditions = 4040, kDeletions = 295;
inline constexpr int kRobolectricSdk = 35, kManagedApi = 34;
inline constexpr int kCiTimeoutMin = 60, kUnitTimeoutMin = 5;
inline constexpr int kUnitHeapGb = 2, kDecisions = 8;
inline constexpr const char* kRobolectric = "4.14.1";
inline constexpr const char* kAndroidAll =
    "15-robolectric-12650502-i7";
inline constexpr const char* kManagedDevice = "pixel6Api34Atd";
inline constexpr const char* kRequiredContext =
    "verify / Android App Instrumentation & JNI Tests";
inline constexpr const char* kLinuxPlatform = "offscreen";

/* D-C565-1 layers */
enum class Layer { HeadlessUi, Compositor, NativeSmoke, LiveGate };
inline Layer layerFor(bool needsDisplay, bool needsNative,
                      bool needsNetwork) {
  if (needsNetwork) return Layer::LiveGate;
  if (needsNative) return Layer::NativeSmoke;
  if (needsDisplay) return Layer::Compositor;
  return Layer::HeadlessUi;
}
inline bool hermetic(Layer l) { return l != Layer::LiveGate; }
enum class Verdict { Pass, Fail, SkippedPreflight, Unavailable };
inline Verdict verdict(bool ran, bool ok, bool preflightNoChange,
                       bool layerAvailable) {
  if (!layerAvailable)
    return preflightNoChange ? Verdict::SkippedPreflight
                             : Verdict::Unavailable;
  if (!ran) return Verdict::Fail; /* silent skip is a failure */
  return ok ? Verdict::Pass : Verdict::Fail;
}
inline bool countsAsPass(Verdict v) { return v == Verdict::Pass; }

/* D-C565-2 app seam */
struct AppSeam { bool testSkipsNative, prodInitsNative,
                 servicesWired, testLoadsBaseSo; };
inline bool seamOk(const AppSeam& s) {
  return s.testSkipsNative && s.prodInitsNative &&
         s.servicesWired && !s.testLoadsBaseSo;
}

/* D-C565-3 pinned offline deps */
inline bool isPinnedVersion(std::string_view v) {
  if (v.empty() || v == "latest" || v == "+") return false;
  bool digit = false;
  for (char c : v) {
    if (c >= '0' && c <= '9') digit = true;
    else if (!(c>='a'&&c<='z') && c != '.' && c != '-' && c != '_') return false;
  }
  return digit;
}
struct DepPlan { bool pinned, preparedBeforeRun, offlineAtRun,
                 checksumsVerified, downloadsAtRun; };
inline bool depPlanOk(const DepPlan& d) {
  return d.pinned && d.preparedBeforeRun && d.offlineAtRun &&
         d.checksumsVerified && !d.downloadsAtRun;
}
inline int parallelForks(int cores) {
  int f = cores / 2; return f < 1 ? 1 : f;
}

/* D-C565-4 deep links */
enum class LinkKind { Slurl, MapsSlurl, PresenceFriends, Voice,
                      Rejected };
struct Link { LinkKind kind; std::string startLocation; };
inline bool hasControl(std::string_view s) {
  for (unsigned char c : s) if (c < 0x20 || c == 0x7f) return true;
  return false;
}
inline Link routeLink(std::string_view url) {
  if (url.empty() || url.size() > 2048 || hasControl(url))
    return {LinkKind::Rejected, ""};
  auto cred = url.find("://");
  if (cred != std::string_view::npos) {
    auto slash = url.find('/', cred + 3);
    auto at = url.find('@', cred + 3);
    if (at != std::string_view::npos &&
        (slash == std::string_view::npos || at < slash))
      return {LinkKind::Rejected, ""};
  }
  constexpr std::string_view kSl = "secondlife://";
  constexpr std::string_view kMaps =
      "https://maps.secondlife.com/secondlife/";
  if (url.rfind(kSl, 0) == 0) {
    std::string_view rest = url.substr(kSl.size());
    if (rest.empty()) return {LinkKind::Rejected, ""};
    if (rest == "app/presence/friends")
      return {LinkKind::PresenceFriends, ""};
    if (rest == "app/voice") return {LinkKind::Voice, ""};
    return {LinkKind::Slurl, std::string(rest)};
  }
  if (url.rfind(kMaps, 0) == 0) {
    std::string_view rest = url.substr(kMaps.size());
    if (rest.empty()) return {LinkKind::Rejected, ""};
    return {LinkKind::MapsSlurl, std::string(rest)};
  }
  return {LinkKind::Rejected, ""};
}
inline bool persistsStartLocation(LinkKind k) {
  return k == LinkKind::Slurl || k == LinkKind::MapsSlurl;
}

/* D-C565-5 login UI semantics */
struct LoginUi { std::string user, password, pack = "pipboy";
                 bool passwordVisible = false, submitted = false;
                 bool focusOnPassword = false; };
inline LoginUi togglePassword(LoginUi s) {
  s.passwordVisible = !s.passwordVisible; return s;
}
inline LoginUi focusLost(LoginUi s) {
  s.passwordVisible = false; s.focusOnPassword = false; return s;
}
inline LoginUi switchPack(LoginUi s, std::string pack) {
  s.pack = std::move(pack); return s; /* input+focus preserved */
}
inline bool loginSemanticsOk(const LoginUi& s, bool namedControls,
                             bool keyboardReachable) {
  return namedControls && keyboardReachable && !s.submitted;
}

/* D-C565-6 manifest components / XDG dirs */
inline bool xdgSubdirOk(std::string_view name) {
  return name == "shared" || name == "updates" ||
         name == "bug_reports";
}
inline bool safeJoin(std::string_view sub, std::string_view file) {
  if (!xdgSubdirOk(sub) || file.empty()) return false;
  if (file.front() == '/' || hasControl(file)) return false;
  return file.find("..") == std::string_view::npos &&
         file.find('/') == std::string_view::npos;
}
struct Components { bool desktop, dbus, systemdUnits,
                    notificationActions, xdgDirs; };
inline bool componentsOk(const Components& c) {
  return c.desktop && c.dbus && c.systemdUnits &&
         c.notificationActions && c.xdgDirs;
}

/* D-C565-7 native smoke */
enum class TexFormat { Astc4x4, Etc2EacRgba8, Etc2Rgb8 };
inline int blockBytes(TexFormat f) {
  return f == TexFormat::Etc2Rgb8 ? 8 : 16;
}
inline int64_t mipBytes(TexFormat f, int w, int h) {
  if (w <= 0 || h <= 0) return -1;
  int64_t total = 0;
  while (true) {
    int bw = (w + 3) / 4, bh = (h + 3) / 4;
    total += int64_t(bw) * bh * blockBytes(f);
    if (w == 1 && h == 1) break;
    w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1;
  }
  return total;
}
struct NativeSmoke { bool loaded, symbolsOk, lifecycleOk,
                     available; };
inline Verdict nativeVerdict(const NativeSmoke& n) {
  if (!n.available) return Verdict::Unavailable; /* U-66 honest */
  return (n.loaded && n.symbolsOk && n.lifecycleOk)
             ? Verdict::Pass : Verdict::Fail;
}

/* D-C565-8 CI gate */
struct CiGate { bool preflight, requiredContext, reportAlways,
                cacheReadOnlyOnPr, strictVerification,
                softwareGpu; int timeoutMin; };
inline bool ciGateOk(const CiGate& g, bool isPr) {
  return g.preflight && g.requiredContext && g.reportAlways &&
         g.strictVerification && g.softwareGpu &&
         g.timeoutMin == kCiTimeoutMin &&
         (!isPr || g.cacheReadOnlyOnPr);
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::layeredtest
