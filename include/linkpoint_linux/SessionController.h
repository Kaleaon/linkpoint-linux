/*
 * Linkpoint Viewer for Linux — session controller.
 *
 * SPDX-License-Identifier: MIT
 *
 * Owns the login/logout calls into linkpoint-base through its C ABI
 * (include/linkpoint_base.h) and keeps them off the UI thread: lp_login
 * blocks on the grid, so it runs on a worker thread and reports back
 * via Qt signals. The controller holds no credentials after login —
 * the password lives only in the dialog's line edit for the duration
 * of the attempt and is cleared on success or failure.
 *
 * Session state surfaced: agent/session ids, region, seed capability,
 * display name, first-login flag (base U-56 — the grid's first_login,
 * NOT the install first-run flag; the two must never be conflated).
 */
#ifndef LINKPOINT_LINUX_SESSIONCONTROLLER_H
#define LINKPOINT_LINUX_SESSIONCONTROLLER_H

#include <QObject>
#include <QString>

#include "linkpoint_linux/ConnectFailureNoticePolicy.h"
#include "linkpoint_linux/ConnectResultRetentionPolicy.h"
#include "linkpoint_linux/InventoryVerbConsumer.h"
#include "linkpoint_linux/InventoryVerbLifecyclePolicy.h"
#include "linkpoint_linux/LoginDialog.h"
#include "linkpoint_linux/ReconnectRetryBudgetPolicy.h"

namespace linkpoint {

struct SessionInfo {
    QString agentId;
    QString sessionId;
    QString secureSessionId;
    int circuitCode = 0;
    QString simIp;
    int simPort = 0;
    QString seedCapability;
    QString firstName;
    QString lastName;
    int regionX = 0;
    int regionY = 0;
    QString message;
    QString mfaHash;
    bool firstLogin = false;
    bool firstLoginKnown = false;
    QString inventoryRootId;

