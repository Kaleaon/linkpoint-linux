# C853 — world-chat channel label i18n (Linux parameters)

Mirror cycle 853. Origin: Apple `37661d65` s1683
"world-chat channel label + input description i18n"
(Android `45070505` origin): 2 `world_chat_*` keys
x11 verbatim, `WorldChatChannelLabels.localized(in:)`
per-field English degradation,
`WorldChatChannelLabelPolicy` active-channel /
effective-range resolution; bar shows the channel
label (a11y-hidden), input a11y carries the
localized description; range short labels stay
English. Linux gap grep-verified:
`world_chat_channel_label` existed only as the c528
HudLayoutSlots object tag, no
`world_chat_input_description_cd` or channel-label
policy. Newest Android `96b394e3` / Apple
`a3ca81e0` deltas belong to the origin legs;
nothing guessed here.

Policy: `include/linkpoint_linux/WorldChatChannelL10nPolicy.h`,
decisions D-C853-1..4. ABI+stub
`lp_c853_worldchatchannel_*`.

## Linux translation

Qt6 desktop chat bar (mouse+keyboard): `QLabel`
beside the range toggle, objectName
`world_chat_channel_label` (the c528 tag), no
AT-SPI name of its own; `QLineEdit` objectName
`world_chat_input`, its accessibleName is the
localized channel+range description. Base
linuxX64/linuxArm64 C ABI. No SwiftUI surface
copied; widget mount is the Qt shell's (U-66).
Range state/labels stay with HudLayoutSlots (c528).

## Decisions

- D-C853-1 catalog: 2 keys x11, sorted KEY-only in
  `kKeys` (`world_chat_channel_label`,
  `world_chat_input_description_cd`). English seams
  byte-identical to Android defaults in Linux
  placeholder spelling: "Ch %1$d", "Local chat
  message on channel %1$d (%2$s)" (Apple spells
  %1$lld / %2$@).
- D-C853-2 per-field degradation: a caller-resolved
  template is trimmed; blank, raw KEY,
  control-bearing, missing/duplicated required
  placeholder, or stray `%` falls back to that
  field's English seam only. Unknown locale
  degrades both fields to English.
- D-C853-3 resolution (origin verbatim):
  activeChannel parses `/<int>` after leading
  whitespace (token to first space), else 0
  (`/-42` -> -42; `/shout`, `/`, plain text -> 0).
  effectiveRange: on channel 0 only, `/shout`
  `/whisper` `/say` (case-folded) override the
  selected range; a nonzero channel keeps it.
  Range short labels stay English Say/Shout/Whisper.
- D-C853-4 consumer: channelLabel /
  inputDescription substitute placeholders in one
  pass (inserted text never re-scanned); counters
  resolves/degraded/unknown-locale/renders;
  teardown refuses.

## Verification

LIGHT only: strict `-Werror` ASan+UBSan policy
replica, `g++ -fsyntax-only` stub TU. No full
ctest/heavy build (deferred explicitly);
build_manifest + counts deferred (README stays
c797 328/76100; c798-c853 manifest catch-up
queued). Qt6/moc chat-bar mount + base .so feed
U-66 pending; arm64 CI pending; #776 untouched;
parked D774+ untouched.

## Queued

HUD editor/cockpit gating, declutter,
BuildStudio/sale chips, AutoBugReporter/clipboard,
mic shell, caps onPollElapsed, EEP/typed-reasons,
object-detail, NoCapability, GGX, MCP modal,
minimap halos, gesture hotkeys, voice-radar,
chat-translation, slash-usage i18n, teleport
defaults, Gestures sheet.
