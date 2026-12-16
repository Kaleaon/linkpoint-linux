/* ReconnectRetryResolutionPolicy.h — mirror cycle
 * 655 (Linux).
 *
 * Adjacent past c654 ReconnectRetryTokenPolicy. Before
 * this cycle the base-verb consumer's answer was a bare
 * releaseReconnectRetry(token): no typed outcome was
 * retained, so a desktop window opened after a refusal
 * could not read why Retry was enabled again, a
 * terminal refusal was indistinguishable from a
 * retryable one (the user could re-issue into the same
 * refusing verb in a loop for the same episode),
 * issue() silently overwrote a pending token minted
 * for a different episode, and sequence exhaustion was
 * unguarded. This policy wraps the c654 latch with a
 * typed, retained resolution in desktop Qt parameters.
 *
 * Contract:
 *  D-C655-1  Typed resolution, retained. resolve()
 *            takes Accepted / RefusedRetryable /
 *            RefusedTerminal for the exact pending
 *            token and retains (outcome, token) so a
 *            late window reads it instead of missing a
 *            one-shot signal. Accepted keeps the latch
 *            pending until observe() sees recovery
 *            leave Failed (no duplicate while the
 *            reconnect starts) and is terminal for
 *            resolution: a later resolve for that token
 *            is AlreadyResolved, never a release.
 *  D-C655-2  Refusal classes differ. RefusedRetryable
 *            clears the latch and the same episode may
 *            issue afresh (new token, never reused).
 *            RefusedTerminal clears the latch but
 *            blocks re-issue for that exact episode
 *            (RefusedBlockedTerminal) until observe()
 *            sees the episode change / recovery leave
 *            Failed+canRetry, or cancel() on
 *            login-begin/logout — no refusal loop.
 *  D-C655-3  Stale/invalid never mutate. A token that
 *            is not the pending token is StaleToken,
 *            resolve with nothing pending is NoPending,
 *            an outcome outside the enum (incl. None)
 *            is InvalidOutcome; none of them touch the
 *            latch, the block, or the retained outcome.
 *            issue() while ANY token is pending is
 *            DuplicatePending (a different episode no
 *            longer overwrites the outstanding token),
 *            and a sequence at its ceiling is
 *            RefusedSequenceExhausted, never overflow.
 *  D-C655-4  Qt consumer: SessionController owns the
 *            resolution state as reconnectRetryBlocked
 *            / reconnectRetryOutcome /
 *            reconnectRetryOutcomeToken Q_PROPERTYs
 *            beside the c654 pending/token pair, with
 *            per-field equality NOTIFY, a typed
 *            reconnectRetryResolved(token, outcome,
 *            sourceKey) signal only on Resolved, and
 *            main disables Retry while pending OR
 *            terminally blocked. The c654
 *            releaseReconnectRetry slot stays as the
 *            RefusedRetryable spelling. Qt6/moc + real
 *            base .so (U-66) remain pending labelled;
 *            arm64 full suite CI pending; #776
 *            untouched.
 */
#ifndef LINKPOINT_LINUX_RECONNECTRETRYRESOLUTIONPOLICY_H
#define LINKPOINT_LINUX_RECONNECTRETRYRESOLUTIONPOLICY_H

#include <limits>
#include <string_view>

#include "linkpoint_linux/ReconnectRetryTokenPolicy.h"

