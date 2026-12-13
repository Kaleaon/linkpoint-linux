/* CockpitSplit.h — mirror cycle 548 (Linux leg).
 * Target: Android PR #353 "Fix split cockpit routing, badges,
 * voice status, and shell chrome", merge
 * 685a4ab47d96b89d561a1e47a53b53b75c1a153f, head
 * bc7d1fff83d5f8816c5c3271c8dace9bbab373bd, base
 * bfc2a50d3709cd1995047a3cbf16829ca5e51e1e, 9 files +280/-15,
 * read exact via PAT gh.py pulls/353+files (GH_LIMIT=1000000,
 * uppercase).
 *
 * Android semantics (exact): SplitCockpitPane.SEARCH now routes
 * to GridSearchScreen(host) (was AreaSearchPanel padded box);
 * OBJECTS keeps AreaSearchPanel(host) in a 10dp padded box, and
 * WorldScreen world_area_search_chip opens OBJECTS (was SEARCH)
 * when docked, else onOpenMoreDestination("AREA_SEARCH").
 * SplitCockpitPane.badgeCount maps CHAT->Tab.CHAT and
 * PEOPLE->Tab.PEOPLE from LocalTabBadges, else/missing 0.
 * ThemedHudChip gains optional trailingContent (RowScope slot
 * after the label); docked tabs render a CircleShape badge pill
 * (min 16x16dp, padding 4x1dp, 9sp/11sp bold labelSmall,
 * clearAndSetSemantics, tag split_pane_tab_badge_<pane>) when
 * formatShellBadgeCount is non-null, selected primary/onPrimary
 * else primaryContainer/onPrimaryContainer, with plural
 * R.plurals.shell_tab_unread_count stateDescription only when
 * count>0. Cockpit reopen: !zen && width>=840dp &&
 * !splitCockpitEnabled shows themed ThemedHudChip (label
 * "Cockpit", ViewSidebar icon, a11y "Open split-screen
 * cockpit", tag split_cockpit_expand, min 48x48dp, centre-end,
 * 8dp padding) replacing unthemed FilledTonalIconButton; click
 * enables the cockpit. HeaderActionIcons gains global voice
 * status when host!=null, reading host.session.voice state /
 * participants / microphoneMuted / listenOnly / moderatorMuted /
 * pttEnabled / pttActive plus activeVoiceChannelLabel:
 * label IDLE|CLOSED idle, CONNECTING joining, CLOSING leaving,
 * FAILED error; CONNECTED precedence activeCallLabel(non-blank)
 * > moderatorMuted > listenOnly > pttEnabled&&!pttActive >
 * speakers>0 live-count > micMuted > live. Icon CONNECTED:
 * call-label Call, else mic/listen/mod/ptt-inactive MicOff,
 * else Mic; CONNECTING GraphicEq; else RecordVoiceOver.
 * Inline button only when !collapseSecondary (tag
 * topbar_voice_status_button, min 48x48dp, 22dp icon, 1dp
 * border, 2dp end padding, CD "Voice controls", state=label;
 * live=CONNECTED&&!mic&&!listen&&!mod&&(!ptt||pttActive) ->
 * primaryContainer/primary/onPrimaryContainer, FAILED ->
 * errorContainer/error/onErrorContainer, else
 * surface/outlineVariant/onSurfaceVariant); overflow entry
 * "Voice (%1$s)" tag topbar_voice_status_menu_item first in
 * overflowActions when host!=null; both open VoiceControlsSheet
 * in ModalBottomSheet (tag topbar_voice_controls_sheet,
 * skipPartiallyExpanded, surfaceContainerLow, 12dp horizontal /
 * 24dp bottom padding). PipBoyConsoleShell passes
 * hideBottomBarOnWide=false so shell_pipboy_telemetry_bar stays
 * on wide screens (IME hiding kept). Win95ClassicShell menu
 * Text gets Modifier.weight(1f), maxLines 1, Ellipsis, beside
 * HeaderActionIcons. New strings shell_root_split_cockpit_
 * label / shell_root_voice_status_cd / shell_root_voice_
 * menu_item.
 *
 * Credits: c434 badge label cap, c348 navchrome, c346/c347
 * worldscreen dispatch/chrome, c526/c546 voice. No prior Linux
 * cockpit-split contract. Linux translation (Qt parameters,
 * not a copy): QDockWidget/QSplitter cockpit beside the
 * viewport in a resizable main window, QTabBar dock tabs with
 * badge pills, View-menu + toolbar toggle, header QToolBar
 * voice action + overflow QMenu, voice controls as a dockable
 * panel/dialog, AT-SPI name+description once from the owner
 * window, mouse+keyboard focus order. Contract only: Qt6,
 * base linux .so and live grid are U-66 pending, labelled.
 * Base untouched (U-67).
 */