    QString displayName() const {
        // Empty parts must not yield " " / trailing space
        // (c616): an empty displayName is empty, so the
        // equality guard and title binding stay honest.
        if (firstName.isEmpty()) return lastName;
        if (lastName.isEmpty()) return firstName;
        return firstName + " " + lastName;
    }
};

class SessionController : public QObject {
    Q_OBJECT
    // Cycle 615 (Apple PR #192 @Observable): fine-grained
    // observable state. Per-property NOTIFY, equality-
    // guarded in setSession/logout -- never a coarse
    // object-wide changed(). Internal members (device id,
    // platform version, raw SessionInfo) stay unexposed
    // (@ObservationIgnored equivalent: no property).
    Q_PROPERTY(bool loggedIn READ isLoggedIn
               NOTIFY loggedInChanged)
    Q_PROPERTY(QString displayName READ displayName
               NOTIFY displayNameChanged)
    // Cycle 618: account identity + generation. A
    // same-name account switch (or same-agent session
    // renewal) changes neither loggedIn nor displayName,
    // so without these every bound reader went stale
    // while the raw SessionInfo was silently replaced.
    // sessionEpoch is monotonic, never resets (logout
    // and re-login are new generations); its NOTIFY is
    // emitted last so readers re-derive from final state.
    Q_PROPERTY(QString agentId READ agentId
               NOTIFY agentIdChanged)
    Q_PROPERTY(qint64 sessionEpoch READ sessionEpoch
               NOTIFY sessionEpochChanged)
    // Cycle 620 (design D693 App. C.42): single owner.
    // busy/loginError belong to the attempt owner
    // (this controller), observed -- not dialog-owned
    // copies reset by scattered handlers, and not a
    // one-shot signal a stopped listener would miss.
    // Reset on success and on logout; the dialog is a
    // bound projection of these.
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString loginError READ loginError
               NOTIFY loginErrorChanged)
    // Cycle 633: the LoginFailure code is typed owner
    // state beside the message -- identity for
    // equality/retranslation, never rendered raw for
    // a known code (observable::loginErrorDisplay).
    Q_PROPERTY(QString loginErrorCode
               READ loginErrorCode
               NOTIFY loginErrorCodeChanged)
    // Cycle 647 (base #33 session recovery): typed
    // owner state mirroring SessionRecoveryState --
    // phase is sessionrecovery::Phase as int (base
    // RecoveryPhase order), attempts/maxRetries the
    // bounded budget, online the monitor state (offline
    // pauses, burns no attempts), canRetry Failed-only.
    // Per-property NOTIFY, equality on the sanitised
    // snapshot (D-C647-2/4). Feed is U-66 pending: no
    // base .so recovery verb exists yet, nothing here
    // fabricates a reconnect.
    Q_PROPERTY(int recoveryPhase READ recoveryPhase
               NOTIFY recoveryPhaseChanged)
    Q_PROPERTY(int recoveryAttempts
               READ recoveryAttempts
               NOTIFY recoveryAttemptsChanged)
    Q_PROPERTY(int recoveryMaxRetries
               READ recoveryMaxRetries
               NOTIFY recoveryMaxRetriesChanged)
    Q_PROPERTY(bool recoveryOnline READ recoveryOnline
               NOTIFY recoveryOnlineChanged)
    Q_PROPERTY(bool recoveryCanRetry
               READ recoveryCanRetry
               NOTIFY recoveryCanRetryChanged)
    // Cycle 649 (Qt consumer of c648 gate): typed
    // capability + held-intent state. Capability is
    // false until the base .so probe proves the
    // inventory-verb export (U-66) -- never assumed.
    Q_PROPERTY(bool inventoryVerbCapability
               READ inventoryVerbCapability
               NOTIFY inventoryVerbCapabilityChanged)
    Q_PROPERTY(int heldInventoryVerbCount
               READ heldInventoryVerbCount
               NOTIFY heldInventoryVerbCountChanged)
    Q_PROPERTY(bool inventoryVerbAwaitingUser
               READ inventoryVerbAwaitingUser
               NOTIFY inventoryVerbAwaitingUserChanged)
    // Cycle 650 (D-C650-3): oldest awaiting identity
    // so confirm/discard are never blind; -1/empty
    // when nothing awaits the user.
    Q_PROPERTY(int heldInventoryVerb
               READ heldInventoryVerb
               NOTIFY heldInventoryVerbChanged)
    Q_PROPERTY(QString heldInventoryTarget
               READ heldInventoryTarget
               NOTIFY heldInventoryTargetChanged)
    // Cycle 652 (connect-result retention): typed
    // retained outcome + attempt generation, so a
    // window opened/recreated after completion reads
    // the result instead of missing a one-shot
    // signal (multi-window desktop). Outcome is
    // connectresult::Outcome as int; the failure
    // code stays loginErrorCode (c633), no message
    // or session secret is retained here.
    Q_PROPERTY(int lastConnectOutcome
               READ lastConnectOutcome
               NOTIFY lastConnectOutcomeChanged)
    Q_PROPERTY(qint64 lastConnectAttempt
               READ lastConnectAttempt
               NOTIFY lastConnectAttemptChanged)
    // Cycle 653 (connect-failure typed notice): the
    // unified terminal-failure notice over the c652
    // retained result + c647 recovery snapshot.
    // Kind is connectfailurenotice::Kind as int; the
    // code is sanitised only (D-C653-1); Retry
    // visible iff recovery canRetry (D-C653-3).
    Q_PROPERTY(int connectFailureNoticeKind
               READ connectFailureNoticeKind
               NOTIFY connectFailureNoticeKindChanged)
    Q_PROPERTY(QString connectFailureCode
               READ connectFailureCode
               NOTIFY connectFailureCodeChanged)
    Q_PROPERTY(bool connectFailureRetryVisible
               READ connectFailureRetryVisible
               NOTIFY connectFailureRetryVisibleChanged)
    // Cycle 654 (reconnect-retry token latch): one
    // outstanding manual-retry request per terminal
    // recovery episode; token 0 = none pending.
    Q_PROPERTY(bool reconnectRetryPending
               READ reconnectRetryPending
               NOTIFY reconnectRetryPendingChanged)
    Q_PROPERTY(qint64 reconnectRetryToken
               READ reconnectRetryToken
               NOTIFY reconnectRetryTokenChanged)
    // Cycle 655 (reconnect-retry resolution): typed
    // retained consumer outcome + terminal block, so
    // a late window reads why Retry is disabled.
    // Outcome is reconnectretryresolution::Outcome.
    Q_PROPERTY(bool reconnectRetryBlocked
               READ reconnectRetryBlocked
               NOTIFY reconnectRetryBlockedChanged)
    Q_PROPERTY(int reconnectRetryOutcome
               READ reconnectRetryOutcome
               NOTIFY reconnectRetryOutcomeChanged)
    Q_PROPERTY(qint64 reconnectRetryOutcomeToken
               READ reconnectRetryOutcomeToken
               NOTIFY reconnectRetryOutcomeTokenChanged)
    // Cycle 656 (reconnect-retry refusal budget):
    // retryable refusals left for this episode; a
    // late window reads why Retry stays disabled.
    Q_PROPERTY(int reconnectRetryBudgetRemaining
               READ reconnectRetryBudgetRemaining
               NOTIFY reconnectRetryBudgetRemainingChanged)
    Q_PROPERTY(bool reconnectRetryBudgetExhausted
               READ reconnectRetryBudgetExhausted
               NOTIFY reconnectRetryBudgetExhaustedChanged)

public:
    explicit SessionController(QObject* parent = nullptr);

