# C590 — ScriptAnswerYes / ScriptControlChange wire IDs (Linux parameters)

Mirror cycle 590. Target: Android PR #800 merge
`65dcc304947622507cedc46e31a6a823965c11dc` (head
`7c532e9ce3041b455b792f24a231bbf46013b44b`, base
`64bf40719f8681521813f690a99a5252d276e466`, 6 files
+198/-17), official `message_template.msg` governing.

## Audit result: defect absent on Linux

Android had `Msg.ScriptAnswerYes = low(189)` and
`Msg.ScriptControlChange = low(193)` (the latter colliding
with `RevokePermissions` low(193)). A full grep of
linux-seed found **no** Msg/message-ID table for
ScriptAnswerYes, ScriptControlChange, ScriptQuestion,
ForceScriptControlRelease or RevokePermissions at all —
only LoadURL Low 194 (cycle 434) and ScriptDialog
190/191 were pinned. Nothing to fix; the correct IDs are
now pinned so they cannot be introduced wrong.

## Pinned table (`include/linkpoint_linux/ScriptWireIds.h`)

| Message | Low | Wire | Trust | Encoding | Direction |
|---|---|---|---|---|---|
| ScriptAnswerYes | 132 | 0xFFFF0084 | NotTrusted | Unencoded | viewer→sim |
| ScriptQuestion | 188 | 0xFFFF00BC | Trusted | Unencoded | sim→viewer |
| ScriptControlChange | 189 | 0xFFFF00BD | Trusted | Unencoded | sim→viewer |
| ForceScriptControlRelease | 192 | 0xFFFF00C0 | NotTrusted | Unencoded | viewer→sim |
| RevokePermissions | 193 | 0xFFFF00C1 | NotTrusted | Unencoded | viewer→sim |
| LoadURL | 194 | 0xFFFF00C2 | Trusted | Zerocoded | sim→viewer |

Header bytes are the wire ID big-endian (e.g.
ScriptAnswerYes `FF FF 00 84`, ScriptControlChange
`FF FF 00 BD`). Low 189 resolves only to
ScriptControlChange and Low 193 only to RevokePermissions;
the old Android values are never accepted as aliases.
Unknown names/numbers and non-Low prefixes resolve to no
entry.

## Linux parameters

Qt 6 desktop shell: the script-permission sheet
(SystemDialog) answer path and any control-capture
indicator must take IDs from this table via the base
linuxX64/linuxArm64 `.so` C ABI — no numeric literals in
Qt code. No UI, AT-SPI, or XDG change in this chunk.

## Pending (honest)

Qt 6 build and base `.so` link remain U-66 pending;
this is a contract + harness pin, not a live wire proof.
Live proof (script permission grant/deny and control
capture against a region) waits on the `.so`.
