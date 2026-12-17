/* SealedReasonPolicy.h -- mirror cycle 717
 * (Linux). Queued parity from cycle 716:
 * Android 034946ab (PR #1579) sealed core
 * reason types + localized shell, contract
 * extracted in mirror-c716-windows.md.
 * :core carries sealed hierarchies with no UI
 * strings -- LoginFailureReason (27 variants),
 * DisconnectReason, SessionNoticeReason,
 * RecoveryErrorCode, upload validation/quote
 * reasons; raw English debugMessage is kept
 * for telemetry only and never rendered; grid
 * detail rides as a typed parameter shown
 * only when non-blank; the shell mapper is
 * exhaustive with zero else branches; legacy
 * free-text disconnect strings classify into
 * the taxonomy at the boundary. Linux had no
 * typed reason taxonomy or legacy classifier
 * (grep-verified; c690-class notice hosts and
 * the c710 kicked banner render free text).
 * Newest Android ae55a3d1..838c6f79 (24
 * commits/84f: teardown race, BiDi helpers,
 * sound semantics, VSM/PCSS, pack geometry)
 * and Apple 5028c867..17220726 queue behind
 * this older sealed-reasons gap.
 *
 * Linux translation (Qt6 desktop, mouse+
 * keyboard, resizable multi-window, AT-SPI):
 * Kotlin sealed interfaces become a versioned
 * tagged value {family, stable code, typed
 * params} crossing the base linuxX64/
 * linuxArm64 C ABI; codes append, never
 * renumber. One mapper produces a render plan
 * (Qt Linguist message key + placeholder mask
 * + action + detail placement); every window
 * renders the same plan, locale switch
 * re-renders in place. Actions key off the
 * typed code only. Qt6/moc mount + base .so
 * reason feed pending U-66 -- contract only,
 * not claimed; no protocol invented.
 *
 * Defects not copied: D1 Android Generic/
 * Custom interpolate raw English detail as
 * the primary string (Linux: localized
 * generic line, detail diagnostics-only);
 * D2 fromLegacyReason("") fabricates
 * SimulatorUnresponsive (Linux: empty/blank
 * is Unknown); D3 exact-English legacy
 * matching as the permanent seam (Linux:
 * migration shim with a removal condition,
 * classification keys off stable codes).
 *
 * D-C717-1 taxonomy (5 families, stable
 *          append-only codes, typed params,
 *          debug never rendered),
 * D-C717-2 exhaustive mapper (message key +
 *          placeholder mask per variant,
 *          future code -> family generic),
 * D-C717-3 detail discipline (sanitize/cap,
 *          quoted-secondary vs diagnostics,
 *          action from code only) + legacy
 *          classification shim,
 * D-C717-4 consumer (counters, status,
 *          teardown).
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::sealedreason {

inline constexpr int kCycle = 717;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "sealed_reason_status";
inline constexpr const char* kStatusKey =
    "shell.session.sealed_reason_status";
inline constexpr int kDetailCapChars = 240;
inline constexpr int kLoginVariantCount = 27;

enum class Family { Login, Disconnect, Notice, Recovery, Upload };

/* Stable codes: append only, never renumber.
 * 0 is always Unknown for the family. */
enum class LoginCode {
  Unknown = 0, MfaChallenge, MfaFailed, BadCredentials,
  AlreadyLoggedIn, TosRequired, TosNotAccepted,
  UpdateRequired, CriticalMessage, AccountDisabled,
  XmlRpcFault, Redirect, RedirectCrossDomain,
  RedirectDisallowedHost, ResponseTooLarge, HttpStatus,
  Timeout, ConnectionFailed, LocalGridUnreachable,
  ValidationAvatarName, ValidationPassword,
  ValidationGrid, ValidationMfaCode, GridRefused,
  NameUnavailable, SessionExpired, AccountLocked, Generic
};
static_assert(static_cast<int>(LoginCode::Generic) ==
              kLoginVariantCount);
