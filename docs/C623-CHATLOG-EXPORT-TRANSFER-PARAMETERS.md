# C623 Chat-log export representations — Linux parameters

SPDX-License-Identifier: MIT

Mirror cycle 623 (Dec 15, 2026). Origin Apple
58538e2a..9984e75e, single commit 9984e75e "Fix Appetize
runtime layers: ChatLog export, l10n count, HUD preset"
(3 files, +9/−3, exact via PAT compare). Substantive part:
`ChatLogExportTransferable` gains a
`DataRepresentation(exportedContentType: .plainText)`
returning `Data(exportPlainText().utf8)` beside the
existing `ProxyRepresentation` returning the String, so a
filtered transcript can be shared as a plain-text file/data
or as text. The HUD `.none` disambiguation and the
localized-keys count 346→352 are test-only, no contract.

Linux credit: c340 ChatLogStore (records, channel filter,
`formatPlainTextExport`, Save-dialog export). Gap was real:
one eager Save destination, no representation pair, no
clipboard/drag payload, no laziness or filename contract.

## Contract (ChatLogExportTransfer.h, D-C623-1..4)

- Exactly two exported representations, data first then
  string, both `text/plain;charset=utf-8`; exported only,
  no import, no HTML/JSON advertisement.
- Snapshot (filtered records + account + channel) is
  immutable; building it or the menus never formats. First
  representation request formats once via the c340
  formatter; both representations share the bytes. Apple
  reformats per closure — not copied, nor its stale
  "ProxyRepresentation only" comment or missing filename.
- Destinations in Linux parameters: Save dialog (XDG
  documents, data bytes, suggested
  `linkpoint-chat-log-<sanitized account>.txt`, Ctrl+S),
  clipboard (QMimeData with both bytes and QString text,
  Ctrl+Shift+C), drag-out (QDrag, same QMimeData, no temp
  file, no `text/uri-list` path leak). Resizable transcript
  window, keyboard-first, AT-SPI names from c340.
- Zero filtered records export header-only text and are
  flagged empty; never silently the unfiltered log. UTF-8,
  LF, no BOM; length is byte length.

## Pending (honest)

Qt 6 / moc compile and the base linuxX64/linuxArm64 `.so`
(U-66) remain pending on this VM — contract + harness only,
labelled. Live QClipboard/QDrag proof waits on a Qt build.
