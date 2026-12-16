/* ConnectResultRetentionPolicy.h — mirror cycle 652 (Linux).
 *
 * Queued parity: connect-result retention, Linux
 * translation. Before this cycle the login/connect
 * outcome existed only as one-shot loginSucceeded /
 * loginFailed Qt signals (c620 single owner kept
 * busy + loginError, but no typed outcome). On a
 * multi-window desktop shell that is a real gap: a
 * second window opened after completion, or a window
 * recreated after it, cannot tell succeeded from
 * failed from never-tried, and a superseded attempt
 * dropped past logout (c620) is indistinguishable
 * from no attempt at all. The retained result is
 * owner state a late window reads, exactly once per
 * window via its own seen-attempt watermark.
 *
 * Contract:
 *  D-C652-1  One retained result, owned by the
 *            session controller: outcome
 *            (None/Pending/Succeeded/Failed), the
 *            monotonic attempt generation it belongs
 *            to, a sanitised failure code, and
 *            hasSession. begin(attempt) retains
 *            Pending and clears the prior outcome;
 *            a begin at or below the retained
 *            attempt is refused (generations never
 *            go backwards, a replayed start cannot
 *            erase a newer result).
 *  D-C652-2  complete() applies only to the exact
 *            Pending attempt it names. A completion
 *            for a superseded/cancelled generation,
 *            a duplicate completion, or a completion
 *            with nothing pending is
 *            DroppedSuperseded and leaves the
 *            retained result untouched — a stale
 *            success never resurrects past logout
 *            and never overwrites a newer attempt.
 *            Success clears the code; failure keeps
 *            only a sanitised code
 *            ([a-z0-9_.-], else login_failed) —
 *            never the message, password, session
 *            ids or seed capability.
 *  D-C652-3  Late-window delivery is exactly-once
 *            per window: deliveryFor(retained,
 *            seenAttempt) is Deliver only for a
 *            terminal outcome newer than the
 *            window's watermark, Wait while that
 *            attempt is Pending, Nothing for None
 *            or an already-seen attempt. Each window
 *            carries its own watermark, so window B
 *            still receives a result window A saw.
 *  D-C652-4  Logout/new attempt clears to None at
 *            the new generation (no stale Failed
 *            over the re-shown dialog, no stale
 *            Succeeded after logout). notifyPlan is
 *            per-field equality: NOTIFY fires only
 *            for outcome/attempt/code/hasSession
 *            fields that actually changed. Source
 *            keys are catalogue keys, never English
 *            text. Qt6/moc + real base .so (U-66)
 *            remain pending labelled; arm64 full
 *            suite CI pending; #776 untouched.
 */
#ifndef LINKPOINT_LINUX_CONNECTRESULTRETENTIONPOLICY_H
#define LINKPOINT_LINUX_CONNECTRESULTRETENTIONPOLICY_H

#include <string>