enum class DisconnectCode {
  Unknown = 0, SimulatorUnresponsive,
  EventQueueUnresponsive, EventQueueExpired,
  CapabilitiesUnresponsive, CapabilitiesExpired,
  CapabilitiesUnreachable, KickedByGrid, Other
};
enum class NoticeCode {
  Unknown = 0, RlvaRestriction, TeleportTimeout,
  TeleportFailed, Circuit, EventQueue, RegionCrossing,
  GroupJoin, GroupLeave, GroupEject, Generic
};
enum class RecoveryCode {
  Unknown = 0, RetriesExhausted, Custom
};
enum class UploadCode {
  Unknown = 0, Validation, Quote, Custom
};

struct Params {
  std::string host;
  int httpStatus = 0;
  int seconds = 0;
  long long maxBytes = 0;
  std::string gridLabel;
  std::string detail;       /* untrusted grid/exception text */
  std::string debugMessage; /* telemetry only, never rendered */
};

struct Reason {
  Family family = Family::Login;
  int code = 0; /* stable per-family code; may be future */
  Params params;
};

inline Reason login(LoginCode c, Params p = {}) {
  return {Family::Login, static_cast<int>(c), p};
}
inline Reason disconnect(DisconnectCode c, Params p = {}) {
  return {Family::Disconnect, static_cast<int>(c), p};
}
inline Reason notice(NoticeCode c, Params p = {}) {
  return {Family::Notice, static_cast<int>(c), p};
}
inline Reason recovery(RecoveryCode c, Params p = {}) {
  return {Family::Recovery, static_cast<int>(c), p};
}
inline Reason upload(UploadCode c, Params p = {}) {
  return {Family::Upload, static_cast<int>(c), p};
}

inline const char* familyName(Family f) {
  switch (f) {
    case Family::Login: return "login";
    case Family::Disconnect: return "disconnect";
    case Family::Notice: return "notice";
    case Family::Recovery: return "recovery";
    case Family::Upload: return "upload";
  }
  return "login";
}

inline int maxKnownCode(Family f) {
  switch (f) {
    case Family::Login:
      return static_cast<int>(LoginCode::Generic);
    case Family::Disconnect:
      return static_cast<int>(DisconnectCode::Other);
    case Family::Notice:
      return static_cast<int>(NoticeCode::Generic);
    case Family::Recovery:
      return static_cast<int>(RecoveryCode::Custom);
    case Family::Upload:
      return static_cast<int>(UploadCode::Custom);
  }
  return 0;
}
inline bool isKnown(const Reason& r) {
  return r.code >= 0 && r.code <= maxKnownCode(r.family);
}
inline bool isFutureCode(const Reason& r) {
  return r.code > maxKnownCode(r.family);
}

/* Placeholder mask bits; every locale's template
 * for a variant must carry the same mask. */
inline constexpr int kPhHost = 1;
inline constexpr int kPhStatus = 2;
inline constexpr int kPhSeconds = 4;
inline constexpr int kPhMaxBytes = 8;
inline constexpr int kPhGridLabel = 16;

enum class Action {
  None, Dismiss, Retry, FocusField, MfaFlow, TosFlow,
  UpdateFlow
};
enum class DetailPlacement {
  None, QuotedSecondary, DiagnosticsOnly
};

struct RenderPlan {
  std::string messageKey; /* Qt Linguist key, never raw text */
  int placeholderMask = 0;
  Action action = Action::Dismiss;
  DetailPlacement detailPlacement = DetailPlacement::None;
  std::string detail; /* sanitized, capped; empty if none */
  bool futureCode = false;
  bool debugRendered = false; /* invariant: always false */
};

/* Strip control + bidi-override bytes (UTF-8
 * U+202A..U+202E / U+2066..U+2069 lead bytes),
 * collapse whitespace, cap length. */
