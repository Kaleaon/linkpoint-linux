/*
 * Linkpoint Viewer for Linux — session controller implementation.
 *
 * SPDX-License-Identifier: MIT
 */
#include "linkpoint_linux/SessionController.h"

#include <QtConcurrent/QtConcurrent>
#include <QFile>
#include <QSettings>
#include <QUuid>
#include <cstring>

#include "linkpoint_base.h"
#include "linkpoint_linux/TeleportFailurePolicy.h"
#include "linkpoint_linux/SessionRecoveryPolicy.h"
#include "linkpoint_linux/ObservableMigration.h"
#include "linkpoint_linux/SocialProfileContacts.h"
#include "linkpoint_linux/Version.h"

namespace linkpoint {

namespace {
// Distro string for LoginRequest.platformVersion, read from
// /etc/os-release (PRETTY_NAME). Falls back to "Linux".
QString readPlatformVersion() {
    QFile f("/etc/os-release");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(f.readAll());
        for (const QString& line : text.split('\n')) {
            if (line.startsWith("PRETTY_NAME=")) {
                QString v = line.mid(QString("PRETTY_NAME=").size()).trimmed();
                return v.remove('"');
            }
        }
    }
    return "Linux";
}

// Per-install device id. A random id kept on this install; the base
// hashes it into the id0/mac login fields and never sends it raw
// (LoginRequest.deviceId). Persisted under XDG config, not in the repo.
QString loadOrCreateDeviceId() {
    QSettings settings("Linkpoint", "Linkpoint Viewer");
    QString id = settings.value("device/id").toString();
    if (id.isEmpty()) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        settings.setValue("device/id", id);
    }
    return id;
}
} // namespace

SessionController::SessionController(QObject* parent)
    : QObject(parent)
    , m_platformVersion(readPlatformVersion())
    , m_deviceId(loadOrCreateDeviceId()) {}

void SessionController::setBusy(bool busy) {
    if (m_busy == busy) return;  // equal: no rebuild
    m_busy = busy;
    emit busyChanged(busy);
}

void SessionController::setLoginError(
        const QString& error, const QString& code) {
    // c633: (message, code) equality -- a code change
    // re-notifies even when the text is identical;
    // resets clear both together.
    if (m_loginError == error &&
        m_loginErrorCode == code)
        return;
    const bool codeChanged = m_loginErrorCode != code;
    m_loginError = error;
    m_loginErrorCode = code;
    if (codeChanged) emit loginErrorCodeChanged(code);
    emit loginErrorChanged(error);
}

void SessionController::setConnectResult(
        const connectresult::Retained& next) {
    // c652 D-C652-4: per-field equality NOTIFY.
    const auto plan =
        connectresult::notifyPlan(m_connectResult, next);
    if (!plan.any()) return;
    m_connectResult = next;
    if (plan.outcome)
        emit lastConnectOutcomeChanged(
            static_cast<int>(next.outcome));
    if (plan.attempt)
        emit lastConnectAttemptChanged(next.attempt);
}

void SessionController::refreshConnectFailureNotice() {
    namespace cfn = linkpoint::connectfailurenotice;
    namespace sr = linkpoint::sessionrecovery;
    const sr::Snapshot snap{
        static_cast<sr::Phase>(m_recoveryPhase),
        m_recoveryAttempts, m_recoveryMaxRetries,
        m_recoveryOnline, m_recoveryCanRetry};
    // Presented attempt is the retained attempt by
    // construction here; a stale signal presenter is
    // dropped inside evaluate (D-C653-4), and the
    // equality plan below keeps re-refreshes silent.
    const auto result = cfn::evaluate(
        m_connectResult, snap, m_connectResult.attempt);
    const cfn::Notice next =
        result.verdict == cfn::Verdict::Render
            ? result.notice
            : cfn::Notice{};
    const auto plan =
        cfn::notifyPlan(m_connectFailure, next);
    if (!plan.any()) return;
    m_connectFailure = next;
    if (plan.kind)
        emit connectFailureNoticeKindChanged(
            static_cast<int>(next.kind));
    if (plan.code)
        emit connectFailureCodeChanged(
            QString::fromStdString(next.code));
    if (plan.retryVisible)
        emit connectFailureRetryVisibleChanged(
            next.retryVisible);
    emit connectFailureNotice(
        static_cast<int>(next.kind),
        QString::fromStdString(next.code),
        QString::fromUtf8(
            cfn::sourceKey(next.kind).data(),
            static_cast<qsizetype>(
                cfn::sourceKey(next.kind).size())),
        next.retryVisible, next.attempt);
}

