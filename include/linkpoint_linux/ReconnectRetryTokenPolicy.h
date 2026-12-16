/* ReconnectRetryTokenPolicy.h — mirror cycle 654
 * (Linux).
 *
 * Queued parity: reconnect-token follow-on after c653
 * ConnectFailureNoticePolicy. Before this cycle
 * SessionController::retryRecovery() emitted
 * recoveryRetryRequested on EVERY invocation while the
 * snapshot was Failed+canRetry: no token, no pending
 * latch, the Session-menu Retry action stayed enabled,
 * so a double-click (or two desktop windows) issued
 * duplicate reconnect requests into the pending base
 * verb, a consumer refusal could not be correlated
 * with the request it refused, and logout/login-begin
 * had no retained request to cancel. This policy is
 * the single token latch in desktop Qt parameters:
 * one outstanding manual-retry request per terminal
 * recovery episode, identified by a monotonic token.
 *
 * Contract:
 *  D-C654-1  Exactly once per episode. issue() mints
 *            a token only for a recovery-terminal
 *            notice (c653) whose sanitised snapshot
 *            is Failed+canRetry; a second issue for
 *            the same episode (same connect attempt,
 *            attempts, maxRetries, exhausted kind)
 *            while one is pending is
 *            DuplicatePending and mints nothing.
 *            Tokens are monotonic from 1 and never
 *            reused, even after release/cancel.
 *  D-C654-2  Stale/refused never mint. A presented
 *            attempt other than the notice attempt,
 *            or a notice kind that no longer matches
 *            the snapshot's exhausted verdict, is
 *            RefusedStaleNotice; a connect-failure
 *            notice, a hidden notice, or a snapshot
 *            that is not Failed+canRetry is
 *            RefusedNotRetryable (initial connect
 *            failure still never retries reconnect,
 *            D-C653-3). No verdict but Issued
 *            mutates the latch.
 *  D-C654-3  Resolution is state-driven. observe()
 *            clears the pending token when recovery
 *            leaves Failed, canRetry is withdrawn,
 *            or the episode identity changes (a new
 *            Failed episode may then issue afresh);
 *            an unchanged Failed episode keeps the
 *            latch. release(token) clears only on an
 *            exact token match (consumer refusal);
 *            a stale token is ignored. cancel()
 *            clears pending (logout/login-begin)
 *            but keeps the sequence, so a cancelled
 *            token can never be re-minted.
 *  D-C654-4  Qt consumer: SessionController owns the
 *            latch as reconnectRetryPending /
 *            reconnectRetryToken Q_PROPERTYs with
 *            per-field equality NOTIFY, emits
 *            recoveryRetryRequested(token) only on
 *            Issued, observes every recovery apply,
 *            cancels on login-begin/logout, and
 *            main disables the Retry action while a
 *            request is pending. Qt6/moc + real base
 *            .so (U-66) remain pending labelled;
 *            arm64 full suite CI pending; #776
 *            untouched.
 */
#ifndef LINKPOINT_LINUX_RECONNECTRETRYTOKENPOLICY_H
#define LINKPOINT_LINUX_RECONNECTRETRYTOKENPOLICY_H

#include "linkpoint_linux/ConnectFailureNoticePolicy.h"
#include "linkpoint_linux/SessionRecoveryPolicy.h"

