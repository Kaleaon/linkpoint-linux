/* ConnectFailureNoticePolicy.h — mirror cycle 653 (Linux).
 *
 * Queued parity: connect-failure surfacing typed notice
 * consumer, Linux translation, the next typed consumer
 * after c652 ConnectResultRetentionPolicy. Before this
 * cycle the retained Failed outcome (c652) and the
 * recovery Failed snapshot (c647) had no unified typed
 * notice: loginFailed still carried the raw message
 * text, a recovery failure rendered only through the
 * status plan, and nothing gated a notice presented for
 * a superseded attempt at the notice layer. This policy
 * is the single typed consumer both terminal sources
 * feed, in desktop Qt parameters: non-modal status
 * projection, Retry is the Session-menu action, never
 * focus-stealing.
 *
 * Contract:
 *  D-C653-1  Sanitised code only. The notice carries a
 *            machine code passed through
 *            connectresult::sanitiseCode ([a-z0-9_.-],
 *            else login_failed; recovery failures use
 *            the fixed recovery_failed code) plus a
 *            catalogue source key — never the raw
 *            message, password, session ids or seed
 *            capability. Source text is catalogue
 *            source, projected/localised by main at
 *            render time.
 *  D-C653-2  Terminal only. A notice renders only for
 *            a terminal failure: retained connect
 *            Failed (ConnectFailed), or recovery
 *            Failed — RecoveryExhausted when the
 *            bounded budget is spent
 *            (attempts >= maxRetries > 0), else
 *            RecoveryFailed. None/Pending/Succeeded
 *            and non-Failed recovery phases are
 *            Hidden. Recovery terminal outranks a
 *            retained connect failure (later
 *            lifecycle; the two do not coexist in
 *            production — recovery apply is refused
 *            while logged out, c647).
 *  D-C653-3  Retry iff canRetry. retryVisible is true
 *            only for a recovery-terminal notice whose
 *            sanitised snapshot canRetry is true
 *            (c647 sanitize already strips canRetry
 *            outside Failed, so a stale canRetry can
 *            never light Retry). An initial connect
 *            failure never shows Retry reconnect —
 *            it is not a recovery episode; re-submit
 *            belongs to the login dialog.
 *  D-C653-4  Superseded dropped. A notice presented
 *            for an attempt other than the retained
 *            attempt is DroppedSuperseded and renders
 *            nothing; a connect-failure notice at or
 *            below the window's seen watermark is
 *            likewise dropped (exactly-once per
 *            window, c652 D-C652-3), as is a recovery
 *            notice already seen. NotifyPlan is
 *            per-field equality. Qt6/moc + real base
 *            .so (U-66) remain pending labelled;
 *            arm64 full suite CI pending; #776
 *            untouched.
 */
#ifndef LINKPOINT_LINUX_CONNECTFAILURENOTICEPOLICY_H
#define LINKPOINT_LINUX_CONNECTFAILURENOTICEPOLICY_H

#include <string>
#include <string_view>

#include "linkpoint_linux/ConnectResultRetentionPolicy.h"
#include "linkpoint_linux/SessionRecoveryPolicy.h"