void SessionController::setReconnectRetry(
        const reconnectretrybudget::State& next) {
    const auto plan = reconnectretrybudget::
        notifyPlan(m_reconnectRetry, next);
    if (!plan.any()) {
        m_reconnectRetry = next;
        return;
    }
    m_reconnectRetry = next;
    if (plan.inner.pending)
        emit reconnectRetryPendingChanged(
            next.pending());
    if (plan.inner.token)
        emit reconnectRetryTokenChanged(
            next.inner.latch.pendingToken);
    if (plan.inner.blocked)
        emit reconnectRetryBlockedChanged(
            next.inner.blocked);
    if (plan.inner.outcome)
        emit reconnectRetryOutcomeChanged(
            static_cast<int>(next.inner.lastOutcome));
    if (plan.inner.outcomeToken)
        emit reconnectRetryOutcomeTokenChanged(
            next.inner.lastToken);
    if (plan.budgetRemaining)
        emit reconnectRetryBudgetRemainingChanged(
            next.budgetRemaining());
    if (plan.budgetExhausted)
        emit reconnectRetryBudgetExhaustedChanged(
            next.budgetExhausted());
}

void SessionController::login(const LoginForm& form) {
    // Single owner (c620): a second start while busy is
    // refused outright -- concurrent attempts racing to
    // overwrite the session is the defect this closes.
    if (m_busy) return;
    const qint64 attempt = ++m_attempt;
    // c652 D-C652-1: retain Pending, clear prior.
    setConnectResult(
        connectresult::begin(m_connectResult, attempt));
    // c654 D-C654-3: a new login cancels any pending
    // manual-retry request from the prior session.
    setReconnectRetry(
        reconnectretrybudget::cancel(m_reconnectRetry));
    refreshConnectFailureNotice();
    setLoginError(QString());
    setBusy(true);
    // lp_login blocks on the grid: run it off the UI thread. The
    // password is copied into the request here and the form's copy is
    // the caller's to clear; nothing is retained after the attempt.
    const QByteArray gridKey = form.gridKey.toUtf8();
    const QByteArray gridUrl = form.gridLoginUrl.toUtf8();
    const QByteArray username = form.username.toUtf8();
    const QByteArray password = form.password.toUtf8();
    const QByteArray start = form.start.toUtf8();
    const QByteArray deviceId = m_deviceId.toUtf8();
    const QByteArray platformVersion = m_platformVersion.toUtf8();

    QFuture<LpLoginResult> future = QtConcurrent::run([=] {
        LpLoginRequest req{};
        req.grid_key = gridKey.constData();
        req.grid_login_url = gridUrl.isEmpty() ? nullptr : gridUrl.constData();
        req.username = username.constData();
        req.password = password.constData();
        req.start = start.constData();
        req.mfa_token = "";
        req.mfa_hash = "";
        req.device_id = deviceId.constData();
        req.platform = "Linux";
        req.platform_version = platformVersion.constData();
        // The shell's real stamped build version (CMake project
        // VERSION via LINKPOINT_VERSION, cycle 452): login sends
        // it as `version` and folds it into viewer_digest. Until
        // this was set the field was NULL and every Linux login
        // silently used the base's 2.0.0 fallback, which the
        // LpLoginRequest contract says a shell must not ship.
        // tos_accepted / critical_read stay 0 (value-initialised):
        // no ToS/critical UI is wired in this shell yet, and the
        // contract forbids hardcoding either assertion.
        req.viewer_version = LINKPOINT_VERSION;

        LpLoginResult out{};
        char errorBuf[512] = {};
        char errorCode[64] = {};
        const int rc = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                                errorCode, sizeof(errorCode));
        if (rc != 0) {
            // Signal failure through the result's message slot is not
            // possible (out is untouched on failure), so stash the
            // error in the message field of a sentinel result: the
            // watcher below reads it back out. circuit_code == -1
            // marks the sentinel; a real login never has -1.
            LpLoginResult failed{};
            failed.circuit_code = -1;
            QByteArray msg = QByteArray(errorBuf);
            QByteArray code = QByteArray(errorCode);
            // Pack "code|message" — unpacked in the continuation.
            const QByteArray packed = code + "|" + msg;
            const int n = qMin<int>(packed.size(), 511);
            memcpy(failed.message, packed.constData(), n);
            failed.message[n] = '\0';
            return failed;
        }
        return out;
    });

    QFutureWatcher<LpLoginResult>* watcher = new QFutureWatcher<LpLoginResult>(this);
    connect(watcher, &QFutureWatcher<LpLoginResult>::finished, this, [=] {
        const LpLoginResult r = watcher->result();
        watcher->deleteLater();
        // Superseded/cancelled attempt (logout during
        // flight): drop the completion, never apply it
        // -- no session resurrection past logout (c620).
        if (attempt != m_attempt || !m_busy) return;
        if (r.circuit_code == -1) {
            const QString packed = QString::fromUtf8(r.message);
            const int sep = packed.indexOf('|');
            const QString message =
                sep >= 0 ? packed.mid(sep + 1) : packed;
            const QString code =
                sep >= 0 ? packed.left(sep)
                         : QString("login_failed");
            setBusy(false);
            // c652 D-C652-2: retain typed failure
            // (sanitised code only) for late windows.
            setConnectResult(connectresult::complete(
                m_connectResult, attempt, false,
                code.toStdString()).retained);
            refreshConnectFailureNotice();
            // c633: code rides the owner property, not
            // only this signal (main discarded it).
            setLoginError(message, code);
            emit loginFailed(message, code);
            return;
        }
        // Reset busy/error on success, before the
        // session projections re-derive (c620).
        setBusy(false);
        setLoginError(QString());
        // c652 D-C652-2: retain typed success.
        setConnectResult(connectresult::complete(
            m_connectResult, attempt, true, "").retained);
        refreshConnectFailureNotice();
        SessionInfo s;
        s.agentId = QString::fromUtf8(r.agent_id);
        s.sessionId = QString::fromUtf8(r.session_id);
        s.secureSessionId = QString::fromUtf8(r.secure_session_id);
        s.circuitCode = r.circuit_code;
        s.simIp = QString::fromUtf8(r.sim_ip);
        s.simPort = r.sim_port;
        s.seedCapability = QString::fromUtf8(r.seed_capability);
        s.firstName = QString::fromUtf8(r.first_name);
        s.lastName = QString::fromUtf8(r.last_name);
        s.regionX = r.region_x;
        s.regionY = r.region_y;
        s.message = QString::fromUtf8(r.message);
        s.mfaHash = QString::fromUtf8(r.mfa_hash);
        s.firstLoginKnown = (r.first_login != -1);
        s.firstLogin = (r.first_login == 1);
        s.inventoryRootId = QString::fromUtf8(r.inventory_root_id);
        setSession(s);
        emit loginSucceeded(s);
    });
    watcher->setFuture(future);
}