#pragma once
#include <cstdint>
#include <map>
#include <string>

namespace linkpoint::cockpitsplit {

inline constexpr int32_t kPrNumber = 353;
inline constexpr int32_t kPrFiles = 9;
inline constexpr int32_t kPrAdd = 280;
inline constexpr int32_t kPrDel = 15;
inline constexpr int32_t kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "685a4ab47d96b89d561a1e47a53b53b75c1a153f";
inline constexpr const char* kHeadSha =
    "bc7d1fff83d5f8816c5c3271c8dace9bbab373bd";
inline constexpr const char* kBaseSha =
    "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e";

/* D-C548-1 exact constants / tags / strings. */
inline constexpr int32_t kWideBreakpointDp = 840;
inline constexpr int32_t kReopenMinDp = 48;
inline constexpr int32_t kReopenPaddingDp = 8;
inline constexpr int32_t kBadgeMinDp = 16;
inline constexpr int32_t kBadgePadHDp = 4;
inline constexpr int32_t kBadgePadVDp = 1;
inline constexpr int32_t kBadgeFontSp = 9;
inline constexpr int32_t kBadgeLineSp = 11;
inline constexpr int32_t kPanePaddingDp = 10;
inline constexpr int32_t kVoiceButtonMinDp = 48;
inline constexpr int32_t kVoiceIconDp = 22;
inline constexpr int32_t kVoiceBorderDp = 1;
inline constexpr int32_t kVoiceEndPadDp = 2;
inline constexpr int32_t kVoiceSheetPadHDp = 12;
inline constexpr int32_t kVoiceSheetPadBottomDp = 24;
inline constexpr const char* kReopenTag = "split_cockpit_expand";
inline constexpr const char* kVoiceButtonTag =
    "topbar_voice_status_button";
inline constexpr const char* kVoiceMenuTag =
    "topbar_voice_status_menu_item";
inline constexpr const char* kVoiceSheetTag =
    "topbar_voice_controls_sheet";
inline constexpr const char* kCockpitLabel = "Cockpit";
inline constexpr const char* kOpenCockpitA11y =
    "Open split-screen cockpit";
inline constexpr const char* kVoiceCd = "Voice controls";
inline constexpr const char* kVoiceMenuFormat = "Voice (%1$s)";
inline constexpr const char* kAreaSearchDest = "AREA_SEARCH";
inline constexpr const char* kTelemetryTag =
    "shell_pipboy_telemetry_bar";

/* D-C548-2 pane routing: SEARCH is grid search, OBJECTS is
 * area search — never the same surface. */
enum class Pane { Chat, People, Inventory, Map, Search,
                  Outfits, Voice, Objects, Parcel, Sound };
enum class Surface { PeopleHub, Inventory, Map, GridSearch,
                     Outfits, VoiceControls, AreaSearch,
                     ParcelAdmin, Sound, Chat };
inline Surface routeFor(Pane p) {
  switch (p) {
    case Pane::Search: return Surface::GridSearch;
    case Pane::Objects: return Surface::AreaSearch;
    case Pane::People: return Surface::PeopleHub;
    case Pane::Inventory: return Surface::Inventory;
    case Pane::Map: return Surface::Map;
    case Pane::Outfits: return Surface::Outfits;
    case Pane::Voice: return Surface::VoiceControls;
    case Pane::Parcel: return Surface::ParcelAdmin;
    case Pane::Sound: return Surface::Sound;
    case Pane::Chat: return Surface::Chat;
  }
  return Surface::Chat;
}
inline bool panePadded(Pane p) {
  return p == Pane::Voice || p == Pane::Objects;
}
struct AreaChipRoute { bool docked; Pane pane;
                       const char* destination; };
inline AreaChipRoute worldAreaSearchChip(bool docked,
                                         bool hasCallback) {
  if (docked && hasCallback)
    return {true, Pane::Objects, ""};
  return {false, Pane::Objects, kAreaSearchDest};
}

/* D-C548-3 badges: CHAT/PEOPLE only, missing 0, negative
 * clamped (defect not copied), label capped 99+ (c434),
 * state description only when count>0, badge decorative. */
enum class Tab { Chat, People, Other };
inline int32_t badgeCount(Pane p,
                          const std::map<Tab, int32_t>& b) {
  int32_t v = 0;
  if (p == Pane::Chat) { auto it = b.find(Tab::Chat);
    if (it != b.end()) v = it->second; }
  else if (p == Pane::People) { auto it = b.find(Tab::People);
    if (it != b.end()) v = it->second; }
  return v < 0 ? 0 : v;
}
inline std::string badgeLabel(int32_t count) {
  if (count <= 0) return "";
  if (count > 99) return "99+";
  return std::to_string(count);
}
inline bool badgeShown(int32_t count) {
  return !badgeLabel(count).empty();
}
inline std::string badgeStateDescription(int32_t count) {
  if (count <= 0) return "";
  return count == 1 ? "1 unread" :
      std::to_string(count) + " unread";
}
enum class BadgeTone { SelectedPrimary, PrimaryContainer };
inline BadgeTone badgeTone(bool selected) {
  return selected ? BadgeTone::SelectedPrimary
                  : BadgeTone::PrimaryContainer;
}
inline std::string badgeTag(Pane p) {
  const char* n = p == Pane::Chat ? "chat" :
      p == Pane::People ? "people" :
      p == Pane::Search ? "search" :
      p == Pane::Objects ? "objects" : "other";
  return std::string("split_pane_tab_badge_") + n;
}

/* D-C548-4 reopen control gating. */
inline bool reopenShown(bool zen, int32_t widthDp,
                        bool cockpitEnabled) {
  return !zen && widthDp >= kWideBreakpointDp &&
         !cockpitEnabled;
}

/* D-C548-5 voice label/icon resolution. Label precedence is
 * Android-exact; muted facts stay separately exposed so a
 * call label never masks mute state (defect not copied). */
enum class VoiceState { Idle, Connecting, Connected,
                        Closing, Closed, Failed };
struct VoiceFacts {
  VoiceState state = VoiceState::Idle;
  std::string activeCallLabel;
  bool micMuted = false, listenOnly = false,
       moderatorMuted = false, pttEnabled = false,
       pttActive = false;
  int32_t activeSpeakers = 0;
};
inline bool blank(const std::string& s) {
  for (char c : s) if (c != ' ' && c != '\t' && c != '\n')
    return false;
  return true;
}
enum class VoiceLabel { Idle, Joining, Leaving, Error,
                        CallLabel, ModMuted, ListenOnly, Ptt,
                        LiveCount, Muted, Live };
inline VoiceLabel voiceLabelKind(const VoiceFacts& v) {
  switch (v.state) {
    case VoiceState::Idle: case VoiceState::Closed:
      return VoiceLabel::Idle;
    case VoiceState::Connecting: return VoiceLabel::Joining;
    case VoiceState::Closing: return VoiceLabel::Leaving;
    case VoiceState::Failed: return VoiceLabel::Error;
    case VoiceState::Connected: break;
  }
  if (!blank(v.activeCallLabel)) return VoiceLabel::CallLabel;
  if (v.moderatorMuted) return VoiceLabel::ModMuted;
  if (v.listenOnly) return VoiceLabel::ListenOnly;
  if (v.pttEnabled && !v.pttActive) return VoiceLabel::Ptt;
  if (v.activeSpeakers > 0) return VoiceLabel::LiveCount;
  if (v.micMuted) return VoiceLabel::Muted;
  return VoiceLabel::Live;
}
inline bool voiceMutedFactsVisible(const VoiceFacts& v) {
  return v.micMuted || v.listenOnly || v.moderatorMuted ||
         (v.pttEnabled && !v.pttActive);
}
enum class VoiceIcon { RecordVoiceOver, GraphicEq, Call,
                       MicOff, Mic };
inline VoiceIcon voiceIcon(const VoiceFacts& v) {
  if (v.state == VoiceState::Connecting)
    return VoiceIcon::GraphicEq;
  if (v.state != VoiceState::Connected)
    return VoiceIcon::RecordVoiceOver;
  /* Mute wins over call label on Linux (Android masks it). */
  if (voiceMutedFactsVisible(v)) return VoiceIcon::MicOff;
  if (!blank(v.activeCallLabel)) return VoiceIcon::Call;
  return VoiceIcon::Mic;
}
inline bool voiceIsLive(const VoiceFacts& v) {
  return v.state == VoiceState::Connected && !v.micMuted &&
         !v.listenOnly && !v.moderatorMuted &&
         (!v.pttEnabled || v.pttActive);
}
enum class VoiceTone { Live, Failed, Neutral };
inline VoiceTone voiceTone(const VoiceFacts& v) {
  if (voiceIsLive(v)) return VoiceTone::Live;
  if (v.state == VoiceState::Failed) return VoiceTone::Failed;
  return VoiceTone::Neutral;
}

/* D-C548-6 header placement: no host -> nothing; collapsed ->
 * overflow entry only (no duplicate when inline shown);
 * sheet opens from either, dismiss clears. */
struct HeaderVoice { bool inlineButton, overflowEntry,
                     sheetOpenable; };
inline HeaderVoice headerVoice(bool hasHost,
                               bool collapseSecondary) {
  if (!hasHost) return {false, false, false};
  return {!collapseSecondary, collapseSecondary, true};
}
inline std::string voiceMenuLabel(const std::string& label) {
  return "Voice (" + label + ")";
}
struct SheetState { bool open = false; bool hasHost = false; };
inline SheetState openSheet(SheetState s) {
  if (s.hasHost) s.open = true;
  return s;
}
inline SheetState dismissSheet(SheetState s) {
  s.open = false; return s;
}
inline SheetState hostLost(SheetState s) {
  s.hasHost = false; s.open = false; return s;
}

/* D-C548-7 shell chrome: PipBoy telemetry survives wide,
 * hides only for input overlay/zen; Win95 menu text flexes
 * and ellipsizes, header actions keep their size. */
inline bool telemetryShown(bool wide, bool inputOverlay,
                           bool zen) {
  (void)wide;
  return !inputOverlay && !zen;
}
struct MenuLayout { int32_t menuTextWidth, actionsWidth;
                    bool ellipsized; };
inline MenuLayout win95MenuLayout(int32_t barWidth,
                                  int32_t actionsWidth,
                                  int32_t menuNaturalWidth) {
  int32_t avail = barWidth - actionsWidth;
  if (avail < 0) avail = 0;
  int32_t w = menuNaturalWidth < avail ? menuNaturalWidth
                                       : avail;
  return {w, actionsWidth, menuNaturalWidth > avail};
}

/* D-C548-8 Linux shell plan: dock+splitter, tab badges,
 * header voice, telemetry/menu chrome, keyboard+AT-SPI. */
inline bool planOk(bool routing, bool badges, bool reopen,
                   bool voice, bool header, bool chrome,
                   bool dock, bool keyboard, bool atspi,
                   bool pendingLabelled) {
  return routing && badges && reopen && voice && header &&
         chrome && dock && keyboard && atspi &&
         pendingLabelled;
}

}  // namespace linkpoint::cockpitsplit
