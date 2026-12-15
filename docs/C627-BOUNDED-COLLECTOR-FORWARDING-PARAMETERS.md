# C627 — Bounded collector forwarding (Linux parameters)

Mirror cycle 627. Origin: Apple `bb359eb4..49b22629` = 1 commit
`49b226295afbbf27100fc0f1e0300a4e8a1af64a` (1 file +13/-13, exact
via PAT compare): optional-call syntax only on the 13 forwarded
`URLSession` delegate calls in `BoundedDataDelegate`. The syntax
is trivial; the substantive contract verified in production at
that head is that a bounded collector taking over a task must not
drop the caller's or session's existing guards. Linux c455 landed
the bounded readers but no collector contract — extended
`include/linkpoint_linux/HttpResponseCap.h`, c455 credited.

## Decisions

- **D-C627-1 — forwarding precedence, presence ≠ implements.**
  Per-request (task) handler first, then session-task, then
  (challenge only) session, then the event default. A handler
  routes only when it explicitly implements the event (Apple's
  `responds(to:)`); a present-but-not-implementing handler falls
  through, never receives a call it does not implement — the
  exact defect class the optional-call fix addresses.
- **D-C627-2 — defaults never hang, never cancel silently.**
  Redirect with no handler follows the original request;
  challenge performs default handling (no invented credentials);
  need-body-stream answers nil (upload fails, does not hang);
  send-progress/metrics with no handler drop. Completion is the
  exception: it forwards to BOTH task and session-task handlers
  (cleanup on both, never else-if).
- **D-C627-3 — collector state.** Declared length over the
  effective cap (status ≥400 → 64 KiB) is rejected on headers
  alone, before any body byte; streamed total over the cap
  cancels with the offending chunk never appended; exact cap
  succeeds; negative chunk is invalid accumulation; body bytes
  before headers face a zero limit. Finish is exactly-once: an
  early cap rejection keeps its outcome through completion.
- **D-C627-4 — retention + cancellation.** The collector is
  retained from start until completion even after an early
  rejection, so completion forwarding still runs; retention
  releases only at completion. Caller-cancelled maps to a
  cancellation outcome only when the caller cancelled AND the
  transport reports cancelled; a transport cancel alone is a
  failure. Success without any response is a bad response.
- **D-C627-5 — Qt parameters.** `QNetworkAccessManager` /
  `QNetworkReply` wiring (pending): per-request handler >
  manager/session guard (endpoint redirect guard lives there) >
  default; headers checked on `metaDataChanged` before
  `readyRead` is drained, `abort()` on cap, never an unbounded
  `readAll()`; collector owned (`shared_ptr`/parented `QObject`)
  until `finished`, both cleanup handlers connected before the
  request starts. No UI surface, no XDG persistence; rejection
  surfaces as a typed error in the status bar, focus never
  stolen. Defects not copied: assuming a present delegate
  implements an optional method; else-if completion cleanup.

## Pending (honest)

Qt build pending (no Qt 6 on this VM): QNetwork wiring is
contract-only. Base linux `.so` (U-66) pending:
`lp_c627_boundedcollector_*` is a labelled stub contract, not a
linked base export. No protocol behaviour invented;
camera-bookmark and Linux #549 remain owed separately.