void SessionController::logout() {
    // Cancel any in-flight attempt even with no session
    // yet, and reset busy/error (c620): before this, an
    // attempt completing after logout resurrected the
    // session and a stale error survived onto the
    // re-shown dialog.
    ++m_attempt;
    setBusy(false);
    setLoginError(QString());
    // c652 D-C652-4: no stale outcome past logout;
    // the cleared generation also drops any late
    // completion for the cancelled attempt.
    setConnectResult(
        connectresult::clear(m_connectResult, m_attempt));
    // c654 D-C654-3: no pending retry past logout.
    setReconnectRetry(
        reconnectretrybudget::cancel(m_reconnectRetry));
    refreshConnectFailureNotice();
    // c647: recovery surface resets with the session --
    // no stale Failed banner over the login dialog.
    applyRecoveryState(0, 0, 0, true, false);
    // c649 D-C649-2: held inventory intents expire
    // with the session -- a give must not fire after
    // a later login.
    if (m_heldInventoryVerbs.expireAll() > 0)
        emitHeldInventoryVerbState();
    if (!m_loggedIn) return;
    lp_logout();
    const QString wasDisplayName = displayName();
    const QString wasAgentId = agentId();
    m_loggedIn = false;
    m_session = SessionInfo{};
    ++m_sessionEpoch;  // logout is a new generation (c618)
    emit loggedInChanged(false);
    if (!wasAgentId.isEmpty())
        emit agentIdChanged(QString());
    if (!wasDisplayName.isEmpty())
        emit displayNameChanged(QString());
    emit sessionEpochChanged(m_sessionEpoch);
    emit loggedOut();
}