namespace linkpoint::connectfailurenotice {

inline constexpr int kCycle = 653;
inline constexpr int kDecisions = 4;

enum class Kind {
    None = 0,
    ConnectFailed = 1,
    RecoveryFailed = 2,
    RecoveryExhausted = 3,
};

enum class Verdict {
    Render = 0,
    Hidden = 1,
    DroppedSuperseded = 2,
};

struct Notice {
    Kind kind = Kind::None;
    long long attempt = 0;
    std::string code;
    bool retryVisible = false;
    bool exhausted = false;
    bool modal = false;       /* never, desktop rule */
    bool focusSteal = false;  /* never, desktop rule */
    bool visible() const { return kind != Kind::None; }
    bool operator==(const Notice& o) const {
        return kind == o.kind && attempt == o.attempt &&
               code == o.code &&
               retryVisible == o.retryVisible &&
               exhausted == o.exhausted;
    }
    bool operator!=(const Notice& o) const {
        return !(*this == o);
    }
};

struct Result {
    Notice notice;
    Verdict verdict;
};

inline bool isRecoveryKind(Kind k) {
    return k == Kind::RecoveryFailed ||
           k == Kind::RecoveryExhausted;
}

/* D-C653-2: exhausted = bounded budget spent. */
inline bool recoveryExhausted(
        const sessionrecovery::Snapshot& raw) {
    const auto s = sessionrecovery::sanitize(raw);
    return s.phase == sessionrecovery::Phase::Failed &&
           s.maxRetries > 0 && s.attempts >= s.maxRetries;
}

/* D-C653-1..4: the one typed notice evaluation.
 * presentedAttempt is the attempt the presenter claims
 * the notice belongs to; seenAttempt is the window's
 * connect-delivery watermark; recoverySeen marks a
 * recovery notice this window already rendered. */
inline Result evaluate(
        const connectresult::Retained& retained,
        const sessionrecovery::Snapshot& recoveryRaw,
        long long presentedAttempt,
        long long seenAttempt = 0,
        bool recoverySeen = false) {
    const auto recovery =
        sessionrecovery::sanitize(recoveryRaw);
    const bool recoveryTerminal =
        recovery.phase == sessionrecovery::Phase::Failed;
    const bool connectTerminal =
        retained.outcome ==
        connectresult::Outcome::Failed;
    if (!recoveryTerminal && !connectTerminal)
        return {Notice{}, Verdict::Hidden};
    /* D-C653-4: a stale presenter never renders. */
    if (presentedAttempt != retained.attempt)
        return {Notice{}, Verdict::DroppedSuperseded};
    Notice n;
    n.attempt = retained.attempt;
    if (recoveryTerminal) {
        if (recoverySeen)
            return {Notice{},
                    Verdict::DroppedSuperseded};
        n.exhausted = recoveryExhausted(recovery);
        n.kind = n.exhausted ? Kind::RecoveryExhausted
                             : Kind::RecoveryFailed;
        n.code = connectresult::sanitiseCode(
            "recovery_failed");
        /* D-C653-3: Retry iff canRetry. */
        n.retryVisible = recovery.canRetry;
    } else {
        if (retained.attempt <= seenAttempt)
            return {Notice{},
                    Verdict::DroppedSuperseded};
        n.kind = Kind::ConnectFailed;
        /* D-C653-1: sanitised code only. */
        n.code =
            connectresult::sanitiseCode(retained.errorCode);
        n.retryVisible = false;
    }
    return {n, Verdict::Render};
}

inline const char* kindName(Kind k) {
    switch (k) {
        case Kind::None: return "none";
        case Kind::ConnectFailed:
            return "connect_failed";
        case Kind::RecoveryFailed:
            return "recovery_failed";
        case Kind::RecoveryExhausted:
            return "recovery_exhausted";
    }
    return "none";
}

inline std::string_view sourceKey(Kind k) {
    switch (k) {
        case Kind::None: return "";
        case Kind::ConnectFailed:
            return "connect.failure.failed";
        case Kind::RecoveryFailed:
            return "session.recovery.failed";
        case Kind::RecoveryExhausted:
            return "session.recovery.exhausted";
    }
    return "";
}

/* Catalogue source text for a source key; empty for
 * an unknown key (main then renders nothing rather
 * than inventing text). */
inline std::string_view sourceText(std::string_view key) {
    if (key == "connect.failure.failed")
        return "Connection failed";
    if (key == "session.recovery.failed")
        return "Reconnection failed";
    if (key == "session.recovery.exhausted")
        return "Reconnection attempts exhausted";
    return "";
}

struct NotifyPlan {
    bool kind = false;
    bool attempt = false;
    bool code = false;
    bool retryVisible = false;
    bool any() const {
        return kind || attempt || code || retryVisible;
    }
};

/* D-C653-4: per-field equality NOTIFY plan. */
inline NotifyPlan notifyPlan(const Notice& oldN,
                             const Notice& newN) {
    NotifyPlan p;
    p.kind = oldN.kind != newN.kind;
    p.attempt = oldN.attempt != newN.attempt;
    p.code = oldN.code != newN.code;
    p.retryVisible =
        oldN.retryVisible != newN.retryVisible;
    return p;
}

inline bool connectFailureNoticeOk653() {
    using namespace connectresult;
    namespace sr = sessionrecovery;
    Retained failed = complete(begin(Retained{}, 2), 2,
                               false, "bad|code")
                          .retained;
    const auto n = evaluate(failed, sr::Snapshot{}, 2);
    if (n.verdict != Verdict::Render ||
        n.notice.kind != Kind::ConnectFailed ||
        n.notice.code != "login_failed" ||
        n.notice.retryVisible)
        return false;
    if (evaluate(failed, sr::Snapshot{}, 1).verdict !=
        Verdict::DroppedSuperseded)
        return false;
    if (evaluate(failed, sr::Snapshot{}, 2, 2).verdict !=
        Verdict::DroppedSuperseded)
        return false;
    Retained ok = complete(begin(Retained{}, 3), 3, true,
                           "")
                      .retained;
    const sr::Snapshot exhausted{sr::Phase::Failed, 3, 3,
                                 true, true};
    const auto r = evaluate(ok, exhausted, 3);
    if (r.notice.kind != Kind::RecoveryExhausted ||
        !r.notice.retryVisible || !r.notice.exhausted)
        return false;
    const sr::Snapshot noRetry{sr::Phase::Failed, 3, 3,
                               true, false};
    if (evaluate(ok, noRetry, 3).notice.retryVisible)
        return false;
    return evaluate(ok, sr::Snapshot{}, 3).verdict ==
           Verdict::Hidden;
}

} // namespace linkpoint::connectfailurenotice

#endif
