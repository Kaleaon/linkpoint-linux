# linkpoint-linux

**Linkpoint Viewer for Linux** — the desktop Linux app.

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

Founding (Nov 28, 2026). No app code yet. First work: link the base
shared library and bring up the login screen from the design. Nothing
in this repo has been compiled yet, and it will say so until it has.

## Licence

MIT — see [LICENSE](LICENSE).
