# C425 — BC-1 canonical notecard codec (Linux parameters)

Mirror cycle 425 (Dec 10, 2026). Target: linkpoint-base remote
`ecf69357d190d94d24cbc16c231bab4e18df9759` "BC-1: canonical notecard
codec in commonMain (base consolidation)" (parent `f251ca87`; Joe's
order: shared stuff sorts through linkpoint-base). Files read exact
via PAT route: `src/commonMain/kotlin/app/linkpoint/core/inventory/
NotecardParser.kt` (+137, blob `6be646dc`), `src/commonTest/.../
NotecardParserTest.kt` (+80, blob `3833f38a`), `docs/WORK-QUEUE.md`
(BC-1..BC-9 queue recorded).

## The canonical rule

One codec for every shell, owned by base commonMain
(`app.linkpoint.core.inventory.NotecardParser`); shells must not
re-implement either direction. It is the live Android upload
encoder moved verbatim (Charsets → common encode/decode):

- `encodeLindenNotecard(body)`: header
  `Linden text version 2\n{\nLLEmbeddedItems version 1\n{\ncount 0\n}\nText length <utf8ByteCount>\n`
  + body bytes **as given** + `\n}\n`. **CR/CRLF are NOT
  normalized on encode**; Text length counts the bytes as given.
- `extractBodyText(bytes)`: BOM skipped; no `Linden text version `
  header (leading space/tab allowed) → whole input cleaned; else
  raw-byte line scan, outer `Text length <N>` only at brace
  depth ≤ 1 (embedded items at depth ≥ 2 never match),
  `trim().toIntOrNull()`, body = clamp(N, 0, remaining) bytes,
  cleaned: trailing NULs stripped, **CRLF → LF, lone CR kept**,
  malformed UTF-8 → U+FFFD. No/invalid Text length → whole input
  cleaned, never an error. Empty → empty.
- The dead Android `NotecardEncoder` twin (CR-normalizing encode,
  zero call sites) is **superseded**. On Linux that is cycle 354's
  `lp_notecard_encode_linden_v2`: still declared so its harness
  keeps pinning the historical divergence (D-C425-1), but new code
  must never call it.

## Linux contract (this chunk)

`include/linkpoint_base.h` C425 section, pure byte functions
computed for real by the stub, no session/capability verb
(D-C425-4):

- `lp_notecard_bc1_encoded_size(body_len, *out)` — exact size
  incl. decimal digits.
- `lp_notecard_bc1_encode(body, body_len, out, out_len, *written)`
  — length-delimited (NUL/CR/braces in body preserved), no CR
  normalization; too-small buffer reports required size.
- `lp_notecard_bc1_extract(asset, asset_len, out, out_len, *written)`
  — full extract rules above, incl. Kotlin `toIntOrNull`
  overflow → keep scanning (never clamp the parse) and
  `decodeToString` U+FFFD replacement (D-C425-3; the c83/c354
  stubs pass malformed bytes through — valid UTF-8 decodes
  identically under all three).
- Constants pin asset type 7, version 2, header/embedded
  strings, and the CR rule as data
  (`LP_NOTECARD_BC1_ENCODE_NORMALIZES_CR 0`,
  `..._DECODE_NORMALIZES_CRLF 1`, `..._DEAD_TWIN_SUPERSEDED 1`).

Differential, harness-pinned not asserted (D-C425-2): bc1 encode
is byte-identical to cycle-83 `lp_notecard_encode_linden` (the
same live encoder) over a corpus incl. CR/CRLF; it differs from
the c354 twin exactly on CR input and agrees without CR.

## Linux parameters (translation, not copy)

- Qt 6 consumption (catch-up, no notecard surface in `src/` yet):
  a notecard editor/reader window — resizable desktop window,
  keyboard-first (Tab/Enter/Esc, Ctrl+S save when the session
  verbs land), XDG config under `~/.config/linkpoint/`. The
  editor must hand the codec the exact UTF-8 bytes of the text
  as typed: **no line-ending conversion in the widget layer**
  (Qt `QPlainTextEdit` LF text encodes as-is; a CR pasted from
  elsewhere survives encode and only CRLF pairs collapse on
  decode — that asymmetry is canonical, not a bug to fix
  locally). Byte count shown in the editor is the UTF-8 byte
  count (`lp_notecard_bc1_encoded_size`), not character count.
- Fetch/save stay the standing session verbs
  (`lp_notecard_fetch_text` / `lp_notecard_save_text` /
  `lp_notecard_create`, cycle 83/editor chunk): ViewerAsset GET
  + extract, UpdateNotecardAgentInventory two-step + encode.
  BC-1 changes only which codec those verbs must use.
- No keyboard shortcut or editor behaviour is in BC-1
  (D-C425-6) — none declared.

## Honest state

CONTRACT ONLY (D-C425-5): base exports no C ABI yet, so there is
no `liblinkpoint-base.so` to link; the stub computes the pure
codec for real and the harness proves the contract, not a live
leg. Qt 6 build pending (no Qt 6 on this VM). Live leg waits on
the base export: fetch a real notecard asset, extract, edit,
save, re-fetch byte-compare — incl. a CR-bearing body.
