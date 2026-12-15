# C629 — Cap error finishes before cancel (Linux parameters)

Mirror cycle 629. Origin: Apple `628ebab4..a1a0b974` = 1 commit
`a1a0b9748387b4215bf330e69357175bcbfc4678` (2 files +34/-10,
exact via PAT compare): the bounded collector finishes with the
cap error before cancelling at all three rejection sites, the
mock delivers headers asynchronously, and the watchdog's
`task.response` assumption is recorded as falsified. Parent
`628ebab4` (identity-only `declaredLength`) was also absent on
Linux and lands here. Extended
`include/linkpoint_linux/HttpResponseCap.h`; c455/c627 credited.

## Decisions

- **D-C629-1 — finish before cancel, every site.** Watchdog,
  declared-headers and streaming-data rejections share one legal
  order: finish with the cap error, then cancel the transport,
  then ignore the cancelled completion the cancel provokes.
  Cancelling first let the cancelled completion race the cap
  error, so callers saw `CancellationError` / `-1001` instead of
  the cap verdict. The c627 exactly-once finish is what makes
  the ignored completion safe; this pins which outcome wins.
- **D-C629-2 — identity-only declared length.** Encoding is
  checked first: absent, empty or `identity` (trimmed,
  case-insensitive) may use the expected length, falling back
  to a parsed non-negative `Content-Length`. Any other encoding
  yields `-1` on every path — the compressed declared length is
  not the decoded length the cap governs, so it neither rejects
  upfront nor sizes the buffer; streaming enforcement on decoded
  bytes still applies to encoded bodies.
- **D-C629-3 — watchdog is a belt, never the guard.** A polled
  response snapshot may itself stay deferred on a headers-only
  stall (Appetize at `628ebab4`); absence of a snapshot means
  keep polling, never "within cap". The watchdog only adds a
  rejection when a snapshot exists and its declared length
  exceeds the effective cap; an in-cap snapshot keeps polling
  (a redirect may replace the response), and the request
  timeout remains the backstop for an in-cap stall. Poll
  interval 25 ms, Apple-exact.
- **D-C629-4 — test doubles deliver headers async.** A double
  that delivers headers synchronously inside start and then
  stalls hides the deferral shape real stacks exhibit. Legal
  doubles deliver asynchronously, suppress delivery if the load
  stopped first, and flush headers once body bytes follow.
- **D-C629-5 — Qt parameters.** `QNetworkReply::abort()` is the
  cancel: the collector records/finishes the typed cap outcome
  before calling `abort()`, and the resulting
  `finished`/`errorOccurred(OperationCanceledError)` is consumed
  as cleanup only, never surfaced over the cap error. Headers
  are read on `metaDataChanged`; a `QTimer` watchdog (25 ms) may
  poll the reply's attributes as a belt, but no code may assume
  attributes populate during a headers-only stall. No UI
  surface, no XDG persistence; rejection surfaces as the typed
  error in the status bar, focus never stolen. Defects not
  copied: cancel-then-finish racing; watchdog-as-sole-guard;
  compressed length fed to the decoded-byte cap; synchronous
  mock headers.

## Pending (honest)

Qt build pending (no Qt 6 on this VM): QNetwork wiring is
contract-only. Base linux `.so` (U-66) pending:
`lp_c629_finishbeforecancel_*` is a labelled stub contract, not
a linked base export. No protocol behaviour invented; #776
untouched.