namespace linkpoint::reconnectretryresolution {

inline constexpr int kCycle = 655;
inline constexpr int kDecisions = 4;

enum class Outcome {
    None = 0,
    Accepted = 1,
    RefusedRetryable = 2,
    RefusedTerminal = 3,
};

enum class IssueVerdict {
    Issued = 0,
    DuplicatePending = 1,
    RefusedNotRetryable = 2,
    RefusedStaleNotice = 3,
    RefusedBlockedTerminal = 4,
    RefusedSequenceExhausted = 5,
};

enum class ResolveVerdict {
    Resolved = 0,
    StaleToken = 1,
    NoPending = 2,
    InvalidOutcome = 3,
    AlreadyResolved = 4,
};

inline bool validOutcome(int v) {
    return v >= 1 && v <= 3;
}

struct State {
    reconnectretry::State latch;
    reconnectretry::Episode blockedEpisode;
    bool blocked = false;
    Outcome lastOutcome = Outcome::None;
    long long lastToken = 0;
    bool pending() const { return latch.pending(); }
    bool operator==(const State& o) const {
        return latch == o.latch &&
               blockedEpisode == o.blockedEpisode &&
               blocked == o.blocked &&
               lastOutcome == o.lastOutcome &&
               lastToken == o.lastToken;
    }
    bool operator!=(const State& o) const {
        return !(*this == o);
    }
};

struct IssueResult {
    State state;
    IssueVerdict verdict;
    long long token = 0;
};

struct ResolveResult {
    State state;
    ResolveVerdict verdict;
};

/* D-C655-2/3: validate via the c654 gate on a dummy
 * latch (so a ceiling sequence cannot overflow inside
 * it), then apply pending/block/ceiling rules. */
inline IssueResult issue(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw,
        long long presentedAttempt) {
    namespace rr = reconnectretry;
    const rr::State dummy{0, rr::Episode{}, 1};
    const auto probe =
        rr::issue(dummy, notice, raw, presentedAttempt);
    if (probe.verdict != rr::Verdict::Issued) {
        const IssueVerdict v =
            probe.verdict ==
                    rr::Verdict::RefusedStaleNotice
                ? IssueVerdict::RefusedStaleNotice
                : IssueVerdict::RefusedNotRetryable;
        return {state, v, 0};
    }
    if (state.pending())
        return {state, IssueVerdict::DuplicatePending, 0};
    const auto ep = rr::episodeFor(notice, raw);
    if (state.blocked && state.blockedEpisode == ep)
        return {state,
                IssueVerdict::RefusedBlockedTerminal, 0};
    if (state.latch.nextSequence <= 0 ||
        state.latch.nextSequence ==
            std::numeric_limits<long long>::max())
        return {state,
                IssueVerdict::RefusedSequenceExhausted,
                0};
    State next = state;
    next.latch.pendingToken = next.latch.nextSequence;
    next.latch.nextSequence += 1;
    next.latch.episode = ep;
    next.lastOutcome = Outcome::None;
    next.lastToken = next.latch.pendingToken;
    return {next, IssueVerdict::Issued,
            next.latch.pendingToken};
}

/* D-C655-1/2/3: typed consumer resolution. */
inline ResolveResult resolve(const State& state,
                             long long token,
                             Outcome outcome) {
    if (!validOutcome(static_cast<int>(outcome)))
        return {state, ResolveVerdict::InvalidOutcome};
    if (!state.pending())
        return {state, ResolveVerdict::NoPending};
    if (token == 0 || token != state.latch.pendingToken)
        return {state, ResolveVerdict::StaleToken};
    if (state.lastOutcome == Outcome::Accepted &&
        state.lastToken == token)
        return {state, ResolveVerdict::AlreadyResolved};
    State next = state;
    next.lastOutcome = outcome;
    next.lastToken = token;
    if (outcome == Outcome::Accepted)
        return {next, ResolveVerdict::Resolved};
    const auto ep = state.latch.episode;
    next.latch.pendingToken = 0;
    next.latch.episode = reconnectretry::Episode{};
    if (outcome == Outcome::RefusedTerminal) {
        next.blocked = true;
        next.blockedEpisode = ep;
    }
    return {next, ResolveVerdict::Resolved};
}

/* D-C655-2: episode change / leaving Failed+canRetry
 * lifts the terminal block; the c654 observe rules
 * resolve the latch itself. */
inline State observe(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    State next = state;
    next.latch =
        reconnectretry::observe(state.latch, notice, raw);
    if (next.blocked) {
        const auto snap = sessionrecovery::sanitize(raw);
        if (!sessionrecovery::retryAllowed(snap) ||
            reconnectretry::episodeFor(notice, snap) !=
                next.blockedEpisode) {
            next.blocked = false;
            next.blockedEpisode =
                reconnectretry::Episode{};
        }
    }
    return next;
}

/* D-C655-2: login-begin/logout clear pending, block
 * and retained outcome; the sequence survives. */
inline State cancel(const State& state) {
    State next = state;
    next.latch = reconnectretry::cancel(state.latch);
    next.blocked = false;
    next.blockedEpisode = reconnectretry::Episode{};
    next.lastOutcome = Outcome::None;
    next.lastToken = 0;
    return next;
}

inline bool actionEnabled(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    return issue(state, notice, raw, notice.attempt)
               .verdict == IssueVerdict::Issued;
}

inline const char* outcomeName(Outcome o) {
    switch (o) {
        case Outcome::Accepted: return "accepted";
        case Outcome::RefusedRetryable:
            return "refused_retryable";
        case Outcome::RefusedTerminal:
            return "refused_terminal";
        case Outcome::None: return "none";
    }
    return "none";
}

inline std::string_view sourceKey(Outcome o) {
    switch (o) {
        case Outcome::Accepted:
            return "session.recovery.retry_accepted";
        case Outcome::RefusedRetryable:
            return "session.recovery.retry_refused";
        case Outcome::RefusedTerminal:
            return "session.recovery.retry_blocked";
        case Outcome::None: return "";
    }
    return "";
}

struct NotifyPlan {
    bool pending = false;
    bool token = false;
    bool blocked = false;
    bool outcome = false;
    bool outcomeToken = false;
    bool any() const {
        return pending || token || blocked || outcome ||
               outcomeToken;
    }
};

/* D-C655-4: per-field equality NOTIFY plan. */
inline NotifyPlan notifyPlan(const State& oldS,
                             const State& newS) {
    NotifyPlan p;
    p.pending = oldS.pending() != newS.pending();
    p.token =
        oldS.latch.pendingToken != newS.latch.pendingToken;
    p.blocked = oldS.blocked != newS.blocked;
    p.outcome = oldS.lastOutcome != newS.lastOutcome;
    p.outcomeToken = oldS.lastToken != newS.lastToken;
    return p;
}

inline bool reconnectRetryResolutionOk655() {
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
    if (first.verdict != IssueVerdict::Issued ||
        first.token != 1)
        return false;
    const auto term = resolve(
        first.state, 1, Outcome::RefusedTerminal);
    if (term.verdict != ResolveVerdict::Resolved ||
        term.state.pending() || !term.state.blocked)
        return false;
    if (issue(term.state, n, failed, 3).verdict !=
        IssueVerdict::RefusedBlockedTerminal)
        return false;
    const sr::Snapshot recon{sr::Phase::Reconnecting,
                             1, 3, true, false};
    const auto lifted = observe(term.state, n, recon);
    if (lifted.blocked) return false;
    const auto second = issue(lifted, n, failed, 3);
    const auto acc =
        resolve(second.state, second.token,
                Outcome::Accepted);
    return second.token == 2 && acc.state.pending() &&
           resolve(acc.state, second.token,
                   Outcome::RefusedRetryable)
                   .verdict ==
               ResolveVerdict::AlreadyResolved &&
           !observe(acc.state, n, recon).pending();
}

} // namespace linkpoint::reconnectretryresolution

#endif