namespace linkpoint::connectresult {

inline constexpr int kCycle = 652;
inline constexpr int kDecisions = 4;

enum class Outcome {
    None = 0,
    Pending = 1,
    Succeeded = 2,
    Failed = 3,
};

enum class CompleteVerdict {
    Applied = 0,
    DroppedSuperseded = 1,
};

enum class Delivery {
    Nothing = 0,
    Wait = 1,
    Deliver = 2,
};

struct Retained {
    Outcome outcome = Outcome::None;
    long long attempt = 0;
    std::string errorCode;
    bool hasSession = false;
    bool operator==(const Retained& o) const {
        return outcome == o.outcome &&
               attempt == o.attempt &&
               errorCode == o.errorCode &&
               hasSession == o.hasSession;
    }
    bool operator!=(const Retained& o) const {
        return !(*this == o);
    }
};

inline bool isTerminal(Outcome o) {
    return o == Outcome::Succeeded ||
           o == Outcome::Failed;
}

/* D-C652-2: only a machine code is retained. */
inline std::string sanitiseCode(const std::string& code) {
    if (code.empty() || code.size() > 64)
        return "login_failed";
    for (char c : code) {
        const bool ok = (c >= 'a' && c <= 'z') ||
                        (c >= '0' && c <= '9') ||
                        c == '_' || c == '.' || c == '-';
        if (!ok) return "login_failed";
    }
    return code;
}

/* D-C652-1: begin retains Pending, clears prior.
 * Refused (returns current) at/below retained
 * generation, or for a non-positive attempt. */
inline Retained begin(const Retained& cur,
                      long long attempt) {
    if (attempt <= 0 || attempt <= cur.attempt)
        return cur;
    Retained r;
    r.outcome = Outcome::Pending;
    r.attempt = attempt;
    return r;
}

struct CompleteResult {
    Retained retained;
    CompleteVerdict verdict;
};

/* D-C652-2: exact-attempt completion only. */
inline CompleteResult complete(const Retained& cur,
                               long long attempt,
                               bool success,
                               const std::string& code) {
    if (cur.outcome != Outcome::Pending ||
        attempt != cur.attempt)
        return {cur, CompleteVerdict::DroppedSuperseded};
    Retained r = cur;
    r.outcome = success ? Outcome::Succeeded
                        : Outcome::Failed;
    r.errorCode = success ? std::string()
                          : sanitiseCode(code);
    r.hasSession = success;
    return {r, CompleteVerdict::Applied};
}

/* D-C652-4: logout clears at the new generation so
 * a late completion for the old attempt is dropped
 * by both outcome and generation. */
inline Retained clear(const Retained& cur,
                      long long generation) {
    Retained r;
    r.outcome = Outcome::None;
    r.attempt = generation > cur.attempt ? generation
                                         : cur.attempt;
    return r;
}

/* D-C652-3: exactly-once per window watermark. */
inline Delivery deliveryFor(const Retained& r,
                            long long seenAttempt) {
    if (r.outcome == Outcome::None ||
        r.attempt <= seenAttempt)
        return Delivery::Nothing;
    if (r.outcome == Outcome::Pending)
        return Delivery::Wait;
    return Delivery::Deliver;
}

struct NotifyPlan {
    bool outcome = false;
    bool attempt = false;
    bool errorCode = false;
    bool hasSession = false;
    bool any() const {
        return outcome || attempt || errorCode ||
               hasSession;
    }
};

/* D-C652-4: per-field equality NOTIFY plan. */
inline NotifyPlan notifyPlan(const Retained& oldR,
                             const Retained& newR) {
    NotifyPlan p;
    p.outcome = oldR.outcome != newR.outcome;
    p.attempt = oldR.attempt != newR.attempt;
    p.errorCode = oldR.errorCode != newR.errorCode;
    p.hasSession = oldR.hasSession != newR.hasSession;
    return p;
}

inline const char* outcomeName(Outcome o) {
    switch (o) {
        case Outcome::None: return "none";
        case Outcome::Pending: return "pending";
        case Outcome::Succeeded: return "succeeded";
        case Outcome::Failed: return "failed";
    }
    return "none";
}

inline const char* sourceKey(Outcome o) {
    switch (o) {
        case Outcome::None: return "connect.result.none";
        case Outcome::Pending:
            return "connect.result.pending";
        case Outcome::Succeeded:
            return "connect.result.succeeded";
        case Outcome::Failed:
            return "connect.result.failed";
    }
    return "connect.result.none";
}

inline bool connectResultRetentionOk652() {
    Retained r;
    r = begin(r, 1);
    if (r.outcome != Outcome::Pending) return false;
    const auto stale = complete(r, 99, true, "");
    if (stale.verdict !=
        CompleteVerdict::DroppedSuperseded)
        return false;
    const auto done = complete(r, 1, false, "bad|code");
    if (done.retained.errorCode != "login_failed")
        return false;
    if (deliveryFor(done.retained, 0) !=
        Delivery::Deliver)
        return false;
    if (deliveryFor(done.retained, 1) !=
        Delivery::Nothing)
        return false;
    return clear(done.retained, 2).outcome ==
           Outcome::None;
}

} // namespace linkpoint::connectresult

#endif
