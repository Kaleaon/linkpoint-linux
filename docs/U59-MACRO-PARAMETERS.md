# U-59 Lua scripting / automation — Linux parameters

Mirror cycle 4, Nov 30, 2026. Shell-side remainder of U-59 (design §14):
the automation-script file + the `/lua` console UI, in Linux (Qt 6)
parameters. The core side is landed in linkpoint-base main `e951b6f7`
(local `e33eb54`, tree `8206d0a5`; landing record
`docs/WORK-QUEUE.md` :2046). The base exports NO C ABI yet — the
contract is `include/linkpoint_base.h` (U-59 section); this document
is the shell-side specification for when the `.so` lands.

## What U-59 is (and is not)

Cool VL's in-viewer Lua scripting, reimplemented as user-driven
macros — NOT a Lua interpreter in v1. D59.1 chose a Kotlin-native
macro DSL in common code because Lua is C and cannot live in KMP
common code; a full Lua via expect/actual would leave common code
with an untestable interface. Scripts are NOT portable to/from Cool
VL Lua. The macro API (`MacroEngine`, `MacroActions`,
`MacroSettings`) is engine-agnostic, so a future full-Lua actual
can implement the same interface when a platform Lua build exists.

The grammar (v1, `core/macro/MacroDsl.kt`): one command per line,
`#` comments, blank lines ignored, double-quoted strings with `\"`
and `\\` escapes, bare tokens for UUIDs / numbers / spaceless region
names. Commands: `say` / `whisper` / `shout` `"text"`, `im <uuid>
"text"`, `teleport <region> [x y z]` (defaults 128/128/30), `home`,
`sit`, `stand`, `moveitem <item-uuid> <folder-uuid> ["name"]`,
`wait <seconds>` (> 0, costs 1 step), `print "text"`, `stop`.
Callbacks: `on chat [from <uuid>] <command>` / `on im [from <uuid>]
<command>` — chat and IM only in v1. No variables, no conditionals,
no loops. Do NOT add them: that would be a botting affordance, not
a mirror. These are USER-DRIVEN macros, not unattended botting —
no background threads, no unattended loops.

## Automation-script file

- File: `~/.config/linkpoint/automation.macro` by default — the
  `automation_script` value in the per-account settings file (see
  below). The name is a macro script, not Lua, so it is NOT
  `automation.lua`.
- The shell loads the file at login (after `ViewerSession.connect`
  succeeds — `macros.clear()` runs on connect, so a file loaded
  before connect would lose its callbacks) and hands the text to
  the base with `lp_macro_run_text(text, LP_MACRO_LOCAL_FILE, ...)`.
  A parse failure runs nothing and registers nothing — the shell
  shows every collected error with its 1-based line number in the
  console (see below); it never silently drops the file.
- The file is per-account: the settings file names it, and the
  settings file is per-account (the D56.5 pattern). A missing file
  is not an error — the shell simply runs nothing at login and
  notes it once in the console log.
- The shell never writes the script file itself. Editing is the
  user's job (their editor, their file); the shell only reads it.

## Per-account settings file

- File: `~/.config/linkpoint/<account>/macro-settings` (one per
  account, same per-account layout as the animesh settings).
- Format, owned by the core (`MacroSettings.serialize`, exact
  shape — the shell writes exactly what the core serializes):

  ```
  # linkpoint-macro-settings v1
  automation_script=automation.macro
  command_prefix=/lua
  accept_lsl_commands=false
  lsl_command_prefix=/lua
  max_steps_per_run=1000
  ```

- Defaults (viewer defaults, `MacroSettings.DEFAULT`):
  automation script `automation.macro`, command prefix `/lua`,
  LSL channel OFF (`accept_lsl_commands=false`), LSL prefix
  `/lua`, 1000 steps per run.
- The core's parse is tolerant and fails safe: blank lines, `#`
  comments and unknown keys ignored; a missing or unparseable
  value falls back to its default — `accept_lsl_commands` fails
  safe to false (the channel stays OFF on a corrupt file),
  `max_steps_per_run` clamps to 1..100000. The shell relies on
  that; it does not invent its own fallback values.
- The shell pushes settings into the session with
  `lp_macro_set_settings` at login and after any Preferences
  change, and reads them back with `lp_macro_get_settings`.
  Settings survive disconnect (per-account preference, NOT
  cleared on connect/disconnect) — unlike callbacks, which the
  session clears on connect.

## The `/lua` console UI (Qt 6, Linux parameters)

A dockable console panel in the session window (Qt 6
`QDockWidget`, resizable desktop window — never a fixed phone
layout):

- **Input line** (bottom): a single-line `QLineEdit`, keyboard
  first — Tab moves focus into it from the chat bar, Enter runs
  the line, Esc clears it. A line starting with the configured
  command prefix (`/lua`, default) is routed to
  `lp_macro_run_command(line, LP_MACRO_CONSOLE, ...)`; the prefix
  is stripped by the base (`runMacroCommand`), so the shell passes
  the line through verbatim and never strips it itself.