    bool isLoggedIn() const { return m_loggedIn; }
    QString displayName() const {
        return m_loggedIn ? m_session.displayName()
                          : QString();
    }
    QString agentId() const {
        return m_loggedIn ? m_session.agentId : QString();
    }
    qint64 sessionEpoch() const { return m_sessionEpoch; }
    bool isBusy() const { return m_busy; }
    QString loginError() const { return m_loginError; }
    QString loginErrorCode() const {
        return m_loginErrorCode;
    }
    int recoveryPhase() const { return m_recoveryPhase; }
    int recoveryAttempts() const {
        return m_recoveryAttempts;
    }
    int recoveryMaxRetries() const {
        return m_recoveryMaxRetries;
    }
    bool recoveryOnline() const {
        return m_recoveryOnline;
    }
    bool recoveryCanRetry() const {
        return m_recoveryCanRetry;
    }
    bool inventoryVerbCapability() const {
        return m_inventoryVerbCapability;
    }
    int heldInventoryVerbCount() const {
        return static_cast<int>(m_heldInventoryVerbs.size());
    }
    bool inventoryVerbAwaitingUser() const {
        return m_heldInventoryVerbs.anyAwaitingUser();
    }
    int heldInventoryVerb() const {
        return inventoryverblifecycle::heldState(
                   m_heldInventoryVerbs)
            .oldestAwaitingVerb;
    }
    QString heldInventoryTarget() const {
        return QString::fromStdString(
            inventoryverblifecycle::heldState(
                m_heldInventoryVerbs)
                .oldestAwaitingTarget);
    }
    int lastConnectOutcome() const {
        return static_cast<int>(m_connectResult.outcome);
    }
    qint64 lastConnectAttempt() const {
        return m_connectResult.attempt;
    }
    int connectFailureNoticeKind() const {
        return static_cast<int>(m_connectFailure.kind);
    }
    QString connectFailureCode() const {
        return QString::fromStdString(
            m_connectFailure.code);
    }
    bool connectFailureRetryVisible() const {
        return m_connectFailure.retryVisible;
    }
    bool reconnectRetryPending() const {
        return m_reconnectRetry.pending();
    }
    qint64 reconnectRetryToken() const {
        return m_reconnectRetry.inner.latch.pendingToken;
    }
    bool reconnectRetryBlocked() const {
        return m_reconnectRetry.inner.blocked;
    }
    int reconnectRetryOutcome() const {
        return static_cast<int>(
            m_reconnectRetry.inner.lastOutcome);
    }
    qint64 reconnectRetryOutcomeToken() const {
        return m_reconnectRetry.inner.lastToken;
    }
    int reconnectRetryBudgetRemaining() const {
        return m_reconnectRetry.budgetRemaining();
    }
    bool reconnectRetryBudgetExhausted() const {
        return m_reconnectRetry.budgetExhausted();
    }
    const SessionInfo& session() const { return m_session; }