void SessionController::openResidentProfile(
        const QString& residentId,
        const QString& displayName) {
    namespace sp = linkpoint::socialprofile;
    namespace ob = linkpoint::observable;
    const std::string id = residentId.toStdString();
    // c631: typed notice only. pendingOutcome/
    // resolveLoad still decide honesty (Unsupported
    // pending base verb, never fabricated Loaded);
    // the reason travels as an enum, not English text,
    // so applyStatus can retranslate it (c630 owner).
    const sp::Outcome o = sp::pendingOutcome(
        sp::Verb::FetchProfile, m_loggedIn, id);
    const sp::LoadResolution r = sp::resolveLoad(o, true);
    const ob::StatusNotice n = ob::profileNoticeForOpen(
        displayName.toStdString(), id,
        sp::hasValidUuid(id), m_loggedIn);
    Q_ASSERT(static_cast<int>(n.profileState) ==
             static_cast<int>(r.state));
    emit residentProfileNotice(
        displayName, residentId,
        static_cast<int>(n.profileState),
        static_cast<int>(n.profileReason));
}

void SessionController::reportTeleportFailure(
        const QString& rawReason, bool reconnecting,
        bool transientRecovery) {
    namespace tf = linkpoint::teleportfailure;
    const tf::Classified c =
        tf::classifyFailure(rawReason.toStdString());
    // c632: canonical message only -- localization is
    // the status owner's projection (main applyStatus
    // via localizedMessage for the active language),
    // so a language change re-derives the inner text
    // instead of leaving report-time locale frozen.
    emit teleportFailureNotice(
        QString::fromUtf8(c.message),
        c.reasonCode ? QString::fromUtf8(*c.reasonCode)
                     : QString(),
        c.expectedUserError,
        tf::shouldAutoReport(c, transientRecovery,
                             reconnecting));
}

void SessionController::applyRecoveryState(
        int phase, int attempts, int maxRetries,
        bool isOnline, bool canRetry) {
    namespace sr = linkpoint::sessionrecovery;
    // D-C647-1/4: invalid phase refused, never cast
    // blindly; non-Idle while logged out refused.
    if (!sr::validPhase(phase)) return;
    const auto ph = static_cast<sr::Phase>(phase);
    if (!sr::applyAllowed(m_loggedIn, ph)) return;
    const sr::Snapshot next = sr::sanitize(
        sr::Snapshot{ph, attempts, maxRetries, isOnline,
                     canRetry});
    const sr::Snapshot cur{
        static_cast<sr::Phase>(m_recoveryPhase),
        m_recoveryAttempts, m_recoveryMaxRetries,
        m_recoveryOnline, m_recoveryCanRetry};
    if (next == cur) return;  // duplicate emission
    m_recoveryPhase = static_cast<int>(next.phase);
    m_recoveryAttempts = next.attempts;
    m_recoveryMaxRetries = next.maxRetries;
    m_recoveryOnline = next.isOnline;
    m_recoveryCanRetry = next.canRetry;
    if (next.phase != cur.phase)
        emit recoveryPhaseChanged(m_recoveryPhase);
    if (next.attempts != cur.attempts)
        emit recoveryAttemptsChanged(m_recoveryAttempts);
    if (next.maxRetries != cur.maxRetries)
        emit recoveryMaxRetriesChanged(
            m_recoveryMaxRetries);
    if (next.isOnline != cur.isOnline)
        emit recoveryOnlineChanged(m_recoveryOnline);
    if (next.canRetry != cur.canRetry)
        emit recoveryCanRetryChanged(m_recoveryCanRetry);
    // c653: recovery terminal feeds the typed
    // failure notice (Retry iff canRetry).
    refreshConnectFailureNotice();
    // c654 D-C654-3: leaving Failed / canRetry
    // withdrawn / a new episode resolves the latch.
    setReconnectRetry(reconnectretrybudget::observe(
        m_reconnectRetry, m_connectFailure, next));
    // c649 D-C649-2: Recovered drains held auto-retry
    // reads exactly once as typed dispatch requests;
    // save/create/give stay held awaiting reconfirm.
    if (next.phase ==
            sr::Phase::Recovered &&
        cur.phase != sr::Phase::Recovered) {
        // c650 D-C650-2: drainOnRecovered() only on
        // proven logged-in + capability.
        const auto drained =
            m_heldInventoryVerbs.drainOnRecoveredGated(
                m_loggedIn, m_inventoryVerbCapability);
        for (const auto& h : drained)
            emit inventoryVerbDispatchRequested(
                static_cast<int>(h.verb),
                QString::fromStdString(h.targetKey));
        if (!drained.empty() ||
            m_heldInventoryVerbs.anyAwaitingUser())
            emitHeldInventoryVerbState();
    }
}

