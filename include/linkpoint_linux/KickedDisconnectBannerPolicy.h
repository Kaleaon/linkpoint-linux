/* KickedDisconnectBannerPolicy.h -- mirror cycle
 * 710 (Linux). Target: Android 9235d34d "Make
 * kicked disconnect banner acknowledge-only"
 * (range 1d748ee8..9235d34d; a107f250 is a test
 * timeout alignment, trivial). Apple
 * 81e809e6..3a725b59 is SwiftFormat + a biometric
 * preference save seam, queued next. Android:
 * DisconnectNotice gains kicked=false default,
 * propagated from the session notice; pure
 * disconnectBannerActions(kicked, retainedChat):
 * kicked -> Acknowledge only (no Reconnect, no
 * dismiss X, no retained chat -- auto-reconnect
 * already cancelled, session must not resume
 * from banner); dropped -> Reconnect + dismiss
 * X + View Chat iff retained. Title key switches
 * to login_disconnect_kicked_title; Acknowledge
 * (login_disconnect_acknowledge, testTag
 * login_disconnect_acknowledge) dismisses the
 * notice back to the login form; canReconnect
 * gains showReconnect as first conjunct.
 * Linux c507 has kick ordering/reconnect-stop
 * but no banner-actions policy (grep-verified).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable window, AT-SPI): banner is a QFrame
 * above the login form, not a modal; kicked
 * shows one full-width Acknowledge QPushButton
 * (objectName = Android testTag), receives
 * keyboard focus, Enter/Space activate it;
 * Escape does NOT dismiss a kicked banner (no
 * dismiss affordance exists to route to) --
 * explicit acknowledgement only. Non-kicked
 * keeps Reconnect/dismiss/View Chat. Keys only,
 * no new strings. Qt6/moc mount + base .so
 * disconnect feed pending U-66, contract only;
 * no protocol behaviour invented.
 *
 * D-C710-1 banner actions + title/notice defaults,
 * D-C710-2 canReconnect composition + label keys,
 * D-C710-3 acknowledge/dismiss/view-chat routing
 *          + keyboard (Escape never dismisses
 *          kicked, ack focus),
 * D-C710-4 consumer state/counters/status/teardown.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::kickedbanner {

inline constexpr int kCycle = 710;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "kicked_disconnect_banner_status";
inline constexpr const char* kStatusKey =
    "shell.login.kicked_disconnect_banner_status";
inline constexpr const char* kBannerObjectName =
    "login_disconnect_banner";
inline constexpr const char* kAcknowledgeObjectName =
    "login_disconnect_acknowledge";
inline constexpr const char* kReconnectObjectName =
    "login_disconnect_reconnect";
inline constexpr const char* kDismissObjectName =
    "login_disconnect_dismiss";
inline constexpr const char* kViewChatObjectName =
    "login_disconnect_view_chat";
inline constexpr const char* kKickedTitleKey =
    "login_disconnect_kicked_title";
inline constexpr const char* kTitleKey =
    "login_disconnect_title";
inline constexpr const char* kAcknowledgeKey =
    "login_disconnect_acknowledge";
inline constexpr const char* kDismissCdKey =
    "login_disconnect_dismiss_cd";
inline constexpr const char* kViewChatKey =
    "login_disconnect_view_chat";
inline constexpr const char* kReconnectRegionKey =
    "login_reconnect_region";
inline constexpr const char* kReconnectGenericKey =
    "login_reconnect_generic";
inline constexpr int kMinTargetPx = 48;

/* ---- D-C710-1: actions + notice ---- */
struct Notice {
  std::string reason;
  std::string regionName;  // empty = none
  int64_t timestampMs = 0;
  bool kicked = false;  // Android default
};

struct BannerActions {
  bool showReconnect = false;
  bool showDismiss = false;
  bool showAcknowledge = false;
  bool showViewChat = false;
};

inline BannerActions disconnectBannerActions(
    bool kicked, bool hasRetainedChat) {
  if (kicked) return {false, false, true, false};
  return {true, true, false, hasRetainedChat};
}

inline const char* titleKey(bool kicked) {
  return kicked ? kKickedTitleKey : kTitleKey;
}

/* ---- D-C710-2: reconnect composition ---- */
inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' &&
        c != '\r')
      return false;
  return true;
}

struct LoginFormState {
  bool working = false;
  std::string name;
  bool passwordPresent = false;
  bool passwordOptional = false;
  bool tosAccepted = false;
};

inline bool canReconnect(const BannerActions& a,
                         const LoginFormState& f) {
  return a.showReconnect && !f.working &&
         !isBlank(f.name) &&
         (f.passwordPresent || f.passwordOptional) &&
         f.tosAccepted;
}

inline const char* reconnectLabelKey(
    const std::string& regionName) {
  return isBlank(regionName) ? kReconnectGenericKey
                              : kReconnectRegionKey;
}

/* ---- D-C710-3: routing + keyboard ---- */
enum class BannerGesture {
  AcknowledgeButton,
  DismissButton,
  ReconnectButton,
  ViewChatButton,
  EscapeKey,
  EnterKey,  // on focused control
};

struct GestureOutcome {
  bool dismissNotice = false;   // back to login form
  bool reconnect = false;
  bool openRetainedChat = false;
  bool refused = false;
  std::string reason;
};

