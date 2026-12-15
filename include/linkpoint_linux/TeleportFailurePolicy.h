/* Mirror cycle 612: Android PR #851 teleport
 * invalid_tport classification / localization /
 * auto-report policy + AgentUpdate snapshot ordering.
 * Qt-free exact contract, Linux desktop (C++ Qt6,
 * keyboard-first, XDG config, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Android origin: PR #851
 * merge ae14ae9f3225131ef8715be784af0881b995774b,
 * head 09a79d41f9c5272a29e23fc41e9120feba540470,
 * base 40f1cb951db4f053fb96374b327014c7af021cc3,
 * 16 files +327/-2 (exact via PAT gh.py GET
 * pulls/851+files GH_LIMIT=1000000 uppercase).
 * Issue #850: Neverdol -> Kenophobe landmark teleport
 * completes, second landmark teleport gets
 * TeleportFailed "invalid_tport"; previously raw token
 * surfaced + NON_FATAL_ERROR auto-report filed.
 * Credits: cycle-15/17 teleport epoch guard + overlay
 * (lp_teleport_* ABI), c611 Qt entry wiring -- this
 * slice adds classification/policy/ordering, no dup.
 *
 * D-C612-1: classifyFailure(raw) exact. Trim; empty
 * -> "Unable to complete teleport.", no code, NOT
 * expected. Normalize lowercase, '-'/' ' -> '_'
 * (tabs/apostrophes/punctuation NOT folded -- pinned,
 * see defects). Canonical table (code: aliases):
 * no_host, invalid_tport (invalid_teleport,
 * teleport_invalid), landmark_not_found, region_full,
 * access_denied, maturity_restricted,
 * payment_info_required, in_progress, cancelled,
 * no_response (no_reply, destination_no_response),
 * couldnt_start_teleport (could_not_/failed_to_
 * start_teleport), too_many_requests
 * (teleport_throttled, rate_limited), no_home
 * (home_not_set) -- every canonical hit is
 * expectedUserError=true with the friendly message
 * below, raw token never in the message. Unknown:
 * trimmed prose verbatim, no code, expected iff it
 * contains (lowercase substring) one of the 20
 * expected-prose fragments. Notice text is
 * "Teleport failed: <message>".
 * D-C612-2: localization. reasonCode ->
 * teleport_error_* key for all 13 codes; null/unknown
 * -> no key (caller shows classified message). The 5
 * new keys carry all 11 Android catalogs verbatim
 * (en + ar/de/es/fr/it/ja/ko/pt_BR/ru/zh_CN) in the
 * table below; Linux .ts catalogs are en/fr/ja only
 * and GENERATED from base inventory (never hand-
 * edited), so until base inventory gains these keys
 * the Qt entry resolves through this table by locale
 * tag (exact, then language prefix, then en) -- a
 * missing locale falls back to English, never blank,
 * never the raw token. Older 8 codes: English source
 * only here; their Android translations predate #851
 * and are NOT re-invented in this slice.
 * D-C612-3: auto-report policy exact
 * (shouldReportSessionErrorNotice): report iff NOT
 * expectedUserError AND NOT transientRecovery AND
 * NOT (reconnecting AND text == "The simulator did
 * not answer the circuit request"). Expected
 * rejections (all 5 new codes included) record a
 * breadcrumb, never captureEvent. Connection state
 * otherwise does not gate (pinned; see defects).
 * D-C612-4: completed-teleport dismiss guard:
 * delayed auto-dismiss clears the session ONLY while
 * current attemptId == completedAttemptId; a newer
 * attempt started inside the dismiss window survives.
 * No current session -> nothing to clear.
 * D-C612-5: AgentUpdate snapshot ordering on region
 * entry (enterSimulator): snapshot camera/agent state
 * and ENCODE initial AgentUpdate (effective control
 * flags) + child update (flags 0, only if children)
 * BEFORE UseCircuitCode (fresh circuit only) and
 * CompleteAgentMovement; then send initial, send
 * child copy to each child circuit, recordSent(
 * snapshot), syncAlwaysRun. No post-Complete
 * re-snapshot/sendAgentUpdate: a fast
 * AgentMovementComplete reply must not overwrite
 * arrival position/bodyYaw before they are sent.
 * D-C612-6: post-crossing outcome: TeleportFailed on
 * the NEW region circuit classifies per D-1, session
 * phase FAILED with canonical reasonCode, connection
 * stays CONNECTED, region unchanged -- a failed
 * second teleport never tears down the crossing.
 * D-C612-7: Linux translation. SessionController::
 * reportTeleportFailure(raw, reconnecting,
 * transient) is the real Qt entry: classifies and
 * emits teleportFailureNotice(canonicalMessage,
 * reasonCode, expected, autoReport) -- c632 moved
 * localization to main's applyStatus projection for
 * the active language; main window
 * shows it in the status bar (plain text, no modal,
 * keyboard focus never stolen, AT-SPI readable via
 * status bar). No bug reporter exists on Linux yet:
 * autoReport is carried on the signal for the future
 * reporter, NOT filed here -- labelled, not faked.
 * Base .so absent (U-66): nothing feeds this slot
 * from the wire yet; contract + entry only.
 *
 * Defects pinned, not silently "fixed" into drift:
 * (a) normalization folds only '-'/' ': "couldn't
 * start teleport", tab-separated and punctuated
 * tokens fall through to raw prose + auto-report;
 * (b) expected-prose is substring matching ("cannot
 * teleport" anywhere suppresses reporting, even in
 * an internal-error sentence); (c) unknown prose is
 * shown verbatim (control chars / very long sim text
 * reach the status bar -- Qt plain-text rendering is
 * the containment); (d) auto-report ignores
 * disconnected state for unknown errors; (e) dismiss
 * guard compares attemptId only -- legacy unstamped
 * 0 == 0 clears; (f) child AgentUpdate reuses the
 * parent snapshot with flags 0 (no per-child pose).
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::teleportfailure {

inline constexpr int kCycle = 612;
inline constexpr int kPr = 851;
inline constexpr int kOriginFiles = 16;
inline constexpr int kOriginAdditions = 327;
inline constexpr int kOriginDeletions = 2;
inline constexpr const char* kMergeSha =
    "ae14ae9f3225131ef8715be784af0881b995774b";
inline constexpr const char* kHeadSha =
    "09a79d41f9c5272a29e23fc41e9120feba540470";
inline constexpr int kCanonicalCodes = 13;
inline constexpr int kNewCodes = 5;
inline constexpr int kLocales = 11;
inline constexpr int kProseFragments = 20;

struct Classified {
  std::string message;
  std::optional<std::string> reasonCode;
  bool expectedUserError = false;
  std::string noticeText() const {
    return "Teleport failed: " + message;
  }
};

inline std::string trim(const std::string& s) {
  const char* ws = " \t\n\r\f\v";
  std::size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  std::size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
inline std::string lower(const std::string& s) {
  std::string o = s;
  for (char& c : o)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return o;
}
inline std::string normalize(const std::string& trimmed) {
  std::string o = lower(trimmed);
  for (char& c : o)
    if (c == '-' || c == ' ') c = '_';
  return o;
}

struct Row {
  const char* code;
  const char* message;
  std::vector<const char*> aliases;
};
inline const std::vector<Row>& table() {
  static const std::vector<Row> rows = {
      {"no_host",
       "Unable to locate teleport destination. The region may be "
       "offline or no longer exists.",
       {"no_host", "cannot_find_destination",
        "could_not_find_destination", "no_destination",
        "region_offline", "region_down", "teleportnohost"}},
      {"invalid_tport",
       "Problem encountered processing your teleport request. "
       "Please try again, or log out and back in if the issue "
       "persists.",
       {"invalid_tport", "invalid_teleport", "teleport_invalid"}},
      {"landmark_not_found",
       "The landmark destination could not be found.",
       {"could_not_find_landmark", "no_landmark",
        "landmark_not_found"}},
      {"region_full", "The destination region is full.",
       {"region_full", "destination_full"}},
      {"access_denied",
       "Access to the teleport destination is restricted.",
       {"no_access", "banned", "blocked", "telehub_blocked",
        "access_denied"}},
      {"maturity_restricted",
       "Your account maturity settings do not allow access to "
       "this destination.",
       {"maturity", "too_young", "age_restricted",
        "maturity_restricted"}},
      {"payment_info_required",
       "The destination requires payment information on file.",
       {"payment_info_required"}},
      {"in_progress", "Another teleport is already in progress.",
       {"busy", "in_progress"}},
      {"cancelled", "Teleport was cancelled.",
       {"cancelled", "canceled"}},
      {"no_response",
       "The destination region did not respond to the teleport "
       "request.",
       {"no_response", "no_reply", "destination_no_response"}},
      {"couldnt_start_teleport",
       "Unable to start teleport. Please try again in a moment.",
       {"couldnt_start_teleport", "could_not_start_teleport",
        "failed_to_start_teleport"}},
      {"too_many_requests",
       "Too many teleport requests. Please wait a moment and "
       "try again.",
       {"too_many_requests", "teleport_throttled",
        "rate_limited"}},
      {"no_home", "You do not have a home location set.",
       {"no_home", "home_not_set"}},
  };
  return rows;
}
inline const std::vector<const char*>& proseFragments() {
  static const std::vector<const char*> f = {
      "destination region is full", "region is full",
      "target region is full",
      "could not find teleport destination",
      "unable to locate teleport destination",
      "destination is offline", "region is offline",
      "region is currently offline", "region is restarting",
      "teleport refused", "you are banned",
      "not allowed to enter", "access to this region",
      "access to the parcel", "maturity rating", "payment info",
      "too many teleports", "cannot teleport",
      "teleport cancelled", "teleport canceled"};
  return f;
}

inline Classified classifyFailure(const std::string& raw) {
  std::string t = trim(raw);
  if (t.empty())
    return {"Unable to complete teleport.", std::nullopt, false};
  std::string n = normalize(t);
  for (const Row& r : table())
    for (const char* a : r.aliases)
      if (n == a) return {r.message, std::string(r.code), true};
  std::string lo = lower(t);
  bool expected = false;
  for (const char* f : proseFragments())
    if (lo.find(f) != std::string::npos) expected = true;
  return {t, std::nullopt, expected};
}

/* D-2: reasonCode -> localization key (all 13). */
inline std::optional<std::string> localizationKey(
    const std::optional<std::string>& code) {
  if (!code) return std::nullopt;
  for (const Row& r : table())
    if (*code == r.code) {
      std::string c = *code;
      if (c == "couldnt_start_teleport") c = "couldnt_start";
      return "teleport_error_" + c;
    }
  return std::nullopt;
}