    // Platform strings sent with every login (LoginRequest.platform /
    // platformVersion). platformVersion is the distro string, read from
    // /etc/os-release at construction; "Linux" when unreadable.
    QString platformVersion() const { return m_platformVersion; }

public slots:
    void login(const LoginForm& form);
    void logout();
    // Cycle 612 (Android PR #851): classify + localize a
    // raw TeleportFailed reason and emit
    // teleportFailureNotice. Expected server rejections
    // (invalid_tport etc.) carry autoReport=false. No
    // bug reporter on Linux yet -- the flag rides the
    // signal, nothing is filed here (labelled, U-66:
    // base .so absent, wire feed pending).
    // Cycle 613 (Apple PR #207): open the single
    // canonical resident profile target. Nil UUID is
    // refused; pending base verb is honest
    // Unsupported, never fabricated bio (U-66).
    void openResidentProfile(const QString& residentId,
                             const QString& displayName);
    // Cycle 632: no locale tag -- the signal carries
    // the canonical classified message + reason code
    // as data; main localizes at projection time for
    // the active language (c630 owner).
    void reportTeleportFailure(const QString& rawReason,
                               bool reconnecting = false,
                               bool transientRecovery = false);
    // Cycle 647: apply one base SessionRecoveryState
    // emission. Invalid phase refused; non-Idle while
    // logged out refused (no banner over the login
    // dialog); sanitised + equality-guarded NOTIFYs.
    void applyRecoveryState(int phase, int attempts,
                            int maxRetries, bool isOnline,
                            bool canRetry);
    // Cycle 647: manual retry (Session menu). Accepted
    // only Failed+canRetry; emits the typed request for
    // the pending base verb (U-66), never fakes a
    // reconnect or mutates the snapshot. Cycle 654:
    // exactly once per episode -- a duplicate while a
    // token is pending mints/emits nothing (D-C654-1).
    void retryRecovery();
    // Cycle 654: the base-verb consumer refuses a
    // request by its exact token (D-C654-3); a stale
    // token never clears a newer latch.
    void releaseReconnectRetry(qint64 token);
    // Cycle 655: typed consumer resolution (outcome
    // is reconnectretryresolution::Outcome as int,
    // invalid refused untouched, D-C655-3).
    void resolveReconnectRetry(qint64 token,
                               int outcome);
    // Cycle 649: submit one inventory verb through
    // the c648 gate + held queue (D-C649-1/2). Verb
    // is inventoryverb::Verb as int, refused when
    // invalid; targetKey identifies the item/task.
    // Dispatch emits the typed request for the
    // pending base .so verb (U-66); every other
    // outcome emits the typed notice. Nothing is
    // fabricated while capability is absent.
    void requestInventoryVerb(int verb,
                              const QString& targetKey,
                              bool argumentsValid = true);
    // Cycle 649: confirm/discard the oldest held
    // intent awaiting the user (inline actions,
    // D-C649-3). Confirm re-gates; only Dispatch
    // releases it.
    void confirmHeldInventoryVerb();
    void discardHeldInventoryVerb();

signals:
    void loggedInChanged(bool loggedIn);
    void displayNameChanged(const QString& displayName);
    void agentIdChanged(const QString& agentId);
    void sessionEpochChanged(qint64 sessionEpoch);
    void busyChanged(bool busy);
    void loginErrorChanged(const QString& error);
    void loginErrorCodeChanged(const QString& code);
    void loginSucceeded(const SessionInfo& session);
    void loginFailed(const QString& message, const QString& code);
    void loggedOut();
    // c631: typed profile notice -- displayName and
    // residentId are data, loadState/reasonKind are
    // observable::ProfileNoticeState/Reason casts;
    // no preformatted/localized text crosses here.
    void residentProfileNotice(const QString& displayName,
                               const QString& residentId,
                               int loadState,
                               int reasonKind);
    // c632: message is the canonical classified text
    // (never localized here, never the raw token for
    // a known code); reasonCode/flags are data.
    void teleportFailureNotice(const QString& message,
                               const QString& reasonCode,
                               bool expectedUserError,
                               bool autoReport);
    void recoveryPhaseChanged(int phase);
    void recoveryAttemptsChanged(int attempts);
    void recoveryMaxRetriesChanged(int maxRetries);
    void recoveryOnlineChanged(bool online);
    void recoveryCanRetryChanged(bool canRetry);
    // c647: typed manual-retry request; the base verb
    // that consumes it is U-66 pending. c654: carries
    // the minted token so a refusal can be correlated.
    void recoveryRetryRequested(qint64 token);
    void reconnectRetryPendingChanged(bool pending);
    void reconnectRetryTokenChanged(qint64 token);
    void reconnectRetryBlockedChanged(bool blocked);
    void reconnectRetryOutcomeChanged(int outcome);
    void reconnectRetryOutcomeTokenChanged(
        qint64 token);
    // c655: typed resolution (token + outcome int +
    // catalogue source key), Resolved only.
    void reconnectRetryResolved(
        qint64 token, int outcome,
        const QString& sourceKey);
    void reconnectRetryBudgetRemainingChanged(
        int remaining);
    void reconnectRetryBudgetExhaustedChanged(
        bool exhausted);
    void inventoryVerbCapabilityChanged(bool present);
    void heldInventoryVerbCountChanged(int count);
    void inventoryVerbAwaitingUserChanged(bool awaiting);
    void heldInventoryVerbChanged(int verb);
    void heldInventoryTargetChanged(
        const QString& target);
    void lastConnectOutcomeChanged(int outcome);
    void lastConnectAttemptChanged(qint64 attempt);
    void connectFailureNoticeKindChanged(int kind);
    void connectFailureCodeChanged(
        const QString& code);
    void connectFailureRetryVisibleChanged(
        bool retryVisible);
    // c653: typed notice (kind as int + sanitised
    // code + source key + retry verdict + attempt);
    // main projects catalogue text at render time.
    // Kind None clears a previously shown notice.
    void connectFailureNotice(int kind,
                              const QString& code,
                              const QString& sourceKey,
                              bool retryVisible,
                              qint64 attempt);
    // c649: typed notice (inventoryverb Outcome/
    // Reason/Disposition as ints + source key);
    // main projects catalogue text at render time.
    void inventoryVerbNotice(int outcome, int reason,
                             int disposition,
                             const QString& sourceKey);
    // c649: typed dispatch request for the pending
    // base .so verb (U-66).
    void inventoryVerbDispatchRequested(
        int verb, const QString& targetKey);

private:
    void setSession(const SessionInfo& session);
    void setBusy(bool busy);
    void setConnectResult(
        const connectresult::Retained& next);
    // c653: re-evaluate the typed failure notice
    // from retained result + recovery snapshot.
    void refreshConnectFailureNotice();
    // c654: apply a latch transition with per-field
    // equality NOTIFY (D-C654-4).
    void setReconnectRetry(
        const reconnectretrybudget::State& next);
    void setLoginError(const QString& error,
                       const QString& code = QString());

