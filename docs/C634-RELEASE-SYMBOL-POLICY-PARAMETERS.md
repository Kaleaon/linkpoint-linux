# C634 — Release symbol policy parameters (Linux)

Mirror cycle 634, Dec 15, 2026. Origin: Android
`ae14ae9f..7cfb4851`, one commit `7cfb48518788`
"fix(build): stop minifying the release app (Joe's directive)"
(2 files, +14/-3, read exact via the PAT compare with
`GH_LIMIT=1000000`, uppercase method).

## Origin contract

Joe's directive (Dec 15, 2026): the shipped app is not
minified. Android release `isMinifyEnabled` and
`isShrinkResources` are now false, because R8 kept stripping
components the app needs at startup — #577 lost Room's
`WorkDatabase_Impl` constructor, and 2.0.484 died before
splash because the ML Kit component registrars' constructors
were stripped (`MlKitInitProvider` cannot resolve
`ExecutorSelector`). Keep rules are not the fix; minification
stays off. Publish tolerates the absent R8 `mapping.txt` by
shipping a note in the mapping archive instead of failing.

## Linux audit (before this cycle)

No release symbol policy existed at all. Nothing stopped
`cmake --install --strip`, a `-s` / `--strip-*` in the linker
flags, or `--gc-sections` discarding unreferenced sections —
the exact mechanism by which static registrars and Qt
resource initializers (the ML Kit registrar analogue) vanish
before `main`. No debug info was deliberately retained, the
`.qm` catalogues and desktop entry had no shrink guard, and
there was no symbols note for a crash reporter to find.

## Landed (Linux parameters: C++ + Qt 6, Filament on Vulkan,
## over the base linuxX64/linuxArm64 .so C ABI)

- `include/linkpoint_linux/ReleaseSymbolPolicy.h` — pure
  policy, contract D-C634-1..4 in its header comment:
  - D-C634-1 shipped policy fixed, not a knob: no minify, no
    obfuscation, no resource shrink, no symbol strip, no
    split-debug, no discard of unreferenced sections;
    `validateReleasePolicy()` names the first violation.
  - D-C634-2 forbidden flags recognised exactly (including
    comma-joined `-Wl,` segments) without false-positiving
    `-std=`, `-shared`, `-Wl,-soname,...`; optimisation
    (`-O2`/`-O3`) is not minification and stays.
  - D-C634-3 absent mapping + unminified ships the note;
    present mapping archives; absent mapping + minified is
    an inconsistent build and fails.
  - D-C634-4 shipped stack traces carry real names; no
    deobfuscation step or keep-rule list in the release path.
- `CMakeLists.txt` — inside the Qt+base app guard: configure
  fails (`FATAL_ERROR`) if any of `CMAKE_CXX_FLAGS`,
  `CMAKE_EXE_LINKER_FLAGS`, `CMAKE_SHARED_LINKER_FLAGS` or
  their `_RELEASE` variants carries a strip/section-discard
  flag; the app target compiles with `-g` (the
  `debugSymbolLevel=FULL` analogue); header listed in the
  app sources.
- `packaging/SYMBOLS-NOTE.txt` — the note shipped instead of
  a mapping, installed to `share/doc/linkpoint`; its first
  line is pinned to `kNoMappingNote` by the harness.
- C634 ABI + stub (`lp_c634_releasesymbols_*`), checks in
  `build_manifest_harness`.

## Pending / catch-up (labelled, not claimed)

Qt 6 / moc compile of the app target (the CMake guard lives
inside the Qt+base block, so it has not fired on this VM —
configure here skips the app target honestly), base linux
`.so` U-66 contract-only, and any packaging step outside
CMake (distro `strip` in a `.deb`/AppImage recipe) must
honour the same policy when packaging lands. #776 untouched.
