/* ReconnectRetryBudgetPolicy.h — mirror cycle
 * 656 (Linux).
 *
 * Adjacent past c655 ReconnectRetryResolutionPolicy.
 * Apple ab67fe33..06db7c8b was a SwiftFormat indent
 * only, so this is queued Qt/.so U-66 parity. Before
 * this cycle a RefusedRetryable resolution re-enabled
 * Retry with no bound: the user (or two desktop
 * windows alternating) could re-issue into the same
 * refusing base verb for the same terminal episode
 * forever, minting a fresh token each time — only a
 * terminal refusal blocked. The c655 outcome source
 * keys also had no catalogue source text and no
 * remaining-count surface, so a late window could
 * read the outcome enum but not render it or tell
 * how many manual retries the episode had left.
 *
 * Contract:
 *  D-C656-1  Per-episode refusal budget. At most
 *            kMaxRetryableRefusals (3) RefusedRetryable
 *            resolutions are honoured for one exact
 *            terminal episode; the count and its
 *            episode are retained in State. Once the
 *            budget is spent, issue() for that episode
 *            is RefusedBudgetExhausted: no token is
 *            minted, the sequence is not consumed,
 *            and the latch/block/retained outcome are
 *            untouched. Accepted and RefusedTerminal
 *            never consume budget (terminal already
 *            blocks the episode under D-C655-2).
 *  D-C656-2  Reset only on a real boundary. The
 *            budget resets when observe() sees the
 *            episode change or recovery leave
 *            Failed+canRetry, or on cancel()
 *            (login-begin/logout); the sequence
 *            survives cancel as before. Stale,
 *            invalid, no-pending and already-resolved
 *            resolutions never consume budget, a
 *            duplicate-pending issue never consumes
 *            it, and a retryable refusal minted for a
 *            different episode starts that episode's
 *            count at one instead of inheriting the
 *            old episode's spend.
 *  D-C656-3  Catalogue source text. The three c655
 *            outcome keys plus
 *            session.recovery.retry_budget_exhausted
 *            carry English source text in one table
 *            (sourceText() by key, empty for an
 *            unknown key — never invented text), so
 *            the status owner can render a retained
 *            outcome in a late window and retranslate
 *            it on language change.
 *  D-C656-4  Qt consumer: SessionController owns the
 *            budget state as
 *            reconnectRetryBudgetRemaining /
 *            reconnectRetryBudgetExhausted
 *            Q_PROPERTYs beside the c654/c655 pair,
 *            with per-field equality NOTIFY, and main
 *            disables Retry while the budget is
 *            exhausted. All c654/c655 verdicts keep
 *            their values; the budget verdict is the
 *            one new value. Qt6/moc + real base .so
 *            (U-66) remain pending labelled; arm64
 *            full suite CI pending; #776 untouched.
 */
#ifndef LINKPOINT_LINUX_RECONNECTRETRYBUDGETPOLICY_H
#define LINKPOINT_LINUX_RECONNECTRETRYBUDGETPOLICY_H

#include <string_view>

#include "linkpoint_linux/ReconnectRetryResolutionPolicy.h"