- **Run log** (main area): a read-only `QPlainTextEdit` showing
  the run log from `LpMacroRunResult.log` (print lines + engine
  diagnostics), the outcome (COMPLETED / STOPPED / FAILED), steps
  used against the budget (`lp_macro_step_budget`, default 1000),
  and the first error with its 1-based line number when the run
  failed. Parse failures show EVERY collected error, not just the
  first — the core collects them all; the shell must not truncate
  the list to one.
- **Callback count**: the panel header shows
  `lp_macro_callback_count()` ("N callbacks registered") so the
  user can see what is listening. A "Clear callbacks" button calls
  `lp_macro_clear_callbacks()`.
- **Run script button**: runs the automation-script file on demand
  (`lp_macro_run_text` with `LP_MACRO_LOCAL_FILE`) — same path as
  the login run, same error display.
- The console is a viewer panel, not a chat window: its output
  never goes to local chat, and a macro must not trigger itself
  (the core never fires callbacks for outbound / SYSTEM / history
  entries — the shell does not re-implement that rule).

## Chat-bar `/lua` lines

A chat-bar line starting with the command prefix is NOT sent as
chat. The shell intercepts it and routes it to
`lp_macro_run_command(line, LP_MACRO_CHAT_LINE, ...)`. Any other
line is ordinary chat. The prefix is the configured one
(`command_prefix`, default `/lua`) — the shell reads it from the
settings, never hard-codes `/lua` in the intercept test.

## LSL channel — OFF by default, explicit opt-in only

- An in-world object may drive the viewer via
  `llOwnerSay("<prefix> ...")` ONLY when the user opts in:
  Preferences → Automation → "Accept LSL commands" checkbox,
  default OFF, with the plain-words warning that another
  resident's object can then drive this viewer.
- The LSL prefix is the "password" (Cool VL's term): the object
  must send the configured `lsl_command_prefix` (default `/lua`).
  The shell surfaces `lp_macro_lsl_accepted()` in Preferences so
  the state is visible, and offers a "Change LSL prefix" field —
  changing it is a settings change, pushed with
  `lp_macro_set_settings`.
- While the channel is OFF, an LSL-sourced run is refused outright
  by the core (`MacroError.Denied("lsl", ...)`) — the shell never
  accepts LSL lines itself while OFF.
- Unsafe sources (LSL, D-Bus) are restricted by the core to print
  + outbound chat only: no teleport / sit / stand / inventory /
  callback registration. The shell must not widen that — there is
  no shell-side override, and no `lp_macro_*` call bypasses it.

## Enforcement — RLVa / no-bypass (U-42 duty, §15 R-07)

Every macro action routes through the same enforcement points as
the equivalent manual action. The core checks
`MacroEnforcement` before every viewer action and fails closed.
Today the only gate is `AllowAllMacroEnforcement` — no RLVa code
exists in any tree yet (§15 R-07 NOT APPLICABLE), so
`lp_macro_enforcement_state()` returns 0. The shell:

- shows the enforcement state in Preferences → Automation
  ("RLVa gate: not installed — macros run ungated" while it is 0),
  and never claims a restriction exists that does not;
- installs NO gate of its own — `setMacroEnforcement` is a
  base-side hook the U-42 work plugs into later. There is no
  shell-side enforcement-setter symbol, deliberately.

## Must-not-copy / must-not-build

- Do NOT build a Lua interpreter, a D-Bus input transport, or
  variables / conditionals / loops — none exist in v1, and the
  header declares no symbols for them.
- Do NOT add teleport / region callbacks — callbacks are chat and
  IM only in v1.
- Do NOT run macros unattended or on a background thread. Runs
  happen on the session scope (the core's `runMacro` is a suspend
  function); the Qt shell calls it from a worker thread exactly
  as it calls `lp_login`, and never spawns a macro thread of its
  own.
- Do NOT store the script file or settings beside the binary —
  XDG config only (`~/.config/linkpoint/`), per-account.
- Do NOT copy another platform's console layout: this is a
  resizable desktop dock panel with keyboard-first Tab / Enter /
  Esc, not a phone sheet.

## Pending (honest, not faked)

- **Qt 6 build** (the console panel, Preferences → Automation
  page, chat-bar intercept): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet; the
  `lp_macro_*` symbols are a target contract.
- **Live macro leg**: a say macro on the live circuit, a print
  macro with its log, an on-chat callback answering scripted
  inbound chat, and an LSL line refused while OFF / accepted
  after opt-in — all wait on the `.so` + a live session vs the
  local OpenSim. The base's own live leg (WORK-QUEUE :2046)
  already proved the core side of exactly those four legs; the
  shell leg replays them through `lp_macro_*`, it does not
  re-prove the core.
