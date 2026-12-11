/*
 * Linkpoint Viewer for Linux — shell version (cycle 452).
 *
 * SPDX-License-Identifier: MIT
 *
 * CANONICAL SOURCE: the CMake project version —
 * `project(linkpoint-linux VERSION x.y.z ...)` in the root
 * CMakeLists.txt is the ONE place the shell version is
 * written. CMake stamps it into the app target as the
 * LINKPOINT_VERSION compile definition
 * (target_compile_definitions ... "${PROJECT_VERSION}"),
 * and every consumer reads it from here: the Qt
 * application version (src/main.cpp) and the login
 * request's viewer_version (src/SessionController.cpp,
 * per the LpLoginRequest rule in linkpoint_base.h — the
 * shell's real stamped build version, never a hardcoded
 * literal and never the base's 2.0.0 fallback).
 *
 * The fallback below exists only so a translation unit
 * compiled outside the CMake app target still builds; it
 * is deliberately NOT a release version and must never be
 * "fixed" to match CMake — that would re-create the
 * duplicate-literal drift cycle 452 removed. Distinct
 * versions that merely look alike: LINKPOINT_BASE_ABI_VERSION
 * (the base C ABI contract), LP_VIEWER_IDENTITY_FALLBACK_VERSION
 * (the base login fallback), and the .desktop file's
 * Version= key (the Desktop Entry specification version,
 * not the app version). See
 * docs/C452-VERSION-METADATA-PARAMETERS.md.
 */
#ifndef LINKPOINT_LINUX_VERSION_H
#define LINKPOINT_LINUX_VERSION_H

#ifndef LINKPOINT_VERSION
#define LINKPOINT_VERSION "0.0.0-dev"
#endif

#endif /* LINKPOINT_LINUX_VERSION_H */