void SessionController::retryRecovery() {
    namespace sr = linkpoint::sessionrecovery;
    const sr::Snapshot cur{
        static_cast<sr::Phase>(m_recoveryPhase),
        m_recoveryAttempts, m_recoveryMaxRetries,
        m_recoveryOnline, m_recoveryCanRetry};
    // D-C647-4 + D-C654-1/2: only a recovery-terminal
    // notice over Failed+canRetry mints, exactly once
    // per episode; duplicate/stale/refused emit
    // nothing. Typed request for the pending base
    // verb (U-66), snapshot untouched.
    const auto result = reconnectretrybudget::issue(
        m_reconnectRetry, m_connectFailure, cur,
        m_connectFailure.attempt);
    if (result.verdict !=
        reconnectretrybudget::IssueVerdict::Issued)
        return;
    setReconnectRetry(result.state);
    emit recoveryRetryRequested(result.token);
}

void SessionController::releaseReconnectRetry(
        qint64 token) {
    // D-C655-4: the c654 spelling is RefusedRetryable.
    resolveReconnectRetry(
        token, static_cast<int>(reconnectretryresolution::
                                    Outcome::
                                        RefusedRetryable));
}

void SessionController::resolveReconnectRetry(
        qint64 token, int outcome) {
    namespace rrr = reconnectretryresolution;
    namespace rrb = reconnectretrybudget;
    // D-C655-3: invalid outcome refused untouched.
    if (!rrr::validOutcome(outcome)) return;
    const auto o = static_cast<rrr::Outcome>(outcome);
    const auto result =
        rrb::resolve(m_reconnectRetry, token, o);
    if (result.verdict != rrr::ResolveVerdict::Resolved)
        return;
    setReconnectRetry(result.state);
    // D-C656-3: the refusal that spends the last
    // budget carries the budget-exhausted key.
    const auto key =
        o == rrr::Outcome::RefusedRetryable &&
                result.state.budgetExhausted()
            ? rrb::budgetExhaustedKey()
            : rrr::sourceKey(o);
    emit reconnectRetryResolved(
        token, outcome,
        QString::fromUtf8(key.data(),
                          static_cast<qsizetype>(
                              key.size())));
}

void SessionController::setSession(const SessionInfo& session) {
    // GUI thread only (watcher continuation); equality-
    // guarded NOTIFY (c615): same-value re-login emits
    // nothing for unchanged properties.
    const bool wasLoggedIn = m_loggedIn;
    const QString wasDisplayName = displayName();
    const QString wasAgentId = agentId();
    // Identical refresh (same identity/session/region/
    // seed): suppress every NOTIFY, epoch included --
    // nothing a reader derives can have changed (c618).
    const bool identical = wasLoggedIn &&
        m_session.agentId == session.agentId &&
        m_session.sessionId == session.sessionId &&
        m_session.secureSessionId ==
            session.secureSessionId &&
        m_session.circuitCode == session.circuitCode &&
        m_session.simIp == session.simIp &&
        m_session.simPort == session.simPort &&
        m_session.seedCapability ==
            session.seedCapability &&
        m_session.regionX == session.regionX &&
        m_session.regionY == session.regionY &&
        m_session.inventoryRootId ==
            session.inventoryRootId &&
        m_session.displayName() == session.displayName();
    m_session = session;
    m_loggedIn = true;
    if (identical) return;
    // c649 D-C649-2: a new generation (account
    // switch/renewal) expires held intents from the
    // previous identity.
    if (m_heldInventoryVerbs.expireAll() > 0)
        emitHeldInventoryVerbState();
    ++m_sessionEpoch;
    if (!wasLoggedIn) emit loggedInChanged(true);
    if (agentId() != wasAgentId)
        emit agentIdChanged(agentId());
    if (displayName() != wasDisplayName)
        emit displayNameChanged(displayName());
    // Last: epoch readers re-derive title/status/dock/
    // viewport even on a same-name account switch where
    // loggedIn/displayName never fired (c618).
    emit sessionEpochChanged(m_sessionEpoch);
}


