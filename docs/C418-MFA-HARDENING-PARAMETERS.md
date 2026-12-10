# C418 — MFA hardening contract (Linux parameters)

Mirror cycle 418 (Dec 10, 2026). Target: Android PR64
`e46dd861` MFA hardening, contract as briefed by the
mirror coordinator. Linux translation only — C++/Qt 6
desktop parameters, Filament on Vulkan. Contract in
`include/linkpoint_base.h` (cycle-418 section), pure
resolvers computed for real by
`tools/linkpoint_base_stub.cpp`, checked by
`tools/mfa_hardening_harness.cpp` (126 checks).

## The contract

1. **sanitizeMfaToken** (`lp_mfa_sanitize_token`): strip
   every whitespace codepoint plus U+00A0 NO-BREAK SPACE,
   U+2007 FIGURE SPACE and U+202F NARROW NO-BREAK SPACE,
   and every dash: `-` plus U+2010–U+2015 and U+2212
   MINUS SIGN. Keep everything else, cap at 32 kept
   codepoints. Grouped codes pasted from an authenticator
   (`123 456`, `123–456`, NBSP-grouped) sanitize clean.
2. **Failure parsing**: the failure reason falls back to
   `error_code` when the reason is missing/blank
   (`lp_mfa_failure_reason`); `mfa_hash` is trimmed and a
   trimmed-empty hash is null (`lp_mfa_normalize_hash`).
3. **rejectedCode** (`lp_mfa_rejected_code`): code
   `mfa_failed` OR reason `mfa_failure` OR the raw token
   non-empty (D-C418-4).
4. **Remember-me**: `remember=false` clears the stored
   MFA hash (`lp_mfa_remember_resolve` resolves
   `clear_stored_hash=1`; the shell performs the clear).
5. **Field + gate**: show the MFA field iff NeedsMfa OR
   grid `agni`/`aditi` OR the raw input is non-empty
   (`lp_mfa_field_visible`). The input filter keeps
   alphanumeric / space-class / dash-class codepoints,
   cap 32 (`lp_mfa_filter_input`). `canSubmit`
   (`lp_mfa_can_submit`) is blocked by Working, blank
   name, empty password, ToS not accepted, custom start
   with no destination, or NeedsMfa with a
   sanitized-empty token; blockers are reported as a
   bitmask.
6. **Account change** (`lp_mfa_account_change_resolve`):
   changing the account clears the MFA input and the
   NeedsMfa prompt (and the rejected-code error, which
   belonged to the previous account, D-C418-5). Error
   shows exactly when `rejectedCode && sanitized token
   empty`. The submit button reads **"Verify & Log in"**
   while the MFA field is shown, else "Log in"
   (`lp_mfa_submit_label`).

## Unicode handling (D-C418-2/3)

All rules operate on codepoints. The C ABI carries
UTF-8; the stub decodes UTF-8 for real (overlong forms,
surrogates and invalid sequences are dropped, never
passed through bytewise), applies the classes above,
and re-encodes. Caps count kept codepoints, not bytes;
output buffers are never split mid-codepoint. The
whitespace class is the Unicode whitespace set plus
U+2007; the filter's space class is the contract's
named spaces (U+0020, U+00A0, U+2007, U+202F). The
harness pins NBSP / figure-space / narrow-NBSP,
en-dash, every U+2010–U+2015 dash, and U+2212 vectors.

## Qt 6 consumption (Linux parameters)

- The MFA field is a `QLineEdit` in the desktop login
  dialog, shown/hidden per `lp_mfa_field_visible`,
  input-filtered per keystroke/paste, sanitized on
  submit; mouse + keyboard operable, password-manager
  and clipboard paste of grouped codes accepted.
- The stored MFA hash lives with the shell's credential
  storage (XDG config / Secret Service); remember-off
  performs the resolved clear. No persistence or session
  verb is declared here (D-C418-1).
- No keyboard shortcut is pinned — none is in the
  contract (D-C418-6).

## Deliberately not mirrored

- Any session/login-attempt verb or credential-storage
  symbol (D-C418-1).
- A keyboard shortcut or menu entry (none in the
  contract, D-C418-6).
- Movement: untouched by this cycle.

## Verification

`tools/mfa_hardening_harness.cpp` transcribes the six
contract points including the Unicode vectors; see
`docs/VERIFICATION.md` cycle-418 record. No Qt 6 build,
no live login leg on this VM.
