# Script Dialogs (llDialog / llTextBox) — Linux parameters

Design §14; mirror cycle 37 (Dec 1, 2026). Landed in
Linkpoint-Android remote main da6e1b062 (Dec 1, 2026, "feat: script
dialogs + text boxes (llDialog/llTextBox) ported from
React-Linkpoint"). Pinned official viewer via
`message_template.msg` (ScriptDialog Low 190, Trusted, Zerocoded;
ScriptDialogReply Low 191, NotTrusted, Zerocoded), as the trunk
reads it. F393.1 (mirror cycle 41, Dec 1, 2026): cycle 37 pinned
the WRONG numbers here (430/431, copied from the trunk's own
error at da6e1b062); the official template says 190/191 (base
Wire.kt:126-127 agrees), corrected in the trunk at e4b7c70f.
Low 430 is LargeGenericMessage, Low 431 is ObjectBypassModUpdate
— different messages entirely.

This doc is the Linux consumption spec for the script-dialog C ABI
contract in `include/linkpoint_base.h` (the "Script dialogs"
section): `LpScriptDialog` + `lp_script_dialog_decode` /
`lp_script_dialog_reply_build` / `lp_script_dialog_text_box_index`
/ `lp_script_dialog_is_text_box` /
`lp_script_dialog_visible_button_count` (pure) +
`lp_script_dialog_count` / `lp_script_dialog_at` /
`lp_script_dialog_answer` / `lp_script_dialog_answer_text` /
`lp_script_dialog_dismiss` (session). The trunk reference was read
via `git show da6e1b062:...` — never the dirty Android working tree.

## 1. The model

A script shows a dialog by calling `llDialog` (or `llTextBox`) on
an object; the simulator sends ScriptDialog to the viewer, and the
viewer answers with exactly one ScriptDialogReply. The simulator
delivers the reply's label to the script as a listen event on the
dialog channel. No separate ChatFromViewer is ever sent — scripts
hear exactly one answer.

### 1.1 Wire layout

ScriptDialog body (Data block, Buttons block, optional OwnerData
block), little-endian ints, UUIDs as 16 raw bytes most significant
first, `str1` = u8 length INCL. the NUL terminator + bytes, `str2` =
u16 LE length INCL. the NUL + bytes:

| Field | Wire type | Meaning |
| --- | --- | --- |
| objectId | uuid | the object showing the dialog |
| ownerFirstName | str1 | owner's first name |
| ownerLastName | str1 | owner's last name |
| objectName | str1 | object name |
| message | str2 | dialog message |
| channel | s32 | the chat channel the script listens on |
| imageId | uuid | image shown with the dialog (usually null) |
| buttons | u8 count + str1 each | button labels, wire order |
| OwnerData (optional) | u8 n + n uuids | owner's agent id (newer sims; first kept) |

A body that ends mid-field is Unhandled on the trunk — here
`lp_script_dialog_decode` returns 1 and writes nothing. Older
simulators end after the buttons; both are accepted.

ScriptDialogReply body (reliable): AgentData (agent uuid, session
uuid), object uuid, channel s32, button index s32, button label
str1. The label is a Variable 1 field, so with its NUL terminator
it must fit 255 bytes: any label over
`LP_SCRIPT_DIALOG_MAX_REPLY_BYTES` (254) UTF-8 bytes is refused.

### 1.2 Text boxes

A dialog is a text box when one of the button labels is exactly
`!!llTextBox!!` (React-Linkpoint's `sl-interactions` semantics, as
in the official viewer). The marker button is a prompt for typed
text, not a choice: it never appears among the offered buttons.
The typed text goes back as the marker button's label, at the
marker button's index. Empty text is NOT an answer
(React-Linkpoint's rule, matching the official viewer).

### 1.3 Queue

Dialogs arrive into the session queue in arrival order, oldest
first; the UI shows the first. Past 25 unanswered dialogs the
oldest drop off the front (`takeLast(25)` — React-Linkpoint's
rule). The queue is cleared on connect, like offers. Answering or
dismissing removes the dialog; a refused answer leaves it queued.

### 1.4 Answer rules

- Answer a button dialog by choosing a button in wire order. A
  text-box dialog answered this way is refused; a label over 254
  UTF-8 bytes is refused; an index naming no button is refused.
- Answer a text box with the typed text: non-empty, at most 254
  UTF-8 bytes; a non-text-box dialog answered this way is refused.
- Dismiss sends nothing; the script's listen times out on its own.
- The queue index is the position at call time (arrival order,
  oldest first). The shell re-reads the queue after every answer
  or dismiss, because answering removes the dialog and the indices
  shift.

### 1.5 Carrier bounds (D-DLG-L2)

The LSL limits (Second Life Wiki, LlDialog) bound the C carrier:
at most 12 buttons, each label at most 24 UTF-8 bytes, the message
fewer than 512 bytes. The wire is wider than the script (u8 button
count, str2 message), so the carrier keeps the first 12 buttons /
first 511 message bytes and flags the overflow
(`buttons_truncated` / `message_truncated`) instead of silently
widening. A button label is kept whole: str1 caps at 255 bytes
incl. NUL, exactly the 256-byte label buffer. The owner name is
first + " " + last with blank parts dropped; 255 + 1 + 255 + NUL
is exactly the 512-byte owner buffer. `received_at_ms` is 0 from
decode and is stamped by the session on enqueue (D-DLG-L3).

## 2. Qt 6 consumption (specified, not built)

Filament on Vulkan, over the base `linuxX64`/`linuxArm64` shared
library via this C ABI. The Linux shell mirrors the trunk's
`ScriptDialogCard` shape:

- **Card.** A modal `QDialog` beside the offers banner (the trunk's
  `ScriptDialogCard` is an `AlertDialog` beside `OffersBanner` in
  `InfoScreens`, rendered from `Root`): object name, owner name,
  message, the wire-order button grid, a text field + Submit for
  text boxes, Ignore dismisses silently. One dialog at a time, in
  arrival order — the first in the queue (`lp_script_dialog_at(0,
  ...)`). The card re-reads the queue after every answer or
  dismiss.
- **Buttons.** The visible buttons are the wire-order labels minus
  the text-box marker (`lp_script_dialog_visible_button_count`).
  Clicking one calls `lp_script_dialog_answer(0, index)` with the
  WIRE index (not the visible index — a marker before the clicked
  button shifts the visible positions). The button grid follows the
  LSL layout (bottom-up, right-to-left within each row: 9 10 11 /
  6 7 8 / 3 4 5 / 0 1 2) — the wire order is the model order; the
  grid order is presentation only.
- **Text boxes.** The text field + Submit calls
  `lp_script_dialog_answer_text(0, text)`; empty text and text over
  254 UTF-8 bytes are refused client-side before the call (the
  field shows the byte count while typing — bytes, not characters).
  Submit sends the typed text as the marker button's label; the
  dialog dequeues on success and stays queued on refusal.
- **Ignore / Esc.** Ignore (and Esc, the keyboard-first cancel)
  calls `lp_script_dialog_dismiss(0)` — nothing is sent.
- **Linux parameters.** Resizable desktop window; keyboard-first
  (Tab moves between the buttons / text field / Ignore, Enter
  activates the focused button or submits the text field, Esc
  dismisses); XDG config under `~/.config/linkpoint/` — no new
  key: dialogs are session state, not a preference, and nothing
  about them is persisted. The dialog card is a child window of
  the main window (resizable, like the camera floater).
- **Status-bar diagnostics (specified).** The 3D-view status bar
  may show the pending-dialog count from `lp_script_dialog_count`
  — a read-only display, never a control. No control is specified:
  nothing here is a knob.

## 3. Test vectors (transliterated from the trunk tests)

All vectors are in `tools/script_dialogs_harness.cpp` and pass
against the stub (83/83). The trunk test is
`ScriptDialogTest.kt` (9 tests: 5 wire/model pass; the 4 fake-grid
session tests fail at the connect handshake in this VM sandbox —
environmental, and are NOT reproduced here; the harness checks
the queue verbs' honest stub behaviour instead).

- **D1** `scriptDialogParses` — body with buttons ["Open",
  "Close"], channel -1234, object "Vendor Door", message "Pick
  one", owner "Object"/"Owner", image id, no OwnerData: every
  field decodes, owner id empty, no truncation flags,
  `received_at_ms` 0.
- **D2** `scriptDialogParsesTheOwnerDataBlock` — same body with the
  OwnerData block: owner id decodes, buttons still decode.
- **D3** `truncatedScriptDialogIsUnhandledNotACrash` — a 10-byte
  body decodes as an error; the full body minus the last button
  label decodes as an error; NULL body / out return 1.
- **D4** `replyCarriesObjectChannelIndexAndLabel` — reply build
  (agent, session, object, -1234, index 1, "Close") is 63 bytes
  (58 + 5) and re-reads field for field with 0 remaining.
- **D5** `theMarkerMakesItATextBoxAndIsNotAChoice` — a marker-only
  dialog is a text box (index 0, zero visible buttons); a plain
  ["A", "B"] dialog is not (index -1, two visible buttons); NULL
  dialog is not a text box (index -1, visible count -1).
- **Guards** (harness-only): a 255-byte label is refused, a
  254-byte label is accepted (body 312 bytes); a malformed agent
  id, a NULL label, and a too-small out buffer are refused; a
  13-button body keeps the first 12, sets `buttons_truncated`,
  and still parses OwnerData; a 600-byte message keeps the first
  511 bytes and sets `message_truncated`; a marker among other
  buttons ("A", marker, "B") is a text box at index 1 with two
  visible buttons.
- **Queue honesty** (harness-only): count returns
  `LP_NOT_LINKED` echoing 0; at(0) returns `LP_NOT_LINKED` with a
  zeroed struct; answer(0, 1) / answer_text(0, "Kilroy was here")
  / dismiss(0) return `LP_NOT_LINKED`; negative indices, empty
  text, NULL text, and 255-byte text return
  `LP_INVALID_ARGUMENT`; 254-byte text returns `LP_NOT_LINKED`.

## 4. Gaps, open flags, and what is NOT in this chunk

- **G-DLG-1 (recorded gap, trunk-side):** the trunk's
  `ScriptDialogCard` shows the image id as nothing — the image
  (usually null) is not fetched or displayed. The Linux card
  inherits the gap; fetching the image is a later chunk.
- **G-DLG-2 (Linux follow-up):** the 20 m listen limit — the
  official viewer notes a dialog response is not heard when the
  root prim is more than 20 m away when the button is pressed
  (LlDialog limits). The trunk does not check it; neither does
  this contract. A stale dialog (object moved away) is answered
  the same as a near one until a chunk pins the check.
- **G-DLG-3 (Linux follow-up):** the official viewer's
  `ScriptDialogLimitations` debug setting (one dialog per object
  by default). The trunk queues every dialog it receives; this
  contract does the same. Per-object limiting is a later chunk.
- **D-DLG-L1** — pure + session split: decode, reply_build, and
  the marker helpers are pure (computed by the stub); the queue
  verbs are session functions (`LP_NOT_LINKED` from the stub).
- **D-DLG-L4** — the owner's agent id travels as a 36-char
  hyphenated UUID string; "" when no OwnerData block was sent.
  Only the first OwnerData uuid is kept.
- **D-DLG-L5** — no ChatFromViewer symbol, ever: the reply builder
  is the only answer path. No dialog-UI symbol (the Qt 6 card is
  shell-side); no listen/channel symbol beyond the channel field
  the dialog itself carries.
- **Freeze delta:** +5 counted names (`lp_script_dialog_count`,
  `lp_script_dialog_at`, `lp_script_dialog_answer`,
  `lp_script_dialog_answer_text`, `lp_script_dialog_dismiss`) —
  the freeze stands at 211 standalone / 221 standing order,
  PROPOSED-ONLY (the B8 claim owns the running total). The pure
  functions (`lp_script_dialog_decode`,
  `lp_script_dialog_reply_build`,
  `lp_script_dialog_text_box_index`,
  `lp_script_dialog_is_text_box`,
  `lp_script_dialog_visible_button_count`) are not counted.

## 5. Live legs (against the real .so, once the base exports the ABI)

- **L1 decode leg:** a two-button dialog and a text-box dialog
  arrive from a scripted object on the local OpenSim; the queue
  holds them in arrival order; OwnerData fills `owner_id` when
  the sim sends it.
- **L2 answer leg:** answering button 1 sends exactly one
  ScriptDialogReply (object, channel, index, label) and dequeues;
  a bad index answers nothing and keeps the dialog queued; no
  ChatFromViewer is ever sent (verified by capturing the
  circuit's outgoing messages).
- **L3 text-box leg:** empty text and 255-byte text are refused
  and stay queued; the typed text goes back as the marker
  button's label at the marker button's index.
- **L4 dismiss + cap leg:** dismissing sends nothing; 26 dialogs
  leave the 25 newest, oldest dropped.

All four wait on the base `.so` link + a live session + a
scripted object on the local OpenSim. No live leg is claimed by
this cycle.

## 6. Decisions carried

- **K-DLG-1** — the reply is ScriptDialogReply ONLY (Low 191,
  reliable). The sim delivers the label as a listen event on the
  dialog channel; ChatFromViewer is never sent for a dialog
  answer.
- **K-DLG-2** — the queue cap is 25, oldest dropped
  (React-Linkpoint's rule), cleared on connect like offers.
- **K-DLG-3** — the text-box marker is a button label, not a
  flag: a dialog with the marker among other buttons is still a
  text box, and the marker is never offered as a choice.
- **K-DLG-4** — the carrier bounds are the LSL limits (12
  buttons, 511 message bytes), flagged, never silently widened.
- **K-DLG-5** — the wire ints are little-endian and the UUIDs
  are MSB-first raw bytes (Wire.kt); the C decode/reply build
  implement exactly that byte order.