void SessionController::emitHeldInventoryVerbState() {
    // c650 D-C650-3: equality-guarded NOTIFY --
    // unchanged fields never clobber transient
    // notices (c630 owner rule).
    const auto next =
        inventoryverblifecycle::heldState(
            m_heldInventoryVerbs);
    const auto plan = inventoryverblifecycle::
        notifyPlan(m_lastHeldInventoryState, next);
    m_lastHeldInventoryState = next;
    if (plan.count)
        emit heldInventoryVerbCountChanged(next.count);
    if (plan.awaiting)
        emit inventoryVerbAwaitingUserChanged(
            next.awaiting);
    if (plan.verb)
        emit heldInventoryVerbChanged(
            next.oldestAwaitingVerb);
    if (plan.target)
        emit heldInventoryTargetChanged(
            QString::fromStdString(
                next.oldestAwaitingTarget));
}

void SessionController::requestInventoryVerb(
        int verb, const QString& targetKey,
        bool argumentsValid) {
    namespace iv = linkpoint::inventoryverb;
    namespace sr = linkpoint::sessionrecovery;
    const bool valid = iv::validVerb(verb);
    const iv::Verb v = valid ? static_cast<iv::Verb>(verb)
                             : iv::Verb::GiveItem;
    const iv::GateInput in{
        v, valid, argumentsValid, m_loggedIn,
        m_inventoryVerbCapability,
        static_cast<sr::Phase>(m_recoveryPhase),
        m_recoveryOnline};
    const iv::Plan plan = iv::gate(in);
    const auto action = m_heldInventoryVerbs.submit(
        v, targetKey.toStdString(), plan);
    // c650 D-C650-1: any submit may supersede a
    // stale held twin; equality NOTIFY keeps this
    // silent when nothing actually changed.
    emitHeldInventoryVerbState();
    if (action ==
        inventoryverbconsumer::QueueAction::DispatchNow) {
        emit inventoryVerbDispatchRequested(verb,
                                            targetKey);
        return;
    }
    emit inventoryVerbNotice(
        static_cast<int>(plan.outcome),
        static_cast<int>(plan.reason),
        static_cast<int>(plan.disposition),
        QString::fromUtf8(plan.sourceKey.data(),
                          static_cast<int>(
                              plan.sourceKey.size())));
}

void SessionController::confirmHeldInventoryVerb() {
    namespace iv = linkpoint::inventoryverb;
    namespace sr = linkpoint::sessionrecovery;
    for (const auto& h : m_heldInventoryVerbs.held()) {
        if (!h.awaitingUser) continue;
        const iv::GateInput in{
            h.verb, true, true, m_loggedIn,
            m_inventoryVerbCapability,
            static_cast<sr::Phase>(m_recoveryPhase),
            m_recoveryOnline};
        const iv::Plan plan = iv::gate(in);
        const QString target =
            QString::fromStdString(h.targetKey);
        const int verb = static_cast<int>(h.verb);
        const auto heldVerb = h.verb;
        const std::string heldTarget = h.targetKey;
        // c650 D-C650-2: dropped-expired also moves
        // held state; notice carries the new reason.
        const auto outcome =
            m_heldInventoryVerbs.confirmOutcome(
                heldVerb, heldTarget, plan);
        emitHeldInventoryVerbState();
        if (outcome == inventoryverbconsumer::
                           ConfirmOutcome::Dispatched) {
            emit inventoryVerbDispatchRequested(verb,
                                                target);
        } else {
            emit inventoryVerbNotice(
                static_cast<int>(plan.outcome),
                static_cast<int>(plan.reason),
                static_cast<int>(plan.disposition),
                QString::fromUtf8(
                    plan.sourceKey.data(),
                    static_cast<int>(
                        plan.sourceKey.size())));
        }
        return;  // oldest awaiting only, one per action
    }
}

void SessionController::discardHeldInventoryVerb() {
    for (const auto& h : m_heldInventoryVerbs.held()) {
        if (!h.awaitingUser) continue;
        const auto heldVerb = h.verb;
        const std::string heldTarget = h.targetKey;
        if (m_heldInventoryVerbs.discard(heldVerb,
                                         heldTarget))
            emitHeldInventoryVerbState();
        return;
    }
}

} // namespace linkpoint
