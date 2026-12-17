# C708 Open-conference chat announcer parameters (Linux)

Mirror cycle 708. Android b7d4350c..10b9dccd:
9f106df2 announces incoming conference chat in
the open conference (ingestConferenceChat +
identity-bound coalescer + conference_chat_live_region);
10b9dccd gates Linden payment dismissal during
biometric authentication — queued next, not
folded in. Apple 57a2b7db..efd27bdf is Pencil-host
SwiftFormat conformance only. Linux c706 left
conference threads unwired; this closes that gap.

Linux parameters (Qt6 desktop, keyboard-first,
resizable multi-window, AT-SPI): the IM dock /
detached conference window owns one announcer
bound to the open conference id, beside the c706
IM announcer (separate coalescers, separate live
regions, never merged); hidden 1px polite status
widget (objectName conference_chat_live_region)
present only while an announcement is non-blank,
never focusable, no focus theft. No new strings:
announcement formats are Android's verbatim.

- D-C708-1 identity: same conference preserves
  pending burst (title may refresh); switch/close
  replaces — burst dropped counted, announcement
  cleared, scrollback re-baselined; blank id
  refused; foreign-session lines never ingested.
- D-C708-2 coalescer: first snapshot baselines
  per-conference high-water marks silently;
  outgoing/muted/blank filtered with marks still
  advancing; suppress drops pending, no replay.
- D-C708-3 formats/flush: single + coalesced
  strings with conference title when known,
  "Unknown" sender fallback; 1500ms throttle,
  immediate flush else pendingVersion + timer
  force-flush; polite 1px live-region plan.
- D-C708-4 consumer counters/status/teardown
  (close first, no timer outlives the window).

Pending: Qt6/moc mount + base .so conference
feed U-66 contract-only; arm64 full suite CI;
#776 untouched. Next: Android 10b9dccd Linden
payment dismissal gate.