namespace linkpoint::reconnectretry {

inline constexpr int kCycle = 654;
inline constexpr int kDecisions = 4;

enum class Verdict {
    Issued = 0,
    DuplicatePending = 1,
    RefusedNotRetryable = 2,
    RefusedStaleNotice = 3,
};

/* One terminal recovery episode (D-C654-1). */
struct Episode {
    long long connectAttempt = 0;
    int attempts = 0;
    int maxRetries = 0;
    bool exhausted = false;
    bool operator==(const Episode& o) const {
        return connectAttempt == o.connectAttempt &&
               attempts == o.attempts &&
               maxRetries == o.maxRetries &&
               exhausted == o.exhausted;
    }
    bool operator!=(const Episode& o) const {
        return !(*this == o);
    }
};

struct State {
    long long pendingToken = 0; /* 0 = none */
    Episode episode;
    long long nextSequence = 1;
    bool pending() const { return pendingToken != 0; }
    bool operator==(const State& o) const {
        return pendingToken == o.pendingToken &&
               episode == o.episode &&
               nextSequence == o.nextSequence;
    }
    bool operator!=(const State& o) const {
        return !(*this == o);
    }
};

struct Result {
    State state;
    Verdict verdict;
    long long token = 0; /* minted token, Issued only */
};

inline Episode episodeFor(
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    const auto s = sessionrecovery::sanitize(raw);
    return Episode{notice.attempt, s.attempts,
                   s.maxRetries,
                   connectfailurenotice::
                       recoveryExhausted(s)};
}

/* D-C654-1/2: mint at most one token per episode. */
inline Result issue(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw,
        long long presentedAttempt) {
    namespace cfn = connectfailurenotice;
    const auto snap = sessionrecovery::sanitize(raw);
    if (presentedAttempt != notice.attempt)
        return {state, Verdict::RefusedStaleNotice, 0};
    if (!cfn::isRecoveryKind(notice.kind) ||
        !notice.retryVisible ||
        !sessionrecovery::retryAllowed(snap))
        return {state, Verdict::RefusedNotRetryable, 0};
    const bool exhausted = cfn::recoveryExhausted(snap);
    const cfn::Kind expected =
        exhausted ? cfn::Kind::RecoveryExhausted
                  : cfn::Kind::RecoveryFailed;
    if (notice.kind != expected ||
        notice.exhausted != exhausted)
        return {state, Verdict::RefusedStaleNotice, 0};
    const Episode ep = episodeFor(notice, snap);
    if (state.pending() && state.episode == ep)
        return {state, Verdict::DuplicatePending, 0};
    State next = state;
    next.pendingToken = next.nextSequence;
    next.nextSequence += 1;
    next.episode = ep;
    return {next, Verdict::Issued, next.pendingToken};
}

/* D-C654-3: a recovery emission resolves the latch
 * when the episode it was minted for is over. */
inline State observe(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    if (!state.pending()) return state;
    const auto snap = sessionrecovery::sanitize(raw);
    if (!sessionrecovery::retryAllowed(snap) ||
        episodeFor(notice, snap) != state.episode) {
        State next = state;
        next.pendingToken = 0;
        next.episode = Episode{};
        return next;
    }
    return state;
}

/* D-C654-3: consumer refusal releases only its own
 * token; a stale token never clears a newer latch. */
inline State release(const State& state, long long token) {
    if (!state.pending() || token != state.pendingToken)
        return state;
    State next = state;
    next.pendingToken = 0;
    next.episode = Episode{};
    return next;
}

/* D-C654-3: logout/login-begin cancel; the sequence
 * survives so tokens are never reused. */
inline State cancel(const State& state) {
    if (!state.pending()) return state;
    State next = state;
    next.pendingToken = 0;
    next.episode = Episode{};
    return next;
}

/* D-C654-4: the Retry action is enabled only when a
 * fresh issue would mint (visible, retryable, no
 * pending token for this episode). */
inline bool actionEnabled(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    return issue(state, notice, raw, notice.attempt)
               .verdict == Verdict::Issued;
}

inline const char* verdictName(Verdict v) {
    switch (v) {
        case Verdict::Issued: return "issued";
        case Verdict::DuplicatePending:
            return "duplicate_pending";
        case Verdict::RefusedNotRetryable:
            return "refused_not_retryable";
        case Verdict::RefusedStaleNotice:
            return "refused_stale_notice";
    }
    return "refused_not_retryable";
}

struct NotifyPlan {
    bool pending = false;
    bool token = false;
    bool any() const { return pending || token; }
};

/* D-C654-4: per-field equality NOTIFY plan. */
inline NotifyPlan notifyPlan(const State& oldS,
                             const State& newS) {
    NotifyPlan p;
    p.pending = oldS.pending() != newS.pending();
    p.token = oldS.pendingToken != newS.pendingToken;
    return p;
}

inline bool reconnectRetryTokenOk654() {
    namespace cfn = connectfailurenotice;
    namespace sr = sessionrecovery;
    cfn::Notice n;
    n.kind = cfn::Kind::RecoveryExhausted;
    n.attempt = 3;
    n.code = "recovery_failed";
    n.retryVisible = true;
    n.exhausted = true;
    const sr::Snapshot failed{sr::Phase::Failed, 3, 3,
                              true, true};
    const auto first = issue(State{}, n, failed, 3);
    if (first.verdict != Verdict::Issued ||
        first.token != 1 || !first.state.pending())
        return false;
    if (issue(first.state, n, failed, 3).verdict !=
        Verdict::DuplicatePending)
        return false;
    if (issue(State{}, n, failed, 2).verdict !=
        Verdict::RefusedStaleNotice)
        return false;
    const sr::Snapshot recon{sr::Phase::Reconnecting,
                             1, 3, true, false};
    if (observe(first.state, n, recon).pending())
        return false;
    const auto released = release(first.state, 1);
    const auto second = issue(released, n, failed, 3);
    return second.verdict == Verdict::Issued &&
           second.token == 2 &&
           !cancel(second.state).pending() &&
           cancel(second.state).nextSequence == 3;
}

} // namespace linkpoint::reconnectretry

#endif
