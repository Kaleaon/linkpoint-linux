# Linkpoint Viewer for Linux

**Linkpoint Viewer for Linux** — the desktop Linux app.

[![Latest release](https://img.shields.io/github/v/release/Kaleaon/linkpoint-linux?label=latest%20release)](https://github.com/Kaleaon/linkpoint-linux/releases/latest)

<!-- LATEST-RELEASE:START -->
**Current release:** none published yet · [Releases](https://github.com/Kaleaon/linkpoint-linux/releases)
<!-- LATEST-RELEASE:END -->

The canonical shell version is the CMake project
version (`project(linkpoint-linux VERSION ...)` in
`CMakeLists.txt`, currently pre-release); it is
stamped into the binary as `LINKPOINT_VERSION` and
no source file carries a copy — see
`docs/C452-VERSION-METADATA-PARAMETERS.md`.

A native Linux shell over
[linkpoint-base](https://github.com/Kaleaon/linkpoint-base), the shared
Kotlin Multiplatform core. The base compiles to a native shared library
(`linuxX64`, `linuxArm64`) with a generated C header; this repo holds
everything that is Linux itself: the window, the interface, and desktop
integration, calling the base through its C ABI.

## Family

| Repo | Platform |
|---|---|
| [linkpoint-base](https://github.com/Kaleaon/linkpoint-base) | Shared core (all platforms) |
| [Linkpoint-Android](https://github.com/Kaleaon/Linkpoint-Android) | Android |
| [Linkpoint-Apple](https://github.com/Kaleaon/Linkpoint-Apple) | iOS |
| [linkpoint-mac](https://github.com/Kaleaon/linkpoint-mac) | macOS |
| [linkpoint-pc](https://github.com/Kaleaon/linkpoint-pc) | Windows |

Design authority for everything shown:
[linkpoint-design](https://github.com/Kaleaon/linkpoint-design) — all
design lands there first.

## Stack — the fastest native tools Linux has

- **Language/UI:** C++ + Qt 6, built with the system toolchain —
  native compiled code, the mature fast route for Linux desktop apps.
- **3D rendering:** Filament on Vulkan.
- **Core:** the linkpoint-base shared library (`linuxX64`,
  `linuxArm64`) through its C ABI, called at network rate, never per
  frame — see linkpoint-base `docs/PERFORMANCE.md`.

## Status

Login-screen scaffold landed Nov 30, 2026 (mirror cycle 1): the C ABI
contract header (`include/linkpoint_base.h`), the Qt 6 login dialog +
session controller (`src/`, `include/linkpoint_linux/`), the CMake
project, and a non-Qt login harness (`tools/login_harness.cpp`).

Honest state of the proof — nothing here is claimed beyond what ran:

- **Harness: VERIFIED.** `login_harness` compiles with the system
  g++ and runs, reporting `base_not_linked` against the labelled stub
  (the correct report until the real `.so` exists). See
  `docs/VERIFICATION.md`.
- **Base login hashing on linuxX64: VERIFIED.** The base's own
  `Digests` (MD5/SHA-256 — the exact code the login password hash
  uses) compiled with the local kotlinc-native 2.4.21 for linuxX64
  and passed all 12 published known-answer checks (RFC 1321 MD5,
  FIPS 180-4 SHA-256, plus the `"$1$"`+MD5 login-hash shape,
  cross-checked against system `md5sum`). See
  `docs/VERIFICATION.md`.
- **Qt 6 build: PENDING.** No Qt 6 installed on this VM and disk is
  at the 55 GB floor, so nothing was downloaded. Install Qt 6 from
  the distro (`apt install qt6-base-dev`) and the app target in
  `CMakeLists.txt` configures.
- **Base `.so` link: PENDING.** Since linkpoint-base PR #38
  (cycle 645) the base publishes per-arch release tarballs holding
  `liblinkpointbase.so` + `liblinkpointbase_api.h`; this shell now
  consumes exactly that pair via `LINKPOINT_BASE_DIR` (legacy
  `liblinkpoint_base.so` refused at configure). No release has been
  fetched or linked here yet. See
  `docs/C645-BASE-RELEASE-ARTIFACT-PARAMETERS.md`.
- **Live login: PENDING.** Waits on the `.so` link; then the harness
  runs against the local OpenSim at `http://127.0.0.1:9000/`.

The C ABI contract in `include/linkpoint_base.h` has since grown
well past login: it now covers the mirrored shell surfaces
(animesh, sun/moon light, punctual lights + fade, LOD policy +
UI, camera presets + floater, teleport + overlay, voice gate +
moderation, text mode, macros, GPU texture eviction, login
profiles, diagnostics, layout packs, chat modernisation,
inventory favourites, minimap rings + camera wedge, adaptive
quality, .anim joint constraints, diagnostics auto-upload
context gate, 3D rendering backend selector, on-device local
region simulator, aurora / god rays, and more). Each surface ships with a non-Qt harness in
`tools/` that compiles with the system g++ and runs against the
labelled stub. As of mirror cycle 651 (Dec 15, 2026): 328
harnesses, 60620 checks, 0 failures — see `docs/VERIFICATION.md`.
The login dialog's strings now come from the U-63 catalogue
(`i18n/linkpoint_{en,fr,ja}.ts`, generated from the core
inventory; `src/LoginDialog.cpp` translates `login.avatar_name`,
`login.password`, `screen.login` via `lpTr()`, and `src/main.cpp`
loads the compiled `.qm` at startup) — see
`docs/WINUI-BOOTSTRAP-PARAMETERS.md`. The Qt 6 build that compiles
the `.ts` to `.qm` and runs the dialog is still pending: no Qt 6
on this VM.
Every one of those surfaces is still a documented target
contract until the base exports its C ABI and the real `.so`
exists; nothing here claims a Qt 6 build or a live leg.

## Licence

MIT — see [LICENSE](LICENSE).