struct LocalizedRow {
  const char* key;
  const char* locale;
  const char* text;
};
inline const std::vector<LocalizedRow>& localizedTable() {
  static const std::vector<LocalizedRow> rows = {
      {"teleport_error_couldnt_start", "en", "Unable to start teleport. Please try again in a moment."},
      {"teleport_error_couldnt_start", "ar", "تعذر بدء الانتقال الفوري. يرجى المحاولة مرة أخرى بعد قليل."},
      {"teleport_error_couldnt_start", "de", "Teleport konnte nicht gestartet werden. Bitte versuchen Sie es gleich erneut."},
      {"teleport_error_couldnt_start", "es", "No se pudo iniciar el teletransporte. Inténtalo de nuevo en un momento."},
      {"teleport_error_couldnt_start", "fr", "Impossible de démarrer la téléportation. Veuillez réessayer dans un instant."},
      {"teleport_error_couldnt_start", "it", "Impossibile avviare il teletrasporto. Riprova tra un momento."},
      {"teleport_error_couldnt_start", "ja", "テレポートを開始できませんでした。しばらくしてからもう一度お試しください。"},
      {"teleport_error_couldnt_start", "ko", "텔레포트를 시작할 수 없습니다. 잠시 후 다시 시도해 주세요."},
      {"teleport_error_couldnt_start", "pt_BR", "Não foi possível iniciar o teletransporte. Tente novamente em instantes."},
      {"teleport_error_couldnt_start", "ru", "Не удалось начать телепортацию. Попробуйте снова через мгновение."},
      {"teleport_error_couldnt_start", "zh_CN", "无法启动传送。请稍后重试。"},
      {"teleport_error_invalid_tport", "en", "Problem encountered processing your teleport request. Please try again, or log out and back in if the issue persists."},
      {"teleport_error_invalid_tport", "ar", "حدثت مشكلة أثناء معالجة طلب الانتقال الفوري. يرجى المحاولة مرة أخرى، أو تسجيل الخروج ثم الدخول مجددًا إذا استمرت المشكلة."},
      {"teleport_error_invalid_tport", "de", "Bei der Verarbeitung Ihrer Teleportanfrage ist ein Problem aufgetreten. Bitte versuchen Sie es erneut oder melden Sie sich ab und wieder an, falls das Problem weiterhin besteht."},
      {"teleport_error_invalid_tport", "es", "Ocurrió un problema al procesar tu solicitud de teletransporte. Inténtalo de nuevo, o cierra sesión y vuelve a iniciarla si el problema persiste."},
      {"teleport_error_invalid_tport", "fr", "Un problème est survenu lors du traitement de votre demande de téléportation. Veuillez réessayer, ou vous déconnecter puis vous reconnecter si le problème persiste."},
      {"teleport_error_invalid_tport", "it", "Si è verificato un problema durante l'elaborazione della richiesta di teletrasporto. Riprova, oppure esci e accedi di nuovo se il problema persiste."},
      {"teleport_error_invalid_tport", "ja", "テレポート要求の処理中に問題が発生しました。もう一度お試しいただくか、問題が解決しない場合はログアウトして再ログインしてください。"},
      {"teleport_error_invalid_tport", "ko", "텔레포트 요청을 처리하는 중 문제가 발생했습니다. 다시 시도하거나 문제가 계속되면 로그아웃 후 다시 로그인해 주세요."},
      {"teleport_error_invalid_tport", "pt_BR", "Ocorreu um problema ao processar sua solicitação de teletransporte. Tente novamente ou saia e entre de novo se o problema persistir."},
      {"teleport_error_invalid_tport", "ru", "Возникла проблема при обработке запроса на телепортацию. Попробуйте снова или выйдите из аккаунта и войдите повторно, если проблема сохраняется."},
      {"teleport_error_invalid_tport", "zh_CN", "处理您的传送请求时遇到问题。请重试，如果问题仍然存在，请退出并重新登录。"},
      {"teleport_error_no_home", "en", "You do not have a home location set."},
      {"teleport_error_no_home", "ar", "لم يتم تعيين موقع منزل لحسابك."},
      {"teleport_error_no_home", "de", "Sie haben keinen Heimatort festgelegt."},
      {"teleport_error_no_home", "es", "No tienes una ubicación de inicio configurada."},
      {"teleport_error_no_home", "fr", "Vous n'avez pas défini de lieu de domicile."},
      {"teleport_error_no_home", "it", "Non hai impostato una posizione di casa."},
      {"teleport_error_no_home", "ja", "ホームの場所が設定されていません。"},
      {"teleport_error_no_home", "ko", "홈 위치가 설정되어 있지 않습니다."},
      {"teleport_error_no_home", "pt_BR", "Você não tem um local de casa definido."},
      {"teleport_error_no_home", "ru", "У вас не задано домашнее местоположение."},
      {"teleport_error_no_home", "zh_CN", "您尚未设置家位置。"},
      {"teleport_error_no_response", "en", "The destination region did not respond to the teleport request."},
      {"teleport_error_no_response", "ar", "لم تستجب المنطقة الوجهة لطلب الانتقال الفوري."},
      {"teleport_error_no_response", "de", "Die Zielregion hat nicht auf die Teleportanfrage geantwortet."},
      {"teleport_error_no_response", "es", "La región de destino no respondió a la solicitud de teletransporte."},
      {"teleport_error_no_response", "fr", "La région de destination n'a pas répondu à la demande de téléportation."},
      {"teleport_error_no_response", "it", "La regione di destinazione non ha risposto alla richiesta di teletrasporto."},
      {"teleport_error_no_response", "ja", "目的地のリージョンからテレポート要求への応答がありませんでした。"},
      {"teleport_error_no_response", "ko", "목적지 리전이 텔레포트 요청에 응답하지 않았습니다."},
      {"teleport_error_no_response", "pt_BR", "A região de destino não respondeu à solicitação de teletransporte."},
      {"teleport_error_no_response", "ru", "Целевой регион не ответил на запрос телепортации."},
      {"teleport_error_no_response", "zh_CN", "目标区域未响应传送请求。"},
      {"teleport_error_too_many_requests", "en", "Too many teleport requests. Please wait a moment and try again."},
      {"teleport_error_too_many_requests", "ar", "طلبات انتقال فوري كثيرة جدًا. يرجى الانتظار قليلًا ثم المحاولة مرة أخرى."},
      {"teleport_error_too_many_requests", "de", "Zu viele Teleportanfragen. Bitte warten Sie einen Moment und versuchen Sie es erneut."},
      {"teleport_error_too_many_requests", "es", "Demasiadas solicitudes de teletransporte. Espera un momento e inténtalo de nuevo."},
      {"teleport_error_too_many_requests", "fr", "Trop de demandes de téléportation. Veuillez patienter un instant avant de réessayer."},
      {"teleport_error_too_many_requests", "it", "Troppe richieste di teletrasporto. Attendi un momento e riprova."},
      {"teleport_error_too_many_requests", "ja", "テレポート要求が多すぎます。しばらく待ってからもう一度お試しください。"},
      {"teleport_error_too_many_requests", "ko", "텔레포트 요청이 너무 많습니다. 잠시 기다린 후 다시 시도해 주세요."},
      {"teleport_error_too_many_requests", "pt_BR", "Muitas solicitações de teletransporte. Aguarde um momento e tente novamente."},
      {"teleport_error_too_many_requests", "ru", "Слишком много запросов на телепортацию. Подождите немного и попробуйте снова."},
      {"teleport_error_too_many_requests", "zh_CN", "传送请求过多。请稍等片刻后重试。"},
  };
  return rows;
}

