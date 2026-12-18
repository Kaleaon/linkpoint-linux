# C741 — Gesture picker load state (Linux parameters)

Mirror cycle 741. Origin: Android `f7871455` "Gesture picker:
loading until first filter lands" (in `28ecb508..0eeddf93`,
2 commits/6 files). The other Android commit (`0eeddf93`:
group-chat flush level-trigger, bug-reporter deferred IO,
Telecom mic hold) is queued / Android-specific. Apple
`0e5d1b39..05f59f38` (UI-sound host entry, RegionHandoff
host wiring) rests on the Linux c735/c739/c740 policies;
the Qt mount remains U-66 pending. Contributor / filamat /
fingerprint+breadcrumbs / `@recvim=n` stay queued.

## The defect being mirrored away

Gesture step candidates start empty and only fill when the
first off-main-thread inventory filter lands. Before Android
f7871455 the picker showed its empty state — with a Reload
button — during that window, telling the resident their
inventory was empty before projection/filtering had run.
The fix ORs `!hasFilteredCandidates` into the loading flag
of both the animation and the sound picker.

## Linux translation (Qt6 desktop parameters)

`include/linkpoint_linux/GesturePickerLoadStatePolicy.h` is
the pure decision + state policy the Qt gesture editor and
the base `.so` inventory feed consume (Qt6/moc mount + base
`.so` feed pending U-66 — contract only, no protocol
behaviour invented):

- **D-C741-1 effective loading** — `loading =
  upstreamLoading || !firstFilterLanded(kind)`. Empty
  candidates before the first filter are LOADING, never the
  empty state, never a Reload offer.
- **D-C741-2 presentation truth table** — candidates > 0 →
  list (even while upstream reloads or an error banner
  stands); zero + effective loading → loading; zero +
  filtered + search query → no-matches; zero + filtered +
  no query → genuinely empty. Reload appears only on
  empty/no-matches without an error, or as the error
  banner's retry. Negative candidate counts clamp to 0.
- **D-C741-3 per-kind generation lifecycle** — animation
  and sound pickers track first-filter state separately;
  a new request resets only its own kind and bumps its
  int64 generation (saturating to refusal, never
  wrapping); stale-generation filter/upstream reports are
  ignored whole and counted; a query change after the
  first filter does not re-enter pre-filter loading.
- **D-C741-4 consumer** — Qt status `objectName`
  `gesture_picker_status`, localization KEY only
  (`shell.gesture.picker_*`), polite AT-SPI announce, no
  focus steal; counters requests/landed/stale; teardown
  clears state and counters and refuses further requests.

## Defects not copied

- Android's single `hasFilteredCandidates` flag shared by
  both pickers: switching kind inside one step could flash
  the empty state before the new kind's first filter.
- Showing Reload before the first filter lands.
- A stale filter landing over a newer request.
- Wrapping generation counter.

## ABI

`lp_c741_gesturepicker_{constant,string,decision,plan}` in
`include/linkpoint_base.h`, labelled stub in
`tools/linkpoint_base_stub.cpp`.