inline GestureOutcome routeGesture(
    const BannerActions& a, BannerGesture g,
    bool reconnectEnabled) {
  switch (g) {
    case BannerGesture::AcknowledgeButton:
    case BannerGesture::EnterKey:
      // Enter activates the focused control; in the
      // kicked banner that is Acknowledge (focus
      // plan below). Non-kicked Enter is the login
      // form's, not the banner's.
      if (a.showAcknowledge)
        return {true, false, false, false,
                "acknowledged"};
      return {false, false, false, true,
              "no-acknowledge"};
    case BannerGesture::DismissButton:
      if (a.showDismiss)
        return {true, false, false, false,
                "dismissed"};
      return {false, false, false, true,
              "acknowledge-only"};
    case BannerGesture::ReconnectButton:
      if (a.showReconnect && reconnectEnabled)
        return {false, true, false, false,
                "reconnect"};
      return {false, false, false, true,
              a.showReconnect ? "reconnect-disabled"
                              : "acknowledge-only"};
    case BannerGesture::ViewChatButton:
      if (a.showViewChat)
        return {false, false, true, false,
                "view-chat"};
      return {false, false, false, true,
              "no-retained-chat"};
    case BannerGesture::EscapeKey:
      // Kicked: no dismiss affordance, Escape is a
      // no-op refusal. Dropped: Escape = dismiss X.
      if (a.showDismiss)
        return {true, false, false, false,
                "dismissed"};
      return {false, false, false, true,
              "acknowledge-only"};
  }
  return {false, false, false, true, "unknown"};
}

struct FocusPlan {
  bool focusAcknowledge = false;
  bool focusBanner = false;
  int minTargetPx = kMinTargetPx;
  bool acknowledgeFullWidth = false;
};

inline FocusPlan focusPlan(const BannerActions& a) {
  FocusPlan p;
  p.focusAcknowledge = a.showAcknowledge;
  p.focusBanner = !a.showAcknowledge;
  p.acknowledgeFullWidth = a.showAcknowledge;
  return p;
}

/* ---- D-C710-4: consumer ---- */
class Consumer {
 public:
  void show(const Notice& n, bool retainedChat) {
    notice_ = n;
    retained_ = retainedChat;
    visible_ = true;
    ++shown_;
    if (n.kicked) ++kickedShown_;
  }
  BannerActions actions() const {
    return disconnectBannerActions(notice_.kicked,
                                   retained_);
  }
  bool visible() const { return visible_; }
  const Notice& notice() const { return notice_; }
  GestureOutcome gesture(BannerGesture g,
                         const LoginFormState& f) {
    if (!visible_)
      return {false, false, false, true, "hidden"};
    auto a = actions();
    auto out = routeGesture(a, g, canReconnect(a, f));
    if (out.dismissNotice) {
      visible_ = false;
      if (notice_.kicked) ++acknowledged_;
      else ++dismissed_;
    }
    if (out.reconnect) ++reconnects_;
    if (out.openRetainedChat) ++chatOpens_;
    if (out.refused) ++refused_;
    return out;
  }
  int shown() const { return shown_; }
  int kickedShown() const { return kickedShown_; }
  int acknowledged() const { return acknowledged_; }
  int dismissed() const { return dismissed_; }
  int reconnects() const { return reconnects_; }
  int chatOpens() const { return chatOpens_; }
  int refused() const { return refused_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " visible=" + (visible_ ? "1" : "0") +
           " kicked=" + (notice_.kicked ? "1" : "0") +
           " ack=" + std::to_string(acknowledged_) +
           " refused=" + std::to_string(refused_);
  }
  void teardown() {
    visible_ = false;
    notice_ = Notice{};
    retained_ = false;
    shown_ = kickedShown_ = acknowledged_ = 0;
    dismissed_ = reconnects_ = chatOpens_ = 0;
    refused_ = 0;
  }

 private:
  Notice notice_;
  bool retained_ = false;
  bool visible_ = false;
  int shown_ = 0, kickedShown_ = 0;
  int acknowledged_ = 0, dismissed_ = 0;
  int reconnects_ = 0, chatOpens_ = 0, refused_ = 0;
};

inline bool kickedBannerOk710() {
  auto k = disconnectBannerActions(true, true);
  auto d = disconnectBannerActions(false, true);
  auto dn = disconnectBannerActions(false, false);
  LoginFormState ready;
  ready.name = "Resident";
  ready.passwordPresent = true;
  ready.tosAccepted = true;
  Consumer c;
  c.show(Notice{"kicked", "Region", 1, true}, true);
  auto esc = c.gesture(BannerGesture::EscapeKey, ready);
  auto ack = c.gesture(
      BannerGesture::AcknowledgeButton, ready);
  return !k.showReconnect && !k.showDismiss &&
         k.showAcknowledge && !k.showViewChat &&
         d.showReconnect && d.showDismiss &&
         !d.showAcknowledge && d.showViewChat &&
         !dn.showViewChat && !Notice{}.kicked &&
         !canReconnect(k, ready) &&
         canReconnect(d, ready) && esc.refused &&
         ack.dismissNotice && !c.visible() &&
         c.acknowledged() == 1;
}

}  // namespace linkpoint::kickedbanner