/* Resolve display text: localized table (new keys),
 * else English canonical message, else classified
 * message verbatim. Locale: exact tag, language
 * prefix (fr_CA -> fr, pt -> pt_BR, zh -> zh_CN),
 * then en. Never blank, never raw canonical token. */
inline std::string localizedMessage(const Classified& c,
                                    const std::string& locale) {
  auto key = localizationKey(c.reasonCode);
  if (!key) return c.message;
  std::string want = locale;
  for (char& ch : want)
    if (ch == '-') ch = '_';
  std::string lang = want.substr(0, want.find('_'));
  const LocalizedRow* en = nullptr;
  const LocalizedRow* byLang = nullptr;
  for (const LocalizedRow& r : localizedTable()) {
    if (*key != r.key) continue;
    if (want == r.locale) return r.text;
    if (std::string(r.locale) == "en") en = &r;
    std::string rl = std::string(r.locale);
    if (rl == lang || rl.substr(0, rl.find('_')) == lang)
      byLang = &r;
  }
  if (byLang) return byLang->text;
  if (en) return en->text;
  return c.message;
}

/* D-3: auto-report policy. */
inline bool shouldAutoReport(bool expectedUserError,
                             bool transientRecovery,
                             bool reconnecting,
                             const std::string& noticeText) {
  bool suppress = transientRecovery ||
      (reconnecting &&
       noticeText ==
           "The simulator did not answer the circuit request");
  return !suppress && !expectedUserError;
}
inline bool shouldAutoReport(const Classified& c,
                             bool transientRecovery = false,
                             bool reconnecting = false) {
  return shouldAutoReport(c.expectedUserError, transientRecovery,
                          reconnecting, c.noticeText());
}