namespace linkpoint::reconnectretrybudget {

inline constexpr int kCycle = 656;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxRetryableRefusals = 3;

using Outcome = reconnectretryresolution::Outcome;
using ResolveVerdict =
    reconnectretryresolution::ResolveVerdict;

enum class IssueVerdict {
    Issued = 0,
    DuplicatePending = 1,
    RefusedNotRetryable = 2,
    RefusedStaleNotice = 3,
    RefusedBlockedTerminal = 4,
    RefusedSequenceExhausted = 5,
    RefusedBudgetExhausted = 6,
};

struct State {
    reconnectretryresolution::State inner;
    reconnectretry::Episode budgetEpisode;
    int retryableRefusals = 0;
    bool pending() const { return inner.pending(); }
    bool blocked() const { return inner.blocked; }
    int budgetRemaining() const {
        const int left =
            kMaxRetryableRefusals - retryableRefusals;
        return left < 0 ? 0 : left;
    }
    bool budgetExhausted() const {
        return budgetRemaining() == 0;
    }
    bool operator==(const State& o) const {
        return inner == o.inner &&
               budgetEpisode == o.budgetEpisode &&
               retryableRefusals == o.retryableRefusals;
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

/* D-C656-1: the c655 gate decides first (stale /
 * not-retryable / duplicate / blocked / ceiling keep
 * precedence and values); only an otherwise-issuable
 * request can be refused for budget, and that refusal
 * discards the probe mint so no sequence is spent. */
inline IssueResult issue(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw,
        long long presentedAttempt) {
    const auto probe = reconnectretryresolution::issue(
        state.inner, notice, raw, presentedAttempt);
    if (probe.verdict !=
        reconnectretryresolution::IssueVerdict::Issued)
        return {state,
                static_cast<IssueVerdict>(
                    static_cast<int>(probe.verdict)),
                0};
    const auto ep =
        reconnectretry::episodeFor(notice, raw);
    if (state.budgetExhausted() &&
        state.budgetEpisode == ep)
        return {state,
                IssueVerdict::RefusedBudgetExhausted, 0};
    State next = state;
    next.inner = probe.state;
    if (next.budgetEpisode != ep) {
        next.budgetEpisode = ep;
        next.retryableRefusals = 0;
    }
    return {next, IssueVerdict::Issued, probe.token};
}

/* D-C656-1/2: only a Resolved RefusedRetryable
 * consumes budget, against the episode its token was
 * minted for. */
inline ResolveResult resolve(const State& state,
                             long long token,
                             Outcome outcome) {
    const auto ep = state.inner.latch.episode;
    const auto result = reconnectretryresolution::resolve(
        state.inner, token, outcome);
    if (result.verdict != ResolveVerdict::Resolved)
        return {state, result.verdict};
    State next = state;
    next.inner = result.state;
    if (outcome == Outcome::RefusedRetryable) {
        if (next.budgetEpisode == ep) {
            if (next.retryableRefusals <
                kMaxRetryableRefusals)
                next.retryableRefusals += 1;
        } else {
            next.budgetEpisode = ep;
            next.retryableRefusals = 1;
        }
    }
    return {next, result.verdict};
}

/* D-C656-2: episode change / leaving Failed+canRetry
 * resets the budget, mirroring the c655 block lift. */
inline State observe(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    State next = state;
    next.inner = reconnectretryresolution::observe(
        state.inner, notice, raw);
    if (next.retryableRefusals > 0) {
        const auto snap = sessionrecovery::sanitize(raw);
        if (!sessionrecovery::retryAllowed(snap) ||
            reconnectretry::episodeFor(notice, snap) !=
                next.budgetEpisode) {
            next.retryableRefusals = 0;
            next.budgetEpisode =
                reconnectretry::Episode{};
        }
    }
    return next;
}

/* D-C656-2: login-begin/logout clear budget with the
 * latch, block and retained outcome. */
inline State cancel(const State& state) {
    State next = state;
    next.inner =
        reconnectretryresolution::cancel(state.inner);
    next.retryableRefusals = 0;
    next.budgetEpisode = reconnectretry::Episode{};
    return next;
}

inline bool actionEnabled(
        const State& state,
        const connectfailurenotice::Notice& notice,
        const sessionrecovery::Snapshot& raw) {
    return issue(state, notice, raw, notice.attempt)
               .verdict == IssueVerdict::Issued;
}

/* D-C656-3: catalogue source text for the retained
 * outcome keys; unknown keys render empty. */
struct CatalogueEntry {
    std::string_view key;
    std::string_view text;
};

inline constexpr CatalogueEntry kCatalogue[] = {
    {"session.recovery.retry_accepted",
     "Reconnect retry accepted."},
    {"session.recovery.retry_refused",
     "Reconnect retry refused; you can try again."},
    {"session.recovery.retry_blocked",
     "Reconnect retry refused for this failure."},
    {"session.recovery.retry_budget_exhausted",
     "Reconnect retry limit reached for this failure."},
};

inline std::string_view budgetExhaustedKey() {
    return "session.recovery.retry_budget_exhausted";
}

inline std::string_view sourceText(std::string_view key) {
    for (const auto& e : kCatalogue)
        if (e.key == key) return e.text;
    return "";
}

inline std::string_view outcomeSourceText(Outcome o) {
    return sourceText(
        reconnectretryresolution::sourceKey(o));
}

struct NotifyPlan {
    reconnectretryresolution::NotifyPlan inner;
    bool budgetRemaining = false;
    bool budgetExhausted = false;
    bool any() const {
        return inner.any() || budgetRemaining ||
               budgetExhausted;
    }
};

/* D-C656-4: per-field equality NOTIFY plan. */
inline NotifyPlan notifyPlan(const State& oldS,
                             const State& newS) {
    NotifyPlan p;
    p.inner = reconnectretryresolution::notifyPlan(
        oldS.inner, newS.inner);
    p.budgetRemaining =
        oldS.budgetRemaining() != newS.budgetRemaining();
    p.budgetExhausted =
        oldS.budgetExhausted() != newS.budgetExhausted();
    return p;
}

inline bool reconnectRetryBudgetOk656() {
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
    State s;
    for (int i = 0; i < kMaxRetryableRefusals; i++) {
        const auto issued = issue(s, n, failed, 3);
        if (issued.verdict != IssueVerdict::Issued)
            return false;
        const auto refused = resolve(
            issued.state, issued.token,
            Outcome::RefusedRetryable);
        if (refused.verdict != ResolveVerdict::Resolved)
            return false;
        s = refused.state;
    }
    if (!s.budgetExhausted() || s.budgetRemaining() != 0)
        return false;
    const auto denied = issue(s, n, failed, 3);
    if (denied.verdict !=
            IssueVerdict::RefusedBudgetExhausted ||
        denied.token != 0 || denied.state != s)
        return false;
    const sr::Snapshot recon{sr::Phase::Reconnecting,
                             1, 3, true, false};
    const auto reset = observe(s, n, recon);
    return reset.budgetRemaining() ==
               kMaxRetryableRefusals &&
           issue(reset, n, failed, 3).verdict ==
               IssueVerdict::Issued &&
           !sourceText(budgetExhaustedKey()).empty() &&
           sourceText("session.recovery.unknown").empty();
}

} // namespace linkpoint::reconnectretrybudget

#endif