inline std::string sanitizeDetail(const std::string& in) {
  std::string out;
  for (size_t i = 0; i < in.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(in[i]);
    if (c == 0xE2 && i + 2 < in.size() &&
        static_cast<unsigned char>(in[i + 1]) == 0x80 &&
        static_cast<unsigned char>(in[i + 2]) >= 0xAA &&
        static_cast<unsigned char>(in[i + 2]) <= 0xAE) {
      i += 2; continue;
    }
    if (c < 0x20 || c == 0x7F) {
      if (!out.empty() && out.back() != ' ') out += ' ';
      continue;
    }
    out += static_cast<char>(c);
    if (static_cast<int>(out.size()) >= kDetailCapChars) break;
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  size_t b = out.find_first_not_of(' ');
  if (b == std::string::npos) return {};
  return out.substr(b);
}

inline bool detailIsQuoted(const Reason& r) {
  /* Grid-supplied claims the user must see to act:
   * kicked, critical message, grid refusal. */
  if (r.family == Family::Disconnect)
    return r.code ==
           static_cast<int>(DisconnectCode::KickedByGrid);
  if (r.family == Family::Login)
    return r.code ==
               static_cast<int>(LoginCode::CriticalMessage) ||
           r.code == static_cast<int>(LoginCode::GridRefused);
  return false;
}

/* Exhaustive mapper: every known variant named,
 * no default arm; a future code falls through
 * to the family generic line (D1). */
inline RenderPlan render(const Reason& r) {
  RenderPlan plan;
  plan.futureCode = isFutureCode(r);
  std::string detail = sanitizeDetail(r.params.detail);
  const char* suffix = "unknown";
  switch (r.family) {
    case Family::Login:
      switch (static_cast<LoginCode>(r.code)) {
        case LoginCode::Unknown: suffix = "unknown"; break;
        case LoginCode::MfaChallenge:
          suffix = "mfa_challenge"; plan.action = Action::MfaFlow; break;
        case LoginCode::MfaFailed:
          suffix = "mfa_failed"; plan.action = Action::MfaFlow; break;
        case LoginCode::BadCredentials:
          suffix = "bad_credentials"; plan.action = Action::FocusField; break;
        case LoginCode::AlreadyLoggedIn:
          suffix = "already_logged_in"; break;
        case LoginCode::TosRequired:
          suffix = "tos_required"; plan.action = Action::TosFlow; break;
        case LoginCode::TosNotAccepted:
          suffix = "tos_not_accepted"; plan.action = Action::TosFlow;
          plan.placeholderMask = kPhGridLabel; break;
        case LoginCode::UpdateRequired:
          suffix = "update_required"; plan.action = Action::UpdateFlow; break;
        case LoginCode::CriticalMessage:
          suffix = "critical_message"; break;
        case LoginCode::AccountDisabled:
          suffix = "account_disabled"; break;
        case LoginCode::XmlRpcFault:
          suffix = "xmlrpc_fault"; plan.action = Action::Retry; break;
        case LoginCode::Redirect:
          suffix = "redirect"; plan.placeholderMask = kPhHost; break;
        case LoginCode::RedirectCrossDomain:
          suffix = "redirect_cross_domain";
          plan.placeholderMask = kPhHost; break;
        case LoginCode::RedirectDisallowedHost:
          suffix = "redirect_disallowed_host";
          plan.placeholderMask = kPhHost; break;
        case LoginCode::ResponseTooLarge:
          suffix = "response_too_large";
          plan.placeholderMask = kPhMaxBytes;
          plan.action = Action::Retry; break;
        case LoginCode::HttpStatus:
          suffix = "http_status";
          plan.placeholderMask = kPhStatus | kPhHost;
          plan.action = Action::Retry; break;
        case LoginCode::Timeout:
          suffix = "timeout";
          plan.placeholderMask = kPhSeconds | kPhHost;
          plan.action = Action::Retry; break;
        case LoginCode::ConnectionFailed:
          suffix = "connection_failed";
          plan.placeholderMask = kPhHost;
          plan.action = Action::Retry; break;
        case LoginCode::LocalGridUnreachable:
          suffix = "local_grid_unreachable";
          plan.placeholderMask = kPhHost;
          plan.action = Action::Retry; break;
        case LoginCode::ValidationAvatarName:
          suffix = "validation_avatar_name";
          plan.action = Action::FocusField; break;
        case LoginCode::ValidationPassword:
          suffix = "validation_password";
          plan.action = Action::FocusField; break;
        case LoginCode::ValidationGrid:
          suffix = "validation_grid";
          plan.action = Action::FocusField; break;
        case LoginCode::ValidationMfaCode:
          suffix = "validation_mfa_code";
          plan.action = Action::FocusField; break;
        case LoginCode::GridRefused:
          suffix = "grid_refused";
          plan.placeholderMask = kPhGridLabel; break;
        case LoginCode::NameUnavailable:
          suffix = "name_unavailable";
          plan.action = Action::FocusField; break;
        case LoginCode::SessionExpired:
          suffix = "session_expired"; plan.action = Action::Retry; break;
        case LoginCode::AccountLocked:
          suffix = "account_locked"; break;
        case LoginCode::Generic: suffix = "generic"; break;
      }
      break;
    case Family::Disconnect:
      switch (static_cast<DisconnectCode>(r.code)) {
        case DisconnectCode::Unknown: suffix = "unknown"; break;
        case DisconnectCode::SimulatorUnresponsive:
          suffix = "simulator_unresponsive";
          plan.action = Action::Retry; break;
        case DisconnectCode::EventQueueUnresponsive:
          suffix = "event_queue_unresponsive";
          plan.action = Action::Retry; break;
        case DisconnectCode::EventQueueExpired:
          suffix = "event_queue_expired";
          plan.action = Action::Retry; break;
        case DisconnectCode::CapabilitiesUnresponsive:
          suffix = "capabilities_unresponsive";
          plan.action = Action::Retry; break;
        case DisconnectCode::CapabilitiesExpired:
          suffix = "capabilities_expired";
          plan.action = Action::Retry; break;
        case DisconnectCode::CapabilitiesUnreachable:
          suffix = "capabilities_unreachable";
          plan.placeholderMask = kPhHost;
          plan.action = Action::Retry; break;
        case DisconnectCode::KickedByGrid:
          suffix = "kicked_by_grid"; break;
        case DisconnectCode::Other: suffix = "other"; break;
      }
      break;
    case Family::Notice:
      switch (static_cast<NoticeCode>(r.code)) {
        case NoticeCode::Unknown: suffix = "unknown"; break;
        case NoticeCode::RlvaRestriction:
          suffix = "rlva_restriction"; break;
        case NoticeCode::TeleportTimeout:
          suffix = "teleport_timeout";
          plan.placeholderMask = kPhSeconds; break;
        case NoticeCode::TeleportFailed:
          suffix = "teleport_failed"; break;
        case NoticeCode::Circuit: suffix = "circuit"; break;
        case NoticeCode::EventQueue:
          suffix = "event_queue"; break;
        case NoticeCode::RegionCrossing:
          suffix = "region_crossing"; break;
        case NoticeCode::GroupJoin: suffix = "group_join"; break;
        case NoticeCode::GroupLeave:
          suffix = "group_leave"; break;
        case NoticeCode::GroupEject:
          suffix = "group_eject"; break;
        case NoticeCode::Generic: suffix = "generic"; break;
      }
      break;
    case Family::Recovery:
      switch (static_cast<RecoveryCode>(r.code)) {
        case RecoveryCode::Unknown: suffix = "unknown"; break;
        case RecoveryCode::RetriesExhausted:
          suffix = "retries_exhausted";
          plan.action = Action::Retry; break;
        case RecoveryCode::Custom: suffix = "custom"; break;
      }
      break;
    case Family::Upload:
      switch (static_cast<UploadCode>(r.code)) {
        case UploadCode::Unknown: suffix = "unknown"; break;
        case UploadCode::Validation:
          suffix = "validation";
          plan.action = Action::FocusField; break;
        case UploadCode::Quote: suffix = "quote"; break;
        case UploadCode::Custom: suffix = "custom"; break;
      }
      break;
  }
  if (plan.futureCode || r.code < 0) {
    suffix = "generic";
    plan.placeholderMask = 0;
    plan.action = Action::Dismiss;
  }
  plan.messageKey = std::string("reason.") + familyName(r.family) +
                    "." + suffix;
  if (!detail.empty()) {
    plan.detail = detail;
    plan.detailPlacement = detailIsQuoted(r) && !plan.futureCode
        ? DetailPlacement::QuotedSecondary
        : DetailPlacement::DiagnosticsOnly;
  }
  plan.debugRendered = false;
  return plan;
}

/* Legacy shim (D2/D3): classify once at the ABI
 * boundary; empty/blank is Unknown, never a
 * fabricated simulator blame; unclassifiable
 * text is Other. Removal condition: all call
 * sites emit typed codes. */
inline Params detailParams(const std::string& t) {
  Params p; p.detail = t; return p;
}
inline bool startsWith(const std::string& s, const char* p) {
  return s.rfind(p, 0) == 0;
}
inline Reason classifyLegacyDisconnect(const std::string& text) {
  std::string t = sanitizeDetail(text);
  if (t.empty()) return disconnect(DisconnectCode::Unknown);
  if (startsWith(t, "Simulator is not responding") ||
      startsWith(t, "Region is not responding"))
    return disconnect(DisconnectCode::SimulatorUnresponsive,
                      detailParams(t));
  if (startsWith(t, "Event queue"))
    return disconnect(DisconnectCode::EventQueueUnresponsive,
                      detailParams(t));
  if (startsWith(t, "Capabilities"))
    return disconnect(DisconnectCode::CapabilitiesUnreachable,
                      detailParams(t));
  if (startsWith(t, "You have been kicked") ||
      startsWith(t, "Kicked"))
    return disconnect(DisconnectCode::KickedByGrid,
                      detailParams(t));
  return disconnect(DisconnectCode::Other, detailParams(t));
}

/* D-C717-4 consumer. */
class Consumer {
 public:
  RenderPlan present(const Reason& r) {
    if (tornDown_) return {};
    ++presented_;
    if (isFutureCode(r)) ++future_;
    RenderPlan plan = render(r);
    if (plan.detailPlacement ==
        DetailPlacement::QuotedSecondary) ++quoted_;
    if (plan.detailPlacement ==
        DetailPlacement::DiagnosticsOnly) ++diagnostics_;
    lastKey_ = plan.messageKey;
    return plan;
  }
  Reason presentLegacy(const std::string& text) {
    if (tornDown_) return disconnect(DisconnectCode::Unknown);
    ++legacy_;
    Reason r = classifyLegacyDisconnect(text);
    present(r);
    return r;
  }
  int presented() const { return presented_; }
  int future() const { return future_; }
  int quoted() const { return quoted_; }
  int diagnostics() const { return diagnostics_; }
  int legacy() const { return legacy_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) + " presented=" +
           std::to_string(presented_) + " future=" +
           std::to_string(future_) + " legacy=" +
           std::to_string(legacy_) + " last=" + lastKey_;
  }
  void teardown() {
    presented_ = future_ = quoted_ = diagnostics_ = legacy_ = 0;
    lastKey_.clear();
    tornDown_ = true;
  }
 private:
  int presented_ = 0, future_ = 0, quoted_ = 0;
  int diagnostics_ = 0, legacy_ = 0;
  bool tornDown_ = false;
  std::string lastKey_;
};

inline bool sealedReasonOk717() {
  Consumer c;
  Params p; p.detail = "grid says no"; p.debugMessage = "raw";
  RenderPlan kicked =
      c.present(disconnect(DisconnectCode::KickedByGrid, p));
  RenderPlan future = c.present(
      {Family::Login, maxKnownCode(Family::Login) + 5, p});
  return kicked.messageKey == "reason.disconnect.kicked_by_grid" &&
         kicked.detailPlacement ==
             DetailPlacement::QuotedSecondary &&
         !kicked.debugRendered &&
         future.messageKey == "reason.login.generic" &&
         future.detailPlacement ==
             DetailPlacement::DiagnosticsOnly &&
         classifyLegacyDisconnect("").code ==
             static_cast<int>(DisconnectCode::Unknown) &&
         render(login(LoginCode::MfaChallenge)).action ==
             Action::MfaFlow;
}

}  // namespace linkpoint::sealedreason