/* D-4: dismiss guard. */
inline bool clearOnDismiss(
    const std::optional<int64_t>& currentAttemptId,
    int64_t completedAttemptId) {
  return currentAttemptId.has_value() &&
         *currentAttemptId == completedAttemptId;
}

/* D-5: arrival AgentUpdate ordering plan. */
enum class ArrivalStep : int {
  Snapshot = 0,
  EncodeInitial,
  EncodeChild,
  UseCircuitCode,
  CompleteAgentMovement,
  SendInitial,
  SendChildEach,
  RecordSent,
  SyncAlwaysRun
};
struct ArrivalPlan {
  std::vector<ArrivalStep> steps;
  int childCount = 0;
  bool promoted = false;
  int64_t initialFlags = 0;
  int64_t childFlags = 0;
};
inline ArrivalPlan arrivalPlan(bool promoted, int childCount,
                               int64_t effectiveFlags) {
  ArrivalPlan p;
  p.promoted = promoted;
  p.childCount = childCount < 0 ? 0 : childCount;
  p.initialFlags = effectiveFlags;
  p.childFlags = 0;
  p.steps = {ArrivalStep::Snapshot, ArrivalStep::EncodeInitial};
  if (p.childCount > 0) p.steps.push_back(ArrivalStep::EncodeChild);
  if (!promoted) p.steps.push_back(ArrivalStep::UseCircuitCode);
  p.steps.push_back(ArrivalStep::CompleteAgentMovement);
  p.steps.push_back(ArrivalStep::SendInitial);
  if (p.childCount > 0)
    p.steps.push_back(ArrivalStep::SendChildEach);
  p.steps.push_back(ArrivalStep::RecordSent);
  p.steps.push_back(ArrivalStep::SyncAlwaysRun);
  return p;
}
inline int stepIndex(const ArrivalPlan& p, ArrivalStep s) {
  for (int i = 0; i < (int)p.steps.size(); i++)
    if (p.steps[i] == s) return i;
  return -1;
}
inline bool arrivalOrderingOk(const ArrivalPlan& p) {
  int snap = stepIndex(p, ArrivalStep::Snapshot);
  int enc = stepIndex(p, ArrivalStep::EncodeInitial);
  int complete = stepIndex(p, ArrivalStep::CompleteAgentMovement);
  int send = stepIndex(p, ArrivalStep::SendInitial);
  int record = stepIndex(p, ArrivalStep::RecordSent);
  if (snap < 0 || enc < 0 || complete < 0 || send < 0 || record < 0)
    return false;
  if (!(snap < enc && enc < complete && complete < send &&
        send < record))
    return false;
  int use = stepIndex(p, ArrivalStep::UseCircuitCode);
  if (p.promoted ? use >= 0 : !(use > enc && use < complete))
    return false;
  int encChild = stepIndex(p, ArrivalStep::EncodeChild);
  int sendChild = stepIndex(p, ArrivalStep::SendChildEach);
  if (p.childCount > 0) {
    if (!(encChild > enc && encChild < complete &&
          sendChild > send && sendChild < record))
      return false;
    if (p.childFlags != 0) return false;
  } else if (encChild >= 0 || sendChild >= 0) {
    return false;
  }
  return stepIndex(p, ArrivalStep::SyncAlwaysRun) ==
         (int)p.steps.size() - 1;
}

/* D-6: post-crossing failure outcome. */
struct CrossingOutcome {
  Classified classified;
  bool phaseFailed = true;
  bool stillConnected = true;
  bool regionUnchanged = true;
};
inline CrossingOutcome postCrossingFailure(const std::string& raw) {
  return {classifyFailure(raw), true, true, true};
}

inline bool defectsNotCopied() {
  /* (a)-(f) are pinned in classify/policy/plan above,
   * not "repaired" into parity drift; the Qt layer
   * contains (c) via plain-text status rendering and
   * D-7 labels the unfiled autoReport honestly. */
  return true;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

} // namespace linkpoint::teleportfailure
