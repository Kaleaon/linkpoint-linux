# C485 — inline chat links + read-cursor unread (PR #276), Linux parameters

Mirror cycle 485. Target: Android PR #276 merge
`657a6a795310dd338934bfc2f67d0953744fc1b6` (head `938f199d`,
base `d92d55df`, 10 files +806/-43), read exact via PAT
`gh.py GET pulls/276` + `pulls/276/files` (GH_LIMIT large) and
`gh_fetch.py` blobs for `ChatLinkParser.kt` (116 lines),
`ChatLinkParserTest.kt` (97), `ChatReadCursorTest.kt` (203),
`ChatLinkText.kt` (102); ViewerSession / Models / ViewerHost /
Root / ChatScreen from the PR patches. Genuine feature, so no
fall-through to PR #223 (localization restore — Linux already
carries that surface from c457/c458).

Credits: cycle 74 SLURL C ABI (`lp_slurl_parse_url` strict
semantics), c434 LoadURL caution (`LoadUrlValidator`, mandatory
confirm modal), c457/c458 localization (`lpTr`).

## What landed

- `include/linkpoint_linux/ChatLinks.h` — Qt-free contract
  (D-C485-1..6 in the header): link detection (explicit
  `secondlife://`/`sl://`/`hop://`/`http(s)://` plus bare
  `maps.secondlife.com` / `(www.)slurl.com` web-SLURL hosts),
  classification through cycle-74 strict SLURL semantics and
  the c434 web validator, trailing-punctuation trimming with
  balanced `)`/`]`/`}`, per-channel message-id read cursors
  with `ChatUnreadState{localCount, imCounts, groupCounts}`,
  routing (SLURL → teleport-confirm, WEB → caution modal,
  never auto-open/auto-teleport), badge labels.
- C485 C ABI in `include/linkpoint_base.h` + stub in
  `tools/linkpoint_base_stub.cpp`.
- `tools/chat_links_harness.cpp`, CMake target, manifest /
  version pins, README counts.

## Android behaviour mirrored

- Span `rawText` is the as-typed text, `url` the normalised
  form (bare hosts gain `https://`); trimmed punctuation stays
  plain text; span text always equals the source substring.
- Read cursors are monotonic per channel; recompute on append,
  group append and mute-list change; outgoing, self-echo and
  muted senders never count (null UUID is never mute-excluded);
  object IMs count as local; system lines are non-unread;
  sessionless IMs are skipped; zero channels are absent from
  the maps; reset zeroes cursors and state. The Android test
  scenario (local 1 / IM 3 / group 2 / total 6, per-session
  mark-read, retroactive mute, post-cursor arrival) is
  reproduced vector-for-vector in the harness.
- Chat badge = `totalCount`; group sub-tab adds group notices;
  People-tab notices/offers stay the separate c434 surface.

## Linux translation (desktop parameters)

- Transcript: `QTextBrowser` / rich-text delegate in a
  resizable multi-window shell; underlined anchors in the
  palette link colour, hover tooltip = full normalised URL,
  right-click Copy Link / Copy Message, Tab-focusable anchors
  (Enter activates), AT-SPI link role with accessible name
  rawText + kind. Parse once per message id, cache spans.
- Byte offsets in the header; `QString` is UTF-16 like
  Android, so the shell converts once at the boundary.
- Badges on toolbar/dock tabs plus window-title / taskbar /
  Unity launcher count, all fed by the single
  `ChatUnreadState`. Mark-read fires when the channel view is
  actually shown in a visible, focused window.
- All strings through `lpTr` (c458); no hardcoded English.

## Defects-not-to-copy

Recorded in the header (a–g) and pinned in the harness:
mid-word scheme linkification (Linux requires a boundary),
unparsable maps/slurl URLs falling through to WEB (Linux
drops them), markdown trailing characters leaking into URLs,
`openWebLinkCaution` raw-URL fallback + hardcoded English
title, the dual-source `max(total, rememberChatUnreadCount)`
badge, O(retained) recompute with silent cap evaporation
(counts must not be claimed beyond the 1000-entry window),
and `remember()` keyed on click lambdas with no
copy/focus affordance.

## Pending (catch-up, not faked)

Qt6 build (absent on this VM) and all Qt wiring — there is no
chat surface in `src/` yet, so this is contract-only; base
`.so` link; live chat/teleport/caution leg. PR #292 remains
queued per coordinator queue.