    bool m_loggedIn = false;
    bool m_busy = false;
    // c647 recovery snapshot (sanitised, D-C647-2).
    int m_recoveryPhase = 0;  // Phase::Idle
    int m_recoveryAttempts = 0;
    int m_recoveryMaxRetries = 0;
    bool m_recoveryOnline = true;
    bool m_recoveryCanRetry = false;
    // c649 held inventory-verb intents (D-C649-1/2);
    // capability false until .so probe (U-66).
    bool m_inventoryVerbCapability = false;
    inventoryverbconsumer::HeldQueue
        m_heldInventoryVerbs;
    // c650 D-C650-3: last emitted held state;
    // NOTIFY only fields that changed.
    inventoryverblifecycle::HeldState
        m_lastHeldInventoryState;
    void emitHeldInventoryVerbState();
    // c652 retained connect result (D-C652-1..4).
    connectresult::Retained m_connectResult;
    // c653 typed failure notice (D-C653-1..4).
    connectfailurenotice::Notice m_connectFailure;
    // c654 reconnect-retry token latch (D-C654-1..4).
    reconnectretrybudget::State m_reconnectRetry;
    QString m_loginError;
    QString m_loginErrorCode;  // c633 typed identity
    // Attempt generation (c620): advanced on every
    // start and on logout/cancel; a completion for a
    // superseded generation is dropped, never applied.
    qint64 m_attempt = 0;
    qint64 m_sessionEpoch = 0;
    SessionInfo m_session;
    QString m_platformVersion;
    QString m_deviceId; // random per-install id; hashed by the base, never sent raw
};

} // namespace linkpoint

#endif // LINKPOINT_LINUX_SESSIONCONTROLLER_H
